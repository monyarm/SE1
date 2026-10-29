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

#ifndef SE_INCL_SKA_CHECKBOX_H
#define SE_INCL_SKA_CHECKBOX_H

// A shader's flag: a click sets it on the selected surfaces.
class CCheckBox : public CEdCtrl
{
public:
  CCheckBox();
  void Create(wxWindow *pwndParent, const char *strLabel);
  void SetIndex(INDEX iFlagIndex, ULONG ulFlags);
  CTString m_strID;  // ID of control
  INDEX    m_iIndex; // Index of flag in ulong
protected:
  void OnClicked();
};

#endif  /* include-once check. */
