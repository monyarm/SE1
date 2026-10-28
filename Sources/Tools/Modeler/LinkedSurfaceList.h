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

#ifndef LINKEDSURFACELIST_H
#define LINKEDSURFACELIST_H 1

// The surfaces of the linked surfaces dialog: a double click keeps only that one and
// closes the dialog, Z cancels it. DDX_Control puts it in its placeholder's place.
class CLinkedSurfaceList : public wxCheckListBox
{
public:
  CEdDialog *m_pdlgParentDialog = NULL;
  bool Attach( wxWindow *pwndDialog, const char *strName);
  void SetCheck( int iItem, int iCheck) { Check( iItem, iCheck != 0); }
  int GetCheck( int iItem) const { return IsChecked( iItem) ? 1 : 0; }
  int AddString( const char *str) { return Append( EdWx(str)); }
  void SetItemData( int iItem, DWORD_PTR ulData) { SetClientData( iItem, (void *)ulData); }
  DWORD_PTR GetItemData( int iItem) { return (DWORD_PTR)GetClientData( iItem); }
};
void EdDDX_Control(CEdDataExchange *pDX, const char *strId, CLinkedSurfaceList &list);

#endif // LINKEDSURFACELIST_H
