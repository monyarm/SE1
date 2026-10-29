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

#if !defined(AFX_DLGFILTERPOLYGONSELECTION_H__AC59EE33_FCCF_11D3_8409_004095812ACC__INCLUDED_)
#define AFX_DLGFILTERPOLYGONSELECTION_H__AC59EE33_FCCF_11D3_8409_004095812ACC__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// DlgFilterPolygonSelection.h : header file
//

/////////////////////////////////////////////////////////////////////////////
// CDlgFilterPolygonSelection dialog

class CDlgFilterPolygonSelection : public CEdDialog
{
// Construction
public:
	CDlgFilterPolygonSelection(CWnd* pParent = NULL);   // standard constructor

// Dialog Data
	CColoredButton	m_ctrlMultiplyColor;
	CComboBox	m_ctrlFilterPolygonMirror;
	CComboBox	m_ctrFilterPolygonSurface;
	CComboBox	m_ctrlClusterMemoryCombo;
	CComboBox	m_ctrlClusterSizeCombo;
	float	m_fMinH;
	float	m_fMinP;
	float	m_fMaxH;
	float	m_fMaxP;
	float	m_fMinX;
	float	m_fMinY;
	float	m_fMinZ;
	float	m_fMaxX;
	float	m_fMaxY;
	float	m_fMaxZ;


// Overrides
	// ClassWizard generated virtual function overrides
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support

// Implementation
protected:

	// Generated message map functions
	virtual BOOL OnInitDialog();
	ED_DECLARE_COMMANDS()
};
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_DLGFILTERPOLYGONSELECTION_H__AC59EE33_FCCF_11D3_8409_004095812ACC__INCLUDED_)
