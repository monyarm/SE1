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
#include "LCDDrawing.h"

#include <Engine/Game/Se1Config.h>

// The loading-screen map, drawn from the game's `ui/map` preset: the four
// background quarters, one picture per location (a location's index is its level
// bit) and the dotted paths that leave each one.
// TFE and TSE differ only in that data (TSE also opens on a book cover).
static Se1UiPreset _upMap;
#define MAP_MAX_ICONS 32   // level bits in sp_ulLevelsMask
static CTextureObject _atoIcons[MAP_MAX_ICONS];
static INDEX _ctIcons = 0;
static CTextureObject _toPathDot;
static CTextureObject _toMapBcg[4];   // LU, RU, LD, RD
static const char *_astrMapBcg[4] = { "mapbcglu", "mapbcgru", "mapbcgld", "mapbcgrd" };

static void LoadMapTexture_t(CTextureObject &to, const std::string &strPath)
{
  to.SetData_t(CTFileName(strPath.c_str(), 0));
  ((CTextureData*)to.GetData())->Force(TEX_CONSTANT);
}

BOOL ObtainMapData(void)
{
  _upMap = Se1UiPreset();
  if (!SE_ConfigGetUiDefault("map", _upMap)) return FALSE;
  try {
    _ctIcons = Min((INDEX)_upMap.locations.size(), (INDEX)MAP_MAX_ICONS);
    for (INDEX i = 0; i < _ctIcons; i++) {
      LoadMapTexture_t(_atoIcons[i], _upMap.texturePath(_upMap.locations[i].texture));
    }
    LoadMapTexture_t(_toPathDot, _upMap.texture("pathdot", ""));
    for (INDEX i = 0; i < 4; i++) LoadMapTexture_t(_toMapBcg[i], _upMap.texture(_astrMapBcg[i], ""));
  } catch (const char *strError) {
    CPrintF("%s\n", strError);
    return FALSE;
  }
  return TRUE;
}

void ReleaseMapData(void)
{
  for (INDEX i = 0; i < _ctIcons; i++) _atoIcons[i].SetData(NULL);
  _ctIcons = 0;
  _toPathDot.SetData(NULL);
  for (INDEX i = 0; i < 4; i++) _toMapBcg[i].SetData(NULL);
}

