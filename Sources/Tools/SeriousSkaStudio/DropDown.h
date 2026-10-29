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

#ifndef SE_INCL_SKA_DROPDOWN_H
#define SE_INCL_SKA_DROPDOWN_H

// A shader's texture or UV map: choosing one sets it on the selected surfaces.
class CDropDown : public CEdCtrl
{
public:
  CDropDown();
  void Create(wxWindow *pwndParent);
  void SetDataPtr(INDEX *pID);
  CTString m_strID; // ID of control (base texture)
  void RememberIDs();
  INDEX *m_pInt;  // pointing to index to change
  BOOL m_bSetID;  // is pointer pointion to ID or index in list
protected:
  void OnSelendok();
};

#endif  /* include-once check. */
