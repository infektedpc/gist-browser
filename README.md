# gist-browser

A lightweight web browser written in [Tok](https://github.com/Erinsahootie/tok-lang),
painted by tok-ui (`tokui.tok`/`font.tok`, vendored) into a Wayland
wl_shm window.

## The gist: essence rendering

*Do you catch my drift? You get the gist.* — Erin, 2026-12-17

> **As beautiful as possible, as light as possible.**
> — the gist design motto

Gist does not reproduce the page. It **re-renders the web to be
less heavy but still look good**: strip the weight, keep the
meaning and the beauty. A page arrives as hundreds of kilobytes
of scripts, trackers, frameworks and layout machinery; what the
reader actually came for is a title, some headings, paragraphs,
links, lists, maybe a picture. Gist keeps that essence and
renders it as a calm, reader-grade document in the house style
(near-black dark-reader ground, Tok Mono, 760px measure, left-aligned,
generous spacing).

### Budgets (strict, by design)

| Thing | Budget |
|---|---|
| Page HTML | 512 KiB fetched, rest truncated |
| JavaScript | none — never fetched, never run |
| CSS / fonts / trackers | none — dropped unread |
| Images | every image, lazy by scroll window, ≤4 MiB fetched each, downscaled to ≤640px wide on decode |
| Video / audio | poster + labelled placeholder link, no playback |
| Blocks painted | only what fits the window (scroll moves the window) |
| Whole browser | one Tok program + two small C shims, ~430 KB binary |

### Deliberately dropped, and why

- **Scripts, styles, nav, footers, iframes, SVG** — weight without
  meaning for a reader. (SVG images get an alt-text placeholder;
  the decoder is stb_image, raster only.)
- **The site's layout** — columns, sidebars, popups, cookie walls.
  One column, our typography, every site reads the same calm way.
- **Autoplay media** — a poster and a link you choose to follow
  beats a video that starts itself.
- **Failed images** — alt text in a placeholder card, never a
  broken-image hole or a hang.

What is kept: title and heading hierarchy, paragraphs with
strong/em emphasis, every link (blue, clickable, hover and
visited states, including nav/footer, icon-only and
image-only links, labelled by aria-label/title/alt/href when
they have no text), every image (lazy-fetched by scroll
window, downscaled on decode, alt caption fallback only on
fetch/decode failure; `srcset`/`<picture>`/lazy-load
`data-src` sources are honoured, picking the smallest
candidate at least 640px wide, and a decodable format wins
over WebP/AVIF/SVG), bullet and numbered lists, blockquotes,
rules, code blocks, basic tables, forms (inputs/buttons,
including empty ones; hidden fields are not rendered, a
password's value is never shown, checkbox/radio/submit/file
get their own shapes, `<select>` shows its chosen option +
option count, `<textarea>` shows its literal content or
placeholder), images with captions, media posters. A linked
heading keeps its heading size and stays clickable, in
either nesting order.
Entities are decoded; non-UTF-8 pages are transcoded to
readable ASCII (BOM / `<meta charset>` / sniffing;
windows-1252, UTF-16, Shift_JIS/EUC-JP/GB/Big5/EUC-KR,
ISO-2022-JP, windows-1251 and ISO-8859-7 transliterated,
CJK as `?` since the font is ASCII), with non-ASCII in URL
attributes percent-encoded so links still resolve. Relative
URLs resolve against the page
or its `<base href>`, with `./`/`../`/query-only handling.
Meta-refresh redirect stubs are followed when the delay is
near-zero (chain-capped, stub replaced in history, not added
to it); a longer delay stays as a visible "Continue to ..."
link, and same-page auto-reload refreshes are ignored.

Text-first sites (Hacker News, Wikipedia, example.com, articles)
render well. JS bot-wall sites will show their challenge page —
that is the honest essence of what they sent.

## Build (Debian 13)

Needs: `libwayland-dev`, `libxkbcommon-dev`, `libcurl4-openssl-dev`,
`wayland-protocols`, clang, and a tok-lang checkout.

```sh
mkdir -p build
wayland-scanner client-header \
  /usr/share/wayland-protocols/stable/xdg-shell/xdg-shell.xml \
  build/xdg-shell-client-protocol.h
wayland-scanner private-code \
  /usr/share/wayland-protocols/stable/xdg-shell/xdg-shell.xml \
  build/xdg-shell-protocol.c
python3 /path/to/tok-lang/tokc.py main.tok --target x86_64 -o build/browser.s
clang -I build build/browser.s build/xdg-shell-protocol.c \
  wayland_shm_shim.c curl_shim.c image_shim.c -o build/browser \
  $(pkg-config --cflags --libs wayland-client xkbcommon libcurl) -lm
./build/browser            # or ./build/browser https://news.ycombinator.com
```

## Test

```sh
# image fixture: a 760x380 PAM (the format tokui paints)
python3 - <<'PY'
w, h = 760, 380
hdr = f"P7\nWIDTH {w}\nHEIGHT {h}\nDEPTH 4\nMAXVAL 255\nTUPLTYPE RGB_ALPHA\nENDHDR\n".encode()
open('/tmp/gist-test-img.pam', 'wb').write(hdr + bytes([200, 40, 40, 255]) * w * h)
PY
python3 /path/to/tok-lang/tokc.py tests/render_harness.tok \
  --target x86_64 --exe -o /tmp/harness && /tmp/harness.elf
```

The harness parses an article-like page (headings, lists, quote,
table, images, video/audio), an HN-like table, and a robustness
page (srcset/picture/lazy images, linked/icon links, quoted
attributes, `<base href>`, empty form controls, meta-refresh
stubs), a forms page (hidden/password/checkbox/radio/
submit/file/select/textarea), a linked-headings page, and
raw-byte charset fixtures, emits the
tok-ui scene, compiles it, and asserts formatting/media nodes,
image scaling, alt fallback, click targets, URL resolution,
and zero leaf overlaps. 129 checks.

## Layout

- `main.tok` — browser state, event loop, history, URL resolution,
  budgeted image fetch, tokui wrappers
- `gist_parse.tok` — HTML → essence blocks (charset
  transcoding, entities decoded, script/style/nav/svg dropped)
- `gist_transpile.tok` — blocks → tok-ui scene (reader typography,
  fit-to-window, no overlap)
- `gist_types.tok` — node/doc types
- `wayland_shm_shim.c` — Wayland host: window, input, present
- `curl_shim.c` — libcurl fetch
- `image_shim.c` — image decode/scale to PAM via vendored
  `third_party/stb_image.h` (public domain / MIT, license in file)
- `tokui.tok`, `font.tok` — vendored tok-ui + Tok Mono (local
  tweaks: blue link / soft-violet strong labels and headings,
  near-black
  dark-reader palette, close control as a hollow red ring,
  `translucent` card flag painting fill+border at ~70% alpha)

Window controls (minimize / maximize / close, top-right; close
is just a red O — ring outline, no X, no fill), titlebar
drag, and edge resize are handled in the Wayland shim, hit-tested
against the geometry tokui paints.

Loading/status is a Firefox-style overlay (Erin, 2026-12-19):
semi-translucent panel floating bottom-left over the page,
width fits its text, pointer-transparent, and gone entirely
when loading finishes — no pinned status bar stealing page
height. Errors/notices use the same panel until the next
action. Pluto should get the equivalent overlay later (its
red-O shell work is held separately; not done here).
