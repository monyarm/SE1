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

// DlgSelectByName.h : header file
//
#ifndef DLGSELECTBYNAME_H
#define DLGSELECTBYNAME_H 1

/////////////////////////////////////////////////////////////////////////////
// CDlgSelectByName dialog
class CWorldEditorDoc;

class CDlgSelectByName : public CEdDialog
{
// Construction
public:
	// place to store document ptr
  CWorldEditorDoc *m_pDoc;
  CDlgSelectByName(CWorldEditorDoc *pDoc, CWnd* pParent = NULL);   // standard constructor

// Dialog Data
	CEntitySelectionListBox	m_ListBox;


// Overrides
	// ClassWizard generated virtual function overrides
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support

// Implementation
protected:

	// Generated message map functions
	virtual BOOL OnInitDialog();
	void OnDeselectAll();
	void OnSelectAll();
	ED_DECLARE_COMMANDS()
};
#endif // DLGSELECTBYNAME_H
