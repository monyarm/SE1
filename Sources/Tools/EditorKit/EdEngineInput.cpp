#include "EditorKit.h"
#include "EdEngineInput.h"
#include <Engine/Base/Input.h>
#include <SDL.h>

SLONG EdSdlKey(const wxKeyEvent &ev)
{
  static const struct { int iWx; SLONG slSdl; } _aKeys[] = {
    {WXK_BACK, SDLK_BACKSPACE}, {WXK_TAB, SDLK_TAB}, {WXK_RETURN, SDLK_RETURN},
    {WXK_ESCAPE, SDLK_ESCAPE}, {WXK_SPACE, SDLK_SPACE}, {WXK_DELETE, SDLK_DELETE},
    {WXK_INSERT, SDLK_INSERT}, {WXK_HOME, SDLK_HOME}, {WXK_END, SDLK_END},
    {WXK_PAGEUP, SDLK_PAGEUP}, {WXK_PAGEDOWN, SDLK_PAGEDOWN}, {WXK_LEFT, SDLK_LEFT},
    {WXK_RIGHT, SDLK_RIGHT}, {WXK_UP, SDLK_UP}, {WXK_DOWN, SDLK_DOWN},
    {WXK_SHIFT, SDLK_LSHIFT}, {WXK_CONTROL, SDLK_LCTRL}, {WXK_RAW_CONTROL, SDLK_LCTRL},
    {WXK_ALT, SDLK_LALT}, {WXK_CAPITAL, SDLK_CAPSLOCK}, {WXK_PAUSE, SDLK_PAUSE},
    {WXK_F1, SDLK_F1}, {WXK_F2, SDLK_F2}, {WXK_F3, SDLK_F3}, {WXK_F4, SDLK_F4},
    {WXK_F5, SDLK_F5}, {WXK_F6, SDLK_F6}, {WXK_F7, SDLK_F7}, {WXK_F8, SDLK_F8},
    {WXK_F9, SDLK_F9}, {WXK_F10, SDLK_F10}, {WXK_F11, SDLK_F11}, {WXK_F12, SDLK_F12},
    {WXK_NUMPAD0, SDLK_KP_0}, {WXK_NUMPAD1, SDLK_KP_1}, {WXK_NUMPAD2, SDLK_KP_2},
    {WXK_NUMPAD3, SDLK_KP_3}, {WXK_NUMPAD4, SDLK_KP_4}, {WXK_NUMPAD5, SDLK_KP_5},
    {WXK_NUMPAD6, SDLK_KP_6}, {WXK_NUMPAD7, SDLK_KP_7}, {WXK_NUMPAD8, SDLK_KP_8},
    {WXK_NUMPAD9, SDLK_KP_9}, {WXK_NUMPAD_ADD, SDLK_KP_PLUS}, {WXK_NUMPAD_SUBTRACT, SDLK_KP_MINUS},
    {WXK_NUMPAD_MULTIPLY, SDLK_KP_MULTIPLY}, {WXK_NUMPAD_DIVIDE, SDLK_KP_DIVIDE},
    {WXK_NUMPAD_DECIMAL, SDLK_KP_PERIOD}, {WXK_NUMPAD_ENTER, SDLK_KP_ENTER},
  };
  const int iKey = ev.GetKeyCode();
  for (const auto &k : _aKeys) {
    if (k.iWx == iKey) return k.slSdl;
  }
  // the printable ones are their (lower case) characters
  if (iKey >= 'A' && iKey <= 'Z') return iKey - 'A' + 'a';
  if (iKey > ' ' && iKey < 0x7F) return iKey;
  return 0;
}

// the editor's events, from inside the game's message loop
static void EdPumpEvents(void)
{
  if (wxTheApp != NULL) wxTheApp->Yield(true);
}

CEdEngineInput::CEdEngineInput(wxWindow *pwnd, CViewPort *pvp, BOOL bGameMessages)
  : eei_pwnd(pwnd), eei_bGameMessages(bGameMessages)
{
  // the keys are the engine's, not shortcuts
  eei_pwndFrame = wxGetTopLevelParent(pwnd);
  if (pwnd->GetAcceleratorTable() != NULL) eei_atWindow = *pwnd->GetAcceleratorTable();
  if (eei_pwndFrame != NULL && eei_pwndFrame->GetAcceleratorTable() != NULL) eei_atFrame = *eei_pwndFrame->GetAcceleratorTable();
  pwnd->SetAcceleratorTable(wxNullAcceleratorTable);
  if (eei_pwndFrame != NULL) eei_pwndFrame->SetAcceleratorTable(wxNullAcceleratorTable);
  if (bGameMessages) {
    pwnd->Bind(wxEVT_CHAR, &CEdEngineInput::OnChar, this);
    _pInput->SetHostEventPump(EdPumpEvents);
  }
  eei_ptCentre = wxPoint(pwnd->GetClientSize().x/2, pwnd->GetClientSize().y/2);
  pwnd->Bind(wxEVT_KEY_DOWN, &CEdEngineInput::OnKey, this);
  pwnd->Bind(wxEVT_KEY_UP, &CEdEngineInput::OnKey, this);
  pwnd->Bind(wxEVT_MOTION, &CEdEngineInput::OnMouse, this);
  pwnd->Bind(wxEVT_LEFT_DOWN, &CEdEngineInput::OnMouse, this);
  pwnd->Bind(wxEVT_LEFT_UP, &CEdEngineInput::OnMouse, this);
  pwnd->Bind(wxEVT_RIGHT_DOWN, &CEdEngineInput::OnMouse, this);
  pwnd->Bind(wxEVT_RIGHT_UP, &CEdEngineInput::OnMouse, this);
  pwnd->Bind(wxEVT_MIDDLE_DOWN, &CEdEngineInput::OnMouse, this);
  pwnd->Bind(wxEVT_MIDDLE_UP, &CEdEngineInput::OnMouse, this);
  pwnd->Bind(wxEVT_MOUSEWHEEL, &CEdEngineInput::OnMouse, this);
  pwnd->Bind(wxEVT_KILL_FOCUS, &CEdEngineInput::OnLost, this);
  pwnd->Bind(wxEVT_MOUSE_CAPTURE_LOST, &CEdEngineInput::OnLost, this);
  pwnd->SetFocus();
  pwnd->SetCursor(wxCursor(wxCURSOR_BLANK));
  if (!pwnd->HasCapture()) pwnd->CaptureMouse();
  pwnd->WarpPointer(eei_ptCentre.x, eei_ptCentre.y);
  _pInput->SetHostInput(TRUE);
  _pInput->EnableInput(pvp);
}

