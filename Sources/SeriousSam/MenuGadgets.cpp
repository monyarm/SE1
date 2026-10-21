/* Copyright (c) 2002-2012 Croteam Ltd. All rights reserved. */

#include "SeriousSam/StdH.h"
#include <stdint.h>
#include <Engine/Game/Se1Config.h>
#include <Engine/Base/KeyNames.h>
#include "MenuPrinting.h"
#include <Game/LCDDrawing.h>
#include <Engine/CurrentVersion.h>
#include "LevelInfo.h"
#include "VarList.h"

extern CFontData _fdBig;
extern CFontData _fdMedium;
extern CFontData _fdSmall;
extern CSoundData *_psdSelect;

CMenuGadget *_pmgLastActivatedGadget = NULL;

//##############################################################################################################################3
//##############################################################################################################################3
//##############################################################################################################################3
__extern FLOAT _fGlobalTopAdjuster = 0.15f;
__extern FLOAT _fGlobalInfoAdjuster = 0.05f;
__extern FLOAT _fGlobalProfileFOVAdjuster = 90.0f;
ENGINE_API extern FLOAT _fWeaponFOVAdjuster;
//##############################################################################################################################3
//##############################################################################################################################3
//##############################################################################################################################3

extern CSoundData *_psdPress;
extern PIX  _pixCursorPosI;
extern PIX  _pixCursorPosJ;
extern INDEX sam_bWideScreen;

BOOL _bDefiningKey = FALSE;
BOOL _bEditingString = FALSE;


CMenuGadget::CMenuGadget( void)
{
  mg_pmgLeft = NULL;
  mg_pmgRight = NULL;
  mg_pmgUp = NULL;
  mg_pmgDown = NULL;

  mg_bVisible = TRUE;
  mg_bEnabled = TRUE;
  mg_bLabel = FALSE;
  mg_bFocused = FALSE;
  mg_iInList = -1;    // not in list
}

void CMenuGadget::OnActivate( void)
{
  NOTHING;
}

// return TRUE if handled
BOOL CMenuGadget::OnKeyDown( int iVKey)
{
  // if return pressed
  if( iVKey==VK_RETURN || iVKey==VK_LBUTTON) {
    // activate
    OnActivate();
    // key is handled
    return TRUE;
  }
  // key is not handled
  return FALSE;
}


BOOL CMenuGadget::OnChar(MSG msg)
{
  // key is not handled
  return FALSE;
}


void CMenuGadget::OnSetFocus( void)
{
  mg_bFocused = TRUE;
  if( !IsSeparator())
  {
    PlayMenuSound(_psdSelect);
    IFeel_PlayEffect("Menu_select");
  }
}

void CMenuGadget::OnKillFocus( void)
{
  mg_bFocused = FALSE;
}

void CMenuGadget::Appear( void)
{
  mg_bVisible = TRUE;
}

void CMenuGadget::Disappear( void)
{
  mg_bVisible = FALSE;
  mg_bFocused = FALSE;
}

void CMenuGadget::Think( void)
{
}
void CMenuGadget::OnMouseOver(PIX pixI, PIX pixJ)
{
}

// get current color for the gadget
COLOR CMenuGadget::GetCurrentColor(void)
{
  // use normal colors
  COLOR colUnselected = _pGame->LCDGetColor(C_GREEN, "unselected");
  COLOR colSelected   = _pGame->LCDGetColor(C_WHITE, "selected");
  // if disabled
  if (!mg_bEnabled) {
    // use a bit darker colors
    colUnselected = _pGame->LCDGetColor(C_dGREEN, "disabled unselected");
    colSelected   = _pGame->LCDGetColor(C_GRAY, "disabled selected");
    // if label
    if (mg_bLabel) {
      // use white
      colUnselected = colSelected = _pGame->LCDGetColor(C_WHITE, "label");
    }
  }
  // use unselected color
  COLOR colRet = colUnselected;
  // if selected
  if( mg_bFocused) {
    // oscilate towards selected color
    FLOAT tmNow = _pTimer->GetHighPrecisionTimer().GetSeconds();
    colRet = LerpColor( (colUnselected>>1)&0x7F7F7F7F, colSelected, sin(tmNow*10.0f)*0.5f+0.5f);
  }

  return colRet|CT_OPAQUE;
}

void CMenuGadget::Render( CDrawPort *pdp)
{
}

void CMGTitle::Render( CDrawPort *pdp)
{
  SetFontTitle(pdp);

  PIXaabbox2D box = FloatBoxToPixBox(pdp, mg_boxOnScreen);
  PIX pixI = box.Center()(1);
  PIX pixJ = box.Min()(2);

  pdp->PutTextC( mg_strText, pixI, pixJ, _pGame->LCDGetColor(C_WHITE|CT_OPAQUE, "title"));
}

CMGButton::CMGButton( void)
{
  mg_pActivatedFunction = NULL;
  mg_iIndex = 0;
  mg_iCenterI = 0;
  mg_iTextMode = 1;
  mg_bfsFontSize = BFS_MEDIUM;
  mg_iCursorPos = -1;
  mg_bRectangle = FALSE;
  mg_bMental = FALSE;
  // static buttons got these zeroed for free; a button made at run time does not
  mg_bEditing = FALSE;
  mg_bHighlighted = FALSE;
}


void CMGButton::SetText( CTString strNew)
{
  mg_strText = strNew;
}


void CMGButton::OnActivate( void)
{
  if( mg_pActivatedFunction!=NULL && mg_bEnabled)
  {
    PlayMenuSound(_psdPress);
    IFeel_PlayEffect("Menu_press");
    _pmgLastActivatedGadget = this;
    (*mg_pActivatedFunction)();
  }
}


BOOL CMGVarButton::IsSeparator(void)
{
  if( mg_pvsVar==NULL) return FALSE;
  return mg_pvsVar->vs_bSeparator;
}


BOOL CMGVarButton::IsEnabled(void)
{
  return( _gmRunningGameMode==GM_NONE
       || mg_pvsVar==NULL
       || mg_pvsVar->vs_bCanChangeInGame);
}

 
void CMGButton::Render( CDrawPort *pdp)
{
  if (mg_bfsFontSize==BFS_LARGE) {
    SetFontBig(pdp);
  } else if (mg_bfsFontSize==BFS_MEDIUM) {
    SetFontMedium(pdp);
  } else {
    ASSERT(mg_bfsFontSize==BFS_SMALL);
    SetFontSmall(pdp);
  }
  pdp->SetTextMode(mg_iTextMode);

  PIXaabbox2D box = FloatBoxToPixBox(pdp, mg_boxOnScreen);
  COLOR col = GetCurrentColor();
  if(mg_bEditing) {
    col = _pGame->LCDGetColor(C_GREEN|0xFF, "editing");
  }
  
  COLOR colRectangle = col;
  if( mg_bHighlighted) {
    col = _pGame->LCDGetColor(C_WHITE|0xFF, "hilited");
    if( !mg_bFocused) {
      colRectangle = _pGame->LCDGetColor(C_WHITE|0xFF, "hilited rectangle");
    }
  }
  if (mg_bMental) {
    FLOAT tmIn   = 0.2f;
    FLOAT tmOut  = 1.0f;
    FLOAT tmFade = 0.1f;
    FLOAT tmExist = tmFade+tmIn+tmFade;
    FLOAT tmTotal = tmFade+tmIn+tmFade+tmOut;
    
    FLOAT tmTime = _pTimer->GetHighPrecisionTimer().GetSeconds();
    FLOAT fFactor = 1;
    if (tmTime>0.1f) {
      tmTime = fmod(tmTime, tmTotal);
      fFactor = CalculateRatio(tmTime, 0, tmExist, tmFade/tmExist, tmFade/tmExist);
    }
    col = (col&~0xFF)|INDEX(0xFF*fFactor);
  }

  if( mg_bRectangle) {
    // put border
    const PIX pixLeft   = box.Min()(1);
    const PIX pixUp     = box.Min()(2)-3;
    const PIX pixWidth  = box.Size()(1)+1;
    const PIX pixHeight = box.Size()(2);
    pdp->DrawBorder( pixLeft, pixUp, pixWidth, pixHeight, colRectangle);
  }

  if( mg_bEditing) {
    // put border
    PIX pixLeft   = box.Min()(1);
    PIX pixUp     = box.Min()(2)-3;
    PIX pixWidth  = box.Size()(1)+1;
    PIX pixHeight = box.Size()(2);
    if (mg_strLabel!="") {
      pixLeft = (PIX) (box.Min()(1)+box.Size()(1)*0.55f);
      pixWidth = (PIX) (box.Size()(1)*0.45f+1);
    }
    pdp->Fill( pixLeft, pixUp, pixWidth, pixHeight, _pGame->LCDGetColor(C_dGREEN|0x40, "edit fill"));
  }


  INDEX iCursor = mg_iCursorPos;

  // print text
  if (mg_strLabel!="") {
    PIX pixIL = (PIX) (box.Min()(1)+box.Size()(1)*0.45f);
    PIX pixIR = (PIX) (box.Min()(1)+box.Size()(1)*0.55f);
    PIX pixJ  = (PIX) (box.Min()(2));

    pdp->PutTextR( mg_strLabel, pixIL, pixJ, col);
    pdp->PutText( mg_strText, pixIR, pixJ, col);
  } else {
    CTString str = mg_strText;
    if (pdp->dp_FontData->fd_bFixedWidth) {
      str = str.Undecorated();
      //INDEX iLen = str.Length();
      INDEX iMaxLen = ClampDn(box.Size()(1)/(pdp->dp_pixTextCharSpacing+pdp->dp_FontData->fd_pixCharWidth), (PIX)1);
      if (iCursor>=iMaxLen) {
        str.TrimRight(iCursor);
        str.TrimLeft(iMaxLen);
        iCursor = iMaxLen;
      } else {
        str.TrimRight(iMaxLen);
      }
    }
         if( mg_iCenterI==-1) pdp->PutText(  str, box.Min()(1),    box.Min()(2), col);
    else if( mg_iCenterI==+1) pdp->PutTextR( str, box.Max()(1),    box.Min()(2), col);
    else                      pdp->PutTextC( str, box.Center()(1), box.Min()(2), col);
  }

  // put cursor if editing
  if( mg_bEditing && (((ULONG)(_pTimer->GetRealTimeTick()*2))&1)) {
    PIX pixX = box.Min()(1) + GetCharOffset( pdp, iCursor);
    if (mg_strLabel!="") {
      pixX += (PIX) (box.Size()(1)*0.55f);
    }
    PIX pixY = (PIX) (box.Min()(2));
    if (!pdp->dp_FontData->fd_bFixedWidth) {
      pixY -= (PIX) (pdp->dp_fTextScaling *2);
    }
    pdp->PutText( "|", pixX, pixY, _pGame->LCDGetColor(C_WHITE|0xFF, "editing cursor"));
  }
}


