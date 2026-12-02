#include "Engine/Game/Se1Vfs.h"
#include <vector>
#include <string>
#include <unordered_map>
#include <algorithm>
#include <ctype.h>
#include <dirent.h>
#include <sys/stat.h>
#include "Engine/Base/PosixCompat.h"
#include <string.h>
#include <stdlib.h>
#include <limits.h>

struct Se1VfsSource {
  std::string path;
  bool folder = false;
  bool separator = false;   // path is its name
  bool base = false;        // part of the base game
  bool enabled = true;
  std::vector<std::string> files;                       // folder: loose files as on disk
  std::unordered_map<std::string, std::string> lookup;  // folder: lower-case key -> on disk
};

static std::vector<Se1VfsSource> _vfs;

void SE_VfsClear(void) { _vfs.clear(); }

// Absolute, so the saved load order still names the entry from another cwd.
static std::string absolute(const char *p) {
  char buf[PATH_MAX];
  return realpath(p, buf) != NULL ? std::string(buf) : std::string(p);
}

static void add_file(const char *p) { Se1VfsSource s; s.path = absolute(p); _vfs.push_back(s); }

// Lower-case, '/'-separated, one separator at a time, so `Data\Foo.txt` (or a
// joined `Models\Test\\Foo.lwo`) finds `data/foo.txt` on disk.
static std::string loose_key(const char *p) {
  std::string k;
  for (const char *pch = p; *pch != 0; pch++) {
    const char c = (*pch == '\\') ? '/' : (char)tolower((unsigned char)*pch);
    if (c == '/' && !k.empty() && k.back() == '/') continue;
    k += c;
  }
  return k;
}

// Case-insensitive test for a trailing ".gro".
static bool has_gro_suffix(const std::string &p) {
  if (p.size() <= 4) return false;
  const char *s = p.c_str() + p.size() - 4;
  return s[0] == '.' && (tolower((unsigned char)s[1]) == 'g')
                    && (tolower((unsigned char)s[2]) == 'r')
                    && (tolower((unsigned char)s[3]) == 'o');
}

// Case-insensitive equality of a directory entry name with "Mods".
static bool is_mods_dir(const char *name) {
  const char *want = "Mods";
  while (*name != 0 && *want != 0) {
    if (tolower((unsigned char)*name) != tolower((unsigned char)*want)) return false;
    ++name; ++want;
  }
  return *name == 0 && *want == 0;
}

// Deterministic depth-first scan: each directory's archives are emitted in
// sorted order, then its subdirectories are visited in sorted order. Bounded
// depth (mirrors Se1Config.cpp) and symlinked directories are never followed.
// Every other file goes to `loose`, relative to the scanned root.
static void scan_recursive(const std::string &dir, const std::string &rel, int depth,
                           std::vector<std::string> &loose) {
  if (depth > 8) return;
  DIR *d = opendir(dir.c_str());
  if (d == NULL) return;
  std::vector<std::string> arcs;
  std::vector<std::string> subdirs;
  for (struct dirent *e; (e = readdir(d)) != NULL; ) {
    if (strcmp(e->d_name, ".") == 0 || strcmp(e->d_name, "..") == 0) continue;
    std::string p = dir + "/" + e->d_name;
    struct stat st;
    if (lstat(p.c_str(), &st) != 0) continue;
    if (S_ISLNK(st.st_mode)) {
      // Never follow symlinked directories (cycles / escaping the content
      // root); a symlinked *.gro is still valid content and is kept.
      struct stat stTarget;
      if (stat(p.c_str(), &stTarget) == 0 && S_ISDIR(stTarget.st_mode)) continue;
    } else if (S_ISDIR(st.st_mode)) {
      // Legacy mods live under Mods/ and are loaded by the mod path, not as
      // base content; don't pull them into the content VFS.
      if (is_mods_dir(e->d_name)) continue;
      subdirs.push_back(e->d_name);
      continue;
    }
    if (has_gro_suffix(p)) arcs.push_back(p);
    else loose.push_back(rel + e->d_name);
  }
  closedir(d);
  std::sort(arcs.begin(), arcs.end());
  std::sort(subdirs.begin(), subdirs.end());
  for (const std::string &a : arcs) add_file(a.c_str());
  for (const std::string &s : subdirs) scan_recursive(dir + "/" + s, rel + s + "/", depth + 1, loose);
}