void RenderMap( CDrawPort *pdp, ULONG ulLevelMask, CProgressHookInfo *pphi)
{
  if( !ObtainMapData())
  {
    ReleaseMapData();
    return;
  }
  const Se1UiLayout &l = _upMap.layout;

  PIX pixdpw = (PIX) pdp->GetWidth();
  PIX pixdph = (PIX) pdp->GetHeight();
  PIX imgw = 512;
  PIX imgh = 480;
  FLOAT fStretch = 0.25f;

  // determine max available picture stretch
  if( pixdpw>=imgw*2 && pixdph>=imgh*2) {
    fStretch = 2.0f;
  } else if(pixdpw>=imgw && pixdph>=imgh) {
    fStretch = 1.0f;
  } else if(pixdpw>=imgw/2 && pixdph>=imgh/2) {
    fStretch = 0.5f;
  }

  // calculate LU offset so picture would be centered in dp
  PIX pixSX = (PIX) ((pixdpw-imgw*fStretch)/2);
  PIX pixSY = Max( PIX((pixdph-imgh*fStretch)/2), PIX(0));

  PIX pixC1S = pixSX;                          // column 1 start pixel
  PIX pixR1S = pixSY;                          // raw 1 start pixel
  PIX pixC1E = (PIX) (pixSX+256*fStretch);     // column 1 end pixel
  PIX pixR1E = (PIX) (pixSY+256*fStretch);     // raw 1 end pixel
  PIX pixC2S = (PIX) (pixC1E-fStretch);        // column 2 start pixel
  PIX pixR2S = (PIX) (pixR1E-fStretch);        // raw 2 start pixel
  PIX pixC2E = (PIX) (pixC2S+256*fStretch);    // column 2 end pixel
  PIX pixR2E = (PIX) (pixR2S+256*fStretch);    // raw 2 end pixel

  // a cover icon (TSE's book) stands alone, full-size, while it is the only level
  INDEX iCover = -1;
  for (INDEX i = 0; i < _ctIcons; i++) if (_upMap.locations[i].cover) iCover = i;
  const BOOL bCover = iCover >= 0 && iCover < _ctIcons && ulLevelMask == (1UL<<iCover);

  if (bCover) {
    pdp->PutTexture( &_atoIcons[iCover], PIXaabbox2D( PIX2D(pixC1S,pixR1S), PIX2D(pixC2E,pixR2E)), C_WHITE|255);
  } else {
    // render pale map bcg
    pdp->PutTexture( &_toMapBcg[0], PIXaabbox2D( PIX2D(pixC1S,pixR1S), PIX2D(pixC1E,pixR1E)), C_WHITE|255);
    pdp->PutTexture( &_toMapBcg[1], PIXaabbox2D( PIX2D(pixC2S,pixR1S), PIX2D(pixC2E,pixR1E)), C_WHITE|255);
    pdp->PutTexture( &_toMapBcg[2], PIXaabbox2D( PIX2D(pixC1S,pixR2S), PIX2D(pixC1E,pixR2E)), C_WHITE|255);
    pdp->PutTexture( &_toMapBcg[3], PIXaabbox2D( PIX2D(pixC2S,pixR2S), PIX2D(pixC2E,pixR2E)), C_WHITE|255);

    // render icons
    for( INDEX iIcon=0; iIcon<_ctIcons; iIcon++)
    {
      // if level's icon should be rendered
      if( iIcon!=iCover && (ulLevelMask & (1UL<<iIcon)))
      {
        PIX pixX = (PIX) (_upMap.locations[iIcon].x*fStretch+pixC1S);
        PIX pixY = (PIX) (_upMap.locations[iIcon].y*fStretch+pixR1S);
        CTextureObject *pto = &_atoIcons[iIcon];
        PIX pixImgW = (PIX) (((CTextureData *)pto->GetData())->GetPixWidth()*fStretch);
        PIX pixImgH = (PIX) (((CTextureData *)pto->GetData())->GetPixHeight()*fStretch);
        pdp->PutTexture( pto, PIXaabbox2D( PIX2D(pixX, pixY), PIX2D(pixX+pixImgW, pixY+pixImgH)), C_WHITE|255);
      }
    }
  }

  // render paths
  const COLOR colPath = (COLOR)_upMap.color("path", C_WHITE|255);
  for( INDEX iPrevLevelBit=0; iPrevLevelBit<_ctIcons; iPrevLevelBit++)
  for( size_t iPath=0; iPath<_upMap.locations[iPrevLevelBit].paths.size(); iPath++)
  {
    const Se1UiMapPath &path = _upMap.locations[iPrevLevelBit].paths[iPath];
    const INDEX iNextLevelBit = path.to;
    if (iNextLevelBit < 0 || iNextLevelBit >= _ctIcons) continue;

    // if path dots should be rendered:
    // if path src and dst levels were discovered and secret level isn't inbetween or hasn't been discovered
    if( ulLevelMask&(1UL<<iPrevLevelBit) &&
        ulLevelMask&(1UL<<iNextLevelBit) &&
        ((iNextLevelBit-iPrevLevelBit)==1 || !(ulLevelMask&(1UL<<(iNextLevelBit-1)))))
    {
      for( size_t iDot=0; iDot<path.dots.size(); iDot++)
      {
        PIX pixDotX=(PIX) (pixC1S+path.dots[iDot].first*fStretch);
        PIX pixDotY=(PIX) (pixR1S+path.dots[iDot].second*fStretch);
        pdp->PutTexture( &_toPathDot, PIXaabbox2D( PIX2D(pixDotX, pixDotY), PIX2D(pixDotX+8*fStretch, pixDotY+8*fStretch)),
          colPath);
      }
    }
  }

  if( pphi != NULL)
  {
    // set font
    pdp->SetFont( _pfdDisplayFont);
    pdp->SetTextScaling( fStretch);
    pdp->SetTextAspect( 1.0f);

    // level name and progress dots under it; over the cover they sit elsewhere
    const FLOAT fPosX = (FLOAT)l.value(bCover ? "cover_text_x" : "text_x", 0);
    const FLOAT fPosY = (FLOAT)l.value(bCover ? "cover_text_y" : "text_y", 0);
    const COLOR colText = (COLOR)_upMap.color(bCover ? "cover_text" : "text", C_WHITE|255);
    const COLOR colOn   = (COLOR)_upMap.color("progress_on", colText|255);
    const COLOR colOff  = (COLOR)_upMap.color("progress_off", C_WHITE|64);
    const FLOAT fDotDY  = (FLOAT)l.value("progress_dy", 29);
    const BOOL bShadow  = l.value("progress_shadow", 0) != 0;

    PIX pixhtcx = (PIX) (pixC1S+fPosX*fStretch);
    PIX pixhtcy = (PIX) (pixR1S+fPosY*fStretch);
    pdp->PutTextC( pphi->phi_strDescription, pixhtcx, pixhtcy, colText);
    for( INDEX iProgresDot=0; iProgresDot<16; iProgresDot+=1)
    {
      PIX pixDotX = (PIX) (pixC1S+((fPosX-68)+iProgresDot*8)*fStretch);
      PIX pixDotY = (PIX) (pixR1S+(fPosY+fDotDY)*fStretch);
      const COLOR colDot = (iProgresDot>pphi->phi_fCompleted*16) ? colOff : colOn;
      if (bShadow) {
        pdp->PutTexture( &_toPathDot, PIXaabbox2D( PIX2D(pixDotX, pixDotY),
          PIX2D(pixDotX+2+8*fStretch, pixDotY+2+8*fStretch)), C_BLACK|255);
      }
      pdp->PutTexture( &_toPathDot, PIXaabbox2D( PIX2D(pixDotX, pixDotY),
        PIX2D(pixDotX+8*fStretch, pixDotY+8*fStretch)), colDot);
    }
  }

  // free textures used in map rendering
  ReleaseMapData();
}
