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

// DlgInfoPgAnim.h : header file
//
#ifndef DLGINFOPGANIM
#define DLGINFOPGANIM 1

/////////////////////////////////////////////////////////////////////////////
// CDlgInfoPgAnim dialog

class CDlgInfoPgAnim : public CEdPropertyPage
{
// Construction
public:
	CDlgInfoPgAnim();
	~CDlgInfoPgAnim();
  void SetAnimPageFromView(CModelerView* pModelerView);
	BOOL OnIdle(LONG lCount);
  CUpdateable m_udAllValues;
  
// Dialog Data
	CString	m_strCurrentFrame;
	CString	m_strFramesInAnim;
	CString	m_strAnimName;
	CString	m_strTimePassed;
	CString	m_strAnimState;
	CString	m_strAnimationLenght;
	CString	m_strNoOfAnimations;
	CString	m_strNoOfFrames;
	float	m_fAnimSpeed;


// Overrides
	// ClassWizard generate virtual function overrides
	public:
	virtual BOOL OnSetActive();
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support

// Implementation
protected:
	// Generated message map functions
	void OnChangeAnimSpeed();
	ED_DECLARE_COMMANDS()

};
#endif // DLGINFOPGANIM
