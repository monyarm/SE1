# Sourced by the tools that run the game (smoke.sh, record-demo.sh): starts a private
# Xvfb and points DISPLAY at it, whatever DISPLAY was, so no game window ever opens on
# the user's screen. Xvfb picks a free display itself (-displayfd), so parallel runs
# don't collide. It is stopped when the sourcing script exits.
SE1_XVFB_FD="$(mktemp /tmp/se1-xvfb.XXXXXX)"
Xvfb -displayfd 3 -screen 0 1280x960x24 3>"$SE1_XVFB_FD" >/dev/null 2>&1 & SE1_XVFB_PID=$!
trap 'kill $SE1_XVFB_PID 2>/dev/null; rm -f "$SE1_XVFB_FD"' EXIT
# up to 15 s: it starts slowly on a loaded machine
for _ in $(seq 30); do [ -s "$SE1_XVFB_FD" ] && break; sleep 0.5; done
[ -s "$SE1_XVFB_FD" ] || { echo "Xvfb did not start"; exit 2; }
export DISPLAY=":$(head -1 "$SE1_XVFB_FD")"
unset WAYLAND_DISPLAY
