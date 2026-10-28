#!/usr/bin/env bash
# Offscreen rendering: SE1 --render-selftest fills two work canvases (framebuffer
# objects) in turn and reads each back, on a private Xvfb.
. "$(dirname "$0")/common.sh"
need_se1
command -v Xvfb >/dev/null || { echo "SKIP: no Xvfb"; exit 77; }
. "$SE1_ROOT/tools/xvfb.sh"
timeout "$SELF_TIMEOUT" "$SE1" --render-selftest >"$OUT" 2>&1 || fail "SE1 --render-selftest"
grep "render self-test" "$OUT"
