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

#include "Engine/StdH.h"

#include <Engine/Graphics/ViewPort.h>

#include <Engine/Graphics/GfxProfile.h>
#include <Engine/Graphics/GfxLibrary.h>
#include <Engine/Graphics/HostSurface.h>
#include <Engine/Base/Statistics_Internal.h>
#include "SDL.h"


/*
 *   ViewPort functions
 */

CViewPort::CViewPort( PIX pixWidth, PIX pixHeight, HWND hWnd) :
                      vp_Raster( pixWidth, pixHeight, 0)
{
  vp_hWnd = NULL;
  vp_hWndParent = hWnd;
  vp_phsHost = NULL;
  vp_bOffscreen = FALSE;
  vp_bOwnsWindow = FALSE;
  vp_ulFBO = vp_ulColorRB = vp_ulDepthRB = 0;
  vp_ctDisplayChanges = 0;
  OpenCanvas();
  vp_Raster.ra_pvpViewPort = this;
}

CViewPort::CViewPort( PIX pixWidth, PIX pixHeight, HWND hWnd, CHostSurface *phs, BOOL bOffscreen) :
                      vp_Raster( pixWidth, pixHeight, 0)
{
  vp_hWnd = NULL;
  vp_hWndParent = hWnd;
  vp_phsHost = phs;
  vp_bOffscreen = bOffscreen;
  vp_bOwnsWindow = FALSE;
  vp_ulFBO = vp_ulColorRB = vp_ulDepthRB = 0;
  vp_ctDisplayChanges = 0;
  OpenCanvas();
  vp_Raster.ra_pvpViewPort = this;
}


CViewPort::~CViewPort(void)
{
  _pGfx->DeleteOffscreen_OGL(this);
  CloseCanvas(TRUE);
  // reset current viewport if needed
  if( _pGfx->gl_pvpActive==this) _pGfx->gl_pvpActive = NULL;
}


// the canvas is the SDL window itself (NULL on a host surface)
void CViewPort::OpenCanvas(void)
{
  vp_hWnd = vp_hWndParent;
}


void CViewPort::CloseCanvas( BOOL bRelease/*=FALSE*/)
{
  vp_hWnd = NULL;
}


// Change size of this viewport, it's raster and all it's drawports to fit its window.
// An offscreen viewport keeps the size it was made with.
void CViewPort::Resize(void)
{
  if( vp_bOffscreen) return;
  PIX pixNewWidth = 0, pixNewHeight = 0;
  if( vp_phsHost!=NULL) {
    vp_phsHost->GetSize( pixNewWidth, pixNewHeight);
  } else if( vp_hWnd!=NULL) {
    int w, h;
    SDL_GL_GetDrawableSize( (SDL_Window*)vp_hWnd, &w, &h);
    pixNewWidth = w;  pixNewHeight = h;
  }
  vp_Raster.Resize( pixNewWidth, pixNewHeight);
}


void CViewPort::SwapBuffers(void)
{
  // skip if there is nothing to present on (an SDL window or a host surface)
  if( vp_hWnd==NULL && vp_phsHost==NULL) return;

  // ask the current driver to swap buffers
  _sfStats.StartTimer(CStatForm::STI_SWAPBUFFERS);
  _pfGfxProfile.StartTimer( CGfxProfile::PTI_SWAPBUFFERS);
  _pfGfxProfile.IncrementAveragingCounter(1);
  _pGfx->SwapBuffers(this);
  _pfGfxProfile.StopTimer( CGfxProfile::PTI_SWAPBUFFERS);
  _sfStats.StopTimer(CStatForm::STI_SWAPBUFFERS);
}

