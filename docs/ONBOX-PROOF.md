# gist on-box proof checklist

Sandbox-proven is not box-proven. After pulling + rebuilding on
Joel's box (`erin.sh gist pull`, `erin.sh gist build`), check:

## Close verdict (2026-12-21 false FAILED)
1. `erin.sh gist run -- https://example.com`
2. Close with the red ring (top-right). Last line must read
   `COMPLETED SUCCESS!!! — gist run (exit 0, ...)`.
3. Run again, close from the compositor (taskbar/dock close or
   Alt-F4). Same SUCCESS verdict expected.
4. If either still says FAILED, the verdict now shows the real
   exit code (e.g. 139 segfault, 141 SIGPIPE, 143 terminated) —
   photo that line; it names the mechanism.

## Forms / linked headings / charsets (13f5656)
1. A page with a form (e.g. a search page): hidden inputs must
   not show; select + textarea render as controls; clicking a
   control says forms are read-only (status overlay), no crash.
2. A page whose headings are links: heading size kept, click
   follows the link.
3. A non-UTF-8 page (legacy charset): text readable, no mojibake
   blocks, links still clickable.

## Freeze guards (13f5656)
1. Image-heavy article: window stays responsive (no grey-out),
   images fill in while scrolling, links clickable throughout.
2. Resize/maximize mid-load: frame repaints at the new size, no
   stale stretched frame left up.

## Linked cards + forms read-only (local, unpushed)
1. A listing page whose stories are `<a>`-wrapped cards
   (heading + summary + thumbnail): each story is ONE card,
   heading blue with `>`, and clicking the thumbnail, body
   text, or card padding follows the story link. No stray
   href-as-text row above the card.
2. A card containing a button/inner link: the button/inner
   link keeps its own action (button says forms read-only),
   the rest of the card still follows the card link.
3. A form page: dim `Form (read-only...)` note first;
   filled fields show their value (password only stars),
   empty fields dim placeholder, labels sit with their
   fields, disabled/readonly/required said in words,
   select shows chosen + option count. Clicking any field
   says forms are read-only; nothing submits.

## Dialog/object/embed + tables + srcset (local, unpushed)
1. A page with a cookie/modal `<dialog>`: bold blue
   `Dialog: ... (closed)` marker, its text/links/forms shown
   inline below it, links clickable; clicking the marker
   says dialogs are shown inline. Nothing silently missing.
2. A page embedding a PDF (`<object>`/`<embed>`): labelled
   `Embedded object: ... (application/pdf)` link, click
   follows it; an embedded picture shows as a downscaled
   image, not a link.
3. A data table (e.g. Wikipedia infobox/stats): caption bold,
   header row bold blue, body rows plain readable (not dim),
   footer dim if present; wide/tall cells say `(3 cols)` /
   `(2 rows)`; story/link cells clickable, rest of row intact.
4. An image-heavy page with CDN srcset (comma transform
   URLs): images load (downscaled), no broken placeholders
   where the site offered a real file.

## Srcdoc + definition lists + sizes (local, unpushed)
1. A page with an inline `srcdoc` embed (many widget/
   consent embeds): dim `Embedded page (inline: ...)`
   marker, then its heading/text/links/images shown in
   the page, links clickable. A script-only embed still
   says `(inline content, not shown)`; nothing blank.
2. A glossary/FAQ page using `<dl>`: each term bold,
   its definition indented under it, multiple definitions
   each on their own indented line, links inside
   definitions clickable.
3. An image page with `sizes=` thumbnails (galleries,
   cards): thumbnails load fast and look right-sized
   (not postage stamps, not blurry heroes); hero images
   still fill the column.

## Grouping indent + object dedupe + vanishing essence (local, unpushed)
1. A FAQ/accordion page (`<details>`): each summary at the
   left edge, its content indented under it; a details
   inside a details indents twice. Same for a dialog and
   an inline `srcdoc` embed: marker at the edge, content
   indented. Text after the group returns to the edge.
