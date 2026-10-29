#ifndef SE_INCL_EDMFCWINDOW_H
#define SE_INCL_EDMFCWINDOW_H

#include "EdPortAids.h"
#include "EdCanvas.h"
#include "EdCommands.h"
#include "EdKeys.h"
#include <map>
#include <wx/timer.h>

// The handlers an MFC window had, called from wx's events: a window ported from MFC
// derives from CEdMfcWindow (wxWindow) or CEdMfcCanvas (a GL view the engine draws
// into) and overrides the ones it had. Points are in client pixels (the drawable's,
// on a canvas); keys are virtual-key codes (EdKeys.h). MFC's timers (SetTimer,
// KillTimer, OnTimer) and the few window calls the old code makes come along.
template<class Base> class CEdMfcHandlers : public Base, public CEdCommandTarget {
public:
  template<class... Args> CEdMfcHandlers(Args &&...args) : Base(std::forward<Args>(args)...) { BindHandlers(); }
  ~CEdMfcHandlers(void) { for (auto &it : emh_mapTimers) delete it.second; }

  virtual void OnLButtonDown(UINT nFlags, wxPoint point) {}
  virtual void OnLButtonUp(UINT nFlags, wxPoint point) {}
  virtual void OnLButtonDblClk(UINT nFlags, wxPoint point) {}
  virtual void OnRButtonDown(UINT nFlags, wxPoint point) {}
  virtual void OnRButtonUp(UINT nFlags, wxPoint point) {}
  virtual void OnRButtonDblClk(UINT nFlags, wxPoint point) {}
  virtual void OnMButtonDown(UINT nFlags, wxPoint point) {}
  virtual void OnMButtonUp(UINT nFlags, wxPoint point) {}
  virtual void OnMouseMove(UINT nFlags, wxPoint point) {}
  // zDelta in MFC's units (120 a notch); point on the screen, as MFC gave it
  virtual BOOL OnMouseWheel(UINT nFlags, short zDelta, wxPoint pt) { return FALSE; }
  virtual void OnKeyDown(UINT nChar, UINT nRepCnt, UINT nFlags) {}
  virtual void OnKeyUp(UINT nChar, UINT nRepCnt, UINT nFlags) {}
  virtual void OnChar(UINT nChar, UINT nRepCnt, UINT nFlags) {}
  virtual void OnSize(UINT nType, int cx, int cy) {}
  virtual void OnTimer(UINT_PTR nIDEvent) {}
  virtual void OnKillFocus(wxWindow *pwndNew) {}
  virtual void OnSetFocus(wxWindow *pwndOld) {}
  // point on the screen
  virtual void OnContextMenu(wxWindow *pwnd, wxPoint point) {}

  // MFC's timers: OnTimer(nIDEvent) every uElapse ms until KillTimer
  UINT_PTR SetTimer(UINT_PTR nIDEvent, UINT uElapse, void *pfnUnused = NULL)
  {
    wxTimer *&ptm = emh_mapTimers[nIDEvent];
    if (ptm == NULL) {
      ptm = new wxTimer;
      ptm->Bind(wxEVT_TIMER, [this, nIDEvent](wxTimerEvent &) { OnTimer(nIDEvent); });
    }
    ptm->Start(uElapse);
    return nIDEvent;
  }
  BOOL KillTimer(UINT_PTR nIDEvent)
  {
    auto it = emh_mapTimers.find(nIDEvent);
    if (it == emh_mapTimers.end()) return FALSE;
    it->second->Stop();
    return TRUE;
  }
  // the window calls of the old code
  ED_MFC_WINDOW_CALLS()
  void SetCapture(void) { if (!this->HasCapture()) this->CaptureMouse(); }
  void ReleaseCapture(void) { if (this->HasCapture()) this->ReleaseMouse(); }
  void GetClientRect(CRect *prc) const { *prc = CRect(wxPoint(0, 0), ClientPixels()); }

protected:
  // the client size in the units handlers get (a canvas's drawable pixels)
  virtual wxSize ClientPixels(void) const { return this->GetClientSize(); }
  virtual wxPoint ToPixels(const wxPoint &pt) const { return pt; }
private:
  std::map<UINT_PTR, wxTimer *> emh_mapTimers;
  void BindHandlers(void)
  {
    this->Bind(wxEVT_LEFT_DOWN, &CEdMfcHandlers::OnMouse, this);
    this->Bind(wxEVT_LEFT_UP, &CEdMfcHandlers::OnMouse, this);
    this->Bind(wxEVT_LEFT_DCLICK, &CEdMfcHandlers::OnMouse, this);
    this->Bind(wxEVT_RIGHT_DOWN, &CEdMfcHandlers::OnMouse, this);
    this->Bind(wxEVT_RIGHT_UP, &CEdMfcHandlers::OnMouse, this);
    this->Bind(wxEVT_RIGHT_DCLICK, &CEdMfcHandlers::OnMouse, this);
    this->Bind(wxEVT_MIDDLE_DOWN, &CEdMfcHandlers::OnMouse, this);
    this->Bind(wxEVT_MIDDLE_UP, &CEdMfcHandlers::OnMouse, this);
    this->Bind(wxEVT_MOTION, &CEdMfcHandlers::OnMouse, this);
    this->Bind(wxEVT_MOUSEWHEEL, &CEdMfcHandlers::OnMouse, this);
    this->Bind(wxEVT_KEY_DOWN, [this](wxKeyEvent &ev) { OnKeyDown(EdVirtualKey(ev), 1, 0); ev.Skip(); });
    this->Bind(wxEVT_KEY_UP, [this](wxKeyEvent &ev) { OnKeyUp(EdVirtualKey(ev), 1, 0); ev.Skip(); });
    this->Bind(wxEVT_CHAR, [this](wxKeyEvent &ev) { OnChar(ev.GetUnicodeKey() != WXK_NONE ? ev.GetUnicodeKey() : ev.GetKeyCode(), 1, 0); ev.Skip(); });
    this->Bind(wxEVT_SIZE, [this](wxSizeEvent &ev) { const wxSize sz = ClientPixels(); OnSize(0, sz.x, sz.y); ev.Skip(); });
    this->Bind(wxEVT_SET_FOCUS, [this](wxFocusEvent &ev) { OnSetFocus(ev.GetWindow()); ev.Skip(); });
    this->Bind(wxEVT_KILL_FOCUS, [this](wxFocusEvent &ev) { OnKillFocus(ev.GetWindow()); ev.Skip(); });
    this->Bind(wxEVT_CONTEXT_MENU, [this](wxContextMenuEvent &ev) {
      wxPoint pt = ev.GetPosition();
      if (pt == wxDefaultPosition) pt = this->wxWindow::ClientToScreen(wxPoint(0, 0));
      OnContextMenu(this, pt);
    });
    this->Bind(wxEVT_MOUSE_CAPTURE_LOST, [](wxMouseCaptureLostEvent &) {});
  }
  void OnMouse(wxMouseEvent &ev)
  {
    const UINT nFlags = EdMouseFlags(ev);
    const wxPoint point = ToPixels(ev.GetPosition());
    const wxEventType et = ev.GetEventType();
    if (et == wxEVT_LEFT_DOWN) { this->SetFocus(); OnLButtonDown(nFlags, point); }
    else if (et == wxEVT_LEFT_UP) OnLButtonUp(nFlags, point);
    else if (et == wxEVT_LEFT_DCLICK) OnLButtonDblClk(nFlags, point);
    else if (et == wxEVT_RIGHT_DOWN) { this->SetFocus(); OnRButtonDown(nFlags, point); }
    else if (et == wxEVT_RIGHT_UP) OnRButtonUp(nFlags, point);
    else if (et == wxEVT_RIGHT_DCLICK) OnRButtonDblClk(nFlags, point);
    else if (et == wxEVT_MIDDLE_DOWN) OnMButtonDown(nFlags, point);
    else if (et == wxEVT_MIDDLE_UP) OnMButtonUp(nFlags, point);
    else if (et == wxEVT_MOTION) OnMouseMove(nFlags, point);
    else if (et == wxEVT_MOUSEWHEEL) {
      const int iNotches = ev.GetWheelDelta() != 0 ? ev.GetWheelRotation()*120/ev.GetWheelDelta() : 0;
      if (!OnMouseWheel(nFlags, (short)iNotches, this->wxWindow::ClientToScreen(ev.GetPosition()))) ev.Skip();
      return;
    }
    ev.Skip();
  }
};

