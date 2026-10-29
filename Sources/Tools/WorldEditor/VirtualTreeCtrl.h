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

// VirtualTreeCtrl.h : header file
//
#ifndef VIRTUALTREECTRL_H
#define VIRTUALTREECTRL_H 1

/////////////////////////////////////////////////////////////////////////////
// CVirtualTreeCtrl window

class CBrowser;

// The browser's tree of virtual directories; items drag out as file lists.
class CVirtualTreeCtrl : public CEdTreeCtrl, public CEdCommandTarget
{
// Construction
public:
	CVirtualTreeCtrl(wxWindow *pwndParent);

// Attributes
public:
  CBrowser *m_pBrowser;
  BOOL m_bIsOpen;

// Operations
public:
  void OpenTreeCtrl(void);
  void CloseTreeCtrl(void);
  void SetBrowserPtr( CBrowser *pBrowser);
	void OnContextMenu( CPoint point);
  CVirtualTreeNode *ItemForCoordinate(CPoint pt);

// Overrides
	// ClassWizard generated virtual function overrides

// Implementation
public:
	virtual ~CVirtualTreeCtrl();

	// Generated message map functions
protected:
	void OnLButtonDblClk(UINT nFlags, CPoint point);
	void OnKeyDown(UINT nChar, UINT nRepCnt, UINT nFlags);
	void OnLButtonDown(UINT nFlags, CPoint point);
	// moves a directory into another (a drag in the tree)
	void MoveDirectory( CVirtualTreeNode *pVTNSrc, CVirtualTreeNode *pVTNDst);
	CVirtualTreeNode *m_pvtnDragged = NULL;

	ED_DECLARE_COMMANDS()
};

/////////////////////////////////////////////////////////////////////////////
#endif // VIRTUALTREECTRL_H
