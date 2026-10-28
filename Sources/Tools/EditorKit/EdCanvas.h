#ifndef SE_INCL_EDCANVAS_H
#define SE_INCL_EDCANVAS_H

#include "EditorKit.h"
#include <wx/glcanvas.h>
#include <Engine/Graphics/HostSurface.h>

class CEdCanvas;

// the engine's view of one canvas (CHostSurface's GetSize would hide wxWindow's)
class CEdCanvasSurface : public CHostSurface {
public:
  CEdCanvas *ecs_pec;
  void GetSize(PIX &pixWidth, PIX &pixHeight) override;
  void MakeCurrent(void) override;
  void Swap(void) override;
};

// A GL view the engine renders into, through the host-surface path: every canvas
// shares one wxGLContext, which is also the engine's context (CGfxLibrary::SetHostGL).
// The engine's GL starts with the first canvas that is shown. Derive and override
// Render(); call Redraw() (or Refresh()) when it changes.
class CEdCanvas : public wxGLCanvas {
public:
  CEdCanvas(wxWindow *pwndParent, wxWindowID id = wxID_ANY,
            const wxPoint &pos = wxDefaultPosition, const wxSize &size = wxDefaultSize,
            long lStyle = 0, const wxString &strName = "EdCanvas");
  ~CEdCanvas(void);

  // draws a frame now (when the engine's GL is up); false when it couldn't
  bool Redraw(void);
  // the drawable size in pixels
  void GetPixelSize(PIX &pixWidth, PIX &pixHeight) const;

  CViewPort *ec_pvp = NULL;
  CDrawPort *ec_pdp = NULL;
  CEdCanvasSurface ec_surface;

  // every live canvas, oldest first
  static const std::vector<CEdCanvas *> &All(void);
  // whether the engine's GL has started
  static bool GLStarted(void);

  // the self-test: fills with a colour, reads the centre back; true when it matches
  bool SelfTest(void);

protected:
  // draws the view; the drawport is locked. The default clears to black.
  virtual void Render(CDrawPort *pdp);

private:
  bool EnsureCanvas(void);
  void OnPaint(wxPaintEvent &ev);
  void OnSize(wxSizeEvent &ev);
  bool ec_bTestFill = false;
  COLOR ec_colTest = 0;
};

// the GL entry points of the host's context (for the engine's GL loader)
void *EdGLGetProcAddress(const char *strName);

#endif  /* include-once check. */
