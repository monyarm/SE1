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
#include "EdWindowCalls.h"
#include "EdPrefs.h"
#include "EngineGui.h"
#include <wx/aui/aui.h>
#include <wx/aui/auibook.h>
#include <wx/aui/auibar.h>
#include <wx/xrc/xmlres.h>
#include <cctype>
#include <wx/imaglist.h>
#include <wx/utils.h>

// the MFC strings the old code converts through are engine strings now
typedef CTString CString;
#define CStringA CTString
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
typedef void *POSITION;
// the scroll bar of a scroll message, as MFC's handlers took it (a notification,
// NMHDR, is in EdCommands.h)
typedef wxWindow CScrollBar;
#ifndef SB_VERT
  #define SB_HORZ 0
  #define SB_VERT 1
  #define SB_LINEUP 0
  #define SB_LINEDOWN 1
  #define SB_PAGEUP 2
  #define SB_PAGEDOWN 3
  #define SB_THUMBPOSITION 4
  #define SB_THUMBTRACK 5
  #define SB_ENDSCROLL 8
#endif
typedef wxImageList CImageList;
typedef const char *LPCTSTR;
#ifndef _WIN32
typedef size_t ULONG_PTR;  // (windows.h has its own)
#endif
#define ASSERT_VALID(p) ASSERT((p) != NULL)
// the mouse on the screen, as the old code read and moved it (moving it is not
// possible everywhere: Wayland doesn't let a program warp the pointer)
inline BOOL GetCursorPos(wxPoint *ppt) { *ppt = wxGetMousePosition(); return TRUE; }
inline BOOL GetCursorPos(POINT *ppt) { const wxPoint pt = wxGetMousePosition(); ppt->x = pt.x; ppt->y = pt.y; return TRUE; }
BOOL SetCursorPos(int x, int y);
inline wxWindow *WindowFromPoint(const wxPoint &pt) { return wxFindWindowAtPoint(pt); }
typedef wxBusyCursor CWaitCursor;
// a registered window message: the old editors' inter-process messages, unused
inline UINT EdRegisterWindowMessage(const char *str) { return 0; }
#ifndef WM_USER
  #define WM_USER 0x0400
#endif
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
