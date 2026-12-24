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

- **Scripts, styles, nav, footers** — weight without
  meaning for a reader. (Inline SVG cannot paint — the
  decoder is stb_image, raster only — so a labelled or
  text-bearing one becomes an honest `Inline image: ...`
  note with its chart text and any links inside kept as
  real links; a plain unlabelled icon drops rather than
  burying the page in icon noise. `<noscript>` content is
  written for a reader with no JavaScript — exactly gist —
  so it shows inline under a dim marker, links and images
  included; a head noscript holding only stylesheets/meta
  gets no marker. An iframe embed
  becomes a labelled link to its src — "Embedded: title" —
  never a silent hole; an inline `srcdoc` document is parsed
  as essence and merged inline under a dim marker, links and
  images included, nesting depth-capped. MathML is a
  `Formula: ...` note — the author's `alttext`/aria-label
  first, else a TeX annotation, else the flattened symbols
  in reading order — with links inside kept real and
  `<mphantom>` dropped. A declarative shadow-DOM
  `<template shadowrootmode=open|closed>` is rendered
  inline by a full browser, so its content shows under a
  `Component content ...` marker, indented, links
  included; a plain `<template>` stays dropped.)
- **The site's layout** — columns, sidebars, popups, cookie walls.
  One column, our typography, every site reads the same calm way.
- **Autoplay media** — a poster and a link you choose to follow
  beats a video that starts itself.
- **Failed images** — alt text in a placeholder card, never a
  broken-image hole or a hang.
- **Hidden subtrees** — `hidden`, `display:none` /
  `visibility:hidden`, `aria-hidden="true"`, and an exact
  unconditional hidden utility class (`hidden`, `d-none`,
  `invisible`, `hide`, `is-hidden`) drop whole, links,
  headings, fields and images included. The class rule is
  careful (see `class_hides` in gist_parse.tok): any
  conditional-showing token rescues the subtree — a
  Tailwind variant (`hidden md:block`, `hover:...`), a
  display counterpart (`d-md-flex`, `visible`), print
  display — and so does a nav/menu class, so a responsive
  nav never loses its links. `sr-only`/`visually-hidden`
  text is kept on purpose: it is written for non-visual
  readers, and is often a control's only label.

