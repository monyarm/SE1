-- The single-player menu (see main.lua for the fields).

-- "Levels\KarnakDemo.wld" -> "KarnakDemo"
local function level_name(path)
  return (path:gsub("^.*[\\/]", ""):gsub("%.[^.]*$", ""))
end

return {
  name = "SinglePlayer",
  title = "SINGLE PLAYER",
  items = {
    player = {
      order = 10,
      label = true,
      font = "medium",
      row = 0,
      offset = "mod",
      align = -1,
      text = function()
        return string.format(tr("Player: %s\n"), player_name())
      end,
    },
    new_game = {
      order = 20,
      text = "NEW GAME",
      row = 0,
      tip = "start new game with current player",
      action = function()
        set_custom_level(cvar("sam_strFirstLevel"))
        open_menu("new_game", "single_player")
      end,
      default = true,
    },
    custom_level = {
      order = 30,
      text = "CUSTOM LEVEL",
      tip = "start new game on a custom level",
      action = actions.custom_level,
    },
    quick_load = {
      order = 40,
      text = "QUICK LOAD",
      tip = "load a quick-saved game (F9)",
      action = actions.quick_load,
    },
    load = { order = 50, text = "LOAD", tip = "load a saved game of current player", action = actions.load },
    training = {
      order = 60,
      text = "TRAINING",
      action = function()
        set_custom_level(game.training_level)
        open_menu("new_game", "single_player")
      end,
      tip = function()
        return string.format(tr("start training level - %s"), level_name(game.training_level))
      end,
      -- hidden in every shipped game (as in the original); a mod turns it on with
      -- base_script(): m.items.training.visible = true
      visible = false,
    },
    technology_test = {
      order = 70,
      text = "TECHNOLOGY TEST",
      tip = "start technology testing level",
      action = function()
        set_custom_level(game.tech_test_level)
        start_single_player_game(difficulty.normal)
      end,
      enabled = function()
        return menu_enabled("Technology Test")
      end,
    },
    players_and_controls = {
      order = 80,
      text = "PLAYERS AND CONTROLS",
      tip = "change currently active player or adjust controls",
      action = actions.players_controls,
    },
    game_options = {
      order = 90,
      text = "GAME OPTIONS",
      tip = "adjust miscellaneous game options",
      action = actions.game_options,
    },
  },
}
