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

void EdDDX_Control(CEdDataExchange *pDX, const char *strId, CCtrlEditBoolean &ctrl)
{
  if( ctrl.m_pCheck == NULL) ctrl.Attach( wxDynamicCast( pDX->Control( strId), wxCheckBox));
}

void CCtrlEditBoolean::Attach( wxCheckBox *pCheck)
{
  m_pCheck = pCheck;
  if( m_pCheck != NULL) m_pCheck->Bind( wxEVT_CHECKBOX, [this]( wxCommandEvent &ev) { OnClicked(); ev.Skip(); });
}

int CCtrlEditBoolean::GetCheck(void) const
{
  if( m_pCheck == NULL) return 0;
  if( m_pCheck->Is3State() && m_pCheck->Get3StateValue() == wxCHK_UNDETERMINED) return 2;
  return m_pCheck->GetValue() ? 1 : 0;
}

void CCtrlEditBoolean::SetCheck(int iCheck)
{
  if( m_pCheck == NULL) return;
  if( m_pCheck->Is3State()) m_pCheck->Set3StateValue( iCheck == 2 ? wxCHK_UNDETERMINED : iCheck ? wxCHK_CHECKED : wxCHK_UNCHECKED);
  else m_pCheck->SetValue( iCheck != 0);
}

void CCtrlEditBoolean::OnClicked()
{
  // don't do anything if document doesn't exist
  if( theApp.GetDocument() == NULL) return;
  // a three-state box working as a two-state one: the third state only shows
  if( GetCheck() == 2)
  {
    SetCheck( 0);
  }
  theApp.m_chGlobal.MarkChanged();
  // mark that document is changed
  theApp.GetDocument()->SetModifiedFlag( TRUE);
  // update dialog data (to reflect data change)
  if( m_pDialog != NULL) m_pDialog->TransferDataFromWindow();
}
