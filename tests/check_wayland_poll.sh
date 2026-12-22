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
if [ "$fail" -eq 0 ]; then echo "PASS wayland poll regression"; fi
exit "$fail"
