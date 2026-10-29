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

// CustomComboWnd.cpp : implementation file
//

#include "StdH.h"
#include "WorldEditor.h"
#include "CustomComboWnd.h"



#define SPACING_H PIX(4)
#define SPACING_V PIX(4)
/*
#define COLOR_UNDER_MOUSE (C_GRAY|CT_OPAQUE)
#define COLOR_SELECTED (C_vdRED|CT_OPAQUE)
#define COLOR_SELECTED_UNDER_MOUSE (C_RED|CT_OPAQUE)
*/

#define COLOR_UNDER_MOUSE (C_RED|CT_OPAQUE)
#define COLOR_SELECTED (C_mdGRAY|CT_OPAQUE)
#define COLOR_SELECTED_UNDER_MOUSE (C_RED|CT_OPAQUE)

/////////////////////////////////////////////////////////////////////////////
// CCustomComboWnd

CCustomComboWnd::CCustomComboWnd(void)
  : CEdPopupCanvas(theApp.m_pMainWnd)
{
  m_pfResult=NULL;
  m_pOnSelect=NULL;
  m_pDrawPort = NULL;
  m_pViewPort = NULL;
  // mark that timer is not yet started
  m_iTimerID = -1;
}

PIX GetFixedTextWidth( const CTString &strText, CFontData *pfd)
{
  return strText.Length()*pfd->fd_pixCharWidth;
}

PIX GetFixedTextHeight( CFontData *pfd)
{
  return pfd->fd_pixCharHeight;
}

void CCustomComboWnd::GetComboLineSize(PIX &pixMaxWidth, PIX &pixMaxHeight)
{
  pixMaxWidth=0;
  pixMaxHeight=GetFixedTextHeight(_pfdConsoleFont)+SPACING_V;
  FOREACHINDYNAMICCONTAINER(m_dcComboLines, CComboLine, itcl)
  {
    CComboLine &cl=*itcl;
    PIX pixIconW=cl.cl_boxIcon.Max()(1)-cl.cl_boxIcon.Min()(1);
    PIX pixIconH=cl.cl_boxIcon.Max()(2)-cl.cl_boxIcon.Min()(2);
    PIX pixLineWidth=GetFixedTextWidth(cl.cl_strText, _pfdConsoleFont)+pixIconW;
    pixMaxWidth=Max(pixMaxWidth,pixLineWidth+SPACING_H);
    pixMaxHeight=Max(pixMaxHeight,pixIconH+SPACING_V);
  }
}

CCustomComboWnd::~CCustomComboWnd()
{
  if( m_pViewPort != NULL)
  {
    m_pViewPort = NULL;
  }
}

#define LINES_PER_X 1
#define LINES_PER_Y 10
#define CLIENT_BORDER 2

PIXaabbox2D CCustomComboWnd::GetLineBBox( INDEX iLine)
{
  PIX pixWidth, pixHeight;
  GetComboLineSize(pixWidth, pixHeight);
  // return calculated box
  return PIXaabbox2D( PIX2D(0, pixHeight*iLine), PIX2D(pixWidth, pixHeight*(iLine+1)-1) );
}

ED_BEGIN_COMMANDS(CCustomComboWnd)
	// ED_WM ON_WM_PAINT()
	// ED_WM ON_WM_KILLFOCUS()
	// ED_WM ON_WM_LBUTTONDOWN()
	// ED_WM ON_WM_MOUSEMOVE()
	// ED_WM ON_WM_DESTROY()
	// ED_WM ON_WM_TIMER()
	// ED_WM ON_WM_LBUTTONUP()
ED_END_COMMANDS()


/////////////////////////////////////////////////////////////////////////////
// CCustomComboWnd message handlers

