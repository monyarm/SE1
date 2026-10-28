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

// DlgMultiplyMapping.h : header file
//
#ifndef DLGMULTIPLYMAPPING_H
#define DLGMULTIPLYMAPPING_H 1

/////////////////////////////////////////////////////////////////////////////
// CDlgMultiplyMapping dialog

class CDlgMultiplyMapping : public CEdDialog
{
// Construction
public:
  FLOAT3D m_f3MultiplyValues;
  CDlgMultiplyMapping(FLOAT3D f3InitialValues = FLOAT3D(1.0f, 1.0f, 1.0f),
    CWnd* pParent = NULL);   // standard constructor

// Dialog Data
	float	m_fMultiplyXOffset;
	float	m_fMultiplyYOffset;
	float	m_fMultiplyZoom;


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
#endif // DLGMULTIPLYMAPPING_H
