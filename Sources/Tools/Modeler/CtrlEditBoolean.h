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

#ifndef CTRLEDITBOOLEAN_H
#define CTRLEDITBOOLEAN_H 1

// A three-state check box of the info pages that works as a two-state one (the third
// state shows a mixed selection); a click marks the document changed and updates
// the page. DDX_Control finds it its check box.
class CCtrlEditBoolean
{
public:
  wxCheckBox *m_pCheck = NULL;
  // ptr to parent dialog
  CWnd *m_pDialog = NULL;
  void SetDialogPtr( CWnd *pDialog) { m_pDialog = pDialog; }
  void Attach( wxCheckBox *pCheck);
  int GetCheck(void) const;
  void SetCheck(int iCheck);
  void EnableWindow(BOOL bEnable = TRUE) { if( m_pCheck != NULL) m_pCheck->Enable( bEnable != FALSE); }
	void OnClicked();
};
void EdDDX_Control(CEdDataExchange *pDX, const char *strId, CCtrlEditBoolean &ctrl);

#endif  // CTRLEDITBOOLEAN_H
