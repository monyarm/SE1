-- The new game menu: the engine's difficulty levels (see main.lua for the fields).
-- A game adds its own on top with base_script() (games/Sam1/ui/menus/new_game.lua).
local function start(level)
  return function()
    start_single_player_game(level)
  end
end

return {
  name = "SinglePlayerNew",
  title = "NEW GAME",
  items = {
    tourist = {
      order = 10,
      text = "TOURIST",
      tip = "for non-FPS players",
      action = start(difficulty.tourist),
    },
    easy = {
      order = 20,
      text = "EASY",
      tip = "for unexperienced FPS players",
      action = start(difficulty.easy),
    },
    normal = {
      order = 30,
      text = "NORMAL",
      tip = "for experienced FPS players",
      action = start(difficulty.normal),
      default = true,
    },
    hard = {
      order = 40,
      text = "HARD",
      tip = "for players who know the game",
      action = start(difficulty.hard),
    },
  },
}
