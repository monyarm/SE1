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

#ifndef SE_INCL_WED_VIEWSPLITTER_H
#define SE_INCL_WED_VIEWSPLITTER_H

#include <functional>

// The child frame's views, in one to two rows and columns (what MFC's dynamic
// CSplitterWnd was to it): split at a pixel position, a new view comes from the
// factory; deleting a row or column destroys its views. The sashes between them can
// be dragged.
class CViewSplitter : public wxPanel
{
public:
  CViewSplitter(wxWindow *pwndParent, const std::function<wxWindow *(wxWindow *)> &fnNewView);
  int GetRowCount(void) const { return vs_ctRows; }
  int GetColumnCount(void) const { return vs_ctColumns; }
  // the view in that cell, or NULL
  wxWindow *GetPane(int iRow, int iColumn) const;
  void SplitColumn(int pixX);
  void SplitRow(int pixY);
  void DeleteColumn(int iColumn);
  void DeleteRow(int iRow);
  // the split positions, from 0 to 1 of the panel
  FLOAT GetColumnFraction(void) const { return vs_fX; }
  FLOAT GetRowFraction(void) const { return vs_fY; }
  void RecalcLayout(void);
private:
  std::function<wxWindow *(wxWindow *)> vs_fnNewView;
  wxWindow *vs_apwnd[2][2] = {{NULL, NULL}, {NULL, NULL}};
  int vs_ctRows = 1, vs_ctColumns = 1;
  FLOAT vs_fX = 0.5f, vs_fY = 0.5f;
  int vs_iDrag = 0;  // 1 column sash, 2 row sash, 3 both
  int Sash(void) const { return FromDIP(4); }
  int HitSash(const wxPoint &pt) const;
  void OnMouse(wxMouseEvent &ev);
};

#endif  /* include-once check. */
