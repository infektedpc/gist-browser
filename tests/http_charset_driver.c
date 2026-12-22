/* Driver for tests/check_http_charset.sh: fetch a URL through
 * the real curl shim and print the body plus the Content-Type
 * the shim exposed for the parser's charset precedence. */
#include <stdint.h>
#include <stdio.h>
#include <string.h>

int64_t gist_http_fetch(const char *url, int64_t url_len,
                        const char *post, int64_t post_len,
                        uint8_t *out, int64_t cap);
int64_t gist_http_content_type(uint8_t *out, int64_t cap);

int main(int argc, char **argv) {
    static uint8_t body[65536];
    static uint8_t ct[256];
    if (argc < 2) return 2;
    int64_t n = gist_http_fetch(argv[1], (int64_t)strlen(argv[1]),
                                "", 0, body, (int64_t)sizeof(body));
    if (n < 0) {
        printf("FETCH FAILED\n");
        return 1;
    }
    int64_t ct_len = gist_http_content_type(ct, (int64_t)sizeof(ct) - 1);
    if (ct_len < 0) ct_len = 0;
    ct[ct_len] = '\0';
    printf("len=%lld\n", (long long)n);
    printf("content-type=%s\n", (char *)ct);
    return 0;
}
