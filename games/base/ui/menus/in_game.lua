-- The in-game menu (see main.lua for the fields).

-- The two status lines at the top: who is playing, or where the game is hosted
-- or connected to.
local function status(line)
  if running_single_player() then
    if line == 1 then
      return string.format(tr("Player: %s"), player_name())
    end
    return ""
  end
  if is_server() then
    if line == 2 then
      return ""
    end
    local host, address = host_address()
    local name = host == "" and tr("<not started yet>") or (host .. " (" .. address .. ")")
    return tr("Address: ") .. name
  end
  if line == 1 then
    return tr("Connected to: ") .. join_address()
  end
  local connection = connection_name()
  return tr("Connection: ") .. (connection ~= "" and connection or tr("<not adjusted>"))
end

local function server_only()
  return is_server()
end

return {
  name = "InGame",
  title = "GAME",
  items = {
    status1 = {
      order = 10,
      label = true,
      box = "medium",
      row = -9,
      align = -1,
      text = function()
        return status(1)
      end,
    },
    status2 = {
      order = 20,
      label = true,
      box = "medium",
      align = -1,
      text = function()
        return status(2)
      end,
    },
    quick_load = {
      order = 30,
      text = "QUICK LOAD",
      row = -1,
      tip = "load a quick-saved game (F9)",
      action = actions.current_quick_load,
      enabled = server_only,
    },
    quick_save = {
      order = 40,
      text = "QUICK SAVE",
      tip = "quick-save current game (F6)",
      action = actions.quick_save,
      enabled = server_only,
    },
    load = {
      order = 50,
      text = "LOAD",
      tip = "load a saved game",
      action = actions.current_load,
      enabled = server_only,
    },
    save = {
      order = 60,
      text = "SAVE",
      tip = "save current game (each player has own slots!)",
      action = actions.current_save,
      enabled = server_only,
    },
    demo = {
      order = 70,
      text = function()
        return is_recording_demo() and "STOP RECORDING" or "RECORD DEMO"
      end,
      tip = function()
        return is_recording_demo() and "stop current recording" or "start recording current game"
      end,
      action = function()
        if is_recording_demo() then
          actions.stop_recording()
        else
          actions.record_demo()
        end
      end,
    },
    high_scores = {
      order = 80,
      text = "HIGH SCORES",
      tip = "view list of top ten best scores",
      action = function()
        open_menu("high_scores", "current")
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
    stop_game = {
      order = 100,
      text = "STOP GAME",
      tip = "stop currently running game",
      action = actions.stop_game,
    },
    quit = { order = 110, text = "QUIT", tip = "exit game immediately", action = actions.quit },
  },
}
