#!/usr/bin/env bash
# Save round trip: a quicksave in the middle of a fight must load back as it was.
#
# Usage: tools/save-test.sh <build-dir> <tfe|tse>
#
# On a private Xvfb (tools/xvfb.sh): TechTest, all weapons, the test arena (TestArena,
# as tools/record-demo.sh), a few seconds of firing, a quicksave, a quickload, and more
# firing in the loaded game. A save stores its behaviour record (every player, enemy,
# projectile and item) and loading compares the loaded world with it; PASS needs
# "Save check: N lines match", no state that resumed differently ("changed since the
# save"), no FatalError and the game still running at the end.
set -eu
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
B="$(readlink -f "${1:?usage: save-test.sh <build-dir> <tfe|tse>}")"
G="${2:?usage: save-test.sh <build-dir> <tfe|tse>}"
. "$ROOT/tools/se1-env.sh" >/dev/null
ENEMIES="Beast Boneman Eyeman Gizmo Headman Scorpman Walker Werebull Woman"
case "$G" in
  tse) D="$SE1_TSE_DATA"; LVL=Levels/LevelsMP/Technology/TechTest.wld
       ENEMIES="$ENEMIES ChainsawFreak Demon Grunt Guffy CannonStatic CannonRotating" ;;
  tfe) D="$SE1_TFE_DATA"; LVL=Levels/TechTest.wld ;;
  *) echo "unknown game: $G"; exit 2 ;;
esac
. "$ROOT/tools/xvfb.sh"   # a private display: never the user's screen

RUN="$(mktemp -d /tmp/se1-savetest.XXXXXX)"
mkdir -p "$RUN/home" "$RUN/overlay"
printf 'sam_bAutoPlayDemos = 0;\ncht_bEnableCheats = 1;\n' > "$RUN/overlay/__save.ini"
# (the build's own modules first, then whatever the caller's path has: on a machine whose
# SDL2 is not the system's, it comes from there)
( cd "$RUN" && exec env -u LD_LIBRARY_PATH HOME="$RUN/home" XDG_DATA_HOME="$RUN/home/.local/share" \
    XDG_CONFIG_HOME="$RUN/home/.config" SDL_AUDIODRIVER=dummy SE1_GAMES_DIR="$ROOT/games" \
    LD_LIBRARY_PATH="$B/Sources/Debug${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}" "$B/Sources/SE1" --game "$G" --folder "$D" \
    --folder "$RUN/overlay" +script __save.ini +level "$LVL" > "$RUN/out.log" 2>&1 ) & PID=$!
LOG() { cat "$RUN"/home/.local/share/Serious-Engine/*/SeriousSam.log 2>/dev/null; }

press(){ xdotool keydown "$1"; sleep 0.25; xdotool keyup "$1"; sleep 1.5; }
fire(){ xdotool mousedown 1; sleep "$1"; xdotool mouseup 1; sleep 1; }
con(){ xdotool key grave; sleep 1; xdotool type --delay 70 "$1"; xdotool key Return; sleep 1; xdotool key grave; sleep 1.5; }

until LOG | grep -q "Adding player"; do
  sleep 2; kill -0 "$PID" 2>/dev/null || { echo "SAVE TEST FAIL ($G): the game exited while starting"; exit 1; }
done
sleep 8
con 'please giveall'
con "/ctl_bAimAtEnemies=1; TestArena(\"$ENEMIES\", 10);"
for k in 2 3 4; do press "$k"; fire 1.5; done
con "/gam_bQuickSave=2;"
sleep 3
con "/gam_bQuickLoad=1;"
sleep 8
for k in 5 4 2; do press "$k"; fire 1.5; done
ALIVE=1; kill -0 "$PID" 2>/dev/null || ALIVE=0
kill "$PID" 2>/dev/null || true
# it writes its settings while shutting down: wait (up to 30 s) before reading and
# removing the run
for _ in $(seq 30); do kill -0 "$PID" 2>/dev/null || break; sleep 1; done
kill -9 "$PID" 2>/dev/null || true
wait "$PID" 2>/dev/null || true

FAIL=""
LOG | grep -q "Saved game" || FAIL="no quicksave"
[ -z "$FAIL" ] && { LOG | grep -q "Loaded game" || FAIL="no quickload"; }
[ -z "$FAIL" ] && { LOG | grep -q "Save check: .* lines match" || FAIL="the loaded game differs from the save"; }
[ -z "$FAIL" ] && LOG | grep -q "changed since the save" && FAIL="state resumed differently (changed since the save)"
[ -z "$FAIL" ] && LOG | grep -q "FatalError" && FAIL="FatalError"
[ -z "$FAIL" ] && [ "$ALIVE" = 0 ] && FAIL="the game exited (crash?)"
if [ -n "$FAIL" ]; then
  echo "SAVE TEST FAIL ($G): $FAIL"
  LOG | grep -A16 "Save check\|changed since the save\|FatalError" | head -30
  echo "(run kept: $RUN)"
  exit 1
fi
echo "SAVE TEST PASS ($G): $(LOG | grep -o 'Save check: [0-9]* lines match')"
rm -rf "$RUN"
