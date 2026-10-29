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

// CtrlEnumCombo.h : header file
//
#ifndef CTRLENUMCOMBO_H
#define CTRLENUMCOMBO_H 1

class CPropertyComboBar;
/////////////////////////////////////////////////////////////////////////////
// CCtrlEnumCombo window

class CCtrlEnumCombo : public CEdMfcCtrl
{
// Construction
public:
	CCtrlEnumCombo();

// Attributes
public:
  // ptr to parent dialog
  CPropertyComboBar *m_pDialog;

// Operations
public:
  // sets ptr to parent dialog
  void SetDialogPtr( CPropertyComboBar *pDialog);

// Overrides
	// ClassWizard generated virtual function overrides

// Implementation
public:
	virtual ~CCtrlEnumCombo();

	// Generated message map functions
protected:
	void OnSelchange();
	void OnDropdown();

	ED_DECLARE_COMMANDS()
};

/////////////////////////////////////////////////////////////////////////////
#endif  // CTRLENUMCOMBO_H
