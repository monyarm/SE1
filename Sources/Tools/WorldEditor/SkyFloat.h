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

#include <EditorKit/EdSkyFloat.h>

// the WorldEditor's floats as %g; with a BOOL, an empty box is a selection whose
// values differ
inline void WedDDX_SkyFloat(CEdDataExchange *pDX, const char *strId, FLOAT &f) { EdDDX_SkyFloat(pDX, strId, f, "%g"); }
inline void WedDDX_SkyFloat(CEdDataExchange *pDX, const char *strId, FLOAT &f, BOOL &bValid) { EdDDX_SkyFloat(pDX, strId, f, "%g", &bValid); }
#define DDX_SkyFloat(pDX, id, ...) WedDDX_SkyFloat(pDX, #id, __VA_ARGS__)

#endif // SKYFLOAT_H
