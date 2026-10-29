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

// DropDown.cpp : implementation file
//

#include "StdH.h"
#include "SeriousSkaStudio.h"
#include "DropDown.h"



/////////////////////////////////////////////////////////////////////////////
// CDropDown

CDropDown::CDropDown()
{
  m_pInt = NULL;
  m_bSetID = FALSE;
}

void CDropDown::Create(wxWindow *pwndParent)
{
  m_hWnd = new wxChoice(pwndParent, wxID_ANY);
  m_hWnd->Bind(wxEVT_CHOICE, [this](wxCommandEvent &ev) { OnSelendok(); });
}

void CDropDown::SetDataPtr(INDEX *pInt)
{
  m_pInt = pInt;
}

void CDropDown::RememberIDs()
{
  m_bSetID = TRUE;
}


/////////////////////////////////////////////////////////////////////////////
// CDropDown message handlers

void CDropDown::OnSelendok() 
{
  theApp.NotificationMessage(m_strID);
  CTString str = GetLBText(GetCurSel());
  CSeriousSkaStudioDoc *pDoc = theApp.GetDocument();
  if(pDoc == NULL) return;
  // set ID of selected item
  if(m_bSetID)
  {
    theApp.m_dlgBarTreeView->ChangeTextureOnSelectedSurfaces(m_strID,str);
    pDoc->MarkAsChanged();
    return;
  }
  else
  {
    INDEX iIndex = GetCurSel();
    pDoc->MarkAsChanged();
    theApp.m_dlgBarTreeView->ChangeTextureCoordsOnSelectedSurfaces(m_strID,iIndex);
  }
}