PIX CMGButton::GetCharOffset( CDrawPort *pdp, INDEX iCharNo)
{
  if (pdp->dp_FontData->fd_bFixedWidth) {
    return ((PIX) ((pdp->dp_FontData->fd_pixCharWidth+pdp->dp_pixTextCharSpacing)*(iCharNo-0.5f)));
  }
  CTString strCut(mg_strText);
  strCut.TrimLeft( strlen(mg_strText)-iCharNo);
  PIX pixFullWidth = pdp->GetTextWidth(mg_strText);
  PIX pixCutWidth  = pdp->GetTextWidth(strCut);
  // !!!! not implemented for different centering
  return pixFullWidth-pixCutWidth;
}

CMGModel::CMGModel(void)
{
  mg_fFloorY = 0;
}

void CMGUIPreview::Render( CDrawPort *pdp)
{
  if (pdp == NULL) return;
  PIXaabbox2D box = FloatBoxToPixBox(pdp, mg_boxOnScreen);

  // Show the preset the player is pointing at: moving onto a row in the list shows
  // what that one looks like before it is applied, which is the whole reason the
  // options are a list rather than a cycle. With nothing pointed at, show the
  // screen's own pick, then the shipped default.
  Se1UiPreset preset;
  std::string strMissing;
  const CTString strScreen = CMGUIPreset::GetPreviewScreen(mg_strScreen);
  const CTString strHover = CMGUIPreset::GetPreviewed(strScreen);
  BOOL bOk = FALSE;
  if (strHover != "") {
    bOk = SE_ConfigGetUiPreset(strScreen, (const char *)strHover, preset);
  }
  if (!bOk) {
    bOk = SE_ConfigGetUiSelected(strScreen,
                             (const char *)CMGUIPreset::GetPreviewSymbol(mg_strSymbol), preset);
  }
  if (!bOk) {
    bOk = SE_ConfigGetUiDefault(strScreen, preset);
  }
  const BOOL bUsable = bOk && SE_ConfigVerifyUiPreset(preset, strMissing);

  CDrawPort dpPreview(pdp, box);
  if (!dpPreview.Lock()) return;
  dpPreview.Fill(C_BLACK|255);

  PIX pixW = dpPreview.GetWidth();
  PIX pixH = dpPreview.GetHeight();

  // Every screen in this preview lays itself out in pixels of the port it is given,
  // so draw into a box the shape of the window: a square box would stretch the
  // vertical metrics and put the HUD's right-hand column in the wrong place.
  // A miniature of the window: its shape, so a widescreen HUD previews as it plays.
  const FLOAT fAspect = (FLOAT)pdp->dp_Raster->ra_Width/Max(pdp->dp_Raster->ra_Height, (PIX)1);
  const PIX pixScrW = mg_bFill ? pixW : (pixH*fAspect < pixW) ? PIX(pixH*fAspect) : pixW;
  const PIX pixScrH = mg_bFill ? pixH : PIX(pixScrW/fAspect);
  const PIXaabbox2D boxScr(PIX2D((pixW-pixScrW)/2, (pixH-pixScrH)/2),
                           PIX2D((pixW-pixScrW)/2+pixScrW, (pixH-pixScrH)/2+pixScrH));
  CDrawPort dpScreen(&dpPreview, boxScr);
  const BOOL bScreen = dpScreen.Lock();

  const BOOL bHud = (strScreen == "hud");
  dpPreview.SetFont(_pfdDisplayFont);

  if (!bScreen) {
    // no port, nothing to draw into
  } else if (!bUsable) {
    dpScreen.SetFont(_pfdDisplayFont);
    const CTString strWhy = bOk ? CTString(TRANS("unavailable, missing: ")) + strMissing.c_str()
                                : CTString(TRANS("no preset for this game"));
    dpScreen.PutTextC(strWhy, PIX(pixScrW/2), PIX(pixScrH/2), C_WHITE|255);
  } else if (bHud) {
    // The HUD is drawn by the entity module, which the exe cannot link; the module
    // exposes it as a shell symbol.
    // Tell the module which preset to draw: the one pointed at, or nothing when the
    // pointer is on a HUD option instead of a preset row. Without this the preview
    // would always draw the applied preset's icons, so hovering the other game's
    // preset would show no icon change at all.
    {
      CTString strCmd;
      strCmd.PrintF("ui_strPreviewHud=\"%s\";", (const char *)strHover);
      _pShell->Execute(strCmd);
    }
    CShellSymbol *pss = _pShell->GetSymbol("plr_RenderHudPreview", /*bDeclaredOnly=*/TRUE);
    if (pss != NULL && pss->ss_pvValue != NULL) {
      // Two 32-bit halves: the shell's argument type is INDEX, so a pointer cannot
      // be passed as one value without being truncated.
      void (*pfnRender)(INDEX, INDEX) = (void (*)(INDEX, INDEX))pss->ss_pvValue;
      const uintptr_t uiDrawport = (uintptr_t)&dpScreen;
      pfnRender((INDEX)(uint32_t)(uiDrawport & 0xFFFFFFFFu),
                (INDEX)(uint32_t)(uiDrawport >> 32));
    } else {
      dpScreen.PutTextC(TRANS("HUD preview unavailable"), PIX(pixScrW/2), PIX(pixScrH/2), C_WHITE|255);
    }
    // Leave the module on its applied preset; nothing else should draw through this.
    _pShell->Execute("ui_strPreviewHud=\"\";");
  } else {
    // The screen itself, drawn by the game module that owns it: the same console
    // frame, NETRICSA chrome or loading bar the game shows, with sample content.
    // The exe cannot link those renderers, so this goes through CGame.
    _pGame->LCDRenderScreenPreview(strScreen, &dpScreen, preset.name.c_str());
  }
  if (bScreen) dpScreen.Unlock();

  // Give the drawport back exactly as CMGModel::Render does: the raster lock is a
  // count, and leaving ours held both skips the driver lock for the gadgets that
  // render next and points the LCD at a port that is about to die.
  dpPreview.Unlock();
  pdp->Unlock();
  pdp->Lock();
  _pGame->LCDSetDrawport(pdp);
}

void CMGHeading::Render( CDrawPort *pdp)
{
  SetFontMedium(pdp);
  PIXaabbox2D box = FloatBoxToPixBox(pdp, mg_boxOnScreen);
  pdp->PutText(mg_strText, box.Min()(1), box.Min()(2), GetCurrentColor());
}

