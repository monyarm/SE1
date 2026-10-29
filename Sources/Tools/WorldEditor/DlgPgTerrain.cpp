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

// DlgPgTerrain.cpp : implementation file
//

#include "StdH.h"
#include "WorldEditor.h"
#include "DlgPgTerrain.h"


/////////////////////////////////////////////////////////////////////////////
// CDlgPgTerrain property page
CDlgPgTerrain::CDlgPgTerrain() : CEdPropertyPage("IDD_PG_TERRAIN")
{
		// NOTE: the ClassWizard will add member initialization here
}

CDlgPgTerrain::~CDlgPgTerrain()
{
}

void CDlgPgTerrain::DoDataExchange(CDataExchange* pDX)
{
		// NOTE: the ClassWizard will add DDX and DDV calls here
}


ED_BEGIN_COMMANDS(CDlgPgTerrain)
ED_END_COMMANDS()

/////////////////////////////////////////////////////////////////////////////
// CDlgPgTerrain message handlers

BOOL CDlgPgTerrain::OnIdle(LONG lCount)
{
  CWorldEditorDoc* pDoc = theApp.GetDocument();
  if( (pDoc == NULL) || !IsWindow(m_hWnd)) return FALSE;
  m_pwndTerrainInterface->OnIdle();
  return TRUE;
}


BOOL CDlgPgTerrain::OnInitDialog() 
{
  // create window for active default primitive texture
  m_pwndTerrainInterface = new CTerrainInterface( this);
  // it fills the page
  m_pwndTerrainInterface->SetSize( GetClientSize());
  Bind( wxEVT_SIZE, [this]( wxSizeEvent &ev) { m_pwndTerrainInterface->SetSize( GetClientSize()); ev.Skip(); });

	return TRUE;
}
