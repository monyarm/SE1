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

// WndTestAnimation.cpp : implementation file
//

#include "StdH.h"
#include "WorldEditor.h"
#include "WndTestAnimation.h"


/////////////////////////////////////////////////////////////////////////////
// CWndTestAnimation

CWndTestAnimation::CWndTestAnimation(wxWindow *pwndParent)
  : CEdMfcCanvas(pwndParent)
{
  m_pDrawPort = NULL;
  m_pViewPort = NULL;
  // mark that timer is not yet started
  m_iTimerID = -1;
}

CWndTestAnimation::~CWndTestAnimation()
{
  // MFC's WM_DESTROY: put the engine's clock back
  OnDestroy();
}


ED_BEGIN_COMMANDS(CWndTestAnimation)
	// ED_WM ON_WM_PAINT()
	// ED_WM ON_WM_TIMER()
ED_END_COMMANDS()


/////////////////////////////////////////////////////////////////////////////
// CWndTestAnimation message handlers

void CWndTestAnimation::OnPaint() 
{

  if( m_iTimerID == -1)
  {
    m_iTimerID = (int) SetTimer( 1, 50, NULL);
  }

  // if there is a valid drawport, and the drawport can be locked
  if( (m_pDrawPort != NULL) && (m_pDrawPort->Lock()) )
  {
    // get curently selected light animation combo member
    INDEX iLightAnimation = m_pParentDlg->GetSelectedLightAnimation();
    // if animation has changed
    if( iLightAnimation != m_aoAnimObject.GetAnim() )
    {
      // start new animation
      m_aoAnimObject.StartAnim( iLightAnimation);
    }
    // get current frame (color)
    SLONG col0, col1;
    FLOAT fRatio;
    m_aoAnimObject.GetFrame(col0, col1, fRatio);
    COLOR colorFrame = LerpColor(col0, col1, fRatio);

    // clear window background to black
    m_pDrawPort->Fill( colorFrame | CT_OPAQUE);
    // unlock the drawport
    m_pDrawPort->Unlock();
    // if there is a valid viewport
    if (m_pViewPort!=NULL)
    {
      // swap it
      m_pViewPort->SwapBuffers();
    }
  }
}

static TIME timeLastTick=TIME(0);
void CWndTestAnimation::OnTimer(UINT_PTR nIDEvent) 
{
	// on our timer discard test animation window
  if( nIDEvent == 1)
  {
    TIME timeCurrentTick = _pTimer->GetRealTimeTick();
    if( timeCurrentTick > timeLastTick )
    {
      _pTimer->SetCurrentTick( timeCurrentTick);
      timeLastTick = timeCurrentTick;
    }
    Invalidate(FALSE);	
  }

}

void CWndTestAnimation::OnDestroy() 
{
  KillTimer( m_iTimerID);
  _pTimer->SetCurrentTick( 0.0f);

  if( m_pViewPort != NULL)
  {
    m_pViewPort = NULL;
  }

  m_pViewPort = NULL;
  m_pDrawPort = NULL;
}
