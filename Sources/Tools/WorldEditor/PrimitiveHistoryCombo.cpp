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

// PrimitiveHistoryCombo.cpp : implementation file
//

#include "StdH.h"
#include "WorldEditor.h"
#include "PrimitiveHistoryCombo.h"
#include <wx/odcombo.h>


/////////////////////////////////////////////////////////////////////////////
// CPrimitiveHistoryCombo

CPrimitiveHistoryCombo::CPrimitiveHistoryCombo()
{
}

CPrimitiveHistoryCombo::~CPrimitiveHistoryCombo()
{
}


ED_BEGIN_COMMANDS(CPrimitiveHistoryCombo)
ED_END_COMMANDS()

namespace {
// the combo the dialog's placeholder becomes: its items draw as the old owner-drawn one did
class CHistoryComboBox : public wxOwnerDrawnComboBox {
public:
  CPrimitiveHistoryCombo *hcb_pCombo;
  CHistoryComboBox(wxWindow *pwndParent, CPrimitiveHistoryCombo *pCombo)
    : wxOwnerDrawnComboBox(pwndParent, wxID_ANY, "", wxDefaultPosition, wxDefaultSize, 0, NULL, wxCB_READONLY),
      hcb_pCombo(pCombo) {}
  void OnDrawItem(wxDC &dc, const wxRect &rc, int iItem, int iFlags) const override
  {
    if (iItem == wxNOT_FOUND) return;
    hcb_pCombo->DrawItem(dc, rc, iItem, (iFlags & wxODCB_PAINTING_SELECTED) != 0);
  }
  wxCoord OnMeasureItem(size_t iItem) const override { return FromDIP(18); }
  wxCoord OnMeasureItemWidth(size_t iItem) const override { return FromDIP(320); }
};
}

void CPrimitiveHistoryCombo::OnAttached(void)
{
  // the XRC's placeholder becomes the owner-drawn combo
  if( wxDynamicCast( m_hWnd, wxOwnerDrawnComboBox) == NULL)
  {
    wxWindow *pwndOld = m_hWnd;
    m_hWnd = EdReplaceControl( pwndOld, new CHistoryComboBox( pwndOld->GetParent(), this));
  }
  CEdMfcCtrl::OnAttached();
}

/////////////////////////////////////////////////////////////////////////////
// CPrimitiveHistoryCombo message handlers

