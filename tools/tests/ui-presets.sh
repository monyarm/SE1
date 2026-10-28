#!/usr/bin/env bash
# Every screen resolves to a shipped preset, and TSE inherits TFE's through its
# fallbacks list (so it offers both schemes).
. "$(dirname "$0")/common.sh"
need_se1
for game in tfe tse; do
  timeout "$SELF_TIMEOUT" "$SE1" --game "$game" --dump-config >"$OUT" 2>&1 || fail "dump-config $game"
  for screen in hud console netricsa loading map menu credits; do
    grep -qE "^ui\.$screen: selected=[A-Za-z0-9_-]+ available=" "$OUT" || fail "ui.$screen unresolved for $game"
    grep -qE "^ui\.$screen: selected=[^ <]" "$OUT" || fail "ui.$screen has no default preset for $game"
  done
done
grep -q "^ui.hud: selected=.*available=.*TFE" "$OUT" || fail "tse does not inherit the tfe ui presets"
