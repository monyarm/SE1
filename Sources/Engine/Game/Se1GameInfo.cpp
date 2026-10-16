#include "Engine/StdH.h"
#include "Engine/Game/Se1GameInfo.h"
#include <string.h>

static const Se1GameInfo _se1Games[2] = {
  { Se1Game::TFE, "tfe", "",   "1_00_music.gro"    },
  { Se1Game::TSE, "tse", "MP", "SE1_00_Levels.gro" },
};

static Se1Game _se1CurrentGame = Se1Game::TFE;

const Se1GameInfo &SE_GetGameInfo(void) { return _se1Games[(int)_se1CurrentGame]; }
void SE_SetGame(Se1Game game)           { _se1CurrentGame = game; }

const char *SE_GameIdFromArg(const char *arg) {
  if (arg == NULL) return NULL;
  for (const Se1GameInfo &g : _se1Games) {
    if (strcmp(arg, g.id) == 0) return g.id;
  }
  return NULL;
}
