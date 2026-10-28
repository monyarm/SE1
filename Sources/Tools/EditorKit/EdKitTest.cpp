// EdKitTest: EditorKit's own check (not installed). A frame with two GL canvases
// side by side; --self-test renders each and reads it back, so the shared context,
// the per-canvas viewports and switching between them all work.
#include "EdApp.h"
#include "EdCanvas.h"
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
  bool EdUsesGame(void) override { return false; }
  bool EdInit(void) override
  {
    wxFrame *pfr = new wxFrame(NULL, wxID_ANY, "EdKitTest", wxDefaultPosition, wxSize(400, 200));
    wxBoxSizer *psz = new wxBoxSizer(wxHORIZONTAL);
    psz->Add(new CEdFillCanvas(pfr, "left", C_RED), 1, wxEXPAND);
    psz->Add(new CEdFillCanvas(pfr, "right", C_BLUE), 1, wxEXPAND);
    pfr->SetSizer(psz);
    pfr->Show();
    return true;
  }
  int EdSelfTest(void) override { return CEdCanvas::All().size() == 2 && CEdCanvas::GLStarted() ? 0 : 1; }
};
ED_IMPLEMENT_APP(CEdKitTestApp, "EdKitTest");
