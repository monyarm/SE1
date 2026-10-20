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

#include "StdAfx.h"
#include <Engine/Game/Se1Config.h>
#include "LCDDrawing.h"

static CTextureObject _toPointer;
static CTextureObject _toBcgClouds;
static CTextureObject _toBcgGrid;
// Background appearance for the draws that follow. Default-constructed until a
// screen selects one; the menus keep the plain parallax background.
static Se1UiPreset _uiPreset;
static PIX _pixSizeI;
static PIX _pixSizeJ;
static PIXaabbox2D _boxScreen;
static FLOAT _tmNow;
static ULONG _ulA;

// rcg11162001 Made static to fix duplicate symbol resolution issue.
static CDrawPort *_pdp = NULL;

extern void _LCDInit(void)
{
  try {
    _toBcgClouds.SetData_t(CTFILENAME("Textures\\General\\Background6.tex"));
    _toBcgGrid.SetData_t(CTFILENAME("Textures\\General\\Grid16x16-dot.tex"));
    _toPointer.SetData_t(CTFILENAME("Textures\\General\\Pointer.tex"));
  } catch (const char *strError) {
    FatalError("%s\n", strError);
  }
}

extern void _LCDEnd(void)
{
  _toBcgClouds.SetData(NULL);
  _toBcgGrid.SetData(NULL);
  _toPointer.SetData(NULL);
}

extern void _LCDPrepare(FLOAT fFade)
{
  // get current time and alpha value
  // from the first LCD frame, not from boot: a float of seconds since boot only
  // moves every few frames after a long uptime, which makes the clouds step
  static const CTimerValue tvStart = _pTimer->GetHighPrecisionTimer();
  _tmNow = (FLOAT)(_pTimer->GetHighPrecisionTimer()-tvStart).GetSeconds();
  _ulA   = NormFloatToByte(fFade);
}

extern void _LCDSetDrawport(CDrawPort *pdp)
{
  _pdp = pdp;
  _pixSizeI = _pdp->GetWidth();
  _pixSizeJ = _pdp->GetHeight();
  _boxScreen = PIXaabbox2D ( PIX2D(0,0), PIX2D(_pixSizeI, _pixSizeJ));
}

void TiledTexture( PIXaabbox2D &_boxScreen, FLOAT fStretch, const MEX2D &vScreen, MEXaabbox2D &boxTexture)
{
  PIX pixW = _boxScreen.Size()(1);
  PIX pixH = _boxScreen.Size()(2);
  boxTexture = MEXaabbox2D(MEX2D(0, 0), MEX2D(pixW/fStretch, pixH/fStretch));
  boxTexture+=vScreen;
}

extern void _LCDDrawBox(PIX pixUL, PIX pixDR, const PIXaabbox2D &box, COLOR col)
{
  // up
  _pdp->DrawLine(
    box.Min()(1)-pixUL, box.Min()(2)-pixUL, 
    box.Max()(1)+pixDR, box.Min()(2)-pixUL, col);
  // down
  _pdp->DrawLine(
    box.Min()(1)-pixUL, box.Max()(2)+pixDR, 
    box.Max()(1)+pixDR, box.Max()(2)+pixDR, col);
  // left
  _pdp->DrawLine(
    box.Min()(1)-pixUL, box.Min()(2)-pixUL, 
    box.Min()(1)-pixUL, box.Max()(2)+pixDR, col);
  // right
  _pdp->DrawLine(
    box.Max()(1)+pixDR, box.Min()(2)-pixUL, 
    box.Max()(1)+pixDR, box.Max()(2)+pixDR+1, col);
}

extern void _LCDScreenBoxOpenLeft(COLOR col)
{
  // up
  _pdp->DrawLine(
    _boxScreen.Min()(1)-1, _boxScreen.Min()(2), 
    _boxScreen.Max()(1)-1, _boxScreen.Min()(2), col);
  // down
  _pdp->DrawLine(
    _boxScreen.Min()(1)-1, _boxScreen.Max()(2)-1, 
    _boxScreen.Max()(1)-1, _boxScreen.Max()(2)-1, col);
  // right
  _pdp->DrawLine(
    _boxScreen.Max()(1)-1, _boxScreen.Min()(2), 
    _boxScreen.Max()(1)-1, _boxScreen.Max()(2)-1+1, col);
}

