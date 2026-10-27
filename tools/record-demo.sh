#!/usr/bin/env bash
# Records our test demo tools/demos/se1-<game>.dem with the given build.
#
# Usage: tools/record-demo.sh <build-dir> <tfe|tse>
#
# Starts TechTest on a private Xvfb (tools/xvfb.sh), gives all weapons, spawns
# one of every regular enemy in front of the player (TestArena: blind and deaf until
# hit; bosses are left out), turns on aim at the nearest enemy (ctl_bAimAtEnemies,
# which only changes the recorded input) and records while cycling every weapon in
# short bursts, three times over. The demo stores its level and a behaviour record
# every second, which playback checks (tools/smoke.sh fails on a desync).
# Then check it with tools/demo-hits.py: every weapon should hit, every enemy die.
# The input is xdotool keys and mouse on that display. Needs SE1_TFE_DATA / SE1_TSE_DATA (tools/se1-env.sh).
set -eu
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
B="$(readlink -f "${1:?usage: record-demo.sh <build-dir> <tfe|tse>}")"
G="${2:?usage: record-demo.sh <build-dir> <tfe|tse>}"
. "$ROOT/tools/se1-env.sh" >/dev/null
NAME="se1-$G"
ENEMIES="Beast Boneman Eyeman Gizmo Headman Scorpman Walker Werebull Woman"
case "$G" in
  tse) D="$SE1_TSE_DATA"; LVL=Levels/LevelsMP/Technology/TechTest.wld
       ENEMIES="$ENEMIES ChainsawFreak Demon Grunt Guffy CannonStatic CannonRotating"
       CYCLE="1 1 2 2 3 3 4 4 5 5 6 6 7 7 8 8" ;;
  # TFE: 9 enemies die fast, so the laser (7) and the cannon (8) come early
  tfe) D="$SE1_TFE_DATA"; LVL=Levels/TechTest.wld
       CYCLE="1 7 2 2 3 3 4 4 5 8 6" ;;
  *) echo "unknown game: $G"; exit 2 ;;
esac

RUN="$(mktemp -d /tmp/se1-record.XXXXXX)"
mkdir -p "$RUN/home" "$RUN/overlay"
printf 'sam_bAutoPlayDemos = 0;\ncht_bEnableCheats = 1;\n' > "$RUN/overlay/__record.ini"
. "$ROOT/tools/xvfb.sh"   # a private display: never the user's screen
( cd "$RUN" && exec env -u LD_LIBRARY_PATH HOME="$RUN/home" XDG_DATA_HOME="$RUN/home/.local/share" \
    XDG_CONFIG_HOME="$RUN/home/.config" SDL_AUDIODRIVER=dummy SE1_GAMES_DIR="$ROOT/games" \
    LD_LIBRARY_PATH="$B/Sources/Debug" "$B/Sources/SE1" --game "$G" --folder "$D" \
    --folder "$RUN/overlay" +script __record.ini +level "$LVL" > "$RUN/out.log" 2>&1 ) & PID=$!

press(){ xdotool keydown "$1"; sleep 0.25; xdotool keyup "$1"; sleep 1.5; }
fire(){ xdotool mousedown 1; sleep "$1"; xdotool mouseup 1; sleep 1.5; }
# the console runs a line as a command with a leading '/' while a game is on
con(){ xdotool key grave; sleep 1; xdotool type --delay 70 "$1"; xdotool key Return; sleep 1; xdotool key grave; sleep 1.5; }

# wait for the level (the player joins), then a little for the view to settle
until grep -qs "Adding player" "$RUN"/home/.local/share/Serious-Engine/*/SeriousSam.log; do
  sleep 2; kill -0 "$PID" 2>/dev/null || { echo "the game exited"; exit 1; }
done
sleep 8
con 'please giveall'
con "/ctl_bAimAtEnemies=1; TestArena(\"$ENEMIES\", 10);"
con "/dem_iBehaviourTicks=${SE1_RECORD_TICKS:-20}; RecordDemo(\"$NAME\");"
SHOT=0
[ -n "${SE1_RECORD_SHOTS:-}" ] && mkdir -p "$SE1_RECORD_SHOTS" && import -window root -resize 25% "$SE1_RECORD_SHOTS/0.png"
for k in $CYCLE $CYCLE $CYCLE; do
  press "$k"
  case "$k" in
    # melee: walk up to them (never backward: a teleporter is behind the start)
    1) xdotool keydown w; fire 2.5; xdotool keyup w ;;
    8) fire 2.0 ;;                                         # charge the cannon for a flat shot
    *) fire 0.8 ;;
  esac
  # SE1_RECORD_SHOTS=<dir>: a screenshot after each burst, to see what went wrong
  [ -n "${SE1_RECORD_SHOTS:-}" ] && import -window root -resize 25% "$SE1_RECORD_SHOTS/$((++SHOT)).png"
done
con '/StopDemo();'
sleep 1; kill "$PID"; sleep 2
# the game writes Demos/ beside its executable
mv "$B/Sources/Demos/$NAME.dem" "$ROOT/tools/demos/" 2>/dev/null || mv "$B/Demos/$NAME.dem" "$ROOT/tools/demos/"
cp "$RUN"/home/.local/share/Serious-Engine/*/SeriousSam.log "$ROOT/build/record-$G.log" 2>/dev/null || true
rm -rf "$B/Sources/Demos" "$B/Demos" "$RUN"
python3 "$ROOT/tools/demo-hits.py" "$ROOT/tools/demos/$NAME.dem"
