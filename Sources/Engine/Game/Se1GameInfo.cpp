#include "Engine/StdH.h"
#include "Engine/Game/Se1GameInfo.h"
#include <string>
#include <string.h>
#include <stdio.h>
#include <sys/stat.h>

static const Se1GameInfo _se1Games[2] = {
  { Se1Game::TFE, "tfe", "",   "1_00_music.gro"    },
  { Se1Game::TSE, "tse", "MP", "SE1_00_Levels.gro" },
};

static Se1Game _se1CurrentGame = Se1Game::TFE;

// Active profile, reloaded by SE_SetGame(); optionally overridden from config
// by SE_SetGameInfo(). The override strings are stored statically so the
// const char* fields stay valid.
static Se1GameInfo _se1Active = _se1Games[(int)Se1Game::TFE];

const Se1GameInfo &SE_GetGameInfo(void) { return _se1Active; }
void SE_SetGame(Se1Game game) {
  _se1CurrentGame = game;
  _se1Active = _se1Games[(int)game];
}

void SE_SetGameInfo(const char *id, const char *moduleSuffix,
                    const char *dataTestFile) {
  static std::string sId, sSuffix, sTest;
  sId = (id != NULL) ? id : "";
  sSuffix = (moduleSuffix != NULL) ? moduleSuffix : "";
  sTest = (dataTestFile != NULL) ? dataTestFile : "";
  _se1Active.id = sId.c_str();
  _se1Active.moduleSuffix = sSuffix.c_str();
  _se1Active.dataTestFile = sTest.c_str();
}

static bool file_exists(const char *dir, const char *name) {
  char path[4096]; snprintf(path, sizeof(path), "%s/%s", dir, name);
  struct stat st; return stat(path, &st) == 0;
}

static bool read_first_line(const char *dir, const char *name, char *out, size_t cap) {
  char path[4096]; snprintf(path, sizeof(path), "%s/%s", dir, name);
  FILE *f = fopen(path, "rb");
  if (f == NULL) return false;
  if (fgets(out, (int)cap, f) == NULL) { fclose(f); return false; }
  fclose(f);
  for (char *p = out; *p; ++p) if (*p == '\n' || *p == '\r') { *p = 0; break; }
  return true;
}

Se1Game SE_DetectGame(const char *dataDir) {
  if (dataDir == NULL) return Se1Game::TFE;
  // 1. ModEXT.txt: "MP" => TSE, empty/absent => TFE
  char suffix[64];
  if (read_first_line(dataDir, "ModEXT.txt", suffix, sizeof(suffix))) {
    if (strcmp(suffix, "MP") == 0) return Se1Game::TSE;
  }
  // 2. gro sniff
  if (file_exists(dataDir, "SE1_00_Levels.gro")) return Se1Game::TSE;
  if (file_exists(dataDir, "1_00_music.gro"))     return Se1Game::TFE;
  return Se1Game::TFE;
}