2. A page embedding a chart via `<object>` with an `<img>`
   fallback of the same picture: the picture shows ONCE.
   Distinct fallback text shows indented under the object;
   a PDF object with a "Download..." fallback link keeps
   that link clickable.
3. An old image-map/frameset page, a video with captions,
   a dashboard with meters/progress bars, a canvas chart:
   area/frame/caption links appear and click through,
   `Meter: ... (0.7 of 1)`-style lines show the values,
   and the canvas is noted `(not shown)` or its fallback
   text shows — no silent holes.

## Inline semantics + trust + fragments (local, unpushed)
1. An article with abbreviations/dates/quotes/prices:
   `WHO (World Health Organization)`, `Tuesday (2026-12-22)`,
   quoted `<q>` text, and a struck price labelled
   `[struck: $10]` — none of it silently plain.
2. A page whose head advertises an RSS/Atom feed: a
   `Feed: ...` link appears once; clicking follows it.
3. Contact links: `Email us (erin@example.com)` /
   `Call (+1-555-0100)` in the label; clicking says
   `Not followed by gist: mailto:...`, never a dead click.
   A `javascript:` link is labelled `(script link, not
   followed)` and clicking says gist never runs JavaScript.
4. A long article with a table of contents (Wikipedia):
   clicking a `#section` link jumps to that heading;
   a link to a missing section is labelled
   `(no such section)` and clicking says so.
5. Text with `3 < 5` renders whole, not truncated at `>`.

## Trust judgment + malformed round 3 (local, unpushed)
1. A page with `ftp:`/`magnet:`/`view-source:` links:
   each is labelled `(not a web link)`; a `javascript:`
   link (even space/tab/entity-obfuscated) reads
   `(script link, not followed)` and clicking says gist
   never runs JavaScript — no dead or lying clicks.
2. A link whose text is a domain but which points
   elsewhere (or hides behind `bank.com@evil.example`
   userinfo) reads `bank.com (goes to evil.example)`;
   a matching `www.` host and a `report.pdf` filename
   link stay unlabelled. Following a credentialed URL
   lands on the real host with no credentials sent.
3. A table-of-contents link with a percent-encoded
   fragment (`#sec%2D2`) is NOT labelled missing and
   jumps to its heading.
4. An XML-ish/CDATA or old `<xmp>`/`<plaintext>` page:
   the words show (xmp/plaintext as literal code), no
   `]]>` marker leaks; a page with a nested `<form>`
   shows one form note with the outer action.
5. A relative link whose text is another domain
   (`bank.example.com` -> `/login` on example.com)
   reads `bank.example.com (goes to example.com)`.

## Form-action / download / new-window trust (local, unpushed)
1. A form whose action points at another site (many
   newsletter/search embeds): the dim note reads
   `Form (read-only[, POST]): https://... (goes to
   HOST)`; a same-site form stays plain, a form with
   no action reads `(this page)`, and clicking fields
   still only says forms are read-only.
2. A page with a download link: it reads `(download:
   NAME; gist opens it here, does not save it)`, and
   clicking opens it in gist — nothing is saved to
   disk. A link whose text or download name says
   `.pdf` but whose address ends `.exe` (or similar)
   calls the mismatch out in the label.
3. A link that would open a new tab/window in a full
   browser (`target=_blank`, common on external
   links) reads `(new window in a full browser; gist
   opens it here)`; clicking replaces the page in
   gist, as the label said. Ordinary links stay plain.

## Ping / link-type / refresh trust (local, unpushed)
1. A tracked outbound link (news/social share links often
   carry `ping=`): the label reads `(click tracking ping
   to HOST in a full browser; gist does not send it)`;
   clicking follows the link in gist and sends no ping.
   Ordinary links stay plain.
2. A download-ish link whose `type=` claims one format
   while the address ends in another (e.g. type PDF,
   address `.exe`): the label calls it out as `(link type
   says application/pdf, but address ends .exe)`. A
   matching type stays plain.
