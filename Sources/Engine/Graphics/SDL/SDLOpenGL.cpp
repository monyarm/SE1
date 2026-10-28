/* Copyright (c) 2002-2012 Croteam Ltd. All rights reserved. */

#include <Engine/Engine.h>
#include <Engine/Graphics/HostSurface.h>
#include "SDL.h"

static void FailFunction_t(const char *strName) {
  ThrowF_t(TRANS("Required function %s not found."), strName);
}

static void sdlCheckError(BOOL bRes, const char *strDescription)
{
  if( bRes) return;
  const char *sdlError = SDL_GetError();
  if( !sdlError) return; // ignore stupid 'successful' error
  WarningMessage("%s: %s", strDescription, sdlError);
}

static void OGL_SetFunctionPointers_t(HINSTANCE hiOGL)
{
  const char *strName;
  // get gl function pointers

  #define DLLFUNCTION(dll, output, name, inputs, params, required) \
    strName = #name;  \
    p##name = (output (__stdcall*) inputs) _pGfx->OGL_GetProcAddress(strName); \
    if( required && p##name == NULL) FailFunction_t(strName);
  #include "Engine/Graphics/gl_functions.h"
  #undef DLLFUNCTION
}

BOOL CGfxLibrary::InitDriver_OGL(BOOL init3dfx)
{
  ASSERT( gl_hiDriver==NONE);  // this is managed inside SDL, so we never load a library ourselves.

  // a host application (an editor) owns the GL library and context
  if( gl_pfnHostGetProcAddress!=NULL) return TRUE;

  if (SDL_GL_LoadLibrary(NULL) == -1) {
    sdlCheckError(0, "Failed to load OpenGL API");
    return FALSE;
  }

  // done
  return TRUE;
}


void CGfxLibrary::PlatformEndDriver_OGL(void)
{
  // shut the driver down (the host's context is the host's to delete)
  if (go_hglRC) {
    SDL_GL_MakeCurrent(NULL, NULL);
    SDL_GL_DeleteContext(go_hglRC);
    go_hglRC = NULL;
  }
}

// creates OpenGL drawing context; on a host surface, adopts the host's context
BOOL CGfxLibrary::CreateContext_OGL(HDC hdc)
{
  if( gl_pfnHostGetProcAddress!=NULL) {
    CHostSurface *phs = (gl_pvpActive!=NULL && gl_pvpActive->vp_phsHost!=NULL) ? gl_pvpActive->vp_phsHost : gl_phsHostContext;
    if( phs==NULL) return FALSE;
    phs->MakeCurrent();
    OGL_SetFunctionPointers_t(gl_hiDriver);
    GLint gliDepth = 0;
    pglGetIntegerv( GL_DEPTH_BITS, &gliDepth);
    gl_iCurrentDepth = (gliDepth>0) ? gliDepth : 16;
    return TRUE;
  }

  SDL_Window *window = (SDL_Window *) hdc;
  if( !SetupPixelFormat_OGL( hdc, TRUE)) return FALSE;
  go_hglRC = SDL_GL_CreateContext(window);
  if( go_hglRC==NULL) {
    sdlCheckError(0, "OpenGL context creation");
    return FALSE;
  }
  if (SDL_GL_MakeCurrent(window, go_hglRC) == -1) {
    // NOTE: This error is sometimes reported without a reason on 3dfx hardware
    // so we just have to ignore it.
    sdlCheckError(0, "MakeCurrent after CreateContext");
    return FALSE;
  }
  int val = 0;
  if (SDL_GL_GetAttribute(SDL_GL_DEPTH_SIZE, &val) != -1) {  // keep depth bits
    gl_iCurrentDepth = val;
  } else {
    gl_iCurrentDepth = 16;  // oh well.
  }

  // prepare functions
  OGL_SetFunctionPointers_t(gl_hiDriver);

  return TRUE;
}

void *CGfxLibrary::OGL_GetProcAddress(const char *procname)
{
  if( gl_pfnHostGetProcAddress!=NULL) return gl_pfnHostGetProcAddress(procname);
  return(SDL_GL_GetProcAddress(procname));
}

// makes the shared context current on the viewport's drawable and selects where it
// draws: its offscreen framebuffer (made on first use), else the window's back buffer
static void MakeViewportCurrent_OGL(CViewPort *pvp)
{
  if( pvp->vp_phsHost!=NULL) {
    pvp->vp_phsHost->MakeCurrent();
  } else if( pvp->vp_hWnd!=NULL && _pGfx->go_hglRC!=NULL) {
    SDL_GL_MakeCurrent( (SDL_Window*)pvp->vp_hWnd, _pGfx->go_hglRC);
  }
  if( pglBindFramebuffer==NULL) return;
  if( pvp->vp_bOffscreen && pvp->vp_ulFBO==0) {
    const PIX pixW = pvp->vp_Raster.ra_Width, pixH = pvp->vp_Raster.ra_Height;
    GLuint uiFBO, auiRB[2];
    pglGenFramebuffers( 1, &uiFBO);
    pglGenRenderbuffers( 2, auiRB);
    pglBindFramebuffer( SE_GL_FRAMEBUFFER, uiFBO);
    pglBindRenderbuffer( SE_GL_RENDERBUFFER, auiRB[0]);
    pglRenderbufferStorage( SE_GL_RENDERBUFFER, GL_RGBA8, pixW, pixH);
    pglFramebufferRenderbuffer( SE_GL_FRAMEBUFFER, SE_GL_COLOR_ATTACHMENT0, SE_GL_RENDERBUFFER, auiRB[0]);
    pglBindRenderbuffer( SE_GL_RENDERBUFFER, auiRB[1]);
    pglRenderbufferStorage( SE_GL_RENDERBUFFER, SE_GL_DEPTH24_STENCIL8, pixW, pixH);
    pglFramebufferRenderbuffer( SE_GL_FRAMEBUFFER, SE_GL_DEPTH_ATTACHMENT,   SE_GL_RENDERBUFFER, auiRB[1]);
    pglFramebufferRenderbuffer( SE_GL_FRAMEBUFFER, SE_GL_STENCIL_ATTACHMENT, SE_GL_RENDERBUFFER, auiRB[1]);
    if( pglCheckFramebufferStatus( SE_GL_FRAMEBUFFER)!=SE_GL_FRAMEBUFFER_COMPLETE) {
      CPrintF( TRANS("Offscreen framebuffer %dx%d is incomplete.\n"), pixW, pixH);
    }
    pvp->vp_ulFBO = uiFBO;  pvp->vp_ulColorRB = auiRB[0];  pvp->vp_ulDepthRB = auiRB[1];
  }
  pglBindFramebuffer( SE_GL_FRAMEBUFFER, pvp->vp_bOffscreen ? pvp->vp_ulFBO : 0);
}

// frees an offscreen viewport's framebuffer
void CGfxLibrary::DeleteOffscreen_OGL(CViewPort *pvp)
{
  if( pvp->vp_ulFBO==0 || pglDeleteFramebuffers==NULL) return;
  MakeViewportCurrent_OGL(pvp);
  pglBindFramebuffer( SE_GL_FRAMEBUFFER, 0);
  GLuint uiFBO = pvp->vp_ulFBO, auiRB[2] = { pvp->vp_ulColorRB, pvp->vp_ulDepthRB };
  pglDeleteFramebuffers( 1, &uiFBO);
  pglDeleteRenderbuffers( 2, auiRB);
  pvp->vp_ulFBO = pvp->vp_ulColorRB = pvp->vp_ulDepthRB = 0;
  if( gl_pvpActive==pvp) gl_pvpActive = NULL;
}

// prepares pixel format for OpenGL context
BOOL CGfxLibrary::SetupPixelFormat_OGL( HDC hdc, BOOL bReport/*=FALSE*/)
{
  //SDL_Window *window = (SDL_Window *) hdc;
  const DisplayDepth dd  = gl_dmCurrentDisplayMode.dm_ddDepth;

  // clamp depth/stencil values
  extern INDEX gap_iDepthBits;
  extern INDEX gap_iStencilBits;
       if( gap_iDepthBits <22) gap_iDepthBits   = 16; // this includes 0; 16 is a safe default
  else if( gap_iDepthBits <28) gap_iDepthBits   = 24;
  else                         gap_iDepthBits   = 32;
       if( gap_iStencilBits<3) gap_iStencilBits = 0;
  else if( gap_iStencilBits<7) gap_iStencilBits = 4;
  else                         gap_iStencilBits = 8;

  SDL_GL_SetAttribute(SDL_GL_RED_SIZE, (dd != DD_16BIT) ? 8 : 5);
  SDL_GL_SetAttribute(SDL_GL_GREEN_SIZE, (dd != DD_16BIT) ? 8 : 6);
  SDL_GL_SetAttribute(SDL_GL_BLUE_SIZE, (dd != DD_16BIT) ? 8 : 5);
  SDL_GL_SetAttribute(SDL_GL_ALPHA_SIZE, 0);
  SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
  SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, gap_iDepthBits);
  SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, gap_iStencilBits);

  STUBBED("co-opt the existing T-buffer support for multisampling?");
  //SDL_GL_SetAttribute(SDL_GL_MULTISAMPLEBUFFERS, x);
  //SDL_GL_SetAttribute(SDL_GL_MULTISAMPLESAMPLES, y);

  return TRUE;
}

