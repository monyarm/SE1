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

#if !defined(AFX_DLGPGINFOATTACHINGPLACEMENT_H__01700903_25FE_11D2_8361_004095812ACC__INCLUDED_)
#define AFX_DLGPGINFOATTACHINGPLACEMENT_H__01700903_25FE_11D2_8361_004095812ACC__INCLUDED_

#if _MSC_VER >= 1000
#pragma once
#endif // _MSC_VER >= 1000
// DlgPgInfoAttachingPlacement.h : header file
//

/////////////////////////////////////////////////////////////////////////////
// CDlgPgInfoAttachingPlacement dialog

class CDlgPgInfoAttachingPlacement : public CEdPropertyPage
{
// Construction
public:
	CUpdateable m_udAllValues;
  INDEX m_iActivePlacement;
	CDlgPgInfoAttachingPlacement();
	~CDlgPgInfoAttachingPlacement();

  BOOL BrowseAttachement( CAttachedModel *pam);
  void SetPlacementReferenceVertex(INDEX iCenter, INDEX iFront, INDEX iUp);
  INDEX GetCurrentAttachingPlacement(void);
  BOOL BrowseModelAndTexture(CTFileName &fnModel, CTFileName &fnTexture);
  void FillAttachmentModelAnimationCombo(void);
  BOOL OnIdle(LONG lCount);

// Dialog Data
	CComboBox	m_comboAttachmentModelAnimation;
	float	m_fBanking;
	float	m_fHeading; 
	float	m_fPitch;
	float	m_fXOffset;
	float	m_fYOffset;
	float	m_fZOffset;
	CString	m_strName;
	CString	m_strAttachingModel;
	CString	m_strAttachingVertices;
	CString	m_strPlacementIndex;
	BOOL	m_bIsVisible;


// Overrides
	// ClassWizard generate virtual function overrides
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support

// Implementation
protected:
	// Generated message map functions
	void OnAddAttachingPlacement();
	void OnChangeAttachingPlacementBanking();
	void OnChangeAttachingPlacementHeading();
	void OnChangeAttachingPlacementName();
	void OnChangeAttachingPlacementPitch();
	void OnChangeAttachingPlacementXOffset();
	void OnChangeAttachingPlacementYOffset();
	void OnChangeAttachingPlacementZOffset();
	void OnBrowseModel();
	void OnNextAttachingPlacement();
	void OnPreviousAttachingPlacement();
	void OnRemoveAttachingPlacement();
	void OnIsVisible();
	void OnSelchangeAttachmentModelAnimationCombo();
	ED_DECLARE_COMMANDS()

};
// Microsoft Developer Studio will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_DLGPGINFOATTACHINGPLACEMENT_H__01700903_25FE_11D2_8361_004095812ACC__INCLUDED_)
