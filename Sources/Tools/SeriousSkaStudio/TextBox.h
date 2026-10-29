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

#ifndef SE_INCL_SKA_TEXTBOX_H
#define SE_INCL_SKA_TEXTBOX_H

// A number or name of the tree bar's panels: Enter applies it to what the tree
// has selected (ValueChanged picks the property by the control's ID).
class CTextBox : public CEdCtrl
{
public:
  CTextBox();
  // takes the panel's edit of that name; iID is its resource.h number
  void Attach(wxWindow *pwndPanel, const char *strName, INDEX iID);
  // a new edit (a shader's float), with that number
  void Create(wxWindow *pwndParent, INDEX iID);
  void ValueChanged();
  CTString m_strID; // ID of control (base float)
  INDEX m_iCtrlID;
  void SetDataPtr(FLOAT *pFloat);
private:
  void Bind(void);
};

#define SubclassDlgItem(id, pdlg) Attach((pdlg)->EdGetDlgItem(#id), #id, id)

#endif  /* include-once check. */
