#ifndef SE_INCL_SE1CONFIG_H
#define SE_INCL_SE1CONFIG_H
#ifdef PRAGMA_ONCE
  #pragma once
#endif

#include <Engine/Base/Base.h>
#include <string>
#include <vector>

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

// Per-level illumination/texture fixups, shipped as data under games/ (see
// games/Sam1/TFE/fixups.toml) and driven by a generic pass in the game code.

// A dark `fix_texture` light placement (illumination fixup method 2).
struct Se1FixLevelLight {
  float x, y, z;    // world-space position
  float falloff;    // light fall-off range
};

// A brush-polygon texture rule (illumination fixup method 1). Every polygon
// whose second texture name starts with one of `match` gets `color` (and, when
// `setBlend`, `blend`). `baseGameOnly` skips the rule when a mod is loaded.
struct Se1FixTextureRule {
  std::vector<std::string> match;  // texture-name prefixes
  unsigned int color;              // packed Croteam RGBA COLOR
  bool setBlend;                   // apply `blend` when true
  unsigned int blend;              // bpt_ubBlend value
  bool baseGameOnly;               // only when no mod is loaded
};

// All fixups defined for one level (empty when the level has none).
struct Se1LevelFixups {
  std::vector<Se1FixLevelLight> lights;
  std::vector<Se1FixTextureRule> textures;
};

// Fills `out` with the fixups for `level` (world file name without extension),
// from the merged `[levels."<level>"]` config table. Returns true if defined.
ENGINE_API bool SE_ConfigGetLevelFixups(const char *level, Se1LevelFixups &out);

#endif
