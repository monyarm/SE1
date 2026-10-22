#!/usr/bin/env bash
# HUD pixel comparison: the frozen HUD preview of every shipped preset, captured on a
# private 2560x1440 Xvfb (high resolution, so scaling/rounding differences show) with
# the clock pinned and the damage shake off (ui_bPreviewFreeze).
#
#   tools/hudcmp.sh ref   [build-dir]   capture references into tools/hudref/
#   tools/hudcmp.sh check [build-dir]   capture and compare against them (exit 1 on a diff)
#
# build-dir defaults to ./build; it uses the games/ beside it, so a worktree build of an
# older commit runs with its own data. The references hold retail HUD art, so
# tools/hudref/ is gitignored: never commit it. Needs Xvfb, ImageMagick and the installs
# (SE1_TFE_DATA / SE1_TSE_DATA).
set -u
MODE=${1:?usage: hudcmp.sh ref|check [build-dir]}
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
B="$(readlink -f "${2:-$ROOT/build}")"
REF="$ROOT/tools/hudref"
. "$ROOT/tools/se1-env.sh" >/dev/null
OUT="$REF"; [ "$MODE" = check ] && OUT="$(mktemp -d /tmp/se1-hudcmp.XXXXXX)"
mkdir -p "$REF" "$OUT"

# a display of our own, so nothing opens on the user's screen
N=90; while [ -e /tmp/.X11-unix/X$N ] || [ -e /tmp/.X$N-lock ]; do N=$((N+1)); done
DPY=:$N
Xvfb $DPY -screen 0 2560x1440x24 >/dev/null 2>&1 & XPID=$!
trap 'kill $XPID 2>/dev/null' EXIT
sleep 1
kill -0 $XPID 2>/dev/null || { echo "Xvfb $DPY did not start"; exit 2; }

FAIL=0
for gp in "tfe:TFE" "tfe:TFE Legacy" "tse:TSE" "tse:TSE Legacy"; do
  G=${gp%%:*}; P=${gp#*:}; F="$G-${P// /_}.png"
  case $G in tfe) D=$SE1_TFE_DATA;; tse) D=$SE1_TSE_DATA;; esac
  RUN="$(mktemp -d /tmp/se1-hudcmp-run.XXXXXX)"; mkdir -p "$RUN/home" "$RUN/ov"
  printf 'sam_bAutoPlayDemos = 0;\nui_bPreviewFreeze = 1;\n' > "$RUN/ov/__cap.ini"
  ( cd "$RUN" && exec env -u LD_LIBRARY_PATH HOME="$RUN/home" XDG_CONFIG_HOME="$RUN/home/.config" \
      XDG_DATA_HOME="$RUN/home/.local/share" DISPLAY=$DPY SDL_AUDIODRIVER=dummy \
      SE1_GAMES_DIR="$(dirname "$B")/games" LD_LIBRARY_PATH="$B/Sources/Debug" \
      "$B/Sources/SE1" --game $G --folder "$D" --folder "$RUN/ov" +script __cap.ini +ui_preview "hud:$P" \
      >"$RUN/out.log" 2>&1 </dev/null ) & PID=$!
  sleep "${HUDCMP_WAIT:-16}"
  DISPLAY=$DPY import -window root "$OUT/$F"
  kill $PID 2>/dev/null; wait $PID 2>/dev/null
  rm -rf "$RUN"
  if [ "$MODE" = check ]; then
    AE=$(compare -metric AE "$REF/$F" "$OUT/$F" "$OUT/diff-$F" 2>&1 | cut -d' ' -f1)
    printf '%-14s %s px\n' "$P" "$AE"
    [ "$AE" = 0 ] || FAIL=1
  else
    echo "saved $REF/$F"
  fi
done
[ "$MODE" = check ] && { [ $FAIL = 0 ] && rm -rf "$OUT" || echo "captures and diff-*.png kept in $OUT"; }
exit $FAIL
