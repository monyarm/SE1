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

// DlgInfoPgPos.h : header file
//

/////////////////////////////////////////////////////////////////////////////
// CDlgInfoPgPos dialog

class CDlgInfoPgPos : public CEdPropertyPage
{
// Construction
public:
	CUpdateable m_udAllValues;
	BOOL OnIdle(LONG lCount);
	CDlgInfoPgPos();
	~CDlgInfoPgPos();

// Dialog Data
	float	m_fLightDist;
	float	m_fHeading;
	float	m_fPitch;
	float	m_fBanking;
	float	m_fX;
	float	m_fY;
	float	m_fZ;
	float	m_fFOW;


// Overrides
	// ClassWizard generate virtual function overrides
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support

// Implementation
protected:
	// Generated message map functions
	void OnChangeEditHeading();
	void OnChangeEditBanking();
	void OnChangeEditPitch();
	void OnChangeEditX();
	void OnChangeEditY();
	void OnChangeEditZ();
	void OnChangeEditLightDistance();
	void OnChangeEditFow();
	ED_DECLARE_COMMANDS()

};
