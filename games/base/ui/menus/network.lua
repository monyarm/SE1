-- The network menu (see main.lua for the fields).
return {
  name = "Network",
  title = "NETWORK",
  items = {
    join_game = {
      order = 10,
      text = "JOIN GAME",
      row = 1,
      tip = "join a network game",
      action = function()
        open_menu("join_game")
      end,
    },
    start_server = {
      order = 20,
      text = "START SERVER",
      tip = "start a network game server",
      action = function()
        open_menu("start_server")
      end,
    },
    quick_load = {
      order = 30,
      text = "QUICK LOAD",
      tip = "load a quick-saved game (F9)",
      action = actions.network_quick_load,
    },
    load = {
      order = 40,
      text = "LOAD",
      tip = "start server and load a network game (server only)",
      action = actions.network_load,
    },
  },
}
