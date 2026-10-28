#include "EdApp.h"
#include "EdCanvas.h"
#include <wx/fs_mem.h>
#include <wx/xrc/xmlres.h>
#include <wx/timer.h>
#include <wx/evtloop.h>
#include <Engine/Game/Se1Startup.h>
#include <Engine/Game/Se1GameInfo.h>
#include <string.h>

#ifndef SE1_BUILD_ID
  #define SE1_BUILD_ID "unknown"
#endif

CEdApp &EdApp(void) { return *(CEdApp *)wxTheApp; }

int EdMain(int argc, char **argv, const char *strName)
{
  for (int i = 1; i < argc; i++) {
    if (strcmp(argv[i], "--version") == 0) {
      printf("%s %s\n", strName, SE1_BUILD_ID);
      return 0;
    }
  }
  return wxEntry(argc, argv);
}

static const char *const _astrEdValueFlags[] = { "--open", NULL };

std::vector<std::string> CEdApp::EdFlagValues(const char *strFlag) const
{
  std::vector<std::string> astr;
  for (size_t i = 1; i + 1 < ed_astrArgv.size(); i++) {
    if (ed_astrArgv[i] == strFlag) astr.push_back(ed_astrArgv[++i]);
  }
  return astr;
}

bool CEdApp::EdHasFlag(const char *strFlag) const
{
  for (size_t i = 1; i < ed_astrArgv.size(); i++) {
    if (ed_astrArgv[i] == strFlag) return true;
  }
  return false;
}

std::vector<std::string> CEdApp::EdPositionals(void) const
{
  std::vector<std::string> astr;
  bool bGameTaken = !const_cast<CEdApp *>(this)->EdUsesGame();
  for (size_t i = 1; i < ed_astrArgv.size(); i++) {
    const std::string &a = ed_astrArgv[i];
    bool bValue = false;
    for (const char *f : ed_astrValueFlags) {
      if (f != NULL && a == f) bValue = true;
    }
    if (bValue) { i++; continue; }
    if (a.size() > 1 && (a[0] == '-' || a[0] == '+')) continue;
    // with a game, the first positional is its name
    if (!bGameTaken) { bGameTaken = true; continue; }
    astr.push_back(a);
  }
  return astr;
}

bool CEdApp::EdLoadResources(void (*pfnEmbed)(void), const char *strName, const char *strXrc)
{
  pfnEmbed();
  const wxString strPath = wxString::Format("memory:%s/%s", strName, strXrc);
  if (!wxXmlResource::Get()->Load(strPath)) {
    fprintf(stderr, "%s: cannot load %s\n", EdName(), (const char *)strPath.utf8_str());
    return false;
  }
  return true;
}

bool CEdApp::OnInit(void)
{
  for (int i = 0; i < argc; i++) ed_astrArgv.push_back(argv[i].utf8_string());
  for (const std::string &s : ed_astrArgv) ed_apchArgv.push_back(const_cast<char *>(s.c_str()));
  ed_apchArgv.push_back(NULL);
  for (const char *const *p = _astrEdValueFlags; *p != NULL; p++) ed_astrValueFlags.push_back(*p);
  if (EdValueFlags() != NULL) {
    for (const char *const *p = EdValueFlags(); *p != NULL; p++) ed_astrValueFlags.push_back(*p);
  }
  ed_astrValueFlags.push_back(NULL);
  const int ctArgs = (int)ed_astrArgv.size();
  char **apchArgv = &ed_apchArgv[0];

  ed_bSelfTest = EdHasFlag("--self-test");
  if (ed_bSelfTest) _bNoErrorDialogs = TRUE;
  SetAppName(EdName());

  // the engine's streams work on the thread that enabled them (CTSTREAM_BEGIN in SE1)
  CTStream::EnableStreamHandling();
  try {
    // the game and its content, as SE1 does it
    if (EdUsesGame()) {
      if (!SE_StartupResolve(ctArgs, apchArgv, &ed_astrValueFlags[0])) return false;
      SE_StartupBuildVfs(ctArgs, apchArgv, &ed_astrValueFlags[0]);
    }
#ifdef PLATFORM_UNIX
    SE_InitEngine(apchArgv[0], "");
#else
    SE_InitEngine("");
#endif
    // the fonts come from the game's content
    if (EdUsesGame()) {
      _strModExt = SE_GetGameInfo().moduleSuffix;
      SE_UpdateModExt();
      SE_LoadDefaultFonts();
    }

    wxFileSystem::AddHandler(new wxMemoryFSHandler);
    wxInitAllImageHandlers();
    wxXmlResource::Get()->InitAllHandlers();

    if (!EdInit()) return false;
  } catch (const char *strError) {
    EdMessageBox(EdWx(strError), wxOK|wxICON_ERROR);
    return false;
  }

  if (ed_bSelfTest) StartSelfTest();
  return true;
}

int CEdApp::OnExit(void)
{
  EdExit();
  SE_EndEngine();
  CTStream::DisableStreamHandling();
  return wxApp::OnExit();
}

// the engine reports errors by throwing a string
bool CEdApp::OnExceptionInMainLoop(void)
{
  try {
    throw;
  } catch (const char *strError) {
    EdMessageBox(EdWx(strError), wxOK|wxICON_ERROR);
    return true;
  }
}

// wx's asserts: in --self-test they print and fail the test instead of asking
void CEdApp::OnAssertFailure(const wxChar *strFile, int iLine, const wxChar *strFunc,
                             const wxChar *strCond, const wxChar *strMsg)
{
  if (!ed_bSelfTest) {
    wxApp::OnAssertFailure(strFile, iLine, strFunc, strCond, strMsg);
    return;
  }
  ed_ctAsserts++;
  fprintf(stderr, "assert: %s:%d %s: %s %s\n", (const char *)wxString(strFile).utf8_str(), iLine,
          (const char *)wxString(strFunc).utf8_str(), (const char *)wxString(strCond).utf8_str(),
          (const char *)wxString(strMsg).utf8_str());
}

// The self-test waits for the windows to be on screen (up to 10 s), renders every
// canvas once and checks it, runs the editor's own test and quits with the result.
void CEdApp::StartSelfTest(void)
{
  ed_ptmSelfTest = new wxTimer(this);
  Bind(wxEVT_TIMER, &CEdApp::SelfTestTick, this);
  ed_ptmSelfTest->Start(100);
}

void CEdApp::SelfTestTick(wxTimerEvent &)
{
  bool bReady = true;
  for (CEdCanvas *pec : CEdCanvas::All()) {
    if (!pec->IsShownOnScreen()) bReady = false;
  }
  if (!bReady && ++ed_iSelfTestTries < 100) return;
  ed_ptmSelfTest->Stop();

  int iResult = 0;
  for (CEdCanvas *pec : CEdCanvas::All()) {
    if (!pec->SelfTest()) iResult = 1;
  }
  if (iResult == 0) iResult = EdSelfTest();
  if (ed_ctAsserts > 0) iResult = 1;
  printf("%s self-test: %d canvas(es), %s\n", EdName(), (int)CEdCanvas::All().size(),
         iResult == 0 ? "ok" : "FAILED");
  fflush(stdout);
  for (wxWindow *pwnd : wxTopLevelWindows) pwnd->Destroy();
  if (wxEventLoopBase::GetActive() != NULL) wxEventLoopBase::GetActive()->Exit(iResult);
}
