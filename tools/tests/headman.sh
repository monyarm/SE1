#!/usr/bin/env bash
# The Modeler on Croteam's own tutorial model (TFE's Help/Modeler/HeadMan): a model
# from its script, with mip models, animation frames (LightWave 5 objects) and
# DEFINE_MAPPING (an opened object and its unwrapped copy, matched point by point).
# The tutorial is copied into a scratch mod under another name, so the model is made
# anew: headman.sh <Modeler binary>
. "$(dirname "$0")/common.sh"
need_se1
need_data
ED="$1"
SRC="$SE1_TFE_DATA/Help/Modeler/HeadMan"
[ -f "$SRC/headman.scr" ] || { echo "SKIP: no Help/Modeler/HeadMan in the TFE install"; exit 77; }
command -v Xvfb >/dev/null 2>&1 || { echo "SKIP: no Xvfb"; exit 77; }
. "$SE1_ROOT/tools/xvfb.sh"
RUN="$(mktemp -d)"
trap 'kill $SE1_XVFB_PID 2>/dev/null; rm -rf "$SE1_XVFB_FD" "$RUN" "$OUT"' EXIT
mkdir -p "$RUN/mod/Help/Modeler" "$RUN/home"
cp -r "$SRC" "$RUN/mod/Help/Modeler/HeadManTest"
# the old model and its mapping (an older .map format) go: the model is made from scratch
rm -f "$RUN/mod/Help/Modeler/HeadManTest/"*.mdl "$RUN/mod/Help/Modeler/HeadManTest/"*.map
sed -i 's/Help\\Modeler\\Headman/Help\\Modeler\\HeadManTest/I' "$RUN/mod/Help/Modeler/HeadManTest/headman.scr"
XDG_CONFIG_HOME="$RUN/home" XDG_DATA_HOME="$RUN/home" HOME="$RUN/home" SDL_AUDIODRIVER=dummy \
  SE1_GAMES_DIR="$SE1_ROOT/games" timeout 120 "$ED" --game tfe --folder "$SE1_TFE_DATA" --folder "$RUN/mod" \
  --create 'Help\Modeler\HeadManTest\headman.scr' --self-test >"$OUT" 2>&1 \
  || fail "Modeler on HeadMan"
grep -q "headman.mdl, 25 frames, 2 animations" "$OUT" || fail "HeadMan: not 25 frames and 2 animations"
grep "self-test:" "$OUT"