// a plain window: it paints itself in OnPaint (a buffered DC)
class CEdMfcWindow : public CEdMfcHandlers<wxWindow> {
public:
  CEdMfcWindow(wxWindow *pwndParent, wxWindowID id = wxID_ANY, const wxPoint &pos = wxDefaultPosition,
               const wxSize &size = wxDefaultSize, long lStyle = wxWANTS_CHARS);
  virtual void OnPaint(wxDC &dc) {}
};

// a GL view: it draws in Render (the drawport locked), and the handlers get the
// drawable's pixels
class CEdMfcCanvas : public CEdMfcHandlers<CEdCanvas> {
public:
  CEdMfcCanvas(wxWindow *pwndParent, wxWindowID id = wxID_ANY, const wxPoint &pos = wxDefaultPosition,
               const wxSize &size = wxDefaultSize, long lStyle = wxWANTS_CHARS, const wxString &strName = "EdMfcCanvas");
  // the engine's viewport and drawport of the view, set before each OnPaint (NULL
  // until it has been on screen), as the old code kept them
  CViewPort *m_pViewPort = NULL;
  CDrawPort *m_pDrawPort = NULL;
  // draws a frame: by default it locks the drawport, calls Render and swaps; the old
  // code's OnPaint did that itself
  virtual void OnPaint(void);
  bool Redraw(void) override;
  // client points in the drawable's pixels, as the handlers get them
  void ClientToScreen(wxPoint *ppt) const { *ppt = wxWindow::ClientToScreen(*ppt/GetContentScaleFactor()); }
  void ScreenToClient(wxPoint *ppt) const { *ppt = wxWindow::ScreenToClient(*ppt)*GetContentScaleFactor(); }
  using CEdMfcHandlers::ClientToScreen;
  using CEdMfcHandlers::ScreenToClient;
protected:
  wxSize ClientPixels(void) const override { PIX w, h; GetPixelSize(w, h); return wxSize(w, h); }
  wxPoint ToPixels(const wxPoint &pt) const override { return pt*GetContentScaleFactor(); }
};

