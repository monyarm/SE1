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

// WndDisplayTexture.cpp : implementation file
//

#include "StdH.h"
#include "WorldEditor.h"
#include "WndDisplayTexture.h"


/////////////////////////////////////////////////////////////////////////////
// CWndDisplayTexture

CWndDisplayTexture::CWndDisplayTexture(void)
  : CEdPopupCanvas(theApp.m_pMainWnd)
{
  m_ptd=NULL;
  m_pDrawPort = NULL;
  m_pViewPort = NULL;
}

CWndDisplayTexture::~CWndDisplayTexture()
{
  if( m_pViewPort != NULL)
  {
    m_pViewPort = NULL;
  }
}


ED_BEGIN_COMMANDS(CWndDisplayTexture)
	// ED_WM ON_WM_PAINT()
	// ED_WM ON_WM_KILLFOCUS()
ED_END_COMMANDS()


/////////////////////////////////////////////////////////////////////////////
// CWndDisplayTexture message handlers

void CWndDisplayTexture::OnPaint() 
{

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
    
    CTextureObject to;
    to.SetData(m_ptd);
    m_pDrawPort->PutTexture( &to, m_boxTexture);
    m_pDrawPort->DrawBorder( 0,0, m_pDrawPort->GetWidth(),m_pDrawPort->GetHeight(), C_mdGRAY|CT_OPAQUE);

    m_pDrawPort->SetFont( _pfdConsoleFont);
    m_pDrawPort->SetTextAspect( 1.0f);
    m_pDrawPort->SetTextScaling( 1.0f);
    m_pDrawPort->PutTextCXY( m_strText1, m_boxText1.Center()(1), m_boxText1.Center()(2), C_YELLOW|CT_OPAQUE);
    m_pDrawPort->PutTextCXY( m_strText2, m_boxText2.Center()(1), m_boxText2.Center()(2), C_GRAY|CT_OPAQUE);

    // unlock the drawport
    m_pDrawPort->Unlock();

    // if there is a valid viewport
    if (m_pViewPort!=NULL)
    {
      m_pViewPort->SwapBuffers();
    }
  }
}

BOOL CWndDisplayTexture::Initialize(PIX pixX, PIX pixY, CTextureData *ptd,
                                    CTString strText1/*""*/, CTString strText2/*""*/, BOOL bDown/*=FALSE*/)
{
  m_ptd=ptd;
  m_strText1=strText1;
  m_strText2=strText2;
  // calculate window's size
  CRect rectWindow;
  rectWindow.left = pixX;
  rectWindow.bottom = pixY;
  PIX pixWidth=ptd->GetPixWidth();
  PIX pixHeight=ptd->GetPixHeight();

  PIX pixScreenWidth  = CEdPopupCanvas::ScreenArea(theApp.m_pMainWnd).GetRight();
  PIX pixScreenHeight = CEdPopupCanvas::ScreenArea(theApp.m_pMainWnd).GetBottom();

  if( pixX+pixWidth>pixScreenWidth)
  {
    pixX=pixScreenWidth-pixWidth;
  }
  if( pixY+pixHeight>pixScreenHeight)
  {
    pixY=pixScreenHeight-pixHeight;
  }

  m_boxTexture=PIXaabbox2D( PIX2D(0,0), PIX2D(pixWidth,pixHeight));
  if( strText1!="")
  {
    pixHeight+=_pfdConsoleFont->fd_pixCharHeight+4;
  }
  m_boxText1=PIXaabbox2D( PIX2D(0,m_boxTexture.Max()(2)), PIX2D(pixWidth,pixHeight));
  if( strText2!="")
  {
    pixHeight+=_pfdConsoleFont->fd_pixCharHeight+4;
  }
  m_boxText2=PIXaabbox2D( PIX2D(0,m_boxText1.Max()(2)), PIX2D(pixWidth,pixHeight));

  rectWindow.right = rectWindow.left + pixWidth;
  if( bDown)
  {
    rectWindow.top = rectWindow.bottom;
    rectWindow.bottom+=pixHeight;
  }
  else
  {
    rectWindow.top = rectWindow.bottom - pixHeight;
  }

  Popup( rectWindow.TopLeft(), wxSize( rectWindow.Width(), rectWindow.Height()));
  return TRUE;
}

void CWndDisplayTexture::OnKillFocus(CWnd* pNewWnd) 
{
  CMainFrame *pMainFrame = theApp.m_pMainWnd;
  if(pNewWnd!=pMainFrame->m_pwndToolTip && pNewWnd!=this)
  {
    DestroyWindow();
  }
}

void CWndDisplayTexture::OnKeyDown(UINT nChar, UINT nRepCnt, UINT nFlags)
{
  MSG msg;
  msg.message = WM_KEYDOWN;
  msg.wParam = nChar;
  PreTranslateMessage( &msg);
}

BOOL CWndDisplayTexture::PreTranslateMessage(MSG* pMsg) 
{
  if( pMsg->message==WM_KEYDOWN && pMsg->wParam==VK_ESCAPE)
  {
    DestroyWindow();
    return TRUE;
  }
	return FALSE;
}
