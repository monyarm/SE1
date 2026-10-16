#ifndef SE_INCL_SE1CONFIG_H
#define SE_INCL_SE1CONFIG_H
#ifdef PRAGMA_ONCE
  #pragma once
#endif

#include <Engine/Base/Base.h>
#include <string>

// A game as defined by the merged configuration. Game names are config data,
// not code: every game lives under a `[game.<name>]` table.
struct Se1GameProfile {
  std::string id;
  std::string moduleSuffix;
  std::string dataTestFile;
  std::string gameName;
  std::string firstLevel;
  std::string introLevel;
  std::string techTestLevel;
  std::string trainingLevel;
};

// Loads the merged SE1 configuration:
//   1. every shipped games/**/game.toml profile (so any [game.<name>] exists)
//   2. user $XDG_CONFIG_HOME/SE1/config.toml ([general], then [game.<name>])
//   3. user $XDG_CONFIG_HOME/SE1/<game>.toml (runtime settings)
// Later layers win. Missing or malformed files are ignored. `<game>` is the
// active game id from SE_GetGameInfo().
ENGINE_API void SE_ConfigLoad(void);

// The merged configuration rendered as TOML text.
ENGINE_API std::string SE_ConfigDump(void);

// Returns the string at a dotted key (e.g. "game.tfe.id"), or "" if absent.
ENGINE_API std::string SE_ConfigGetString(const char *key);

// Resolves a game name to its config, case-insensitively (exact key first, then
// a case-insensitive scan of [game]). Returns false if the name is undefined.
ENGINE_API bool SE_ConfigResolveGame(const char *name, Se1GameProfile &out);

#endif
