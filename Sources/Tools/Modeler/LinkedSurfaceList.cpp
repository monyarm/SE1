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

void EdDDX_Control(CEdDataExchange *pDX, const char *strId, CLinkedSurfaceList &list)
{
  if( list.GetHandle() == NULL) list.Attach( pDX->m_pDlgWnd, strId);
}

bool CLinkedSurfaceList::Attach( wxWindow *pwndDialog, const char *strName)
{
  if( !Create( pwndDialog, EdCommandId( strName))) return false;
  Bind( wxEVT_LEFT_DCLICK, [this]( wxMouseEvent &ev) {
    const int iHit = HitTest( ev.GetPosition());
    for( unsigned iItem=0; iItem<GetCount(); iItem++) Check( iItem, (int)iItem == iHit);
    if( m_pdlgParentDialog != NULL)
    {
      m_pdlgParentDialog->UpdateData( TRUE);
      m_pdlgParentDialog->EndDialog( IDOK);
    }
  });
  Bind( wxEVT_KEY_DOWN, [this]( wxKeyEvent &ev) {
    if( (ev.GetKeyCode() == 'Z' || ev.GetKeyCode() == 'z') && m_pdlgParentDialog != NULL) {
      m_pdlgParentDialog->EndDialog( IDCANCEL);
      return;
    }
    ev.Skip();
  });
  return wxXmlResource::Get()->AttachUnknownControl( strName, this, pwndDialog);
}
