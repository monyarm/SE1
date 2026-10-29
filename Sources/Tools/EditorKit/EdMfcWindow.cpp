#include "EdMfcWindow.h"
#include <wx/dcbuffer.h>
#include <wx/popupwin.h>
#include <wx/display.h>

CEdMfcWindow::CEdMfcWindow(wxWindow *pwndParent, wxWindowID id, const wxPoint &pos, const wxSize &size, long lStyle)
  : CEdMfcHandlers<wxWindow>(pwndParent, id, pos, size, lStyle|wxFULL_REPAINT_ON_RESIZE)
{
  SetBackgroundStyle(wxBG_STYLE_PAINT);
  Bind(wxEVT_PAINT, [this](wxPaintEvent &) {
    wxAutoBufferedPaintDC dc(this);
    OnPaint(dc);
  });
}

CEdMfcCanvas::CEdMfcCanvas(wxWindow *pwndParent, wxWindowID id, const wxPoint &pos, const wxSize &size,
                           long lStyle, const wxString &strName)
  : CEdMfcHandlers<CEdCanvas>(pwndParent, id, pos, size, lStyle, strName)
{
}

bool CEdMfcCanvas::Redraw(void)
{
  if (!EnsureCanvas()) return false;
  m_pViewPort = ec_pvp;
  m_pDrawPort = ec_pdp;
  OnPaint();
  return true;
}

void CEdMfcCanvas::OnPaint(void)
{
  if (m_pDrawPort == NULL || !m_pDrawPort->Lock()) return;
  Render(m_pDrawPort);
  m_pDrawPort->Unlock();
  if (m_pViewPort != NULL) m_pViewPort->SwapBuffers();
}

void CEdMfcCtrl::OnAttached(void)
{
  EdBindReflected(m_hWnd);
  m_hWnd->Bind(wxEVT_KILL_FOCUS, [this](wxFocusEvent &ev) { OnKillFocus(ev.GetWindow()); ev.Skip(); });
  m_hWnd->Bind(wxEVT_SET_FOCUS, [this](wxFocusEvent &ev) { OnSetFocus(ev.GetWindow()); ev.Skip(); });
  m_hWnd->Bind(wxEVT_KEY_DOWN, [this](wxKeyEvent &ev) {
    MSG msg = EdMessageOf(ev);
    if (PreTranslateMessage(&msg)) return;
    if (!OnKeyDown(EdVirtualKey(ev), 1, 0)) ev.Skip();
  });
  m_hWnd->Bind(wxEVT_CHAR, [this](wxKeyEvent &ev) {
    if (!OnChar(ev.GetUnicodeKey() != WXK_NONE ? ev.GetUnicodeKey() : ev.GetKeyCode(), 1, 0)) ev.Skip();
  });
  m_hWnd->Bind(wxEVT_LEFT_DOWN, [this](wxMouseEvent &ev) { OnLButtonDown(EdMouseFlags(ev), ev.GetPosition()); ev.Skip(); });
  m_hWnd->Bind(wxEVT_LEFT_UP, [this](wxMouseEvent &ev) { OnLButtonUp(EdMouseFlags(ev), ev.GetPosition()); ev.Skip(); });
  m_hWnd->Bind(wxEVT_LEFT_DCLICK, [this](wxMouseEvent &ev) { OnLButtonDblClk(EdMouseFlags(ev), ev.GetPosition()); ev.Skip(); });
  m_hWnd->Bind(wxEVT_RIGHT_DOWN, [this](wxMouseEvent &ev) { OnRButtonDown(EdMouseFlags(ev), ev.GetPosition()); ev.Skip(); });
  m_hWnd->Bind(wxEVT_MOTION, [this](wxMouseEvent &ev) { OnMouseMove(EdMouseFlags(ev), ev.GetPosition()); ev.Skip(); });
  m_hWnd->Bind(wxEVT_CONTEXT_MENU, [this](wxContextMenuEvent &ev) { if (!OnContextMenu(m_hWnd, ev.GetPosition())) ev.Skip(); });
}

namespace {
// the window a popup canvas lives in
class CEdPopupHost : public wxPopupTransientWindow {
public:
  CEdPopupHost(wxWindow *pwndOwner) : wxPopupTransientWindow(pwndOwner, wxBORDER_SIMPLE) {}
protected:
  void OnDismiss(void) override { CallAfter([this]() { Destroy(); }); }
};
}

CEdPopupCanvas::CEdPopupCanvas(wxWindow *pwndOwner) : CEdMfcCanvas(new CEdPopupHost(pwndOwner))
{
}

void CEdPopupCanvas::Popup(wxPoint ptScreen, wxSize sz)
{
  wxPopupTransientWindow *pPopup = (wxPopupTransientWindow *)GetParent();
  pPopup->SetClientSize(sz);
  SetSize(sz);
  pPopup->Position(ptScreen, wxSize(0, 0));
  pPopup->Popup(this);
}

void CEdPopupCanvas::DestroyWindow(void)
{
  ((wxPopupTransientWindow *)GetParent())->Dismiss();
}

wxRect CEdPopupCanvas::ScreenArea(wxWindow *pwnd)
{
  return wxDisplay(pwnd).GetClientArea();
}