3. A redirect stub page that refreshes to another site:
   the `Continue to ...` link reads `(refresh to a
   different site: HOST)`, or `(auto-refresh ...)` for a
   near-zero delay gist follows itself. A same-site
   refresh stays plain. Photo any label that wraps badly
   or names the wrong host.

## Sponsored / downgrade / host-shape / port (local, unpushed)
1. A page with affiliate/ad links (`rel=sponsored`,
   common on deal/review pages): the label reads
   `(sponsored link)`; a comment-section link with
   `rel=ugc` reads `(user-generated link)`. Ordinary
   and `nofollow` links stay plain.
2. On an https page, a link (or form) pointing at
   plain `http://` — even the same site — reads
   `(downgrade to unencrypted http)`. Https and
   relative links stay plain.
3. A link to a bare IP, `localhost`/`.local`/
   single-name host, `xn--` punycode host, or a
   non-standard port (`:8443`) names that shape in
   the label; an ordinary cross-site link and a
   same-site link stay plain. Photo any label that
   wraps badly or names the wrong host/port.
4. An https article whose images are `http://`:
   images still load (upgraded to https) or show
   their alt placeholder — never a hang. A redirect
   chain ending off-web (file/ftp) must fail with
   the error overlay, not fetch it.

## Hreflang / tracking parameters (local, unpushed)
1. A language switcher: each link says its language
   in words (`(in French)`), not just a flag/code.
2. A shared/newsletter link carrying `utm_...` or
   `fbclid=...` reads `(tracking parameters in
   address)`; an ordinary search/pagination link
   stays plain, and clicking still follows the
   address as-is.

## Shortener / redirect / sensitive parameters (local, unpushed)
1. A page with a `bit.ly`/`t.co` link (social posts,
   deal pages): the label reads `(link shortener
   bit.ly; real destination hidden)`. An ordinary
   cross-site link stays plain.
2. An outbound/login link carrying `?url=` or
   `?next=` to another site: the label reads
   `(redirect parameter points to HOST)`. A
   same-site `?next=/dashboard` stays plain.
3. A password-reset or shared link carrying
   `?token=`/`?api_key=`: the label reads
   `(sensitive-looking parameter in address)`; an
   unsubscribe link with `?email=` reads `(email
   address in address)`. Clicking still follows the
   address as-is.

## Numeric-IP / homograph hosts (local, unpushed)
1. Links to `127.1`, a bare integer address, or a
   hex/octal address read `(IP-address host ...)`,
   not a plain name. A `999.1.1.1`-style address
   reads `(malformed host ...)`.
2. A link whose host mixes lookalike letters from
   another alphabet reads `(percent-encoded host
   ...; check it is the site you mean)`.

## Top link / typed address (local, unpushed)
1. A "Back to top" `#` or `#top` link: no
   `(no such section)` label, and clicking it
   scrolls to the top with a `Jumped to top`
   overlay — never "not a web address".
2. Type a bare domain (`example.com`) in the URL
   bar, Enter: it loads over https and the bar
   shows the full `https://` address. Type
   `localhost:8080` (or another local host): it
   loads over http. Type `file:///etc/passwd` or a
   spaced phrase: refused with `That is not a web
   address gist can follow`, nothing fetched.

## Contact impersonation / password forms (local, unpushed)
1. An email link whose text is one address but
   which points at another reads `(address is X,
   not the one in the text)`; same for a phone
   link whose number differs from its text.
2. A login form with no `method=` (GET) and a
   password field: the form note names it
   (`password field in a GET form...`). A password
   form posting to `http://` names the unencrypted
   send. A POST-to-https login form stays plain.
3. A submit button with `formmethod="get"` on a
   POST form reads `(sends as GET: ...)` on the
   button itself.

## Formenctype / password submit / image source (local, unpushed)
1. An upload form (`enctype="multipart/form-data"`): the
   note says `(fields sent as multipart/form-data ...)`.
   A `text/plain` form with a password says the password
   would be sent as plain text. A plain POST login form
   stays plain.
