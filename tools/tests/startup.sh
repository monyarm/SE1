#!/usr/bin/env bash
# The command line's game: a positional name is an install from the user config
# ([game.<name>]: its type, folders and settings), --game is the game type.
. "$(dirname "$0")/common.sh"
need_se1
T="$(mktemp -d)"
trap 'rm -rf "$T" "$OUT"' EXIT
mkdir -p "$T/cfg/SE1" "$T/base" "$T/mod" "$T/extra"
touch "$T/base/a" "$T/mod/b" "$T/extra/c"
cat >"$T/cfg/SE1/config.toml" <<TOML
[game.mine]
type = "tse"
folders = ["$T/base", "$T/mod"]
hud = "TFE"
[game.typeless]
folders = ["$T/base"]
TOML
export XDG_CONFIG_HOME="$T/cfg"
run() { timeout "$SELF_TIMEOUT" "$SE1" "$@" >"$OUT" 2>&1; }
expect() { grep -q -- "$1" "$OUT" || fail "$2 (expected '$1')"; }

run --game tse --print-game-info || fail "--game tse"
expect "^game=tse$" "--game tse"; expect "^install=$" "--game tse"
run mine --print-game-info || fail "mine"
expect "^game=tse$" "mine"; expect "^install=mine$" "mine"
run mine --game tfe --print-game-info || fail "mine --game tfe"
expect "^game=tfe$" "mine --game tfe"; expect "^install=mine$" "mine --game tfe"
if run tse --print-game-info; then fail "a game type as the positional (expected non-zero)"; fi
expect "unknown game 'tse'" "a game type as the positional"
if run typeless --print-game-info; then fail "typeless (expected non-zero)"; fi
expect "has no \`type\`" "typeless"
if run --game nope --print-game-info; then fail "--game nope (expected non-zero)"; fi
expect "unknown game type 'nope'" "--game nope"
# the install's folders in order, then --folder on top
run mine --folder "$T/extra" --list-content || fail "list-content"
grep "(folder)" "$OUT" | sed "s|$T/||" | tr '\n' ' ' | grep -q "^base/ (folder) mod/ (folder) extra/ (folder) $" \
  || fail "content order"
# the install's own settings win over its type's
run mine --dump-config || fail "dump-config"
expect "ui.hud: selected=TFE" "install setting"
echo "startup ok"
