#ifndef SE_INCL_SE1CONFIG_H
#define SE_INCL_SE1CONFIG_H
#ifdef PRAGMA_ONCE
  #pragma once
#endif

#include <Engine/Base/Base.h>
#include <map>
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

// One UI appearance preset: the colours and asset paths that a screen (hud,
// console, netricsa) draws itself with. Screens differ in which keys they read,
// so both maps are open - a preset only carries what its screen uses.
//
// Colours are packed COLOR (0xAARRGGBB), matching the `col_light` convention in
// the model data.
struct Se1UiPreset {
  std::string name;
  std::string description;
  std::map<std::string,int> colors;
  std::map<std::string,std::string> textures;
  // Background clouds: `type` selects the animation, which is the only thing
  // that differed between the three hardcoded cloud routines.
  std::string cloudsType = "single";   // parallax2 | single | light
  float cloudsScale = 0.5f;
  float cloudsScroll[2] = {2.0f, 10.0f};
  int cloudsTint = -1;                 // <0 = unset
  bool hasColor(const std::string &key) const { return colors.find(key) != colors.end(); }
  int color(const std::string &key, int fallback) const {
    std::map<std::string,int>::const_iterator it = colors.find(key);
    return (it == colors.end()) ? fallback : it->second;
  }
  std::string texture(const std::string &key, const std::string &fallback) const {
    std::map<std::string,std::string>::const_iterator it = textures.find(key);
    return (it == textures.end()) ? fallback : it->second;
  }
};

// Fills `out` with the preset named `name` for `screen` ("hud", "console",
// "netricsa") for the active game. Names match case-insensitively, as the rest of
// the engine does. Returns false if no such preset is in scope.
ENGINE_API bool SE_ConfigGetUiPreset(const char *screen, const char *name,
                                     Se1UiPreset &out);

// Fills `out` with the preset `game.<id>.<screen>` names as the default for
// `screen`. Returns false when the profile names none, so callers keep their
// compiled-in values.
ENGINE_API bool SE_ConfigGetUiDefault(const char *screen, Se1UiPreset &out);

// Resolves the preset a screen should actually draw with: `chosen` if non-empty
// (the player's own pick, held in a `persistent` shell symbol like every other
// option) and in scope, otherwise the shipped game default.
ENGINE_API bool SE_ConfigGetUiSelected(const char *screen, const char *chosen,
                                       Se1UiPreset &out);

// Every preset name available for `screen`, for pickers and --dump-config.
ENGINE_API void SE_ConfigListUiPresets(const char *screen,
                                       std::vector<std::string> &out);

// True when every asset the preset names is actually present in the game's
// content. Presets whose files are missing (the wrong game, a removed asset)
// stay in the list so the player can see the choice, but must not be selected,
// so a picker can show them disabled instead of applying them and drawing
// nothing. `missing` names the first asset that is not there.
ENGINE_API bool SE_ConfigVerifyUiPreset(const Se1UiPreset &preset,
                                        std::string &missing);

#endif
