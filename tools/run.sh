#!/usr/bin/env bash
# Launch SE1 interactively (with a real display) against an installed game.
#
# Usage: tools/run.sh <tfe|tse> [--demo <name>] [-- <extra SE1 args...>]
#
# Builds a throw-away run dir (the engine loads its modules from <appdir>/Bin,
# so the exe + .so are symlinked there with the game data next to them) and runs
# SE1 in the foreground. Ctrl-C / the game's Quit ends it.
set -eu
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
[ -f "$ROOT/tools/se1-env.sh" ] && . "$ROOT/tools/se1-env.sh"

GAME="${1:?usage: run.sh <tfe|tse> [--demo <name>] [-- extra args]}"; shift
case "$GAME" in
  tfe) DATA="$SE1_TFE_DATA" ;;
  tse) DATA="$SE1_TSE_DATA" ;;
  *) echo "unknown game: $GAME" >&2; exit 2 ;;
esac

BIN="${BUILD_DIR:-$ROOT/build}/Sources/SE1"
LIBDIR="$(dirname "$BIN")/Debug"
[ -x "$BIN" ] || { echo "no binary: $BIN (build first: tools/check.sh)" >&2; exit 2; }

DEMO=""
EXTRA=()
while [ $# -gt 0 ]; do
  case "$1" in
    --demo) DEMO="$2"; shift 2 ;;
    --)     shift; EXTRA=("$@"); break ;;
    *)      EXTRA=("$@"); break ;;
  esac
done

RUN="${SE1_RUN_DIR:-/tmp/se1-run-$GAME}"
rm -rf "$RUN"; mkdir -p "$RUN/Bin"
for f in "$DATA"/*.gro; do ln -sf "$f" "$RUN/"; done
for f in ModEXT.txt ModExt.txt; do [ -e "$DATA/$f" ] && ln -sf "$DATA/$f" "$RUN/$f"; done
for d in Data Levels Scripts Help Controls Players Worlds Demos; do
  [ -e "$DATA/$d" ] && ln -sfn "$DATA/$d" "$RUN/$d"
done
# PlayDemo() opens "demos/..." (lower-case); Linux is case-sensitive.
[ -e "$DATA/Demos" ] && ln -sfn "$DATA/Demos" "$RUN/demos"
ln -sf "$BIN" "$RUN/Bin/SE1"
for so in "$LIBDIR"/*.so*; do [ -e "$so" ] && ln -sf "$so" "$RUN/Bin/"; done

ARGS=(--game "$GAME")
if [ -n "$DEMO" ]; then
  printf 'PlayDemo("%s");\n' "$DEMO" > "$RUN/__playdemo.ini"
  ARGS=(+script __playdemo.ini --game "$GAME")
fi

echo "launching SE1 ($GAME${DEMO:+ demo=$DEMO}) from $RUN"
cd "$RUN" && LD_LIBRARY_PATH="$RUN/Bin${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}" \
  exec ./Bin/SE1 "${ARGS[@]}" "${EXTRA[@]}"
