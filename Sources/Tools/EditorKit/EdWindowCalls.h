#ifndef SE_INCL_EDWINDOWCALLS_H
#define SE_INCL_EDWINDOWCALLS_H

#include "EditorKit.h"

// MFC's point, size and rectangle, which the old code computes layouts in
typedef wxPoint CPoint;
// MFC's rectangle (right and bottom exclusive) and size, with wx's beside them
struct CSize {
  LONG cx = 0, cy = 0;
  CSize(void) {}
  CSize(LONG x, LONG y) : cx(x), cy(y) {}
  CSize(const wxSize &sz) : cx(sz.x), cy(sz.y) {}
  operator wxSize(void) const { return wxSize(cx, cy); }
};
typedef CSize SIZE;
struct CRect {
  LONG left = 0, top = 0, right = 0, bottom = 0;
  CRect(void) {}
  CRect(LONG l, LONG t, LONG r, LONG b) : left(l), top(t), right(r), bottom(b) {}
  CRect(const wxPoint &pt, const wxSize &sz) : left(pt.x), top(pt.y), right(pt.x+sz.x), bottom(pt.y+sz.y) {}
  CRect(const wxRect &rc) : left(rc.x), top(rc.y), right(rc.x+rc.width), bottom(rc.y+rc.height) {}
  CRect(const RECT &rc) : left(rc.left), top(rc.top), right(rc.right), bottom(rc.bottom) {}
  operator RECT(void) const { RECT rc; rc.left = left; rc.top = top; rc.right = right; rc.bottom = bottom; return rc; }
  operator wxRect(void) const { return wxRect(left, top, right-left, bottom-top); }
  LONG Width(void) const { return right-left; }
  LONG Height(void) const { return bottom-top; }
  CSize Size(void) const { return CSize(Width(), Height()); }
  wxPoint TopLeft(void) const { return wxPoint(left, top); }
  wxPoint BottomRight(void) const { return wxPoint(right, bottom); }
  wxPoint CenterPoint(void) const { return wxPoint((left+right)/2, (top+bottom)/2); }
  BOOL PtInRect(const wxPoint &pt) const { return pt.x >= left && pt.x < right && pt.y >= top && pt.y < bottom; }
  BOOL IsRectEmpty(void) const { return right <= left || bottom <= top; }
  void OffsetRect(LONG dx, LONG dy) { left += dx; right += dx; top += dy; bottom += dy; }
  void InflateRect(LONG dx, LONG dy) { left -= dx; right += dx; top -= dy; bottom += dy; }
  void DeflateRect(LONG dx, LONG dy) { InflateRect(-dx, -dy); }
};

typedef wxWindow CWnd;

// The window calls the MFC code makes on itself (CWnd's), for the EditorKit classes
// that stand for MFC windows: ED_MFC_WINDOW_CALLS() in the class body. Coordinates
// are the window's own (DIPs on a canvas too; CEdMfcHandlers has its own client
// rectangle, in the drawable's pixels).
#define ED_MFC_WINDOW_CALLS() \
  BOOL IsWindowVisible(void) const { return this->IsShown(); } \
  void ShowWindow(int iShow) { this->Show(iShow != 0); } \
  BOOL IsWindowEnabled(void) const { return this->IsEnabled(); } \
  void EnableWindow(BOOL bEnable = TRUE) { this->Enable(bEnable != FALSE); } \
  void Invalidate(BOOL bErase = TRUE) { this->Refresh(false); } \
  void RedrawWindow(void) { this->Refresh(false); this->Update(); } \
  void MoveWindow(int x, int y, int w, int h, BOOL bRepaint = TRUE) { this->SetSize(x, y, w, h); } \
  void MoveWindow(const CRect &rc, BOOL bRepaint = TRUE) { this->SetSize(wxRect(rc)); } \
  void GetWindowRect(CRect *prc) const { *prc = CRect(this->GetScreenPosition(), this->GetSize()); } \
  wxPoint ScreenToClient(const wxPoint &pt) const { return this->wxWindow::ScreenToClient(pt); } \
  wxPoint ClientToScreen(const wxPoint &pt) const { return this->wxWindow::ClientToScreen(pt); } \
  void ScreenToClient(wxPoint *ppt) const { *ppt = this->wxWindow::ScreenToClient(*ppt); } \
  void ClientToScreen(wxPoint *ppt) const { *ppt = this->wxWindow::ClientToScreen(*ppt); } \
  void ScreenToClient(CRect *prc) const { const wxPoint pt = this->wxWindow::ScreenToClient(prc->TopLeft()); prc->OffsetRect(pt.x-prc->left, pt.y-prc->top); } \
  void ClientToScreen(CRect *prc) const { const wxPoint pt = this->wxWindow::ClientToScreen(prc->TopLeft()); prc->OffsetRect(pt.x-prc->left, pt.y-prc->top); } \
  void SetWindowText(const char *str) { this->SetLabel(wxString::FromUTF8(str)); } \
  void GetWindowText(CTString &str) const { str = (const char *)this->GetLabel().utf8_str(); } \
  int GetDlgCtrlID(void) const { return this->GetId(); }

// and their client rectangle (a canvas has its own, in the drawable's pixels)
#define ED_MFC_CLIENT_RECT() \
  void GetClientRect(CRect *prc) const { *prc = CRect(wxPoint(0, 0), this->GetClientSize()); }

#endif  /* include-once check. */
