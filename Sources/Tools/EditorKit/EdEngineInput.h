#ifndef SE_INCL_EDENGINEINPUT_H
#define SE_INCL_EDENGINEINPUT_H

#include "EditorKit.h"

// the SDL keycode of a wx key event (the engine's key table is by SDL keycode); 0
// for keys it doesn't have
SLONG EdSdlKey(const wxKeyEvent &ev);

// Feeds a window's keys and mouse to the engine's input (CInput's host mode) while
// it lives, for the code that reads _pInput (WorldEditor's fly mode, test play):
// the pointer is hidden and kept at the window's centre, and its moves are relative,
// as the game's own input grab has them. The owner's handlers still get the keys
// and the wheel. The engine's input is enabled on pvp.
class CEdEngineInput {
public:
  // bGameMessages: the keys and characters also go to the game's message loop (test
  // play), which pumps the editor's events while it runs (EdPumpEvents)
  CEdEngineInput(wxWindow *pwnd, CViewPort *pvp, BOOL bGameMessages = FALSE);
  ~CEdEngineInput(void);
  // posts Esc to the game's message loop (a self-test ends test play with it)
  void PostEscape(void);
  // the window lost the focus or the capture: the owner should stop
  BOOL IsLost(void) const { return eei_bLost; }
private:
  wxWindow *eei_pwnd;
  BOOL eei_bLost = FALSE;
  BOOL eei_bGameMessages = FALSE;
  // the shortcuts of the window and its frame, off while the engine has the keys
  wxWindow *eei_pwndFrame;
  wxAcceleratorTable eei_atWindow, eei_atFrame;
  void OnChar(wxKeyEvent &ev);
  wxPoint eei_ptCentre;
  void OnKey(wxKeyEvent &ev);
  void OnMouse(wxMouseEvent &ev);
  void OnLost(wxEvent &ev);
};

#endif  /* include-once check. */
