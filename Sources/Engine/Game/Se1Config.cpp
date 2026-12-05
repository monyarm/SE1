#include "Engine/Game/Se1Config.h"
#include "Engine/Game/Se1GameInfo.h"

#define TOML_EXCEPTIONS 0
#include <toml++/toml.hpp>

#include <string>
#include <vector>
#include <sstream>
#include <algorithm>
#include <cstdlib>
#include <cctype>
#include <set>
#include <sys/stat.h>
#include "Engine/Base/PosixCompat.h"
#include <dirent.h>
#include <Engine/Base/Stream.h>
#ifdef PLATFORM_UNIX
  #include <unistd.h>
#endif

// The merged configuration. Rebuilt on every SE_ConfigLoad().
static toml::table _merged;

static bool file_exists(const std::string &p) {
  struct stat st;
  return stat(p.c_str(), &st) == 0;
}

// $XDG_CONFIG_HOME/SE1, defaulting to ~/.config/SE1 (on Windows, where HOME is
// usually unset, %APPDATA%\SE1).
static std::string config_dir(void) {
  const char *xdg = getenv("XDG_CONFIG_HOME");
  if (xdg != NULL && xdg[0] != 0) return std::string(xdg) + "/SE1";
  const char *home = getenv("HOME");
#ifdef _WIN32
  const char *appdata = getenv("APPDATA");
  if (home == NULL && appdata != NULL && appdata[0] != 0) return std::string(appdata) + "/SE1";
#endif
  if (home == NULL) home = ".";
  return std::string(home) + "/.config/SE1";
}

std::string SE_ConfigDir(void) { return config_dir(); }

static std::string to_lower(const std::string &s) {
  std::string r = s;
  for (char &c : r) c = (char)tolower((unsigned char)c);
  return r;
}

// Deep merge: later tables/keys win; nested tables merge recursively.
static void deep_merge(toml::table &dst, toml::table &src) {
  for (auto &&[k, v] : src) {
    toml::node *cur = dst.get(k);
    if (cur != NULL && cur->is_table() && v.is_table())
      deep_merge(*cur->as_table(), *v.as_table());
    else
      dst.insert_or_assign(k, v);
  }
}

// Returns the sub-table at `key`, creating an empty one if needed.
static toml::table &subtable(toml::table &t, const char *key) {
  toml::node *n = t.get(key);
  if (n == NULL || !n->is_table()) {
    t.insert_or_assign(key, toml::table{});
    n = t.get(key);
  }
  return *n->as_table();
}

// Deep-merges a file's top-level tables into _merged (no-op if absent/invalid).
static void merge_file(const std::string &path) {
  if (!file_exists(path)) return;
  toml::parse_result r = toml::parse_file(path);
  if (!r) return;
  deep_merge(_merged, r.table());
}

// Merges user config.toml: [general] at top level, then every [game.<name>] (an
// install, or the settings of the game type of that name).
static void merge_user_config(const std::string &path) {
  if (!file_exists(path)) return;
  toml::parse_result r = toml::parse_file(path);
  if (!r) return;
  toml::table &cfg = r.table();

  toml::node *gen = cfg.get("general");
  if (gen != NULL && gen->is_table())
    deep_merge(subtable(_merged, "general"), *gen->as_table());

  toml::node *game = cfg.get("game");
  if (game != NULL && game->is_table())
    deep_merge(subtable(_merged, "game"), *game->as_table());
}

// The final path component of `p` (no trailing slash expected).
static std::string base_name(const std::string &p) {
  size_t s = p.find_last_of('/');
  return (s == std::string::npos) ? p : p.substr(s + 1);
}

// Kind of shipped data toml under games/.
enum Se1DataKind {
  SE1_DATA_NONE = 0,
  SE1_DATA_PROFILE,   // game.toml: global [type.<name>] game types
  SE1_DATA_FIXUPS,    // <GAME>/fixups.toml: per-level fixups
  SE1_DATA_MODEL,     // <GAME>/models[/<category>/...]/<Name>.toml
  SE1_DATA_UI,        // <GAME>/ui/<screen>/<Name>.toml
};

// Splits a path into its non-empty '/'-separated components.
static std::vector<std::string> path_components(const std::string &path) {
  std::vector<std::string> comps;
  size_t start = 0;
  while (start <= path.size()) {
    size_t s = path.find('/', start);
    std::string c = (s == std::string::npos) ? path.substr(start)
                                             : path.substr(start, s - start);
    if (!c.empty()) comps.push_back(c);
    if (s == std::string::npos) break;
    start = s + 1;
  }
  return comps;
}

// Classifies a data toml under games/. Per-game files (fixups + models) report
// the owning game id (lowercased) in `game_out`; profiles are global and leave
// it empty. This is the single place that knows the games/ layout, so the
// inheritance chain applies uniformly to every kind of data.
static Se1DataKind classify_data_path(const std::string &path,
                                      std::string &game_out) {
  game_out.clear();
  std::string name = base_name(path);
  if (name == "game.toml") return SE1_DATA_PROFILE;
  if (name == "fixups.toml") {
    size_t s = path.find_last_of('/');
    if (s == std::string::npos) return SE1_DATA_NONE;
    game_out = to_lower(base_name(path.substr(0, s)));
    return SE1_DATA_FIXUPS;
  }
  size_t dot = name.rfind('.');
  if (dot == std::string::npos || name.substr(dot) != ".toml") return SE1_DATA_NONE;
  // A model file is <game>/netricsa/models[/<category>/...]/<Name>.toml: the
  // component before "netricsa" names the game, so subfolders stay transparent.
  // A UI preset is <game>/ui/<screen>/<Name>.toml.
  std::vector<std::string> comps = path_components(path);
  for (size_t i = 2; i < comps.size(); ++i) {
    if (comps[i] == "models" && comps[i - 1] == "netricsa") {
      game_out = to_lower(comps[i - 2]);
      return SE1_DATA_MODEL;
    }
    if (comps[i] == "ui" && i + 1 < comps.size()) {
      game_out = to_lower(comps[i - 1]);
      return SE1_DATA_UI;
    }
  }
  return SE1_DATA_NONE;
}

