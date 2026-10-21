#ifndef SE_INCL_SE1GAMEINFO_H
#define SE_INCL_SE1GAMEINFO_H
#ifdef PRAGMA_ONCE
  #pragma once
#endif

#include <Engine/Base/CTString.h>
#include <string>
#include <vector>

// The resolved game profile, copied from its `[game.<name>]` config table (by
// name or by detection); every game, shipped or not, is only config data. The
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

// Returns the active game profile; every field is "" until one is resolved.
ENGINE_API const Se1GameInfo &SE_GetGameInfo(void);

// True once a profile has been chosen (SE_SetGameInfo).
// The engine applies the module suffix from the profile only when resolved, so
// apps that never resolve a game keep the ModEXT.txt/default behaviour.
ENGINE_API bool SE_GameInfoResolved(void);

// Sets the active profile from a resolved `[game.<name>]` (all fields).
ENGINE_API void SE_SetGameInfo(const char *id, const char *moduleSuffix,
                               const char *dataTestFile, const char *gameName,
                               const char *firstLevel, const char *introLevel,
                               const char *techTestLevel, const char *trainingLevel);

// The config games whose markers best match the install in `dataDir`: a profile
// scores 2 when `ModEXT.txt` holds its `modext`, plus 1 when its
// `data_test_file` exists. Returns the ids with the top score (none when nothing
// matches; more than one is a tie the caller must not guess). Needs SE_ConfigLoad.
ENGINE_API std::vector<std::string> SE_DetectGames(const char *dataDir);

// True when the directory carries a detection marker (ModEXT.txt or any
// profile's `data_test_file`). Needs SE_ConfigLoad.
ENGINE_API bool SE_IsGameDir(const char *dataDir);

#endif
