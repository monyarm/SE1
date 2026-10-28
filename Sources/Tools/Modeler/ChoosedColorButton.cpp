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

void CChoosedColorButton::DrawItem(wxDC &dc, const wxRect &rc)
{
  CModelerView *pModelerView = CModelerView::GetActiveView();
  if( pModelerView == NULL)
  {
    FillSolidRect( dc, rc, 0x00bbbbbb);
    dc.SetBrush( wxBrush( wxColour( 0x77, 0x77, 0x77), wxBRUSHSTYLE_CROSSDIAG_HATCH));
    dc.SetPen( *wxTRANSPARENT_PEN);
    dc.DrawRectangle( rc);
    dc.DrawLabel( "none", rc, wxALIGN_CENTER);
  }
  else
  {
    FillSolidRect( dc, rc, CLRF_CLR( PaletteColorValues[ pModelerView->m_iChoosedColor]));
  }
  DrawEdge( dc, rc, EE_RAISED);
}

void CChoosedColorButton::OnLButtonDown(UINT nFlags, wxPoint point)
{
  CModelerView *pModelerView = CModelerView::GetActiveView();
  if( pModelerView != NULL)
  {
    pModelerView->m_bOnColorMode = !pModelerView->m_bOnColorMode;
    theApp.m_pMainWnd->m_dlgPaletteDialog->UpdateData(FALSE);
  }
}