// The preset the menu is pointing at, which the preview follows. Module scope
// because the preview and the preset rows are separate gadget lists that only meet
// here.
static CTString _strUIPreviewScreen;
static CTString _strUIPreviewSymbol;
static CTString _strUIPreviewPreset;

// The HUD's textures belong to the entity module. Ask it to load the preset the
// preview is about to show, here in menu logic rather than during a draw: reloading
// them from inside DrawHUD left the preview drawing text over an empty panel.
static void UIPrepareHudPreset(const CTString &strPreset)
{
  if (_pShell->GetSymbol("plr_PrepareHudPreset", /*bDeclaredOnly=*/TRUE) == NULL) return;
  CTString strCmd;
  // Set the same symbol Render uses, then reload; an argument would have to survive
  // the shell's type marshalling, and this path already has the symbol.
  strCmd.PrintF("ui_strPreviewHud=\"%s\"; plr_PrepareHudPreset();", (const char *)strPreset);
  _pShell->Execute(strCmd);
}

void CMGUIPreset::PointAt(const CTString &strScreen, const CTString &strSymbol,
                          const CTString &strPreset)
{
  _strUIPreviewScreen = strScreen;
  _strUIPreviewSymbol = strSymbol;
  _strUIPreviewPreset = strPreset;
  if (strScreen == "hud") UIPrepareHudPreset(strPreset);
}

const CTString &CMGUIPreset::GetPreviewSymbol(const CTString &strDefault)
{
  return _strUIPreviewSymbol != "" ? _strUIPreviewSymbol : strDefault;
}

const CTString &CMGUIPreset::GetPreviewScreen(const CTString &strDefault)
{
  static const CTString strNone;
  return _strUIPreviewScreen != "" ? _strUIPreviewScreen : strDefault;
}

const CTString &CMGUIPreset::GetPreviewed(const CTString &strScreen)
{
  static const CTString strNone;
  return _strUIPreviewScreen == strScreen ? _strUIPreviewPreset : strNone;
}

void CMGUIPreset::ClearPreview(void)
{
  const BOOL bWasHud = (_strUIPreviewScreen == "hud");
  _strUIPreviewScreen = "";
  _strUIPreviewSymbol = "";
  _strUIPreviewPreset = "";
  // Back to the applied HUD; otherwise the game would keep drawing with whichever
  // preset the preview loaded last.
  if (bWasHud) UIPrepareHudPreset("");
}

void CMGUIPreset::OnSetFocus(void)
{
  // The base marks the row focused and plays the select sound; without it the row
  // can never become the active gadget, so clicks and arrows would not reach it.
  CMGButton::OnSetFocus();
  // Point the preview at this preset, so what the list highlights is what the
  // preview shows. An unusable row clears the preset rather than previewing a look
  // this game cannot produce.
  PointAt(mg_strScreen, mg_strSymbol, mg_bUsable ? mg_strPreset : CTString(""));
}

void CMGUIPreset::OnActivate(void)
{
  if (!mg_bUsable) {
    // Listed so the choice is visible, but this game has not got its files.
    CPrintF("[ui] preset '%s' is not available for this game\n", (const char *)mg_strPreset);
    return;
  }
  // The pick is held like every other option: a `persistent` shell symbol, saved
  // with the rest of the settings.
  if (_pShell != NULL && mg_strSymbol != "") {
    CTString strCmd;
    strCmd.PrintF("%s=\"%s\";", (const char *)mg_strSymbol, (const char *)mg_strPreset);
    _pShell->Execute(strCmd);
  }
  if (mg_pActivatedFunction != NULL) {
    mg_pActivatedFunction();
  }
}

void CMGUIPreset::Render( CDrawPort *pdp)
{
  if (mg_bUsable && !mg_bApplied) {
    CMGButton::Render(pdp);
    return;
  }
  // Say which preset is in force, and keep an unusable one readable: knowing a preset
  // exists matters even when this game cannot draw it.
  SetFontMedium(pdp);
  PIXaabbox2D box = FloatBoxToPixBox(pdp, mg_boxOnScreen);
  const CTString strText = mg_strPreset
    + (mg_bUsable ? CTString(TRANSV(" (current)")) : CTString(" *"))
    + (mg_bFocused ? CTString(" [selected]") : CTString(""));
  const COLOR col = !mg_bUsable ? _pGame->LCDGetColor(C_mdGRAY|0xFF, "preset unavailable")
                     : mg_bFocused  ? _pGame->LCDGetColor(C_WHITE|0xFF, "hilited")
                                    : _pGame->LCDGetColor(C_GREEN|0xFF, "combo item");
  // Centred like every other button row: a marker that moved the text would make the
  // list look ragged.
  pdp->PutTextC(strText, box.Center()(1), box.Min()(2), col);
}

void CMGModel::Render( CDrawPort *pdp)
{
  // if no model
  if (mg_moModel.GetData()==NULL) {
    // just render text
    mg_strText = TRANS("No model");
    CMGButton::Render(pdp);
    return;
  }

  // get position on screen
  PIXaabbox2D box = FloatBoxToPixBox(pdp, mg_boxOnScreen);
  CDrawPort dpModel(pdp, box);
  dpModel.Lock();
  dpModel.FillZBuffer(1.0f);

  _pGame->LCDSetDrawport(&dpModel);
  // clear menu here
  dpModel.Fill(C_BLACK|255);
  _pGame->LCDRenderBackground("model");

  // prepare projection
  CRenderModel rmRenderModel;
  CPerspectiveProjection3D pr;
  //pr.FOVL() = sam_bWideScreen ? AngleDeg(45.0f) : AngleDeg(30.0f);
  pr.FOVL() = AngleDeg(_fGlobalProfileFOVAdjuster);
  // The FOV spans the width, framed for the player profile's tall box. A box wider
  // than that (the model picker's) keeps the profile's vertical framing instead, or
  // the model would grow with the width and leave the box at the top and bottom.
  {
    const FLOAT fRefTanV = 0.545f*480.0f/(0.285f*640.0f)*Tan(AngleDeg(_fGlobalProfileFOVAdjuster)/2);
    const FLOAT fTanH = fRefTanV*dpModel.GetWidth()/Max(1.0f, (FLOAT)dpModel.GetHeight());
    if (fTanH > Tan(pr.FOVL()/2)) pr.FOVL() = 2*ATan(fTanH);
  }

  pr.ScreenBBoxL() = FLOATaabbox2D(
    FLOAT2D(0.0f, 0.0f),
    FLOAT2D((float)dpModel.GetWidth(), (float)dpModel.GetHeight())
  );
  pr.AspectRatioL() = 1.0f;
  pr.FrontClipDistanceL() = 0.3f;
  pr.ViewerPlacementL() = CPlacement3D(FLOAT3D(0,0,0), ANGLE3D(0,0,0));
  
  // initialize remdering
  CAnyProjection3D apr;
  apr = pr;
  BeginModelRenderingView(apr, &dpModel);
  rmRenderModel.rm_vLightDirection = FLOAT3D( 0.2f, -0.2f, -0.2f);

  // if model needs floor
  if (mg_moFloor.GetData()!=NULL) {
    // set floor's position
    CPlacement3D pl = mg_plModel;
    pl.pl_OrientationAngle = ANGLE3D(0,0,0);
    pl.pl_PositionVector = mg_plModel.pl_PositionVector;
    pl.pl_PositionVector(2) += mg_fFloorY;
    rmRenderModel.SetObjectPlacement(pl);

    // render the floor
    rmRenderModel.rm_colLight   = C_WHITE;
    rmRenderModel.rm_colAmbient = C_WHITE;
    mg_moFloor.SetupModelRendering( rmRenderModel);
    mg_moFloor.RenderModel( rmRenderModel);
  }

  // set model's position
  CPlacement3D pl;
  pl.pl_OrientationAngle = mg_plModel.pl_OrientationAngle;
  pl.pl_PositionVector = mg_plModel.pl_PositionVector;
  extern FLOAT sam_fPlayerOffset;
  pl.pl_PositionVector(3) += sam_fPlayerOffset;
  rmRenderModel.SetObjectPlacement(pl);

  // render the model
  rmRenderModel.rm_colLight   = LerpColor(C_BLACK, C_WHITE, 0.4f)|CT_OPAQUE;
  rmRenderModel.rm_colAmbient = LerpColor(C_BLACK, C_WHITE, 0.2f)|CT_OPAQUE;
  mg_moModel.SetupModelRendering( rmRenderModel);
  FLOATplane3D plFloorPlane = FLOATplane3D( FLOAT3D( 0.0f, 1.0f, 0.0f), 
    mg_plModel.pl_PositionVector(2)+mg_fFloorY);
  FLOAT3D vShadowLightDir = FLOAT3D( -0.2f, -0.4f, -0.6f);
  CPlacement3D plLightPlacement = CPlacement3D( 
    mg_plModel.pl_PositionVector+
      vShadowLightDir*mg_plModel.pl_PositionVector(3)*5, 
    ANGLE3D(0,0,0));
  mg_moModel.RenderShadow( rmRenderModel, plLightPlacement, 200.0f, 200.0f, 1.0f, plFloorPlane);
  mg_moModel.RenderModel( rmRenderModel);
  EndModelRenderingView();

  _pGame->LCDScreenBox(_pGame->LCDGetColor(C_GREEN, "model box")|GetCurrentColor());

  dpModel.Unlock();

  pdp->Unlock();
  pdp->Lock();
  _pGame->LCDSetDrawport(pdp);

  // print the model name
  {
    // just under the model box, whatever size the box is
    const FLOATaabbox2D boxName(FLOAT2D(mg_boxOnScreen.Min()(1), mg_boxOnScreen.Max()(2)),
                                FLOAT2D(mg_boxOnScreen.Max()(1), mg_boxOnScreen.Max()(2)+0.04f));
    PIXaabbox2D box = FloatBoxToPixBox(pdp, boxName);
    COLOR col = GetCurrentColor();

    PIX pixI = box.Min()(1);
    PIX pixJ = box.Max()(2);
    pdp->PutText( mg_strText, pixI, pixJ, col);
  }
}


