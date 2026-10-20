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

// The menu artwork (TSE's backdrop and portraits) is drawn by the game module.
static void (*_pfnLCDMenuArt)(void) = NULL;
extern void _LCDSetMenuArt(void (*pfn)(void)) { _pfnLCDMenuArt = pfn; }

// One background layer, offset by a fraction of a texel. TiledTexture's MEX box
// rounds the offset to whole texels (and PutTexture again to whole texels of the
// first loaded mip), so a layer that drifts a few texels a second moved in steps.
static void _LCDBackgroundLayer(const Se1UiCloudLayer &L)
{
  if (L.texture == "menu_art") {
    if (_pfnLCDMenuArt != NULL) _pfnLCDMenuArt();
    return;
  }
  CTextureObject *pto = L.texture == "grid" ? &_toBcgGrid : &_toBcgClouds;
  CTextureData *ptd = (CTextureData*)pto->GetData();
  if (ptd == NULL) return;
  FLOAT fStretch = L.stretch;
  if (L.scaleBy == "port")   fStretch *= _pixSizeI/640.0f;
  if (L.scaleBy == "screen") fStretch *= _pixSizeI/(_pdp->dp_SizeIOverRasterSizeI*640.0f);
  const FLOAT fOffU = L.offset[0] + L.drift[0]*sin(_tmNow*L.speed[0] + L.phase[0]);
  const FLOAT fOffV = L.offset[1] + L.drift[1]*sin(_tmNow*L.speed[1] + L.phase[1]);
  const FLOAT fW = ptd->GetWidth(), fH = ptd->GetHeight();
  const FLOAT fU0 = fOffU/fW, fV0 = fOffV/fH;
  const FLOAT fU1 = fU0 + _boxScreen.Size()(1)/fStretch/fW;
  const FLOAT fV1 = fV0 + _boxScreen.Size()(2)/fStretch/fH;
  const COLOR col = (COLOR)(L.tint & 0xFFFFFF00)
                  | NormFloatToByte(Clamp(L.alpha, 0.0f, 1.0f)*_ulA/255.0f);
  _pdp->InitTexture(pto);
  _pdp->AddTexture(_boxScreen.Min()(1), _boxScreen.Min()(2), _boxScreen.Max()(1), _boxScreen.Max()(2),
                   fU0, fV0, fU1, fV1, col);
  _pdp->FlushRenderingQueue();
}

extern void _LCDRenderBackground(const char *szList)
{
  const std::vector<Se1UiCloudLayer> *pv = _uiPreset.background(szList != NULL ? szList : "screen");
  if (pv == NULL) {
    // a screen with no background data: one still cloud layer
    static const Se1UiCloudLayer still = { "clouds", "port", 0.5f, {2.0f, 10.0f} };
    _LCDBackgroundLayer(still);
    return;
  }
  for (size_t i = 0; i < pv->size(); i++) _LCDBackgroundLayer((*pv)[i]);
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

