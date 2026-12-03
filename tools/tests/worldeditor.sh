#!/usr/bin/env bash
# The WorldEditor on a game's content: opens its first level, renders it, plays it
# in the view (the game starts and leaves), adds an ammo pack and sets one of its
# amounts (a data field) through the property bar, and saves and loads it again into a
# scratch mod folder: worldeditor.sh <WorldEditor binary> <tfe|tse>
. "$(dirname "$0")/common.sh"
need_se1
need_data
ED="$1"; G="$2"
if [ "$G" = tfe ]; then D="$SE1_TFE_DATA"; L='Levels\01_Hatshepsut.wld'
else D="$SE1_TSE_DATA"; L='Levels\LevelsMP\1_0_InTheLastEpisode.wld'; fi
command -v Xvfb >/dev/null 2>&1 || { echo "SKIP: no Xvfb"; exit 77; }
. "$SE1_ROOT/tools/xvfb.sh"
RUN="$(mktemp -d)"
trap 'kill $SE1_XVFB_PID 2>/dev/null; rm -rf "$SE1_XVFB_FD" "$RUN" "$OUT"' EXIT
mkdir -p "$RUN/mod" "$RUN/home"
XDG_CONFIG_HOME="$RUN/home" XDG_DATA_HOME="$RUN/home" HOME="$RUN/home" SDL_AUDIODRIVER=dummy \
  SE1_GAMES_DIR="$SE1_ROOT/games" timeout 180 "$ED" --game "$G" --folder "$D" --folder "$RUN/mod" \
  --open "$L" --test-play --self-test >"$OUT" 2>&1 \
  || { cat "$OUT"; fail "WorldEditor --self-test"; }
[ -f "$RUN/mod/Temp/WorldEditorSelfTest.wld" ] || fail "the world was not saved into the mod"
grep -q "self-test: played" "$OUT" || fail "the world was not played"
grep -q "self-test: set the data field" "$OUT" || fail "no data field was edited"
grep "self-test:" "$OUT"