// ------- Edit gadget implementation
CMGEdit::CMGEdit(void)
{
  mg_pstrToChange   = NULL;
  mg_ctMaxStringLen = 70;
  Clear();
}


void CMGEdit::Clear(void)
{
  mg_iCursorPos = 0;
  mg_bEditing   = FALSE;
  _bEditingString = FALSE;
}


void CMGEdit::OnActivate(void)
{
  if (!mg_bEnabled) {
    return;
  }
  ASSERT( mg_pstrToChange != NULL);
  PlayMenuSound( _psdPress);
  IFeel_PlayEffect("Menu_press");
  SetText( mg_strText);
  mg_iCursorPos = strlen(mg_strText);
  mg_bEditing = TRUE;
  _bEditingString = TRUE;
}


// focus lost
void CMGEdit::OnKillFocus(void)
{
  // go out of editing mode
  if( mg_bEditing) {
    OnKeyDown(VK_RETURN);
    Clear();
  }
  // proceed
  CMenuGadget::OnKillFocus();
}


// helper function for deleting char(s) from string
static void Key_BackDel( CTString &str, INDEX &iPos, BOOL bShift, BOOL bRight)
{
  // do nothing if string is empty
  INDEX ctChars = strlen(str);
  if( ctChars==0) return;
  if( bRight && iPos<ctChars) {  // DELETE key
    if( bShift) {
      // delete to end of line
      str.TrimRight(iPos);
    } else {
      // delete only one char
      str.DeleteChar(iPos);
    }  
  }
  if( !bRight && iPos>0) {       // BACKSPACE key
    if( bShift) {
      // delete to start of line
      str.TrimLeft(ctChars-iPos);
      iPos=0;
    } else {
      // delete only one char
      str.DeleteChar(iPos-1);
      iPos--;
    }  
  }
}

// key/mouse button pressed
BOOL CMGEdit::OnKeyDown( int iVKey)
{
  // if not in edit mode
  if( !mg_bEditing) {
    // behave like normal gadget
    return CMenuGadget::OnKeyDown(iVKey);
  }

  // finish editing?
  BOOL bShift = GetKeyState(VK_SHIFT) & 0x8000;
  switch( iVKey) {
  case VK_UP: case VK_DOWN:        
  case VK_RETURN:  case VK_LBUTTON: *mg_pstrToChange = mg_strText;  Clear(); OnStringChanged();  break;
  case VK_ESCAPE:  case VK_RBUTTON:  mg_strText = *mg_pstrToChange; Clear(); OnStringCanceled(); break;
  case VK_LEFT:    if( mg_iCursorPos > 0)                  mg_iCursorPos--;  break;
  case VK_RIGHT:   if( mg_iCursorPos < static_cast<INDEX>(strlen(mg_strText))) mg_iCursorPos++;  break;
  case VK_HOME:    mg_iCursorPos = 0;                   break;
  case VK_END:     mg_iCursorPos = strlen(mg_strText);  break;
  case VK_BACK:    Key_BackDel( mg_strText, mg_iCursorPos, bShift, FALSE);  break;
  case VK_DELETE:  Key_BackDel( mg_strText, mg_iCursorPos, bShift, TRUE);   break;
  default:  break; // ignore all other special keys
  }

  // key is handled
  return TRUE;
}


// char typed
BOOL CMGEdit::OnChar( MSG msg)
{
  // if not in edit mode
  if( !mg_bEditing) {
    // behave like normal gadget
    return CMenuGadget::OnChar(msg);
  }
  // only chars are allowed
  const INDEX ctFullLen  = mg_strText.Length();
  const INDEX ctNakedLen = mg_strText.LengthNaked();
  mg_iCursorPos = Clamp( mg_iCursorPos, (INDEX)0, ctFullLen);
  int iVKey = msg.wParam;
  if( isprint(iVKey) && ctNakedLen<=mg_ctMaxStringLen) {
    mg_strText.InsertChar( mg_iCursorPos, (char)iVKey);
    mg_iCursorPos++;
  }
  // key is handled
  return TRUE;
}


void CMGEdit::Render( CDrawPort *pdp)
{
  if( mg_bEditing) {
    mg_iTextMode = -1;
  } else if( mg_bFocused) {
    mg_iTextMode = 0;
  } else {
    mg_iTextMode = 1;
  }
  if (mg_strText=="" && !mg_bEditing) {
    if (mg_bfsFontSize==BFS_SMALL) {
      mg_strText="*";
    } else {
      mg_strText=TRANS("<none>");
    }
    CMGButton::Render(pdp);
    mg_strText="";
  } else {
    CMGButton::Render(pdp);
  }
}
void CMGEdit::OnStringChanged(void)
{
}
void CMGEdit::OnStringCanceled(void)
{
}


void CMGArrow::Render( CDrawPort *pdp)
{
  SetFontMedium(pdp);

  PIXaabbox2D box = FloatBoxToPixBox(pdp, mg_boxOnScreen);
  COLOR col = GetCurrentColor();

  CTString str;
  if (mg_adDirection==AD_NONE) {
    str = "???";
  } else if (mg_adDirection==AD_UP) {
    str = TRANS("Page Up");
  } else if (mg_adDirection==AD_DOWN) {
    str = TRANS("Page Down");
  } else {
    ASSERT(FALSE);
  }
  PIX pixI = box.Min()(1);
  PIX pixJ = box.Min()(2);
  pdp->PutText( str, pixI, pixJ, col);
}

void CMGArrow::OnActivate(void)
{
  if (mg_adDirection==AD_UP) {
    pgmCurrentMenu->ScrollList(-3);
  } else if (mg_adDirection==AD_DOWN) {
    pgmCurrentMenu->ScrollList(+3);
  }
}

#define HSCOLUMNS 6
CTString strHighScores[HIGHSCORE_COUNT+1][HSCOLUMNS];
FLOAT afI[HSCOLUMNS] = {
  0.12f, 0.15f, 0.6f, 0.7f, 0.78f, 0.9f
};

