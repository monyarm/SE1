-- The classic TSE HUD: the same art with the old sizing and spacing.
local classic = require("ui.hud.classic")

return classic.preset(classic.extend(require("ui.hud.TSE").layout, {
  ammo_x = 205,
  border_scale = 0.9,
  health = 0.9,
  armor = 0.9,
  ammo = 0.9,
  ammo_list = 0.9,
  weapon_row = 1.0,
  col_adjust = 2.0,
  armor_row_offset = 0.3,
  players_row = true,
  messages_at_top = true,
  kills = false,
}))
