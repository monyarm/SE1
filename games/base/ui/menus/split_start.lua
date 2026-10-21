-- Start a split-screen game (see main.lua for the fields); START picks the local
-- players next.
local session = require("ui.menus.session")

return {
  name = "SplitStart",
  title = "START SPLIT SCREEN",
  on_open = function()
    -- room for four players on one screen
    if cvar("gam_ctMaxPlayers") < 4 then
      setcvar("gam_ctMaxPlayers", 4)
    end
    validate_level(cvar("gam_iStartMode"))
  end,
  items = {
    game_type = session.game_type(10, 0),
    difficulty = session.difficulty(20),
    level = session.level(30, actions.select_level_split),
    game_options = session.game_options(40, actions.game_options_split),
    start = { order = 50, text = "START", row = 4, default = true, action = actions.start_split_game },
  },
}