void CMGHighScore::Render( CDrawPort *pdp)
{
  SetFontMedium(pdp);

  COLOR colHeader = _pGame->LCDGetColor(C_GREEN|255, "hiscore header");
  COLOR colData = _pGame->LCDGetColor(C_mdGREEN|255, "hiscore data");
  COLOR colLastSet = _pGame->LCDGetColor(C_mlGREEN|255, "hiscore last set");
  INDEX iLastSet = _pGame->gm_iLastSetHighScore;

  CTString strText;
  
  strHighScores[0][0] = TRANS("No.");
  strHighScores[0][1] = TRANS("Player Name");
  strHighScores[0][2] = TRANS("Difficulty");
  strHighScores[0][3] = TRANS("Time");
  strHighScores[0][4] = TRANS("Kills");
  strHighScores[0][5] = TRANS("Score");

  {for (INDEX i=0; i<HIGHSCORE_COUNT; i++) {
    switch(_pGame->gm_ahseHighScores[i].hse_gdDifficulty) {
    default:
      ASSERT(FALSE);
#ifdef PLATFORM_FREEBSD
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wenum-constexpr-conversion"
    case (CSessionProperties::GameDifficulty)-100:
#pragma clang diagnostic pop
#else
	case (CSessionProperties::GameDifficulty)-100:
#endif
      strHighScores[i+1][1] = "---";
      continue;
      break;
    case CSessionProperties::GD_TOURIST:
      strHighScores[i+1][2] = TRANS("Tourist");
      break;
    case CSessionProperties::GD_EASY:
      strHighScores[i+1][2] = TRANS("Easy");
      break;
    case CSessionProperties::GD_NORMAL:
      strHighScores[i+1][2] = TRANS("Normal");
      break;
    case CSessionProperties::GD_HARD:
      strHighScores[i+1][2] = TRANS("Hard");
      break;
    case CSessionProperties::GD_EXTREME:
      strHighScores[i+1][2] = TRANS("Serious");
      break;
    case CSessionProperties::GD_EXTREME+1:
      strHighScores[i+1][2] = TRANS("Mental");
      break;
    }
    strHighScores[i+1][0].PrintF("%d", i+1);
    strHighScores[i+1][1] = _pGame->gm_ahseHighScores[i].hse_strPlayer;
    strHighScores[i+1][3] = TimeToString(_pGame->gm_ahseHighScores[i].hse_tmTime);
    strHighScores[i+1][4].PrintF("%03d", _pGame->gm_ahseHighScores[i].hse_ctKills);
    strHighScores[i+1][5].PrintF("%9d", _pGame->gm_ahseHighScores[i].hse_ctScore);
  }}

  PIX pixJ = (PIX) (pdp->GetHeight()*0.25f);
  {for (INDEX iRow=0; iRow<HIGHSCORE_COUNT+1; iRow++) {
    COLOR col = (iRow==0) ? colHeader : colData;
    if (iLastSet!=-1 && iRow-1==iLastSet) {
      col = colLastSet;
    }
    {for (INDEX iColumn=0; iColumn<HSCOLUMNS; iColumn++) {
      PIX pixI = (PIX) (pdp->GetWidth()*afI[iColumn]);
      if (iColumn==1) {
        pdp->PutText(strHighScores[iRow][iColumn], pixI, pixJ, col);
      } else {
        pdp->PutTextR(strHighScores[iRow][iColumn], pixI, pixJ, col);
      }
    }}
    if (iRow==0) {
      pixJ+=(PIX) (pdp->GetHeight()*0.06f);
    } else {
      pixJ+=(PIX) (pdp->GetHeight()*0.04f);
    }
  }}
}

// ------- Trigger button implementation
INDEX GetNewLoopValue( int iVKey, INDEX iCurrent, INDEX ctMembers)
{
  INDEX iPrev = (iCurrent+ctMembers-1)%ctMembers;
  INDEX iNext = (iCurrent+1)%ctMembers;
  // return and right arrow set new text
  if( iVKey == VK_RETURN || iVKey==VK_LBUTTON || iVKey==VK_RIGHT )
  {
    return iNext;
  }
  // left arrow and backspace sets prev text
  else if( (iVKey == VK_BACK || iVKey==VK_RBUTTON) || (iVKey == VK_LEFT) )
  {
    return iPrev;
  }
  return iCurrent;
}

CMGTrigger::CMGTrigger( void) 
{
  // a trigger made at run time gets no zero-filled statics' defaults
  mg_pPreTriggerChange = NULL;
  mg_astrTexts = NULL;
  mg_ctTexts = 0;
  mg_iSelected = 0;
  mg_pOnTriggerChange = NULL;
  mg_iCenterI = 0;
  mg_bVisual = FALSE;
}

void CMGTrigger::ApplyCurrentSelection(void)
{
  mg_iSelected = Clamp(mg_iSelected, (INDEX)0, mg_ctTexts-1);
  mg_strValue = mg_astrTexts[ mg_iSelected];
}


void CMGTrigger::OnSetNextInList(int iVKey)
{
  if( mg_pPreTriggerChange != NULL) {
    mg_pPreTriggerChange(mg_iSelected);
  }

  mg_iSelected = GetNewLoopValue( iVKey, mg_iSelected, mg_ctTexts);
  mg_strValue = mg_astrTexts[ mg_iSelected];

  if( mg_pOnTriggerChange != NULL) {
    (*mg_pOnTriggerChange)(mg_iSelected);
  }
}


BOOL CMGTrigger::OnKeyDown( int iVKey)
{
  if( (iVKey == VK_RETURN || iVKey==VK_LBUTTON) ||
      (iVKey == VK_LEFT) ||
      (iVKey == VK_BACK || iVKey==VK_RBUTTON) ||
      (iVKey == VK_RIGHT) )
  {
    // key is handled
    if( mg_bEnabled) OnSetNextInList(iVKey);
    return TRUE;
  }
  // key is not handled
  return FALSE;
}


void CMGTrigger::Render( CDrawPort *pdp)
{
  SetFontMedium(pdp);

  PIXaabbox2D box = FloatBoxToPixBox(pdp, mg_boxOnScreen);
  PIX pixIL = (PIX) (box.Min()(1)+box.Size()(1)*0.45f);
  PIX pixIR = (PIX) (box.Min()(1)+box.Size()(1)*0.55f);
  PIX pixJ  = (PIX) (box.Min()(2));

  COLOR col = GetCurrentColor();
  if (!mg_bVisual || mg_strValue=="") {
    CTString strValue = mg_strValue;
    if (mg_bVisual) {
      strValue = TRANS("none");
    }
    if (mg_iCenterI==-1) {
      pdp->PutText( mg_strLabel, box.Min()(1), pixJ, col);
      pdp->PutTextR( strValue, box.Max()(1), pixJ, col);
    } else {
      pdp->PutTextR( mg_strLabel, pixIL, pixJ, col);
      pdp->PutText( strValue, pixIR, pixJ, col);
    }
  } else {
    CTString strLabel = mg_strLabel+": ";
    pdp->PutText(strLabel, box.Min()(1), pixJ, col);
    CTextureObject to;
    try {
      to.SetData_t(mg_strValue);
      //CTextureData *ptd = (CTextureData *)to.GetData();
      PIX pixSize = box.Size()(2);
      PIX pixCX = box.Max()(1)-pixSize/2;
      PIX pixCY = box.Center()(2);
      pdp->PutTexture( &to, PIXaabbox2D( 
        PIX2D(pixCX-pixSize/2, pixCY-pixSize/2), 
        PIX2D(pixCX-pixSize/2+pixSize, pixCY-pixSize/2+pixSize)), C_WHITE|255);
    } catch (const char *strError) {
      CPrintF("%s\n", (const char *)strError);
    }
    to.SetData(NULL);
  }
}

CMGSlider::CMGSlider()
{
  mg_iMinPos = 0;
  mg_iMaxPos = 16;
  mg_iCurPos = 8;
  mg_pOnSliderChange = NULL;
  mg_fFactor = 1.0f;
  mg_bLabelLeft = FALSE;
  mg_bShowValue = FALSE;
}

void CMGSlider::ApplyCurrentPosition( void)
{
  mg_iCurPos = Clamp(mg_iCurPos, mg_iMinPos, mg_iMaxPos);
  // how full the bar is; from the minimum, or a range not starting at 0 never empties
  FLOAT fStretch = FLOAT(mg_iCurPos-mg_iMinPos)/(mg_iMaxPos-mg_iMinPos);
  mg_fFactor = fStretch;

  if (mg_pOnSliderChange!=NULL) {
    mg_pOnSliderChange(mg_iCurPos);
  }
}

void CMGSlider::ApplyGivenPosition( INDEX iMin, INDEX iMax, INDEX iCur)
{
  mg_iMinPos = iMin;
  mg_iMaxPos = iMax;
  mg_iCurPos = iCur;
  ApplyCurrentPosition();
}


BOOL CMGSlider::OnKeyDown( int iVKey)
{
  // 10 and 11 are the scroll wheel (see the WM_MOUSEWHEEL case in SeriousSam.cpp).
  // A wheel notch nudges the slider like left/right does, one step per notch.
  if (iVKey==10 || iVKey==11) {
    if (mg_bEnabled) {
      const BOOL bUp = (iVKey==11);
      mg_iCurPos = Clamp(mg_iCurPos + (bUp ? 1 : -1), mg_iMinPos, mg_iMaxPos);
      ApplyCurrentPosition();
    }
    return TRUE;
  }
  // if scrolling left
  if( (iVKey==VK_BACK || iVKey==VK_LEFT) && mg_iCurPos>mg_iMinPos) {
    mg_iCurPos --;
    ApplyCurrentPosition();
    return TRUE;
  // if scrolling right
  } else if( (iVKey==VK_RETURN || iVKey==VK_RIGHT) && mg_iCurPos<mg_iMaxPos) {
    mg_iCurPos++;
    ApplyCurrentPosition();
    return TRUE;
  // if lmb pressed
  } else if (iVKey==VK_LBUTTON) {
    // A click anywhere on the row sets the value: map its x across the track so the
    // position you click is the position you get. Clicking short of the track clamps
    // to its low end and past it to the high end, rather than doing nothing and
    // leaving the slider where it was.
    extern CDrawPort *pdp;
    PIXaabbox2D boxRow = FloatBoxToPixBox(pdp, mg_boxOnScreen);
    if (boxRow >= PIX2D(_pixCursorPosI, _pixCursorPosJ)) {
      const PIXaabbox2D boxTrack = GetSliderBox();
      const PIX pixTrackW = Max((PIX)1, boxTrack.Size()(1));
      FLOAT fRatio = FLOAT(_pixCursorPosI - boxTrack.Min()(1))/pixTrackW;
      fRatio = Clamp(fRatio, 0.0f, 1.0f);
      mg_iCurPos = (INDEX) (fRatio*(mg_iMaxPos-mg_iMinPos) + mg_iMinPos + 0.5f);
      ApplyCurrentPosition();
      return TRUE;
    }
  }
  return CMenuGadget::OnKeyDown( iVKey);
}


