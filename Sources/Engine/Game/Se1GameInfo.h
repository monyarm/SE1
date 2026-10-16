#ifndef SE_INCL_SE1GAMEINFO_H
#define SE_INCL_SE1GAMEINFO_H
#ifdef PRAGMA_ONCE
  #pragma once
#endif

#include <Engine/Base/CTString.h>

enum class Se1Game { TFE = 0, TSE = 1 };

struct Se1GameInfo {
  Se1Game     game;
  const char *id;            // "tfe" / "tse"
  const char *moduleSuffix;  // "" / "MP"
  const char *dataTestFile;  // gro probed for detection
};

// Returns the active game profile. Defaults to TFE.
ENGINE_API const Se1GameInfo &SE_GetGameInfo(void);
ENGINE_API void SE_SetGame(Se1Game game);

// Overrides the active profile's reported id/suffix/data file from config.
// (Game names are config data; this is how a resolved [game.<name>] is applied.)
ENGINE_API void SE_SetGameInfo(const char *id, const char *moduleSuffix,
                               const char *dataTestFile);

// Detects the game installed in a data directory (ModEXT.txt + gro sniff).
// Returns Se1Game::TFE as the fallback.
ENGINE_API Se1Game SE_DetectGame(const char *dataDir);

#endif
