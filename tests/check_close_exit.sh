#!/bin/sh
# Regression: closing gist normally made erin.sh print
# COMPLETELY FAILED though nothing was wrong (Erin, 2026-12-21).
# The render harness cannot drive a compositor, so compile the
# real main.tok against stub shims (tests/close_exit_stub.c) and
# assert the exit codes Erin/erin.sh actually see:
#   normal quit (red O / compositor close)  -> exit 0
#   Wayland connection lost                 -> exit nonzero
# Run from repo root. TOKC overrides the tokc.py path.
set -eu
tokc="${TOKC:-../tok-lang/tokc.py}"
cc="${CC:-clang}"
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT

python3 "$tokc" main.tok --target x86_64 -o "$tmp/browser.s" >/dev/null
"$cc" "$tmp/browser.s" tests/close_exit_stub.c -o "$tmp/browser-stub" -lm

fail=0
if timeout 15 "$tmp/browser-stub" https://example.com; then
    echo "PASS normal close exits 0"
else
    echo "FAIL normal close exited $?"
    fail=1
fi
if GIST_STUB_MODE=disconnect timeout 15 "$tmp/browser-stub" https://example.com 2>/dev/null; then
    echo "FAIL connection lost exited 0 (real error masked as clean close)"
    fail=1
else
    echo "PASS connection lost exits nonzero"
fi
exit "$fail"
