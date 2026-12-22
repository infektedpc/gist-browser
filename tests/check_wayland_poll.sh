#!/bin/sh
# Regression: gist froze greyed-out because wl_host_poll_event_raw
# only called wl_display_dispatch_pending, which never reads the
# display fd -- input sat unread and xdg ping was never ponged.
# The harness cannot drive a compositor, so assert statically that
# the shim pumps the socket properly. Run from repo root.
set -eu
shim=wayland_shm_shim.c
fail=0
for sym in wl_display_prepare_read wl_display_read_events \
           wl_display_cancel_read wl_display_get_fd 'poll(&pfd'; do
  if ! grep -q "$sym" "$shim"; then
    echo "FAIL shim missing $sym"
    fail=1
  fi
done
if grep -q 'usleep(16000)' "$shim"; then
  echo "FAIL shim still sleeps instead of polling the display fd"
  fail=1
fi
if ! grep -q 'pump_display' "$shim"; then
  echo "FAIL pump_display missing"
  fail=1
fi
# Secondary freeze guards
grep -q 'gist_http_set_timeout' curl_shim.c || { echo "FAIL timeout setter missing"; fail=1; }
grep -q 'gist_http_set_timeout(2)' main.tok || { echo "FAIL image timeout not set"; fail=1; }
grep -q 'len(rows) % (w \* 4)' main.tok || { echo "FAIL partial-row guard missing"; fail=1; }
# Close-exit guards (Erin 2026-12-21: normal close read as FAILED):
# explicit exit(0) after shutdown, SIGPIPE ignored, disconnect is
# its own event (never a clean quit), shutdown flushes only a
# healthy display. Behavioural proof: tests/check_close_exit.sh.
grep -q 'exit(0)' main.tok || { echo "FAIL explicit exit(0) on normal close missing"; fail=1; }
grep -q 'signal(SIGPIPE, SIG_IGN)' "$shim" || { echo "FAIL SIGPIPE not ignored"; fail=1; }
grep -q 'EV_DISCONNECT' "$shim" || { echo "FAIL disconnect event missing"; fail=1; }
grep -q 'wl_display_get_error' "$shim" || { echo "FAIL shutdown flush not guarded"; fail=1; }
# HTTP charset guards: shim exposes final Content-Type,
# main reads it before image fetches and hands it to parser.
grep -q 'CURLINFO_CONTENT_TYPE' curl_shim.c || { echo "FAIL content-type not captured"; fail=1; }
grep -q 'gist_http_content_type' main.tok || { echo "FAIL main does not read content-type"; fail=1; }
grep -q 'parse_gist_http' main.tok || { echo "FAIL main does not pass http charset"; fail=1; }
# Fetch trust guards: web protocols only (redirects too),
# TLS verification explicit, mixed-content images upgraded.
grep -q 'CURLOPT_PROTOCOLS_STR, "http,https"' curl_shim.c || { echo "FAIL curl protocols not locked to http,https"; fail=1; }
grep -q 'CURLOPT_REDIR_PROTOCOLS_STR, "http,https"' curl_shim.c || { echo "FAIL curl redirect protocols not locked"; fail=1; }
grep -q 'CURLOPT_SSL_VERIFYPEER, 1L' curl_shim.c || { echo "FAIL TLS peer verify not explicit"; fail=1; }
grep -q 'upgrade_mixed_image_url' main.tok || { echo "FAIL mixed-content image upgrade missing"; fail=1; }
if [ "$fail" -eq 0 ]; then echo "PASS wayland poll regression"; fi
exit "$fail"
