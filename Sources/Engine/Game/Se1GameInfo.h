#ifndef SE_INCL_SE1GAMEINFO_H
#define SE_INCL_SE1GAMEINFO_H
#ifdef PRAGMA_ONCE
  #pragma once
#endif

#include <Engine/Base/CTString.h>

// The built-in games that can be auto-detected. This enum is a
// detection/fallback selector only: the active game's identity is the resolved
// profile's `id` (config data), so no code special-cases a game by name.
enum class Se1Game { TFE = 0, TSE = 1 };

// The resolved game profile. `id`/`moduleSuffix`/`dataTestFile` are the single
// source of truth for the active game (there is no separate enum field that can
// drift); they come from detection or from a `[game.<name>]` config table. The
// remaining fields are the game's startup data (engine game id and default
// level paths) so shared C++ can branch on the profile instead of compile-time
// `FIRST_ENCOUNTER` constants.
struct Se1GameInfo {
  const char *id;            // "tfe" / "tse" / any config-defined name
  const char *moduleSuffix;  // "" / "MP"
  const char *dataTestFile;  // gro probed for detection
  const char *gameName;      // engine game id, e.g. "serioussam"/"serioussamse"
  const char *firstLevel;    // default first level
  const char *introLevel;    // intro level
  const char *techTestLevel; // tech-test level
  const char *trainingLevel; // training level
};

// Returns the active game profile. Defaults to TFE.
ENGINE_API const Se1GameInfo &SE_GetGameInfo(void);

// True once detection/config has chosen a profile (SE_SetGame/SE_SetGameInfo).
// The engine applies the module suffix from the profile only when resolved, so
// apps that never resolve a game keep the ModEXT.txt/default behaviour.
ENGINE_API bool SE_GameInfoResolved(void);

// Selects the built-in game by detection result (the fallback selector); config
// can then override the profile via SE_SetGameInfo().
ENGINE_API void SE_SetGame(Se1Game game);

// Overrides the active profile from a resolved `[game.<name>]` (all fields).
ENGINE_API void SE_SetGameInfo(const char *id, const char *moduleSuffix,
                               const char *dataTestFile, const char *gameName,
                               const char *firstLevel, const char *introLevel,
                               const char *techTestLevel, const char *trainingLevel);

// Detects the game installed in a data directory (ModEXT.txt + gro sniff).
// Returns Se1Game::TFE as the fallback.
ENGINE_API Se1Game SE_DetectGame(const char *dataDir);

// True when the directory carries a detection marker (ModEXT.txt or a data .gro).
ENGINE_API bool SE_IsGameDir(const char *dataDir);

#endif
