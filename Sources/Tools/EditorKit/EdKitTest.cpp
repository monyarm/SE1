// EdKitTest: EditorKit's own check (not installed). A frame with two GL canvases
// side by side; --self-test renders each and reads it back, so the shared context,
// the per-canvas viewports and switching between them all work, then checks the
// engine GUI's dialogs (and, given a game, the file requester's view of its content).
#include "EdApp.h"
#include "EdCanvas.h"
#include "EngineGui.h"
#include <Engine/Graphics/DrawPort.h>

// a canvas filled with one colour, to see on screen
class CEdFillCanvas : public CEdCanvas {
public:
  CEdFillCanvas(wxWindow *pwnd, const char *strName, COLOR col)
    : CEdCanvas(pwnd, wxID_ANY, wxDefaultPosition, wxDefaultSize, 0, strName), efc_col(col) {}
protected:
  void Render(CDrawPort *pdp) override { pdp->Fill(efc_col|CT_OPAQUE); }
  COLOR efc_col;
};

class CEdKitTestApp : public CEdApp {
public:
  const char *EdName(void) override { return "EdKitTest"; }
  // a game only when one is given (its content tests the file requester)
  const char *const *EdValueFlags(void) override
  {
    static const char *const astr[] = {"--requester", NULL};
    return astr;
  }
  bool EdUsesGame(void) override
  {
    return EdHasFlag("--game") || EdHasFlag("--folder");
  }
  bool EdInit(void) override
  {
    wxFrame *pfr = new wxFrame(NULL, wxID_ANY, "EdKitTest", wxDefaultPosition, wxSize(400, 200));
    wxBoxSizer *psz = new wxBoxSizer(wxHORIZONTAL);
    psz->Add(new CEdFillCanvas(pfr, "left", C_RED), 1, wxEXPAND);
    psz->Add(new CEdFillCanvas(pfr, "right", C_BLUE), 1, wxEXPAND);
    pfr->SetSizer(psz);
    pfr->Show();
    // --requester <texture>: the texture requester, to look at
    const std::vector<std::string> astrRequester = EdFlagValues("--requester");
    if (!astrRequester.empty()) {
      const CTString strFile = astrRequester[0].c_str();
      CallAfter([strFile]() { _EngineGUI.BrowseTexture(CTFileName(strFile)); });
    }
    return true;
  }
  int EdSelfTest(void) override
  {
    if (CEdCanvas::All().size() != 2 || !CEdCanvas::GLStarted()) return 1;
    return EdEngineGuiSelfTest();
  }
};
ED_IMPLEMENT_APP(CEdKitTestApp, "EdKitTest");
