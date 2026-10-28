# Sourced by every test. CTest (or the Nix checks) sets:
#   SE1_ROOT    the repository root (games/, tools/, Sources/)
#   SE1         the SE1 executable (binary and data tests)
#   SE1_LIBDIR  the directory with its modules
# A test exits 0 to pass, 77 to be skipped, anything else to fail.
set -eu
: "${SE1_ROOT:?SE1_ROOT is not set}"
# never the user's screen: a test that needs a display starts its own Xvfb
unset DISPLAY WAYLAND_DISPLAY
SELF_TIMEOUT="${SE1_CHECK_TIMEOUT:-30}"
OUT="$(mktemp)"
trap 'rm -f "$OUT"' EXIT
fail() { echo "FAIL $*"; [ -s "$OUT" ] && sed -n '1,60p' "$OUT"; exit 1; }
need_se1() {
  : "${SE1:?SE1 is not set}"
  if [ -n "${SE1_LIBDIR:-}" ]; then
    export LD_LIBRARY_PATH="$SE1_LIBDIR${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
  fi
}
need_data() {
  if [ ! -d "${SE1_TFE_DATA:-}" ] || [ ! -d "${SE1_TSE_DATA:-}" ]; then
    echo "SKIP: set SE1_TFE_DATA and SE1_TSE_DATA to the installed games"
    exit 77
  fi
}
