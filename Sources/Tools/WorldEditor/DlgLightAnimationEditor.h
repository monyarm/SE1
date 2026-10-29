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

#if !defined(AFX_DLGLIGHTANIMATIONEDITOR_H__4C1D90B3_7FA9_11D2_844A_004095812ACC__INCLUDED_)
#define AFX_DLGLIGHTANIMATIONEDITOR_H__4C1D90B3_7FA9_11D2_844A_004095812ACC__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// DlgLightAnimationEditor.h : header file
//

/////////////////////////////////////////////////////////////////////////////
// CDlgLightAnimationEditor dialog

class CDlgLightAnimationEditor : public CEdDialog
{
// Construction
public:
  CTFileName m_fnSaveName;
  CDlgLightAnimationEditor(CWnd* pParent = NULL);   // standard constructor
  ~CDlgLightAnimationEditor();

  BOOL m_bChanged;
  BOOL m_bCustomWindowsCreated;
  CAnimData *m_padAnimData;
  CWndAnimationFrames *m_pwndAnimationFrames = NULL;
  CWndTestAnimation *m_pwndTestAnimation = NULL;
  void InitLightAnimationCombo(void);
  void SpreadFrames(void);
  void InitializeData(void);
  void StoreData(void);
  // obtain index of curently selected light animation
  INDEX GetSelectedLightAnimation(void);


// Dialog Data
	CComboBox	m_LightAnimationCombo;
	CString	m_strCurrentFrame;
	float	m_fLightAnimationSpeed;
	int		m_iAnimationFrames;
	CString	m_strLightAnimationName;


// Overrides
	// ClassWizard generated virtual function overrides
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	virtual void OnOK();

// Implementation
protected:

	// Generated message map functions
	virtual BOOL OnInitDialog();
	void OnDeleteMarker();
	void OnChangeLightAnimationFrames();
	void OnSelchangeLightAnimationNameCombo();
	void OnChangeLightAnimationSpeed();
	void OnScrollLeft();
	void OnScrollRight();
	void OnScrollPgLeft();
	void OnScrollPgRight();
	void OnDeleteAnimation();
	void OnAddAnimation();
	void OnChangeLightAnimationName();
	void OnLoadAnimation();
	void OnSaveAnimation();
	void OnSaveAsAnimation();
	void OnButtonClose();
	void OnClose();
	void OnCancel();
	ED_DECLARE_COMMANDS()
};
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_DLGLIGHTANIMATIONEDITOR_H__4C1D90B3_7FA9_11D2_844A_004095812ACC__INCLUDED_)
