-- Start a network game server (see main.lua for the fields). The settings are
-- written as they change; START picks the local players next.
local session = require("ui.menus.session")
local function choice(order, row, text, tip, values, cvar_name, from, to)
  return {
    order = order,
    kind = "choice",
    row = row,
    text = text,
    tip = tip,
    values = values,
    get = function()
      return from(cvar(cvar_name))
    end,
    on_change = function(value)
      setcvar(cvar_name, to(value))
    end,
  }
end

local function players()
  local list = {}
  for count = 2, 16 do
    list[#list + 1] = tostring(count)
  end
  return list
end

local function from_zero(value)
  return value + 1
end
local function to_zero(value)
  return value - 1
end

return {
  name = "NetworkStart",
  title = "START SERVER",
  on_open = function()
    if cvar("gam_ctMaxPlayers") < 2 or cvar("gam_ctMaxPlayers") > 16 then
      setcvar("gam_ctMaxPlayers", 2)
    end
    validate_level(cvar("gam_iStartMode"))
  end,
  items = {
    session_name = {
      order = 10,
      kind = "edit",
      row = 1,
      caption = "Session name:",
      tip = "name the session to start",
      get = function()
        return cvar("gam_strSessionName")
      end,
      on_change = function(text)
        setcvar("gam_strSessionName", text)
      end,
    },
    game_type = session.game_type(20),
    difficulty = session.difficulty(30),
    level = session.level(40, actions.select_level_network),
    max_players = choice(
      50,
      nil,
      "Max players:",
      "choose maximum allowed number of players",
      players(),
      "gam_ctMaxPlayers",
      function(count)
        return count - 1
      end,
      function(value)
        return value + 1
      end
    ),
    wait_all = choice(
      60,
      nil,
      "Wait for all players:",
      "if on, game won't start until all players have joined",
      { "No", "Yes" },
      "gam_bWaitAllPlayers",
      from_zero,
      to_zero
    ),
    visible = choice(
      70,
      nil,
      "Server visible:",
      "invisible servers are not listed, cleints have to join manually",
      { "No", "Yes" },
      "ser_bEnumeration",
      from_zero,
      to_zero
    ),
    game_options = session.game_options(80, actions.game_options_network),
    start = {
      order = 90,
      text = "START",
      row = 7,
      default = true,
      action = actions.start_network_game,
    },
  },
}
