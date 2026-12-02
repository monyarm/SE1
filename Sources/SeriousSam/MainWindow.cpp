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

#include "SeriousSam/StdH.h"
#include "MainWindow.h"
#include "resource.h"

// !!! FIXME : Make a clean abstraction, remove these #ifdefs.
#ifdef PLATFORM_UNIX
#include "SDL.h"
#endif

BOOL _bWindowChanging = FALSE;    // ignores window messages while this is set
HWND _hwndMain = NULL;


static char achWindowTitle[256]; // current window title

// for window reposition function
static PIX _pixLastSizeI, _pixLastSizeJ;



// init/end main window management
void MainWindow_Init(void)
{
  STUBBED("load window icon");
}


void MainWindow_End(void)
{
  STUBBED("");
}


// close the main application window
void CloseMainWindow(void)
{
  // if window exists
  if( _hwndMain!=NULL) {
    // destroy it
    SDL_DestroyWindow((SDL_Window *) _hwndMain);
    _hwndMain = NULL;
  }
}

void ResetMainWindowNormal(void)
{
}


// open the main application window for windowed mode
void OpenMainWindowNormal( PIX pixSizeI, PIX pixSizeJ)
{
  SDL_snprintf( achWindowTitle, sizeof (achWindowTitle), TRANSV("Serious Sam (Window %dx%d)"), pixSizeI, pixSizeJ);
  //CPrintF((const char*)"--- %s ---\n",achWindowTitle);
  unsigned int _uFlags = SDL_WINDOW_OPENGL;
  if (sam_bBorderLessActive) _uFlags |= SDL_WINDOW_BORDERLESS; 
  _hwndMain = SDL_CreateWindow((const char*) strWindow1251ToUtf8(achWindowTitle), SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, pixSizeI, pixSizeJ, _uFlags);
  if( _hwndMain==NULL) FatalError(TRANSV("Cannot open main window!"));
  SE_UpdateWindowHandle( _hwndMain);
  _pixLastSizeI = pixSizeI;
  _pixLastSizeJ = pixSizeJ;
}


// open the main application window for fullscreen mode
void OpenMainWindowFullScreen( PIX pixSizeI, PIX pixSizeJ)
{
  SDL_snprintf( achWindowTitle, sizeof (achWindowTitle), TRANSV("Serious Sam (FullScreen %dx%d)"), pixSizeI, pixSizeJ);
  //CPrintF((const char*)"--- %s ---\n",achWindowTitle);
  _hwndMain = SDL_CreateWindow((const char*)strWindow1251ToUtf8(achWindowTitle), SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, pixSizeI, pixSizeJ, SDL_WINDOW_OPENGL | SDL_WINDOW_FULLSCREEN | SDL_WINDOW_BORDERLESS);
  if( _hwndMain==NULL) FatalError(TRANSV("Cannot open main window!"));
  SE_UpdateWindowHandle( _hwndMain);
  _pixLastSizeI = pixSizeI;
  _pixLastSizeJ = pixSizeJ;
}


// open the main application window invisible
void OpenMainWindowInvisible(void)
{

  STUBBED("Need SDL invisible window or something");

}