// prepare current viewport for rendering thru OpenGL
BOOL CGfxLibrary::SetCurrentViewport_OGL(CViewPort *pvp)
{
  // if must init entire opengl
  if( gl_ulFlags & GLF_INITONNEXTWINDOW)
  {
    gl_ulFlags &= ~GLF_INITONNEXTWINDOW;
    // reopen window
    pvp->CloseCanvas();
    pvp->OpenCanvas();
    // init now
    gl_pvpActive = pvp; // remember as current viewport (must do that BEFORE InitContext)
    if( !CreateContext_OGL((HDC) pvp->vp_hWnd)) { gl_pvpActive = NULL; return FALSE; }
    InitContext_OGL();
    MakeViewportCurrent_OGL(pvp);
    gl_ulFlags |=  GLF_HASACCELERATION;  // !!! FIXME: might be a lie, though...
    pvp->vp_ctDisplayChanges = gl_ctDriverChanges;
    return TRUE;
  }

  // if window was not set for this driver
  if( pvp->vp_ctDisplayChanges<gl_ctDriverChanges)
  {
    // reopen window
    pvp->CloseCanvas();
    pvp->OpenCanvas();

    // set it
    pvp->vp_ctDisplayChanges = gl_ctDriverChanges;
  }

  // every viewport shares the one context: point it at this one's drawable
  MakeViewportCurrent_OGL(pvp);

  // remember as current window
  gl_pvpActive = pvp;
  return TRUE;
}

// end of SDLOpenGL.cpp ...


