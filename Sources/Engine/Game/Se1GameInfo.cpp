#include "Engine/StdH.h"
#include "Engine/Game/Se1GameInfo.h"
#include <string>
#include <string.h>
#include <stdio.h>
#include <sys/stat.h>

// Detection/fallback selector for the built-in games. Config ([game.<name>])
// is authoritative for the active profile (SE_SetGameInfo); this table only
// backs SE_DetectGame and the no-config fallback (SE_SetGame), so there is no
// second copy of the profile data that can disagree with config.
static const Se1GameInfo _se1Games[2] = {
  { "tfe", "TFE",   "1_00_music.gro",    "serioussam",   "Levels\\01_Hatshepsut.wld",
    "Levels\\Intro.wld", "Levels\\TechTest.wld", "Levels\\KarnakDemo.wld" },
  { "tse", "TSE", "SE1_00_Levels.gro", "serioussamse", "Levels\\LevelsMP\\1_0_InTheLastEpisode.wld",
    "Levels\\LevelsMP\\Intro.wld", "Levels\\LevelsMP\\Technology\\TechTest.wld", "Levels\\KarnakDemo.wld" },
};

// Active profile: the single source of truth for the resolved game.
static Se1GameInfo _se1Active = _se1Games[(int)Se1Game::TFE];
static bool _se1Resolved = false;

const Se1GameInfo &SE_GetGameInfo(void) { return _se1Active; }
bool SE_GameInfoResolved(void) { return _se1Resolved; }
void SE_SetGame(Se1Game game) {
  _se1Active = _se1Games[(int)game];
  _se1Resolved = true;
}

void SE_SetGameInfo(const char *id, const char *moduleSuffix,
                    const char *dataTestFile, const char *gameName,
                    const char *firstLevel, const char *introLevel,
                    const char *techTestLevel, const char *trainingLevel) {
  static std::string sId, sSuffix, sTest, sName, sFirst, sIntro, sTech, sTrain;
  sId = (id != NULL) ? id : "";
  sSuffix = (moduleSuffix != NULL) ? moduleSuffix : "";
  sTest = (dataTestFile != NULL) ? dataTestFile : "";
  sName = (gameName != NULL) ? gameName : "";
  sFirst = (firstLevel != NULL) ? firstLevel : "";
  sIntro = (introLevel != NULL) ? introLevel : "";
  sTech = (techTestLevel != NULL) ? techTestLevel : "";
  sTrain = (trainingLevel != NULL) ? trainingLevel : "";
  _se1Active.id = sId.c_str();
  _se1Active.moduleSuffix = sSuffix.c_str();
  _se1Active.dataTestFile = sTest.c_str();
  _se1Active.gameName = sName.c_str();
  _se1Active.firstLevel = sFirst.c_str();
  _se1Active.introLevel = sIntro.c_str();
  _se1Active.techTestLevel = sTech.c_str();
  _se1Active.trainingLevel = sTrain.c_str();
  _se1Resolved = true;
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

bool SE_IsGameDir(const char *dataDir) {
  if (dataDir == NULL) return false;
  if (file_exists(dataDir, "ModEXT.txt")) return true;
  for (const Se1GameInfo &g : _se1Games) if (file_exists(dataDir, g.dataTestFile)) return true;
  return false;
}

Se1Game SE_DetectGame(const char *dataDir) {
  if (dataDir == NULL) return Se1Game::TFE;
  // 1. ModEXT.txt: the TSE install ships the retail mod-extension "MP" => TSE.
  //    This is a detection marker, independent of our internal module suffix
  //    (which is "TSE"), so do not compare it against moduleSuffix.
  char suffix[64];
  if (read_first_line(dataDir, "ModEXT.txt", suffix, sizeof(suffix))) {
    if (strcmp(suffix, "MP") == 0)
      return Se1Game::TSE;
  }
  // 2. gro sniff (names come from the detection/fallback selector table)
  if (file_exists(dataDir, _se1Games[(int)Se1Game::TSE].dataTestFile))
    return Se1Game::TSE;
  if (file_exists(dataDir, _se1Games[(int)Se1Game::TFE].dataTestFile))
    return Se1Game::TFE;
  return Se1Game::TFE;
}
