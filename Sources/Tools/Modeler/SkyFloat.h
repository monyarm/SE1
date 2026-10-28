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

#ifndef SKYFLOAT_H
#define SKYFLOAT_H 1

// a float in an edit box, three decimals; a lone "-" or an empty box keep the value
void EdDDX_SkyFloat(CDataExchange* pDX, const char *strId, float &fNumber);
#define DDX_SkyFloat(pDX, id, var) EdDDX_SkyFloat(pDX, #id, var)
BOOL FloatFromString(wxWindow* pWnd, float &fNumber);
void StringFromFloat(wxWindow* pWnd, float fNumber);

#endif // SKYFLOAT_H
