#!/usr/bin/env bash
# Includes name their files with the files' own case and '/' (include-case.py).
. "$(dirname "$0")/common.sh"
python3 "$SE1_ROOT/tools/tests/include-case.py" "$SE1_ROOT/Sources" >"$OUT" 2>&1 \
  || fail "includes whose case or slashes differ from the files'"
