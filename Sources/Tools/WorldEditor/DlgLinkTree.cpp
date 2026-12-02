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

// DlgLinkTree.cpp : implementation file
//

#include "StdH.h"
#include "WorldEditor.h"
#include "DlgLinkTree.h"


/////////////////////////////////////////////////////////////////////////////
// CDlgLinkTree dialog


CDlgLinkTree::CDlgLinkTree(CEntity *pen, CPoint pt, BOOL bWhoTargets, BOOL bPropertyNames,
                           CWnd* pParent /*=NULL*/)
	: CEdDialog("IDD_LINK_TREE", pParent)
{
	m_bClass = FALSE;
	m_bName = FALSE;
	m_bProperty = FALSE;
	m_bWho = FALSE;
  m_pt=pt;
  m_pen=pen;
  m_bWho=bWhoTargets;
	m_bName=TRUE;
  m_bProperty=bPropertyNames;
  m_bClass=bPropertyNames;
  m_HitItem=NULL;
}


void CDlgLinkTree::DoDataExchange(CDataExchange* pDX)
{
	DDX_Control(pDX, IDC_LINK_TREE, m_ctrTree);
	DDX_Check(pDX, IDC_LT_CLASS, m_bClass);
	DDX_Check(pDX, IDC_LT_NAME, m_bName);
	DDX_Check(pDX, IDC_LT_PROPERTY, m_bProperty);
	DDX_Check(pDX, IDC_LT_WHO, m_bWho);
}


ED_BEGIN_COMMANDS(CDlgLinkTree)
	ED_NOTIFY(IDC_LINK_TREE, OnDblclkLinkTree, wxEVT_TREE_ITEM_ACTIVATED)
	ED_COMMAND(ID_LT_CONTRACT_ALL, OnLtContractAll)
	ED_COMMAND(ID_LT_CONTRACT_BRANCH, OnLtContractBranch)
	ED_COMMAND(ID_LT_EXPAND_ALL, OnLtExpandAll)
	ED_COMMAND(ID_LT_EXPAND_BRANCH, OnLtExpandBranch)
	ED_COMMAND(ID_LT_LEAVE_BRANCH, OnLtLeaveBranch)
	ED_COMMAND(ID_LT_LAST_LEVEL, OnLtLastLevel)
	ED_COMMAND(IDC_LT_CLASS, OnLtClass)
	ED_COMMAND(IDC_LT_NAME, OnLtName)
	ED_COMMAND(IDC_LT_PROPERTY, OnLtProperty)
	ED_COMMAND(IDC_LT_WHO, OnLtWho)
ED_END_COMMANDS()

/////////////////////////////////////////////////////////////////////////////
// CDlgLinkTree message handlers

CDynamicContainer<CEntity> _penAdded;
BOOL CDlgLinkTree::OnInitDialog() 
{
  BindTreeMouse();
  InitializeTree();
	return TRUE;
}

