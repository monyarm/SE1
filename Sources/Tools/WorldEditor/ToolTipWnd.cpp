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

// ToolTipWnd.cpp : implementation file
//

#include "StdH.h"
#include "WorldEditor.h"
#include "ToolTipWnd.h"
#include <wx/settings.h>


/////////////////////////////////////////////////////////////////////////////
// CToolTipWnd

CStaticArray<PIX> _saPixLineHeights;
CToolTipWnd::CToolTipWnd(wxWindow *pwndParent)
  : wxPopupWindow(pwndParent, wxBORDER_SIMPLE)
{
  m_bManualControl = FALSE;
  m_pixManualX = m_pixManualY = 0;
  SetBackgroundStyle( wxBG_STYLE_PAINT);
  Bind( wxEVT_PAINT, [this]( wxPaintEvent &) { wxPaintDC dc( this); OnPaint( dc); });
  m_tmCheck.Bind( wxEVT_TIMER, [this]( wxTimerEvent &) { OnTimer(); });
}

CToolTipWnd::~CToolTipWnd()
{
  _saPixLineHeights.Clear();
}

ED_BEGIN_COMMANDS(CToolTipWnd)
ED_END_COMMANDS()


/////////////////////////////////////////////////////////////////////////////
// CToolTipWnd message handlers

CTString CToolTipWnd::GetLine(INDEX iLine)
{
  INDEX ctLines=0;

  const char *pText = (const char *) m_strText;
  while( *pText != 0)
  {
    if( iLine == ctLines)
    {
      char achrLine[1024];
      INDEX iChar = 0;
      while( (*pText != '\n') && (*pText != 0) )
      {
        achrLine[iChar] = *pText;
        iChar++;
        pText++;
      }
      achrLine[iChar] = 0;
      return CTString( achrLine);
    }

    if( *pText == '\n')
    {
      ctLines++;
    }
    pText++;
  }
  ctLines++;
  return CTString("Line not found !!!");
}

INDEX CToolTipWnd::GetLinesCount( void)
{
  INDEX ctLines=0;
  const char *pText = (const char *) m_strText;
  while( *pText != 0)
  {
    if( *pText == '\n')
    {
      ctLines++;
      if( *(pText+1) == 0) return ctLines;
    }
    pText++;
  }
  return ctLines+1;
}

void CToolTipWnd::ObtainTextSize(PIX &pixMaxWidth, PIX &pixMaxHeight) 
{
  wxClientDC dc( this);
  dc.SetFont( theApp.m_FixedFont);

  pixMaxWidth = 0;
  _saPixLineHeights.Clear();
  PIX pixStartY = 0;
  INDEX ctLines = GetLinesCount();
  _saPixLineHeights.New( ctLines);
  for(INDEX iLine = 0; iLine<ctLines; iLine++)
  {
    const wxSize size = dc.GetTextExtent( EdWx( GetLine(iLine)));
    if( size.x>pixMaxWidth)  pixMaxWidth = size.x;
    _saPixLineHeights[iLine] = pixStartY;
    pixStartY += size.y;
  }
  pixMaxHeight = pixStartY;
}

void CToolTipWnd::OnPaint(wxDC &dc) 
{
  dc.SetBackground( wxBrush( wxSystemSettings::GetColour( wxSYS_COLOUR_INFOBK)));
  dc.Clear();
  dc.SetTextForeground( wxSystemSettings::GetColour( wxSYS_COLOUR_INFOTEXT));
  dc.SetFont( theApp.m_FixedFont);
  
  INDEX ctLines = GetLinesCount();
  for(INDEX iLine = 0; iLine<ctLines && iLine<_saPixLineHeights.Count(); iLine++)
  {
    dc.DrawText( EdWx( GetLine(iLine)), 0, _saPixLineHeights[iLine]);
  }
}



void CToolTipWnd::SetupWindowSizeAndPosition(void)
{
  PIX pixWidth, pixHeight;
  ObtainTextSize( pixWidth, pixHeight);
  pixWidth+=2;
  pixHeight+=2;
  
  m_ptMouse = wxGetMousePosition();
	int iCursorX = 12;
	int iCursorY = 18;
  CRect rectWindow;
  rectWindow.left = m_ptMouse.x+iCursorX;
  rectWindow.top = m_ptMouse.y+iCursorY;

  if( m_bManualControl)
  {
    rectWindow.left = m_pixManualX;
    rectWindow.top = m_pixManualY;
  }

  rectWindow.right = rectWindow.left + pixWidth;
  rectWindow.bottom = rectWindow.top + pixHeight;
  
  // stay on the screen
  const wxRect rectScreen = CEdPopupCanvas::ScreenArea( GetParent());
	PIX pixScreenX = rectScreen.GetRight();
	PIX pixScreenY = rectScreen.GetBottom();
  if(rectWindow.bottom > pixScreenY)
  {
    rectWindow.top -= rectWindow.bottom-pixScreenY;
  }
  if(rectWindow.right > pixScreenX)
  {
    rectWindow.left -= rectWindow.right-pixScreenX;
  }
  SetSize( wxRect( rectWindow));

  // it goes when the mouse moves away (OnTimer)
  if( !m_bManualControl && !m_tmCheck.IsRunning())
  {
    m_tmCheck.Start( 10);
  }
}



void CToolTipWnd::ManualUpdate(void) 
{
  SetupWindowSizeAndPosition();
  Refresh( false);
}

void CToolTipWnd::ManualOff(void)
{
  CMainFrame *pMainFrame = theApp.m_pMainWnd;
  if( pMainFrame->m_pwndToolTip != NULL)
  {
    pMainFrame->m_pwndToolTip->Destroy();
    pMainFrame->m_pwndToolTip = NULL;
  }
}

void CToolTipWnd::OnTimer(void)
{
  ASSERT( m_bManualControl == FALSE);
  const wxPoint ptMouse = wxGetMousePosition();
  if( ((Abs(ptMouse.x-m_ptMouse.x)) > 2) ||
      ((Abs(ptMouse.y-m_ptMouse.y)) > 2) )
  {
    m_tmCheck.Stop();
    CMainFrame *pMainFrame = theApp.m_pMainWnd;
    if( pMainFrame->m_pwndToolTip == this) pMainFrame->m_pwndToolTip = NULL;
    Destroy();
  }
}
