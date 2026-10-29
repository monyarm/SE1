#ifndef SE_INCL_EDCANVAS_H
#define SE_INCL_EDCANVAS_H

#include "EditorKit.h"
#include <wx/glcanvas.h>
#include <Engine/Graphics/HostSurface.h>
#include <functional>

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

  // draws a frame now (when the engine's GL is up); false when it couldn't. A view
  // that locks, renders and swaps itself overrides it (after EnsureCanvas).
  virtual bool Redraw(void);
  // repaints (the old Invalidate)
  void Invalidate(BOOL bErase = TRUE) { Refresh(false); }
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

  // the context current and the viewport made; false while not on screen
  bool EnsureCanvas(void);
private:
  void OnPaint(wxPaintEvent &ev);
  void OnSize(wxSizeEvent &ev);
  bool ec_bTestFill = false;
  COLOR ec_colTest = 0;
};

// A canvas that draws through a function (a dialog's preview): put in an XRC
// placeholder's place with Attach; fnMouse gets its mouse events.
class CEdCallbackCanvas : public CEdCanvas {
public:
  CEdCallbackCanvas(wxWindow *pwndParent, const wxString &strName = "EdCallbackCanvas")
    : CEdCanvas(pwndParent, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxBORDER_SIMPLE, strName) {}
  std::function<void(CDrawPort *)> ecc_fnRender;
  void SetMouseHandler(const std::function<void(wxMouseEvent &)> &fnMouse);
  // in place of the placeholder strName of pwndDialog
  static CEdCallbackCanvas *Attach(wxWindow *pwndDialog, const char *strName,
                                   const std::function<void(CDrawPort *)> &fnRender);
protected:
  void Render(CDrawPort *pdp) override { if (ecc_fnRender) ecc_fnRender(pdp); else CEdCanvas::Render(pdp); }
};

// the GL entry points of the host's context (for the engine's GL loader)
void *EdGLGetProcAddress(const char *strName);

#endif  /* include-once check. */