// Collects every data toml under `dir` (bounded depth, sorted, symlink-safe).
// Which files are actually merged is decided later by the inheritance chain.
static void collect_data_tomls(const std::string &dir, int depth,
                               std::vector<std::string> &out) {
  if (depth > 8) return;
  DIR *d = opendir(dir.c_str());
  if (d == NULL) return;
  std::vector<std::string> subdirs;
  struct dirent *e;
  while ((e = readdir(d)) != NULL) {
    std::string name = e->d_name;
    if (name == "." || name == "..") continue;
    std::string path = dir + "/" + name;
    struct stat st;
    if (lstat(path.c_str(), &st) != 0) continue;
    if (S_ISLNK(st.st_mode)) continue;  // don't follow symlinked dirs/files
    if (S_ISDIR(st.st_mode)) subdirs.push_back(path);
    else {
      std::string owner;
      if (classify_data_path(path, owner) != SE1_DATA_NONE) out.push_back(path);
    }
  }
  closedir(d);
  std::sort(subdirs.begin(), subdirs.end());
  for (const std::string &s : subdirs) collect_data_tomls(s, depth + 1, out);
}

// Merges one games/.../models/<Name>.toml as _merged["models"][<Name>].
static void merge_model_file(const std::string &path) {
  toml::parse_result r = toml::parse_file(path);
  if (!r) return;
  std::string fn = base_name(path);
  size_t dot = fn.rfind('.');
  std::string name = (dot == std::string::npos) ? fn : fn.substr(0, dot);
  subtable(_merged, "models").insert_or_assign(name, r.table());
}

// Merges one games/.../ui/<screen>/<Name>.toml as _merged["ui"][<screen>][<Name>].
// Presets are read-only bundles; which one is in use (and any colour/property
// edits) belongs in the settings file, not here.
static void merge_ui_file(const std::string &path) {
  toml::parse_result r = toml::parse_file(path);
  if (!r) return;
  std::string fn = base_name(path);
  size_t dot = fn.rfind('.');
  std::string name = (dot == std::string::npos) ? fn : fn.substr(0, dot);

  std::string screen;
  std::vector<std::string> comps = path_components(path);
  for (size_t i = 2; i < comps.size(); ++i) {
    if (comps[i] == "ui" && i + 1 < comps.size()) { screen = comps[i + 1]; break; }
  }
  if (screen.empty()) return;
  subtable(subtable(_merged, "ui"), screen.c_str()).insert_or_assign(name, r.table());
}

static int path_depth(const std::string &p) {
  int n = 0;
  for (char c : p) if (c == '/') ++n;
  return n;
}

// Walks up from `start` looking for a directory containing games/base/game.toml.
static bool games_root_from(const std::string &start, std::string &out) {
  std::string d = start;
  for (int i = 0; i < 8 && !d.empty(); ++i) {
    if (file_exists(d + "/games/base/game.toml")) {
      out = d + "/games";
      return true;
    }
    // a macOS app keeps them in Contents/Resources (the walk passes Contents)
    if (file_exists(d + "/Resources/games/base/game.toml")) {
      out = d + "/Resources/games";
      return true;
    }
    // an installed system in <prefix>/share/se1 (the walk from <prefix>/bin passes
    // <prefix>)
    if (file_exists(d + "/share/se1/games/base/game.toml")) {
      out = d + "/share/se1/games";
      return true;
    }
    std::string parent = d;
    if (parent.size() > 1 && parent[parent.size() - 1] == '/') parent.erase(parent.size() - 1);
    size_t slash = parent.find_last_of('/');
    if (slash == std::string::npos) break;
    parent = (slash == 0) ? std::string("/") : parent.substr(0, slash);
    if (parent == d) break;
    d = parent;
  }
  return false;
}

// Locates the shipped games/ profiles: $SE1_GAMES_DIR, else walk up from the
// current directory, else walk up from the executable's directory.
static std::string find_games_dir(void) {
  const char *env = getenv("SE1_GAMES_DIR");
  if (env != NULL && env[0] != 0) return env;

  std::string out;
  char buf[4096];
  if (getcwd(buf, sizeof(buf)) != NULL && games_root_from(buf, out)) return out;
#if (defined _WIN32)
  // (the executable's path from the C library, with '/' as separators)
  char *pexe = NULL;
  if (_get_pgmptr(&pexe) == 0 && pexe != NULL) {
    std::string e(pexe);
    std::replace(e.begin(), e.end(), '\\', '/');
    size_t slash = e.find_last_of('/');
    if (slash != std::string::npos && games_root_from(e.substr(0, slash), out)) return out;
  }
#elif (defined PLATFORM_UNIX)
  char exe[4096];
  ssize_t n = readlink("/proc/self/exe", exe, sizeof(exe) - 1);
  if (n > 0) {
    exe[n] = 0;
    std::string e(exe);
    size_t slash = e.find_last_of('/');
    if (slash != std::string::npos && games_root_from(e.substr(0, slash), out)) return out;
  }
#endif
  return "";
}

// The fallback game types named by a type's `fallbacks` list, lowercased. Purely
// data-defined: the chain is whatever the shipped `[type.<name>]` tables declare,
// never a game name in code.
static std::vector<std::string> game_parents(const std::string &id) {
  Se1GameProfile g;
  if (!SE_ConfigResolveType(id.c_str(), g)) return {};
  return g.fallbacks;
}

// Append `id`'s data-layer chain (fallbacks first, `id` last = last-wins) to
// `out`; cycle-safe via `seen`.
static void collect_chain(const std::string &id, std::vector<std::string> &out,
                          std::vector<std::string> &seen) {
  std::string lc = to_lower(id);
  for (const std::string &x : seen) if (x == lc) return;
  seen.push_back(lc);
  for (const std::string &p : game_parents(lc)) collect_chain(p, out, seen);
  out.push_back(lc);
}

// The data-layer chain for `active`, from the root to `active` (root first,
// active last = last-wins).
static void build_data_chain(const std::string &active,
                             std::vector<std::string> &out) {
  std::vector<std::string> seen;
  collect_chain(active, out, seen);
}

// The directory of each game's profile (game id -> dir of its game.toml), and the
// games/ root, both from the last SE_ConfigLoad.
static std::map<std::string, std::string> _gameDirs;
static std::string _gamesRoot;

