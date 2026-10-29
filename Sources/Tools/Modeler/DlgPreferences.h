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

// DlgPreferences.h : header file
//
#ifndef DLGPREFERENCES_H
#define DLGPREFERENCES_H 1

/////////////////////////////////////////////////////////////////////////////
// CDlgPreferences dialog

class CDlgPreferences : public CEdDialog
{
// Construction
public:
	CDlgPreferences(CWnd* pParent = NULL);   // standard constructor
  void InitTextureCombos();
  CAppPrefs m_Prefs;

// Dialog Data
	CComboBox	m_ctrlGfxApi;
	CEdColoredButton	m_colorDefaultAmbientColor;
	CEdColoredButton	m_MappingWinBcgColor;
	CButton	m_OkButton;
	CComboBox	m_ComboWinBcgTexture;
	CEdColoredButton	m_MappingPaper;
	CEdColoredButton	m_ModelPaper;
	CEdColoredButton	m_ModelInk;
	CEdColoredButton	m_MappingInactiveInk;
	CEdColoredButton	m_MappingActiveInk;
	BOOL	m_AllwaysLamp;
	BOOL	m_PrefsCopy;
	BOOL	m_AutoMaximize;
	BOOL	m_SetDefaultColors;
	BOOL	m_WindowFit;
	BOOL	m_bIsFloorVisibleByDefault;
	float	m_fDefaultBanking;
	float	m_fDefaultHeading;
	float	m_fDefaultPitch;
	float	m_fDefaultFOW;
	BOOL	m_bIsBcgVisibleByDefault;
	BOOL	m_bAllowSoundLock;


// Overrides
	// ClassWizard generated virtual function overrides
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support

// Implementation
protected:

	// Generated message map functions
	virtual BOOL OnInitDialog();
	void OnAddWorkingTexture();
	void OnRemoveWorkingTexture();
	ED_DECLARE_COMMANDS()
};
#endif // DLGPREFERENCES_H
