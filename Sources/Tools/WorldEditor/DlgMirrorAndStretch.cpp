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

// DlgMirrorAndStretch.cpp : implementation file
//

#include "StdH.h"
#include "WorldEditor.h"
#include "DlgMirrorAndStretch.h"


/////////////////////////////////////////////////////////////////////////////
// CDlgMirrorAndStretch dialog


CDlgMirrorAndStretch::CDlgMirrorAndStretch(CWnd* pParent /*=NULL*/)
	: CEdDialog("IDD_MIRROR_AND_STRETCH", pParent)
{
	m_fStretch = 0.0f;
	m_iMirror = -1;
	
  m_fStretch = 1.0f;
	m_iMirror = 0;
}


void CDlgMirrorAndStretch::DoDataExchange(CDataExchange* pDX)
{
	DDX_Text(pDX, IDC_STRETCH, m_fStretch);
	DDX_Radio(pDX, IDC_MIRROR_NONE, m_iMirror);

  ASSERT(IsWindow(m_hWnd));
  SetWindowText(CString(m_strName));
}


ED_BEGIN_COMMANDS(CDlgMirrorAndStretch)
ED_END_COMMANDS()

/////////////////////////////////////////////////////////////////////////////
// CDlgMirrorAndStretch message handlers
