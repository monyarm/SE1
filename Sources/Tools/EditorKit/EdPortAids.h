#ifndef SE_INCL_EDPORTAIDS_H
#define SE_INCL_EDPORTAIDS_H

// What an editor ported from MFC includes in its StdH.h: EditorKit, and the MFC
// names its old code still uses, mapped onto EditorKit and the engine. New code
// uses the EditorKit names directly.
#include "EdApp.h"
#include "EdCanvas.h"
#include "EdCommands.h"
#include "EdDialog.h"
#include "EdDocument.h"
#include "EdToolBar.h"
#include "EdKeys.h"
#include "EdOwnerDraw.h"
#include "EdCtrl.h"
#include "EdPrefs.h"
#include "EngineGui.h"
#include <wx/aui/aui.h>
#include <wx/aui/auibook.h>
#include <wx/aui/auibar.h>
#include <wx/xrc/xmlres.h>
#include <cctype>
#include <wx/imaglist.h>

// the MFC strings the old code converts through are engine strings now
typedef CTString CString;
#define CStringA CTString
typedef wxPoint CPoint;
typedef wxWindow CWnd;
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

// a dialog's control members (DDX_Control binds them)
typedef CEdCtrl CButton;
typedef CEdCtrl CComboBox;
typedef CEdCtrl CEdit;
typedef CEdCtrl CListBox;
typedef CEdCtrl CStatic;
typedef CEdCtrl CSliderCtrl;
typedef CEdCtrl CSpinButtonCtrl;
typedef CEdCtrl CProgressCtrl;
typedef EdMsg MSG;
// what MFC's message handlers took: a notification (bodies read what they need from
// the wx event instead), the scroll bar of a scroll message
struct NMHDR { UINT code = 0; };
typedef LONG LRESULT;
typedef wxWindow CScrollBar;
typedef wxImageList CImageList;
typedef const char *LPCTSTR;
#define ASSERT_VALID(p) ASSERT((p) != NULL)
#ifndef SW_HIDE
  #define SW_HIDE 0
  #define SW_SHOW 5
  #define SW_SHOWNORMAL 1
#endif
inline bool IsWindow(const void *hwnd) { return hwnd != NULL; }
#define _T(x) x
#define CB_ERR (-1)
#define LB_ERR (-1)
#define DDV_MaxChars(pDX, str, n) ((void)0)
#define GetKeyState EdGetKeyState
#define AfxMessageBox(str, flags) EdMessageBoxA((const char *)(str), NULL, (flags))
#ifndef _WIN32
inline char *_strlwr(char *str) { for (char *pch = str; *pch != 0; pch++) *pch = (char)tolower((unsigned char)*pch); return str; }
typedef size_t DWORD_PTR;
typedef ptrdiff_t INT_PTR;
typedef size_t UINT_PTR;
#endif

#endif  /* include-once check. */