void SE_ConfigLoad(void) {
  _merged = toml::table{};
  _gameDirs.clear();

  const char *id = SE_GetGameInfo().id;
  std::string active = (id != NULL) ? to_lower(id) : std::string();

  std::string games = find_games_dir();
  _gamesRoot = games;
  std::vector<std::string> files;
  if (!games.empty()) collect_data_tomls(games, 0, files);

  // 1a. Every shipped game type first, so any `[type.<name>]` resolves (needed to
  //     read `fallbacks` and to resolve an arbitrary `--game` type).
  for (const std::string &f : files) {
    std::string owner;
    if (classify_data_path(f, owner) != SE1_DATA_PROFILE) continue;
    merge_file(f);
    toml::parse_result r = toml::parse_file(f);
    if (const toml::table *gt = r ? r.table()["type"].as_table() : NULL) {
      for (auto &&[k, v] : *gt) _gameDirs[to_lower(std::string(k.str()))] = f.substr(0, f.find_last_of('/'));
    }
  }

  // 1b. Build the active game's data chain from those profiles.
  std::vector<std::string> chain;
  build_data_chain(active, chain);

  // 1c. Per-game data (fixups + models) for each game in the chain, root first
  //     (last-wins). Data outside the chain is ignored.
  auto layer_rank = [&](const std::string &path) -> int {
    std::string owner;
    Se1DataKind k = classify_data_path(path, owner);
    if (k == SE1_DATA_NONE || k == SE1_DATA_PROFILE) return -1;
    for (size_t i = 0; i < chain.size(); ++i)
      if (chain[i] == owner) return (int)i;
    return -1;
  };
  std::vector<std::string> kept;
  for (const std::string &f : files)
    if (layer_rank(f) >= 0) kept.push_back(f);
  std::sort(kept.begin(), kept.end(),
            [&](const std::string &a, const std::string &b) {
              int ra = layer_rank(a), rb = layer_rank(b);
              if (ra != rb) return ra < rb;
              int da = path_depth(a), db = path_depth(b);
              return da != db ? da < db : a < b;
            });
  for (const std::string &f : kept) {
    std::string owner;
    Se1DataKind k = classify_data_path(f, owner);
    if (k == SE1_DATA_MODEL) merge_model_file(f);
    else if (k == SE1_DATA_UI) merge_ui_file(f);
    else merge_file(f);
  }

  // 2. + 3. User overrides for the active game (its install, else its type).
  std::string dir = config_dir();
  merge_user_config(dir + "/config.toml");
  merge_file(dir + "/" + std::string(SE_GameConfigName()) + ".toml");
}

std::string SE_ConfigDump(void) {
  std::ostringstream os;
  os << _merged;

  // Resolved UI appearance, so `--dump-config` shows which preset each screen
  // actually gets - the shipped default unless the settings file overrides it.
  static const char *screens[] = {"hud", "console", "netricsa", "loading", "map", "menu", "credits"};
  os << "\n# --- resolved ui appearance ---\n";
  for (size_t i = 0; i < ARRAYCOUNT(screens); ++i) {
    std::vector<std::string> avail;
    SE_ConfigListUiPresets(screens[i], avail);
    Se1UiPreset up;
    const bool ok = SE_ConfigGetUiDefault(screens[i], up);
    os << "ui." << screens[i] << ": selected=" << (ok ? up.name : std::string("<none>"))
       << " available=";
    // Names only: this runs before the game's archives are mounted, so whether a
    // preset's assets exist cannot be answered here. Usability is checked after
    // mount (SE_ConfigVerifyUiPreset) and is what lets a picker disable an entry.
    for (size_t k = 0; k < avail.size(); ++k) os << (k ? "," : "") << avail[k];
    os << "\n";
  }
  return os.str();
}

std::string SE_ConfigGetString(const char *key) {
  if (key == NULL) return "";
  return _merged.at_path(key).value_or(std::string());
}

std::vector<std::string> SE_ConfigDataDirs(void) {
  std::vector<std::string> chain, dirs;
  const char *id = SE_GetGameInfo().id;
  if (id != NULL && id[0] != 0) build_data_chain(to_lower(id), chain);
  for (size_t i = chain.size(); i-- > 0; ) {
    std::map<std::string, std::string>::const_iterator it = _gameDirs.find(chain[i]);
    if (it != _gameDirs.end()) dirs.push_back(it->second);
  }
  // then the folders the games sit in (games/Sam1 for Sam1/TFE and Sam1/TSE), for
  // what a family of games shares, then games/base
  const size_t ctGames = dirs.size();
  for (size_t i = 0; i < ctGames; i++) {
    for (std::string d = dirs[i]; ; ) {
      const size_t slash = d.find_last_of('/');
      if (slash == std::string::npos) break;
      d = d.substr(0, slash);
      if (d.size() <= _gamesRoot.size()) break;
      if (std::find(dirs.begin(), dirs.end(), d) == dirs.end()) dirs.push_back(d);
    }
  }
  if (!_gamesRoot.empty()) dirs.push_back(_gamesRoot + "/base");
  return dirs;
}

// the names of the tables under [<root>], as written
static std::vector<std::string> table_names(const char *root) {
  std::vector<std::string> ids;
  if (const toml::table *gt = _merged[root].as_table()) {
    for (auto &&[k, v] : *gt) if (v.is_table()) ids.push_back(std::string(k.str()));
  }
  return ids;
}

std::vector<std::string> SE_ConfigGameIds(void) { return table_names("game"); }
std::vector<std::string> SE_ConfigTypeIds(void) { return table_names("type"); }

// [<root>.<name>], by exact name first, then case-insensitively
static toml::table *find_named(const char *root, const char *name) {
  if (name == NULL || name[0] == 0) return NULL;
  toml::node *g = _merged.get(root);
  if (g == NULL || !g->is_table()) return NULL;
  toml::table &gt = *g->as_table();
  toml::node *n = gt.get(name);
  if (n == NULL || !n->is_table()) {
    std::string want = to_lower(name);
    for (auto &&[k, v] : gt) {
      if (v.is_table() && to_lower(std::string(k.str())) == want) { n = &v; break; }
    }
  }
  return (n != NULL && n->is_table()) ? n->as_table() : NULL;
}

static void read_strings(const toml::table &t, const char *key, std::vector<std::string> &out) {
  if (auto *arr = t.at_path(key).as_array()) {
    for (auto &&e : *arr) if (auto s = e.value<std::string>()) out.push_back(*s);
  }
}

