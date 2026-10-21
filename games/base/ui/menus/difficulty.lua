-- Builds the new game menu. The engine's own difficulties are here; a game family
-- changes and adds its own (games/Sam1/ui/menus/new_game.lua).
local difficulty = {}

-- The engine's difficulty levels (CSessionProperties::GameDifficulty); EXTREME+1
-- is a game's harder mode on top.
difficulty.TOURIST, difficulty.EASY, difficulty.NORMAL, difficulty.HARD, difficulty.EXTREME = -1, 0, 1, 2, 3

-- Starts a single-player game on the chosen level at this difficulty.
function difficulty.start(level)
  setcvar("gam_iStartDifficulty", level)
  setcvar("gam_iStartMode", 0)   -- cooperative
  start_single_player_game()
end

local function starter(level) return function() difficulty.start(level) end end
difficulty.starter = starter

-- A new menu table each call, so a game can change it freely.
function difficulty.menu()
  return {
    name = "SinglePlayerNew",
    title = "NEW GAME",
    items = {
      tourist = { order = 10, text = "TOURIST", tip = "for non-FPS players", action = starter(difficulty.TOURIST) },
      easy = { order = 20, text = "EASY", tip = "for unexperienced FPS players", action = starter(difficulty.EASY) },
      normal = { order = 30, text = "NORMAL", tip = "for experienced FPS players", action = starter(difficulty.NORMAL),
                 default = true },
      hard = { order = 40, text = "HARD", tip = "for players who know the game", action = starter(difficulty.HARD) },
    },
  }
end

return difficulty
