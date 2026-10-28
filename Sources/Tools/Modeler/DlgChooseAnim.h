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

// DChooseAnim.h : header file
//
#ifndef DLGCHOOSEANIM_H
#define DLGCHOOSEANIM_H 1

/////////////////////////////////////////////////////////////////////////////
// CDChooseAnim dialog

class CDChooseAnim : public CEdDialog
{
// Construction
public:
	CAnimObject *m_pAnimObject;
	CDChooseAnim(CAnimObject *pAO, CWnd* pParent = NULL);   // standard constructor

// Dialog Data
	CListBox	m_ListBox;


// Overrides
	// ClassWizard generated virtual function overrides
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support

// Implementation
protected:

	// Generated message map functions
	void OnDblclkList1();
	ED_DECLARE_COMMANDS()
};

#endif // DLGCHOOSEANIM_H
