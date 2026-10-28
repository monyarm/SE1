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

BOOL CScriptDoc::OnOpenDocument(const CTFileName &fnm)
{
  SetPathName(fnm);
  try {
    CTFileStream strm;
    strm.Open_t(fnm);
    const SLONG slSize = strm.GetStreamSize();
    std::vector<char> ach(slSize + 1, 0);
    strm.Read_t(&ach[0], slSize);
    if (m_pView != NULL) {
      m_pView->SetText(EdWx(&ach[0]));
      m_pView->EmptyUndoBuffer();
      m_pView->SetSavePoint();
    }
  } catch (const char *strError) {
    EdMessageBox(EdWx(strError), wxOK|wxICON_ERROR);
    return FALSE;
  }
  SetModifiedFlag(FALSE);
  return TRUE;
}

BOOL CScriptDoc::OnSaveDocument(const CTFileName &fnm)
{
  try {
    const CTString strText = m_pView != NULL ? EdCT(m_pView->GetText()) : CTString("");
    CTFileStream strm;
    strm.Create_t(fnm);
    strm.Write_t((const char *)strText, strlen(strText));
  } catch (const char *strError) {
    EdMessageBox(EdWx(strError), wxOK|wxICON_ERROR);
    return FALSE;
  }
  if (m_pView != NULL) m_pView->SetSavePoint();
  SetModifiedFlag(FALSE);
  return TRUE;
}