// A canvas that pops up over the editor on its own, as MFC's WS_POPUP tool windows
// did (a palette, a texture shown big, a custom combo): a click elsewhere or
// DestroyWindow closes it, and it deletes itself. Positions and sizes are the
// screen's DIPs.
class CEdPopupCanvas : public CEdMfcCanvas {
public:
  CEdPopupCanvas(wxWindow *pwndOwner);
  // shows it with its top left at ptScreen
  void Popup(wxPoint ptScreen, wxSize sz);
  void DestroyWindow(void);
  // the work area of the display pwnd is on (where a popup should stay)
  static wxRect ScreenArea(wxWindow *pwnd);
};

// A dialog's control as a class of its own (MFC: a CEdit, CComboBox, CButton or
// CListBox subclass): DDX_Control (or Attach) binds the control, and then its
// ED_REFLECT entries and these handlers get the control's events.
class CEdMfcCtrl : public CEdCtrl, public CEdCommandTarget {
public:
  virtual void OnKillFocus(wxWindow *pwndNew) {}
  virtual void OnSetFocus(wxWindow *pwndOld) {}
  // false lets the control have the key too
  virtual BOOL OnKeyDown(UINT nChar, UINT nRepCnt, UINT nFlags) { return FALSE; }
  virtual BOOL OnChar(UINT nChar, UINT nRepCnt, UINT nFlags) { return FALSE; }
  virtual void OnLButtonDown(UINT nFlags, wxPoint point) {}
  virtual void OnLButtonUp(UINT nFlags, wxPoint point) {}
  virtual void OnLButtonDblClk(UINT nFlags, wxPoint point) {}
  virtual void OnRButtonDown(UINT nFlags, wxPoint point) {}
  virtual void OnMouseMove(UINT nFlags, wxPoint point) {}
  // point on the screen; false gives the control its own menu
  virtual BOOL OnContextMenu(wxWindow *pwnd, wxPoint point) { return FALSE; }
  // a key down on the control first (MFC's PreTranslateMessage); true takes it
  virtual BOOL PreTranslateMessage(MSG *pMsg) { return FALSE; }
  void OnAttached(void) override;
  // the control's text, as the old GetWindowText did
  void GetWindowText(CTString &str) const { str = CEdCtrl::GetWindowText(); }
  using CEdCtrl::GetWindowText;
  void Invalidate(BOOL bErase = TRUE) { if (m_hWnd != NULL) m_hWnd->Refresh(false); }
  int GetDlgCtrlID(void) const { return m_hWnd != NULL ? m_hWnd->GetId() : 0; }
  wxWindow *GetParent(void) const { return m_hWnd != NULL ? m_hWnd->GetParent() : NULL; }
};

#endif  /* include-once check. */