CEdEngineInput::~CEdEngineInput(void)
{
  _pInput->DisableInput();
  _pInput->SetHostInput(FALSE);
  if (eei_bGameMessages) {
    _pInput->SetHostEventPump(NULL);
    eei_pwnd->Unbind(wxEVT_CHAR, &CEdEngineInput::OnChar, this);
  }
  eei_pwnd->Unbind(wxEVT_KEY_DOWN, &CEdEngineInput::OnKey, this);
  eei_pwnd->Unbind(wxEVT_KEY_UP, &CEdEngineInput::OnKey, this);
  eei_pwnd->Unbind(wxEVT_MOTION, &CEdEngineInput::OnMouse, this);
  eei_pwnd->Unbind(wxEVT_LEFT_DOWN, &CEdEngineInput::OnMouse, this);
  eei_pwnd->Unbind(wxEVT_LEFT_UP, &CEdEngineInput::OnMouse, this);
  eei_pwnd->Unbind(wxEVT_RIGHT_DOWN, &CEdEngineInput::OnMouse, this);
  eei_pwnd->Unbind(wxEVT_RIGHT_UP, &CEdEngineInput::OnMouse, this);
  eei_pwnd->Unbind(wxEVT_MIDDLE_DOWN, &CEdEngineInput::OnMouse, this);
  eei_pwnd->Unbind(wxEVT_MIDDLE_UP, &CEdEngineInput::OnMouse, this);
  eei_pwnd->Unbind(wxEVT_MOUSEWHEEL, &CEdEngineInput::OnMouse, this);
  eei_pwnd->Unbind(wxEVT_KILL_FOCUS, &CEdEngineInput::OnLost, this);
  eei_pwnd->Unbind(wxEVT_MOUSE_CAPTURE_LOST, &CEdEngineInput::OnLost, this);
  if (eei_pwnd->HasCapture()) eei_pwnd->ReleaseMouse();
  eei_pwnd->SetAcceleratorTable(eei_atWindow);
  if (eei_pwndFrame != NULL) eei_pwndFrame->SetAcceleratorTable(eei_atFrame);
  eei_pwnd->SetCursor(wxNullCursor);
}

void CEdEngineInput::OnKey(wxKeyEvent &ev)
{
  const SLONG slKey = EdSdlKey(ev);
  const BOOL bDown = ev.GetEventType() == wxEVT_KEY_DOWN;
  if (slKey != 0) _pInput->HostKey(slKey, bDown);
  if (slKey != 0 && eei_bGameMessages) _pInput->HostKeyMessage(slKey, bDown, ev.AltDown());
  // the owner's handlers still see the key (Esc ends fly mode)
  ev.Skip();
}

void CEdEngineInput::OnMouse(wxMouseEvent &ev)
{
  const wxEventType et = ev.GetEventType();
  if (et == wxEVT_MOTION) {
    const wxPoint ptDelta = ev.GetPosition() - eei_ptCentre;
    if (ptDelta != wxPoint(0, 0)) {
      _pInput->HostMouseMotion(ptDelta.x, ptDelta.y);
      eei_pwnd->WarpPointer(eei_ptCentre.x, eei_ptCentre.y);
    }
  } else if (et == wxEVT_MOUSEWHEEL) {
    _pInput->HostMouseWheel(ev.GetWheelRotation() > 0 ? 1 : -1);
    ev.Skip();
  } else if (et == wxEVT_LEFT_DOWN || et == wxEVT_LEFT_UP) {
    _pInput->HostMouseButton(SDL_BUTTON_LEFT, et == wxEVT_LEFT_DOWN);
  } else if (et == wxEVT_RIGHT_DOWN || et == wxEVT_RIGHT_UP) {
    _pInput->HostMouseButton(SDL_BUTTON_RIGHT, et == wxEVT_RIGHT_DOWN);
  } else if (et == wxEVT_MIDDLE_DOWN || et == wxEVT_MIDDLE_UP) {
    _pInput->HostMouseButton(SDL_BUTTON_MIDDLE, et == wxEVT_MIDDLE_DOWN);
  }
  // the engine has the mouse: the owner's own handlers don't run meanwhile (but
  // for the wheel)
}

void CEdEngineInput::PostEscape(void)
{
  _pInput->HostKeyMessage(SDLK_ESCAPE, TRUE, FALSE);
}

void CEdEngineInput::OnChar(wxKeyEvent &ev)
{
  const wxChar ch = ev.GetUnicodeKey();
  if (ch != WXK_NONE && ch >= ' ') _pInput->HostCharMessage((UWORD)ch);
  ev.Skip();
}

void CEdEngineInput::OnLost(wxEvent &ev)
{
  // the game stops as if Esc was pressed
  if (!eei_bLost && eei_bGameMessages) _pInput->HostKeyMessage(SDLK_ESCAPE, TRUE, FALSE);
  eei_bLost = TRUE;
  ev.Skip();
}
