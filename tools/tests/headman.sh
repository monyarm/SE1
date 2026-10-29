#!/usr/bin/env bash
# The Modeler on Croteam's own tutorial model (TFE's Help/Modeler/HeadMan): a model
# from its script, with mip models, animation frames (LightWave 5 objects) and
# DEFINE_MAPPING (an opened object and its unwrapped copy, matched point by point).
# The tutorial is copied into a scratch mod under another name, so the model is made
# anew from it and its mapping file (sounds, attachments, collision); TFE's mapping
# file is the older format ("MIPM"): headman.sh <Modeler binary> <tfe|tse>
. "$(dirname "$0")/common.sh"
need_se1
need_data
ED="$1"; G="$2"
if [ "$G" = tfe ]; then D="$SE1_TFE_DATA"; else D="$SE1_TSE_DATA"; fi
SRC="$D/Help/Modeler/HeadMan"
[ -f "$SRC/headman.scr" ] || { echo "SKIP: no Help/Modeler/HeadMan in the $G install"; exit 77; }
command -v Xvfb >/dev/null 2>&1 || { echo "SKIP: no Xvfb"; exit 77; }
. "$SE1_ROOT/tools/xvfb.sh"
RUN="$(mktemp -d)"
trap 'kill $SE1_XVFB_PID 2>/dev/null; rm -rf "$SE1_XVFB_FD" "$RUN" "$OUT"' EXIT
mkdir -p "$RUN/mod/Help/Modeler" "$RUN/home"
cp -r "$SRC" "$RUN/mod/Help/Modeler/HeadManTest"
# the old model goes: the model is made from scratch
rm -f "$RUN/mod/Help/Modeler/HeadManTest/"*.mdl
sed -i 's/Help\\Modeler\\Headman/Help\\Modeler\\HeadManTest/I' "$RUN/mod/Help/Modeler/HeadManTest/headman.scr"
XDG_CONFIG_HOME="$RUN/home" XDG_DATA_HOME="$RUN/home" HOME="$RUN/home" SDL_AUDIODRIVER=dummy \
  SE1_GAMES_DIR="$SE1_ROOT/games" timeout 120 "$ED" --game "$G" --folder "$D" --folder "$RUN/mod" \
  --create 'Help\Modeler\HeadManTest\headman.scr' --self-test >"$OUT" 2>&1 \
  || fail "Modeler on HeadMan"
# the attachments and collision boxes come from the mapping file
grep -q "headman.mdl, 25 frames, 2 animations, 5 attachments, 2 collision boxes" "$OUT" \
  || fail "HeadMan: not 25 frames, 2 animations, 5 attachments and 2 collision boxes"
grep "self-test:" "$OUT"
