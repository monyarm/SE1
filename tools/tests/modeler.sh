#!/usr/bin/env bash
# The Modeler on a game's content: builds a model from a LightWave object (the
# editors' LWO reader, the default script it writes), opens one of the game's, renders
# them, and saves and loads each again: modeler.sh <Modeler binary> <tfe|tse>
. "$(dirname "$0")/common.sh"
need_se1
need_data
ED="$1"; G="$2"
if [ "$G" = tfe ]; then D="$SE1_TFE_DATA"; else D="$SE1_TSE_DATA"; fi
command -v Xvfb >/dev/null 2>&1 || { echo "SKIP: no Xvfb"; exit 77; }
. "$SE1_ROOT/tools/xvfb.sh"
RUN="$(mktemp -d)"
trap 'kill $SE1_XVFB_PID 2>/dev/null; rm -rf "$SE1_XVFB_FD" "$RUN" "$OUT"' EXIT
mkdir -p "$RUN/mod/Models/Test" "$RUN/home"
python3 "$SE1_ROOT/tools/tests/make-lwo.py" "$RUN/mod/Models/Test/Tetra.lwo"
XDG_CONFIG_HOME="$RUN/home" XDG_DATA_HOME="$RUN/home" HOME="$RUN/home" SDL_AUDIODRIVER=dummy \
  SE1_GAMES_DIR="$SE1_ROOT/games" timeout 90 "$ED" --game "$G" --folder "$D" --folder "$RUN/mod" \
  --create 'Models\Test\Tetra.lwo' --open 'Models\Editor\Teapot.mdl' --self-test >"$OUT" 2>&1 \
  || fail "Modeler --self-test"
[ -f "$RUN/mod/Models/Test/Tetra.scr" ] || fail "no script written into the mod"
grep "self-test:" "$OUT"
