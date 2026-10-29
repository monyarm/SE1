#ifndef SE_INCL_EDAPP_H
#define SE_INCL_EDAPP_H

#include "EditorKit.h"

// The application base of every editor. OnInit takes the same command line as SE1
// (Engine/Game/Se1Startup.h): a positional game install, --game <type>, --folder and
// --gro, so an editor sees the base game and the mods a level uses in the game's
// load order. On top of that:
//   --open <file>  a document to open (repeatable)
//   --self-test    start, render every canvas once, check it, quit (exit status)
//   --version      print the build and quit
class CEdApp : public wxApp {
public:
  // --- what an editor provides
  // its name: window titles, its preferences section
  virtual const char *EdName(void) = 0;
  // whether it works on a game's content (false: no game selection, positionals are
  // its own, as RCon's host and port)
  virtual bool EdUsesGame(void) { return true; }
  // the engine's game ID: an editor that runs the game (WorldEditor) has one, and
  // the engine starts its network and loads the entity classes then
  virtual const char *EdGameID(void) { return ""; }
  // its own flags that take a value (NULL-terminated), besides the startup ones
  virtual const char *const *EdValueFlags(void) { return NULL; }
  // after the engine started: make and show the main window
  virtual bool EdInit(void) = 0;
  virtual void EdExit(void) {}
  // the self-test beyond rendering the canvases: 0 passes
  virtual int EdSelfTest(void) { return 0; }

  // --- the command line, as UTF-8
  std::vector<std::string> ed_astrArgv;
  // the values of a flag that takes one, in order
  std::vector<std::string> EdFlagValues(const char *strFlag) const;
  bool EdHasFlag(const char *strFlag) const;
  // the positionals not taken by the startup (all of them without a game)
  std::vector<std::string> EdPositionals(void) const;
  bool ed_bSelfTest = false;
  // whether a self-test may save files: only into a --folder given on top of the game's
  // content (the tests' scratch mod), never into the game's own folder
  bool EdSelfTestCanWrite(void) const;

  // the old registry calls, on the preferences ("<section>.<key>" in editors.toml)
  INDEX GetProfileInt(const char *strSection, const char *strKey, INDEX iDefault);
  void WriteProfileInt(const char *strSection, const char *strKey, INDEX iValue);
  CTString GetProfileString(const char *strSection, const char *strKey, const char *strDefault);
  void WriteProfileString(const char *strSection, const char *strKey, const char *strValue);

  // embedded resources (se1_embed in CMake): pfnEmbed is the generated
  // SE1Embed_<NAME>, strXrc the XRC file among them
  bool EdLoadResources(void (*pfnEmbed)(void), const char *strName, const char *strXrc);

  // wxApp
  bool OnInit(void) override;
  int OnExit(void) override;
  bool OnExceptionInMainLoop(void) override;
  void OnAssertFailure(const wxChar *strFile, int iLine, const wxChar *strFunc,
                       const wxChar *strCond, const wxChar *strMsg) override;
  int ed_ctAsserts = 0;

private:
  std::vector<const char *> ed_astrValueFlags;
  std::vector<char *> ed_apchArgv;
  int ed_iSelfTestTries = 0;
  void StartSelfTest(void);
  void SelfTestTick(class wxTimerEvent &ev);
  class wxTimer *ed_ptmSelfTest = NULL;
};

CEdApp &EdApp(void);

// An editor's main(): --version prints "<name> <build>" without starting the GUI
// (no display needed), anything else runs the app.
int EdMain(int argc, char **argv, const char *strName);
#define ED_IMPLEMENT_APP(cls, name) \
  wxIMPLEMENT_APP_NO_MAIN(cls); \
  int main(int argc, char **argv) { return EdMain(argc, argv, name); }

#endif  /* include-once check. */
