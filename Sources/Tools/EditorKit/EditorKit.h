#ifndef SE_INCL_EDITORKIT_H
#define SE_INCL_EDITORKIT_H

// EditorKit: what every wxWidgets editor shares. wx comes first, then the engine
// (whose Windows-style names, BOOL, HWND and so on, would otherwise clash), and wx's
// GL canvas before it too, so the engine's GL types defer to the system's.
#include <wx/wx.h>
#include <wx/glcanvas.h>
#include <wx/xrc/xmlres.h>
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
// whether a key is held down now (the old GetKeyState(VK_...)&0x8000)
inline bool EdKeyDown(wxKeyCode key) { return wxGetKeyState(key); }

// Loads XRC dialog NAME into dlg (an XRC <size> is its client size).
bool EdLoadDialog(wxDialog *dlg, wxWindow *pwndParent, const char *strName);
// the control NAME of a loaded window, of type T (asserts that it is there)
#define EDCTRL(wnd, name, T) XRCCTRL(*(wnd), name, T)
// the same, or NULL when the window has no such control
#define EDCTRL_OPT(wnd, name, T) wxDynamicCast((wnd)->FindWindow(XRCID(name)), T)

#endif  /* include-once check. */
