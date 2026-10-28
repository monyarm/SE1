#!/usr/bin/env bash
# An editor starts, renders each of its GL views once on a private Xvfb, checks
# them and quits: editors.sh <editor binary> [tfe|tse] [args...]. --version first.
# With a game, it runs on that installed game's content (skipped without it).
. "$(dirname "$0")/common.sh"
need_se1
ED="$1"; shift
case "${1:-}" in
  tfe|tse)
    need_data
    G="$1"; shift
    if [ "$G" = tfe ]; then D="$SE1_TFE_DATA"; else D="$SE1_TSE_DATA"; fi
    export SE1_GAMES_DIR="$SE1_ROOT/games"
    set -- --game "$G" --folder "$D" "$@" ;;
esac
command -v Xvfb >/dev/null 2>&1 || { echo "SKIP: no Xvfb"; exit 77; }
timeout "$SELF_TIMEOUT" "$ED" --version >"$OUT" 2>&1 || fail "$(basename "$ED") --version"
grep -q "^$(basename "$ED") " "$OUT" || fail "--version printed no name"
. "$SE1_ROOT/tools/xvfb.sh"
CFG="$(mktemp -d)"
trap 'kill $SE1_XVFB_PID 2>/dev/null; rm -rf "$SE1_XVFB_FD" "$CFG" "$OUT"' EXIT
# its own config dir: the preferences it writes stay out of the user's
XDG_CONFIG_HOME="$CFG" XDG_DATA_HOME="$CFG" HOME="$CFG" SDL_AUDIODRIVER=dummy \
  timeout 60 "$ED" --self-test "$@" >"$OUT" 2>&1 || fail "$(basename "$ED") --self-test $*"
grep "self-test:" "$OUT"
