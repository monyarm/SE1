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

#ifndef TEXTURECOMBOBOX_H
#define TEXTURECOMBOBOX_H 1

// The skin chooser of the texture toolbar: the active document's working textures.
class CTextureComboBox : public wxChoice
{
public:
  CTextureComboBox( wxWindow *pwndParent, wxWindowID id);
  CTextureData *m_ptdSelectedTexture;
  BOOL OnIdle(LONG lCount);
  void OnSelchange(wxCommandEvent &ev);
};
#endif
