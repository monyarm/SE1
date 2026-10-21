-- Builds the new game menu from a list of difficulties. The engine's own levels
-- are here; a game family adds its own on top (games/Sam1/ui/menus/new_game.lua).
local difficulty = {}

difficulty.items = {
  { text = "TOURIST", tip = "for non-FPS players", action = "start_tourist" },
  { text = "EASY", tip = "for unexperienced FPS players", action = "start_easy" },
  { text = "NORMAL", tip = "for experienced FPS players", action = "start_normal", default = true },
  { text = "HARD", tip = "for experienced Serious Sam players", action = "start_hard" },
}

-- The menu for `items` (difficulty.items plus a game's own).
function difficulty.menu(items)
  return { name = "SinglePlayerNew", title = "NEW GAME", items = items }
end

return difficulty
