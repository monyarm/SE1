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

// ActionsListControl.cpp : implementation file
//

#include "StdH.h"


/////////////////////////////////////////////////////////////////////////////
// CActionsListControl

CActionsListControl::CActionsListControl()
{
}

CActionsListControl::~CActionsListControl()
{
}


ED_BEGIN_COMMANDS(CActionsListControl)
	ED_COMMAND(ID_BUTTON_ACTION_ADD, OnButtonActionAdd)
	ED_COMMAND(ID_BUTTON_ACTION_EDIT, OnButtonActionEdit)
	ED_COMMAND(ID_BUTTON_ACTION_REMOVE, OnButtonActionRemove)
	ED_UPDATE(ID_BUTTON_ACTION_EDIT, OnUpdateButtonActionEdit)
	ED_UPDATE(ID_BUTTON_ACTION_REMOVE, OnUpdateButtonActionRemove)
ED_END_COMMANDS()

/////////////////////////////////////////////////////////////////////////////
// CActionsListControl message handlers

void CActionsListControl::OnLButtonDown(UINT nFlags, CPoint point) 
{
  // (the list selects the clicked item after this)
  m_hWnd->CallAfter( [this]() { ((CDlgPlayerControls *)GetParent())->SetFirstAndSecondButtonNames(); });
  // get no of items
  INDEX iButtonsCt = ((CDlgPlayerControls *)GetParent())->m_listButtonActions.GetItemCount();
  // get no of items
  for( INDEX iListItem=0; iListItem<iButtonsCt; iListItem++)
  {
    ((CDlgPlayerControls *)GetParent())->m_listButtonActions.SetItemState( iListItem, 0, LVIS_FOCUSED|LVIS_SELECTED|LVIS_DROPHILITED);
  }

  /*
  // select wanted item
  ((CDlgPlayerControls *)GetParent())->m_listButtonActions.SetItemState( iSelectedButton+1, 
    LVIS_FOCUSED|LVIS_SELECTED|LVIS_DROPHILITED, LVIS_FOCUSED|LVIS_SELECTED|LVIS_DROPHILITED);
  ((CDlgPlayerControls *)GetParent())->m_listButtonActions.EnsureVisible( iSelectedButton+1, FALSE); 
  ((CDlgPlayerControls *)GetParent())->m_listButtonActions.SetFocus();
  */
	((CDlgPlayerControls *)GetParent())->SetFirstAndSecondButtonNames();
}

void CActionsListControl::OnKeyUp(UINT nChar, UINT nRepCnt, UINT nFlags) 
{
	((CDlgPlayerControls *)GetParent())->SetFirstAndSecondButtonNames();
}

BOOL CActionsListControl::OnKeyDown(UINT nChar, UINT nRepCnt, UINT nFlags) 
{
  // after the list has moved its selection
  m_hWnd->CallAfter( [this]() { ((CDlgPlayerControls *)GetParent())->SetFirstAndSecondButtonNames(); });
  return FALSE;
}


void CActionsListControl::OnSetFocus(CWnd* pOldWnd) 
{
  // get selected action
  INDEX iSelectedAction = GetNextItem( -1, LVIS_SELECTED);
  // if none is selected (initial state)
  if( iSelectedAction == -1)
  {
    iSelectedAction = 0;
    SetItemState( iSelectedAction, LVIS_FOCUSED|LVIS_SELECTED, LVIS_FOCUSED|LVIS_SELECTED);
  }
  else
  {
    // clear hilighted state
    SetItemState( iSelectedAction, 0, LVIS_DROPHILITED);
  }
}

void CActionsListControl::OnKillFocus(CWnd* pNewWnd) 
{

  // get selected action
  INDEX iSelectedAction = GetNextItem( -1, LVNI_SELECTED);
  // set hilighted state
  SetItemState( iSelectedAction, LVIS_DROPHILITED, LVIS_DROPHILITED);
}	


BOOL CActionsListControl::PreTranslateMessage(MSG* pMsg) 
{
	// if return pressed
  if(pMsg->message==WM_KEYDOWN && pMsg->wParam==VK_RETURN)
  {
    ((CDlgPlayerControls *)GetParent())->m_editFirstControl.SetFocus();
    // don't translate messages
    return TRUE;
  }
	return FALSE;
}

BOOL CActionsListControl::OnContextMenu(CWnd* pWnd, CPoint point) 
{
  wxMenu *pPopup = EdLoadPopupMenu( "IDR_BUTTON_ACTION_POPUP");
  if( pPopup == NULL) return FALSE;
  // its commands are this list's (ED_COMMAND above)
  const int iId = m_hWnd->GetPopupMenuSelectionFromUser( *pPopup, m_hWnd->ScreenToClient( point));
  delete pPopup;
  if( iId != wxID_NONE) {
    wxCommandEvent ev( wxEVT_MENU, iId);
    EdHandle( ev);
  }
  return TRUE;
}


void CActionsListControl::OnButtonActionAdd() 
{
  CDlgPlayerControls *pDlg = (CDlgPlayerControls *)GetParent();
  // create new button action
  CButtonAction *pbaAddedButtonAction = &pDlg->m_ctrlControls.AddButtonAction();
  // call edit button dialog
  CDlgEditButtonAction dlgEditButtonAction( pbaAddedButtonAction);
  dlgEditButtonAction.DoModal();
  // refresh list of button actions
  pDlg->FillActionsList();
}

void CActionsListControl::OnButtonActionEdit() 
{
  // obtain selected button action
  CButtonAction *pbaToEdit = ((CDlgPlayerControls *)GetParent())->GetSelectedButtonAction();
  ASSERT( pbaToEdit != NULL);

  // call edit button dialog
  CDlgEditButtonAction dlgEditButtonAction( pbaToEdit);
  dlgEditButtonAction.DoModal();

  // refresh list of button actions
  ((CDlgPlayerControls *)GetParent())->FillActionsList();
}

void CActionsListControl::OnButtonActionRemove() 
{
  // obtain selected button action
  CButtonAction *pbaToRemove = ((CDlgPlayerControls *)GetParent())->GetSelectedButtonAction();
  ASSERT( pbaToRemove != NULL);
  ((CDlgPlayerControls *)GetParent())->m_ctrlControls.RemoveButtonAction( *pbaToRemove);

  // refresh list of button actions
  ((CDlgPlayerControls *)GetParent())->FillActionsList();
}

void CActionsListControl::OnUpdateButtonActionEdit(EdCmdUI* pCmdUI) 
{
  // obtain selected button action
  CButtonAction *pbaToEdit = ((CDlgPlayerControls *)GetParent())->GetSelectedButtonAction();
  pCmdUI->Enable( pbaToEdit != NULL);
}

void CActionsListControl::OnUpdateButtonActionRemove(EdCmdUI* pCmdUI) 
{
  // obtain selected button action
  CButtonAction *pbaToEdit = ((CDlgPlayerControls *)GetParent())->GetSelectedButtonAction();
  pCmdUI->Enable( pbaToEdit != NULL);
}
