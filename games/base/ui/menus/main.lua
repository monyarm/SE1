-- The main menu. Items are keyed by name and laid out as rows in their `order`
-- (see CLuaMenu in Sources/SeriousSam/Menu.cpp for the fields). A mod can ship
-- its own ui/menus/main.lua.
return {
  name = "Main", -- what the shell's IsMenuEnabled calls it
  items = {
    version = {
      order = 10,
      label = true,
      box = "version",
      offset = "mod",
      align = 1,
      text = function()
        return cvar("sam_strVersion")
      end,
    },
    mod_name = {
      order = 20,
      label = true,
      box = "medium",
      row = -2,
      offset = "mod",
      text = function()
        return cvar("sam_strModName")
      end,
    },
    single_player = {
      order = 30,
      text = "SINGLE PLAYER",
      row = 0,
      tip = "single player game menus",
      action = function()
        open_menu("single_player")
      end,
      enabled = function()
        return menu_enabled("Single Player")
      end,
    },
    network = {
      order = 40,
      text = "NETWORK",
      tip = "LAN/iNet multiplayer menus",
      action = function()
        open_menu("network")
      end,
      enabled = function()
        return menu_enabled("Network")
      end,
    },
    split_screen = {
      order = 50,
      text = "SPLIT SCREEN",
      tip = "play with multiple players on one computer",
      action = function()
        open_menu("split_screen")
      end,
      enabled = function()
        return menu_enabled("Split Screen")
      end,
    },
    demo = { order = 60, text = "DEMO", tip = "play a game demo", action = actions.demo_load },
    mods = {
      order = 70,
      text = "MODS",
      tip = "order, enable and inspect the game's content and mods",
      action = function()
        open_menu("content")
      end,
    },
    high_scores = {
      order = 80,
      text = "HIGH SCORES",
      tip = "view list of top ten best scores",
      action = function()
        open_menu("high_scores", "current")
      end,
      enabled = function()
        return menu_enabled("High Score")
      end,
    },
    options = {
      order = 90,
      text = "OPTIONS",
      tip = "adjust video, audio and input options",
      action = function()
        open_menu("options", "current")
      end,
    },
    quit = { order = 100, text = "QUIT", tip = "exit game immediately", action = actions.quit },
  },
}
