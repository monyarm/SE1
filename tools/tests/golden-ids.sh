#!/usr/bin/env bash
# Serializer IDs (class, property and state codes) against the original layout: a
# changed or renumbered one breaks saved levels. Reads ECC's generated *_tables.h,
# so it runs on a built tree ($SE1_TABLES_ROOT, default the checkout).
. "$(dirname "$0")/common.sh"
python3 "$SE1_ROOT/tools/golden-ids.py" check "$SE1_ROOT/tools/golden-ids.txt" >"$OUT" 2>&1 \
  || fail "serializer IDs changed (tools/golden-ids.py)"
tail -1 "$OUT"
