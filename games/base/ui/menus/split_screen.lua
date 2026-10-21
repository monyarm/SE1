-- The split-screen menu (see main.lua for the fields).
return {
  name = "SplitScreen",
  title = "SPLIT SCREEN",
  items = {
    { text = "NEW GAME", tip = "start new split-screen game", action = "split_new_game" },
    { text = "QUICK LOAD", tip = "load a quick-saved game (F9)", action = "split_quick_load" },
    { text = "LOAD", tip = "load a saved split-screen game", action = "split_load" },
  },
}
