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

// DlgAutoDeltaCSG.cpp : implementation file
//

#include "StdH.h"
#include "WorldEditor.h"
#include "DlgAutoDeltaCSG.h"


/////////////////////////////////////////////////////////////////////////////
// CDlgAutoDeltaCSG dialog


CDlgAutoDeltaCSG::CDlgAutoDeltaCSG(CWnd* pParent /*=NULL*/)
	: CEdDialog("IDD_AUTO_DELTA_CSG", pParent)
{
	m_ctNumberOfClones = 0;
}


void CDlgAutoDeltaCSG::DoDataExchange(CDataExchange* pDX)
{
  // if dialog is receiving data
  if( pDX->m_bSaveAndValidate == FALSE)
  {
    // get last used number of CSG clones
    m_ctNumberOfClones = theApp.GetProfileInt("World editor", "Number of CSG clones", 2);
  }
	DDX_Text(pDX, IDC_NO_OF_CLONES, m_ctNumberOfClones);
	DDV_MinMaxUInt(pDX, m_ctNumberOfClones, 1, 100);
}


ED_BEGIN_COMMANDS(CDlgAutoDeltaCSG)
		// NOTE: the ClassWizard will add message map macros here
ED_END_COMMANDS()

/////////////////////////////////////////////////////////////////////////////
// CDlgAutoDeltaCSG message handlers