void CCustomComboWnd::OnPaint() 
{

  if( m_iTimerID == -1)
  {
    m_iTimerID = (int) SetTimer( 1, 10, NULL);
  }

  // the mouse in the drawable's pixels
  const CPoint ptMouse = wxWindow::ScreenToClient( wxGetMousePosition())*GetContentScaleFactor();

  // if there is a valid drawport, and the drawport can be locked
  if( (m_pDrawPort != NULL) && (m_pDrawPort->Lock()) )
  {
    CWorldEditorView *pWorldEditorView = theApp.GetActiveView();
    ASSERT( pWorldEditorView != NULL);
    // clear background
    m_pDrawPort->Fill( C_vdGRAY|CT_OPAQUE);
    // erase z-buffer
    m_pDrawPort->FillZBuffer(ZBUF_BACK);
    // for all lines
    for( INDEX iLine=0; iLine<m_dcComboLines.Count(); iLine++)
    {
      // get current line's box in pixels inside window
      PIXaabbox2D boxLine = GetLineBBox( iLine);
      PIX2D pixMin=boxLine.Min();
      PIX2D pixMax=boxLine.Max();
      pixMax(1)-=1;
      pixMax(2)-=1;
      PIXaabbox2D boxLineDecreased=PIXaabbox2D(pixMin,pixMax);

      PIXaabbox2D boxPoint( PIX2D( ptMouse.x, ptMouse.y), PIX2D(ptMouse.x, ptMouse.y) );
      BOOL bUnderMouse=(boxLine & boxPoint) == boxPoint;
      BOOL bSelected=(m_pfResult!=NULL && iLine==*m_pfResult);

      COLOR colFill=C_BLACK|CT_TRANSPARENT;
      if(bUnderMouse&&bSelected)  colFill=COLOR_SELECTED_UNDER_MOUSE;
      else if(bUnderMouse)        colFill=COLOR_UNDER_MOUSE;
      else if(bSelected)          colFill=COLOR_SELECTED;
      
      RenderOneLine( iLine, boxLineDecreased, m_pDrawPort, colFill);
    }

    m_pDrawPort->DrawBorder( 0,0, m_pDrawPort->GetWidth(),m_pDrawPort->GetHeight(), C_mdGRAY|CT_OPAQUE);
    // unlock the drawport
    m_pDrawPort->Unlock();

    // if there is a valid viewport
    if (m_pViewPort!=NULL)
    {
      m_pViewPort->SwapBuffers();
    }
  }
}

BOOL CCustomComboWnd::Initialize(FLOAT *pfResult, void (*pOnSelect)(INDEX iSelected), 
                                 PIX pixX, PIX pixY, BOOL bDown/*=FALSE*/)
{
  m_pfResult=pfResult;
  m_pOnSelect=pOnSelect;
  // calculate window's size (pixX, pixY are on the screen)
  PIX pixWidth, pixHeight;
  GetComboLineSize(pixWidth, pixHeight);
  pixHeight=pixHeight*m_dcComboLines.Count()-1;
  const double dScale = GetContentScaleFactor();
  const wxSize sz( pixWidth/dScale, pixHeight/dScale);
  Popup( wxPoint( pixX, bDown ? pixY : pixY-sz.y), sz);
  m_iTimerID = SetTimer( 1, 100);
  return TRUE;
}

INDEX CCustomComboWnd::InsertItem(CTString strText, CTFileName fnmIcons/*=""*/, MEXaabbox2D boxIcon/*=dummy box*/)
{
  CComboLine *pcl=new(CComboLine);
  pcl->cl_fnmTexture=fnmIcons;
  pcl->cl_boxIcon=boxIcon;
  pcl->cl_strText=strText;
  m_dcComboLines.Add(pcl);
  INDEX iCount=m_dcComboLines.Count();
  pcl->cl_ulValue=iCount-1;
  pcl->cl_colText=C_YELLOW|CT_OPAQUE;
  return iCount-1;
}

void CCustomComboWnd::SetItemValue(INDEX iItem, ULONG ulValue)
{
  m_dcComboLines[iItem].cl_ulValue=ulValue;
}

