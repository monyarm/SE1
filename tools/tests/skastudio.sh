#!/usr/bin/env bash
# SeriousSkaStudio on TSE's content (its tools archive has the SKA models): opens
# the lamp model, renders it, and saves and parses it again, into a scratch mod
# folder: skastudio.sh <SeriousSkaStudio binary>
. "$(dirname "$0")/common.sh"
need_se1
need_data
ED="$1"
command -v Xvfb >/dev/null 2>&1 || { echo "SKIP: no Xvfb"; exit 77; }
. "$SE1_ROOT/tools/xvfb.sh"
RUN="$(mktemp -d)"
trap 'kill $SE1_XVFB_PID 2>/dev/null; rm -rf "$SE1_XVFB_FD" "$RUN" "$OUT"' EXIT
mkdir -p "$RUN/mod" "$RUN/home"
XDG_CONFIG_HOME="$RUN/home" XDG_DATA_HOME="$RUN/home" HOME="$RUN/home" SDL_AUDIODRIVER=dummy \
  SE1_GAMES_DIR="$SE1_ROOT/games" timeout 90 "$ED" --game tse --folder "$SE1_TSE_DATA" --folder "$RUN/mod" \
  --open 'Models\SkaStudio\Lamp\Lamp.smc' --self-test >"$OUT" 2>&1 \
  || { cat "$OUT"; fail "SeriousSkaStudio --self-test"; }
[ -f "$RUN/mod/Temp/SkaStudioSelfTest.smc" ] || fail "the model was not saved into the mod"
grep "self-test:" "$OUT"
