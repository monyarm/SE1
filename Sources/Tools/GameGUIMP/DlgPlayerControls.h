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

// DlgPlayerControls.h : header file
//
#ifndef DLGPLAYERCONTROLS_H
#define DLGPLAYERCONTROLS_H 1

/////////////////////////////////////////////////////////////////////////////
// CDlgPlayerControls dialog

class CEdEngineInput;
class CDlgPlayerControls : public CEdDialog
{
// Construction
public:
  INDEX m_iSelectedAction;
  CControls &m_ctrlControls;
  
  CDlgPlayerControls( CControls &ctrlControls, CWnd* pParent = NULL);   // standard constructor
  void ActivatePressKey( char *pFirstOrSecond);
  // a key being bound: the engine's input has the edit, polled by the timer
  CEdEngineInput *m_pPressKeyInput = NULL;
  wxTimer m_tmPressKey;
  CTString m_strPressKeyFor;
  void PollPressKey(void);
  void StopPressKey(void);
  void FillActionsList(void);
  void FillAxisList(void);
  void SetFirstAndSecondButtonNames(void);
  CButtonAction *GetSelectedButtonAction();

// Dialog Data
	CAxisListCtrl	m_listAxisActions;
	CActionsListControl	m_listButtonActions;
	CPressKeyEditControl	m_editSecondControl;
	CPressKeyEditControl	m_editFirstControl;
	CSliderCtrl	m_sliderControlerSensitivity;
	CComboBox	m_comboControlerAxis;
	BOOL	m_bInvertControler;
	int		m_iRelativeAbsoluteType;
	CString	m_strPressNewButton;


// Overrides
	// ClassWizard generated virtual function overrides
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support

// Implementation
//protected:
public:

	// Generated message map functions
	virtual BOOL OnInitDialog();
	void OnSetfocusEditFirstControl();
	void OnSetfocusEditSecondControl();
	void OnFirstControlNone();
	void OnSecondControlNone();
	void OnDefault();
	void OnSelchangeControlerAxis();
	void OnMoveControlUp();
	void OnMoveControlDown();
	void OnButtonActionAdd();
	void OnButtonActionEdit();
	void OnButtonActionRemove();
	ED_DECLARE_COMMANDS()
};

#endif // DLGPLAYERCONTROLS_H