PIXaabbox2D CMGSlider::GetSliderBox(void)
{
  extern CDrawPort *pdp;
  PIXaabbox2D box = FloatBoxToPixBox(pdp, mg_boxOnScreen);
  PIX pixIR = (PIX) (box.Min()(1)+box.Size()(1)*0.55f);
  PIX pixJ  = (PIX) (box.Min()(2));
  PIX pixJSize  = (PIX) (box.Size()(2)*0.95f);
  PIX pixISizeR = (PIX) (box.Size()(1)*0.45f);
  if( sam_bWideScreen) pixJSize++;
  return PIXaabbox2D( PIX2D(pixIR+1, pixJ+1), PIX2D(pixIR+pixISizeR-2, pixJ+pixJSize-2));
}


void CMGSlider::Render( CDrawPort *pdp)
{
  SetFontMedium(pdp);

  // get geometry
  COLOR col = GetCurrentColor();
  PIXaabbox2D box = FloatBoxToPixBox(pdp, mg_boxOnScreen);
  PIX pixIL = (PIX) (box.Min()(1)+box.Size()(1)*0.45f);
  PIX pixIR = (PIX) (box.Min()(1)+box.Size()(1)*0.55f);
  PIX pixJ  = (PIX) (box.Min()(2));
  PIX pixJSize  = (PIX) (box.Size()(2)*0.95f);
  PIX pixISizeR = (PIX) (box.Size()(1)*0.45f);
  if( sam_bWideScreen) pixJSize++;

  // print text left of slider
  if (mg_bLabelLeft) {
    pdp->PutText( mg_strText, box.Min()(1), pixJ, col);
  } else {
    pdp->PutTextR( mg_strText, pixIL, pixJ, col);
  }

  // draw box around slider
  PIXaabbox2D aabbox( PIX2D(pixIR+1, pixJ), PIX2D(pixIR+pixISizeR-2, pixJ+pixJSize-2));
  _pGame->LCDDrawBox(0, -1, aabbox, _pGame->LCDGetColor(C_GREEN|255, "slider box"));
    
  // draw filled part of slider
  pdp->Fill( pixIR+2, pixJ+1, (pixISizeR-5)*mg_fFactor, (pixJSize-4), col);

  // print percentage text
  CTString strPercentage;
  strPercentage.PrintF("%d%%", mg_bShowValue ? (int)mg_iCurPos : (int)floor(mg_fFactor*100+0.5f) );
  pdp->PutTextC( strPercentage, pixIR+pixISizeR/2, pixJ+1, col);
}


void CMGLevelButton::OnActivate(void)
{
  PlayMenuSound(_psdPress);
  IFeel_PlayEffect("Menu_press");
  _pGame->gam_strCustomLevel = mg_fnmLevel;
  extern void (*_pAfterLevelChosen)(void);
  _pAfterLevelChosen();
}


void CMGLevelButton::OnSetFocus(void)
{
  SetThumbnail(mg_fnmLevel);
  CMGButton::OnSetFocus();
}



// return slider position on scren
PIXaabbox2D CMGVarButton::GetSliderBox(void)
{ 
  extern CDrawPort *pdp;
  PIXaabbox2D box = FloatBoxToPixBox(pdp, mg_boxOnScreen);
  PIX pixIR = (PIX) (box.Min()(1)+box.Size()(1)*0.55f);
  PIX pixJ  = (PIX) (box.Min()(2));
  PIX pixISize = (PIX) (box.Size()(1)*0.13f);
  PIX pixJSize = (PIX) (box.Size()(2));
  return PIXaabbox2D( PIX2D(pixIR, pixJ+1), PIX2D(pixIR+pixISize-4, pixJ+pixJSize-6));
}

extern BOOL _bVarChanged;
BOOL CMGVarButton::OnKeyDown(int iVKey)
{
  if (mg_pvsVar==NULL || mg_pvsVar->vs_bSeparator || !mg_pvsVar->Validate() || !mg_bEnabled) {
    return CMenuGadget::OnKeyDown(iVKey);
  }

  // handle slider
  if( mg_pvsVar->vs_iSlider && !mg_pvsVar->vs_bCustom) {
    // ignore RMB
    if( iVKey==VK_RBUTTON) return TRUE;
    // handle LMB
    if( iVKey==VK_LBUTTON) {
      // get position of slider box on screen
      PIXaabbox2D boxSlider = GetSliderBox();
      // if mouse is within
      if( boxSlider>=PIX2D(_pixCursorPosI, _pixCursorPosJ)) {
        // set new position exactly where mouse pointer is
        mg_pvsVar->vs_iValue = (INDEX) ((FLOAT)(_pixCursorPosI-boxSlider.Min()(1))/boxSlider.Size()(1) * (mg_pvsVar->vs_ctValues));
        _bVarChanged = TRUE;
      } 
      // handled
      return TRUE;
    }
  }

  if( iVKey==VK_RETURN) {
    FlushVarSettings(TRUE);
    void MenuGoToParent(void);
    MenuGoToParent();
    return TRUE;
  }

  if( iVKey==VK_LBUTTON || iVKey==VK_RIGHT) {
    if (mg_pvsVar!=NULL) {
      INDEX iOldValue = mg_pvsVar->vs_iValue;
      mg_pvsVar->vs_iValue++;
      if( mg_pvsVar->vs_iValue>=mg_pvsVar->vs_ctValues) {
        // wrap non-sliders, clamp sliders
        if( mg_pvsVar->vs_iSlider) mg_pvsVar->vs_iValue = mg_pvsVar->vs_ctValues-1L;
        else mg_pvsVar->vs_iValue = 0;
      }
      if( iOldValue != mg_pvsVar->vs_iValue) {
        _bVarChanged = TRUE;
        mg_pvsVar->vs_bCustom = FALSE;
        mg_pvsVar->Validate();
      }
    }
    return TRUE;
  }
  
  if( iVKey==VK_LEFT || iVKey==VK_RBUTTON) {
    if (mg_pvsVar!=NULL) {
      INDEX iOldValue = mg_pvsVar->vs_iValue;
      mg_pvsVar->vs_iValue--;
      if( mg_pvsVar->vs_iValue<0) {
        // wrap non-sliders, clamp sliders
        if( mg_pvsVar->vs_iSlider) mg_pvsVar->vs_iValue = 0;
        else mg_pvsVar->vs_iValue = mg_pvsVar->vs_ctValues-1L;
      }
      if( iOldValue != mg_pvsVar->vs_iValue) {
        _bVarChanged = TRUE;
        mg_pvsVar->vs_bCustom = FALSE;
        mg_pvsVar->Validate();
      }
    }
    return TRUE;
  }
  
  // not handled
  return CMenuGadget::OnKeyDown(iVKey);
}