2. A POST login form whose Sign-in button reroutes to
   GET (`formmethod="get"`): the button itself says the
   password field would go in the address. A button
   rerouting to an `http://` address says the password
   would be sent unencrypted via that button.
3. A page with a 1x1 tracking pixel, a `bit.ly` image, or
   an image address carrying `utm_...`: the caption/
   placeholder names it (`(1x1 image: likely a tracking
   pixel)` etc.). Ordinary CDN photos stay plain, still
   downscaled, never dropped.

## Rel identity / text fragment / embed trust (local, unpushed)
1. A personal site with `rel="me"` links (Mastodon etc.):
   each reads `(rel=me: claims to be the same person
   elsewhere)` — a claim, not verified. A head-only
   identity link appears as a labelled link too.
2. A shared link ending `#:~:text=...` on the same page:
   the label quotes the text, clicking jumps to the
   block carrying it with a `Jumped to quoted text`
   overlay (no highlight). It must never read
   `(no such section)`.
3. A sandboxed widget embed: the `Embedded: ...` link
   says `(sandboxed in a full browser; gist opens it as
   a page)`. An embed asking for camera/microphone
   names the ask; clicking grants nothing.
4. A form with `novalidate` and a required field: the
   note says validation is skipped in a full browser.

## Autocomplete kind / referrerpolicy (local, unpushed)
1. A change-password form: the field says `(new
   password)`; a login form says `(current password)`;
   a verification-code field says `(one-time code)`.
2. A cross-site link/image/embed carrying
   `referrerpolicy="unsafe-url"`: the label says it
   sends the full page address as referrer in a full
   browser and gist sends no referrer. Ordinary links
   stay plain.

## Media source / submit image / cross-page text fragment (local, unpushed)
1. A video whose source is a shortener or whose poster
   address carries `utm_...`: the `[video]` label names
   it. An ordinary CDN video/poster stays plain.
2. A search form with an image submit button: the
   picture shows (downscaled) above its button row;
   clicking it says forms are read-only.
3. A link to another page ending `#:~:text=...`: after
   the page loads it lands on the block carrying the
   quoted text with a `Jumped to quoted text` overlay,
   or says the quoted text was not found.
5. A cross-page `#section` link lands on that section
   after loading (`Jumped to section`), or says
   `No such section on that page`.
6. A file-upload field says what it accepts
   (`Choose file: doc (accepts .pdf,.docx)`).

## Aria / canonical / form= / head dedupe (local, unpushed)
1. A "Click here" link whose aria-label says something
   else: the label adds `(screen-reader label: "...")`.
   A "Read more" link whose aria-label expands it stays
   plain. Same for a mismatched button/field label.
2. A syndicated article whose canonical points at
   another site: a `Canonical: https://... (page claims
   its real home is on HOST)` link appears and clicks
   through. An ordinary same-site canonical shows
   nothing extra.
3. A form whose submit button/fields sit outside the
   `<form>` (`form="..."`, common in app toolbars):
   each says `(belongs to form: /action)`, and a GET
   reroute still names the password. A control naming
   a missing form says it is part of no form.
4. An article with a byline author link: the author
   link appears once, at the byline — no duplicate
   head identity link at the top. A head-only license/
   help/next link still appears, labelled.

## Text-fragment end / license-help / accept-charset (local, unpushed)
1. A shared link ending `#:~:text=start,end` on the
   same page: clicking jumps to the start; if the end
   words are not on the page the label and overlay say
   the range end was not found. A cross-page range
   lands the same way after loading.
2. A page with a CC license link and a help link:
   each reads `(license link)` / `(help link)`;
   pagination reads `(next page)` / `(previous page)`.
3. A legacy form with `accept-charset="iso-8859-1"`:
   the form note says the page asks for fields in that
   encoding. A UTF-8 form note stays plain.
