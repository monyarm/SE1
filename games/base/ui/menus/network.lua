-- The network menu (see main.lua for the fields).
return {
  name = "Network",
  title = "NETWORK",
  items = {
    { text = "JOIN GAME", row = 1, tip = "join a network game", action = "join_game" },
    { text = "START SERVER", tip = "start a network game server", action = "start_server" },
    { text = "QUICK LOAD", tip = "load a quick-saved game (F9)", action = "network_quick_load" },
    { text = "LOAD", tip = "start server and load a network game (server only)", action = "network_load" },
  },
}