// the type keys of `t` over `out` (keys `t` doesn't set are kept)
static void read_type_keys(const toml::table &t, Se1GameProfile &out) {
  out.moduleSuffix  = t.at_path("module_suffix").value_or(out.moduleSuffix);
  out.dataTestFile  = t.at_path("data_test_file").value_or(out.dataTestFile);
  out.modext        = t.at_path("modext").value_or(out.modext);
  out.gameName      = t.at_path("game_name").value_or(out.gameName);
  out.firstLevel    = t.at_path("first_level").value_or(out.firstLevel);
  out.introLevel    = t.at_path("intro_level").value_or(out.introLevel);
  out.techTestLevel = t.at_path("tech_test_level").value_or(out.techTestLevel);
  out.trainingLevel = t.at_path("training_level").value_or(out.trainingLevel);
  std::vector<std::string> gro;
  read_strings(t, "base_gro", gro);
  if (!gro.empty()) out.baseGro = gro;
}

bool SE_ConfigResolveType(const char *name, Se1GameProfile &out) {
  toml::table *pt = find_named("type", name);
  if (pt == NULL) return false;
  toml::table &t = *pt;
  out = Se1GameProfile();
  out.id = to_lower(t.at_path("id").value_or(std::string(name)));
  read_type_keys(t, out);
  std::vector<std::string> fb;
  read_strings(t, "fallbacks", fb);
  for (const std::string &f : fb) out.fallbacks.push_back(to_lower(f));
  return true;
}

// `~/` at the start of a path is the home directory
static std::string expand_home(const std::string &p) {
  if (p.size() < 2 || p[0] != '~' || p[1] != '/') return p;
  const char *home = getenv("HOME");
  return (home != NULL) ? std::string(home) + p.substr(1) : p;
}

bool SE_ConfigResolveGame(const char *name, Se1GameProfile &out, const char *typeOverride,
                          std::string *pstrError) {
  toml::table *pi = find_named("game", name);
  if (pi == NULL) {
    if (pstrError != NULL) *pstrError = std::string("unknown game '") + name + "'";
    return false;
  }
  toml::table &inst = *pi;
  const std::string type = (typeOverride != NULL && typeOverride[0] != 0)
                         ? std::string(typeOverride) : inst.at_path("type").value_or(std::string());
  if (type.empty()) {
    if (pstrError != NULL) *pstrError = std::string("game '") + name + "' has no `type`";
    return false;
  }
  if (!SE_ConfigResolveType(type.c_str(), out)) {
    if (pstrError != NULL) *pstrError = std::string("game '") + name + "': unknown game type '" + type + "'";
    return false;
  }
  // the install may set any of its type's keys for itself
  read_type_keys(inst, out);
  out.install = name;
  std::vector<std::string> v;
  read_strings(inst, "folders", v);
  for (const std::string &f : v) out.folders.push_back(expand_home(f));
  v.clear();
  read_strings(inst, "gro", v);
  for (const std::string &f : v) out.gro.push_back(expand_home(f));
  return true;
}

std::string SE_ConfigGetGameString(const char *key) {
  if (key == NULL || key[0] == 0) return "";
  const char *id = SE_GetGameInfo().id;
  std::string str = _merged.at_path(std::string("game.") + SE_GameConfigName() + "." + key)
                       .value_or(std::string());
  if (str.empty() && id != NULL && id[0] != 0) {
    str = _merged.at_path(std::string("type.") + id + "." + key).value_or(std::string());
  }
  return str;
}

// --- Per-level fixups -------------------------------------------------------

static bool node_to_float(const toml::node *n, float &out) {
  if (n == NULL) return false;
  if (auto d = n->value<double>()) { out = (float)*d; return true; }
  if (auto i = n->value<int64_t>()) { out = (float)*i; return true; }
  return false;
}

static bool read_light(const toml::table &t, Se1FixLevelLight &out) {
  const toml::array *pos = NULL;
  if (const toml::node *n = t.get("pos")) pos = n->as_array();
  if (pos == NULL || pos->size() != 3) return false;
  if (!node_to_float(pos->get(0), out.x)) return false;
  if (!node_to_float(pos->get(1), out.y)) return false;
  if (!node_to_float(pos->get(2), out.z)) return false;
  if (!node_to_float(t.get("falloff"), out.falloff)) out.falloff = 8.0f;
  return true;
}

static bool read_texture(const toml::table &t, Se1FixTextureRule &out) {
  const toml::array *match = NULL;
  if (const toml::node *n = t.get("match")) match = n->as_array();
  if (match == NULL) return false;
  for (const toml::node &e : *match) {
    if (auto s = e.value<std::string>()) out.match.push_back(*s);
  }
  if (out.match.empty()) return false;

  const toml::node *cn = t.get("color");
  if (cn == NULL) return false;
  auto color = cn->value<int64_t>();
  if (!color) return false;
  out.color = (unsigned int)(uint64_t)*color;

  out.setBlend = false;
  out.blend = 0;
  if (const toml::node *b = t.get("blend")) {
    if (auto v = b->value<int64_t>()) { out.blend = (unsigned int)*v; out.setBlend = true; }
  }
  out.baseGameOnly = t.get("base_game_only") ? t.get("base_game_only")->value_or(false) : false;
  return true;
}

bool SE_ConfigGetLevelFixups(const char *level, Se1LevelFixups &out) {
  out.lights.clear();
  out.textures.clear();
  if (level == NULL || level[0] == 0) return false;

  toml::node *levels = _merged.get("levels");
  if (levels == NULL || !levels->is_table()) return false;
  toml::node *n = levels->as_table()->get(level);
  if (n == NULL || !n->is_table()) return false;
  toml::table &t = *n->as_table();

  if (const toml::node *ln = t.get("lights")) {
    if (const toml::array *lights = ln->as_array()) {
      for (const toml::node &e : *lights) {
        const toml::table *lt = e.as_table();
        Se1FixLevelLight l;
        if (lt != NULL && read_light(*lt, l)) out.lights.push_back(l);
      }
    }
  }
  if (const toml::node *tn = t.get("textures")) {
    if (const toml::array *textures = tn->as_array()) {
      for (const toml::node &e : *textures) {
        const toml::table *tt = e.as_table();
        Se1FixTextureRule r;
        if (tt != NULL && read_texture(*tt, r)) out.textures.push_back(r);
      }
    }
  }
  return !out.lights.empty() || !out.textures.empty();
}

