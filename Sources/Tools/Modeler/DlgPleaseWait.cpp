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

// DlgPleaseWait.cpp : implementation file
//

#include "StdH.h"


/////////////////////////////////////////////////////////////////////////////
// CDlgPleaseWait dialog


CDlgPleaseWait::CDlgPleaseWait( const CTString &strMessage, const CTString &strArgument,
                                CWnd* pParent /*= NULL*/)
	            : CEdDialog("IDD_PLEASE_WAIT", pParent)
{
	//m_Message = _T("");
	//m_MessageArgument = _T("");
  m_Message = strMessage;
  m_MessageArgument = strArgument;
}


void CDlgPleaseWait::DoDataExchange(CDataExchange* pDX)
{
	DDX_Text(pDX, IDC_MESSAGE_ARGUMENT_T, m_MessageArgument);
	DDX_Text(pDX, IDC_MESSAGE_T, m_Message);
}


ED_BEGIN_COMMANDS(CDlgPleaseWait)
		// NOTE: the ClassWizard will add message map macros here
ED_END_COMMANDS()

/////////////////////////////////////////////////////////////////////////////
// CDlgPleaseWait message handlers
