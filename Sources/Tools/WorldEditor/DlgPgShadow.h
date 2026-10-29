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

#if !defined(AFX_DLGPGSHADOW_H__A1A8F835_D928_11D2_8513_004095812ACC__INCLUDED_)
#define AFX_DLGPGSHADOW_H__A1A8F835_D928_11D2_8513_004095812ACC__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// DlgPgShadow.h : header file
//

/////////////////////////////////////////////////////////////////////////////
// CDlgPgShadow dialog

class CDlgPgShadow : public CEdPropertyPage
{
// Construction
public:
	CDlgPgShadow();
	~CDlgPgShadow();
  BOOL OnIdle(LONG lCount);
  void InitComboBoxes(void);

  CUpdateableRT m_udPolygonSelection;

// Dialog Data
	CComboBox	m_ctrlComboGradient;
	CCtrlEditBoolean	m_bDarkCorners;
	CCtrlEditBoolean	m_bNoDynamicLights;
	CCtrlEditBoolean	m_bDontReceiveShadows;
	CCtrlEditBoolean	m_bDynamicLightsOnly;
	CCtrlEditBoolean	m_bHasDirectionalAmbient;
	CCtrlEditBoolean	m_bHasPreciseShadows;
	CCtrlEditBoolean	m_bNoPlaneDiffusion;
	CCtrlEditBoolean	m_bHasDirectionalShadows;
	CCtrlEditBoolean	m_NoShadow;
	CCtrlEditBoolean	m_IsLightBeamPassable;
	CColoredButton	m_ctrlShadowColor;
	CComboBox	m_comboShadowBlend;
	CComboBox	m_ctrlComboClusterSize;
	CComboBox	m_ComboIllumination;


// Overrides
	// ClassWizard generate virtual function overrides
	public:
	virtual BOOL PreTranslateMessage(MSG* pMsg);
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support

// Implementation
protected:
	// Generated message map functions
	virtual BOOL OnInitDialog();
	void OnSelchangeShadowClusterSizeCombo();
	void OnSelchangeIlluminationCombo();
	void OnDropdownIlluminationCombo();
	void OnSelchangeShadowBlendCombo();
	void OnDropdownShadowBlendCombo();
	void OnDropdownClusterSizeCombo();
	void OnContextMenu(CWnd* pWnd, CPoint point);
	void OnDropdownGradientCombo();
	void OnSelchangeGradientCombo();
	ED_DECLARE_COMMANDS()
  BOOL OnToolTipNotify( UINT id, NMHDR * pNMHDR, LRESULT * pResult );

};
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_DLGPGSHADOW_H__A1A8F835_D928_11D2_8513_004095812ACC__INCLUDED_)
