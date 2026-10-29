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

// DlgComment.cpp : implementation file
//

#include "StdH.h"
#include "WorldEditor.h"
#include "DlgComment.h"


/////////////////////////////////////////////////////////////////////////////
// CDlgComment dialog


CDlgComment::CDlgComment(CWnd* pParent /*=NULL*/)
	: CEdDialog("IDD_COMMENT", pParent)
{
	m_strComment = _T("");
}


void CDlgComment::DoDataExchange(CDataExchange* pDX)
{
	DDX_Text(pDX, IDC_COMMENT, m_strComment);
}


ED_BEGIN_COMMANDS(CDlgComment)
		// NOTE: the ClassWizard will add message map macros here
ED_END_COMMANDS()

/////////////////////////////////////////////////////////////////////////////
// CDlgComment message handlers
