#ifndef SE_INCL_SE1CONFIG_H
#define SE_INCL_SE1CONFIG_H
#ifdef PRAGMA_ONCE
  #pragma once
#endif

#include <Engine/Base/Base.h>
#include <map>
#include <string>
#include <vector>

// A game as the merged configuration defines it. Names are config data, not code:
//   - a game type is a shipped `[type.<name>]` (games/**/game.toml): what the code
//     once had as conditionals (module suffix, markers, levels, `fallbacks`);
//   - a game is an install, a user `[game.<name>]`: its `type`, its data `folders`
//     (load order, base game first), its `gro` archives and its own settings, which
//     may also set any of its type's keys.
struct Se1GameProfile {
  std::string id;             // the game type
  std::string install;        // the install's name, "" for a bare type
  std::vector<std::string> folders; // the install's content folders, in load order
  std::vector<std::string> gro;     // the install's extra archives, in load order
  std::string moduleSuffix;
  std::string dataTestFile;
  std::string modext;         // `modext`: the ModEXT.txt marker an install of it carries
  std::string gameName;
  std::string firstLevel;
  std::string introLevel;
  std::string techTestLevel;
  std::string trainingLevel;
  std::vector<std::string> fallbacks; // game ids whose games/ data this one layers on (root-first)
  std::vector<std::string> baseGro;   // `base_gro`: the game's own archives, by file name
};

// Loads the merged SE1 configuration:
//   1. every shipped games/**/game.toml game type (so any [type.<name>] exists)
//   2. user $XDG_CONFIG_HOME/SE1/config.toml ([general], then [game.<name>])
//   3. user $XDG_CONFIG_HOME/SE1/<name>.toml (runtime settings)
// Later layers win. Missing or malformed files are ignored. `<name>` is the
// active install, else the active game type (SE_GameConfigName).
ENGINE_API void SE_ConfigLoad(void);

// The user config directory, $XDG_CONFIG_HOME/SE1 (default ~/.config/SE1); the
// editors keep their preferences there too.
ENGINE_API std::string SE_ConfigDir(void);

// The merged configuration rendered as TOML text.
ENGINE_API std::string SE_ConfigDump(void);

// Returns the string at a dotted key (e.g. "type.tfe.id"), or "" if absent.
ENGINE_API std::string SE_ConfigGetString(const char *key);

// A key of the active game: its install's `[game.<name>]` (or the settings table of
// its type's name), else its `[type.<type>]`; "" if neither sets it.
ENGINE_API std::string SE_ConfigGetGameString(const char *key);

// Resolves a game type, case-insensitively (exact key first, then a scan of [type]).
// Returns false if no type has that name.
ENGINE_API bool SE_ConfigResolveType(const char *name, Se1GameProfile &out);

// Resolves an install: its `[game.<name>]` over its `type` (or typeOverride, from
// --game). Returns false, with the reason in *pstrError, if the name is undefined, it
// has no type or the type is unknown.
ENGINE_API bool SE_ConfigResolveGame(const char *name, Se1GameProfile &out,
                                     const char *typeOverride = NULL, std::string *pstrError = NULL);

// The shipped data directories of the active game, highest priority first: its
// own (where its game.toml is), those of its `fallbacks` chain, the folders those
// sit in below games/ (games/Sam1), then games/base.
ENGINE_API std::vector<std::string> SE_ConfigDataDirs(void);

// The names of every `[game.<name>]` (installs) in config, as written.
ENGINE_API std::vector<std::string> SE_ConfigGameIds(void);
// The names of every `[type.<name>]` (game types), as written.
ENGINE_API std::vector<std::string> SE_ConfigTypeIds(void);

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
// --check-data: reads every NETRICSA model the way the game does and prints each
// key no reader knows and each one of the wrong type; returns how many there were.
ENGINE_API int SE_ConfigCheckData(void);

// Fills the computer-preview floor model/texture for the active game (from
// `game.<id>.floor_model`/`floor_texture`, defaulting to the base paths).
ENGINE_API void SE_ConfigGetCompModelFloor(std::string &model, std::string &texture);

// One drawable element of a screen's layout. Every field is optional; a preset
// that does not name it inherits the value from `base` or the screen's own
// defaults. Values are in the screen's 640x480 design space.
struct Se1UiElement {
  bool enabled = true;
  bool hasEnabled = false;
  bool hasScale = false;
  bool hasColAdjust = false;
  float scale = 1.0f;
  float colAdjust = 0.0f;
  std::vector<std::string> icons;    // alternative icons (e.g. armor sizes)
  std::vector<float> cuts;           // value thresholds selecting one of `icons`
};

// Layout of a screen, parsed from `[layout]` (scalars -> `values`) and
// `[layout.<element>]` tables. Keeping it open means one parser serves the HUD
// today and console/loading/map later, and a preset can add a key without
// changing the config struct.
struct Se1UiLayout {
  std::map<std::string,double> values;
  std::map<std::string,Se1UiElement> elements;
  double value(const std::string &key, double fallback) const {
    std::map<std::string,double>::const_iterator it = values.find(key);
    return (it == values.end()) ? fallback : it->second;
  }
  const Se1UiElement *element(const std::string &key) const {
    std::map<std::string,Se1UiElement>::const_iterator it = elements.find(key);
    return (it == elements.end()) ? NULL : &it->second;
  }
};

