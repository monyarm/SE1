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

#if !defined(AFX_DLGPGSECTOR_H__92165BC6_C826_11D1_8244_000000000000__INCLUDED_)
#define AFX_DLGPGSECTOR_H__92165BC6_C826_11D1_8244_000000000000__INCLUDED_

#if _MSC_VER >= 1000
#pragma once
#endif // _MSC_VER >= 1000
// DlgPgSector.h : header file
//

/////////////////////////////////////////////////////////////////////////////
// CDlgPgSector dialog

class CDlgPgSector : public CEdPropertyPage
{  
// Construction
public:
	CDlgPgSector();
	~CDlgPgSector();
  BOOL OnIdle(LONG lCount);

  COLOR m_colLastSectorAmbientColor;
  BOOL m_bLastSectorAmbientColorMixed;
  CUpdateableRT m_udSectorsData;

// Dialog Data
	CCtrlEditFlags	m_ctrlClassificationFlags;
	CCtrlEditFlags	m_ctrlVisibilityFlags;
	CComboBox	m_comboEnvironmentType;
	CComboBox	m_comboHaze;
	CComboBox	m_comboFog;
	CComboBox	m_comboForceField;
	CComboBox	m_comboContentType;
	CColoredButton	m_SectorAmbientColor;
	int		m_iBrowseModeRadio;
	CString	m_strSectorName;
	int		m_radioInclude;


// Overrides
	// ClassWizard generate virtual function overrides
	public:
	virtual BOOL PreTranslateMessage(MSG* pMsg);
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support

// Implementation
protected:
	// Generated message map functions
	void OnHScroll(UINT nSBCode, UINT nPos, CScrollBar* pScrollBar);
	void OnDropdownContentTypeCombo();
	void OnSelchangeContentTypeCombo();
	void OnSelchangeForceFieldCombo();
	void OnDropdownForceFieldCombo();
	void OnDropdownFogCombo();
	void OnSelchangeFogCombo();
	void OnDropdownHazeCombo();
	void OnSelchangeHazeCombo();
	void OnDropdownStaticEnvironmentType();
	void OnSelchangeStaticEnvironmentType();
	void OnSectorInclude();
	void OnSectorExclude();
	ED_DECLARE_COMMANDS()

};
// Microsoft Developer Studio will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_DLGPGSECTOR_H__92165BC6_C826_11D1_8244_000000000000__INCLUDED_)
