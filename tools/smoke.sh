#!/usr/bin/env bash
# Smoke-run SE1 muted against a game install and check it reaches gameplay.
#
# Usage: tools/smoke.sh <tfe|tse> <path-to-SE1-binary> [lib-dir]
#
# Symlinks everything (the engine must tolerate a symlinked executable).
# Success = process runs until the kill-timeout AND the log shows the game
# entering a session, with no FatalError.
set -eu
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
[ -f "$ROOT/tools/se1-env.sh" ] && . "$ROOT/tools/se1-env.sh"

WHICH="${1:?usage: smoke.sh <tfe|tse> <se1-binary> [lib-dir]}"
BIN="${2:?usage: smoke.sh <tfe|tse> <se1-binary> [lib-dir]}"
case "$WHICH" in
  tfe) DATA="$SE1_TFE_DATA"; GAMEID="serioussam" ;;
  tse) DATA="$SE1_TSE_DATA"; GAMEID="serioussamse" ;;
  *) echo "unknown game: $WHICH"; exit 2 ;;
esac
[ -x "$BIN" ] || { echo "no binary: $BIN"; exit 2; }
BIN="$(readlink -f "$BIN")"
LIBDIR="${3:-$(dirname "$BIN")/Debug}"

RUN="$(mktemp -d /tmp/se1-smoke.XXXXXX)/run"
mkdir -p "$RUN/Bin"
for f in "$DATA"/*.gro; do [ -e "$f" ] && ln -sf "$f" "$RUN/"; done
# Real installs carry ModEXT.txt; mirror it so the ModEXT detection path is used.
for f in ModEXT.txt ModExt.txt; do [ -e "$DATA/$f" ] && ln -sf "$DATA/$f" "$RUN/$f"; done
for d in Data Levels Scripts Help Controls Players Worlds; do [ -e "$DATA/$d" ] && ln -sfn "$DATA/$d" "$RUN/$d"; done
ln -sf "$BIN" "$RUN/Bin/SE1"
[ -d "$LIBDIR" ] && for so in "$LIBDIR"/*.so*; do [ -e "$so" ] && ln -sf "$so" "$RUN/Bin/"; done

LOGDIR="$HOME/.local/share/Serious-Engine/$GAMEID"
mkdir -p "$LOGDIR"
rm -f "$LOGDIR"/*.log

# Shipped game profiles live in the repo; point the engine at them so the
# resolved profile is available regardless of the run directory.
export SE1_GAMES_DIR="${SE1_GAMES_DIR:-$ROOT/games}"

( cd "$RUN" && SDL_AUDIODRIVER=dummy LD_LIBRARY_PATH="$LIBDIR:$RUN/Bin${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}" timeout -s KILL 20 ./Bin/SE1 >/tmp/se1_smoke.out 2>&1 ) || true

LOG="$(ls -t "$LOGDIR"/*.log 2>/dev/null | head -1 || true)"
if [ -n "${LOG:-}" ]; then
  if grep -q "FatalError" "$LOG"; then
    echo "SMOKE FAIL ($WHICH): FatalError in $LOG"; sed -n '1,60p' "$LOG"; exit 1
  fi
  if grep -qE "Starting session|Adding player|GfxLibrary: InitAPI" "$LOG"; then
    echo "SMOKE PASS ($WHICH): reached gameplay ($LOG)"; exit 0
  fi
fi
echo "SMOKE FAIL ($WHICH): no progress marker"; sed -n '1,60p' "${LOG:-/tmp/se1_smoke.out}"; exit 1