extern void _LCDScreenBoxOpenRight(COLOR col)
{
  // up
  _pdp->DrawLine(
    _boxScreen.Min()(1)-1, _boxScreen.Min()(2), 
    _boxScreen.Max()(1)-1, _boxScreen.Min()(2), col);
  // down
  _pdp->DrawLine(
    _boxScreen.Min()(1)-1, _boxScreen.Max()(2)-1, 
    _boxScreen.Max()(1)-1, _boxScreen.Max()(2)-1, col);
  // left
  _pdp->DrawLine(
    _boxScreen.Min()(1), _boxScreen.Min()(2), 
    _boxScreen.Min()(1), _boxScreen.Max()(2)-1+1, col);
}

extern void _LCDScreenBox(COLOR col)
{
  _LCDDrawBox(0,-1, _boxScreen, col);
}

// The four hardcoded cloud routines (parallax, flat, wide, and TSE's
// computer/computer-comp) differed only in layer count, tile scale, drift, tint and
// alpha shift. The preset's [clouds] table now says which shape to draw.
// Three cloud shapes, which between them are what the four hardcoded routines did.
// One drifting cloud layer, `fStretch` screen pixels per texel, offset by a
// fraction of a texel. TiledTexture's MEX box rounds the offset to whole texels
// (and PutTexture again to whole texels of the first loaded mip), so a layer
// that drifts a few texels a second moved in visible steps.
static void _LCDCloudLayer(FLOAT fStretch, FLOAT fOffU, FLOAT fOffV, COLOR col)
{
  CTextureData *ptd = (CTextureData*)_toBcgClouds.GetData();
  if (ptd == NULL) return;
  const FLOAT fW = ptd->GetWidth(), fH = ptd->GetHeight();
  const FLOAT fU0 = fOffU/fW, fV0 = fOffV/fH;
  const FLOAT fU1 = fU0 + _boxScreen.Size()(1)/fStretch/fW;
  const FLOAT fV1 = fV0 + _boxScreen.Size()(2)/fStretch/fH;
  _pdp->InitTexture(&_toBcgClouds);
  _pdp->AddTexture(_boxScreen.Min()(1), _boxScreen.Min()(2), _boxScreen.Max()(1), _boxScreen.Max()(2),
                   fU0, fV0, fU1, fV1, col);
  _pdp->FlushRenderingQueue();
}

static void _LCDCloudsParallax2(void)
{
  _LCDCloudLayer(1.3f*_pixSizeI/640.0f, sin(_tmNow*0.75f)*50, sin(_tmNow*0.9f)*40, C_dGREEN|_ulA>>1);
  _LCDCloudLayer(0.8f*_pixSizeI/640.0f, sin(_tmNow*0.95f)*50, sin(_tmNow*0.8f)*40, C_dGREEN|_ulA>>1);
}

// TSE's computer/console background: two layers, neutral tint, quarter alpha.
static void _LCDCloudsComp(void)
{
  const COLOR colClouds = _uiPreset.cloudsTint >= 0 ? (COLOR)_uiPreset.cloudsTint
                                                    : (COLOR)SE_COL_BLUE_NEUTRAL;
  _LCDCloudLayer(1.856f*_pixSizeI/640.0f, sin(_tmNow*0.5f)*35, sin(_tmNow*0.7f)*21, colClouds|_ulA>>2);
  _LCDCloudLayer(1.323f*_pixSizeI/640.0f, sin(_tmNow*0.6f)*31, sin(_tmNow*0.8f)*25, colClouds|_ulA>>2);
}

// One flat tiled layer; scale and offset come from the preset (0.5 normally, 1.7 on
// the loading screen).
static void _LCDCloudsFlat(void)
{
  MEXaabbox2D box;
  TiledTexture(_boxScreen, _uiPreset.cloudsScale*_pixSizeI/640.0f,
    MEX2D(_uiPreset.cloudsScroll[0], _uiPreset.cloudsScroll[1]), box);
  const COLOR col = _uiPreset.cloudsTint >= 0 ? (COLOR)_uiPreset.cloudsTint : (COLOR)C_BLACK;
  _pdp->PutTexture(&_toBcgClouds, _boxScreen, box, col|_ulA>>1);
}

