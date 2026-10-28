#!/usr/bin/env bash
# No game is special-cased in code: per-game behaviour comes from game.toml and the
# presets, and comparing the game id with a literal brings back the branch they replaced.
. "$(dirname "$0")/common.sh"
if grep -rn -i -E '(strcmp|stricmp|strcasecmp|==|!=)[^;]*"(tfe|tse)"|"(tfe|tse)"[^;]*(==|!=)' \
     --include='*.cpp' --include='*.h' --include='*.es' --exclude-dir=External "$SE1_ROOT/Sources"; then
  fail "code compares the game id with a game name (use game.toml or a preset)"
fi
