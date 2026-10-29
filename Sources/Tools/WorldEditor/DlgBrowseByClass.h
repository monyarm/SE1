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

#if !defined(AFX_DLGBROWSEBYCLASS_H__A1C15CF4_D8A2_11D1_8270_000000000000__INCLUDED_)
#define AFX_DLGBROWSEBYCLASS_H__A1C15CF4_D8A2_11D1_8270_000000000000__INCLUDED_

#if _MSC_VER >= 1000
#pragma once
#endif // _MSC_VER >= 1000
// DlgBrowseByClass.h : header file
//

/////////////////////////////////////////////////////////////////////////////
// CDlgBrowseByClass dialog

class CDlgBrowseByClass : public CEdDialog 
{
// Construction
public:
	CDlgBrowseByClass(CWnd* pParent = NULL);   // standard constructor
	~CDlgBrowseByClass();
  void AddEntity( CEntity *pen);
  void FillListWithEntities(void);
  void InitializePluggins(void);
  void InitializeListColumns(void);
  CTString GetItemValue(CEntity *pen, INDEX iColumn, BOOL &bNumber);
  CDynamicContainer<class CEntity> *GetCurrentContainer(void);

  BOOL m_bCenterSelected;

// Dialog Data
	CComboBox	m_ctrlPluggins;
	CEdListCtrl	m_listEntities;
	CString	m_strEntitiesInVolume;
	BOOL	m_bShowVolume;
	BOOL	m_bShowImportants;


// Overrides
	// ClassWizard generated virtual function overrides
	public:
	virtual BOOL PreTranslateMessage(MSG* pMsg);
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support

// Implementation
protected:

	// Generated message map functions
	virtual BOOL OnInitDialog();
	void OnDblclkEntityList(NMHDR* pNMHDR, LRESULT* pResult);
	virtual void OnOK();
	void OnColumnclickEntityList(NMHDR* pNMHDR, LRESULT* pResult);
	void OnRclickEntityList(NMHDR* pNMHDR, LRESULT* pResult);
	void OnClickEntityList(NMHDR* pNMHDR, LRESULT* pResult);
	void OnRemove();
	void OnLeave();
	void OnSelectAll();
	void OnFeedVolume();
	void OnRevert();
	void OnSelectSectors();
	void OnDeleteBrowseByClass();
	void OnDisplayVolume();
	void OnSelendokPluggins();
	void OnDisplayImportants();
	ED_DECLARE_COMMANDS()
};
// Microsoft Developer Studio will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_DLGBROWSEBYCLASS_H__A1C15CF4_D8A2_11D1_8270_000000000000__INCLUDED_)
