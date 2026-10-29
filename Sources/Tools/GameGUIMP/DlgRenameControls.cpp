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

// DlgRenameControls.cpp : implementation file
//

#include "StdH.h"


/////////////////////////////////////////////////////////////////////////////
// CDlgRenameControls dialog


CDlgRenameControls::CDlgRenameControls(CWnd* pParent /*=NULL*/)
	: CEdDialog("IDD_RENAME_CONTROLS", pParent)
{
	m_strName = _T("");
}


void CDlgRenameControls::DoDataExchange(CDataExchange* pDX)
{
	DDX_Text(pDX, IDC_EDIT_CONTROLS_NAME, m_strName);
}


ED_BEGIN_COMMANDS(CDlgRenameControls)
		// NOTE: the ClassWizard will add message map macros here
ED_END_COMMANDS()

/////////////////////////////////////////////////////////////////////////////
// CDlgRenameControls message handlers