// A place on a map screen: its picture at `x`,`y` (in the map image's pixels;
// `texture` resolves like a [textures] value) and the dotted paths leaving it.
// A location's index in the list is its level bit.
struct Se1UiMapPath {
  std::string toName;                           // the location it leads to
  int to = -1;                                  // its index, resolved on load
  std::vector<std::pair<float,float> > dots;
};
// A logo a menu draws in one corner (`[[logos]]`): `size` is its width in
// 640x480 units (the height keeps the texture's aspect), `margin` its distance
// from the corner's two edges, `menu` the menu it is on ("main", "audio").
struct Se1UiLogo {
  std::string menu = "main";
  std::string texture;
  std::string corner = "bottom_right";   // top_left, top_right, bottom_left, bottom_right
  float size = 50.0f;
  float margin[2] = { 16.0f, 16.0f };
};
struct Se1UiLocation {
  std::string name;
  std::string texture;
  float x = 0.0f, y = 0.0f;
  bool cover = false;   // a full-size cover shown alone while it is the only level
  std::vector<Se1UiMapPath> paths;
};
// One background layer. `texture` is a [textures] key (clouds, grid), or
// "menu_art" for the menu artwork. It tiles `stretch` screen pixels per texel -
// per 640 pixels of the port (`scale_by = "port"`), of the whole screen
// ("screen"), or plain pixels ("pixels") - offset by `offset` + `drift` *
// sin(`speed` * t + `phase`) texels on each axis.
struct Se1UiCloudLayer {
  std::string texture = "clouds";
  std::string scaleBy = "port";
  float stretch = 0.5f;
  float offset[2] = {0.0f, 0.0f};
  float drift[2] = {0.0f, 0.0f};
  float speed[2] = {0.0f, 0.0f};
  float phase[2] = {0.0f, 0.0f};
  int tint = 0x000000;                 // RGB; the alpha comes from `alpha`
  float alpha = 0.5f;                  // of the screen's fade
};

// One UI appearance preset: the colours and asset paths that a screen (hud,
// console, netricsa) draws itself with. Screens differ in which keys they read,
// so both maps are open - a preset only carries what its screen uses.
//
// Colours are packed COLOR (0xAARRGGBB), matching the `col_light` convention in
// the model data. `base` names another preset of the same screen whose values
// this one inherits; the child's own keys win.
struct Se1UiPreset {
  std::string name;
  std::string description;
  std::string base;
  std::string preview;   // sample content a settings preview shows (a NETRICSA message)
  std::map<std::string,int> colors;
  std::map<std::string,std::string> textures;
  // `[files]`: other data paths a screen reads (text, music), each a string or a
  // list of them; the paths are used as given.
  std::map<std::string, std::vector<std::string> > files;
  const std::vector<std::string> &fileList(const std::string &key) const {
    static const std::vector<std::string> none;
    std::map<std::string, std::vector<std::string> >::const_iterator it = files.find(key);
    return it == files.end() ? none : it->second;
  }
  std::string file(const std::string &key, const std::string &fallback) const {
    const std::vector<std::string> &v = fileList(key);
    return v.empty() ? fallback : v[0];
  }
  Se1UiLayout layout;
  std::vector<Se1UiLocation> locations;   // [[locations]] (map screens)
  std::vector<Se1UiLogo> logos;           // [[logos]] (menu screens)
  // Backgrounds by name, each a list of layers drawn bottom-up
  // (`[[background.screen]]`, `[[background.panel]]`, ...). A list a preset names
  // replaces its parent's; a name it lacks falls back to "screen".
  std::map<std::string, std::vector<Se1UiCloudLayer> > backgrounds;
  const std::vector<Se1UiCloudLayer> *background(const char *name) const {
    std::map<std::string, std::vector<Se1UiCloudLayer> >::const_iterator it = backgrounds.find(name);
    if (it == backgrounds.end()) it = backgrounds.find("screen");
    return it == backgrounds.end() ? NULL : &it->second;
  }
  int floorTint = -1;                  // NETRICSA model floor light; <0 = white
  bool hasColor(const std::string &key) const { return colors.find(key) != colors.end(); }
  int color(const std::string &key, int fallback) const {
    std::map<std::string,int>::const_iterator it = colors.find(key);
    return (it == colors.end()) ? fallback : it->second;
  }
  // `[textures] pattern` (e.g. 'TexturesMP\Interface\{key}.tex') names the art a
  // preset does not list: {key} becomes the key. A listed bare name ('HSuper')
  // goes through the pattern too; a listed path with a folder is used as given.
  // Retail art is looked up in .gro archives, which match names case-insensitively.
  std::string texturePattern;
  std::string texture(const std::string &key, const std::string &fallback) const {
    std::map<std::string,std::string>::const_iterator it = textures.find(key);
    if (it != textures.end()) return texturePath(it->second);
    return texturePattern.empty() ? fallback : texturePath(key);
  }
  // A [textures]-style value: a path with a folder as given, a bare name through
  // the pattern.
  std::string texturePath(const std::string &value) const {
    if (value.empty() || value.find_first_of("\\/") != std::string::npos) return value;
    std::string path = texturePattern.empty() ? std::string("{key}.tex") : texturePattern;
    const size_t at = path.find("{key}");
    if (at != std::string::npos) path.replace(at, 5, value);
    return path;
  }
  // Whether the preset itself names `key`, rather than only deriving it.
  bool listsTexture(const std::string &key) const { return textures.find(key) != textures.end(); }
};

// Fills `out` with the preset named `name` for `screen` ("hud", "console",
// "netricsa") for the active game. Names match case-insensitively, as the rest of
// the engine does. Returns false if no such preset is in scope.
ENGINE_API bool SE_ConfigGetUiPreset(const char *screen, const char *name,
                                     Se1UiPreset &out);

// Fills `out` with the default preset for `screen`: the one `game.<id>.<screen>`
// names, else the one named after the game, else after the nearest game in its
// `fallbacks` chain. Returns false when there is none, so callers keep their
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