4. A PIN/quantity field with pattern/min/max/length
   limits: the limits are said on the field.
5. A draft page with robots `noindex` or an unsafe-url
   referrer policy: a dim note says so near the top;
   the page still shows. An ad link/image with
   `attributionsrc` names the attribution reporting.
6. An FAQ accordion (`<details name="faq">`): every
   answer shows, each summary says it is an exclusive
   group in a full browser.

## Aria refs / popover / og:title / bookmark / autocomplete (local, unpushed)
1. A button/link whose `aria-labelledby` names other
   text (common in app toolbars): the label adds
   `(screen-reader label: "...")` when it differs
   from the visible words; an expanding label stays
   plain. A field with a hidden/`sr-only`
   `aria-describedby` hint says
   `(screen-reader description: "...")`; a visible
   hint is not repeated. A select/textarea keeps its
   visible label as the prefix.
2. A page with a popover menu: bold blue
   `Popover: ... (closed in a full browser; gist
   shows it inline)` marker, menu text/links indented
   under it and clickable; the Menu button says it
   toggles a popover. Clicking the marker says
   popovers are shown inline. Nothing silently lost.
3. An article whose share title differs from its
   page title: the title line adds `(shared as
   "...")`. An ordinary article (og:title just
   dropping the site name) shows nothing extra.
4. A blog post with a head permalink: a
   `Permalink: ... (permalink)` link appears once;
   if the post body already carries the permalink,
   it appears there instead, not twice.
5. A login form with `autocomplete="off"`: the form
   note says the page asks browsers not to autofill
   and gist stores nothing; the password field says
   `(page asks no autofill)`. Nothing is stored.
6. A `hidden="until-found"` archive section and an
   inert background section: each is marked and
   shown, links clickable; plain hidden content
   still does not show. A script-clickable card and
   a contenteditable draft are marked as such, with
   links inside the card still working. A nav item
   for the current page reads `(current page)`.
7. A menu button (`aria-haspopup`) says it has a
   menu popup; a button with a keyboard shortcut
   says the shortcut and that gist does not bind it.
   A draggable card is marked draggable. A quoted
   article with a `cite=` source shows a clickable
   `Source:` link after the quote; an image with a
   long description shows a `Long description:`
   link, and a credentialed image says gist sends
   no credentials.

## Twitter title / head tag / span markers / describedby ancestor (local, unpushed)
1. An article shared with a different X/Twitter card
   title (`twitter:title`): the title line adds
   `(shared as "..." via twitter:title)`. An ordinary
   article (twitter:title just dropping the site name,
   or repeating og:title) shows nothing extra; if
   og:title and twitter:title differ from each other,
   both are said.
2. A blog post whose tags are declared only in the
   head (`<link rel="tag">`): a `Tag: ... (tag link)`
   link appears per tag and clicks through; if the
   post body already carries the same tag link, it
   appears there instead, not twice.
3. A page with a span popover menu or a clickable
   span/strong card: bold blue `Popover: ...` /
   `Clickable section: ...` marker, its text/links
   indented under it and clickable, text after it
   back at the edge. A plain span inside a paragraph
   must not split the paragraph, and hidden bold
   text must not show.
4. A form field whose hint sits inside a hidden or
   sr-only container (`aria-describedby`): the field
   says `(screen-reader description: "...")`. A
   visible hint is not repeated.

## Noscript / inline SVG / ordered-list numbering (local, unpushed)
1. A page with a `<noscript>` fallback (e.g. a video or
   app page saying "enable JavaScript" with a plain link):
   dim `No-JavaScript content ...` marker, the fallback
   text/link/image indented under it and clickable.
   Clicking the marker says it is shown inline. An
   ordinary page whose head noscript only loads a
   stylesheet shows no marker and no extra rows.
2. A page with an inline SVG chart/map (labelled, with
   axis text or clickable regions): an `Inline image:
   ... (not shown; text: ...)` note naming it, and any
   links inside the SVG appear as real clickable links.
   Pages full of unlabelled SVG icons show no icon-noise
   rows; text after the chart reads normally.
