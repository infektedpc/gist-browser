# gist-browser

A lightweight web browser written in [Tok](https://github.com/Erinsahootie/tok-lang),
painted by tok-ui (`tokui.tok`/`font.tok`, vendored) into a Wayland
wl_shm window. Pages are fetched with libcurl, parsed into readable
blocks (headings, paragraphs, links, inputs, buttons — no JavaScript),
and transpiled to a tok-ui scene. Text-first sites (Hacker News,
Wikipedia, example.com) render well; JS bot-wall sites will not.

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
  wayland_shm_shim.c curl_shim.c -o build/browser \
  $(pkg-config --cflags --libs wayland-client xkbcommon libcurl) -lm
./build/browser            # or ./build/browser https://news.ycombinator.com
```

## Layout

- `main.tok` — browser state, event loop, history, tokui wrappers
- `gist_parse.tok` — HTML → blocks (entities decoded, script/style/nav skipped)
- `gist_transpile.tok` — blocks → tok-ui scene (fit-to-window, left-aligned)
- `gist_types.tok` — node/doc types
- `wayland_shm_shim.c` — Wayland host: window, input, present
- `curl_shim.c` — libcurl fetch
- `tokui.tok`, `font.tok` — vendored tok-ui

Window controls (minimize / maximize / close, top-right), titlebar
drag, and edge resize are handled in the Wayland shim, hit-tested
against the geometry tokui paints.
