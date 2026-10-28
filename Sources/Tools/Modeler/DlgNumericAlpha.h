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

#if !defined(AFX_DLGNUMERICALPHA_H__2B26F794_E15C_11D2_8532_004095812ACC__INCLUDED_)
#define AFX_DLGNUMERICALPHA_H__2B26F794_E15C_11D2_8532_004095812ACC__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// DlgNumericAlpha.h : header file
//

/////////////////////////////////////////////////////////////////////////////
// CDlgNumericAlpha dialog

class CDlgNumericAlpha : public CEdDialog
{
// Construction
public:
	CDlgNumericAlpha(int iAlpha = 0, CWnd* pParent = NULL);   // standard constructor

// Dialog Data
	int		m_iAlpha;


// Overrides
	// ClassWizard generated virtual function overrides
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support

// Implementation
protected:

	// Generated message map functions
		// NOTE: the ClassWizard will add member functions here
	ED_DECLARE_COMMANDS()
};
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_DLGNUMERICALPHA_H__2B26F794_E15C_11D2_8532_004095812ACC__INCLUDED_)
