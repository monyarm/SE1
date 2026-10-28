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

// DlgAutoMipModeling.cpp : implementation file
//

#include "StdH.h"


/////////////////////////////////////////////////////////////////////////////
// CDlgAutoMipModeling dialog


CDlgAutoMipModeling::CDlgAutoMipModeling(CWnd* pParent /*=NULL*/)
	: CEdDialog("IDD_AUTO_MIP_MODELING", pParent)
{
	m_iVerticesToRemove = 0;
	m_iSurfacePreservingFactor = 0;

  m_iVerticesToRemove = theApp.GetProfileInt( "Modeler prefs", "Auto mip modeling vertex removal rate", 10);
  m_iSurfacePreservingFactor = theApp.GetProfileInt( "Modeler prefs", "Surface preserving factor", 30);
}


void CDlgAutoMipModeling::DoDataExchange(CDataExchange* pDX)
{
	DDX_Text(pDX, IDC_VERTICES_TO_REMOVE, m_iVerticesToRemove);
	DDV_MinMaxInt(pDX, m_iVerticesToRemove, 1, 32767);
	DDX_Text(pDX, IDC_SURFACE_PRESERVING_FACTOR, m_iSurfacePreservingFactor);
	DDV_MinMaxInt(pDX, m_iSurfacePreservingFactor, 1, 99);

  // if dialog gives data
  if( pDX->m_bSaveAndValidate)
  {
    theApp.WriteProfileInt( "Modeler prefs", "Auto mip modeling vertex removal rate", m_iVerticesToRemove);
    theApp.WriteProfileInt( "Modeler prefs", "Surface preserving factor", m_iSurfacePreservingFactor);
  }
}


ED_BEGIN_COMMANDS(CDlgAutoMipModeling)
		// NOTE: the ClassWizard will add message map macros here
ED_END_COMMANDS()

/////////////////////////////////////////////////////////////////////////////
// CDlgAutoMipModeling message handlers
