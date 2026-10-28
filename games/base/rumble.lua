-- The rumble of each named effect on gamepads and joysticks that have motors
-- (Sources/Engine/Base/IFeel.cpp). `low` and `high` are the two motors' strength,
-- 0 to 1 (the low one is the heavy, slow motor), and `ms` how long it lasts; the
-- player's inp_fIFeelGain scales both. An effect that isn't listed does nothing.
-- A game's or mod's rumble.lua extends this one with super().
return {
  Menu_select = { low = 0, high = 0.15, ms = 30 },
  Menu_press = { low = 0.1, high = 0.3, ms = 50 },
}
