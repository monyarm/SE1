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


#include "StdH.h"

CTextureComboBox::CTextureComboBox( wxWindow *pwndParent, wxWindowID id)
  : wxChoice( pwndParent, id, wxDefaultPosition, pwndParent->FromDIP( wxSize( 150, -1)))
{
  m_ptdSelectedTexture = NULL;
  Append( "None available");
  SetSelection( 0);
  Bind( wxEVT_CHOICE, &CTextureComboBox::OnSelchange, this);
}

BOOL CTextureComboBox::OnIdle(LONG lCount)
{
  CModelerView *pModelerView = CModelerView::GetActiveMappingNormalView();
  if( pModelerView == NULL)
  {
    if( m_ptdSelectedTexture != NULL)
    {
      Clear();
      Append( "None available");
      SetSelection( 0);
      m_ptdSelectedTexture = NULL;
    }
    return TRUE;
  }
  CModelerDoc *pDoc = pModelerView->GetDocument();
  INDEX ctTextures = pDoc->m_emEditModel.edm_WorkingSkins.Count();
  CTextureData *ptdActive = pModelerView->m_ptdiTextureDataInfo != NULL ? pModelerView->m_ptdiTextureDataInfo->tdi_TextureData : NULL;
  if( ((INDEX)GetCount() != ctTextures) || (ptdActive != m_ptdSelectedTexture) )
  {
    Clear();
    if( ctTextures == 0)
    {
      Append( "None available");
      SetSelection( 0);
      m_ptdSelectedTexture = NULL;
      return TRUE;
    }
    m_ptdSelectedTexture = ptdActive;
    INDEX iTexture=0;
    FOREACHINLIST( CTextureDataInfo, tdi_ListNode, pDoc->m_emEditModel.edm_WorkingSkins, it)
    {
      Append( EdWx(it->tdi_FileName.FileName()), &it.Current());
      if( pModelerView->m_ptdiTextureDataInfo == &it.Current()) SetSelection( iTexture);
      iTexture++;
    }
  }
  return TRUE;
}

void CTextureComboBox::OnSelchange(wxCommandEvent &)
{
  CModelerView *pModelerView = CModelerView::GetActiveView();
  if( pModelerView == NULL) return;
  int iSelectedTexture = GetSelection();
  if( iSelectedTexture != wxNOT_FOUND && GetClientData( iSelectedTexture) != NULL)
  {
    pModelerView->m_ptdiTextureDataInfo = (CTextureDataInfo *) GetClientData( iSelectedTexture);
    pModelerView->Refresh( false);
  }
}
