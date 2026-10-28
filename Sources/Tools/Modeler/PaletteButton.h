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

#ifndef COLORS_PALLETE_BUTTON_H
#define COLORS_PALLETE_BUTTON_H 1

// a colour of the colouring palette: left picks it, right toggles it in the model's mask
class CPaletteButton : public CEdOwnerDrawButton
{
public:
  void DrawItem(wxDC &dc, const wxRect &rc) override;
	void OnLButtonDown(UINT nFlags, wxPoint point) override;
	void OnRButtonDown(UINT nFlags, wxPoint point) override;
};

#endif // COLORS_PALLETE_BUTTON_H
