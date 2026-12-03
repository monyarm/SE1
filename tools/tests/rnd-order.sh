#!/usr/bin/env bash
# No gameplay expression draws two synchronized random numbers in an unspecified
# order (rnd-order.py): x86 and ARM builds would get different numbers.
. "$(dirname "$0")/common.sh"
python3 "$SE1_ROOT/tools/tests/rnd-order.py" "$SE1_ROOT/Sources" >"$OUT" 2>&1 \
  || fail "random draws whose order C++ leaves open (use braces, or a local per draw)"