void CMGVarButton::Render( CDrawPort *pdp)
{
  if (mg_pvsVar==NULL) {
    return;
  }

  SetFontMedium(pdp);

  PIXaabbox2D box = FloatBoxToPixBox(pdp, mg_boxOnScreen);
  PIX pixIL = (PIX) (box.Min()(1)+box.Size()(1)*0.45f);
  PIX pixIR = (PIX) (box.Min()(1)+box.Size()(1)*0.55f);
  PIX pixIC = (PIX) (box.Center()(1));
  PIX pixJ  = (PIX) (box.Min()(2));

  if (mg_pvsVar->vs_bSeparator)
  {
    mg_bEnabled = FALSE;
    COLOR col = _pGame->LCDGetColor(C_WHITE|255, "separator");
    CTString strText = mg_pvsVar->vs_strName;
    pdp->PutTextC(strText, pixIC, pixJ, col);
  }
  else if (mg_pvsVar->Validate())
  {
    // check whether the variable is disabled
    if( mg_pvsVar->vs_strFilter!="") mg_bEnabled = _pShell->GetINDEX(mg_pvsVar->vs_strFilter);
    COLOR col = GetCurrentColor();
    pdp->PutTextR( mg_pvsVar->vs_strName, pixIL, pixJ, col);
    // custom is by default
    CTString strText = TRANS("Custom");
    if( !mg_pvsVar->vs_bCustom)
    { // not custom!
      strText = mg_pvsVar->vs_astrTexts[mg_pvsVar->vs_iValue];
      // need slider?
      if( mg_pvsVar->vs_iSlider>0) {
        // draw box around slider
        PIX pixISize = (PIX) (box.Size()(1)*0.13f);
        PIX pixJSize = (PIX) (box.Size()(2));
        PIXaabbox2D aabbox( PIX2D(pixIR, pixJ+1), PIX2D(pixIR+pixISize-4, pixJ+pixJSize-6));
        _pGame->LCDDrawBox( 0, -1, aabbox, _pGame->LCDGetColor(C_GREEN|255, "slider box"));
        // draw filled part of slider
        if( mg_pvsVar->vs_iSlider==1) {
          // fill slider
          FLOAT fFactor = (FLOAT)(mg_pvsVar->vs_iValue+1) / mg_pvsVar->vs_ctValues;
          pdp->Fill( pixIR+1, pixJ+2, (pixISize-6)*fFactor, pixJSize-9, col);
        } else {
          // ratio slider
          ASSERT( mg_pvsVar->vs_iSlider==2);
          FLOAT fUnitWidth = (FLOAT)(pixISize-5) / mg_pvsVar->vs_ctValues;
          pdp->Fill( pixIR+1+(mg_pvsVar->vs_iValue*fUnitWidth), pixJ+2, fUnitWidth, pixJSize-9, col);
        }
        // move text printout to the right of slider
        pixIR += (PIX) (box.Size()(1)*0.15f);
      }
    }
    // write right text
    pdp->PutText(strText, pixIR, pixJ, col);
  }
}


CMGFileButton::CMGFileButton(void)
{
  mg_iState = FBS_NORMAL;
}

// refresh current text from description
void CMGFileButton::RefreshText(void)
{
  mg_strText = mg_strDes;
  mg_strText.OnlyFirstLine();
  mg_strInfo = mg_strDes;
  mg_strInfo.RemovePrefix(mg_strText);
  mg_strInfo.DeleteChar(0);
}

void CMGFileButton::SaveDescription(void)
{
  CTFileName fnFileNameDescription = mg_fnm.NoExt()+".des";
  try {
    mg_strDes.Save_t(fnFileNameDescription);
  } catch (const char *strError) {
    CPrintF("%s\n", (const char *)strError);
  }
}

CMGFileButton *_pmgFileToSave = NULL;
void OnFileSaveOK(void)
{
  if (_pmgFileToSave!=NULL) {
    _pmgFileToSave->SaveYes();
  }
}

void CMGFileButton::DoSave(void)
{
  if (FileExistsForWriting(mg_fnm)) {
    _pmgFileToSave = this;
    extern void SaveConfirm(void);
    SaveConfirm();
  } else {
    SaveYes();
  }
}

void CMGFileButton::SaveYes(void)
{
  ASSERT(gmLoadSaveMenu.gm_bSave);
  // call saving function
  BOOL bSucceeded = gmLoadSaveMenu.gm_pAfterFileChosen(mg_fnm);
  // if saved
  if (bSucceeded) {
    // save the description too
    SaveDescription();
  }
}

void CMGFileButton::DoLoad(void)
{
  ASSERT(!gmLoadSaveMenu.gm_bSave);
  // if no file
  if(!FileExists(mg_fnm)) {
    // do nothing
    return;
  }
  if (gmLoadSaveMenu.gm_pgmNextMenu!=NULL) {
    gmLoadSaveMenu.gm_pgmParentMenu = gmLoadSaveMenu.gm_pgmNextMenu;
  }
  // call loading function
  BOOL bSucceeded = gmLoadSaveMenu.gm_pAfterFileChosen(mg_fnm);
  ASSERT(bSucceeded);
}

static CTString _strTmpDescription;
static CTString _strOrgDescription;

void CMGFileButton::StartEdit(void)
{
  CMGEdit::OnActivate();
}

void CMGFileButton::OnActivate(void)
{
  if (mg_fnm=="") {
    return;
  }

  PlayMenuSound(_psdPress);
  IFeel_PlayEffect("Menu_press");

  // if loading
  if (!gmLoadSaveMenu.gm_bSave) {
    // load now
    DoLoad();
  // if saving
  } else {
    // switch to editing mode
    BOOL bWasEmpty = mg_strText==EMPTYSLOTSTRING;
    mg_strDes = gmLoadSaveMenu.gm_strSaveDes;
    RefreshText();
    _strOrgDescription = _strTmpDescription = mg_strText;
    if (bWasEmpty) {
      _strOrgDescription = EMPTYSLOTSTRING;
    }
    mg_pstrToChange = &_strTmpDescription;
    StartEdit();
    mg_iState = FBS_SAVENAME;
  }
}
BOOL CMGFileButton::OnKeyDown(int iVKey)
{
  if (mg_iState == FBS_NORMAL) {
    if (gmLoadSaveMenu.gm_bSave || gmLoadSaveMenu.gm_bManage) {
      if (iVKey == VK_F2) {
        if (FileExistsForWriting(mg_fnm)) {
          // switch to renaming mode
          _strOrgDescription = mg_strText;
          _strTmpDescription = mg_strText;
          mg_pstrToChange = &_strTmpDescription;
          StartEdit();
          mg_iState = FBS_RENAME;
        }
        return TRUE;
      } else if (iVKey == VK_DELETE) {
        if (FileExistsForWriting(mg_fnm)) {
          // delete the file, its description and thumbnail
          RemoveFile(mg_fnm);
          RemoveFile(mg_fnm.NoExt()+".des");
          RemoveFile(mg_fnm.NoExt()+"Tbn.tex");
          // refresh menu
          gmLoadSaveMenu.EndMenu();
          gmLoadSaveMenu.StartMenu();
          OnSetFocus();
        }
        return TRUE;
      }
    }
    return CMenuGadget::OnKeyDown(iVKey);
  } else {
    // go out of editing mode
    if(mg_bEditing) {
      if (iVKey==VK_UP || iVKey==VK_DOWN) {
        CMGEdit::OnKeyDown(VK_ESCAPE);
      }
    }
    return CMGEdit::OnKeyDown(iVKey);
  }
}

void CMGFileButton::OnSetFocus(void)
{
  mg_iState = FBS_NORMAL;

  if (gmLoadSaveMenu.gm_bAllowThumbnails && mg_bEnabled) {
    SetThumbnail(mg_fnm);
  } else {
    ClearThumbnail();
  }
  pgmCurrentMenu->KillAllFocuses();
  CMGButton::OnSetFocus();
}

void CMGFileButton::OnKillFocus(void)
{
  // go out of editing mode
  if(mg_bEditing) {
    OnKeyDown(VK_ESCAPE);
  }
  CMGEdit::OnKillFocus();
}

// override from edit gadget
void CMGFileButton::OnStringChanged(void)
{
  // if saving
  if (mg_iState == FBS_SAVENAME) {
    // do the save
    mg_strDes = _strTmpDescription+"\n"+mg_strInfo;
    DoSave();
  // if renaming
  } else if (mg_iState == FBS_RENAME) {
    // do the rename
    mg_strDes = _strTmpDescription+"\n"+mg_strInfo;
    SaveDescription();
    // refresh menu
    gmLoadSaveMenu.EndMenu();
    gmLoadSaveMenu.StartMenu();
    OnSetFocus();
  }
}
void CMGFileButton::OnStringCanceled(void)
{
  mg_strText = _strOrgDescription;
}

void CMGFileButton::Render( CDrawPort *pdp)
{
  // render original gadget first
  CMGEdit::Render(pdp);

  // if currently selected
  if (mg_bFocused && mg_bEnabled) {
    // add info at the bottom if screen
    SetFontMedium(pdp);

    PIXaabbox2D box = FloatBoxToPixBox(pdp, BoxSaveLoad(15.0, 1.0));
    PIX pixI = box.Min()(1);
    PIX pixJ = box.Min()(2);

    COLOR col = _pGame->LCDGetColor(C_mlGREEN|255, "file info");
    pdp->PutText( mg_strInfo, pixI, pixJ * _fGlobalInfoAdjuster, col);
  }
}