void CCustomComboWnd::SetItemColor(INDEX iItem, COLOR col)
{
  m_dcComboLines[iItem].cl_colText=col;
}

void CCustomComboWnd::RenderOneLine( INDEX iLine, PIXaabbox2D rectLine, CDrawPort *pdp, COLOR colFill)
{
  CComboLine &cl=m_dcComboLines[iLine];
  pdp->Fill(rectLine.Min()(1)-1, rectLine.Min()(2)-1, 
                          rectLine.Max()(1)-rectLine.Min()(1)+1, rectLine.Max()(2)-rectLine.Min()(2)+1,
                          colFill);
  if(cl.cl_fnmTexture!="")
  {
    CTextureObject to;
    try
    {
      to.SetData_t(cl.cl_fnmTexture);
      PIXaabbox2D rectIcon=PIXaabbox2D( rectLine.Min()+PIX2D(SPACING_H/2,SPACING_V/2),
        PIX2D(rectLine.Min()+cl.cl_boxIcon.Size())-PIX2D(SPACING_H/2,SPACING_V/2));
      pdp->PutTexture( &to, rectIcon, cl.cl_boxIcon);
    }
    catch (const char *strError)
    {
      (void) strError;
    }
  }
  pdp->SetFont( _pfdConsoleFont);
  pdp->SetTextAspect( 1.0f);
  pdp->SetTextScaling( 1.0f);
  PIX pixX=rectLine.Min()(1)+cl.cl_boxIcon.Size()(1)+SPACING_H/2;

  PIX pixTextH= GetFixedTextHeight( _pfdConsoleFont);
  PIX pixY=rectLine.Min()(2)+(rectLine.Size()(2)-pixTextH)/2;
  pdp->PutText( cl.cl_strText, pixX, pixY, cl.cl_colText);
}

void CCustomComboWnd::OnKillFocus(CWnd* pNewWnd) 
{
  // the popup goes when it loses the mouse (wxPopupTransientWindow)
}

void CCustomComboWnd::OnLButtonDown(UINT nFlags, CPoint point) 
{
}

void CCustomComboWnd::OnMouseMove(UINT nFlags, CPoint point) 
{
  Invalidate(FALSE);
}



void CCustomComboWnd::OnTimer(UINT_PTR nIDEvent) 
{
  Invalidate(FALSE);	
}

void CCustomComboWnd::OnKeyDown(UINT nChar, UINT nRepCnt, UINT nFlags)
{
  MSG msg;
  msg.message = WM_KEYDOWN;
  msg.wParam = nChar;
  PreTranslateMessage( &msg);
}

BOOL CCustomComboWnd::PreTranslateMessage(MSG* pMsg) 
{
  if( pMsg->message==WM_KEYDOWN && pMsg->wParam==VK_ESCAPE)
  {
    DestroyWindow();
    return TRUE;
  }
	return FALSE;
}

void CCustomComboWnd::OnLButtonUp(UINT nFlags, CPoint point) 
{
  PIXaabbox2D boxPoint( PIX2D( point.x, point.y), PIX2D(point.x, point.y) );

  // for all lines
  for( INDEX iLine=0; iLine<m_dcComboLines.Count(); iLine++)
  {
    if( (GetLineBBox( iLine) & boxPoint) == boxPoint)
    {
      if(m_pfResult!=NULL)
      {
        *m_pfResult= m_dcComboLines[iLine].cl_ulValue;
        // destroy combo
        DestroyWindow();
        return;
      }
      if(m_pOnSelect!=NULL)
      {
        void (*pOnSelect)(INDEX iSelected)=m_pOnSelect;
        INDEX iValue=m_dcComboLines[iLine].cl_ulValue;
        // destroy combo
        DestroyWindow();
        pOnSelect(iValue);
        return;
      }
    }
  }
	
}
