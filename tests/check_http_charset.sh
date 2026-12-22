#!/bin/sh
# Regression: the HTTP Content-Type charset must reach the
# parser (BOM > HTTP > meta > sniff). The render harness
# proves the parser half; this proves the curl shim half
# against a local server: the header of the FINAL response
# after a redirect is the one exposed. Needs libcurl dev
# headers (present on Joel's box; the sandbox lacks them, so
# there this script is expected to fail at compile, loudly).
# Run from repo root.
set -eu
cc="${CC:-clang}"
tmp="$(mktemp -d)"
trap 'kill "$srv" 2>/dev/null || true; rm -rf "$tmp"' EXIT

python3 - "$tmp/port" <<'PY' &
import http.server, sys
class H(http.server.BaseHTTPRequestHandler):
    def do_GET(self):
        if self.path == "/redir":
            self.send_response(302)
            self.send_header("Location", "/page")
            self.send_header("Content-Type", "text/html; charset=utf-8")
            self.end_headers()
        else:
            body = b"<meta charset=utf-8><p>page</p>"
            self.send_response(200)
            self.send_header("Content-Type",
                             "text/html; charset=windows-1251")
            self.send_header("Content-Length", str(len(body)))
            self.end_headers()
            self.wfile.write(body)
    def log_message(self, *a):
        pass
srv = http.server.HTTPServer(("127.0.0.1", 0), H)
open(sys.argv[1], "w").write(str(srv.server_address[1]))
srv.serve_forever()
PY
srv=$!
for i in 1 2 3 4 5 6 7 8 9 10; do
    [ -s "$tmp/port" ] && break
    sleep 1
done
port="$(cat "$tmp/port")"

"$cc" curl_shim.c tests/http_charset_driver.c -o "$tmp/driver" -lcurl
out="$("$tmp/driver" "http://127.0.0.1:$port/redir" 2>/dev/null)"
echo "$out"
case "$out" in
    *"content-type=text/html; charset=windows-1251"*)
        echo "PASS http content-type exposed (final response)" ;;
    *)
        echo "FAIL http content-type not exposed as final response header"
        exit 1 ;;
esac
