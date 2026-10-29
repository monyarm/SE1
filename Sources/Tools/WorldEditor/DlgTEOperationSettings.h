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

#if !defined(AFX_DLGTEOPERATIONSETTINGS_H__81F7BA10_AB5C_4B29_B028_F45E397EAF40__INCLUDED_)
#define AFX_DLGTEOPERATIONSETTINGS_H__81F7BA10_AB5C_4B29_B028_F45E397EAF40__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// DlgTEOperationSettings.h : header file
//

/////////////////////////////////////////////////////////////////////////////
// CDlgTEOperationSettings dialog

CTString GetFilterName(INDEX iFilter);

class CDlgTEOperationSettings : public CEdDialog
{
// Construction
public:
	CDlgTEOperationSettings(CWnd* pParent = NULL);   // standard constructor

// Dialog Data
	CComboBox	m_ctrlGenerationMethod;
	CComboBox	m_ctrlFilter;
	float	m_fClampAltitude;
	float	m_fNoiseAltitude;
	float	m_fPaintPower;
	float	m_fPosterizeStep;
	float	m_fSmoothPower;
	float	m_fFilterPower;
	CString	m_strContinousNoiseTexture;
	CString	m_strDistributionNoiseTexture;


// Overrides
	// ClassWizard generated virtual function overrides
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support

// Implementation
protected:

	// Generated message map functions
	virtual BOOL OnInitDialog();
	void OnViewNoiseTexture();
	void OnBrowseContinousNoise();
	void OnBrowseDistributionNoise();
	void OnViewDistributionNoiseTexture();
	void OnGenerationSettings();
	void OnDropdownGenerationAlgorithm();
	ED_DECLARE_COMMANDS()
};
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_DLGTEOPERATIONSETTINGS_H__81F7BA10_AB5C_4B29_B028_F45E397EAF40__INCLUDED_)
