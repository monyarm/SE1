#include "EdCanvas.h"
#include <Engine/Graphics/ViewPort.h>
#include <Engine/Graphics/DrawPort.h>
#include <Engine/Graphics/GfxLibrary.h>
#include <Engine/Graphics/ImageInfo.h>
#include <algorithm>
#include <wx/xrc/xmlres.h>
#if defined(_WIN32)
  #include <windows.h>
#else
  #include <dlfcn.h>
#endif

static std::vector<CEdCanvas *> _apecCanvases;
static wxGLContext *_pglcShared = NULL;
static bool _bGLStarted = false;

// The engine's own context surface (SetHostGL): the shared context made current on
// any live canvas, for work canvases and context-wide calls.
class CEdContextSurface : public CHostSurface {
public:
  void GetSize(PIX &pixWidth, PIX &pixHeight) override {
    pixWidth = pixHeight = 1;
    if (!_apecCanvases.empty()) _apecCanvases[0]->GetPixelSize(pixWidth, pixHeight);
  }
  void MakeCurrent(void) override {
    for (CEdCanvas *pec : _apecCanvases) {
      if (pec->IsShownOnScreen() && _pglcShared->SetCurrent(*pec)) return;
    }
  }
  void Swap(void) override {}
};
static CEdContextSurface _ecsContext;

void *EdGLGetProcAddress(const char *strName)
{
#if defined(_WIN32)
  static HMODULE hGL = LoadLibraryA("opengl32.dll");
  typedef PROC (WINAPI *WglGetProcAddress)(LPCSTR);
  static WglGetProcAddress pfnWgl = (WglGetProcAddress)(void *)GetProcAddress(hGL, "wglGetProcAddress");
  void *p = pfnWgl != NULL ? (void *)pfnWgl(strName) : NULL;
  // wglGetProcAddress returns small values instead of NULL for core 1.1 functions
  if ((size_t)p <= 3 || p == (void *)-1) p = (void *)GetProcAddress(hGL, strName);
  return p;
#else
  // the core functions libGL exports, then the context's loader (EGL or GLX)
  void *p = dlsym(RTLD_DEFAULT, strName);
  if (p != NULL) return p;
#if !defined(__APPLE__)
  typedef void *(*GetProcAddress)(const char *);
  typedef void *(*GetCurrentContext)(void);
  static GetProcAddress pfnEgl = (GetProcAddress)dlsym(RTLD_DEFAULT, "eglGetProcAddress");
  static GetCurrentContext pfnEglCurrent = (GetCurrentContext)dlsym(RTLD_DEFAULT, "eglGetCurrentContext");
  static GetProcAddress pfnGlx = (GetProcAddress)dlsym(RTLD_DEFAULT, "glXGetProcAddressARB");
  if (pfnEgl != NULL && pfnEglCurrent != NULL && pfnEglCurrent() != NULL) p = pfnEgl(strName);
  if (p == NULL && pfnGlx != NULL) p = pfnGlx(strName);
#endif
  return p;
#endif
}

void CEdCanvasSurface::GetSize(PIX &pixWidth, PIX &pixHeight) { ecs_pec->GetPixelSize(pixWidth, pixHeight); }
void CEdCanvasSurface::MakeCurrent(void) { _pglcShared->SetCurrent(*ecs_pec); }
void CEdCanvasSurface::Swap(void) { ecs_pec->SwapBuffers(); }

// RGBA, double-buffered, 24-bit depth and a stencil
static wxGLAttributes CanvasAttributes(void)
{
  wxGLAttributes attrs;
  attrs.PlatformDefaults().RGBA().DoubleBuffer().Depth(24).Stencil(8).EndList();
  return attrs;
}

CEdCanvas::CEdCanvas(wxWindow *pwndParent, wxWindowID id, const wxPoint &pos, const wxSize &size,
                     long lStyle, const wxString &strName)
  : wxGLCanvas(pwndParent, CanvasAttributes(), id, pos, size, lStyle|wxFULL_REPAINT_ON_RESIZE, strName)
{
  ec_surface.ecs_pec = this;
  _apecCanvases.push_back(this);
  Bind(wxEVT_PAINT, &CEdCanvas::OnPaint, this);
  Bind(wxEVT_SIZE, &CEdCanvas::OnSize, this);
  // the engine draws every pixel
  Bind(wxEVT_ERASE_BACKGROUND, [](wxEraseEvent &) {});
}

CEdCanvas::~CEdCanvas(void)
{
  if (ec_pvp != NULL) {
    if (_pglcShared != NULL && IsShownOnScreen()) _pglcShared->SetCurrent(*this);
    _pGfx->DestroyWindowCanvas(ec_pvp);
    ec_pvp = NULL;
    ec_pdp = NULL;
  }
  _apecCanvases.erase(std::remove(_apecCanvases.begin(), _apecCanvases.end(), this), _apecCanvases.end());
}

const std::vector<CEdCanvas *> &CEdCanvas::All(void) { return _apecCanvases; }
bool CEdCanvas::GLStarted(void) { return _bGLStarted; }

