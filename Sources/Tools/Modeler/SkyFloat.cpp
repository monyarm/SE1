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

void EdDDX_SkyFloat(CDataExchange* pDX, const char *strId, float &fNumber)
{
  wxWindow *pwnd = pDX->Control( strId);
  if( pwnd == NULL) return;
  if( pDX->m_bSaveAndValidate) FloatFromString( pwnd, fNumber);
  else StringFromFloat( pwnd, fNumber);
}

BOOL FloatFromString(wxWindow* pWnd, float &fNumber)
{
  wxTextEntry *pte = dynamic_cast<wxTextEntry *>( pWnd);
  if( pte == NULL) return FALSE;
  const CTString strText = EdCT( pte->GetValue());
  float fTmpNumber = fNumber;
  const INDEX iNumLen = strlen( strText);
  const INDEX iRetLen = sscanf( strText, "%f", &fTmpNumber);
  if( iRetLen == 1 || (iNumLen == 1 && ((const char *)strText)[0] == '-') || iNumLen == 0)
  {
    fNumber = fTmpNumber;
    return TRUE;
  }
  return FALSE;
}

void StringFromFloat(wxWindow* pWnd, float fNumber)
{
  wxTextEntry *pte = dynamic_cast<wxTextEntry *>( pWnd);
  const wxString str = wxString::Format( "%.3f", fNumber);
  if( pte != NULL && pte->GetValue() != str) pte->ChangeValue( str);
}
