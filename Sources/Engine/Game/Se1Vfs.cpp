#include "Engine/Game/Se1Vfs.h"
#include <vector>
#include <string>
#include <algorithm>
#include <ctype.h>
#include <dirent.h>
#include <sys/stat.h>
#include <string.h>

static std::vector<std::string> _vfs;

void SE_VfsClear(void) { _vfs.clear(); }

static void add_file(const char *p) { _vfs.emplace_back(p); }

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
static void scan_recursive(const std::string &dir, int depth) {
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
      subdirs.push_back(p);
      continue;
    }
    if (has_gro_suffix(p)) arcs.push_back(p);
  }
  closedir(d);
  std::sort(arcs.begin(), arcs.end());
  std::sort(subdirs.begin(), subdirs.end());
  for (const std::string &a : arcs) add_file(a.c_str());
  for (const std::string &s : subdirs) scan_recursive(s, depth + 1);
}

void SE_VfsAddDir(const char *dir) { if (dir) scan_recursive(dir, 0); }
void SE_VfsAddGro(const char *file) { if (file) add_file(file); }
int  SE_VfsCount(void) { return (int)_vfs.size(); }
const char *SE_VfsEntry(int i) {
  return (i >= 0 && i < (int)_vfs.size()) ? _vfs[i].c_str() : "";
}
