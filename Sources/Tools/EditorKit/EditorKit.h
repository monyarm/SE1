#ifndef SE_INCL_EDITORKIT_H
#define SE_INCL_EDITORKIT_H

// EditorKit: what every wxWidgets editor shares. wx comes first, then the engine
// (whose Windows-style names, BOOL, HWND and so on, would otherwise clash), and wx's
// GL canvas before it too, so the engine's GL types defer to the system's.
#ifdef _WIN32
  #include "EdWindows.h"
#endif
#include <wx/wx.h>
#include <wx/glcanvas.h>
#ifdef _WIN32
  // (Windows' GL/gl.h stops at OpenGL 1.1)
  #include <GL/glext.h>
#endif
#include <wx/xrc/xmlres.h>
#if !wxCHECK_VERSION(3, 3, 0)
// wxWidgets 3.2 (the distros' stable series) scales a point up by a double but not
// down; this is 3.3's
inline wxPoint operator/(const wxPoint &p, double f)
{
  return wxPoint(wxRound(p.x/f), wxRound(p.y/f));
}
#endif
#include <Engine/Engine.h>
#include <string>
#include <vector>

// Engine strings are 8-bit: UTF-8 when valid, else Latin-1 (old data).
wxString EdWx(const char *str);
inline wxString EdWx(const CTString &str) { return EdWx((const char *)str); }
CTString EdCT(const wxString &str);

// a message box over the active editor window (never shown in --self-test, which
// prints it instead)
int EdMessageBox(const wxString &strMessage, long lStyle = wxOK|wxICON_INFORMATION);
// MessageBoxA's flags and answers, for the old call sites
#ifndef MB_OK
  #define MB_OK              0x00000000L
  #define MB_OKCANCEL        0x00000001L
  #define MB_YESNOCANCEL     0x00000003L
  #define MB_YESNO           0x00000004L
  #define MB_ICONHAND        0x00000010L
  #define MB_ICONERROR       MB_ICONHAND
  #define MB_ICONQUESTION    0x00000020L
  #define MB_ICONEXCLAMATION 0x00000030L
  #define MB_ICONWARNING     MB_ICONEXCLAMATION
  #define MB_ICONINFORMATION 0x00000040L
  #define MB_DEFBUTTON1      0x00000000L
  #define MB_DEFBUTTON2      0x00000100L
  #define MB_SYSTEMMODAL     0x00001000L
  #define MB_TASKMODAL       0x00002000L
  #define MB_TOPMOST         0x00040000L
  #define MB_SETFOREGROUND   0x00010000L
#endif
// a message box with MessageBoxA's flags; returns IDOK, IDCANCEL, IDYES or IDNO
int EdMessageBoxA(const char *strMessage, const char *strTitle, unsigned long ulFlags);
// whether a key is held down now (the old GetKeyState(VK_...)&0x8000)
inline bool EdKeyDown(wxKeyCode key) { return wxGetKeyState(key); }

// Loads XRC dialog NAME into dlg (an XRC <size> is its client size).
bool EdLoadDialog(wxDialog *dlg, wxWindow *pwndParent, const char *strName);
// the control NAME of a loaded window, of type T (asserts that it is there)
#define EDCTRL(wnd, name, T) XRCCTRL(*(wnd), name, T)
// the same, or NULL when the window has no such control
#define EDCTRL_OPT(wnd, name, T) wxDynamicCast((wnd)->FindWindow(XRCID(name)), T)

#endif  /* include-once check. */
