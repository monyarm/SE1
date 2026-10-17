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
#include <sys/stat.h>
#include <dirent.h>
#ifdef PLATFORM_UNIX
  #include <unistd.h>
#endif

// The merged configuration. Rebuilt on every SE_ConfigLoad().
static toml::table _merged;

static bool file_exists(const std::string &p) {
  struct stat st;
  return stat(p.c_str(), &st) == 0;
}

// $XDG_CONFIG_HOME/SE1, defaulting to ~/.config/SE1.
static std::string config_dir(void) {
  const char *xdg = getenv("XDG_CONFIG_HOME");
  if (xdg != NULL && xdg[0] != 0) return std::string(xdg) + "/SE1";
  const char *home = getenv("HOME");
  if (home == NULL) home = ".";
  return std::string(home) + "/.config/SE1";
}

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

// Merges user config.toml: [general] at top level, then every [game.<name>].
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

// True for shipped data files under games/ that merge into the config:
// game.toml (profiles) and fixups.toml (per-level fixup data).
static bool is_data_toml(const std::string &name) {
  return name == "game.toml" || name == "fixups.toml";
}

// Collects every data toml under `dir` (bounded depth, sorted, symlink-safe).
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
    else if (is_data_toml(name)) out.push_back(path);
  }
  closedir(d);
  std::sort(subdirs.begin(), subdirs.end());
  for (const std::string &s : subdirs) collect_data_tomls(s, depth + 1, out);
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
#ifdef PLATFORM_UNIX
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

void SE_ConfigLoad(void) {
  _merged = toml::table{};

  // 1. All shipped profile defaults, shared base first (shallower paths first).
  std::string games = find_games_dir();
  if (!games.empty()) {
    std::vector<std::string> files;
    collect_data_tomls(games, 0, files);
    std::sort(files.begin(), files.end(),
              [](const std::string &a, const std::string &b) {
                int da = path_depth(a), db = path_depth(b);
                return da != db ? da < db : a < b;
              });
    for (const std::string &f : files) merge_file(f);
  }

  // 2. + 3. User overrides for the active game.
  const char *id = SE_GetGameInfo().id;
  std::string dir = config_dir();
  merge_user_config(dir + "/config.toml");
  merge_file(dir + "/" + id + ".toml");
}

std::string SE_ConfigDump(void) {
  std::ostringstream os;
  os << _merged;
  return os.str();
}

std::string SE_ConfigGetString(const char *key) {
  if (key == NULL) return "";
  return _merged.at_path(key).value_or(std::string());
}

bool SE_ConfigResolveGame(const char *name, Se1GameProfile &out) {
  if (name == NULL || name[0] == 0) return false;
  toml::node *g = _merged.get("game");
  if (g == NULL || !g->is_table()) return false;
  toml::table &gt = *g->as_table();

  toml::node *n = gt.get(name);
  if (n == NULL || !n->is_table()) {
    std::string want = to_lower(name);
    for (auto &&[k, v] : gt) {
      if (v.is_table() && to_lower(std::string(k.str())) == want) { n = &v; break; }
    }
  }
  if (n == NULL || !n->is_table()) return false;

  toml::table &t = *n->as_table();
  out.id = t.at_path("id").value_or(std::string(name));
  out.moduleSuffix = t.at_path("module_suffix").value_or(std::string());
  out.dataTestFile = t.at_path("data_test_file").value_or(std::string());
  out.gameName = t.at_path("game_name").value_or(std::string());
  out.firstLevel = t.at_path("first_level").value_or(std::string());
  out.introLevel = t.at_path("intro_level").value_or(std::string());
  out.techTestLevel = t.at_path("tech_test_level").value_or(std::string());
  out.trainingLevel = t.at_path("training_level").value_or(std::string());
  return true;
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
