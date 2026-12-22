#include <curl/curl.h>
#include <stdio.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <time.h>

// Per-fetch timeout, settable from Tok (a 7th fetch arg would
// break Tok's 6-register budget). Page fetches use the 15s
// default; image windows set a short timeout + time budget so
// a media-heavy page cannot freeze the UI (and starve the
// Wayland ping/pong) for minutes.
static long gist_timeout_s = 15;
int64_t gist_http_set_timeout(int64_t seconds) {
    if (seconds < 1) seconds = 1;
    if (seconds > 60) seconds = 60;
    gist_timeout_s = (long)seconds;
    return gist_timeout_s;
}

// Content-Type of the most recent fetch (final response
// after redirects), for the parser's charset precedence:
// BOM > HTTP charset > <meta> > sniffing. Cleared at the
// start of every fetch so a failed fetch cannot leak the
// previous page's charset into the next parse.
static char gist_content_type[256];
int64_t gist_http_content_type(uint8_t *out, int64_t cap) {
    if (!out || cap <= 0) return 0;
    int64_t n = (int64_t)strlen(gist_content_type);
    if (n > cap) n = cap;
    memcpy(out, gist_content_type, (size_t)n);
    return n;
}

// Monotonic milliseconds for Tok-side fetch budgets.
int64_t gist_now_ms(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (int64_t)ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
}

typedef struct {
    uint8_t *buf;
    int64_t len;
    int64_t cap;
    int truncated;
} ArenaWriteSink;

static size_t write_cb(char *ptr, size_t size, size_t nmemb, void *userdata) {
    ArenaWriteSink *sink = (ArenaWriteSink *)userdata;
    size_t total = size * nmemb;
    if (total == 0) return 0;

    int64_t avail = sink->cap - sink->len;
    if (avail <= 0) {
        sink->truncated = 1;
        // Return total so libcurl completes cleanly with what fits in our arena buffer
        return total;
    }

    int64_t to_copy = (int64_t)total;
    if (to_copy > avail) {
        to_copy = avail;
        sink->truncated = 1;
    }

    memcpy(sink->buf + sink->len, ptr, (size_t)to_copy);
    sink->len += to_copy;
    return total;
}

// Matches Tok ABI:
// extern fn gist_http_fetch(url: []u8, post_body: []u8, out_buf: []u8, cap: i64) -> i64
// Note: Tok slices pass (ptr, len) across registers—check your Tok C ABI convention!
// If Tok passes []T as two args (ptr, len), use the 7-arg / pointer wrapper below.
int64_t gist_http_fetch_raw(
    const char *url,
    const char *post_body,
    int64_t post_len,
    uint8_t *out_buf,
    int64_t cap
) {
    if (!url || !out_buf || cap <= 0) return -1;
    gist_content_type[0] = '\0';

    static int curl_inited = 0;
    if (!curl_inited) {
        if (curl_global_init(CURL_GLOBAL_DEFAULT) != CURLE_OK) {
            return -1;
        }
        curl_inited = 1;
    }

    CURL *curl = curl_easy_init();
    if (!curl) return -1;

    ArenaWriteSink sink = {
        .buf = out_buf,
        .len = 0,
        .cap = cap - 1, // Leave 1 byte for optional NUL terminator
        .truncated = 0,
    };

    curl_easy_setopt(curl, CURLOPT_URL, url);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_cb);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &sink);

    // Follow redirects (e.g., http -> https, shortlinks) up to 5 hops
    curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
    curl_easy_setopt(curl, CURLOPT_MAXREDIRS, 5L);

    // Web only, ever: a redirect (or a typed URL) must not
    // talk gist into file://, ftp://, dict:// etc. The
    // Tok side already refuses non-web schemes; this is
    // the same rule at the fetch layer, redirects included.
#ifdef CURLOPT_PROTOCOLS_STR
    curl_easy_setopt(curl, CURLOPT_PROTOCOLS_STR, "http,https");
    curl_easy_setopt(curl, CURLOPT_REDIR_PROTOCOLS_STR, "http,https");
#else
    curl_easy_setopt(curl, CURLOPT_PROTOCOLS,
                     (long)(CURLPROTO_HTTP | CURLPROTO_HTTPS));
    curl_easy_setopt(curl, CURLOPT_REDIR_PROTOCOLS,
                     (long)(CURLPROTO_HTTP | CURLPROTO_HTTPS));
#endif
    // TLS verification stays on, said explicitly so a
    // future edit cannot quietly turn it off.
    curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 1L);
    curl_easy_setopt(curl, CURLOPT_SSL_VERIFYHOST, 2L);

    // Enable transparent gzip/deflate/br decompression
    curl_easy_setopt(curl, CURLOPT_ACCEPT_ENCODING, "");

    // Sensible timeouts so a stalled host never freezes the UI loop
    long connect_s = gist_timeout_s < 8 ? gist_timeout_s : 8;
    curl_easy_setopt(curl, CURLOPT_CONNECTTIMEOUT, connect_s);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, gist_timeout_s);

    // Lightweight user agent
    curl_easy_setopt(curl, CURLOPT_USERAGENT, "TokGistBrowser/0.1 (Linux)");

    // Optional HTTP POST body
    if (post_body && post_len > 0) {
        curl_easy_setopt(curl, CURLOPT_POST, 1L);
        curl_easy_setopt(curl, CURLOPT_POSTFIELDS, post_body);
        curl_easy_setopt(curl, CURLOPT_POSTFIELDSIZE, (long)post_len);
    }

    CURLcode res = curl_easy_perform(curl);
    long status = 0;
    curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &status);
    // Header of the final response (redirects followed):
    // charset lives here, e.g. text/html; charset=windows-1251.
    char *ct = NULL;
    if (curl_easy_getinfo(curl, CURLINFO_CONTENT_TYPE, &ct) == CURLE_OK && ct) {
        strncpy(gist_content_type, ct, sizeof(gist_content_type) - 1);
        gist_content_type[sizeof(gist_content_type) - 1] = '\0';
    }
    curl_easy_cleanup(curl);
  fprintf(stderr, "gist fetch url=%s res=%d status=%ld len=%lld\n", url, (int)res, status, (long long)sink.len);

    if (res != CURLE_OK) {
        return -1;
    }
    if (status >= 400 && sink.len == 0) {
        return -1;
    }

    out_buf[sink.len] = 0;
    return sink.len;
}
// Exact 6-register match for:
// extern fn gist_http_fetch(url: []u8, post_body: []u8, out_buf: []u8) -> i64
int64_t gist_http_fetch(
    const char *url_ptr, int64_t url_len,
    const char *post_ptr, int64_t post_len,
    uint8_t *out_ptr, int64_t out_len
)

{
    (void)url_len; // url_ptr is already NUL-terminated by fetch_page() in main.tok
    return gist_http_fetch_raw(url_ptr, post_ptr, post_len, out_ptr, out_len);
}
