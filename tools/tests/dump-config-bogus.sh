#!/usr/bin/env bash
# An unknown game for --dump-config fails like --print-game-info.
. "$(dirname "$0")/common.sh"
need_se1
if timeout "$SELF_TIMEOUT" "$SE1" --dump-config bogus >"$OUT" 2>&1; then fail "dump-config bogus (expected non-zero)"; fi
grep -q "unknown game 'bogus'" "$OUT" || fail "dump-config bogus (wrong message)"
