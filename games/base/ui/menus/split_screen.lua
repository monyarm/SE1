-- The split-screen menu (see main.lua for the fields).
return {
  name = "SplitScreen",
  title = "SPLIT SCREEN",
  items = {
    new_game = {
      order = 10,
      text = "NEW GAME",
      tip = "start new split-screen game",
      action = function()
        open_menu("split_start")
      end,
    },
    quick_load = {
      order = 20,
      text = "QUICK LOAD",
      tip = "load a quick-saved game (F9)",
      action = actions.split_quick_load,
    },
    load = { order = 30, text = "LOAD", tip = "load a saved split-screen game", action = actions.split_load },
  },
}
