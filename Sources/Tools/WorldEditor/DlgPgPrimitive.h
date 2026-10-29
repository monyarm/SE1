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

// DlgPgPrimitive.h : header file
//
#ifndef DLGPGPRIMITIVE_H
#define DLGPGPRIMITIVE_H 1

/////////////////////////////////////////////////////////////////////////////
// CDlgPgPrimitive dialog

class CDlgPgPrimitive : public CEdPropertyPage
{
// Construction
public:
  CDlgPgPrimitive();
	~CDlgPgPrimitive();
  BOOL OnIdle(LONG lCount);
  void ApplySCGChange();
  
  COLOR m_colLastSectorColor;
  COLOR m_colLastPolygonColor;
// Dialog Data
	CPrimitiveHistoryCombo m_comboPrimitiveHistory;
	CComboBox	m_comboTopShape;
	CComboBox	m_comboBottomShape;
	CColoredButton	m_SectorColor;
	CColoredButton	m_PolygonColor;
	float	m_fHeight;
	float	m_fLenght;
	float	m_fWidth;
	float	m_fEdit1;
	float	m_fEdit2;
	float	m_fEdit3;
	float	m_fEdit4;
	float	m_fEdit5;
	BOOL	m_bIfRoom;
	BOOL	m_bIfSpiral;
	BOOL	m_bIfOuter;
	CString	m_strDisplacePicture;
	BOOL	m_bAutoCreateMipBrushes;


// Overrides
	// ClassWizard generate virtual function overrides
	public:
	virtual BOOL PreTranslateMessage(MSG* pMsg);
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support

// Implementation
protected:
	// Generated message map functions
	virtual BOOL OnInitDialog();
	void OnSelchangeBottomShape();
	void OnSelchangeTopShape();
	void OnIfRoom();
	void OnIfSpiral();
	void OnIfOuter();
	void OnSelchangePrimitiveHistory();
	void OnDropdownPrimitiveHistory();
	void OnDisplaceBrowse();
	void OnDisplaceNone();
	void OnContextMenu(CWnd* pWnd, CPoint point) override;
	void OnLoadPrimitiveSettings();
	void OnSavePrimitiveSettings();
	void OnSaveAsPrimitiveSettings();
	void OnResetPrimitive();
	void OnDropdownTopShape();
	void OnDropdownBottomShape();
	void OnAutoCreateMipBrushes();
	ED_DECLARE_COMMANDS()

};
#endif // DLGPGPRIMITIVE_H
