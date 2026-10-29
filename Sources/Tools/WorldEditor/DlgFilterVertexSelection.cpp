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

// DlgFilterVertexSelection.cpp : implementation file
//

#include "StdH.h"
#include "WorldEditor.h"
#include "DlgFilterVertexSelection.h"


/////////////////////////////////////////////////////////////////////////////
// CDlgFilterVertexSelection dialog


CDlgFilterVertexSelection::CDlgFilterVertexSelection(CWnd* pParent /*=NULL*/)
	: CEdDialog("IDD_FILTER_VERTEX_SELECTION", pParent)
{
	m_fMaxY = 0.0f;
	m_fMaxX = 0.0f;
	m_fMaxZ = 0.0f;
	m_fMinX = 0.0f;
	m_fMinY = 0.0f;
	m_fMinZ = 0.0f;

  m_fMinX =-100000.0f;
	m_fMinY =-100000.0f;
	m_fMinZ =-100000.0f;
	m_fMaxX = 100000.0f;
	m_fMaxY = 100000.0f;
	m_fMaxZ = 100000.0f;
}


void CDlgFilterVertexSelection::DoDataExchange(CDataExchange* pDX)
{
  CWorldEditorDoc* pDoc = theApp.GetActiveDocument();
  // if dialog is recieving data
  if( pDX->m_bSaveAndValidate == FALSE)
  {
  }
	DDX_Text(pDX, IDC_MAX_Y, m_fMaxY);
	DDX_Text(pDX, IDC_MAX_X, m_fMaxX);
	DDX_Text(pDX, IDC_MAX_Z, m_fMaxZ);
	DDX_Text(pDX, IDC_MIN_X, m_fMinX);
	DDX_Text(pDX, IDC_MIN_Y, m_fMinY);
	DDX_Text(pDX, IDC_MIN_Z, m_fMinZ);

  // if dialog is giving data
  if( pDX->m_bSaveAndValidate != FALSE)
  {
    CDynamicContainer<CBrushVertex> dcVertices;
    {FOREACHINDYNAMICCONTAINER( pDoc->m_selVertexSelection, CBrushVertex, itvtx)
    {
      dcVertices.Add( itvtx);
    }}

    // for each of the dynamic container
    {FOREACHINDYNAMICCONTAINER( dcVertices, CBrushVertex, itvtx)
    {
      BOOL bDeselect=FALSE;
      FLOAT3D vVtx=itvtx->bvx_vAbsolute;
      if(vVtx(1)<m_fMinX || vVtx(1)>m_fMaxX) bDeselect=TRUE;
      if(vVtx(2)<m_fMinY || vVtx(2)>m_fMaxY) bDeselect=TRUE;
      if(vVtx(3)<m_fMinZ || vVtx(3)>m_fMaxZ) bDeselect=TRUE;

      if( bDeselect)
      {
        pDoc->m_selVertexSelection.Deselect( *itvtx);
      }
    }}

    // refresh selection
    pDoc->m_chSelections.MarkChanged();
    pDoc->UpdateAllViews( NULL);
  }
}


ED_BEGIN_COMMANDS(CDlgFilterVertexSelection)
		// NOTE: the ClassWizard will add message map macros here
ED_END_COMMANDS()

/////////////////////////////////////////////////////////////////////////////
// CDlgFilterVertexSelection message handlers
