#!/usr/bin/env bash
# Launch SE1 interactively (with a real display) against an installed game.
#
# Usage: tools/run.sh <tfe|tse> [--demo <name>] [-- <extra SE1 args...>]
#
# Runs the built SE1 in the foreground with the install as its --folder content
# (modules load from beside the exe). Ctrl-C / the game's Quit ends it.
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
rm -rf "$RUN"; mkdir -p "$RUN"

ARGS=(--game "$GAME" --folder "$DATA")
if [ -n "$DEMO" ]; then
  printf 'PlayDemo("%s");\n' "$DEMO" > "$RUN/__playdemo.ini"
  ARGS+=(--folder "$RUN" +script __playdemo.ini)
fi

echo "launching SE1 ($GAME${DEMO:+ demo=$DEMO}) from $RUN"
cd "$RUN" && LD_LIBRARY_PATH="$LIBDIR${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}" \
  exec "$BIN" "${ARGS[@]}" "${EXTRA[@]}"
