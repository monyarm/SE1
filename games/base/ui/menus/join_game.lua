-- Join a network game. Multiplayer is direct-IP only: the server's address is
-- typed in (see main.lua for the fields).
return {
  name = "NetworkJoin",
  title = "JOIN GAME",
  items = {
    specify_server = {
      order = 10,
      text = "SPECIFY SERVER",
      row = 1,
      tip = "type in server address to connect to",
      action = function()
        open_menu("network_open")
      end,
    },
  },
}
