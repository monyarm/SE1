-- The single-player menu (see main.lua for the fields).

-- "Levels\KarnakDemo.wld" -> "KarnakDemo"
local function level_name(path)
  return (path:gsub("^.*[\\/]", ""):gsub("%.[^.]*$", ""))
end

return {
  name = "SinglePlayer",
  title = "SINGLE PLAYER",
  items = {
    { label = true, font = "medium", row = 0, offset = "mod", align = -1,
      text = function() return string.format(tr("Player: %s\n"), player_name()) end },

    { text = "NEW GAME", row = 0, tip = "start new game with current player", action = "new_game", default = true },
    { text = "CUSTOM LEVEL", tip = "start new game on a custom level", action = "custom_level" },
    { text = "QUICK LOAD", tip = "load a quick-saved game (F9)", action = "quick_load" },
    { text = "LOAD", tip = "load a saved game of current player", action = "load" },
    { text = "TRAINING", action = "training",
      tip = function()
        return string.format(tr("start training level - %s"), level_name(game.training_level))
      end,
      visible = function() return menu_enabled("Training") end },
    { text = "TECHNOLOGY TEST", tip = "start technology testing level", action = "tech_test",
      enabled = function() return menu_enabled("Technology Test") end },
    { text = "PLAYERS AND CONTROLS", tip = "change currently active player or adjust controls",
      action = "players_controls" },
    { text = "GAME OPTIONS", tip = "adjust miscellaneous game options", action = "game_options" },
  },
}
