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

// DlgInfoPgRendering.h : header file 
//
#ifndef DLGINFOPGRENDERING
#define DLGINFOPGRENDERING 1

/////////////////////////////////////////////////////////////////////////////
// CDlgInfoPgRendering dialog

class CDlgInfoPgRendering : public CEdPropertyPage
{
// Construction
public:
	CDlgInfoPgRendering();
	~CDlgInfoPgRendering();
	BOOL OnIdle(LONG lCount);
  
  CUpdateable m_udAllValues;

// Dialog Data
	CComboBox	m_comboTranslucency;
	CComboBox	m_comboShading;
	CEdColoredButton	m_colorSpecular;
	CEdColoredButton	m_colorReflections;
	CEdColoredButton	m_colorDiffuse;
	CEdColoredButton	m_colorBump;
	CString	m_strMipModel;
	CString	m_strSurfaceName;
	CCtrlEditBoolean		m_IsDoubleSided;
	CCtrlEditBoolean		m_IsInvisible;
	CCtrlEditBoolean		m_IsDiffuse;
	CCtrlEditBoolean		m_IsReflections;
	CCtrlEditBoolean		m_IsSpecular;
	CCtrlEditBoolean		m_IsBump;
	CCtrlEditBoolean	  m_IsDetail;


// Overrides
	// ClassWizard generate virtual function overrides
	public:
	virtual BOOL PreTranslateMessage(MSG* pMsg);
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support

// Implementation
protected:
	// Generated message map functions
	void OnSelchangeShading();
	void OnSelchangeTranslucency();
	void OnSelectAllSurfaces();
	ED_DECLARE_COMMANDS()

};
#endif // DLGINFOPGRENDERING
