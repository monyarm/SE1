#!/usr/bin/env bash
# Depend follows the file names a file references: depend.sh <Depend binary>.
# a.txt names b.txt (a "TFNM <name>" text reference); the list names only a.txt.
. "$(dirname "$0")/common.sh"
need_se1
DEPEND="$1"
DIR="$(mktemp -d)"
trap 'rm -rf "$DIR" "$OUT"' EXIT
mkdir -p "$DIR/Data"
printf 'TFNM Data/b.txt\n' >"$DIR/Data/a.txt"
printf 'b\n' >"$DIR/Data/b.txt"
printf 'Data/a.txt\n\n' >"$DIR/in.lst"
(cd "$DIR" && SDL_VIDEODRIVER=dummy timeout "$SELF_TIMEOUT" "$DEPEND" i "$DIR" in.lst out.dep) >"$OUT" 2>&1 \
  || fail "Depend i"
(cd "$DIR" && SDL_VIDEODRIVER=dummy timeout "$SELF_TIMEOUT" "$DEPEND" e "$DIR" out.dep out.lst) >"$OUT" 2>&1 \
  || fail "Depend e"
tr -d '\r' <"$DIR/out.lst" >"$OUT"
grep -qi 'a\.txt' "$OUT" || fail "out.lst lacks a.txt"
grep -qi 'b\.txt' "$OUT" || fail "out.lst lacks b.txt (the reference)"
echo "ok: $(tr '\n' ' ' <"$OUT")"
