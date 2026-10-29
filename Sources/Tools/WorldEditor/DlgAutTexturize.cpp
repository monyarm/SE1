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

// DlgAutTexturize.cpp : implementation file
//

#include "StdH.h"
#include "WorldEditor.h"
#include "DlgAutTexturize.h"


/////////////////////////////////////////////////////////////////////////////
// CDlgAutTexturize dialog


CDlgAutTexturize::CDlgAutTexturize(CWnd* pParent /*=NULL*/)
	: CEdDialog("IDD_AUTO_TEXTURIZE", pParent)
{
	m_bExpandEdges = FALSE;

  m_pixWidth=1;
  m_pixHeight=1;
}


void CDlgAutTexturize::DoDataExchange(CDataExchange* pDX)
{
  // if dialog is receiving data
  if( pDX->m_bSaveAndValidate == FALSE)
  {
    CWorldEditorDoc* pDoc = theApp.GetActiveDocument();
  	COLOR colOld=pDoc->m_woWorld.wo_colBackground;
    colOld=AfxGetApp()->GetProfileInt( "World editor", "Pretender bcg color", colOld);
    m_bExpandEdges=TRUE;
    m_bExpandEdges=AfxGetApp()->GetProfileInt( "World editor", "Auto expand edges", m_bExpandEdges);
    m_colBcg.SetColor(colOld);
    m_colBcg.SetPickerType( CColoredButton::PT_MFC);
  }
	DDX_Control(pDX, IDC_PRETENDER_TEXTURE_STYLE, m_ctrlPretenderTextureStyle);
	DDX_Control(pDX, ID_SECTOR_COLOR, m_colBcg);
	DDX_Control(pDX, IDC_PRETENDER_TEXTURE_SIZE, m_ctrPretenderTextureSize);
	DDX_Check(pDX, IDC_EXPAND_EDGES, m_bExpandEdges);

  // if dialog gives data
  if( pDX->m_bSaveAndValidate != FALSE)
  {
    INDEX iSelected=m_ctrPretenderTextureSize.GetCurSel();
	  if( iSelected==CB_ERR) return;
    m_pixWidth=1<<iSelected;
    m_pixHeight=1<<iSelected;
    COLOR colResult=m_colBcg.GetColor();
    AfxGetApp()->WriteProfileInt( "World editor", "Pretender bcg color", m_colBcg.GetColor());
    AfxGetApp()->WriteProfileInt( "World editor", "Pretender resolution", iSelected);
    AfxGetApp()->WriteProfileInt( "World editor", "Auto expand edges", m_bExpandEdges);
    
    m_iPretenderStyle=m_ctrlPretenderTextureStyle.GetCurSel();
    AfxGetApp()->WriteProfileInt( "World editor", "Pretender style", m_iPretenderStyle);
  }
}


ED_BEGIN_COMMANDS(CDlgAutTexturize)
ED_END_COMMANDS()

/////////////////////////////////////////////////////////////////////////////
// CDlgAutTexturize message handlers

BOOL CDlgAutTexturize::OnInitDialog() 
{
	m_ctrPretenderTextureSize.ResetContent();
  // add all available frictions
  for(INDEX iW=0; iW<10; iW++)
  {
    CTString strSize;
    strSize.PrintF("%dx%d pixels", 1<<iW, 1<<iW);
    m_ctrPretenderTextureSize.AddString( CString(strSize));
  }
  INDEX iSelected=6;
  iSelected=AfxGetApp()->GetProfileInt( "World editor", "Pretender resolution", iSelected);
  m_ctrPretenderTextureSize.SetCurSel(iSelected);

	m_ctrlPretenderTextureStyle.ResetContent();
  m_ctrlPretenderTextureStyle.AddString( "Front view only");
  m_ctrlPretenderTextureStyle.AddString( "Cylindrical view (FRBL)");
  m_ctrlPretenderTextureStyle.AddString( "Boxed view (FRBLUD)");
  iSelected=1;
  iSelected=AfxGetApp()->GetProfileInt( "World editor", "Pretender style", iSelected);
  m_ctrlPretenderTextureStyle.SetCurSel(iSelected);
	return TRUE;
}
