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
  std::vector<std::string> fallbacks; // game ids whose games/ data this one layers on (root-first)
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

// --- Computer-console preview models ----------------------------------------
// Per-model data for SetupCompModel_t()'s computer preview, shipped as
// games/Sam1/<GAME>/models/<Name>.toml and overridable through the user config
// ([models.<Name>] in $XDG_CONFIG_HOME/SE1/config.toml or <game>.toml). The
// anim/attachment indices are the numeric model-format enum values (from the
// per-model headers under Sources/Models*/...).

// One attachment of a preview model. `angle` is an optional relative
// orientation tweak applied after the attachment is added.
struct Se1CompModelAttachment {
  int position;                        // attachment slot index
  int anim;                            // looping animation index
  std::string model;                   // .mdl
  std::string texture;                 // .tex
  std::string reflection;              // optional .tex
  std::string specular;                // optional .tex
  bool hasAngle;                       // apply `angle` when true
  float angle[3];                      // relative orientation (degrees)
  bool hasStretch;                     // apply `stretch` when true
  float stretch[3];                    // stretch (e.g. -1 on a mirrored hand)
  std::vector<Se1CompModelAttachment> attachments;  // nested attachments
};

// A computer-preview model definition. Every optional field carries a
// `has*` presence flag so an absent value keeps the reset-default value.
struct Se1CompModel {
  std::string model;                   // base .mdl
  std::string texture;                 // base .tex
  std::string bump;                    // optional detail .tex
  std::string reflection;              // optional base reflection .tex
  std::string specular;                // optional base specular .tex
  bool hasAnim;                        // looping animation index set
  int anim;
  bool hasPlacement;                   // `placement = { pos, angle }` set
  float pos[3];                        // _plModel position
  float angle[3];                      // _plModel orientation (degrees)
  bool hasRotation;                    // `rotation` set
  float rotation[3];                   // _aRotation (degrees)
  bool hasFov;                         // `fov` set
  float fov;
  bool hasLightDir;                    // `light_dir` set
  float lightDir[3];
  bool hasColLight;                    // `col_light` set
  unsigned int colLight;               // packed COLOR
  bool hasColAmbient;                  // `col_ambient` set
  unsigned int colAmbient;             // packed COLOR
  bool hasColBlend;                    // `col_blend` set
  unsigned int colBlend;               // packed COLOR
  bool hasParticleType;                // `particle_type` set
  int particleType;                    // 0 = none
  bool hasFloor;                       // `has_floor` set
  bool floor;
  bool hasFloorY;                      // `floor_y` set
  float floorY;
  bool hasStretch;                     // `stretch` set
  bool stretchRelative;                // `stretch` is a multiplier, not absolute
  float stretch[3];
  std::vector<Se1CompModelAttachment> attachments;
};

// Fills `out` with the preview-model definition named `name` for the active
// game. Returns true if such data exists (an absent model falls back to the
// compiled-in if/else chain).
ENGINE_API bool SE_ConfigGetCompModel(const char *name, Se1CompModel &out);

// Fills the computer-preview floor model/texture for the active game (from
// `game.<id>.floor_model`/`floor_texture`, defaulting to the base paths).
ENGINE_API void SE_ConfigGetCompModelFloor(std::string &model, std::string &texture);

#endif
