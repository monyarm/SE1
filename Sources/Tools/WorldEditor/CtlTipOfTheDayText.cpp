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

// CtlTipOfTheDayText.cpp : implementation file
//

#include "StdH.h"
#include "WorldEditor.h"
#include "CtlTipOfTheDayText.h"


/////////////////////////////////////////////////////////////////////////////
// CCtlTipOfTheDayText

CCtlTipOfTheDayText::CCtlTipOfTheDayText()
{
}

CCtlTipOfTheDayText::~CCtlTipOfTheDayText()
{
}


/////////////////////////////////////////////////////////////////////////////
// CCtlTipOfTheDayText message handlers
void CCtlTipOfTheDayText::DrawItem(wxDC &dc, const wxRect &rc) 
{
  // calculate positions of the upper and left rectangle and separating line
  const int iy = rc.y + rc.height/4;
  wxRect rectUp( rc.x, rc.y, rc.width, iy-rc.y);
  wxRect rectDn( rc.x, iy, rc.width, rc.GetBottom()-iy);
  rectUp.Deflate( 5, 10);
  rectDn.Deflate( 5, 10);
  rectUp.Offset( 0, 5);
  rectDn.Offset( 0, 5);

  // draw white rectangle with sunken edge
  FillSolidRect( dc, rc, 0x00FFFFFF);
  DrawEdge( dc, rc, EE_SUNKEN);

  // draw separating line
  dc.SetPen( *wxGREY_PEN);
  dc.DrawLine( rc.x, iy, rc.GetRight(), iy);

  // print heading with big font
  dc.SetTextForeground( *wxBLACK);
  dc.SetFont( wxFont( wxFontInfo( 14.5).Family( wxFONTFAMILY_ROMAN).Bold()));
  dc.DrawLabel( "Did you know...", rectUp, wxALIGN_LEFT|wxALIGN_CENTER_VERTICAL);

  // print text with small font, wrapped
  dc.SetFont( wxFont( wxFontInfo( 10).Family( wxFONTFAMILY_SWISS)));
  wxString strWrapped, strLine;
  for( const wxString &strWord : wxSplit( EdWx( m_strTipText), ' ', 0)) {
    const wxString strTry = strLine.empty() ? strWord : strLine+" "+strWord;
    if( !strLine.empty() && dc.GetTextExtent( strTry).x > rectDn.width) {
      strWrapped += strLine+"\n";
      strLine = strWord;
    } else {
      strLine = strTry;
    }
  }
  strWrapped += strLine;
  dc.DrawLabel( strWrapped, rectDn, wxALIGN_LEFT|wxALIGN_TOP);
}
