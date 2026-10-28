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

void CPatchPaletteButton::DrawItem(wxDC &dc, const wxRect &rc)
{
  CMainFrame *pMainFrame = theApp.m_pMainWnd;
  CModelerView *pModelerView = CModelerView::GetActiveMappingNormalView();
  FillSolidRect( dc, rc, 0x00aaaaaa);
  if( pModelerView == NULL)
  {
    DrawEdge( dc, rc, EE_RAISED);
    return;
  }
  INDEX iButtonNo = GetButtonIndex();
  ULONG ulCurrentMask = pModelerView->m_ModelObject.GetPatchesMask();
  CModelerDoc* pDoc = pModelerView->GetDocument();
  ULONG ulExistingMask = pDoc->m_emEditModel.GetExistingPatchesMask();
  const wxPoint ptIcon = FromDIP( wxPoint( 2, 2));
  CPatchPalette *pdlg = pMainFrame->m_dlgPatchesPalette;
  // this patch doesn't exist
  if( (ulExistingMask & (1UL << iButtonNo)) == 0)
  {
    DrawEdge( dc, rc, EE_RAISED);
  }
  // it exists but is not shown
  else if( (ulCurrentMask & (1UL << iButtonNo)) == 0)
  {
    dc.DrawBitmap( iButtonNo == pModelerView->m_iActivePatchBitIndex ? pdlg->m_PatchActiveIcon : pdlg->m_PatchExistIcon, ptIcon, true);
    DrawEdge( dc, rc, EE_RAISED);
  }
  // it is shown and active
  else if( iButtonNo == pModelerView->m_iActivePatchBitIndex)
  {
    dc.DrawBitmap( pdlg->m_PatchActiveIcon, ptIcon, true);
    DrawEdge( dc, rc, EE_SUNKEN);
  }
  // it is shown but not active
  else
  {
    dc.DrawBitmap( pdlg->m_PatchInactiveIcon, ptIcon, true);
    DrawEdge( dc, rc, EE_SUNKEN);
  }
}

void CPatchPaletteButton::OnLButtonDown(UINT nFlags, wxPoint point)
{
	INDEX iButtonNo = GetButtonIndex();
  CModelerView *pModelerView = CModelerView::GetActiveMappingNormalView();
  if( pModelerView == NULL) return;
  CModelerDoc* pDoc = pModelerView->GetDocument();
  ULONG ulExistingMask = pDoc->m_emEditModel.GetExistingPatchesMask();
  if( (ulExistingMask & (1UL << iButtonNo)) != 0)
  {
    pModelerView->m_iActivePatchBitIndex = iButtonNo;
    CMainFrame *pMainFrame = theApp.m_pMainWnd;
    pMainFrame->m_dlgPatchesPalette->UpdateData( FALSE);
    pMainFrame->m_dlgPatchesPalette->Refresh( false);
  }
}

void CPatchPaletteButton::OnRButtonDown(UINT nFlags, wxPoint point)
{
	INDEX iButtonNo = GetButtonIndex();
  CModelerView *pModelerView = CModelerView::GetActiveMappingNormalView();
  if( pModelerView == NULL) return;
  ULONG ulCurrentMask = pModelerView->m_ModelObject.GetPatchesMask();
  CModelerDoc* pDoc = pModelerView->GetDocument();
  ULONG ulExistingMask = pDoc->m_emEditModel.GetExistingPatchesMask();
  if( (ulExistingMask & (1UL << iButtonNo)) != 0)
  {
    if( (ulCurrentMask & (1UL << iButtonNo)) != 0)
      pModelerView->m_ModelObject.HidePatch( iButtonNo);
    else
      pModelerView->m_ModelObject.ShowPatch( iButtonNo);
    theApp.m_pMainWnd->m_dlgPatchesPalette->Refresh( false);
  }
}
