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

// ActionsListControl.h : header file
//

#ifndef ACTIONSLISTCONTROL_H
#define ACTIONSLISTCONTROL_H 1

/////////////////////////////////////////////////////////////////////////////
// CActionsListControl window

class CActionsListControl : public CEdListCtrl
{
// Construction
public:
	CActionsListControl();

// Attributes
public:

// Operations
public:

// Overrides
	// ClassWizard generated virtual function overrides
	public:
	virtual BOOL PreTranslateMessage(MSG* pMsg);

// Implementation
public:
	virtual ~CActionsListControl();

	// Generated message map functions
//protected:
public:
	void OnLButtonDown(UINT nFlags, CPoint point) override;
	void OnKeyUp(UINT nChar, UINT nRepCnt, UINT nFlags);
	BOOL OnKeyDown(UINT nChar, UINT nRepCnt, UINT nFlags) override;
	void OnSetFocus(CWnd* pOldWnd) override;
	void OnKillFocus(CWnd* pNewWnd) override;
	BOOL OnContextMenu(CWnd* pWnd, CPoint point) override;
	void OnButtonActionAdd();
	void OnButtonActionEdit();
	void OnButtonActionRemove();
	void OnUpdateButtonActionEdit(EdCmdUI* pCmdUI);
	void OnUpdateButtonActionRemove(EdCmdUI* pCmdUI);

	ED_DECLARE_COMMANDS()
};

/////////////////////////////////////////////////////////////////////////////
#endif // ACTIONSLISTCONTROL_H 1
