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

// DlgTreeShortcuts.cpp : implementation file
//

#include "StdH.h"
#include "DlgTreeShortcuts.h"


/////////////////////////////////////////////////////////////////////////////
// CDlgTreeShortcuts dialog


CDlgTreeShortcuts::CDlgTreeShortcuts(CWnd* pParent /*=NULL*/)
	: CEdDialog("IDD_TREE_SHORTCUTS", pParent)
{
  m_iPressedShortcut = -1;
}


void CDlgTreeShortcuts::DoDataExchange(CDataExchange* pDX)
{
	CMainFrame *pMainFrame = theApp.m_pMainWnd;
  // if dialog is recieving data
  if(pDX->m_bSaveAndValidate == FALSE)
  {
    CTString astrShortcutNames[ DIRECTORY_SHORTCT_CT];
    // obtain tree shortcut names
    for( INDEX iShortcut=0;iShortcut<DIRECTORY_SHORTCT_CT; iShortcut++)
    {
      // obtain tree item
      INDEX iSubDirsCt;
      iSubDirsCt = pMainFrame->m_Browser.m_aiSubDirectoriesCt[ iShortcut];
      // get virtual directory item
      HTREEITEM pItem = pMainFrame->m_Browser.GetVirtualDirectoryItem( 
        pMainFrame->m_Browser.m_astrVTreeBuffer[iShortcut], iSubDirsCt);
      ASSERT( pItem != NULL);
      // obtain shortcut's virtual tree node
      CVirtualTreeNode *pvtnNode = 
        (CVirtualTreeNode *) pMainFrame->m_Browser.m_TreeCtrl->GetItemData( pItem);
      char achrShortcutIndex[ 16];
      sprintf( achrShortcutIndex, "%d.  ", iShortcut+1);
      // obtain full path name
      astrShortcutNames[ iShortcut] = achrShortcutIndex+theApp.GetNameForVirtualTreeNode( pvtnNode);
    }
    for(INDEX iCtrl=0; iCtrl<10; iCtrl++)
    {
      // set names to buttons
      EdCtl(EdGetDlgItem( CTString(0, "IDC_SHORTCUT%02d", iCtrl+1))).SetWindowText( astrShortcutNames[ iCtrl]);
    }
  }
}


ED_BEGIN_COMMANDS(CDlgTreeShortcuts)
		// NOTE: the ClassWizard will add message map macros here
  ED_COMMAND_RANGE("IDC_SHORTCUT0", 1, 9, OnTreeShortcutNo)
  ED_COMMAND(IDC_SHORTCUT10, OnTreeShortcut10)
ED_END_COMMANDS()

/////////////////////////////////////////////////////////////////////////////
// CDlgTreeShortcuts message handlers

BOOL CDlgTreeShortcuts::PreTranslateMessage(MSG* pMsg) 
{
  if( pMsg->message==WM_KEYDOWN)
  {
    if(pMsg->wParam == VK_RETURN)
    {
      pMsg->wParam = VK_SPACE;
    }
	  // if we caught key down message
    if( (pMsg->wParam!=VK_CONTROL) &&
        (pMsg->wParam!=VK_ESCAPE) &&
        (pMsg->wParam!=VK_TAB) &&
        (pMsg->wParam!=VK_UP) &&
        (pMsg->wParam!=VK_DOWN) &&
        (pMsg->wParam!='W') )
    {
      if( (pMsg->wParam>='0') && (pMsg->wParam<='9') )
      {
        // remap key ID to number 0-9
        if( pMsg->wParam == '0') m_iPressedShortcut = 9;
        else                     m_iPressedShortcut = pMsg->wParam-'1';
      }
      EndDialog( 0);
      return TRUE;
    }
    if( pMsg->wParam == 'W')
    {
      EndDialog( 0);
    }
  }
  return FALSE;
}

void CDlgTreeShortcuts::OnTreeShortcut10(void)
{
  OnTreeShortcutNo( 10);
}

void CDlgTreeShortcuts::OnTreeShortcutNo(INDEX iShortcut)
{
  m_iPressedShortcut = iShortcut-1;
  EndDialog( 0);
}

