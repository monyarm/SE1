#include "Engine/StdH.h"
#include "Engine/Game/Se1Startup.h"
#include "Engine/Game/Se1Config.h"
#include "Engine/Game/Se1GameInfo.h"
#include "Engine/Game/Se1Vfs.h"
#include <stdio.h>
#include <string.h>
#include <string>
#include <vector>

static bool takes_value(const char *a, const char *const *valueFlags) {
  if (strcmp(a, "--folder") == 0 || strcmp(a, "--gro") == 0 || strcmp(a, "--game") == 0) return true;
  for (const char *const *p = valueFlags; p != NULL && *p != NULL; ++p) {
    if (strcmp(a, *p) == 0) return true;
  }
  return false;
}

void SE_StartupParse(int argc, char **argv, const char *const *valueFlags, Se1StartupArgs &out) {
  out.game = out.type = out.firstFolder = NULL;
  for (int j = 1; j < argc; ++j) {
    const char *a = argv[j];
    if (takes_value(a, valueFlags)) {
      if (j + 1 >= argc) break;
      const char *v = argv[++j];
      if (strcmp(a, "--game") == 0) out.type = v;
      else if (strcmp(a, "--folder") == 0 && out.firstFolder == NULL) out.firstFolder = v;
      continue;
    }
    if (a[0] == '+' || (a[0] == '-' && a[1] != 0)) continue;
    if (out.game == NULL) out.game = a;
  }
}

static std::string join(const std::vector<std::string> &v) {
  std::string s;
  for (const std::string &x : v) s += (s.empty() ? "" : ", ") + x;
  return s;
}

static void apply(const Se1GameProfile &g) {
  SE_SetGameInfo(g.id.c_str(), g.moduleSuffix.c_str(), g.dataTestFile.c_str(),
                 g.gameName.c_str(), g.firstLevel.c_str(), g.introLevel.c_str(),
                 g.techTestLevel.c_str(), g.trainingLevel.c_str());
  SE_SetGameInstall(g.install.c_str());
}

// the game type of the install in the working directory, else the first --folder
static bool detect(const Se1StartupArgs &a, Se1GameProfile &g) {
  const char *dir = (SE_IsGameDir(".") || a.firstFolder == NULL) ? "." : a.firstFolder;
  const std::vector<std::string> ids = SE_DetectGames(dir);
  if (ids.size() == 1 && SE_ConfigResolveType(ids[0].c_str(), g)) return true;
  const std::vector<std::string> types = SE_ConfigTypeIds();
  if (types.empty()) {
    fprintf(stderr, "no game types found (is the games/ directory missing? SE1_GAMES_DIR names it)\n");
  } else if (ids.empty()) {
    fprintf(stderr, "no known game installed in '%s'; name a game from your config, or pass --game <type> (one of: %s)\n",
            dir, join(types).c_str());
  } else {
    fprintf(stderr, "'%s' looks like more than one game type (%s); pass --game <type>\n", dir, join(ids).c_str());
  }
  return false;
}

bool SE_StartupResolve(int argc, char **argv, const char *const *valueFlags) {
  Se1StartupArgs a;
  SE_StartupParse(argc, argv, valueFlags, a);
  SE_ConfigLoad();
  Se1GameProfile g;
  if (a.game != NULL) {
    std::string strError;
    if (!SE_ConfigResolveGame(a.game, g, a.type, &strError)) {
      const std::vector<std::string> games = SE_ConfigGameIds();
      fprintf(stderr, "%s; games in your config: %s (a game type goes with --game)\n", strError.c_str(),
              games.empty() ? "none" : join(games).c_str());
      return false;
    }
  } else if (a.type != NULL) {
    if (!SE_ConfigResolveType(a.type, g)) {
      fprintf(stderr, "unknown game type '%s' (one of: %s)\n", a.type, join(SE_ConfigTypeIds()).c_str());
      return false;
    }
  } else if (!detect(a, g)) {
    return false;
  }
  apply(g);
  SE_ConfigLoad();  // again, with the active game's own <name>.toml
  return true;
}

void SE_StartupBuildVfs(int argc, char **argv, const char *const *valueFlags) {
  Se1StartupArgs a;
  SE_StartupParse(argc, argv, valueFlags, a);
  Se1GameProfile g;
  const bool bInstall = SE_GetGameInfo().install[0] != 0
                     && SE_ConfigResolveGame(SE_GetGameInfo().install, g, SE_GetGameInfo().id);
  SE_VfsClear();
  // the base content: the install's folders, else --folder names it, else the
  // detected install or the working directory
  if (bInstall && (!g.folders.empty() || !g.gro.empty())) {
    for (const std::string &f : g.folders) SE_VfsAddDir(f.c_str());
    for (const std::string &f : g.gro) SE_VfsAddGro(f.c_str());
  } else if (a.firstFolder == NULL) {
    SE_VfsAddDir(".");
  }
  for (int j = 1; j < argc; ++j) {
    if (!takes_value(argv[j], valueFlags) || j + 1 >= argc) continue;
    const char *v = argv[j + 1];
    if (strcmp(argv[j], "--folder") == 0) SE_VfsAddDir(v);
    else if (strcmp(argv[j], "--gro") == 0) SE_VfsAddGro(v);
    ++j;
  }
  // the base game on top, then the player's saved order and toggles from the
  // content menu
  if (SE_GameInfoResolved()) {
    Se1GameProfile t;
    if (SE_ConfigResolveType(SE_GetGameInfo().id, t)) SE_VfsMarkBase(t.baseGro);
    SE_VfsApplySavedOrder(SE_GameConfigName());
  }
}
