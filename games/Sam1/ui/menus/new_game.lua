-- The Serious Sam new game menu: the engine's difficulties, then Serious, and
-- Mental once it is unlocked.
local difficulty = require "ui.menus.difficulty"

local items = {}
for i, item in ipairs(difficulty.items) do items[i] = item end
items[4] = { text = "HARD", tip = "for experienced Serious Sam players", action = "start_hard" }
items[#items + 1] = { text = "SERIOUS", tip = "are you serious?", action = "start_serious" }
items[#items + 1] = { text = "MENTAL", tip = "you are not serious!", action = "start_mental", flicker = true,
                      visible = function() return cvar("sam_bMentalActivated") ~= 0 end }

return difficulty.menu(items)
