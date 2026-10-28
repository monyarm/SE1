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

CAnimComboBox::CAnimComboBox( wxWindow *pwndParent, wxWindowID id)
  : wxChoice( pwndParent, id, wxDefaultPosition, pwndParent->FromDIP( wxSize( 150, -1)))
{
  m_pvLastUpdatedView = NULL;
  Append( "None available");
  SetSelection( 0);
  Bind( wxEVT_CHOICE, &CAnimComboBox::OnSelchange, this);
}

BOOL CAnimComboBox::OnIdle(LONG lCount)
{
  CModelerView *pModelerView = CModelerView::GetActiveView();
  if( (pModelerView == NULL) && (m_pvLastUpdatedView != NULL) )
  {
    m_pvLastUpdatedView = NULL;
    Clear();
    Append( "None available");
    SetSelection( 0);
  }
  else if( (pModelerView != NULL) &&
           ( (m_pvLastUpdatedView != pModelerView) ||
             (pModelerView->m_ModelObject.GetAnim() != GetSelection())))
  {
    m_pvLastUpdatedView = pModelerView;
    CAnimInfo aiInfo;
    Clear();
    for( INDEX i=0; i<pModelerView->m_ModelObject.GetAnimsCt(); i++)
    {
      pModelerView->m_ModelObject.GetAnimInfo( i, aiInfo);
      Append( EdWx(aiInfo.ai_AnimName));
    }
    SetSelection( pModelerView->m_ModelObject.GetAnim());
  }
  return TRUE;
}

void CAnimComboBox::OnSelchange(wxCommandEvent &)
{
  CModelerView *pModelerView = CModelerView::GetActiveView();
  if( pModelerView != NULL) pModelerView->m_ModelObject.SetAnim( GetSelection());
}
