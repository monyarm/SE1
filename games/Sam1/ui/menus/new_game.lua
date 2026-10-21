-- The Serious Sam new game menu: the engine's difficulties, then Serious, and
-- Mental once it is unlocked.
local difficulty = require "ui.menus.difficulty"
local m = difficulty.menu()

m.items.hard.tip = "for experienced Serious Sam players"
m.items.serious = { order = 50, text = "SERIOUS", tip = "are you serious?",
                    action = difficulty.starter(difficulty.EXTREME) }
m.items.mental = { order = 60, text = "MENTAL", tip = "you are not serious!",
                   action = difficulty.starter(difficulty.EXTREME + 1), flicker = true,
                   visible = function() return cvar("sam_bMentalActivated") ~= 0 end }

return m
