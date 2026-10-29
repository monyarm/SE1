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

// DlgPgPosition.h : header file
//
#ifndef DLGPGPOSITION_H
#define DLGPGPOSITION_H 1

/////////////////////////////////////////////////////////////////////////////
// CDlgPgPosition dialog

class CDlgPgPosition : public CEdPropertyPage
{
// Construction
public:
	CDlgPgPosition();
	~CDlgPgPosition();
  BOOL OnIdle(LONG lCount);
  CUpdateableRT m_udSelection;

// Dialog Data
	float	m_fBanking;
	float	m_fHeading;
	float	m_fPitch;
	float	m_fX;
	float	m_fY;
	float	m_fZ;


// Overrides
	// ClassWizard generate virtual function overrides
	public:
	virtual BOOL PreTranslateMessage(MSG* pMsg);
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support

// Implementation
protected:
	// Generated message map functions
		// NOTE: the ClassWizard will add member functions here
	ED_DECLARE_COMMANDS()

};
#endif // DLGPGPOSITION_H
