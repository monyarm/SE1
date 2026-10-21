-- The new game menu: one button per difficulty (games/*/difficulties.lua), see
-- main.lua for the fields.
local difficulties = require("difficulties")

local items = {}
for id, d in pairs(difficulties.levels) do
  items[id] = {
    order = d.order,
    text = string.upper(d.name),
    tip = d.tip,
    default = d.default,
    flicker = d.flicker,
    action = function()
      start_single_player_game(d.level)
    end,
    visible = function()
      return not d.unlock or cvar(d.unlock) ~= 0
    end,
  }
end

return { name = "SinglePlayerNew", title = "NEW GAME", items = items }
