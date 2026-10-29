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

// VirtualTreeCtrl.cpp : implementation file
//

#include "StdH.h"
#include "WorldEditor.h"
#include "VirtualTreeCtrl.h"


/////////////////////////////////////////////////////////////////////////////
// CVirtualTreeCtrl

CVirtualTreeCtrl::CVirtualTreeCtrl(wxWindow *pwndParent)
  : CEdTreeCtrl(pwndParent, wxID_ANY, wxTR_HAS_BUTTONS|wxTR_LINES_AT_ROOT|wxTR_SINGLE)
{
  m_bIsOpen = FALSE;
  m_pBrowser = NULL;
  SetName( "IDC_VIRTUALTREE");
  // a click opens the tree, a double click closes it on the clicked directory
  Bind( wxEVT_LEFT_DOWN, [this]( wxMouseEvent &ev) { OnLButtonDown( 0, ev.GetPosition()); ev.Skip(); });
  Bind( wxEVT_LEFT_DCLICK, [this]( wxMouseEvent &ev) { ev.Skip(); CallAfter( [this]() { OnLButtonDblClk( 0, CPoint()); }); });
  Bind( wxEVT_CONTEXT_MENU, [this]( wxContextMenuEvent &ev) {
    wxPoint pt = ev.GetPosition();
    if( pt == wxDefaultPosition) pt = ClientToScreen( wxPoint( 0, 0));
    OnContextMenu( pt);
  });
  // directories move by dragging them onto another one
  Bind( wxEVT_TREE_BEGIN_DRAG, [this]( wxTreeEvent &ev) {
    CVirtualTreeNode *pVTN = (CVirtualTreeNode *)GetData( ev.GetItem());
    // not the root
    if( pVTN!=NULL && pVTN->vnt_pvtnParent!=NULL) {
      m_pvtnDragged = pVTN;
      ev.Allow();
    }
  });
  Bind( wxEVT_TREE_END_DRAG, [this]( wxTreeEvent &ev) {
    CVirtualTreeNode *pVTNSrc = m_pvtnDragged;
    m_pvtnDragged = NULL;
    if( pVTNSrc == NULL || !ev.GetItem().IsOk()) return;
    MoveDirectory( pVTNSrc, (CVirtualTreeNode *)GetData( ev.GetItem()));
  });
}

CVirtualTreeCtrl::~CVirtualTreeCtrl()
{
}

void CVirtualTreeCtrl::SetBrowserPtr( CBrowser *pBrowser)
{
  m_pBrowser = pBrowser;
}

ED_BEGIN_COMMANDS(CVirtualTreeCtrl)
ED_END_COMMANDS()

/////////////////////////////////////////////////////////////////////////////
// CVirtualTreeCtrl message handlers

void CVirtualTreeCtrl::CloseTreeCtrl(void) 
{
	if( m_bIsOpen)
  {
    m_pBrowser->m_TreeHeight = CLOSED_TREE;
    m_pBrowser->Relayout();
	  m_bIsOpen = FALSE;

    if( GetCount() != 0)
    {
      HTREEITEM pSelectedItem = GetSelectedItem();
      ASSERT( pSelectedItem != NULL);
      EnsureVisible( pSelectedItem);
      m_pBrowser->OpenSelectedDirectory();
    }
  }
}

void CVirtualTreeCtrl::OpenTreeCtrl(void)
{
	if( !m_bIsOpen)
  {
    m_pBrowser->m_TreeHeight = OPEN_TREE;
    m_pBrowser->Relayout();
    m_bIsOpen = TRUE;
    if( GetCount() != 0)
    {
      HTREEITEM pSelectedItem = GetSelectedItem();
      ASSERT( pSelectedItem != NULL);
      m_pBrowser->CloseSelectedDirectory();
    }
  }
}

void CVirtualTreeCtrl::OnLButtonDown(UINT nFlags, CPoint point) 
{
  OpenTreeCtrl();
}


CVirtualTreeNode *CVirtualTreeCtrl::ItemForCoordinate(CPoint pt)
{
  int iFlags = 0;
  HTREEITEM pItem=HitTest(pt, iFlags);
  if( !pItem.IsOk() || !(iFlags&wxTREE_HITTEST_ONITEMICON)) return NULL;
  return (CVirtualTreeNode *)GetData( pItem);
}

void CVirtualTreeCtrl::OnLButtonDblClk(UINT nFlags, CPoint point) 
{
	CloseTreeCtrl();
	
}

void CVirtualTreeCtrl::OnKeyDown(UINT nChar, UINT nRepCnt, UINT nFlags) 
{
	UWORD uwScanCode = nFlags & 255;
  BOOL bAlt = (nFlags & (1L<<13)) != 0;
	
  /*
  if( uwScanCode == 82)                // Insert
  {
    m_pBrowser->OnCreateDirectory();
  }
	else if( uwScanCode == 83)           // Delete
  {
    m_pBrowser->OnDeleteDirectory();
  }
	else if( bAlt && (uwScanCode == 19)) // Alt-R - rename
  {
    m_pBrowser->OnRenameDirectory();
  }
	else if( bAlt && (uwScanCode == 38)) // Alt+O - open
  {
    m_pBrowser->OnLoadVirtualTree();
  }
	else if( bAlt && (uwScanCode == 31)) // Alt+S - save
  {
    m_pBrowser->OnSaveVirtualTree();
  }
  */
	
}

void CVirtualTreeCtrl::OnContextMenu( CPoint point) 
{
  // the browser runs its commands
  wxMenu *pPopup = EdLoadPopupMenu( "IDR_VTREEPOPUP");
  if( pPopup != NULL) EdTrackPopupMenu( pPopup, this, ScreenToClient( point), m_pBrowser);
}

void CVirtualTreeCtrl::MoveDirectory( CVirtualTreeNode *pVTNSrc, CVirtualTreeNode *pVTNDst)
{
  if( pVTNDst==NULL || pVTNSrc==pVTNDst) return;
  pVTNSrc->MoveToDirectory( pVTNDst);
  // delete all items
  DeleteAllItems();
  m_pBrowser->AddDirectoryRecursiv( &m_pBrowser->m_VirtualTree, TVI_ROOT);   // Fill CTreeCtrl using recursion
  SortChildrenOf( HTREEITEM());
  SelectItem( (HTREEITEM) pVTNSrc->vtn_Handle);
  m_pBrowser->m_bVirtualTreeChanged = TRUE;
  m_pBrowser->OpenSelectedDirectory();
}
