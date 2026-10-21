-- The options menu (see main.lua for the fields).
return {
  name = "Options",
  title = "OPTIONS",
  items = {
    video_options = {
      order = 10,
      text = "VIDEO OPTIONS",
      tip = "set video mode and driver",
      action = function()
        open_menu("video_options")
      end,
    },
    audio_options = {
      order = 20,
      text = "AUDIO OPTIONS",
      tip = "set audio quality and volume",
      action = function()
        open_menu("audio_options")
      end,
    },
    players_and_controls = {
      order = 30,
      text = "PLAYERS AND CONTROLS",
      tip = "change currently active player or adjust controls",
      action = actions.players_controls_options,
    },
    ui_settings = {
      order = 40,
      text = "UI SETTINGS",
      tip = "appearance presets for the HUD, console and NETRICSA",
      action = function()
        open_menu("ui_settings")
      end,
    },
    network_connection = {
      order = 50,
      text = "NETWORK CONNECTION",
      tip = "choose your connection parameters",
      action = actions.network_settings,
    },
    advanced_options = {
      order = 60,
      text = "ADVANCED OPTIONS",
      tip = "for advanced users only",
      action = actions.advanced_options,
    },
    execute_addon = {
      order = 70,
      text = "EXECUTE ADDON",
      tip = "choose from list of addons to execute",
      action = actions.addons,
    },
  },
}
