/* Copyright (c) 2002-2012 Croteam Ltd. 
This program is free software; you can redistribute it and/or modify
it under the terms of version 2 of the GNU General Public License as published by
the Free Software Foundation


This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License along
with this program; if not, write to the Free Software Foundation, Inc.,
51 Franklin Street, Fifth Floor, Boston, MA 02110-1301 USA. */

#ifndef SE_INCL_EDCOLOREDBUTTON_H
#define SE_INCL_EDCOLOREDBUTTON_H

#include "EdOwnerDraw.h"
#include "EdCommands.h"
#include "EdDialog.h"

// A colour of a dialog: its hue, saturation, value, alpha and red, green, blue
// fields, each changed by dragging it sideways; a click on the colour itself opens
// the colour picker; the context menu copies, pastes and sets the alpha by number.
// OnColorChange runs after each change the user makes.
class CEdColoredButton : public CEdOwnerDrawButton, public CEdCommandTarget
{
public:
  enum PickerType {
    PT_CUSTOM = 0,
    PT_MFC,
  };
	CEdColoredButton();
  COLOR m_colColor;
  COLOR m_colLastColor;
  UBYTE m_ubComponents[2][4];
  BOOL m_bMixedColor;
  enum PickerType m_ptPickerType;
  wxWindow *m_pwndParentDialog;
  wxRect m_rectButton;
  PIX m_dx;
  PIX m_dy;
  INDEX m_iColorIndex;
  INDEX m_iComponentIndex;
  wxPoint m_ptLast;
  BOOL m_bDragging = FALSE;

  void SetColor(COLOR clrNew);
  inline void SetDialogPtr(wxWindow *pwndParentDialog){ m_pwndParentDialog = pwndParentDialog;};
  inline void SetMixedColor(void){ m_bMixedColor = TRUE; Refresh( false);};
  inline void SetPickerType( enum PickerType ptPickerType) { m_ptPickerType = ptPickerType;};
  inline COLOR GetColor(void) { return m_colColor;};
  inline BOOL IsColorValid(void) { return !m_bMixedColor;};
  void SetOverButtonInfo( wxPoint point);
  void ColorToComponents(void);
  void EnableWindow( BOOL bEnable = TRUE) { Enable( bEnable != FALSE); }

  void DrawItem(wxDC &dc, const wxRect &rc) override;
	void OnClicked() override;
	void OnMouseMove(UINT nFlags, wxPoint point) override;
	void OnLButtonDown(UINT nFlags, wxPoint point) override;
	void OnLButtonUp(UINT nFlags, wxPoint point) override;
	void OnLButtonDblClk(UINT nFlags, wxPoint point) override;
	void OnContextMenu(wxPoint point) override;
  // after the user changed the colour (picker, drag, paste, alpha)
  virtual void OnColorChange(void) {}
	void OnCopyColor();
	void OnPasteColor();
	void OnNumericAlpha();
	ED_DECLARE_COMMANDS()
};


// the colour dialog with the engine's palette as its custom colours; the colour is a
// Windows COLORREF (0x00BBGGRR)
BOOL EdChooseColor(COLORREF &clrNewColor, wxWindow &wndOwner);

// the alpha of a colour as a number (the colour button's Numeric alpha)
class CEdDlgNumericAlpha : public CEdDialog {
public:
  CEdDlgNumericAlpha(int iAlpha = 0, wxWindow *pParent = NULL);
  int m_iAlpha;
protected:
  void DoDataExchange(CDataExchange *pDX) override;
};

#endif  /* include-once check. */