void CPrimitiveHistoryCombo::DrawItem(wxDC &dc, const wxRect &rc, INDEX iItem, BOOL bSelected) 
{
  COLORREF clrfBcgColor;
  CEdOwnerDrawButton::EdEdge ulEdgeType;
  if( bSelected)
  {
    clrfBcgColor = CLRF_CLR( 0xDFDFFF00UL); 
    ulEdgeType = CEdOwnerDrawButton::EE_SUNKEN;
  }
  else
  {
    clrfBcgColor = CLRF_CLR( C_WHITE);
    ulEdgeType = CEdOwnerDrawButton::EE_RAISED;
  }
  
  CValuesForPrimitive *pVFP = (CValuesForPrimitive *) GetItemData( iItem);
  if( pVFP == NULL) return;

  CRect rectItem = rc;
  CEdOwnerDrawButton::FillSolidRect( dc, rc, clrfBcgColor);
  
  // polygon color
  CRect rectPolygon = rectItem;
  rectPolygon.top+=1;
  rectPolygon.bottom-=1;
  rectPolygon.left += 2;
  rectPolygon.right = rectPolygon.left+16;
  COLORREF clrfColor = CLRF_CLR( pVFP->vfp_colPolygonsColor);
  CEdOwnerDrawButton::FillSolidRect( dc, rectPolygon, clrfColor);

  // sector color
  CRect rectSector = rectPolygon;
  rectSector.left += 16;
  rectSector.right += 16;
  clrfColor = CLRF_CLR( pVFP->vfp_colSectorsColor);
  CEdOwnerDrawButton::FillSolidRect( dc, rectSector, clrfColor);

  CRect rectBorder = rectPolygon;
  rectBorder.right += 16;
  CEdOwnerDrawButton::DrawEdge( dc, rectBorder, ulEdgeType);

  // used for rendering from left to right
  PIX pixCursor = rectItem.left+38;
  
  const char *uiPrimitiveIconID = "IDR_ICON_CONUS";
  switch( pVFP->vfp_ptPrimitiveType)
  {
  case PT_CONUS:{       uiPrimitiveIconID = "IDR_ICON_CONUS"; break;}
  case PT_TORUS:{       uiPrimitiveIconID = "IDR_ICON_TORUS"; break;}
  case PT_STAIRCASES:
    {
    if( pVFP->vfp_bLinearStaircases) uiPrimitiveIconID = "IDR_ICON_LINEAR_STAIRCASES";
    else                             uiPrimitiveIconID = "IDR_ICON_SPIRAL_STAIRCASES"; 
    break;
    }
  case PT_SPHERE:{      uiPrimitiveIconID = "IDR_ICON_SPHERE"; break;}
  case PT_TERRAIN:{     uiPrimitiveIconID = "IDR_ICON_TERRAIN"; break;}
  }
  wxBitmap hPrimitiveIcon = WedIcon( uiPrimitiveIconID);
  dc.DrawBitmap( hPrimitiveIcon, pixCursor, rectItem.top);
  pixCursor += 22;

  const char *uiPrimitiveOperationID = "IDR_ICON_ADD";
  switch( pVFP->vfp_csgtCSGOperation)
  {
  case CSG_ADD: {             uiPrimitiveOperationID = "IDR_ICON_ADD"; break;}
  case CSG_ADD_REVERSE: {     uiPrimitiveOperationID = "IDR_ICON_ADD_REVERSE"; break;}
  case CSG_REMOVE:  {         uiPrimitiveOperationID = "IDR_ICON_REMOVE"; break;}
  case CSG_REMOVE_REVERSE:  { uiPrimitiveOperationID = "IDR_ICON_REMOVE_REVERSE"; break;}
  case CSG_SPLIT_SECTORS: {   uiPrimitiveOperationID = "IDR_ICON_SPLIT_SECTORS"; break;}
  case CSG_SPLIT_POLYGONS:  { uiPrimitiveOperationID = "IDR_ICON_SPLIT_POLYGONS"; break;}
  case CSG_JOIN_LAYERS: {     uiPrimitiveOperationID = "IDR_ICON_JOIN_LAYERS"; break;}
  }
  wxBitmap hOperationIcon = WedIcon( uiPrimitiveOperationID);
  dc.DrawBitmap( hOperationIcon, pixCursor, rectItem.top);
  pixCursor += 22;

  wxBitmap hRoomIcon;
  if( pVFP->vfp_bClosed) hRoomIcon = WedIcon( "IDR_ICON_ROOM");
  else                   hRoomIcon = WedIcon( "IDR_ICON_MATERIAL");
  dc.DrawBitmap( hRoomIcon, pixCursor, rectItem.top);
  pixCursor += 22;

  if( !pVFP->vfp_bOuter &&
      (pVFP->vfp_csgtCSGOperation != PT_SPHERE) &&
      (pVFP->vfp_csgtCSGOperation != PT_TERRAIN) )
  {
    wxBitmap hOuterIcon;
    hOuterIcon = WedIcon( "IDR_ICON_INNER");
    dc.DrawBitmap( hOuterIcon, pixCursor, rectItem.top);
    pixCursor += 22;
  }

  if( pVFP->vfp_ptPrimitiveType == PT_STAIRCASES)
  {
    wxBitmap hTopStairsIcon;
    if(      pVFP->vfp_iTopShape == 0) hTopStairsIcon = WedIcon( "IDR_ICON_TOP_STAIRS");
    else if( pVFP->vfp_iTopShape == 1) hTopStairsIcon = WedIcon( "IDR_ICON_TOP_SLOPE");
    else                               hTopStairsIcon = WedIcon( "IDR_ICON_TOP_CEILING");
    dc.DrawBitmap( hTopStairsIcon, pixCursor, rectItem.top);
    pixCursor += 22;

    wxBitmap hBottomStairsIcon;
    if(      pVFP->vfp_iTopShape == 0) hBottomStairsIcon = WedIcon( "IDR_ICON_BOTTOM_STAIRS");
    else if( pVFP->vfp_iTopShape == 1) hBottomStairsIcon = WedIcon( "IDR_ICON_BOTTOM_SLOPE");
    else                               hBottomStairsIcon = WedIcon( "IDR_ICON_BOTTOM_FLOOR");
    dc.DrawBitmap( hBottomStairsIcon, pixCursor, rectItem.top);
    pixCursor += 22;
  }

  // obtain text of drawing item
  CString strText;
  GetLBText( iItem, strText);
  dc.SetTextForeground( *wxBLACK);
  dc.DrawText( EdWx( strText), pixCursor, rectItem.top);
}
