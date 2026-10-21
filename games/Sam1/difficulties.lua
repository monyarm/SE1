-- Serious Sam's difficulties: the engine's, then Serious, and Mental once it is
-- unlocked.
local difficulties = base_script()

difficulties.levels.hard.tip = "for experienced Serious Sam players"
difficulties.levels.serious = { order = 50, level = 3, name = "Serious", tip = "are you serious?" }
difficulties.levels.mental = {
  order = 60,
  level = 4, -- the engine's highest level, with mental mode on
  name = "Mental",
  tip = "you are not serious!",
  flicker = true,
  unlock = "sam_bMentalActivated",
}

return difficulties
