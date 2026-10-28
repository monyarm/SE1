#include "EdKeys.h"

static wxKeyCode WxKey(int iVirtKey)
{
  if ((iVirtKey >= '0' && iVirtKey <= '9') || (iVirtKey >= 'A' && iVirtKey <= 'Z')) return (wxKeyCode)iVirtKey;
  if (iVirtKey >= VK_F1 && iVirtKey < VK_F1 + 24) return (wxKeyCode)(WXK_F1 + (iVirtKey - VK_F1));
  if (iVirtKey >= VK_NUMPAD0 && iVirtKey <= VK_NUMPAD0 + 9) return (wxKeyCode)(WXK_NUMPAD0 + (iVirtKey - VK_NUMPAD0));
  switch (iVirtKey) {
  case VK_BACK: return WXK_BACK;
  case VK_TAB: return WXK_TAB;
  case VK_RETURN: return WXK_RETURN;
  case VK_SHIFT: return WXK_SHIFT;
  case VK_CONTROL: return WXK_CONTROL;
  case VK_MENU: return WXK_ALT;
  case VK_PAUSE: return WXK_PAUSE;
  case VK_CAPITAL: return WXK_CAPITAL;
  case VK_ESCAPE: return WXK_ESCAPE;
  case VK_SPACE: return WXK_SPACE;
  case VK_PRIOR: return WXK_PAGEUP;
  case VK_NEXT: return WXK_PAGEDOWN;
  case VK_END: return WXK_END;
  case VK_HOME: return WXK_HOME;
  case VK_LEFT: return WXK_LEFT;
  case VK_UP: return WXK_UP;
  case VK_RIGHT: return WXK_RIGHT;
  case VK_DOWN: return WXK_DOWN;
  case VK_INSERT: return WXK_INSERT;
  case VK_DELETE: return WXK_DELETE;
  case VK_MULTIPLY: return WXK_NUMPAD_MULTIPLY;
  case VK_ADD: return WXK_NUMPAD_ADD;
  case VK_SUBTRACT: return WXK_NUMPAD_SUBTRACT;
  case VK_DECIMAL: return WXK_NUMPAD_DECIMAL;
  case VK_DIVIDE: return WXK_NUMPAD_DIVIDE;
  }
  return WXK_NONE;
}

SWORD EdGetKeyState(int iVirtKey)
{
  bool bDown = false;
  if (iVirtKey == VK_LBUTTON || iVirtKey == VK_RBUTTON || iVirtKey == VK_MBUTTON) {
    const wxMouseState ms = wxGetMouseState();
    bDown = iVirtKey == VK_LBUTTON ? ms.LeftIsDown() : iVirtKey == VK_RBUTTON ? ms.RightIsDown() : ms.MiddleIsDown();
  } else if (iVirtKey == VK_SHIFT || iVirtKey == VK_CONTROL || iVirtKey == VK_MENU) {
    // the modifiers as the mouse state has them (wxGetKeyState can't see them on every platform)
    const wxMouseState ms = wxGetMouseState();
    bDown = iVirtKey == VK_SHIFT ? ms.ShiftDown() : iVirtKey == VK_CONTROL ? ms.ControlDown() : ms.AltDown();
  } else {
    const wxKeyCode key = WxKey(iVirtKey);
    bDown = key != WXK_NONE && wxGetKeyState(key);
  }
  // as Windows has it: high bit and bit 7 (some old code tests &128)
  return bDown ? (SWORD)0xFF80 : 0;
}

int EdVirtualKey(const wxKeyEvent &ev)
{
  const int iKey = ev.GetKeyCode();
  if (iKey >= 'a' && iKey <= 'z') return iKey - 'a' + 'A';
  if ((iKey >= '0' && iKey <= '9') || (iKey >= 'A' && iKey <= 'Z')) return iKey;
  for (int iVirtKey = 1; iVirtKey < 0x100; iVirtKey++) {
    if (WxKey(iVirtKey) == iKey && WxKey(iVirtKey) != WXK_NONE && !(iVirtKey >= '0' && iVirtKey <= 'Z')) return iVirtKey;
  }
  return iKey < 0x80 ? iKey : 0;
}

EdMsg EdMessageOf(const wxEvent &ev)
{
  EdMsg msg;
  const wxEventType et = ev.GetEventType();
  if (et == wxEVT_KEY_DOWN || et == wxEVT_KEY_UP) {
    const wxKeyEvent &kev = static_cast<const wxKeyEvent &>(ev);
    msg.message = et == wxEVT_KEY_DOWN ? (kev.AltDown() ? WM_SYSKEYDOWN : WM_KEYDOWN) : (kev.AltDown() ? WM_SYSKEYUP : WM_KEYUP);
    msg.wParam = EdVirtualKey(kev);
  } else if (et == wxEVT_LEFT_DOWN) msg.message = WM_LBUTTONDOWN;
  else if (et == wxEVT_LEFT_UP) msg.message = WM_LBUTTONUP;
  else if (et == wxEVT_RIGHT_DOWN) msg.message = WM_RBUTTONDOWN;
  else if (et == wxEVT_RIGHT_UP) msg.message = WM_RBUTTONUP;
  else if (et == wxEVT_MOTION) msg.message = WM_MOUSEMOVE;
  return msg;
}
