-- The options menu (see main.lua for the fields).
return {
  name = "Options",
  title = "OPTIONS",
  items = {
    { text = "VIDEO OPTIONS", tip = "set video mode and driver", action = "video_options" },
    { text = "AUDIO OPTIONS", tip = "set audio quality and volume", action = "audio_options" },
    { text = "PLAYERS AND CONTROLS", tip = "change currently active player or adjust controls",
      action = "players_controls_options" },
    { text = "UI SETTINGS", tip = "appearance presets for the HUD, console and NETRICSA", action = "ui_settings" },
    { text = "NETWORK CONNECTION", tip = "choose your connection parameters", action = "network_settings" },
    { text = "ADVANCED OPTIONS", tip = "for advanced users only", action = "advanced_options" },
    { text = "EXECUTE ADDON", tip = "choose from list of addons to execute", action = "addons" },
  },
}