What is kept: title and heading hierarchy, paragraphs with
strong/em emphasis, every link (blue, clickable, hover and
visited states, including nav/footer, icon-only and
image-only links, labelled by aria-label/title/alt/href when
they have no text), every image (lazy-fetched by scroll
window, downscaled on decode, alt caption fallback only on
fetch/decode failure; `srcset`/`<picture>`/lazy-load
`data-src` sources are honoured, picking the smallest
candidate that fills the layout slot `sizes=` promises
(reference viewport 840px, slot clamped to [160, 640] so
thumbnails stop fetching hero files; no `sizes=` means the
640px decode cap), and a decodable format wins
over WebP/AVIF/SVG; commas inside CDN transform URLs stay
part of the URL, decimal densities like `1.5x` score
properly), bullet and numbered lists, definition lists
(`<dt>` term bold, `<dd>` definition indented under it),
blockquotes,
rules, code blocks, tables (caption as bold title, thead /
all-`<th>` header rows bold blue, body rows plain, tfoot
dim, empty cells hold their column, colspan/rowspan said
in words, links inside cells stay clickable with the rest
of the row intact, nested tables resume the outer cell),
forms (read-only, and
said up front — a dim `Form (read-only[, POST]): /action`
note heads each form and nothing is ever submitted;
the action is judged in words too — cross-host,
userinfo-hidden, script and non-web actions are
labelled `(goes to HOST)` / `(script action, not
followed)`, an empty action reads `(this page)`,
`method=dialog` reads `(no submission)`, and a
submit button/input that reroutes the form with
`formaction`/`formtarget` says `(sends to ...)`;
inputs/buttons including empty ones, hidden fields not
rendered, a password's value never shown, checkbox/radio/
submit/file their own shapes, `<select>` its chosen option
+ option count, `<textarea>` its literal content or
placeholder; current value beats placeholder, labels
associate by `for`/`id` or wrapping, and disabled/
readonly/required/fieldset/optgroup state is said in
words), images with captions, media posters. A linked
heading keeps its heading size and stays clickable, in
either nesting order; an `<a>` wrapping a whole card
(heading + body + image) renders as one clickable card,
and nested interactive elements inside it keep their own
actions instead of being swallowed by the card.
`<details>` renders its `<summary>` as a bold blue
heading-ish line (`> More info (collapsed)` / `v Open
info`; a missing or empty summary gets the browser-default
"Details") with the content always shown below it — essence
over disclosure state, no toggle; the content is indented
under the summary line (24px per nesting level, capped at
4), and a linked card inside indents as one box. `<dialog>`
gets the same
treatment: content always shown inline under a bold blue
`Dialog: <aria-label/title or "Dialog"> (closed)` marker
(closed said, open plain; an explicitly hidden dialog still
drops whole), content indented under the marker, so a
modal's links/forms are never silently lost. A
`popover` container, a `hidden="until-found"` section,
an `inert` section, a script-clickable section
(`onclick` / `role="button"` and friends on a
non-interactive container) and a `contenteditable`
region get the same essence treatment — including on
inline tags (`<span popover>`, `<span onclick>`,
`<strong role="button">` and friends), which are not
swallowed as plain formatting; a plain nested span
does not close the marker early, and hidden inline
formatting (`<strong hidden>`) drops like any hidden
subtree: a bold blue
marker saying what a full browser would do
(`Popover: Menu (closed in a full browser; gist shows
it inline)`, manual/hint popovers named, inert not
indented so an inert app root does not indent the
page), content shown inline and indented under the
marker, links included; a `popovertarget`
button/input says what it toggles, and a target
naming no popover on the page is said. A merged
`srcdoc` document likewise indents under its dim marker. `<object>`/`<embed>` never vanish either: a decodable
picture becomes a real image (downscaled), anything else a
labelled link (`Embedded: title`, else `Embedded object:
/report.pdf (application/pdf)`), and a titled embed with no
address is noted in words. `<object>` fallback content
still renders, indented under the object line, with careful
dedupe: only fallback that duplicates the object itself
goes (a same-address `<img>`/`<video>`, a same-address link
labelled with the address or title, a paragraph repeating
the title); distinct fallback text/links/alt stay, and a
distinct alt is adopted over the generic "Embedded image"
label. Image-map `<area>`s, frameset `<frame>`s and caption
`<track>`s are labelled links (every link appears);
`<meter>`/`<progress>` say their value in words
(`Meter: Disk used (0.7 of 1)`, indeterminate progress said
so); `<canvas>` fallback renders, and a canvas with no
fallback is noted (`Canvas: Sales graph (not shown)`);
`<menu>` is a list. Entities are decoded;
non-UTF-8 pages are transcoded to
readable ASCII (BOM > HTTP `Content-Type` charset >
`<meta charset>` > sniffing;
windows-1252, UTF-16, Shift_JIS/EUC-JP/GB/Big5/EUC-KR,
ISO-2022-JP, windows-1251, KOI8-R/U, ISO-8859-5,
x-mac-cyrillic and ISO-8859-7 transliterated,
CJK as `?` since the font is ASCII), with non-ASCII in URL
attributes percent-encoded so links still resolve. Relative
URLs resolve against the page
or its `<base href>`, with `./`/`../`/query-only handling.
Inline semantics are said, not dropped: `<abbr>`/`<dfn>`
expansions and `<time datetime>` append in parens (never
repeated when the text already says it), `<q>` is quoted,
struck/deleted/inserted text is labelled in words (a struck
price is not the price), ruby annotation shows in parens
without doubled fallback parens, `<mark>` reads
`[highlighted: ...]`, sub/superscripts keep their
position TeX-style (`H_{2}O`, `x^{2}`), a `<data value>`
that differs from its text appends in parens, a
`<del>`/`<ins datetime>` reads `(changed: ...)` beside
any source, a `<bdo dir=rtl>` direction override is
said in words with source order kept, and
`<cite>`/`<kbd>`/`<wbr>` etc. never split the block. A feed advertised in
`<head>` (`rel=alternate` RSS/Atom) is a `Feed: ...` link,
deduped, and head identity/license/help/next/previous/bookmark/tag/
first/last/up/index/contents links (`rel=me`/`rel=author`/
`rel=license`/`rel=help`/`rel=next`/`rel=prev`/
`rel=bookmark`/`rel=tag`/`rel=first`/`rel=last`/`rel=up`/
`rel=index`/`rel=contents`) surface labelled
the same way —
retiring when the body itself carries the same rel claim
to the same address (a byline, a footer license, body
pagination), so the visible one keeps its place. A
canonical link surfaces only when it claims a different
home host, downgrades to http, or is not a web address
at all; a same-site/`www.`/relative canonical is SEO
plumbing and stays dropped, as do stylesheet and
hreflang alternates. Non-web links are honest: mailto/tel/sms show
their address in the label and in the click overlay,
script/data/blob/file links are labelled not-followed, and
same-page `#fragment` links jump to the section carrying
that `id`/`name` (a missing section is labelled as such).
A literal `<` in text (`3 < 5`) stays text. Meta-refresh redirect stubs are followed when the delay is
near-zero (chain-capped, stub replaced in history, not added
to it); a longer delay stays as a visible "Continue to ..."
link, and same-page auto-reload refreshes are ignored. A
refresh that leaves this site (including via a cross-host
`<base href>`) says `(refresh to a different site: HOST)`,
or `(auto-refresh ...)` when gist would follow it itself;
same-site/`www.` refreshes stay plain.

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
sh tests/check_wayland_poll.sh   # socket-pump + close-exit guards
TOKC=/path/to/tok-lang/tokc.py sh tests/check_close_exit.sh
#   ^ headless stub-shim build of the real main.tok: normal quit
#     exits 0, Wayland connection lost exits nonzero
sh tests/check_http_charset.sh
#   ^ real curl shim vs a local server: the final response's
#     Content-Type (after redirect) reaches the parser;
#     needs libcurl dev headers
```

The harness parses an article-like page (headings, lists, quote,
table, images, video/audio), an HN-like table, and a robustness
page (srcset/picture/lazy images, linked/icon links, quoted
attributes, `<base href>`, empty form controls, meta-refresh
stubs), a forms page (hidden/password/checkbox/radio/
submit/file/select/textarea), a linked-headings page, a
linked-card page (nested button/anchor included), a
forms-read-only page (labels, flags, fieldset, optgroup),
raw-byte charset fixtures, class-hiding/rescue pages,
details/summary pages, HTTP-charset precedence fixtures,
an iframe-embed page, dialog/object/embed pages, table
pages (caption/thead/tfoot/spans/empty cells/link cells/
nested), srcset-robustness and sizes-slot fixtures, a
definition-list page, srcdoc pages (merged essence,
srcdoc-over-src, script-only note, nav links-only,
nested), grouping-indent pages (details/dialog/srcdoc
nesting, unclosed/mismatched/stray closes, card in
details), object-fallback dedupe pages, and a
vanishing-essence page (area/frame/track/meter/progress/
canvas/menu), inline-semantics/trust/fragment pages
(abbr/time/q/del/ins/ruby/feed/mailto/script/missing
section), trust-judgment pages (obfuscated schemes,
non-web scheme labels, host-impersonating link text,
userinfo tricks, backslash/tab URLs, credential
stripping), form-action trust pages (cross-host/
userinfo/script/mail/dialog actions, formaction/
formtarget reroutes), download pages (download=
name vs address extension, double extensions,
query tricks, cross-site names), new-window pages
(target=_blank/named, <base target>, area and
image-only anchors), ping/type/refresh pages
(click-tracking `ping=` named and never sent,
`type=` MIME vs address extension, cross-host
meta-refresh), rel/downgrade/host-shape pages
(`rel=sponsored`/`ugc` said, `nofollow` plain,
https→http downgrade on links/forms/`formaction`/http
`<base>`, punycode/IP/local/onion hosts), port/
malformed-host pages (non-standard and malformed ports,
percent-encoded/underscore/empty-label hosts, mixed-
content image upgrade), hreflang/tracking pages
(declared link language in words, utm/click-id query
parameters named), shortener/redirect-parameter pages
(bit.ly/t.co destination hidden, `?url=`/`?next=`
parameter host named, double-encoded and script
values), numeric-IP host pages (127.1, integer, hex
and octal IP forms, out-of-range and over-long hosts
malformed, trailing-dot same-site plain, homograph
host percent-encoded and said), sensitive-parameter
pages (`?token=`/`?api_key=` and OAuth fragment
parameters named, email-in-address named, lookalikes
plain), top-fragment/typed-address pages (`#`/`#top`
plain, bare domain https, bare local host http,
non-web typed schemes refused), contact-impersonation
pages (mailto/tel text naming a different address or
number), password-form pages (password in a GET form
or sent unencrypted named, POST-to-https plain), and
formmethod pages (submit reroute to GET/POST/dialog
named, reset inert), formenctype pages (multipart/
plain-text form and submit reroutes, GET inert),
password-submit pages (reroute names the password:
GET address, unencrypted send, POST rescue, plain-
text body), image-source pages (shortener/tracking/
1x1/http image captions, CDN plain), rel-identity
pages (rel=me/author hedged, head identity links
surfaced, rel=opener with a new window), text-
fragment pages (`#:~:text=` same/cross-page, range,
malformed), iframe sandbox/allow pages, novalidate
pages, autocomplete-kind pages, referrerpolicy
pages, media/poster-source pages, submit-image
pages, file-accept pages, aria-label-mismatch pages
(screen-reader label vs visible text on links, buttons,
areas and labelled fields; expansions plain), canonical
pages (cross-host claim, same-host suppressed, first
wins), form-association pages (`form=` external/forward/
reassigned/ownerless, password judgment follows the
owner), head-identity dedupe pages (byline retires the
head copy, plain link does not, me+author merge),
text-fragment end-term pages (complete/missing-end/
missing-start/empty-end/multiple passages),
rel-license/help/next/prev/bookmark/tag pages,
accept-charset pages, field-constraint pages
(pattern/min/max/length), page-meta claim pages
(unsafe-url referrer policy, robots noindex/nofollow),
attributionsrc pages, exclusive-details pages,
aria-labelledby/describedby pages (forward refs,
labelledby beats aria-label, invisible vs visible
description, missing refs, select/textarea aria
names), popover pages (marker, indent, manual,
same-name nesting, popovertarget button/input,
missing target), og:title pages (mismatch either
order, suffix-drop plain), head-bookmark pages
(surfaced, retired for a body permalink, kept beside
a plain link), autocomplete=off pages (form and
password field, on/dialog plain), until-found/inert
pages, aria-current/disabled pages, clickable/
editable-section pages, aria toggle-state pages,
aria-haspopup/controls pages, keyboard-shortcut
pages, draggable-section pages, cite-source pages
(blockquote Source link, q/del/ins inline source),
longdesc/crossorigin-credentials pages,
twitter:title pages (mismatch either order,
suffix-drop and og-repeat plain, both share titles
said when they differ from each other), head-tag
pages (surfaced, duplicate merged, retired for a
body tag, kept beside a plain link), span/inline
marker pages (span popover/clickable/editable,
strong clickable, plain span unsplit, hidden inline
formatting dropped), describedby-hidden-ancestor
pages (hidden/display:none/sr-only/aria-hidden
ancestors said, visible and until-found ancestors
plain, mixed ids say the invisible part), noscript pages
(fallback text/links/images under a marker, style-only
head noscript unmarked, hidden noscript dropped, nav
noscript links kept), inline-SVG pages (labelled chart
note with desc/text, SVG links kept, unlabelled icons
dropped, role=img said), ordered-list numbering pages
(start/reversed/value honoured, alpha/roman types said,
zero/negative/wide markers, linked item marker kept),
JSON-feed pages (feed+json kept, plain JSON alternate
dropped), rel first/last/up and external/search/index/
contents pages (head claims surfaced/retired, head
search/external dropped), MathML pages (alttext/TeX
annotation/flattened formula, links kept, phantom and
hidden dropped), declarative shadow-DOM pages (marker,
indent, nested components, plain template dropped),
mark/sub/sup/data pages, capture/datalist pages (camera
said, suggestions said, missing datalist named),
early-connection hint pages (preconnect/dns-prefetch/
prefetch/prerender noted once, preload dropped), and
del/ins-datetime + bdo pages, payment-field pages
(cc-number/cc-csc/cc-exp masked and judged like a
password: GET/http/plain-text/reroutes), invoker-
command pages (commandfor show-modal/close/toggle-
popover, missing/custom named), and autocomplete-kind
pages (one-time-code masked, username/email/tel said),
media autoplay/loop pages, reset/plain button-type
pages, nav/footer landmark-label pages, ismap
server-side image-map pages, usemap client-side
image-map pages, media preload pages, aria-sort
table-header pages, autofocus pages, passkey
(webauthn) field pages, personal-autofill-kind
pages, field keyboard-hint pages, enterkeyhint
pages, autocorrect-off pages, tabindex
keyboard-order pages, translate=no pages,
dir=rtl pages, aria-busy pages, inputmode=none
pages, media download/PiP/no-controls pages,
and malformed pages (literal `<`, entities,
unterminated tag/comment/CDATA, CDATA words, xmp/
plaintext literal markup, nested forms, duplicate
attributes), emits the
tok-ui scene, compiles it, and asserts formatting/media nodes,
image scaling, alt fallback, click targets, URL resolution,
and zero leaf overlaps. 937 checks.

