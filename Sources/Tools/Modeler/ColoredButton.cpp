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

COLOR _colColorClipboard = 0xFFFFFFFF;

CColoredButton::CColoredButton()
{
  m_colColor = 0xFFFFFFFF;
  m_colLastColor = 0x00000000;
  m_ptPickerType = PT_MFC;
  m_pwndParentDialog = NULL;
  m_bMixedColor = FALSE;
  m_dx = m_dy = 0;
  m_iColorIndex = m_iComponentIndex = -1;
  ColorToComponents();
}

ED_BEGIN_COMMANDS(CColoredButton)
	ED_COMMAND(ID_COPY_COLOR, OnCopyColor)
	ED_COMMAND(ID_PASTE_COLOR, OnPasteColor)
	ED_COMMAND(ID_NUMERIC_ALPHA, OnNumericAlpha)
ED_END_COMMANDS()

void CColoredButton::SetColor(COLOR clrNew)
{
  m_colColor = clrNew;
  m_bMixedColor = FALSE;
  if( IsAttached()) Refresh( false);
}

void CColoredButton::ColorToComponents(void)
{
  if( m_colColor == m_colLastColor) return;
  UBYTE ubR, ubG, ubB;
  UBYTE ubH, ubS, ubV;
  ColorToRGB( m_colColor, ubR, ubG, ubB);
  ColorToHSV( m_colColor, ubH, ubS, ubV);
  m_ubComponents[0][0] = ubH;
  m_ubComponents[0][1] = ubS;
  m_ubComponents[0][2] = ubV;
  m_ubComponents[0][3] = (UBYTE) (m_colColor&255);
  m_ubComponents[1][0] = ubR;
  m_ubComponents[1][1] = ubG;
  m_ubComponents[1][2] = ubB;
  m_colLastColor = m_colColor;
}

// a field of the button, in sixths across and halves down
static wxRect FieldRect( const wxRect &rcButton, PIX dx, PIX dy, INDEX x, INDEX y, INDEX w, INDEX h)
{
  wxRect rc;
  rc.x = rcButton.x + dx*x;
  rc.width = w < 0 ? rcButton.GetRight()-2-rc.x : dx*w;
  rc.y = rcButton.y + dy*y;
  rc.height = dy*h;
  return rc;
}

void CColoredButton::DrawItem(wxDC &dc, const wxRect &rc)
{
  m_rectButton = rc;
  m_rectButton.y += 2;
  m_rectButton.height -= 4;
  m_dx = m_rectButton.width/6;
  m_dy = m_rectButton.height/2;
  FillSolidRect( dc, rc, 0x00c0c0c0);
  if( m_bMixedColor && IsEnabled())
  {
    dc.SetBrush( wxBrush( wxColour( 100, 100, 100), wxBRUSHSTYLE_BDIAGONAL_HATCH));
    dc.SetPen( *wxTRANSPARENT_PEN);
    dc.DrawRectangle( m_rectButton);
  }
  else
  {
    ColorToComponents();
    const UBYTE ubH = m_ubComponents[0][0], ubS = m_ubComponents[0][1], ubV = m_ubComponents[0][2], ubA = m_ubComponents[0][3];
    const UBYTE ubR = m_ubComponents[1][0], ubG = m_ubComponents[1][1], ubB = m_ubComponents[1][2];
    struct { COLOR col; INDEX x, y, w, h; } aFields[] = {
      { HSVToColor( ubH, 255, 255), 0, 0, 1, 1}, { HSVToColor( ubH, ubS, 255), 1, 0, 1, 1},
      { HSVToColor( ubH, 0, ubV), 2, 0, 1, 1}, { RGBToColor( ubA, ubA, ubA), 3, 0, 1, 2},
      { RGBToColor( ubR, 0, 0), 0, 1, 1, 1}, { RGBToColor( 0, ubG, 0), 1, 1, 1, 1},
      { RGBToColor( 0, 0, ubB), 2, 1, 1, 1}, { m_colColor, 4, 0, 2, 2},
    };
    for( const auto &f : aFields) {
      const wxRect rcField = FieldRect( m_rectButton, m_dx, m_dy, f.x, f.y, f.w, f.h);
      FillSolidRect( dc, rcField, IsEnabled() ? CLRF_CLR( f.col) : CLRF_CLR( 0xBBBBBBBB));
      DrawEdge( dc, rcField, EE_SUNKEN);
    }
  }
  DrawEdge( dc, rc, EE_BUMP);
  // the components as a tooltip
  SetToolTip( wxString::Format( "HSV=(%d,%d,%d),   RGB=(%d,%d,%d),    Alpha=%d",
    m_ubComponents[0][0], m_ubComponents[0][1], m_ubComponents[0][2],
    m_ubComponents[1][0], m_ubComponents[1][1], m_ubComponents[1][2], m_ubComponents[0][3]));
}