3. A ranked/countdown list (`<ol reversed>` or
   `start=` mid-list, lettered/roman steps): markers
   match the page's own numbering (10, 9, 8… / a. b. c. /
   iv. v.), never silently renumbered from 1. A list item
   that is itself a link keeps its number on the link.
4. A blog offering only a JSON Feed
   (`application/feed+json`): a `Feed: ...` link appears
   like an RSS/Atom feed; an `application/json` API
   alternate stays dropped.

## Rel nav / MathML / shadow DOM / inline + form essence (local, unpushed)
1. A paginated/docs page: first/last/up/index/contents
   links say `(first page)` / `(last page)` / `(up one
   level)` / `(index link)` / `(contents link)`; a
   head-only claim appears once at the top, and a body
   claim to the same address replaces it. An external
   or search link says `(external link)` / `(search
   link)`.
2. An article with a formula (Wikipedia maths): a
   `Formula: ...` line in reading order (or the
   author's alttext), links inside clickable, text
   after it normal. No jumbled symbol soup.
3. A page built from web components: each component's
   content shows under a bold blue `Component content
   ...` marker, indented, links clickable; clicking
   the marker says component content is shown inline.
   Nothing silently missing where a component sits.
4. Highlighted text reads `[highlighted: ...]`,
   water reads `H_{2}O`, a struck price with a date
   reads `(changed: ...)`.
5. A photo-upload field with `capture` says it would
   open the camera; a city field with suggestions
   lists them on the field. Clicking either still
   only says forms are read-only.
6. A page with preconnect/prefetch hints: dim
   `Early connection/fetch ...; gist does not` notes
   near the top, each address once. Ordinary pages
   show none.
7. A checkout form: card fields say `(card number)` /
   `(card security code)`, any prefilled card value
   shows only stars, and a GET or http checkout form
   names the payment field at the form note. A
   settings button using `commandfor` says it opens
   a dialog; the dialog content shows inline.
8. A hero video that autoplays muted on loop: its
   placeholder says so and nothing plays. A breadcrumb
   nav is headed `Navigation: Breadcrumb`; a Clear
   reset button and a plain button say they are not
   submit buttons.
9. A page with a clickable-regions image (`usemap`):
   its caption says the areas are plain links, and
   each area link is clickable. A video with
   `preload=auto` says a full browser would preload
   it and gist does not. A sortable data table's
   header says `(sorted ascending)` (or descending /
   sortable, not sorted) in words. A search page
   whose field has `autofocus` says so on the field
   and does not jump; a login page offering passkey
   sign-in (`webauthn`) says gist cannot use it.
   A join/checkout form's street/postal/birth-date
   fields say their autofill kind; a coupon field
   with spellcheck off and a decimal amount field
   say their keyboard hints in words.
10. A search field with `enterkeyhint="search"`
    says `(enter key labelled Search in a full
    browser)`; a coupon field with
    `autocorrect="off"` says so in words. A page
    whose first link carries a positive
    `tabindex` says it jumped ahead in keyboard
    order, and a link/field with
    `tabindex="-1"` says it was removed from
    keyboard order; ordinary links say neither.
11. A brand link marked `translate="no"` says
    `(marked do-not-translate in a full
    browser)`, a Hebrew/Arabic link or field
    with `dir="rtl"` says `(right-to-left in a
    full browser)`, and a Saving button with
    `aria-busy="true"` says it is marked
    busy/updating for screen readers while gist
    shows a static page. Plain links/fields on
    the same page carry none of these notes.
12. A PIN-pad field with `inputmode="none"` says
    `(no on-screen keyboard in a full browser)`.
    A movie whose player withholds download /
    picture-in-picture says so on its placeholder,
    and an audio clip with no controls says
    `(no play controls in a full browser)` while
    still appearing as a placeholder link; a
    controlled video carries no such note.