// --- Computer-console preview models ----------------------------------------

// The data check (--check-data): while it runs, the readers below note every key
// they look at and each one they find with the wrong type, so a key in the data
// that no reader knows (a renamed one, say) is reported instead of silently
// leaving the default. The readers are the schema; there is no second copy of it.
static std::set<std::pair<const toml::table *, std::string> > *_psetReadKeys = NULL;
static std::vector<std::string> *_pastrDataErrors = NULL;
static std::string _strDataPath;

static void note_key(const toml::table &t, const char *key, bool bOk) {
  if (_psetReadKeys == NULL) return;
  _psetReadKeys->insert(std::make_pair(&t, std::string(key)));
  if (!bOk && t.get(key) != NULL) {
    _pastrDataErrors->push_back(_strDataPath + ": `" + key + "` has the wrong type");
  }
}

static std::string read_str(const toml::table &t, const char *key) {
  const toml::node *n = t.get(key);
  note_key(t, key, n != NULL && n->is_string());
  if (n == NULL) return "";
  return n->value_or(std::string());
}

static bool read_int(const toml::table &t, const char *key, int &out) {
  const toml::node *n = t.get(key);
  bool bOk = false;
  if (n != NULL) {
    if (auto v = n->value<int64_t>()) { out = (int)*v; bOk = true; }
  }
  note_key(t, key, bOk);
  return bOk;
}

static bool read_uint(const toml::table &t, const char *key, unsigned int &out) {
  const toml::node *n = t.get(key);
  bool bOk = false;
  if (n != NULL) {
    if (auto v = n->value<int64_t>()) { out = (unsigned int)(uint64_t)*v; bOk = true; }
  }
  note_key(t, key, bOk);
  return bOk;
}

static bool read_float(const toml::table &t, const char *key, float &out) {
  const bool bOk = node_to_float(t.get(key), out);
  note_key(t, key, bOk);
  return bOk;
}

static bool read_bool(const toml::table &t, const char *key) {
  const toml::node *n = t.get(key);
  note_key(t, key, n != NULL && n->is_boolean());
  return n != NULL ? n->value_or(false) : false;
}

static bool read_vec3_node(const toml::node *n, float out[3]) {
  const toml::array *a = (n != NULL) ? n->as_array() : NULL;
  if (a == NULL || a->size() != 3) return false;
  if (!node_to_float(a->get(0), out[0])) return false;
  if (!node_to_float(a->get(1), out[1])) return false;
  if (!node_to_float(a->get(2), out[2])) return false;
  return true;
}

static bool read_vec3(const toml::table &t, const char *key, float out[3]) {
  const bool bOk = read_vec3_node(t.get(key), out);
  note_key(t, key, bOk);
  return bOk;
}

static void read_attachments(const toml::table &t,
                             std::vector<Se1CompModelAttachment> &out) {
  const toml::node *n = t.get("attachments");
  const toml::array *arr = (n != NULL) ? n->as_array() : NULL;
  note_key(t, "attachments", arr != NULL);
  if (arr == NULL) return;
  for (const toml::node &e : *arr) {
    const toml::table *at = e.as_table();
    if (at == NULL) {
      if (_pastrDataErrors != NULL) _pastrDataErrors->push_back(_strDataPath + ": an attachment is not a table");
      continue;
    }
    Se1CompModelAttachment a;
    read_int(*at, "position", a.position);
    read_int(*at, "anim", a.anim);
    a.model = read_str(*at, "model");
    a.texture = read_str(*at, "texture");
    a.reflection = read_str(*at, "reflection");
    a.specular = read_str(*at, "specular");
    a.hasAngle = read_vec3(*at, "angle", a.angle);
    a.hasStretch = read_vec3(*at, "stretch", a.stretch);
    read_attachments(*at, a.attachments);
    out.push_back(a);
  }
}

bool SE_ConfigGetCompModel(const char *name, Se1CompModel &out) {
  if (name == NULL || name[0] == 0) return false;
  toml::node *m = _merged.get("models");
  if (m == NULL || !m->is_table()) return false;
  toml::table *pModels = m->as_table();
  toml::node *n = pModels->get(name);
  if (n == NULL) {
    // These names are authored in retail level data (CMsgModel) with its own
    // casing - "colt", not "Colt" - and the compiled-in chain this replaced
    // matched them with CTString's case-insensitive operator==. toml keys are
    // case sensitive, so keep the old semantics or every such name goes blank.
    for (auto it = pModels->begin(); it != pModels->end(); ++it) {
      const std::string strKey(it->first.str());
      if (stricmp(strKey.c_str(), name) == 0) { n = &it->second; break; }
    }
  }
  if (n == NULL || !n->is_table()) return false;
  toml::table &t = *n->as_table();

  out = Se1CompModel();
  out.model      = read_str(t, "model");
  out.texture    = read_str(t, "texture");
  out.bump       = read_str(t, "bump");
  out.reflection = read_str(t, "reflection");
  out.specular   = read_str(t, "specular");
  out.hasAnim    = read_int(t, "anim", out.anim);
  // placement is a nested table: placement = { pos = [...], angle = [...] }
  const toml::node *pl = t.get("placement");
  note_key(t, "placement", pl == NULL || pl->is_table());
  if (pl != NULL) {
    if (const toml::table *pt = pl->as_table()) {
      out.hasPlacement  = read_vec3(*pt, "pos", out.pos);
      out.hasPlacement &= read_vec3(*pt, "angle", out.angle);
    }
  }
  out.hasRotation = read_vec3(t, "rotation", out.rotation);
  out.hasFov      = read_float(t, "fov", out.fov);
  out.hasLightDir = read_vec3(t, "light_dir", out.lightDir);
  out.hasColLight   = read_uint(t, "col_light", out.colLight);
  out.hasColAmbient = read_uint(t, "col_ambient", out.colAmbient);
  out.hasColBlend   = read_uint(t, "col_blend", out.colBlend);
  out.hasParticleType = read_int(t, "particle_type", out.particleType);
  out.hasFloor  = read_bool(t, "has_floor");
  out.floor     = out.hasFloor;
  out.hasFloorY = read_float(t, "floor_y", out.floorY);
  out.hasStretch = read_vec3(t, "stretch", out.stretch);
  out.stretchRelative = read_bool(t, "stretch_relative");
  read_attachments(t, out.attachments);
  return true;
}

