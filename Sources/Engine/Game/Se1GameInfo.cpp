#include "Engine/StdH.h"
#include "Engine/Game/Se1GameInfo.h"
#include "Engine/Game/Se1Config.h"
#include <string>
#include <string.h>
#include <stdio.h>
#include <sys/stat.h>

// Active profile: the single source of truth for the resolved game.
static Se1GameInfo _se1Active = { "", "", "", "", "", "", "", "", "" };
static std::string _strInstall;
static bool _se1Resolved = false;

const Se1GameInfo &SE_GetGameInfo(void) { return _se1Active; }
bool SE_GameInfoResolved(void) { return _se1Resolved; }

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
  SE_SetGameInstall("");
  _se1Resolved = true;
}

void SE_SetGameInstall(const char *install) {
  _strInstall = (install != NULL) ? install : "";
  _se1Active.install = _strInstall.c_str();
}

const char *SE_GameConfigName(void) {
  return (_se1Active.install != NULL && _se1Active.install[0] != 0) ? _se1Active.install : _se1Active.id;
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
  for (const std::string &id : SE_ConfigTypeIds()) {
    Se1GameProfile g;
    if (SE_ConfigResolveType(id.c_str(), g) && !g.dataTestFile.empty()
        && file_exists(dataDir, g.dataTestFile.c_str())) return true;
  }
  return false;
}

std::vector<std::string> SE_DetectGames(const char *dataDir) {
  std::vector<std::string> best;
  if (dataDir == NULL) return best;
  // ModEXT.txt is the retail mod-extension marker (TSE ships "MP"); it is not
  // our module suffix, so profiles name it separately as `modext`.
  char modext[64] = "";
  const bool bModExt = read_first_line(dataDir, "ModEXT.txt", modext, sizeof(modext));
  int iBest = 1;   // a score of 0 never wins
  for (const std::string &id : SE_ConfigTypeIds()) {
    Se1GameProfile g;
    if (!SE_ConfigResolveType(id.c_str(), g)) continue;
    int iScore = 0;
    if (bModExt && !g.modext.empty() && g.modext == modext) iScore += 2;
    if (!g.dataTestFile.empty() && file_exists(dataDir, g.dataTestFile.c_str())) iScore += 1;
    if (iScore > iBest) { best.clear(); iBest = iScore; }
    if (iScore == iBest) best.push_back(g.id);
  }
  return best;
}
