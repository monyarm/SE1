// EdKitTest: EditorKit's own check (not installed). A frame with two GL canvases
// side by side; --self-test renders each and reads it back, so the shared context,
// the per-canvas viewports and switching between them all work, then checks the
// engine GUI's dialogs (and, given a game, the file requester's view of its content).
#include "EdApp.h"
#include "EdCanvas.h"
#include "EngineGui.h"
#include <Engine/Graphics/DrawPort.h>
#include <Engine/Math/Object3D.h>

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
    static const char *const astr[] = {"--requester", "--read3d", NULL};
    return astr;
  }
  bool EdUsesGame(void) override
  {
    return EdHasFlag("--game") || EdHasFlag("--folder");
  }
  bool EdInit(void) override
  {
    // --read3d <file>: the editors' 3D reader on a file, as counts (for tests)
    for (const std::string &strFile : EdFlagValues("--read3d")) {
      extern void EdRead3DMesh_t(const UBYTE *pubData, SLONG slSize, const CTString &strExt, CObject3DMesh &mesh);
      try {
        FILE *pf = fopen(strFile.c_str(), "rb");
        if (pf == NULL) ThrowF_t("cannot open %s", strFile.c_str());
        std::vector<UBYTE> aub;
        int c;
        while ((c = fgetc(pf)) != EOF) aub.push_back((UBYTE)c);
        fclose(pf);
        CObject3DMesh mesh;
        CTString strExt = strrchr(strFile.c_str(), '.');
        EdRead3DMesh_t(&aub[0], (SLONG)aub.size(), strExt, mesh);
        printf("read3d %s: %d points, %d texture vertices, %d triangles, %d materials:", strFile.c_str(),
               mesh.m_avVertices.Count(), mesh.m_avTextureVertices.Count(), mesh.m_atTriangles.Count(), mesh.m_amMaterials.Count());
        for (INDEX i = 0; i < mesh.m_amMaterials.Count(); i++) printf(" %s", (const char *)mesh.m_amMaterials[i].m_strName);
        printf("\n");
      } catch (const char *strError) {
        printf("read3d %s: %s\n", strFile.c_str(), strError);
      }
    }
    if (!EdFlagValues("--read3d").empty()) {
      CallAfter([]() { wxTheApp->ExitMainLoop(); });
      return true;
    }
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