// the keys of `t` (and the tables under them) that no reader looked at
static void report_unread(const toml::table &t, const std::string &strPath) {
  for (auto &&[k, v] : t) {
    const std::string strKey(k.str());
    if (_psetReadKeys->count(std::make_pair(&t, strKey)) == 0) {
      _pastrDataErrors->push_back(strPath + ": unknown key `" + strKey + "`");
      continue;
    }
    if (const toml::table *ps = v.as_table()) report_unread(*ps, strPath + "." + strKey);
    if (const toml::array *pa = v.as_array()) {
      for (size_t i = 0; i < pa->size(); i++) {
        if (const toml::table *ps = pa->get(i)->as_table()) {
          report_unread(*ps, strPath + "." + strKey + "[" + std::to_string(i) + "]");
        }
      }
    }
  }
}

int SE_ConfigCheckData(void) {
  std::set<std::pair<const toml::table *, std::string> > setRead;
  std::vector<std::string> astrErrors;
  _psetReadKeys = &setRead;
  _pastrDataErrors = &astrErrors;
  int ctModels = 0;
  toml::node *m = _merged.get("models");
  if (m != NULL && m->is_table()) {
    for (auto &&[k, v] : *m->as_table()) {
      const std::string strName(k.str());
      _strDataPath = "models." + strName;
      if (!v.is_table()) { astrErrors.push_back(_strDataPath + " is not a table"); continue; }
      Se1CompModel cm;
      SE_ConfigGetCompModel(strName.c_str(), cm);
      report_unread(*v.as_table(), _strDataPath);
      ctModels++;
    }
  }
  _psetReadKeys = NULL;
  _pastrDataErrors = NULL;
  for (const std::string &str : astrErrors) printf("data check: %s\n", str.c_str());
  printf("data check: %d NETRICSA model(s), %d error(s)\n", ctModels, (int)astrErrors.size());
  return (int)astrErrors.size();
}

// --- UI appearance presets --------------------------------------------------

// Sub-table of `t` under `key`, matched case-insensitively: the engine compares
// names without regard to case everywhere else (CTString::operator== is stricmp),
// so preset names coming from a config file must behave the same.
static toml::table *subtable_ci(toml::table &t, const char *key) {
  toml::node *n = t.get(key);
  if (n != NULL && n->is_table()) return n->as_table();
  std::string want = to_lower(key);
  for (auto &&[k, v] : t) {
    if (v.is_table() && to_lower(std::string(k.str())) == want) return v.as_table();
  }
  return NULL;
}

// `key`, when given, gets the preset's name as its file spells it ("TFE" for "tfe").
static const toml::table *find_ui_preset(const char *screen, const char *name,
                                         std::string *key = NULL) {
  if (screen == NULL || name == NULL || name[0] == 0) return NULL;
  toml::node *u = _merged.get("ui");
  if (u == NULL || !u->is_table()) return NULL;
  toml::table *st = subtable_ci(*u->as_table(), screen);
  if (st == NULL) return NULL;
  const toml::table *t = subtable_ci(*st, name);
  if (t != NULL && key != NULL) {
    for (auto &&[k, v] : *st) if (v.as_table() == t) *key = std::string(k.str());
  }
  return t;
}

static void read_ui_element(const toml::table &et, Se1UiElement &el) {
  if (const toml::node *n = et.get("enabled")) {
    if (auto b = n->value<bool>()) { el.enabled = *b; el.hasEnabled = true; }
    else if (auto i = n->value<int64_t>()) { el.enabled = (*i != 0); el.hasEnabled = true; }
  }
  if (node_to_float(et.get("scale"), el.scale)) el.hasScale = true;
  if (node_to_float(et.get("col_adjust"), el.colAdjust)) el.hasColAdjust = true;
  if (const toml::node *n = et.get("icons")) {
    if (const toml::array *a = n->as_array()) {
      el.icons.clear();
      for (const toml::node &v : *a) {
        if (auto s = v.value<std::string>()) el.icons.push_back(to_lower(*s));
      }
    }
  }
  if (const toml::node *n = et.get("cuts")) {
    if (const toml::array *a = n->as_array()) {
      el.cuts.clear();
      for (const toml::node &v : *a) {
        float f;
        if (node_to_float(&v, f)) el.cuts.push_back(f);
      }
    }
  }
}

// `[layout]` scalars live in `values`; each `[layout.<name>]` table describes one
// drawable element. Parsing into an existing layout is the inheritance merge:
// keys the child names override, the rest stay the parent's.
static void read_ui_layout(const toml::table &lt, Se1UiLayout &out) {
  for (auto &&[k, v] : lt) {
    const std::string key = to_lower(std::string(k.str()));
    if (const toml::table *et = v.as_table()) {
      if (key == "values") {
        for (auto &&[vk, vv] : *et) {
          float f;
          if (node_to_float(&vv, f)) out.values[to_lower(std::string(vk.str()))] = f;
        }
      } else {
        read_ui_element(*et, out.elements[key]);
      }
    } else {
      float f;
      if (node_to_float(&v, f)) out.values[key] = f;
    }
  }
}

