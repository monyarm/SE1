#!/usr/bin/env bash
# Smoke-run SE1 muted against a game install and check it reaches gameplay.
#
# Usage: tools/smoke.sh <tfe|tse> <path-to-SE1-binary> [lib-dir] [demo]
#
# With [demo] = a demo name in Demos/ (e.g. auto-demo0001), the run plays that
# demo back (a deeper gameplay/entity test); otherwise it just boots to the menu.
#
# Symlinks everything (the engine must tolerate a symlinked executable).
# Success = process runs until the kill-timeout AND the log shows the game
# entering a session, with no FatalError.
set -eu
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
[ -f "$ROOT/tools/se1-env.sh" ] && . "$ROOT/tools/se1-env.sh"

WHICH="${1:?usage: smoke.sh <tfe|tse> <se1-binary> [lib-dir] [demo]}"
BIN="${2:?usage: smoke.sh <tfe|tse> <se1-binary> [lib-dir] [demo]}"
case "$WHICH" in
  tfe) DATA="$SE1_TFE_DATA"; GAMEID="serioussam" ;;
  tse) DATA="$SE1_TSE_DATA"; GAMEID="serioussamse" ;;
  *) echo "unknown game: $WHICH"; exit 2 ;;
esac
[ -x "$BIN" ] || { echo "no binary: $BIN"; exit 2; }
BIN="$(readlink -f "$BIN")"
LIBDIR="${3:-$(dirname "$BIN")/Debug}"
[ -d "$LIBDIR" ] && LIBDIR="$(readlink -f "$LIBDIR")"
DEMO="${4:-}"

RUN="$(mktemp -d /tmp/se1-smoke.XXXXXX)/run"
mkdir -p "$RUN/Bin"
for f in "$DATA"/*.gro; do [ -e "$f" ] && ln -sf "$f" "$RUN/"; done
# Real installs carry ModEXT.txt; mirror it so the ModEXT detection path is used.
for f in ModEXT.txt ModExt.txt; do [ -e "$DATA/$f" ] && ln -sf "$DATA/$f" "$RUN/$f"; done
for d in Data Levels Scripts Help Controls Players Worlds Demos; do [ -e "$DATA/$d" ] && ln -sfn "$DATA/$d" "$RUN/$d"; done
# PlayDemo() opens "demos/..." (lower-case); Linux is case-sensitive.
[ -e "$DATA/Demos" ] && ln -sfn "$DATA/Demos" "$RUN/demos"
ln -sf "$BIN" "$RUN/Bin/SE1"
[ -d "$LIBDIR" ] && for so in "$LIBDIR"/*.so*; do [ -e "$so" ] && ln -sf "$so" "$RUN/Bin/"; done

# Keep the smoke run out of the player's real save directory. It writes logs,
# Controls/*.ctl, Players/*.plr and Scripts/PersistentSymbols.ini on exit, and
# wiping those would destroy whatever the player has (including the log needed to
# diagnose a problem, which this script used to delete).
SMOKE_HOME="$RUN/home"
mkdir -p "$SMOKE_HOME/.local/share"
LOGDIR="$SMOKE_HOME/.local/share/Serious-Engine/$GAMEID"
mkdir -p "$LOGDIR"
rm -f "$LOGDIR"/*.log
export XDG_DATA_HOME="$SMOKE_HOME/.local/share"
export HOME="$SMOKE_HOME"

# Shipped game profiles live in the repo; point the engine at them so the
# resolved profile is available regardless of the run directory.
export SE1_GAMES_DIR="${SE1_GAMES_DIR:-$ROOT/games}"

ARGS=()
# dem_fRealTimeFactor scales the demo clock, but the demo only advances on frames
# where the sim kept up (ses_bKeepingUpWithTime); raising it makes frames overrun
# and the playback stutter/desync. Keep 1.0 for a correctness run; raise it only as
# a stress knob via SE1_DEMO_SPEED.
DEMO_SPEED="${SE1_DEMO_SPEED:-1.0}"
if [ -n "$DEMO" ]; then
  # Disable the intro/menu autoplay loop (StartNextDemo) and start the named demo
  # directly, so playback begins immediately without the flyover/menu.
  printf 'sam_bAutoPlayDemos = 0;\ndem_fRealTimeFactor = %s;\nPlayDemo("%s");\n' "$DEMO_SPEED" "$DEMO" > "$RUN/__playdemo.ini"
  ARGS=(+script __playdemo.ini)
fi
# Demos need real time to run; a menu boot only needs a few seconds.
TIMEOUT="${SE1_SMOKE_TIMEOUT:-}"
if [ -z "$TIMEOUT" ]; then [ -n "$DEMO" ] && TIMEOUT=120 || TIMEOUT=20; fi
( cd "$RUN" && SDL_AUDIODRIVER=dummy LD_LIBRARY_PATH="$LIBDIR:$RUN/Bin${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}" timeout -s KILL "$TIMEOUT" ./Bin/SE1 "${ARGS[@]}" >/tmp/se1_smoke.out 2>&1 ) || true

LOG="$(ls -t "$LOGDIR"/*.log 2>/dev/null | head -1 || true)"
TAG="$WHICH${DEMO:+ demo=$DEMO}"
if [ -n "${LOG:-}" ]; then
  if grep -q "FatalError" "$LOG"; then
    echo "SMOKE FAIL ($TAG): FatalError in $LOG"; sed -n '1,60p' "$LOG"; exit 1
  fi
  if [ -n "$DEMO" ] && ! grep -q "Started playing demo" "$LOG"; then
    echo "SMOKE FAIL ($TAG): demo never started"; sed -n '1,60p' "$LOG"; exit 1
  fi
  if grep -qE "Starting session|Adding player|GfxLibrary: InitAPI" "$LOG"; then
    echo "SMOKE PASS ($TAG): reached gameplay ($LOG)"; exit 0
  fi
fi
echo "SMOKE FAIL ($TAG): no progress marker"; sed -n '1,60p' "${LOG:-/tmp/se1_smoke.out}"; exit 1
