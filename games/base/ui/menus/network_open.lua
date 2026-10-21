-- The server address and port to join (see main.lua for the fields).
local function field(order, row, label, tip, get, set, max)
  return {
    label = {
      order = order,
      kind = "text",
      box = "medium_left",
      offset = "profile",
      row = row,
      align = -1,
      font = "medium",
      text = label,
      same_row = true,
    },
    field = {
      order = order + 1,
      kind = "edit",
      box = "medium_middle",
      offset = "profile",
      tip = tip,
      max_length = max,
      get = get,
      on_change = set,
    },
  }
end

local address = field(10, 1, "Address:", "specify server address", function()
  return cvar("gam_strJoinAddress")
end, function(text)
  setcvar("gam_strJoinAddress", text)
end, 20)

local port = field(20, 2, "Port:", "specify server address", function()
  return tostring(cvar("net_iPort"))
end, function(text)
  setcvar("net_iPort", tonumber(text) or cvar("net_iPort"))
end, 10)

return {
  name = "NetworkOpen",
  title = "JOIN",
  items = {
    address_label = address.label,
    address = address.field,
    port_label = port.label,
    port = port.field,
    join = {
      order = 30,
      text = "Join",
      box = "medium_middle",
      offset = "profile",
      font = "medium",
      align = 0,
      default = true,
      action = actions.join_network_game,
    },
  },
}
