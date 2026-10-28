/* Copyright (c) 2002-2012 Croteam Ltd. 
This program is free software; you can redistribute it and/or modify
it under the terms of version 2 of the GNU General Public License as published by
the Free Software Foundation


This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License along
with this program; if not, write to the Free Software Foundation, Inc.,
51 Franklin Street, Fifth Floor, Boston, MA 02110-1301 USA. */

// `SE1 --dedicated <config>`: a server with no window, sound or input, for the game
// the profile resolves like any other run. It reads its rounds from
// Scripts\Dedicated\<config>\ (init.ini, then <n>_begin.ini / <n>_end.ini per round)
// after Scripts\Dedicated_startup.ini. This was the separate DedicatedServer
// executable.

#include "SeriousSam/StdH.h"
#include <signal.h>
#include "SDL.h"
#include <Engine/Game/Se1GameInfo.h>
#include <Engine/Script/Se1Lua.h>

extern CGame *_pGame;
extern CTString sam_strGameName;
extern CTString sam_strFirstLevel;
extern CTString sam_strIntroLevel;
extern void InitializeGame(const char *strGameSettings);

namespace {

BOOL _bServing = TRUE;
BOOL _bForceRestart = FALSE;
BOOL _bForceNextMap = FALSE;

CTString _strSamVersion = "no version information";
INDEX ded_iMaxFPS = 100;
CTString ded_strConfig = "";
CTString ded_strLevel = "";
INDEX ded_bRestartWhenEmpty = TRUE;
FLOAT ded_tmTimeout = -1;

CTimerValue _tvLastLevelEnd((__int64) -1);
INDEX _iRound = 1;
BOOL _bHadPlayers = 0;
BOOL _bRestart = 0;
CTString _strBegScript;
CTString _strEndScript;

void QuitServer(void) { _bServing = FALSE; }
void RestartServer(void) { _bForceRestart = TRUE; }
void NextMap(void) { _bForceNextMap = TRUE; }
void SignalCatcher(int) { _bServing = FALSE; }

// sleep away what is left of this frame at ded_iMaxFPS
void LimitFrameRate(void)
{
  static CTimerValue tvLast(-1.0f);
  const CTimerValue tvNow = _pTimer->GetHighPrecisionTimer();
  const TIME tmCurrentDelta = (tvNow-tvLast).GetSeconds();
  ded_iMaxFPS = ClampDn(ded_iMaxFPS, (INDEX)1);
  const TIME tmWantedDelta = 1.0f / ded_iMaxFPS;
  if (tmCurrentDelta<tmWantedDelta) _pTimer->Sleep((DWORD)((tmWantedDelta-tmCurrentDelta)*1000.0f));
  tvLast = _pTimer->GetHighPrecisionTimer();
}

void LoadingHook_t(CProgressHookInfo *pphi)
{
  static CTimerValue tvLast((__int64) 0);
  const CTimerValue tvNow = _pTimer->GetHighPrecisionTimer();
  if (!_bServing) ThrowF_t(TRANS("User break!"));
  // only the first and last update, and one every 0.1s
  if (pphi->phi_fCompleted!=0 && pphi->phi_fCompleted!=1 && (tvNow-tvLast).GetSeconds() < 0.1f) return;
  tvLast = tvNow;
  printf("%s : %3.0f%%\n", (const char *) pphi->phi_strDescription, pphi->phi_fCompleted*100);
}

BOOL StartGame(CTString &strLevel)
{
  for (INDEX i = 0; i < 4; i++) _pGame->gm_aiStartLocalPlayers[i] = -1;
  _pGame->gam_strCustomLevel = strLevel;
  _pGame->gm_strNetworkProvider = "TCP/IP Server";
  CUniversalSessionProperties sp;
  _pGame->SetMultiPlayerSession(sp);
  return _pGame->NewGame(_pGame->gam_strSessionName, strLevel, sp);
}

void ExecScript(const CTFileName &fnmScript)
{
  CPrintF("Executing: '%s'\n", (const char *) fnmScript);
  CTString strCmd;
  strCmd.PrintF("include \"%s\"", (const char *) fnmScript);
  _pShell->Execute(strCmd);
}

void StartLevel(void)
{
  printf("\n");
  SetProgressHook(LoadingHook_t);
  StartGame(ded_strLevel);
  _bHadPlayers = 0;
  _bRestart = 0;
  SetProgressHook(NULL);
  printf("\n");
  _tvLastLevelEnd = CTimerValue((__int64) -1);
}

void RoundBegin(void)
{
  // the round's scripts, back to the first round when there are no more
  FOREVER {
    _strBegScript.PrintF("%s%d_begin.ini", (const char *) ded_strConfig, _iRound);
    _strEndScript.PrintF("%s%d_end.ini",   (const char *) ded_strConfig, _iRound);
    if (FileExists(_strBegScript)) break;
    if (_iRound==1) {
      CPrintF(TRANSV("No scripts present!\n"));
      _bServing = FALSE;
      return;
    }
    _iRound = 1;
  }
  ExecScript(_strBegScript);
  if (ded_strLevel=="") {
    CPrintF(TRANSV("ERROR: No next level specified!\n"));
    _bServing = FALSE;
    return;
  }
  StartLevel();
  CPrintF(TRANSV("\nALL OK: Dedicated server is now running!\n"));
  CPrintF(TRANSV("Use Ctrl+C to shutdown the server.\n\n"));
}

void RoundEnd(void)
{
  CPrintF("end of round---------------------------\n");
  ExecScript(_strEndScript);
  _iRound++;
}

// one frame: run the game, pause it while nobody is connected, restart when the
// last player leaves
void DoGame(void)
{
  if (_pGame->gm_bGameOn) {
    _pGame->GameMainLoop();
    if (_pGame->GetPlayersCount()) {
      if (!_bHadPlayers && _pNetwork->IsPaused()) _pNetwork->TogglePause();
      _bHadPlayers = 1;
    } else if (_bHadPlayers) {
      _bRestart = TRUE;
    } else if (!_pNetwork->IsPaused()) {
      _pNetwork->TogglePause();
    }
  } else {
    _pNetwork->GameInactive();
  }
  LimitFrameRate();
}

void atexit_sdlquit(void) { static bool firsttime = true; if (firsttime) { firsttime = false; SDL_Quit(); } }

BOOL Init(const char *argv0, const char *strConfig)
{
  _bDedicatedServer = TRUE;
  if (SDL_Init(0) == -1) {   // timers only: no video, audio or input
    fprintf(stderr, "SDL_Init(0) failed! Aborting.\n");
    return FALSE;
  }
  atexit(atexit_sdlquit);

  ded_strConfig = CTString("Scripts\\Dedicated\\")+strConfig+"\\";
  _strLogFile = CTString("Dedicated_")+strConfig;

  SE_InitEngine(argv0, sam_strGameName);
  _strModExt = SE_GetGameInfo().moduleSuffix;
  SE_UpdateModExt();
  SE_LuaInit();

  InitTranslation();
  try {
    AddTranslationTablesDir_t(CTString("Data\\Translations\\"), CTString("*.txt"));
    FinishTranslationTable();
  } catch (const char *strError) {
    FatalError("%s", strError);
  }
  _pShell->Execute("con_bNoWarnings=1;");

  _pShell->DeclareSymbol("persistent user INDEX ded_iMaxFPS;", (void *) &ded_iMaxFPS);
  _pShell->DeclareSymbol("user void Quit(void);", (void *) &QuitServer);
  _pShell->DeclareSymbol("user CTString ded_strLevel;", (void *) &ded_strLevel);
  _pShell->DeclareSymbol("user FLOAT ded_tmTimeout;", (void *) &ded_tmTimeout);
  _pShell->DeclareSymbol("user INDEX ded_bRestartWhenEmpty;", (void *) &ded_bRestartWhenEmpty);
  _pShell->DeclareSymbol("user void Restart(void);", (void *) &RestartServer);
  _pShell->DeclareSymbol("user void NextMap(void);", (void *) &NextMap);
  _pShell->DeclareSymbol("user CTString sam_strIntroLevel;", (void *) &sam_strIntroLevel);
  _pShell->DeclareSymbol("persistent user CTString sam_strGameName;", (void *) &sam_strGameName);
  _pShell->DeclareSymbol("user CTString sam_strFirstLevel;", (void *) &sam_strFirstLevel);

  InitializeGame("Data\\DedicatedServer.gms");
  _pNetwork->md_strGameID = sam_strGameName;

  LoadStringVar(CTString("Data\\Var\\Sam_Version.var"), _strSamVersion);
  CPrintF(TRANSV("Serious Sam version: %s\n"), (const char *) _strSamVersion);

  signal(SIGINT, SignalCatcher);
  signal(SIGTERM, SignalCatcher);
#ifdef SIGHUP
  signal(SIGHUP, SignalCatcher);
  signal(SIGQUIT, SignalCatcher);
#endif

  if (_fnmMod!="") _pShell->Execute(CTString("include \"Scripts\\Mod_startup.ini\";"));
  return TRUE;
}

int Serve(const char *argv0, const char *strConfig)
{
  if (!Init(argv0, strConfig)) return 1;
  _bServing = TRUE;
  ExecScript(CTFILENAME("Scripts\\Dedicated_startup.ini"));
  ExecScript(ded_strConfig+"init.ini");
  RoundBegin();

  while (_bServing) {
    DoGame();
    if (_pNetwork->IsGameFinished()) {
      if (_tvLastLevelEnd.tv_llValue<0) {
        _tvLastLevelEnd = _pTimer->GetHighPrecisionTimer();
        RoundEnd();
      } else if ((_pTimer->GetHighPrecisionTimer()-_tvLastLevelEnd).GetSeconds()>ded_tmTimeout) {
        RoundBegin();
      }
    }
    if (_bRestart||_bForceRestart) {
      if (ded_bRestartWhenEmpty||_bForceRestart) {
        _bForceRestart = FALSE;
        _bRestart = FALSE;
        RoundEnd();
        CPrintF(TRANSV("\nNOTE: Restarting server!\n\n"));
        RoundBegin();
      } else {
        _bRestart = FALSE;
        _bHadPlayers = FALSE;
      }
    }
    if (_bForceNextMap) {
      StartLevel();
      _bForceNextMap = FALSE;
    }
  }

  _pGame->StopGame();
  _pGame->End();
  SE_EndEngine();
  return 0;
}

}  // namespace

int SE1_DedicatedMain(const char *argv0, const char *strConfig)
{
  int iResult = 1;
  CTSTREAM_BEGIN {
    iResult = Serve(argv0, strConfig);
  } CTSTREAM_END;
  return iResult;
}
