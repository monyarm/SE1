/* Copyright (c) 2026 SE1 contributors. GPLv2, see LICENSE.md. */

// se1-editors: a window that starts one of the editors, which sit beside it (the
// editor AppImage starts it when given no editor). Its arguments (a game, --folder,
// ...) go to the editor it starts. Plain wxWidgets: no engine.
//   se1-editors [game arguments] [--version] [--self-test]

#include <wx/wx.h>
#include <wx/filename.h>
#include <wx/stdpaths.h>
#include <cstdio>
#include <cstring>
#include <vector>

#ifndef SE1_BUILD_ID
#define SE1_BUILD_ID "unknown"
#endif

namespace {

struct Editor {
  const char *strFile;
  const char *strTitle;
  const char *strWhat;
};
const Editor _aEditors[] = {
  {"WorldEditor", "WorldEditor", "Levels: brushes, entities, terrain; play-test them"},
  {"Modeler", "Modeler", "Models (.mdl) from scripts and LightWave, OBJ or 3DS frames"},
  {"SeriousSkaStudio", "SeriousSkaStudio", "SKA models: meshes, skeletons, animations"},
  {"RCon", "RCon", "The dedicated server's remote console"},
};

class CPickerFrame : public wxFrame {
public:
  CPickerFrame(const wxArrayString &astrArgs)
    : wxFrame(NULL, wxID_ANY, "SE1 editors"), pf_astrArgs(astrArgs)
  {
    wxPanel *ppnl = new wxPanel(this);
    wxBoxSizer *psz = new wxBoxSizer(wxVERTICAL);
    psz->Add(new wxStaticText(ppnl, wxID_ANY, "Start an editor:"), 0, wxALL, 10);
    for (const Editor &ed : _aEditors) {
      wxButton *pbtn = new wxButton(ppnl, wxID_ANY, ed.strTitle);
      pbtn->SetToolTip(ed.strWhat);
      pbtn->Bind(wxEVT_BUTTON, [this, &ed](wxCommandEvent &) { Start(ed.strFile); });
      wxBoxSizer *prow = new wxBoxSizer(wxHORIZONTAL);
      prow->Add(pbtn, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 10);
      prow->Add(new wxStaticText(ppnl, wxID_ANY, ed.strWhat), 1, wxALIGN_CENTER_VERTICAL);
      psz->Add(prow, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, 10);
    }
    ppnl->SetSizer(psz);
    psz->SetSizeHints(this);
  }

private:
  // starts the editor beside this program with our arguments, and closes
  void Start(const char *strFile)
  {
    wxFileName fn(wxStandardPaths::Get().GetExecutablePath());
    fn.SetName(strFile);
    wxArrayString astrArgv;
    astrArgv.Add(fn.GetFullPath());
    for (const wxString &str : pf_astrArgs) astrArgv.Add(str);
    std::vector<const wchar_t *> apArgv;
    for (const wxString &str : astrArgv) apArgv.push_back(str.wc_str());
    apArgv.push_back(NULL);
    if (wxExecute(apArgv.data(), wxEXEC_ASYNC) == 0) {
      wxMessageBox(wxString::Format("Couldn't start %s.", fn.GetFullPath()), "SE1 editors", wxICON_ERROR, this);
      return;
    }
    Close();
  }
  wxArrayString pf_astrArgs;
};

class CPickerApp : public wxApp {
public:
  bool OnInit(void) override
  {
    bool bSelfTest = false;
    wxArrayString astrArgs;
    for (int i = 1; i < argc; i++) {
      const wxString str = argv[i];
      if (str == "--self-test") {
        bSelfTest = true;
        continue;
      }
      astrArgs.Add(str);
    }
    CPickerFrame *pfrm = new CPickerFrame(astrArgs);
    pfrm->Show();
    if (bSelfTest) {
      printf("se1-editors self-test: %u editors, ok\n", (unsigned)(sizeof(_aEditors)/sizeof(_aEditors[0])));
      pfrm->Destroy();
      pa_bDone = true;
    }
    return true;
  }
  // --version and --self-test are done in OnInit: exit successfully, with no loop
  int OnRun(void) override { return pa_bDone ? 0 : wxApp::OnRun(); }

private:
  bool pa_bDone = false;
};

}  // namespace

wxIMPLEMENT_APP_NO_MAIN(CPickerApp);

// --version before wx starts: GTK needs a display, a version doesn't
int main(int argc, char **argv)
{
  for (int i = 1; i < argc; i++) {
    if (strcmp(argv[i], "--version") == 0) {
      printf("se1-editors %s\n", SE1_BUILD_ID);
      return 0;
    }
  }
  return wxEntry(argc, argv);
}
