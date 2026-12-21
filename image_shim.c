/* Image decode shim for gist-browser.
 *
 * Decodes PNG/JPEG/GIF/BMP/etc (not WebP/AVIF/SVG — stb_image
 * has no decoder for those; gist shows an alt placeholder and
 * prefers a decodable srcset/picture fallback) via vendored stb_image
 * (third_party/stb_image.h, public domain / MIT dual license,
 * see the license block at the end of that file), scales down
 * to fit max_w x max_h, and writes a PAM (P7 RGB_ALPHA) image
 * into the caller's buffer — the format tokui's image loader
 * already speaks.
 *
 * Tok ABI:
 *   extern fn gist_decode_image(data: []u8, out: []u8, max_w: i64) -> i64
 * Slices cross as (ptr, len). Returns packed (w << 32) | h of the
 * decoded image, or -1 on failure. The PAM byte length is not
 * returned; the caller recomputes it from the header it can scan
 * for "ENDHDR\n" plus w*h*4 pixel bytes.
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define STB_IMAGE_IMPLEMENTATION
#define STBI_NO_STDIO
#include "third_party/stb_image.h"

int64_t gist_decode_image(const uint8_t *data, int64_t data_len,
                          uint8_t *out, int64_t out_cap,
                          int64_t max_w) {
    if (!data || data_len <= 0 || !out || out_cap <= 0) return -1;
    if (max_w <= 0) max_w = 760;
    if (max_w > 1024) max_w = 1024;
    const int64_t max_h = 1024;

    int w = 0, h = 0, comp = 0;
    /* Reject absurd dimensions before allocating. */
    if (!stbi_info_from_memory(data, (int)data_len, &w, &h, &comp)) return -1;
    if (w <= 0 || h <= 0 || w > 8192 || h > 8192) return -1;
    if ((int64_t)w * (int64_t)h > 32 * 1024 * 1024) return -1;

    uint8_t *rgba = stbi_load_from_memory(data, (int)data_len, &w, &h, &comp, 4);
    if (!rgba) return -1;

    int dw = w, dh = h;
    if (dw > max_w) {
        dh = (int)((int64_t)dh * max_w / dw);
        dw = (int)max_w;
    }
    if (dh > max_h) {
        dw = (int)((int64_t)dw * max_h / dh);
        dh = (int)max_h;
    }
    if (dw < 1) dw = 1;
    if (dh < 1) dh = 1;

    char header[128];
    int hlen = snprintf(header, sizeof(header),
                        "P7\nWIDTH %d\nHEIGHT %d\nDEPTH 4\nMAXVAL 255\n"
                        "TUPLTYPE RGB_ALPHA\nENDHDR\n", dw, dh);
    int64_t need = (int64_t)hlen + (int64_t)dw * dh * 4;
    if (need > out_cap) {
        stbi_image_free(rgba);
        return -1;
    }
    memcpy(out, header, (size_t)hlen);
    uint8_t *dst = out + hlen;
    /* Bilinear downscale (also handles dw==w && dh==h as a copy). */
    for (int y = 0; y < dh; y++) {
        double sy = (dh == 1) ? 0 : (double)y * (h - 1) / (dh - 1 > 0 ? dh - 1 : 1);
        if (dh == h) sy = y;
        int y0 = (int)sy;
        int y1 = y0 + 1 < h ? y0 + 1 : y0;
        double fy = sy - y0;
        for (int x = 0; x < dw; x++) {
            double sx = (dw == 1) ? 0 : (double)x * (w - 1) / (dw - 1 > 0 ? dw - 1 : 1);
            if (dw == w) sx = x;
            int x0 = (int)sx;
            int x1 = x0 + 1 < w ? x0 + 1 : x0;
            double fx = sx - x0;
            const uint8_t *p00 = rgba + ((int64_t)y0 * w + x0) * 4;
            const uint8_t *p10 = rgba + ((int64_t)y0 * w + x1) * 4;
            const uint8_t *p01 = rgba + ((int64_t)y1 * w + x0) * 4;
            const uint8_t *p11 = rgba + ((int64_t)y1 * w + x1) * 4;
            uint8_t *d = dst + ((int64_t)y * dw + x) * 4;
            for (int c = 0; c < 4; c++) {
                double v = p00[c] * (1 - fx) * (1 - fy) + p10[c] * fx * (1 - fy)
                         + p01[c] * (1 - fx) * fy + p11[c] * fx * fy;
                d[c] = (uint8_t)(v + 0.5);
            }
        }
    }
    stbi_image_free(rgba);
    return ((int64_t)dw << 32) | (int64_t)(uint32_t)dh;
}
