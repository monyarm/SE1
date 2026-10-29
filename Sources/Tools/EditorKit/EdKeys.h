#ifndef SE_INCL_EDKEYS_H
#define SE_INCL_EDKEYS_H

#include "EditorKit.h"

// Windows virtual-key codes, for the old code that tests keys by them (letters and
// digits are their ASCII codes)
#ifndef VK_LBUTTON
  #define VK_LBUTTON  0x01
  #define VK_RBUTTON  0x02
  #define VK_MBUTTON  0x04
  #define VK_BACK     0x08
  #define VK_TAB      0x09
  #define VK_RETURN   0x0D
  #define VK_SHIFT    0x10
  #define VK_CONTROL  0x11
  #define VK_MENU     0x12
  #define VK_PAUSE    0x13
  #define VK_CAPITAL  0x14
  #define VK_ESCAPE   0x1B
  #define VK_SPACE    0x20
  #define VK_PRIOR    0x21
  #define VK_NEXT     0x22
  #define VK_END      0x23
  #define VK_HOME     0x24
  #define VK_LEFT     0x25
  #define VK_UP       0x26
  #define VK_RIGHT    0x27
  #define VK_DOWN     0x28
  #define VK_INSERT   0x2D
  #define VK_DELETE   0x2E
  #define VK_NUMPAD0  0x60
  #define VK_MULTIPLY 0x6A
  #define VK_ADD      0x6B
  #define VK_SUBTRACT 0x6D
  #define VK_DECIMAL  0x6E
  #define VK_DIVIDE   0x6F
  #define VK_F1       0x70
  #define VK_F2       0x71
  #define VK_F3       0x72
  #define VK_F4       0x73
  #define VK_F5       0x74
  #define VK_F6       0x75
  #define VK_F7       0x76
  #define VK_F8       0x77
  #define VK_F9       0x78
  #define VK_F10      0x79
  #define VK_F11      0x7A
  #define VK_F12      0x7B
#endif

// GetKeyState: 0xFF80 while the key or mouse button is down (as on Windows)
SWORD EdGetKeyState(int iVirtKey);
// the virtual-key code of a wx key event (0 when it has none)
int EdVirtualKey(const wxKeyEvent &ev);

// the window messages the old PreTranslateMessage code tested, from wx events
#ifndef WM_KEYDOWN
  #define WM_KEYDOWN     0x0100
  #define WM_KEYUP       0x0101
  #define WM_SYSKEYDOWN  0x0104
  #define WM_SYSKEYUP    0x0105
  #define WM_MOUSEMOVE   0x0200
  #define WM_LBUTTONDOWN 0x0201
  #define WM_LBUTTONUP   0x0202
  #define WM_RBUTTONDOWN 0x0204
  #define WM_RBUTTONUP   0x0205
#endif
struct EdMsg {
  UINT message = 0;
  size_t wParam = 0;  // the virtual key of a key message
};
// the message a key or mouse event was (0 for the others)
EdMsg EdMessageOf(const wxEvent &ev);

#endif  /* include-once check. */
