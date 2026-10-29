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

// DlgWorldSettings.h : header file
//
#ifndef DLGWORLDSETTINGS_H
#define DLGWORLDSETTINGS_H 1

/////////////////////////////////////////////////////////////////////////////
// CDlgWorldSettings dialog

class CDlgWorldSettings : public CEdDialog
{
// Construction
public:
	CDlgWorldSettings(CWnd* pParent = NULL);   // standard constructor
  void SetupBcgSettings( BOOL bOnNewDocument); // setups background settings dialog

// Dialog Data
	CColoredButton	m_BackgroundColor;
	CString	m_fnBackgroundPicture;
	CString	m_strMissionDescription;
	float	m_fFrontViewCenterX;
	float	m_fFrontViewCenterY;
	float	m_fFrontViewHeight;
	CString	m_strFrontViewPicture;
	float	m_fFrontViewWidth;
	float	m_fRightViewCenterX;
	float	m_fRightViewCenterY;
	float	m_fRightViewHeight;
	CString	m_strRightViewPicture;
	float	m_fRightViewWidth;
	float	m_fTopViewCenterX;
	float	m_fTopViewCenterY;
	float	m_fTopViewHeight;
	CString	m_strTopViewPicture;
	float	m_fTopViewWidth;
	CString	m_strBackdropObject;
	CString	m_strLevelName;


// Overrides
	// ClassWizard generated virtual function overrides
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	virtual void OnOK();

// Implementation
protected:

	// Generated message map functions
	void OnBrowseBackgroundPicture();
	virtual BOOL OnInitDialog();
	void OnBrowseFrontViewPicture();
	void OnBrowseRightViewPicture();
	void OnBrowseTopViewPicture();
	void OnBrowseBackdropObject();
	void OnApply();
	ED_DECLARE_COMMANDS()
};
#endif // DLGWORLDSETTINGS_H