void CEdCanvas::GetPixelSize(PIX &pixWidth, PIX &pixHeight) const
{
  const wxSize sz = GetClientSize() * GetContentScaleFactor();
  pixWidth = std::max(sz.x, 1);
  pixHeight = std::max(sz.y, 1);
}

// The shared context and the engine's GL start with the first canvas on screen; a
// canvas gets its viewport the first time it draws.
bool CEdCanvas::EnsureCanvas(void)
{
  if (!IsShownOnScreen()) return false;
  if (_pglcShared == NULL) {
    _pglcShared = new wxGLContext(this);
    if (!_pglcShared->IsOK()) {
      delete _pglcShared;
      _pglcShared = NULL;
      return false;
    }
  }
  if (!_pglcShared->SetCurrent(*this)) return false;
  if (!_bGLStarted) {
    _pGfx->SetHostGL(&_ecsContext, EdGLGetProcAddress);
    if (!_pGfx->ResetDisplayMode(GAT_OGL)) {
      wxLogError("The engine could not start OpenGL on this view.");
      return false;
    }
    _bGLStarted = true;
  }
  if (ec_pvp == NULL) {
    _pGfx->CreateHostCanvas(&ec_surface, &ec_pvp, &ec_pdp);
    if (ec_pvp == NULL) return false;
  }
  // a size change while it was off screen (a pane shown later) catches up here
  PIX pixW, pixH;
  GetPixelSize(pixW, pixH);
  if (ec_pdp->GetWidth() != pixW || ec_pdp->GetHeight() != pixH) {
    ec_pvp->Resize();
    ec_pdp = &ec_pvp->vp_Raster.ra_MainDrawPort;
  }
  return true;
}

void CEdCanvas::Render(CDrawPort *pdp)
{
  pdp->Fill(C_BLACK|CT_OPAQUE);
  pdp->FillZBuffer(ZBUF_BACK);
}

bool CEdCanvas::Redraw(void)
{
  if (!EnsureCanvas()) return false;
  if (!ec_pdp->Lock()) return false;
  if (ec_bTestFill) {
    ec_pdp->Fill(ec_colTest|CT_OPAQUE);
  } else {
    Render(ec_pdp);
  }
  ec_pdp->Unlock();
  ec_pvp->SwapBuffers();
  return true;
}

void CEdCanvas::OnPaint(wxPaintEvent &)
{
  wxPaintDC dc(this);
  Redraw();
}

void CEdCanvas::OnSize(wxSizeEvent &ev)
{
  if (ec_pvp != NULL && IsShownOnScreen() && _pglcShared != NULL && _pglcShared->SetCurrent(*this)) {
    ec_pvp->Resize();
    ec_pdp = &ec_pvp->vp_Raster.ra_MainDrawPort;
  }
  Refresh(false);
  ev.Skip();
}

void CEdCallbackCanvas::SetMouseHandler(const std::function<void(wxMouseEvent &)> &fnMouse)
{
  for (wxEventType et : {wxEVT_LEFT_DOWN, wxEVT_LEFT_UP, wxEVT_RIGHT_DOWN, wxEVT_RIGHT_UP, wxEVT_MOTION}) {
    Bind(wxEventTypeTag<wxMouseEvent>(et), [fnMouse](wxMouseEvent &ev) { fnMouse(ev); ev.Skip(); });
  }
}

CEdCallbackCanvas *CEdCallbackCanvas::Attach(wxWindow *pwndDialog, const char *strName,
                                             const std::function<void(CDrawPort *)> &fnRender)
{
  if (pwndDialog->FindWindow(wxString(strName) + "_container") == NULL) return NULL;
  CEdCallbackCanvas *pcnv = new CEdCallbackCanvas(pwndDialog, strName);
  pcnv->ecc_fnRender = fnRender;
  wxXmlResource::Get()->AttachUnknownControl(strName, pcnv, pwndDialog);
  return pcnv;
}

bool CEdCanvas::SelfTest(void)
{
  ec_bTestFill = true;
  ec_colTest = C_GREEN;
  bool bOk = false;
  if (EnsureCanvas() && ec_pdp->Lock()) {
    ec_pdp->Fill(ec_colTest|CT_OPAQUE);
    ec_pdp->Unlock();
    CImageInfo ii;
    ec_pdp->GrabScreen(ii);
    if (ii.ii_Picture != NULL) {
      const UBYTE *pub = ii.ii_Picture + ((ii.ii_Height/2)*ii.ii_Width + ii.ii_Width/2)*(ii.ii_BitsPerPixel/8);
      bOk = RGBToColor(pub[0], pub[1], pub[2]) == (ec_colTest & 0xFFFFFF00);
      if (!bOk) {
        fprintf(stderr, "self-test: %s read %02x%02x%02x, not green\n",
                (const char *)GetName().utf8_str(), pub[0], pub[1], pub[2]);
      }
    }
    ii.Clear();
  } else {
    fprintf(stderr, "self-test: %s has no GL canvas\n", (const char *)GetName().utf8_str());
  }
  ec_bTestFill = false;
  return bOk;
}