extern void _LCDRenderClouds(const char *szTypeOverride)
{
  const CTString strType = szTypeOverride != NULL ? CTString(szTypeOverride)
                                               : CTString(_uiPreset.cloudsType.c_str());
  if (strType == "none") return;
  if (strType == "parallax2") {
    _LCDCloudsParallax2();
  } else if (strType == "computer") {
    // TFE's computer and console always drew both passes; keeping them as one
    // shape means a preset can reproduce that without calling the renderer twice.
    _LCDCloudsParallax2();
    _LCDCloudsFlat();
  } else if (strType == "comp") {
    _LCDCloudsComp();
  } else {
    _LCDCloudsFlat();   // "single" and "light"
  }
}

// NETRICSA's panels: vanilla drew the moving layers once behind the whole screen
// and only a still layer (TFE) or nothing (TSE) inside each panel.
extern void _LCDRenderPanelClouds(void)
{
  _LCDRenderClouds(_uiPreset.cloudsPanelType.empty() ? NULL : _uiPreset.cloudsPanelType.c_str());
}

extern void _LCDRenderGrid(void)
{
  MEXaabbox2D boxBcgGrid;
  const FLOAT fStretch = _uiPreset.gridScale > 0
    ? _uiPreset.gridScale*_pdp->GetWidth()/(_pdp->dp_SizeIOverRasterSizeI*640.0f) : 1.0f;
  TiledTexture(_boxScreen, fStretch, MEX2D(0,0), boxBcgGrid);
  const COLOR colGrid = _uiPreset.gridTint >= 0 ? (COLOR)_uiPreset.gridTint : (COLOR)C_dGREEN;
  _pdp->PutTexture(&_toBcgGrid, _boxScreen, boxBcgGrid,
                   colGrid|NormFloatToByte(Clamp(_uiPreset.gridAlpha, 0.0f, 1.0f)*_ulA/255.0f));
}

extern const Se1UiPreset &_LCDGetPreset(void) { return _uiPreset; }

// Loads the background assets a preset names, keeping whatever is already loaded
// for the keys it does not carry (so a minimal preset still draws).
extern void _LCDSetPreset(const Se1UiPreset &preset)
{
  _uiPreset = preset;
  struct { const char *key; CTextureObject *to; } tex[] = {
    { "clouds",  &_toBcgClouds },
    { "grid",    &_toBcgGrid  },
    { "pointer", &_toPointer  },
  };
  for (INDEX i = 0; i < (INDEX)ARRAYCOUNT(tex); i++) {
    const std::string strPath = preset.texture(tex[i].key, "");
    if (strPath.empty()) continue;
    try {
      tex[i].to->SetData_t(CTFileName(strPath.c_str(), 0));
    } catch (const char *strError) {
      CPrintF("[lcd] cannot load '%s' for '%s': %s\n", strPath.c_str(), tex[i].key, strError);
    }
  }
}



extern COLOR _LCDGetColor(COLOR colDefault, const char *strName)
{
  return colDefault;//||((colDefault&0xFF0000)<<8);
}

extern COLOR _LCDFadedColor(COLOR col)
{
  return MulColors(C_WHITE|_ulA, col);
}

extern COLOR _LCDBlinkingColor(COLOR col0, COLOR col1)
{
  return LerpColor( col0, col1, sin(_tmNow*10.0f)*0.5f+0.5f);
}

extern void _LCDDrawPointer(PIX pixI, PIX pixJ)
{
  CDisplayMode dmCurrent;
  _pGfx->GetCurrentDisplayMode(dmCurrent);
  if (dmCurrent.IsFullScreen()) {
    while (ShowCursor(FALSE) >= 0);
  } else {
    if (!_pInput->IsInputEnabled()) {
      while (ShowCursor(TRUE) < 0);
    }
    return;
  }
  PIX pixSizeI = _toPointer.GetWidth();
  PIX pixSizeJ = _toPointer.GetHeight();
  pixI-=1;
  pixJ-=1;
  _pdp->PutTexture( &_toPointer, PIXaabbox2D( PIX2D(pixI, pixJ), PIX2D(pixI+pixSizeI, pixJ+pixSizeJ)),
                    _LCDFadedColor(C_WHITE|255));
}

