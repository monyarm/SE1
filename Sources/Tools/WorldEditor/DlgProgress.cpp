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

// DlgProgress.cpp : implementation file
//

#include "StdH.h"
#include "WorldEditor.h"
#include "DlgProgress.h"


/////////////////////////////////////////////////////////////////////////////
// CDlgProgress dialog


CDlgProgress::CDlgProgress( CWnd* pParent /*=NULL*/, BOOL bCanCancel/*=FALSE*/)
	: CEdDialog("IDD_PROGRESS_DIALOG", pParent)
{
	m_strProgressMessage = _T("");

  m_bHasCancel = bCanCancel;
  m_bCancelPressed = FALSE;
}


void CDlgProgress::DoDataExchange(CDataExchange* pDX)
{
  if( m_bHasCancel)
  {
    EdCtl(GetDlgItem(IDCANCEL)).ShowWindow( SW_SHOW);
    EdCtl(GetDlgItem(IDCANCEL)).EnableWindow( TRUE);
  }
  else
  {
    EdCtl(GetDlgItem(IDCANCEL)).ShowWindow( SW_HIDE);
    EdCtl(GetDlgItem(IDCANCEL)).EnableWindow( FALSE);
  }
	DDX_Control(pDX, IDC_PROGRESS, m_ctrlProgres);
	DDX_Text(pDX, IDC_PROGRESS_MESSAGE, m_strProgressMessage);
}

void CDlgProgress::SetProgressMessageAndPosition( char *strProgressMessage, INDEX iCurrentPos)
{
  // set new message
  m_strProgressMessage = strProgressMessage;
  // set current progress state
  m_ctrlProgres.SetPos( iCurrentPos);
  UpdateData( FALSE);
}

ED_BEGIN_COMMANDS(CDlgProgress)
	ED_COMMAND(IDC_CANCEL, OnCancel)
ED_END_COMMANDS()

/////////////////////////////////////////////////////////////////////////////
// CDlgProgress message handlers

void CDlgProgress::OnCancel() 
{
  m_bCancelPressed = TRUE;
}
