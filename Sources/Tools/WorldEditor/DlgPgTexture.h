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

#if !defined(AFX_DLGPGTEXTURE_H__00278253_91BC_11D2_8478_004095812ACC__INCLUDED_)
#define AFX_DLGPGTEXTURE_H__00278253_91BC_11D2_8478_004095812ACC__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// DlgPgTexture.h : header file
// 

/////////////////////////////////////////////////////////////////////////////
// CDlgPgTexture dialog

class CDlgPgTexture : public CEdPropertyPage
{
// Construction
public:
	CDlgPgTexture();
	~CDlgPgTexture();

  BOOL OnIdle(LONG lCount);

  CViewTexture *m_pwndViewTexture = NULL;
  CUpdateableRT m_udTextureData;

// Dialog Data
	CCtrlEditBoolean	m_checkAfterShadow;
	CColoredButton	m_ctrlCombineColor;
	CComboBox	m_comboBlend;
	CCtrlEditBoolean	m_checkReflective;
	CCtrlEditBoolean	m_checkClampV;
	CCtrlEditBoolean	m_checkClampU;
	CComboBox	m_comboScroll;
	CString	m_strTextureFile;
	float	m_fOffsetV;
	float	m_fOffsetU;
	int		m_radioTexture;
	float	m_fRotationU;
	float	m_fRotationV;
	float	m_fStrength;
	float	m_fStretchU;
	float	m_fStretchV;
	CString	m_strTextureDim;
	
  BOOL m_bOffsetV;
	BOOL m_bOffsetU;
	BOOL m_bRotationU;
	BOOL m_bRotationV;
	BOOL m_bStrength;
	BOOL m_bStretchU;
	BOOL m_bStretchV;


// Overrides
	// ClassWizard generate virtual function overrides
	public:
	virtual BOOL PreTranslateMessage(MSG* pMsg);
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support

// Implementation
protected:
	// Generated message map functions
	void OnBrowseTexture();
	void OnRadioTexture();
	void OnTexture2();
	void OnTexture3();
	void OnRemoveTexture();
	void OnSelchangeScrollCombo();
	virtual BOOL OnInitDialog();
	void OnDropFiles(const wxArrayString &astrFiles);
	void OnSelchangeBlendType();
	void OnDropdownScrollCombo();
	void OnDropdownBlendType();
	ED_DECLARE_COMMANDS()

};
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_DLGPGTEXTURE_H__00278253_91BC_11D2_8478_004095812ACC__INCLUDED_)