FLOATaabbox2D GetBoxPartHoriz(const FLOATaabbox2D &box, FLOAT fMin, FLOAT fMax)
{
  FLOAT fBoxMin = box.Min()(1);
  FLOAT fBoxSize = box.Size()(1);

  return FLOATaabbox2D(
    FLOAT2D(fBoxMin+fBoxSize*fMin, box.Min()(2)),
    FLOAT2D(fBoxMin+fBoxSize*fMax, box.Max()(2)));
}

// -------------------------------- Buttons for player selecting implementation
void CMGChangePlayer::OnActivate(void)
{
  PlayMenuSound(_psdPress);
  IFeel_PlayEffect("Menu_press");
  _iLocalPlayer = mg_iLocalPlayer;
  if( _pGame->gm_aiMenuLocalPlayers[ mg_iLocalPlayer] < 0) 
    _pGame->gm_aiMenuLocalPlayers[ mg_iLocalPlayer] = 0;
  gmPlayerProfile.gm_piCurrentPlayer = &_pGame->gm_aiMenuLocalPlayers[ mg_iLocalPlayer];
  gmPlayerProfile.gm_pgmParentMenu = &gmSelectPlayersMenu;
  extern BOOL _bPlayerMenuFromSinglePlayer;
  _bPlayerMenuFromSinglePlayer = FALSE;
  ChangeToMenu( &gmPlayerProfile);
}
  
void CMGChangePlayer::SetPlayerText(void)
{
  INDEX iPlayer = _pGame->gm_aiMenuLocalPlayers[ mg_iLocalPlayer];
  CPlayerCharacter &pc = _pGame->gm_apcPlayers[ iPlayer];
  if (iPlayer<0 || iPlayer>7) {
    mg_strText = "????";
  } else {
    mg_strText.PrintF(TRANSV("Player %d: %s\n"), mg_iLocalPlayer+1, (const char *) pc.GetNameForPrinting());
  }
}

// ------- Key (from customize keyboard) implementation

CMGKeyDefinition::CMGKeyDefinition( void)
{
  mg_iState = DOING_NOTHING;
}


void CMGKeyDefinition::OnActivate(void)
{
  PlayMenuSound(_psdPress);
  IFeel_PlayEffect("Menu_press");
  SetBindingNames(/*bDefining=*/TRUE);
  mg_iState = RELEASE_RETURN_WAITING;
}


BOOL CMGKeyDefinition::OnKeyDown( int iVKey)
{
  // if waiting for a key definition
  if( mg_iState == PRESS_KEY_WAITING) {
    // do nothing
    return TRUE;
  }

  // if backspace pressed
  if(iVKey == VK_BACK) {
    // clear both keys
    DefineKey(KID_NONE);
    // message is processed
    return TRUE;
  }

  return CMenuGadget::OnKeyDown( iVKey);
}

// set names for both key bindings
void CMGKeyDefinition::SetBindingNames(BOOL bDefining)
{
  // find the button
  INDEX ict=0;
  //INDEX iDik=0;
  FOREACHINLIST( CButtonAction, ba_lnNode, _pGame->gm_ctrlControlsExtra->ctrl_lhButtonActions, itba) {
    if( ict == mg_iControlNumber) {
      CButtonAction &ba = *itba;
      // get the current bindings and names
      INDEX iKey1 = ba.ba_iFirstKey;
      INDEX iKey2 = ba.ba_iSecondKey;
      BOOL bKey1Bound = iKey1!=KID_NONE;
      BOOL bKey2Bound = iKey2!=KID_NONE;
      CTString strKey1 = _pInput->GetButtonTransName(iKey1);
      CTString strKey2 = _pInput->GetButtonTransName(iKey2);

      // if defining
      if (bDefining) {
        // if only first key is defined
        if (bKey1Bound && !bKey2Bound) {
          // put question mark for second key
          mg_strBinding = strKey1+TRANS(" or ")+"?";
        // otherwise
        } else {
          // put question mark only
          mg_strBinding = "?";
        }
      // if not defining
      } else {
        // if second key is defined
        if (bKey2Bound) {
          // add both
          mg_strBinding = strKey1+TRANS(" or ")+strKey2;
        // if second key is undefined
        } else {
          // display only first one
          mg_strBinding = strKey1;
        }
      }
      return ;
    }
    ict++;
  }

  // if not found, put errorneous string
  mg_strBinding = "???";
}

void CMGKeyDefinition::Appear(void)
{
  SetBindingNames(/*bDefining=*/FALSE);
  CMenuGadget::Appear();
}

void CMGKeyDefinition::Disappear(void)
{
  CMenuGadget::Disappear();
}

void CMGKeyDefinition::DefineKey(INDEX iDik)
{
  // for each button in controls
  INDEX ict=0;
  FOREACHINLIST(CButtonAction, ba_lnNode, _pGame->gm_ctrlControlsExtra->ctrl_lhButtonActions, itba) {
    CButtonAction &ba = *itba;
    // if it is this one
    if (ict == mg_iControlNumber) {
      // if should clear
      if (iDik == KID_NONE) {
        // unbind both
        ba.ba_iFirstKey = KID_NONE;
        ba.ba_iSecondKey = KID_NONE;
      }
      // if first key is unbound, or both keys are bound
      if (ba.ba_iFirstKey==KID_NONE || ba.ba_iSecondKey!=KID_NONE) {
        // bind first key
        ba.ba_iFirstKey = iDik;
        // clear second key
        ba.ba_iSecondKey = KID_NONE;
      // if only first key bound
      } else {
        // bind second key
        ba.ba_iSecondKey = iDik;
      }
    // if it is not this one
    } else {
      // clear bindings that contain this key
      if (ba.ba_iFirstKey == iDik) {
        ba.ba_iFirstKey = KID_NONE;
      }
      if (ba.ba_iSecondKey == iDik) {
        ba.ba_iSecondKey = KID_NONE;
      }
    }
    ict++;
  }

  SetBindingNames(/*bDefining=*/FALSE);
}

void CMGKeyDefinition::Think( void)
{
  // button states from the previous frame while waiting for a new binding
  static BOOL _abPrevButtonState[ MAX_OVERALL_BUTTONS];
  static BOOL _bPrevButtonStateValid = FALSE;

  if( mg_iState == RELEASE_RETURN_WAITING)
  {
    _bDefiningKey = TRUE;
    extern BOOL _bMouseUsedLast;
    _bMouseUsedLast = FALSE;
    _pInput->SetJoyPolling(TRUE);
    _pInput->GetInput(FALSE);
    if( _pInput->IsInputEnabled() &&
        !_pInput->GetButtonState( KID_ENTER) &&
        !_pInput->GetButtonState( KID_MOUSE1 ) )
    {
      mg_iState = PRESS_KEY_WAITING;
      _bPrevButtonStateValid = FALSE;
    }
  }  
  else if( mg_iState == PRESS_KEY_WAITING)
  {
    _pInput->SetJoyPolling(TRUE);
    _pInput->GetInput(FALSE);
    for( INDEX iDik = 0; iDik<MAX_OVERALL_BUTTONS; iDik++)
    {
      const BOOL bPressed = _pInput->GetButtonState( iDik);
      // only a press that started after we began waiting counts - the press that
      // activated this gadget may still be held and must not define itself
      const BOOL bPressedLast = _bPrevButtonStateValid ? _abPrevButtonState[iDik] : bPressed;
      _abPrevButtonState[iDik] = bPressed;
      if( bPressed && !bPressedLast)
      {
        // skip keys that cannot be defined
        if (iDik == KID_TILDE) {
          continue;
        }
        // if escape not pressed
        if (iDik != KID_ESCAPE) {
          // define the new key
          DefineKey(iDik);
        // if escape pressed
        } else {
          // undefine the key
          DefineKey(KID_NONE);
        }

        // end defining loop
        mg_iState = DOING_NOTHING;
        _bDefiningKey = FALSE;
        // refresh all buttons
        pgmCurrentMenu->FillListItems();
        break;
      }
    }
    _bPrevButtonStateValid = TRUE;
  }
}

void CMGKeyDefinition::Render( CDrawPort *pdp)
{
  SetFontMedium(pdp);

  PIXaabbox2D box = FloatBoxToPixBox(pdp, mg_boxOnScreen);
  PIX pixIL = (PIX) (box.Min()(1)+box.Size()(1)*0.45f);
  PIX pixIR = (PIX) (box.Min()(1)+box.Size()(1)*0.55f);
  PIX pixJ = (PIX) (box.Min()(2));

  COLOR col = GetCurrentColor();
  pdp->PutTextR( mg_strLabel, pixIL, pixJ, col);
  pdp->PutText( mg_strBinding, pixIR, pixJ, col);
}