## Layout

- `main.tok` — browser state, event loop, history, URL resolution,
  budgeted image fetch, tokui wrappers
- `gist_parse.tok` — HTML → essence blocks (charset
  transcoding, entities decoded, script/style/nav dropped;
  noscript + inline-SVG essence kept as notes/links)
- `gist_transpile.tok` — blocks → tok-ui scene (reader typography,
  fit-to-window, no overlap)
- `gist_types.tok` — node/doc types
- `wayland_shm_shim.c` — Wayland host: window, input, present
- `curl_shim.c` — libcurl fetch, http/https only
  (redirects included), TLS verification explicit;
  exposes the final response's Content-Type for
  charset precedence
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

## Known gaps / next queue

- Iframe `srcdoc` is parsed and merged inline (depth
  capped at 2, pool-fit checked; deeper or unmergeable
  embeds fall back to the src link or a dim note).
  Details/dialog/srcdoc/object-fallback content is
  indented under its marker, but there is no toggle
  (clicking a summary/dialog marker says so in the
  overlay), and grouping does not apply inside nav chrome
  or a linked card (the card already groups). `sizes=` is
  evaluated against a fixed 840px reference viewport, not
  the live window width.
- `<object>` fallback dedupe compares addresses exactly
  apart from a leading `./` (a `/chart.png` fallback
  beside a relative `chart.png` object both stay —
  essence over dedupe), and a distinct alt beside a
  titled object keeps its duplicate picture. Table spans
  are said in words, not column-aligned; nested tables
  past depth 32 lose the outer row state.
