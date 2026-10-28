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


#include "StdH.h"

CStainsComboBox::CStainsComboBox( wxWindow *pwndParent, wxWindowID id)
  : wxChoice( pwndParent, id, wxDefaultPosition, pwndParent->FromDIP( wxSize( 150, -1)))
{
  Append( "None available");
  SetSelection( 0);
}

void CStainsComboBox::Refresh()
{
  Clear();
  if( !theApp.m_WorkingPatches.IsEmpty())
  {
    FOREACHINLIST( CWorkingPatch, wp_ListNode, theApp.m_WorkingPatches, it)
    {
      Append( EdWx(it->wp_FileName.FileName()));
    }
  }
  else
  {
    Append( "None available");
  }
  SetSelection( 0);
}
