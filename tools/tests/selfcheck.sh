#!/usr/bin/env bash
# The self-check flags exit 0 and print what they should: selfcheck.sh <args...>
. "$(dirname "$0")/common.sh"
need_se1
timeout "$SELF_TIMEOUT" "$SE1" "$@" >"$OUT" 2>&1 || fail "SE1 $*"
cat "$OUT" | tail -3