void SE_VfsAddDir(const char *dir) {
  if (dir == NULL) return;
  std::vector<std::string> loose;
  scan_recursive(dir, "", 0, loose);
  if (loose.empty()) return;
  Se1VfsSource s;
  s.path = absolute(dir);
  s.folder = true;
  std::sort(loose.begin(), loose.end());
  s.files = loose;
  for (const std::string &f : loose) s.lookup.emplace(loose_key(f.c_str()), f);
  _vfs.push_back(s);
}
void SE_VfsAddGro(const char *file) { if (file) add_file(file); }
int  SE_VfsCount(void) { return (int)_vfs.size(); }
static bool in_range(int i) { return i >= 0 && i < (int)_vfs.size(); }
const char *SE_VfsEntry(int i) { return in_range(i) ? _vfs[i].path.c_str() : ""; }
bool SE_VfsIsFolder(int i) { return in_range(i) && _vfs[i].folder; }
bool SE_VfsEnabled(int i) { return in_range(i) && _vfs[i].enabled; }
void SE_VfsSetEnabled(int i, bool bEnabled) { if (in_range(i)) _vfs[i].enabled = bEnabled; }

void SE_VfsMove(int i, int iTo) {
  if (!in_range(i) || !in_range(iTo) || i == iTo) return;
  Se1VfsSource s = std::move(_vfs[i]);
  _vfs.erase(_vfs.begin() + i);
  _vfs.insert(_vfs.begin() + iTo, std::move(s));
}

int SE_VfsFind(const char *path) {
  for (int i = 0; i < (int)_vfs.size(); i++) if (!_vfs[i].separator && _vfs[i].path == path) return i;
  return -1;
}

bool SE_VfsIsSeparator(int i) { return in_range(i) && _vfs[i].separator; }

void SE_VfsInsertSeparator(int i, const char *name) {
  if (i < 0 || i > (int)_vfs.size()) return;
  Se1VfsSource s;
  s.path = (name != NULL) ? name : "";
  s.separator = true;
  _vfs.insert(_vfs.begin() + i, s);
}

void SE_VfsSetName(int i, const char *name) {
  if (SE_VfsIsSeparator(i)) _vfs[i].path = (name != NULL) ? name : "";
}

void SE_VfsRemove(int i) {
  if (SE_VfsIsSeparator(i)) _vfs.erase(_vfs.begin() + i);
}

static std::string base_name(const std::string &p) {
  const size_t at = p.find_last_of('/');
  return at == std::string::npos ? p : p.substr(at + 1);
}
static std::string dir_name(const std::string &p) {
  const size_t at = p.find_last_of('/');
  return at == std::string::npos ? std::string() : p.substr(0, at);
}

void SE_VfsMarkBase(const std::vector<std::string> &astrGroNames) {
  std::vector<std::string> names;
  for (const std::string &n : astrGroNames) names.push_back(loose_key(n.c_str()));
  std::vector<std::string> dirs;
  for (Se1VfsSource &s : _vfs) {
    if (s.folder || s.separator) continue;
    if (std::find(names.begin(), names.end(), loose_key(base_name(s.path).c_str())) == names.end()) continue;
    s.base = true;
    dirs.push_back(dir_name(s.path));
  }
  for (Se1VfsSource &s : _vfs) {
    if (s.folder && std::find(dirs.begin(), dirs.end(), s.path) != dirs.end()) s.base = true;
  }
  std::stable_partition(_vfs.begin(), _vfs.end(), [](const Se1VfsSource &s) { return s.base; });
}

bool SE_VfsIsBase(int i) { return in_range(i) && _vfs[i].base; }
int SE_VfsBaseCount(void) {
  int ct = 0;
  while (ct < (int)_vfs.size() && _vfs[ct].base) ct++;
  return ct;
}

const std::vector<std::string> &SE_VfsFolderFiles(int i) {
  static const std::vector<std::string> none;
  return in_range(i) ? _vfs[i].files : none;
}

int SE_VfsFindLoose(const char *rel, int iAboveRank, std::string &full) {
  if (rel == NULL || rel[0] == 0) return -1;
  std::string key;
  for (int i = (int)_vfs.size() - 1; i >= 0 && i + 1 > iAboveRank; i--) {
    const Se1VfsSource &s = _vfs[i];
    if (!s.folder || !s.enabled) continue;
    if (key.empty()) key = loose_key(rel);
    auto it = s.lookup.find(key);
    if (it == s.lookup.end()) continue;
    full = s.path + "/" + it->second;
    return i + 1;
  }
  return -1;
}