void CDlgLinkTree::InitializeTree(void)
{
  CWorldEditorDoc *pDoc = theApp.GetDocument();
  _penAdded.Clear();
  m_ctrTree->DeleteAllItems();
  if( m_pen==NULL || m_pen->IsSelected( ENF_SELECTED))
  {
    FOREACHINDYNAMICCONTAINER(pDoc->m_selEntitySelection, CEntity, iten)
    {
      CEntity &en=*iten;
      AddEntityPtrsRecursiv( &en, 0, "");
    }
  }
  else
  {
    AddEntityPtrsRecursiv( m_pen, 0, "");
  }

  // get dlg wnd - tree ctrl wnd before resizing
  CRect rectdlg, recttree;
  GetClientRect(&recttree);
  GetWindowRect(&rectdlg);
  PIX dW=rectdlg.Width()-recttree.Width();
  PIX dH=rectdlg.Height()-recttree.Height();
#define PIX_FLAG_LINE PIX(18)
  // get screen size
  const wxRect rectScreen = CEdPopupCanvas::ScreenArea( theApp.m_pMainWnd);
  int iScrW = rectScreen.GetRight();	// screen size
	int iScrH = rectScreen.GetBottom();

  // expand all nodes
  HTREEITEM pRootItem = m_ctrTree->GetFirstRootItem();
  ExpandTree(pRootItem, TRUE);
  CRect result=CRect(0,0,0,0);
  CalculateOccupiedSpace(pRootItem, result);
  PIX pixIndent=m_ctrTree->GetIndent();
  PIX pixOffset=pixIndent+1;

  // calculate tree wnd size
  result.left-=pixOffset;
  result.bottom+=pixOffset;
  result.right+=pixOffset;
  PIX pixTreeW=Clamp(PIX(result.Width()), PIX(4*32), iScrW-dW);
  PIX pixTreeH=ClampUp(PIX(result.Height()), iScrH-dH-PIX_FLAG_LINE);

  // now move resulting window so LU-corner would be where mouse was clicked
  CRect rectPopup=CRect(m_pt.x, m_pt.y, m_pt.x+pixTreeW+dW, m_pt.y+pixTreeH+dH+PIX_FLAG_LINE);
  if( rectPopup.right>iScrW)
  {
    rectPopup.left=ClampDn( LONG(iScrW-rectPopup.Width()), LONG(0));
    rectPopup.right=iScrW;
  }
  if( rectPopup.bottom>iScrH)
  {
    rectPopup.top=ClampDn( LONG(iScrH-rectPopup.Height()), LONG(0));
    rectPopup.bottom=iScrH;
  }
  MoveWindow(rectPopup);
  
  CRect newTreePos;
  newTreePos.left=0;
  newTreePos.top=0;
  newTreePos.right=rectPopup.Width();
  newTreePos.bottom=rectPopup.Height()-dH-PIX_FLAG_LINE;
  m_ctrTree->MoveWindow(newTreePos);

#define MOVE_FLAG(id, no)\
  rectFlag.top=newTreePos.bottom;\
  rectFlag.bottom=newTreePos.bottom+PIX_FLAG_LINE;\
  rectFlag.left=no*32;\
  rectFlag.right=(no+1)*32;\
  EdCtl(EdGetDlgItem(#id)).MoveWindow(rectFlag);
  
  CRect rectFlag;
  MOVE_FLAG(IDC_LT_CLASS, 0);
  MOVE_FLAG(IDC_LT_PROPERTY, 1);
  MOVE_FLAG(IDC_LT_NAME, 2);
  MOVE_FLAG(IDC_LT_WHO, 3);
}

void CDlgLinkTree::AddEntityPtrsRecursiv(CEntity *pen, HTREEITEM hParent, CTString strPropertyName)
{
  CWorldEditorDoc *pDoc = theApp.GetDocument();
  if( _penAdded.IsMember( pen)) return;
  // Insert entity's ptrs into directory tree
  HTREEITEM InsertedEntity;
  InsertedEntity = m_ctrTree->InsertItem( "", -1, hParent);
  m_ctrTree->SetData( InsertedEntity, (size_t)(pen));
  CTString strText="";
  if( m_bClass)
  {
    CTString strPrev="{";
    CTString strPost="}";
    if( !m_bName && !m_bProperty)
    {
      strPrev="";
      strPost="";
    }
    strText=strPrev+pen->GetClass()->GetName().FileName()+strPost+"    ";
  }
  if( m_bProperty && strPropertyName!="")
  {
    CTString strPrev="<";
    CTString strPost=">";
    if( !m_bName && !m_bClass)
    {
      strPrev="";
      strPost="";
    }
    strText=strText+strPrev+strPropertyName+strPost+"    ";
  }
  if( m_bName)
  {
    strText=strText+pen->GetName();
  }
  m_ctrTree->SetItemText( InsertedEntity, CString(strText));
  _penAdded.Add(pen);
  if(_penAdded.Count()>16) return;

  if( m_bWho)
  {
    FOREACHINDYNAMICCONTAINER(pDoc->m_woWorld.wo_cenEntities, CEntity, iten)
    {
      // ---- Add entities that target
      // obtain entity class ptr
      CDLLEntityClass *pdecDLLClass = iten->GetClass()->ec_pdecDLLClass;
      // for all classes in hierarchy of this entity
      for(;pdecDLLClass!=NULL; pdecDLLClass = pdecDLLClass->dec_pdecBase)
      {
        // for all properties
        for(INDEX iProperty=0; iProperty<pdecDLLClass->dec_ctProperties; iProperty++)
        {
          CEntityProperty *pepProperty = &pdecDLLClass->dec_aepProperties[iProperty];
          if( pepProperty->ep_eptType == CEntityProperty::EPT_ENTITYPTR)
          {
            // obtain property ptr
            CEntity *penPtr = ENTITYPROPERTY( &*iten, pepProperty->ep_slOffset, CEntityPointer);
            if( penPtr == pen)
            {
              AddEntityPtrsRecursiv( &*iten, InsertedEntity, pepProperty->ep_strName);
            }
          }
        }
      }
    }
  }
  else
  {
    // ---- Add this entity's non-NULL ptrs recurively
    // obtain entity class ptr
    CDLLEntityClass *pdecDLLClass = pen->GetClass()->ec_pdecDLLClass;
    // for all classes in hierarchy of this entity
    for(;pdecDLLClass!=NULL; pdecDLLClass = pdecDLLClass->dec_pdecBase)
    {
      // for all properties
      for(INDEX iProperty=0; iProperty<pdecDLLClass->dec_ctProperties; iProperty++)
      {
        CEntityProperty *pepProperty = &pdecDLLClass->dec_aepProperties[iProperty];
        if( pepProperty->ep_eptType == CEntityProperty::EPT_ENTITYPTR)
        {
          // obtain property ptr
          CEntity *penPtr = ENTITYPROPERTY( pen, pepProperty->ep_slOffset, CEntityPointer);
          if( penPtr != NULL)
          {
            AddEntityPtrsRecursiv( penPtr, InsertedEntity, pepProperty->ep_strName);
          }
        }
      }
    }
  }
}
void CDlgLinkTree::CalculateOccupiedSpace(HTREEITEM hItem, CRect &rect)
{
  wxRect rcThis;
  if( !m_ctrTree->GetBoundingRect( hItem, rcThis, true)) return;
  CRect rectThis = rcThis;
  if( rect.IsRectEmpty()) rect = rectThis;
  else rect = CRect( Min(rect.left, rectThis.left), Min(rect.top, rectThis.top),
                     Max(rect.right, rectThis.right), Max(rect.bottom, rectThis.bottom));
  HTREEITEM pNext=m_ctrTree->GetNextItem( hItem, TVGN_NEXTVISIBLE);
  if( pNext!=NULL)
  {
    CalculateOccupiedSpace(pNext, rect);
  }
}

INDEX _iMaxLevel=-1;
void CDlgLinkTree::ExpandTree(HTREEITEM pItem, BOOL bExpand, INDEX iMaxLevel/*=-1*/, BOOL bNoNextSibling/*=FALSE*/)
{
  _iMaxLevel=iMaxLevel;
  ExpandRecursivly(pItem, bExpand, bNoNextSibling);
}

void CDlgLinkTree::ExpandRecursivly(HTREEITEM pItem, BOOL bExpand, BOOL bNoNextSibling)
{
  BOOL bForceContract=FALSE;
  
  if(_iMaxLevel!=-1 && GetItemLevel(pItem)>=_iMaxLevel) bForceContract=TRUE;
  
  // obtain next child item in branch
  HTREEITEM pCurrent=pItem;
  do
  {
    if( m_ctrTree->ItemHasChildren( pCurrent))
    {
      if( bExpand&&!bForceContract)
      {
        m_ctrTree->Expand( pCurrent, TVE_EXPAND);
      }
      else
      {
        m_ctrTree->Expand( pCurrent, TVE_COLLAPSE);
      }
      // get its child
      HTREEITEM pChild=m_ctrTree->GetNextItem( pCurrent, TVGN_CHILD);
      ExpandRecursivly(pChild, bExpand, FALSE);
    }
    // get next in dir
    if( bNoNextSibling) break;
    pCurrent=m_ctrTree->GetNextItem( pCurrent, TVGN_NEXT);
  }
  while( pCurrent!=NULL);
}

void CDlgLinkTree::OnDblclkLinkTree(NMHDR* pNMHDR, LRESULT* pResult) 
{
  HTREEITEM item = m_ctrTree->GetSelectedItem();
  if( item!=NULL)
  {
    CWorldEditorDoc *pDoc = theApp.GetDocument();
    pDoc->m_selEntitySelection.Clear();
    CEntity *pen=(CEntity *) m_ctrTree->GetData(item);
    pDoc->m_selEntitySelection.Select( *pen);
    pDoc->m_chSelections.MarkChanged();
    EndDialog( IDOK);
  }
	*pResult = 0;
}

BOOL CDlgLinkTree::PreTranslateMessage(MSG* pMsg) 
{
  // the key under Esc (` on a US keyboard) closes the tree
  if( (pMsg->message==WM_KEYDOWN) && ((int)pMsg->wParam=='`'))
  {
    EndDialog( IDOK);
    return TRUE;
  }
	return FALSE;
}

void CDlgLinkTree::BindTreeMouse(void)
{
  // shift or ctrl clicks and right clicks on the tree are the dialog's
  m_ctrTree->Bind( wxEVT_LEFT_DOWN, [this]( wxMouseEvent &ev) {
    GetWindowRect(&m_rectWndOnMouseDown);
    m_ptMouseDown=ev.GetPosition();
    if( ev.ShiftDown() || ev.ControlDown()) OnLButtonDown( EdMouseFlags( ev), ev.GetPosition());
    else ev.Skip();
  });
  m_ctrTree->Bind( wxEVT_RIGHT_DOWN, [this]( wxMouseEvent &ev) { OnRButtonDown( EdMouseFlags( ev), ev.GetPosition()); });
  m_ctrTree->Bind( wxEVT_KEY_DOWN, [this]( wxKeyEvent &ev) {
    MSG msg = EdMessageOf( ev);
    if( !PreTranslateMessage( &msg)) ev.Skip();
  });
}

void CDlgLinkTree::OnLButtonDown(UINT nFlags, CPoint point) 
{
  BOOL bShift = nFlags & MK_SHIFT;
  BOOL bCtrl = nFlags & MK_CONTROL;
	
  int iFlags=0;
  HTREEITEM item=m_ctrTree->HitTest( point, iFlags);
  // allow only string clicks
  if( !(iFlags&wxTREE_HITTEST_ONITEMLABEL))
  {
    item=HTREEITEM();
  }
  m_HitItem=item;

  if(bCtrl&&bShift)
  {
    OnLtContractAll();
  }
  if( m_HitItem!=NULL)
  {
    if(bCtrl)
    {
      OnLtContractBranch();
    }
    else if(bShift)
    {
      OnLtLeaveBranch();
    }
  }

}

void CDlgLinkTree::OnRButtonDown(UINT nFlags, CPoint point) 
{
  BOOL bShift = nFlags & MK_SHIFT;
  BOOL bCtrl = nFlags & MK_CONTROL;

  int iFlags=0;
  HTREEITEM item=m_ctrTree->HitTest( point, iFlags);
  // allow only string clicks
  if( !(iFlags&wxTREE_HITTEST_ONITEMLABEL))
  {
    item=HTREEITEM();
  }
  m_HitItem=item;

  if(bCtrl&&bShift)
  {
    OnLtExpandAll();
  }
  
  if( m_HitItem!=NULL)
  {
    if(bCtrl&&!bShift)
    {
      OnLtExpandBranch();
    }
    else if(bShift&&!bCtrl)
    {
      OnLtLastLevel();
    }
  }
  if(!bShift&&!bCtrl)
  {
    wxMenu *pPopup = EdLoadPopupMenu( "IDR_LINK_TREE_POPUP");
    if( pPopup != NULL)
    {
      if( !item.IsOk())
      {
        EdEnableMenuItem( pPopup, "ID_LT_CONTRACT_BRANCH", FALSE);
        EdEnableMenuItem( pPopup, "ID_LT_EXPAND_BRANCH", FALSE);
        EdEnableMenuItem( pPopup, "ID_LT_LAST_LEVEL", FALSE);
        EdEnableMenuItem( pPopup, "ID_LT_LEAVE_BRANCH", FALSE);
      }
      // (point is the tree's)
      EdTrackPopupMenu( pPopup, m_ctrTree, point, this);
    }
  }
}

void CDlgLinkTree::OnLtExpandAll() 
{
  // expand all nodes
  HTREEITEM pRootItem = m_ctrTree->GetFirstRootItem();
  ExpandTree(pRootItem, TRUE);
}

void CDlgLinkTree::OnLtContractAll() 
{
  // contract all nodes
  HTREEITEM pRootItem = m_ctrTree->GetFirstRootItem();
  ExpandTree(pRootItem, FALSE);
}

void CDlgLinkTree::OnLtExpandBranch() 
{
  ExpandTree(m_HitItem, TRUE, 10000, TRUE);	
}

void CDlgLinkTree::OnLtContractBranch() 
{
  ExpandTree(m_HitItem, FALSE, 10000, TRUE);	
}

void CDlgLinkTree::OnLtLastLevel() 
{
  OnLtContractAll();
  INDEX iLevel=GetItemLevel(m_HitItem);
  HTREEITEM pRootItem = m_ctrTree->GetFirstRootItem();
  ExpandTree(pRootItem, TRUE, iLevel);
}

void CDlgLinkTree::OnLtLeaveBranch() 
{
  OnLtContractAll();
  OnLtExpandBranch();	
  
  INDEX iLevel=-1;
  HTREEITEM item = m_HitItem;
  while( item!=NULL)
  {
    item=m_ctrTree->GetParentItem( item);
    if( item!=NULL)
    {
      m_ctrTree->Expand( item, TVE_EXPAND);
    }
  }
}

INDEX CDlgLinkTree::GetItemLevel(HTREEITEM item)
{
  INDEX iLevel=-1;
  while( item!=NULL)
  {
    item=m_ctrTree->GetParentItem( item);
    iLevel++;
  }
  return iLevel;
}

void CDlgLinkTree::SetNewWindowOrigin(void)
{
  CRect rectWnd;
  GetWindowRect(&rectWnd);
  m_pt.x=rectWnd.left;
  m_pt.y=rectWnd.top;
}

void CDlgLinkTree::OnLtClass() 
{
  m_bClass=!m_bClass;
  UpdateData(FALSE);
  SetNewWindowOrigin();
  InitializeTree();
}

void CDlgLinkTree::OnLtName() 
{
  m_bName=!m_bName;
  UpdateData(FALSE);
  SetNewWindowOrigin();
  InitializeTree();
}

void CDlgLinkTree::OnLtProperty() 
{
  m_bProperty=!m_bProperty;
  UpdateData(FALSE);
  SetNewWindowOrigin();
  InitializeTree();
}

void CDlgLinkTree::OnLtWho() 
{
  m_bWho=!m_bWho;
  UpdateData(FALSE);
  SetNewWindowOrigin();
  InitializeTree();
}


void CDlgLinkTree::OnMouseMove(UINT nFlags, CPoint point) 
{
/*
  BOOL bSpace = (GetKeyState( VK_SPACE)&0x8000) != 0;	
  BOOL bLMB = nFlags & MK_LBUTTON;

  PIX dx=point.x-m_ptMouseDown.x;
  PIX dy=point.y-m_ptMouseDown.y;

  if( bSpace && bLMB)
  {
    CRect rectWnd=m_rectWndOnMouseDown;
    rectWnd.left+=dx;
    rectWnd.right+=dx;
    rectWnd.top+=dy;
    rectWnd.bottom+=dy;
    MoveWindow( rectWnd);
  }

  m_ptLastMouse = point;
*/
}
