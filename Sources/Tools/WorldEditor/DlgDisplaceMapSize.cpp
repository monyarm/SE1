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

// DlgDisplaceMapSize.cpp : implementation file
//

#include "StdH.h"
#include "WorldEditor.h"


/////////////////////////////////////////////////////////////////////////////
// CDlgDisplaceMapSize dialog


CDlgDisplaceMapSize::CDlgDisplaceMapSize(CWnd* pParent /*=NULL*/)
	: CEdDialog("IDD_DISPLACE_MAP_SIZE", pParent)
{
	m_pixWidth = 0;
	m_pixHeight = 0;
	m_bMidPixSample = FALSE;
	m_bHighResolution = FALSE;

  m_pixWidth = 33;
	m_pixHeight = 33;
}


void CDlgDisplaceMapSize::DoDataExchange(CDataExchange* pDX)
{
	DDX_Text(pDX, IDC_EDIT_DISPLACE_X_SIZE, m_pixWidth);
	DDV_MinMaxUInt(pDX, m_pixWidth, 1, 1024);
	DDX_Text(pDX, IDC_EDIT_DISPLACE_Y_SIZE, m_pixHeight);
	DDV_MinMaxUInt(pDX, m_pixHeight, 1, 1024);
	DDX_Check(pDX, IDC_EDIT_DISPLACE_MIDPIXELSAMPLING, m_bMidPixSample);
	DDX_Check(pDX, IDC_EDIT_DISPLACE_16BITRESOLUTION, m_bHighResolution);
}


ED_BEGIN_COMMANDS(CDlgDisplaceMapSize)
		// NOTE: the ClassWizard will add message map macros here
ED_END_COMMANDS()

/////////////////////////////////////////////////////////////////////////////
// CDlgDisplaceMapSize message handlers
