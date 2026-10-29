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

// DlgEditFloat.cpp : implementation file
//

#include "StdH.h"
#include "WorldEditor.h"
#include "DlgEditFloat.h"


/////////////////////////////////////////////////////////////////////////////
// CDlgEditFloat dialog


CDlgEditFloat::CDlgEditFloat(CWnd* pParent /*=NULL*/)
	: CEdDialog("IDD_EDIT_FLOAT", pParent)
{
	m_fEditFloat = 0.0f;
	m_strVarName = _T("");
  m_strTitle="Type new value";
}


void CDlgEditFloat::DoDataExchange(CDataExchange* pDX)
{
  // if dialog is receiving data
  if( pDX->m_bSaveAndValidate == FALSE)
  {
    if( IsWindow(m_hWnd)) 
    {
      SetWindowText(CString(m_strTitle));
    }
  }
	DDX_Text(pDX, IDC_EDIT_FLOAT, m_fEditFloat);
	DDX_Text(pDX, IDC_EDIT_FLOAT_T, m_strVarName);
}


ED_BEGIN_COMMANDS(CDlgEditFloat)
		// NOTE: the ClassWizard will add message map macros here
ED_END_COMMANDS()

/////////////////////////////////////////////////////////////////////////////
// CDlgEditFloat message handlers
