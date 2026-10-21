-- The main menu. Items are laid out as rows from the top (see CLuaMenu in
-- Sources/SeriousSam/Menu.cpp for the fields); a mod can ship its own
-- ui/menus/main.lua.
return {
  name = "Main",   -- what the shell's IsMenuEnabled calls it
  items = {
    { label = true, box = "version", offset = "mod", align = 1,
      text = function() return cvar("sam_strVersion") end },
    { label = true, box = "medium", row = -2, offset = "mod",
      text = function() return cvar("sam_strModName") end },

    { text = "SINGLE PLAYER", row = 0, tip = "single player game menus", action = "single_player",
      enabled = function() return menu_enabled("Single Player") end },
    { text = "NETWORK", tip = "LAN/iNet multiplayer menus", action = "network",
      enabled = function() return menu_enabled("Network") end },
    { text = "SPLIT SCREEN", tip = "play with multiple players on one computer", action = "split_screen",
      enabled = function() return menu_enabled("Split Screen") end },
    { text = "DEMO", tip = "play a game demo", action = "demo" },
    { text = "MODS", tip = "order, enable and inspect the game's content and mods", action = "content" },
    { text = "HIGH SCORES", tip = "view list of top ten best scores", action = "high_scores",
      enabled = function() return menu_enabled("High Score") end },
    { text = "OPTIONS", tip = "adjust video, audio and input options", action = "options" },
    { text = "QUIT", tip = "exit game immediately", action = "quit" },
  },
}
