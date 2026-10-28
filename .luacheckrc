-- Lint for the shipped Lua scripts: `luacheck games`. tools/check.sh runs it.
-- Scripts run on LuaJIT and PUC Lua 5.1, in the engine's sandbox.
std = "lua51"
-- the sandbox removes these from the standard library
not_globals = {
  "dofile", "loadfile", "load", "loadstring", "setfenv", "getfenv", "newproxy",
  "module", "io", "os", "debug", "package",
}
-- what the engine gives every script (Sources/Engine/Script/Se1Lua.cpp) and menus
-- (Sources/SeriousSam/Menu.cpp, LuaMenuBindings)
read_globals = {
  "se", "game", "cvar", "setcvar", "tr", "super", "here", "items", "weapon", "ammo", "projectile",
  "actions", "difficulty", "open_menu", "menu_enabled", "set_custom_level",
  "start_single_player_game", "player_name", "is_server", "is_recording_demo",
  "running_single_player", "host_address", "join_address", "connection_name",
  "refresh", "sound_format", "set_sound_format", "audio_drivers", "audio_auto_adjust",
  "game_types", "custom_level", "level_title", "validate_level",
  "video_adapters", "video_aspects", "video_resolutions", "video_current", "video_apply",
}
max_line_length = false -- stylua owns the width (its 110 is a target, not a limit)
