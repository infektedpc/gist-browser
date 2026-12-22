/* Headless stub shims for tests/check_close_exit.sh.
 *
 * Implements the exact extern ABI main.tok links against (tok
 * slices arrive as ptr+len pairs) with no compositor and no
 * network: init/present/shutdown succeed, fetch returns a tiny
 * page, and poll delivers a quit (or, with GIST_STUB_MODE=
 * disconnect, a connection-lost event) after a few frames so the
 * real main loop runs its navigation/render/event cycle and then
 * takes the same exit path a window close takes on the box. */
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

static int polls = 0;

int64_t wl_host_init(int64_t w, int64_t h, const char *title, int64_t title_len) {
    (void)w; (void)h; (void)title; (void)title_len;
    return 0;
}

int64_t wl_host_present(const uint8_t *rgba, int64_t len, int64_t w, int64_t h) {
    (void)rgba; (void)len; (void)w; (void)h;
    return 0;
}

int64_t wl_host_poll_event(int64_t *ev, int64_t len) {
    if (len < 3) return 0;
    polls++;
    if (polls < 5) return 0;
    const char *mode = getenv("GIST_STUB_MODE");
    ev[0] = (mode && strcmp(mode, "disconnect") == 0) ? 9 : 1;
    ev[1] = 0;
    ev[2] = 0;
    return 1;
}

int64_t wl_host_shutdown(void) { return 0; }

int64_t gist_http_set_timeout(int64_t seconds) { return seconds; }

int64_t gist_http_content_type(uint8_t *out, int64_t cap) {
    (void)out; (void)cap;
    return 0; /* no header: parser falls back to meta/sniff */
}
int64_t gist_now_ms(void) { return 0; }

int64_t gist_http_fetch(const char *url, int64_t url_len,
                        const char *post, int64_t post_len,
                        uint8_t *out, int64_t cap) {
    (void)url; (void)url_len; (void)post; (void)post_len;
    const char *html = "<h1>hi</h1><p>stub page</p>";
    int64_t n = (int64_t)strlen(html);
    if (n > cap) n = cap;
    memcpy(out, html, (size_t)n);
    return n;
}

int64_t gist_decode_image(const uint8_t *data, int64_t data_len,
                          uint8_t *out, int64_t out_len, int64_t max_w) {
    (void)data; (void)data_len; (void)out; (void)out_len; (void)max_w;
    return -1;
}
