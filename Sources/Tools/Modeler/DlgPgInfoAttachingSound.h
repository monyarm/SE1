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

#if !defined(AFX_DLGPGINFOATTACHINGSOUND_H__5B34DD66_A487_11D2_849B_004095812ACC__INCLUDED_)
#define AFX_DLGPGINFOATTACHINGSOUND_H__5B34DD66_A487_11D2_849B_004095812ACC__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// DlgPgInfoAttachingSound.h : header file
//

/////////////////////////////////////////////////////////////////////////////
// CDlgPgInfoAttachingSound dialog

class CDlgPgInfoAttachingSound : public CEdPropertyPage
{
// Construction
public:
	CUpdateable m_udAllValues;

  BOOL OnIdle(LONG lCount);

  CDlgPgInfoAttachingSound();
	~CDlgPgInfoAttachingSound();

// Dialog Data
	CString	m_strAttachedSound;
	BOOL	m_bLooping;
	BOOL	m_bPlaying;
	float	m_fDelay;


// Overrides
	// ClassWizard generate virtual function overrides
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support

// Implementation
protected:
	// Generated message map functions
	virtual BOOL OnInitDialog();
	void OnBrowseSound();
	void OnIsLooping();
	void OnIsPlaying();
	void OnAttachingSoundNone();
	void OnChangeSoundStartDelay();
	ED_DECLARE_COMMANDS()

};
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_DLGPGINFOATTACHINGSOUND_H__5B34DD66_A487_11D2_849B_004095812ACC__INCLUDED_)