static void read_ui_preset(const toml::table &t, const char *name, Se1UiPreset &out) {
  // `out` may already hold the `base` preset; only keys present here override it.
  out.name = (name != NULL && name[0] != 0) ? name : t.at_path("name").value_or(std::string());
  if (t.get("description") != NULL) out.description = t.at_path("description").value_or(std::string());
  if (t.get("base") != NULL) out.base = t.at_path("base").value_or(std::string());
  if (t.get("preview") != NULL) out.preview = t.at_path("preview").value_or(std::string());

  if (const toml::node *cn = t.get("colors")) {
    if (const toml::table *ct = cn->as_table()) {
      for (auto &&[k, v] : *ct) {
        if (auto i = v.value<int64_t>()) out.colors[to_lower(std::string(k.str()))] = (int)(uint64_t)*i;
      }
    }
  }
  if (const toml::node *tn = t.get("textures")) {
    if (const toml::table *tt = tn->as_table()) {
      for (auto &&[k, v] : *tt) {
        const std::string key = to_lower(std::string(k.str()));
        auto s = v.value<std::string>();
        if (!s) continue;
        if (key == "pattern") out.texturePattern = *s;
        else out.textures[key] = *s;
      }
    }
  }
  if (const toml::table *ft = t.get("files") ? t.get("files")->as_table() : NULL) {
    for (auto &&[k, v] : *ft) {
      std::vector<std::string> list;
      if (auto s = v.value<std::string>()) list.push_back(*s);
      if (const toml::array *a = v.as_array()) {
        for (const toml::node &n : *a) if (auto s = n.value<std::string>()) list.push_back(*s);
      }
      out.files[to_lower(std::string(k.str()))] = list;
    }
  }

  if (const toml::table *bg = t.get("background") ? t.get("background")->as_table() : NULL) {
    auto pair = [](const toml::table &lt, const char *key, float out2[2]) {
      if (const toml::array *a = lt.get_as<toml::array>(key)) {
        for (size_t k = 0; k < 2 && k < a->size(); k++) {
          if (auto d = a->get(k)->value<double>()) out2[k] = (float)*d;
        }
      }
    };
    for (auto &&kv : *bg) {
      const toml::array *arr = kv.second.as_array();
      if (arr == NULL) continue;
      std::vector<Se1UiCloudLayer> &v = out.backgrounds[std::string(kv.first.str())];
      v.clear();
      for (const toml::node &n : *arr) {
        const toml::table *lt = n.as_table();
        if (lt == NULL) continue;
        Se1UiCloudLayer L;
        L.texture = lt->at_path("texture").value_or(L.texture);
        L.scaleBy = lt->at_path("scale_by").value_or(L.scaleBy);
        if (auto d = lt->at_path("stretch").value<double>()) L.stretch = (float)*d;
        pair(*lt, "offset", L.offset);
        pair(*lt, "drift", L.drift);
        pair(*lt, "speed", L.speed);
        pair(*lt, "phase", L.phase);
        if (auto i = lt->at_path("tint").value<int64_t>()) L.tint = (int)(uint64_t)*i;
        if (auto d = lt->at_path("alpha").value<double>()) L.alpha = (float)*d;
        v.push_back(L);
      }
    }
  }
  if (const toml::table *fl = t.get("floor") ? t.get("floor")->as_table() : NULL) {
    if (auto i = fl->at_path("tint").value<int64_t>()) out.floorTint = (int)(uint64_t)*i;
  }

  if (const toml::node *ln = t.get("layout")) {
    if (const toml::table *lt = ln->as_table()) read_ui_layout(*lt, out.layout);
  }

  // Like locations, a child that lists logos replaces its parent's list.
  if (const toml::array *la = t.get("logos") ? t.get("logos")->as_array() : NULL) {
    out.logos.clear();
    for (const toml::node &n : *la) {
      const toml::table *lt = n.as_table();
      if (lt == NULL) continue;
      Se1UiLogo logo;
      logo.menu = lt->at_path("menu").value_or(logo.menu);
      logo.texture = lt->at_path("texture").value_or(std::string());
      logo.corner = lt->at_path("corner").value_or(logo.corner);
      node_to_float(lt->get("size"), logo.size);
      if (const toml::array *m = lt->get_as<toml::array>("margin")) {
        if (m->size() >= 2) { node_to_float(m->get(0), logo.margin[0]); node_to_float(m->get(1), logo.margin[1]); }
      }
      if (!logo.texture.empty()) out.logos.push_back(logo);
    }
  }

  // The list replaces the parent's wholesale: a child that names it owns the map.
  if (const toml::array *la = t.get("locations") ? t.get("locations")->as_array() : NULL) {
    out.locations.clear();
    for (const toml::node &n : *la) {
      const toml::table *lt = n.as_table();
      if (lt == NULL) continue;
      Se1UiLocation loc;
      loc.name = lt->at_path("name").value_or(std::string());
      loc.texture = lt->at_path("texture").value_or(std::string());
      loc.cover = lt->at_path("cover").value_or(false);
      if (const toml::array *pos = lt->get_as<toml::array>("pos")) {
        if (pos->size() >= 2) { node_to_float(pos->get(0), loc.x); node_to_float(pos->get(1), loc.y); }
      }
      if (const toml::array *pa = lt->get_as<toml::array>("paths")) {
        for (const toml::node &pn : *pa) {
          const toml::table *pt = pn.as_table();
          if (pt == NULL) continue;
          Se1UiMapPath path;
          path.toName = pt->at_path("to").value_or(std::string());
          if (const toml::array *da = pt->get_as<toml::array>("dots")) {
            for (const toml::node &d : *da) {
              const toml::array *xy = d.as_array();
              float x = 0, y = 0;
              if (xy != NULL && xy->size() >= 2 && node_to_float(xy->get(0), x) && node_to_float(xy->get(1), y)) {
                path.dots.push_back(std::make_pair(x, y));
              }
            }
          }
          loc.paths.push_back(path);
        }
      }
      out.locations.push_back(loc);
    }
    // paths name where they go; the renderer wants the index
    for (size_t a = 0; a < out.locations.size(); a++) {
      for (size_t p = 0; p < out.locations[a].paths.size(); p++) {
        Se1UiMapPath &path = out.locations[a].paths[p];
        for (size_t b = 0; b < out.locations.size(); b++) {
          if (out.locations[b].name == path.toName) path.to = (int)b;
        }
        if (path.to < 0) {
          fprintf(stderr, "SE1: ui preset '%s': path from '%s' to unknown location '%s'\n",
                  name, out.locations[a].name.c_str(), path.toName.c_str());
        }
      }
    }
  }
}

// Loads a preset and its `base` chain. The parent is parsed first, then the child
// on top of it, so inherited keys need not be repeated. A missing parent, or a
// cycle, is a hard failure rather than a half-applied preset.
static bool load_ui_preset(const char *screen, const char *name, Se1UiPreset &out,
                           int depth) {
  if (depth > 16) return false;
  std::string key = name;
  const toml::table *t = find_ui_preset(screen, name, &key);
  if (t == NULL) return false;
  out = Se1UiPreset();
  std::string base = t->at_path("base").value_or(std::string());
  if (!base.empty()) {
    Se1UiPreset parent;
    if (!load_ui_preset(screen, base.c_str(), parent, depth + 1)) return false;
    out = parent;
  }
  read_ui_preset(*t, key.c_str(), out);
  return true;
}