- Fragment jump (same-page click, and cross-page
  after the target loads) matches `id`/`name` on block carriers
  (inner carrier wins over an outer wrapper; an id on a
  bare inline element is not a target); percent-encoded
  and space-padded fragments match for both the label
  and the click. Annotation/id stash is capped
  (12KB side pool): past it, expansions stop appending
  rather than corrupting text.
- Class hiding knows only the utility tokens in
  `class_hides`; a site-defined `.gone {display:none}`
  in dropped CSS stays visible. That is the safe side:
  essence kept over chrome removed.
- Link-trust labels judge absolute, protocol-relative
  and relative destinations (relative against the
  `<base>` host, else the page host): text naming a
  different host (known-TLD/two-letter final label or
  a dotted-quad IP; only `www.` equivalence is forgiven)
  or a userinfo trick gets `(goes to HOST)`, every
  non-web scheme is labelled, and resolved URLs strip
  userinfo. Form actions and formaction reroutes are
  judged the same way. A `download=` link (or link
  text naming a file) whose claimed extension differs
  from the address path's reads `(download name
  report.pdf, but address ends .exe; gist opens it
  here, does not save it)` — gist never saves files,
  and a cross-site download name (ignored by full
  browsers) is said too. `target=_blank`, a named
  target, or `<base target>` reads `(new window in a
  full browser; gist opens it here)`; `_self`/`_top`
  stay plain. Download/target labels ride link, area
  and image-only anchors; a linked card repeats the
  label on its heading/body rows like other trust
  labels. A `ping=` click-tracking address reads
  `(click tracking ping to HOST in a full browser;
  gist does not send it)` (`+N more` for several;
  non-web ping addresses are ignored as full browsers
  ignore them), and a `type=` MIME claim contradicted
  by the address extension reads `(link type says
  application/pdf, but address ends .exe)` — matching,
  generic (`application/octet-stream`), unknown and
  extensionless cases stay plain, since only a positive
  mismatch is claimed.

  `rel=sponsored` reads `(sponsored link)` and
  `rel=ugc` reads `(user-generated link)` (exact
  tokens, area/image-only/card/fragment included;
  `nofollow`/`noopener` stay plain — search-engine
  talk, not reader talk). On an https page, a link,
  form action or `formaction` landing on plain http
  — same-host included, or a relative target re-homed
  by an http `<base>` — reads `(downgrade to
  unencrypted http)`; protocol-relative inherits
  https and stays plain, and an http page has no
  downgrade to name. A destination host that is not
  an ordinary public name says what it is:
  `(punycode host xn--...; check it is the site you
  mean)`, `(percent-encoded host ...)`, `(IP-address
  host ...)`, `(local-network host ...)` for
  localhost/`.local`/single-label hosts,
  `(onion-service host ...; gist cannot reach it
  without Tor)`, `(malformed host ...)` for
  underscore/empty-label/hyphen-edge hosts —
  same-site and text-named hosts stay plain. A
  non-standard port reads `(non-standard port
  8443)` and a malformed one `(malformed port in
  address)` (default ports and the page's own
  host+port stay plain; judged through userinfo,
  IPv6 brackets and a ported `<base>` too). At the
  fetch layer, libcurl is locked to http/https for
  the request and every redirect, TLS verification
  is explicit, and an http image/poster on an https
  page is auto-upgraded to https instead of being
  fetched unencrypted (placeholder if that fails).

  A declared link language is said in words —
  `hreflang="fr-CA"` reads `(in French)` (region
  dropped, common codes named, an unlisted code shown
  as `(hreflang: xx)`, `x-default` as `(default
  language version)`, malformed values plain) — and
  advertising query parameters (`utm_*`, `fbclid`,
  `gclid`, and kin) read `(tracking parameters in
  address)`, once however many there are; ordinary
  parameters stay plain and the address is followed
  as-is (stripping could break a signed link).

  A shortener address (`bit.ly`, `t.co`, and kin,
  subdomains included; lookalikes that merely contain
  the name stay plain) reads `(link shortener HOST;
  real destination hidden)`, and a redirect parameter
  (`?url=`, `?next=`, `?redirect_uri=`, …) that
  decodes — twice if double-encoded — to a different
  host reads `(redirect parameter points to HOST)`;
  same-host and relative values stay plain, a script
  value is named as such. Numeric IP hosts are judged
  in every form browsers accept — `127.1`,
  `2130706433`, `0x7f000001`, `0177.0.0.1` all read
  `(IP-address host ...)` — while an out-of-range
  numeric host (`999.1.1.1`) and an over-long label
  read `(malformed host ...)`; a trailing-dot
  same-site host stays plain, and a raw non-ASCII
  (homograph) host reaches the label percent-encoded
  and said. A sensitive-looking parameter
  (`?password=`, `?api_key=`, `?access_token=`, an
  OAuth `#access_token=` fragment) reads
  `(sensitive-looking parameter in address)` — name
  judged, never the value — and an `?email=` carrying
  an actual address reads `(email address in
  address)`; the address is followed as-is. A
  mailto/tel link whose text names a different
  address or number reads `(address is X, not the
  one in the text)`; a matching one (any case,
  percent-encoded) stays plain. A password field in
  a GET form (the default method) is named at the
  form note — a full browser would put it in the
  address — as is a password that would be sent
  unencrypted; gist submits nothing either way, and
  POST-to-https stays plain. A submit control that
  reroutes the method (`formmethod=get/post/dialog`)
  says so on the button; a reset button's is inert.
  `#` and `#top` are the top of the page, never a
  missing section or a dead click. A typed bare
  domain gets `https://` (never libcurl's silent
  http guess), a typed bare local host
  (`localhost:8080`, `printer.local`, a private IP)
  gets `http://` for dev servers, and a typed
  non-web scheme or spaced phrase is refused with a
  status instead of being fetched.

  A POST form's non-default encoding is said at the
  note — `(fields sent as multipart/form-data ...)`,
  or plain text, which names the password when one is
  present (`(password field sent as plain text ...)`);
  a GET form's `enctype` is inert and plain. A submit
  that reroutes the encoding (`formenctype=`) says so
  on the button, only when it differs from the form's
  (an invalid value is the url-encoded default, as
  browsers read it; under GET/dialog it is inert).
  When a reroute changes a password's fate the button
  names the password specifically: a GET reroute
  (`the password field would go in the address`), an
  http reroute (`password would be sent unencrypted
  via this button`), a POST rescue off a GET form
  (`would not go in the address via this button`), a
  plain-text body (`readable in the body`) — never
  duplicating a warning the form note already gave.
  `novalidate`/`formnovalidate` reads `(validation
  skipped ...)` / `(skips validation ...)` only when
  a required field exists to skip.

  An image source is judged on its caption, since an
  image is fetched silently where a link is followed
  by choice: a shortener source (`(image from link
  shortener HOST; real source hidden)`), tracking
  parameters, an http address on an https page
  (`gist tried https instead`), and a declared 1x1
  (`(1x1 image: likely a tracking pixel)`; it still
  appears). An ordinary cross-host CDN image and a
  signed (token-parameter) image stay plain —
  third-party hosting alone is not an accusation.
  Identity is said hedged: `rel=me` reads `(rel=me:
  claims to be the same person elsewhere)` and
  `rel=author` `(author link)` — the page's claim,
  never a verified identity (gist checks no backlink);
  a head `<link rel=me/author>` surfaces as a labelled
  link, deduped by address, instead of vanishing.
  `rel=opener` with a new-window target reads
  `(rel=opener: the new window can reach back to this
  page ...)`; without one it is inert and plain. A
  text fragment (`#:~:text=hello%20world`) is never a
  missing section: same-page it reads `(text
  fragment: jumps to "hello world"; gist does not
  highlight it)` and the click jumps to the first
  block carrying the quoted text; cross-page it reads
  `(text fragment: jumps to "..." after loading; gist
  does not highlight it)` and the jump happens once
  the target page loads (or the overlay says the
  quoted text was not found). A sandboxed
  iframe embed says so (`(sandboxed in a full
  browser; gist opens it as a page)`, or `shown as
  essence here` for a merged `srcdoc`);
  `sandbox="allow-scripts allow-same-origin"` is
  called out as effectively unsandboxed, and an
  `allow=` list asking for camera/microphone/etc.
  reads `(embed asks for camera, microphone in a
  full browser; gist grants nothing)`.  A current- vs new-password field and a
  one-time-code field say which they are on the field
  itself (`(current password)`, `(new password)`,
  `(one-time code)`), unless already labelled so, as do
  username/email/tel fields; a prefilled one-time code
  is masked like a password. A payment field
  (`autocomplete=cc-number`/`cc-csc`/`cc-exp`) is
  judged like a password field everywhere — GET form,
  unencrypted send, plain-text encoding and submit
  reroutes all name the payment field — and a
  prefilled card number/security code is masked,
  never shown. An invoker-command button
  (`commandfor` + `command=show-modal`/`close`/
  `toggle-popover`/...) says what it would open or
  close, and a target naming no element is said, and
  a file field says what it accepts (`(accepts
  .pdf,.docx)`, `; multiple files`). A file field with
  `capture` says it would open the camera (front/rear
  when named), and an input's `list=` suggestions are
  said on the field (`(suggestions: Paris, Lyon,
  Nice)`), forward references included; a `list=`
  naming no datalist on the page is said. A page
  asking the browser to connect, look up, fetch or
  render another address before any click
  (`rel=preconnect`/`dns-prefetch`/`prefetch`/
  `prerender`) gets a dim `Early ...; gist does not`
  note, duplicates merged and capped; `preload`
  plumbing stays dropped. Media that would start
  itself says so on its placeholder (`(autoplays
  muted and loops in a full browser; gist does not
  play it)`), a reset/plain button says it is not a
  submit button when its label does not, a nav/footer
  `aria-label` (Breadcrumb, Pagination) is a dim
  `Navigation: ...` note before its links, and a
  linked `ismap` image says a full browser would
  send click coordinates where gist follows the
  link plainly, and a `usemap` image says its
  clickable areas are plain links on the page.
  Media with `preload=auto`/`metadata` says a full
  browser would fetch (its metadata) before any
  click where gist preloads nothing; `preload=
  none` stays plain. A table header's `aria-sort`
  is said in words (`(sorted ascending)`,
  `(sortable, not sorted)`); a `td` carrying it
  stays plain. An `autofocus` field/button/select
  says a full browser would focus it on load where
  gist moves no focus, and a passkey field
  (`autocomplete="username webauthn"`) says gist
  cannot use the passkey sign-in it would offer.
  Personal autofill kinds (street address, postal
  code, date of birth) are said on the field unless
  already labelled, as are `spellcheck="false"`,
  `autocapitalize="off"` and the `inputmode`
  on-screen keyboard kind.
  `referrerpolicy="unsafe-url"` on a cross-host link,
  area, image or embed reads `(sends the full page
  address as referrer in a full browser; gist sends
  no referrer)`; same-host and strict policies stay
  plain.

  An `aria-label` that tells screen readers something
  the visible text does not — neither containing the
  other — reads `(screen-reader label: "...")` on the
  link, button, area or labelled field; an aria-label
  that merely expands the visible words, icon-only
  text, and a `title` tooltip stay plain. A canonical
  claim pointing at another host reads `(page claims
  its real home is on HOST)` beside the `Canonical:`
  link; the first canonical wins. A control belonging
  to a form it is not nested in (`form="id"`, forward
  references and reassignment included) reads
  `(belongs to form: /action)`, and password/required
  judgments follow that owner; a `form=` naming no
  form on the page reads `(form= names no form on this
  page; not part of any form in a full browser)` and
  its submit reroutes are inert. Naming its own form
  stays plain. `rel=license`/`rel=help`/`rel=next`/
  `rel=prev`/`rel=bookmark`/`rel=tag` read `(license
  link)` / `(help link)` / `(next page)` / `(previous
  page)` / `(permalink)` / `(tag link)`, head-only ones
  surfacing like identity links. A form asking for a
  non-UTF-8 submission encoding reads `(page asks for
  fields in iso-8859-1 encoding in a full browser;
  gist submits nothing)`; UTF-8 only and dialog forms
  stay plain. Field constraints a full browser would
  enforce are said on the field (`(pattern: [0-9]{4};
  at most 4 characters)`, `(min 1; max 10)`). A
  page-level `<meta name="referrer" content=
  "unsafe-url">` and a robots `noindex`/`nofollow`
  ask are dim notes where declared. An
  `attributionsrc` link or image reads `(attribution
  reporting in a full browser; gist does not register
  it)`. A named `<details>` group reads `(exclusive
  group in a full browser; gist shows all)` on each
  summary, since gist never closes a section. A
  same-page text-fragment range is checked against
  the page: a missing start or a range end that does
  not follow its start is said instead of promising a
  jump, an empty end term is malformed, several
  quoted passages say gist jumps to the first only,
  and a cross-page range end is verified on landing
  in the overlay.

  `aria-labelledby` is resolved against the page as
  sent (forward references included) and beats
  `aria-label` as the screen-reader name, on links,
  buttons, areas, inputs, `<select>` and `<textarea>`
  alike; a mismatch with the visible words reads
  `(screen-reader label: "...")`, an expansion stays
  plain, and a visible `<label>` is kept as the field
  prefix, never silently replaced by the aria name.
  An `aria-describedby` pointing at invisible text
  (hidden/`sr-only`, including through a hidden,
  `display:none`, `sr-only` or `aria-hidden`
  ancestor) reads `(screen-reader
  description: "...")`; a visible description is
  already read and stays plain, as does one inside
  `hidden="until-found"` (gist shows it inline).
  With several ids, only the invisible part is
  said. An aria reference
  naming no element on the page is said. State shown
  only by styling is said in words too:
  `aria-current` (`(current page)` / `(current
  step)` / …), `aria-disabled` (`(marked disabled
  for screen readers)`), and toggle/expanded/
  checked/selected state (`(toggle pressed)`,
  `(collapsed)`, `(partly checked)`, `(selected)`).
  An `og:title` telling a different story from the
  visible `<title>` reads `(shared as "...")` beside
  the title (or a dim share-title note when the meta
  comes after the title); merely dropping the site
  suffix stays plain. A `twitter:title` (the
  X/Twitter card title, `name=` or `property=`) is
  judged the same way as a fallback share title
  (`(shared as "..." via twitter:title)`): a plain
  og:title does not silence a differing
  twitter:title, one merely repeating og:title is
  said once, and two share titles that differ from
  each other are both said. A form asking
  `autocomplete="off"` reads `(page asks browsers
  not to autofill this form; gist stores nothing)` —
  hedged, since browsers may ignore the ask — and a
  password field asking the same says `(page asks
  no autofill)`. A popup a button opens
  (`aria-haspopup`) and an `aria-controls` naming
  nothing are said, as are keyboard shortcuts
  (`aria-keyshortcuts` / `accesskey`; gist binds
  neither). A `cite=` source on a blockquote
  surfaces as a `Source:` link after the quote
  (inline `(source: ...)` for `<q>`/`<del>`/`<ins>`),
  an image `longdesc` appears as a `Long
  description:` link, and an image with
  `crossorigin="use-credentials"` says a full
  browser would fetch it with credentials and gist
  sends none; anonymous CORS stays plain. An
  `enterkeyhint` says what a full browser labels
  the on-screen enter key (`(enter key labelled
  Search in a full browser)`), `autocorrect="off"`
  says `(autocorrect off in a full browser)`, and
  keyboard order is said where the page changes
  it: a positive `tabindex` reads `(jumped ahead
  in keyboard order in a full browser)` and a
  negative one on a link/button/field reads
  `(removed from keyboard order in a full
  browser)`; `tabindex="0"` stays plain.
  `translate="no"` reads `(marked do-not-translate
  in a full browser)`, `dir="rtl"` on a link or
  field reads `(right-to-left in a full browser)`
  (`dir="ltr"` plain), and `aria-busy="true"`
  reads `(marked busy/updating for screen
  readers; gist shows a static page)`.
  `inputmode="none"` reads `(no on-screen
  keyboard in a full browser)`. Media that asks
  to withhold saving reads `(page asks a full
  browser to withhold download)`
  (`controlslist="nodownload"`) and
  `disablepictureinpicture` reads
  `(picture-in-picture disabled in a full
  browser)`; media with no `controls` reads
  `(no play controls in a full browser)`.

## Licence

GPL-3.0-or-later (see LICENSE). Dependencies keep their own licences.
