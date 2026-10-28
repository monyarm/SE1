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

#ifndef SE_INCL_VIEWPORT_H
#define SE_INCL_VIEWPORT_H
#ifdef PRAGMA_ONCE
  #pragma once
#endif

#include <Engine/Graphics/Raster.h>


/*
 *  ViewPort
 */

// base abstract class for viewport
class ENGINE_API CViewPort {
public:
// implementation
  HWND vp_hWnd;                 // canvas: the SDL_Window, NULL on a host surface
  HWND vp_hWndParent;           // window of the viewport
  class CHostSurface *vp_phsHost; // host surface drawn on instead of an SDL window, or NULL
  BOOL vp_bOffscreen;           // renders into vp_ulFBO (a work canvas), never swapped
  BOOL vp_bOwnsWindow;          // vp_hWndParent is a hidden window made for it
  ULONG vp_ulFBO, vp_ulColorRB, vp_ulDepthRB; // the offscreen framebuffer, made on first use
  CRaster vp_Raster;            // the used Raster

  INDEX vp_ctDisplayChanges;    // number of display driver

  // open/close canvas window
  void OpenCanvas(void);
  void CloseCanvas(BOOL bRelease=FALSE);

// interface
  /* Constructor for given window. */
  CViewPort(PIX pixWidth, PIX pixHeight, HWND hWnd);
  /* Constructor for a host surface (phs, hWnd NULL) or, with bOffscreen, a framebuffer
     drawn with the context of the SDL window hWnd or of phs. */
  CViewPort(PIX pixWidth, PIX pixHeight, HWND hWnd, class CHostSurface *phs, BOOL bOffscreen);
	/* Destructor. */
  ~CViewPort(void);

	/* Display the back buffer on screen. */
  void SwapBuffers(void);
  // change size of this viewport, it's raster and all it's drawports to fit it window
  void Resize(void);
};


#endif  /* include-once check. */