bool SE_ConfigGetUiPreset(const char *screen, const char *name, Se1UiPreset &out) {
  return load_ui_preset(screen, name, out, 0);
}

bool SE_ConfigGetUiDefault(const char *screen, Se1UiPreset &out) {
  if (screen == NULL || screen[0] == 0) return false;
  const char *id = SE_GetGameInfo().id;
  if (id == NULL || id[0] == 0) return false;
  std::string want = SE_ConfigGetGameString(screen);
  if (!want.empty()) return SE_ConfigGetUiPreset(screen, want.c_str(), out);
  // Unnamed: the preset called after the game, else after the first game up its
  // `fallbacks` chain that has one (TSE draws TFE's credits without saying so).
  std::vector<std::string> chain(1, to_lower(id));
  for (size_t i = 0; i < chain.size() && i < 16; i++) {
    if (SE_ConfigGetUiPreset(screen, chain[i].c_str(), out)) return true;
    for (const std::string &p : game_parents(chain[i])) chain.push_back(p);
  }
  return false;
}

bool SE_ConfigGetUiSelected(const char *screen, const char *chosen, Se1UiPreset &out) {
  if (chosen != NULL && chosen[0] != 0) {
    if (SE_ConfigGetUiPreset(screen, chosen, out)) return true;
    // A stale pick (preset removed, or one this game does not ship) falls through
    // to the shipped default rather than leaving the screen without a preset.
  }
  return SE_ConfigGetUiDefault(screen, out);
}

bool SE_ConfigVerifyUiPreset(const Se1UiPreset &preset, std::string &missing) {
  missing.clear();
  // Resolved through the VFS, so assets inside .gro archives count as present.
  for (std::map<std::string,std::string>::const_iterator it = preset.textures.begin();
       it != preset.textures.end(); ++it) {
    const std::string path = preset.texture(it->first, "");
    if (path.empty()) continue;
    if (!FileExists(CTFileName(path.c_str(), 0))) {
      missing = it->first + " -> " + path;
      return false;
    }
  }
  for (std::map<std::string, std::vector<std::string> >::const_iterator it = preset.files.begin();
       it != preset.files.end(); ++it) {
    for (size_t i = 0; i < it->second.size(); i++) {
      // a sound may ship as .ogg or .mp3, which the engine substitutes; skip those
      const std::string &path = it->second[i];
      const std::string ext = path.size() > 4 ? to_lower(path.substr(path.size() - 4)) : "";
      if (ext == ".mp3" || ext == ".ogg") continue;
      if (!FileExists(CTFileName(path.c_str(), 0))) {
        missing = it->first + " -> " + path;
        return false;
      }
    }
  }
  return true;
}

void SE_ConfigListUiPresets(const char *screen, std::vector<std::string> &out) {
  out.clear();
  if (screen == NULL || screen[0] == 0) return;
  toml::node *u = _merged.get("ui");
  if (u == NULL || !u->is_table()) return;
  toml::table *st = subtable_ci(*u->as_table(), screen);
  if (st == NULL) return;
  for (auto &&[k, v] : *st) {
    (void)v;
    out.push_back(std::string(k.str()));
  }
}

void SE_ConfigGetCompModelFloor(std::string &model, std::string &texture) {
  model = "Models\\Computer\\Floor.mdl";
  texture = "Models\\Computer\\Floor.tex";
  std::string m = SE_ConfigGetGameString("floor_model");
  if (!m.empty()) model = m;
  std::string tx = SE_ConfigGetGameString("floor_texture");
  if (!tx.empty()) texture = tx;
}

// --- Content load order -----------------------------------------------------
// Kept in its own file the engine owns, so saving it never rewrites (and drops
// the comments of) the player's hand-written <game>.toml.
#include "Engine/Game/Se1Vfs.h"
#include <fstream>

static std::string content_order_path(const char *gameId) {
  return config_dir() + "/" + to_lower(gameId != NULL ? gameId : "") + "-content.toml";
}

void SE_VfsApplySavedOrder(const char *gameId) {
  const std::string path = content_order_path(gameId);
  if (gameId == NULL || gameId[0] == 0 || !file_exists(path)) return;
  toml::parse_result r = toml::parse_file(path);
  if (!r) return;
  const toml::array *a = r.table()["source"].as_array();
  if (a == NULL) return;
  // walk the saved list, pulling each known entry up to the next slot; whatever
  // is left below those slots is new and keeps its given order. The base game
  // stays on top, wherever the file had it.
  int iNext = 0;
  while (iNext < SE_VfsCount() && SE_VfsIsBase(iNext)) iNext++;
  for (const toml::node &n : *a) {
    const toml::table *t = n.as_table();
    if (t == NULL) continue;
    if (const auto sep = (*t)["separator"].value<std::string>()) {
      SE_VfsInsertSeparator(iNext++, sep->c_str());
      continue;
    }
    const std::string p = (*t)["path"].value_or(std::string());
    const int i = SE_VfsFind(p.c_str());
    if (i < iNext) continue;   // gone, listed twice, or the base game
    SE_VfsMove(i, iNext);
    SE_VfsSetEnabled(iNext, (*t)["enabled"].value_or(true));
    iNext++;
  }
}

bool SE_VfsSaveOrder(const char *gameId) {
  if (gameId == NULL || gameId[0] == 0) return false;
  toml::array a;
  for (int i = 0; i < SE_VfsCount(); i++) {
    if (SE_VfsIsBase(i)) continue;   // always on top; marked from the profile
    if (SE_VfsIsSeparator(i)) a.push_back(toml::table{ {"separator", std::string(SE_VfsEntry(i))} });
    else a.push_back(toml::table{ {"path", std::string(SE_VfsEntry(i))}, {"enabled", SE_VfsEnabled(i)} });
  }
  toml::table t{ {"source", a} };
#ifdef PLATFORM_UNIX
  // mkdir -p: neither ~/.config nor SE1/ in it need exist yet
  const std::string strDir = config_dir();
  for (size_t i = 1; i <= strDir.size(); i++) {
    if (i == strDir.size() || strDir[i] == '/') mkdir(strDir.substr(0, i).c_str(), 0755);
  }
#endif
  std::ofstream f(content_order_path(gameId));
  if (!f) return false;
  f << "# Content load order, written by the SE1 content menu. Later entries win.\n"
    << toml::toml_formatter(t) << "\n";
  return (bool)f;
}
