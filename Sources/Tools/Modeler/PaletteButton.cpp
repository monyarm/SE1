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

void CPaletteButton::DrawItem(wxDC &dc, const wxRect &rc)
{
  CModelerView *pModelerView = CModelerView::GetActiveView();
  if( pModelerView == NULL)
  {
    FillSolidRect( dc, rc, 0x00aaaaaa);
    DrawEdge( dc, rc, EE_RAISED);
    return;
  }
  INDEX iButtonNo = GetButtonIndex();
  FillSolidRect( dc, rc, CLRF_CLR( PaletteColorValues[ iButtonNo]));
  ULONG ulMask = pModelerView->m_ModelObject.mo_ColorMask;
  DrawEdge( dc, rc, (ulMask & ((1L) << iButtonNo)) ? EE_SUNKEN : EE_RAISED);
}

void CPaletteButton::OnLButtonDown(UINT nFlags, wxPoint point)
{
	INDEX iClickedColor = GetButtonIndex();
  CModelerView *pModelerView = CModelerView::GetActiveView();
  if( pModelerView != NULL)
  {
    // clicked twice: change mode
    if( pModelerView->m_iChoosedColor == iClickedColor)
    {
      pModelerView->m_bOnColorMode = !pModelerView->m_bOnColorMode;
    }
    else
    {
      pModelerView->m_iChoosedColor = iClickedColor;
    }
    CMainFrame *pMainFrame = theApp.m_pMainWnd;
    pMainFrame->m_dlgPaletteDialog->m_ChoosedColorButton.Invalidate(FALSE);
    pMainFrame->m_dlgPaletteDialog->UpdateData(FALSE);
  }
}

void CPaletteButton::OnRButtonDown(UINT nFlags, wxPoint point)
{
	INDEX iClickedColor = GetButtonIndex();
  CModelerView *pModelerView = CModelerView::GetActiveView();
  if( (pModelerView != NULL) && (iClickedColor < 30))
  {
    ULONG ulMask = pModelerView->m_ModelObject.mo_ColorMask;
    ulMask = ulMask ^ ((1L) << iClickedColor);
    pModelerView->m_ModelObject.mo_ColorMask = ulMask;
    Invalidate( FALSE);
    pModelerView->Invalidate( FALSE);
  }
}
