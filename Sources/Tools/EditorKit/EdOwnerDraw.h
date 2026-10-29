#ifndef SE_INCL_EDOWNERDRAW_H
#define SE_INCL_EDOWNERDRAW_H

#include "EditorKit.h"
#include "EdWindowCalls.h"

// An owner-drawn button (MFC's BS_OWNERDRAW): it paints itself in DrawItem and gets
// the mouse as the old handlers did. It is a member of its dialog and takes the place
// of the dialog's XRC placeholder of its name (DDX_Control attaches it).
// a wx colour as a Windows COLORREF (0x00BBGGRR)
inline COLORREF EdColorRef(const wxColour &col) { return (COLORREF)(col.Red() | (col.Green()<<8) | (col.Blue()<<16)); }

class CEdOwnerDrawButton : public wxControl {
public:
  CEdOwnerDrawButton(void) {}
  // in place of the placeholder strName of pwndDialog; true when done (or already)
  bool Attach(wxWindow *pwndDialog, const char *strName);
  // or made in code, as a child of pwndParent
  bool CreateButton(wxWindow *pwndParent, wxWindowID id = wxID_ANY, const wxSize &size = wxDefaultSize,
                    const char *strName = "button");
  bool IsAttached(void) const { return m_hWnd != NULL; }
  // the button once attached (as the old code tested its window handle)
  wxWindow *m_hWnd = NULL;

  // paints the button in rc (its client area)
  virtual void DrawItem(wxDC &dc, const wxRect &rc) = 0;
  // the old handlers; point is in client pixels
  virtual void OnLButtonDown(UINT nFlags, wxPoint point) {}
  virtual void OnLButtonUp(UINT nFlags, wxPoint point) {}
  virtual void OnLButtonDblClk(UINT nFlags, wxPoint point) {}
  virtual void OnRButtonDown(UINT nFlags, wxPoint point) {}
  virtual void OnMouseMove(UINT nFlags, wxPoint point) {}
  virtual void OnContextMenu(wxPoint point) {}
  // a click: a left press and release on it (sends wxEVT_BUTTON to the dialog too)
  virtual void OnClicked(void) {}
  // the button's place in a numbered set (IDC_..._BUTTON1 is 0), from its name
  INDEX GetButtonIndex(void) const { return eodb_iIndex; }

  ED_MFC_WINDOW_CALLS()
  ED_MFC_CLIENT_RECT()

  // drawing as the MFC code did: a solid rectangle (a Windows COLORREF, 0x00BBGGRR),
  // a raised, sunken or bump edge
  enum EdEdge { EE_RAISED, EE_SUNKEN, EE_BUMP };
  static void FillSolidRect(wxDC &dc, const wxRect &rc, COLORREF clr);
  static void DrawEdge(wxDC &dc, const wxRect &rc, EdEdge ee);

protected:
  wxSize DoGetBestSize(void) const override { return FromDIP(wxSize(16, 16)); }
private:
  INDEX eodb_iIndex = -1;
  bool eodb_bPressed = false;
  void OnPaint(wxPaintEvent &ev);
  void OnMouse(wxMouseEvent &ev);
};

#endif  /* include-once check. */
