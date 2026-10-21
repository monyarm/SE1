-- The First Encounter HUD: the classic layout, icons and values in the HUD colour.
local classic = require "ui.hud.classic"

return classic.preset {
  tint_icons = true, tint_values = true, mana_icon = true,
  ammo_medium = 0.5, ammo_low = 0.25,   -- TFE warned on the current ammo at the same levels as the rest
  weapon_empty_border = 1.0,            -- weapons out of ammo keep a full-size border in the row
}
