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

#ifndef CTRLEDITBOOLEAN_H
#define CTRLEDITBOOLEAN_H 1

#include <EditorKit/EdCtrlEditBoolean.h>

// a check box of the info pages: a click marks the selection and the world changed
class CCtrlEditBoolean : public CEdCtrlEditBoolean
{
protected:
  bool CanChange(void) override;
  bool OnChanged(void) override;
};

#endif  // CTRLEDITBOOLEAN_H