void CColoredButton::OnClicked()
{
  if( m_iColorIndex != -1) return;
  // the colour picker; alpha stays
  COLORREF TmpColor = CLRF_CLR( m_colColor);
  if( MyChooseColor( TmpColor, *GetParent()))
  {
    m_bMixedColor = FALSE;
    m_colColor = CLR_CLRF( TmpColor) | (m_colColor&0x000000FF);
    Refresh( false);
  }
  if( m_pwndParentDialog != NULL) m_pwndParentDialog->TransferDataFromWindow();
}

void CColoredButton::SetOverButtonInfo( wxPoint point)
{
  static const struct { INDEX x, y, w, h, iColor, iComponent; } aFields[] = {
    {0, 0, 1, 1, 0, 0}, {1, 0, 1, 1, 0, 1}, {2, 0, 1, 1, 0, 2}, {3, 0, 1, 2, 0, 3},
    {0, 1, 1, 1, 1, 0}, {1, 1, 1, 1, 1, 1}, {2, 1, 1, 1, 1, 2}, {4, 0, 2, 2, -1, -1},
  };
  for( const auto &f : aFields) {
    if( FieldRect( m_rectButton, m_dx, m_dy, f.x, f.y, f.w, f.h).Contains( point)) {
      m_iColorIndex = f.iColor;
      m_iComponentIndex = f.iComponent;
    }
  }
}

// a press on a component starts dragging it; the mouse's sideways moves change it
void CColoredButton::OnLButtonDown(UINT nFlags, wxPoint point)
{
  SetOverButtonInfo( point);
  if( m_bMixedColor) m_iColorIndex = -1;
  m_bDragging = m_iColorIndex != -1;
  m_ptLast = point;
  if( m_bDragging) SetCursor( wxCursor( wxCURSOR_SIZEWE));
}

void CColoredButton::OnLButtonUp(UINT nFlags, wxPoint point)
{
  if( m_bDragging) SetCursor( wxNullCursor);
  m_bDragging = FALSE;
}

void CColoredButton::OnMouseMove(UINT nFlags, wxPoint point)
{
  if( !m_bDragging) SetOverButtonInfo( point);
  if( (m_iColorIndex != -1) && (nFlags & MK_LBUTTON) && m_bDragging)
  {
    ColorToComponents();
    SLONG slResult = m_ubComponents[ m_iColorIndex][m_iComponentIndex];
    slResult += point.x - m_ptLast.x;
    m_ptLast = point;
    slResult = Clamp( slResult, (SLONG)0, (SLONG)255);
    m_ubComponents[ m_iColorIndex][m_iComponentIndex] = UBYTE( slResult);
    COLOR colResult;
    if( m_iColorIndex == 0) {
      colResult = HSVToColor( m_ubComponents[0][0], m_ubComponents[0][1], m_ubComponents[0][2]);
      ColorToRGB(colResult, m_ubComponents[1][0], m_ubComponents[1][1], m_ubComponents[1][2]);
    } else {
      colResult = RGBToColor( m_ubComponents[1][0], m_ubComponents[1][1], m_ubComponents[1][2]);
      ColorToHSV(colResult, m_ubComponents[0][0], m_ubComponents[0][1], m_ubComponents[0][2]);
    }
    colResult |= m_ubComponents[0][3];
    m_colColor = colResult;
    m_colLastColor = colResult;
    m_bMixedColor = FALSE;
    Refresh( false);
    Update();
    if( m_pwndParentDialog != NULL) m_pwndParentDialog->TransferDataFromWindow();
  }
}

void CColoredButton::OnContextMenu(wxPoint point)
{
  wxMenuBar *pmb = wxXmlResource::Get()->LoadMenuBar( "IDR_COLOR_BUTTON");
  if( pmb == NULL) return;
  wxMenu *pmenu = pmb->Remove( 0);
  delete pmb;
  const int iId = GetPopupMenuSelectionFromUser( *pmenu, point);
  delete pmenu;
  if( iId != wxID_NONE) {
    wxCommandEvent ev( wxEVT_MENU, iId);
    EdHandle( ev);
  }
}

void CColoredButton::OnCopyColor()
{
  _colColorClipboard = m_colColor;
}

void CColoredButton::OnPasteColor()
{
  SetColor( _colColorClipboard);
  if( m_pwndParentDialog != NULL) m_pwndParentDialog->TransferDataFromWindow();
}

void CColoredButton::OnNumericAlpha()
{
  CDlgNumericAlpha dlgNumericAlpha( GetColor()&0xFF);
  if( dlgNumericAlpha.DoModal() == IDOK)
  {
    m_ubComponents[0][3] = dlgNumericAlpha.m_iAlpha;
    m_colColor &= 0xFFFFFF00;
    m_colColor |= (dlgNumericAlpha.m_iAlpha & 0xFF);
    m_colLastColor = m_colColor;
    Refresh( false);
    if( m_pwndParentDialog != NULL) m_pwndParentDialog->TransferDataFromWindow();
  }
}

void CColoredButton::OnLButtonDblClk(UINT nFlags, wxPoint point)
{
  OnNumericAlpha();
}
