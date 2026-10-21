-- The Serious Sam new game menu: the engine's difficulties, then Serious, and
-- Mental once it is unlocked.
local m = base_script()

m.items.hard.tip = "for experienced Serious Sam players"
m.items.serious = {
  order = 50,
  text = "SERIOUS",
  tip = "are you serious?",
  action = function()
    start_single_player_game(difficulty.extreme)
  end,
}
m.items.mental = {
  order = 60,
  text = "MENTAL",
  tip = "you are not serious!",
  flicker = true,
  action = function()
    start_single_player_game(difficulty.extreme + 1)
  end,
  visible = function()
    return cvar("sam_bMentalActivated") ~= 0
  end,
}

return m
