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

#include <Engine/Game/Se1Config.h>
#include <Engine/Script/Se1Lua.h>
#include <sol/sol.hpp>
#include <stdint.h>
#include "Entities/StdH/StdH.h"
#include "Game/SEColors.h"

#include <Engine/Graphics/DrawPort.h>

#include <Entities/Player.h>
#include <Entities/PlayerWeapons.h>
#include <Entities/MusicHolder.h>
#include <Entities/EnemyBase.h>
#include <Entities/EnemyCounter.h>

#define ENTITY_DEBUG

// armor & health constants 
// NOTE: these _do not_ reflect easy/tourist maxvalue adjustments. that is by design!
#define TOP_ARMOR  100
#define TOP_HEALTH 100

#ifdef PLATFORM_UNIX
extern "C" __attribute__ ((visibility("default"))) FLOAT _fArmorHeightAdjuster;
extern "C" __attribute__ ((visibility("default"))) FLOAT _fFragScorerHeightAdjuster;
#else
extern __declspec(dllimport) FLOAT _fArmorHeightAdjuster;
extern __declspec(dllimport) FLOAT _fFragScorerHeightAdjuster;
#endif

//
extern INDEX hud_bShowPing;
extern INDEX hud_bShowKills;
extern INDEX hud_bShowScore;
// The drawn preset's [layout], read once per DrawHUD. Defaults are the current
// (non-legacy) HUD, so a preset only names what it changes.
// The preset's colours the script and the snooping border use.
static struct HudColors {
  COLOR colAmmoEmpty;               // ammo list icon with no ammo left
  COLOR colSnoop, colSnoopFlash;    // borders while watching another player
  COLOR colWeaponIcon, colWeaponSelected, colWeaponEmpty;   // weapon-change row
} _hl;

// cheats
extern INDEX cht_bEnable;
extern INDEX cht_bGod;
extern INDEX cht_bFly;
extern INDEX cht_bGhost;
extern INDEX cht_bInvisible;
extern FLOAT cht_fTranslationMultiplier;

// interface control
extern INDEX hud_bShowInfo;
extern INDEX hud_bShowLatency;
extern INDEX hud_bShowMessages;
extern INDEX hud_iShowPlayers;
extern INDEX hud_iSortPlayers;
extern FLOAT hud_fOpacity;
extern INDEX hud_bShowWeapon;
extern INDEX hud_bShowScore;
// UI appearance: which HUD preset is in force, an optional colour override, and
// the preset the settings preview is pointing at. These live here, not in the ECC
// output, so a rebuild cannot drop the symbols the menu and the shell rely on.
CTString ui_strPresetHud;
CTString ui_strPreviewHud;
// Which game the saved preset picks belong to. A pick is a per-game choice, so a
// stale pick from the other game must not silently override this game's default.
CTString ui_strPresetGame;
INDEX ui_colHud = 0;   // 0 = use the preset's colour
// The settings preview can pin the HUD's clock, so it draws the same picture every
// frame (blinking, the message slide, powerup timers) and can be compared.
INDEX ui_bPreviewFreeze = 0;
static BOOL _bHudClockPinned = FALSE;
static TIME _tmHudPinned = 0.0f;
static TIME HUD_Tick(void)       { return _bHudClockPinned ? _tmHudPinned : _pTimer->CurrentTick(); }
static TIME HUD_LerpedTick(void) { return _bHudClockPinned ? _tmHudPinned : _pTimer->GetLerpedCurrentTick(); }
// The bottom unread-messages box lands on the powerup row. Upstream (tx00100xt)
// draws it that way too, so it stays the default; this moves it above the row.
INDEX hud_bMessagesAbovePowerups = FALSE;
// Upstream put the oxygen and boss bars at fixed x positions that leave them
// 6-7 units left of the middle; they are centred now, and this puts them back.
INDEX hud_bOldBarPositions = FALSE;

extern FLOAT hud_fScaling;
extern FLOAT hud_tmWeaponsOnScreen;
extern INDEX hud_bWeaponsIconScale; // HUD weapons icons scale: 0 - small, 1 - big

// player statistics sorting keys
enum SortKeys {
  PSK_NAME    = 1,
  PSK_HEALTH  = 2,
  PSK_SCORE   = 3,
  PSK_MANA    = 4, 
  PSK_FRAGS   = 5,
  PSK_DEATHS  = 6,
};

// where is the bar lowest value
enum BarOrientations {
  BO_LEFT  = 1,
  BO_RIGHT = 2, 
  BO_UP    = 3,
  BO_DOWN  = 4,
};



// maximal mana for master status
#define MANA_MASTER 10000

// drawing variables
static const CPlayer *_penPlayer;
static CPlayerWeapons *_penWeapons;
static CDrawPort *_pDP;
static PIX   _pixDPWidth, _pixDPHeight;
static FLOAT _fResolutionScaling;
static FLOAT _fCustomScaling;
static ULONG _ulAlphaHUD;
static COLOR _colHUD;
static COLOR _colHUDText;
static TIME  _tmNow = -1.0f;
static TIME  _tmLast = -1.0f;
static CFontData _fdNumbersFont;

static FLOAT _fResolutionScalingY;
static FLOAT _fCustomScalingAdjustment;
// array for pointers of all players
CPlayer *_apenPlayers[NET_MAXGAMEPLAYERS] = {0};

// status bar textures
static CTextureObject _toHealth;
static CTextureObject _toOxygen;
static CTextureObject _toScore;
static CTextureObject _toHiScore;
static CTextureObject _toMessage;
static CTextureObject _toMana;
static CTextureObject _toFrags;
static CTextureObject _toDeaths;
// Armor art is preset-driven: TFE names one texture, TSE three (split by
// value). The layout's `[layout.armor] icons` list decides how many load.
#define HUD_MAX_ARMOR_ICONS 3
static CTextureObject _atoArmor[HUD_MAX_ARMOR_ICONS];
static INDEX _iArmorIconCount = 0;
// `[layout.armor] cuts`: armor above cut i uses icon i+1
static std::vector<FLOAT> _afArmorCuts;

// ammo textures                    
static CTextureObject _toAShells;
static CTextureObject _toABullets;
static CTextureObject _toARockets;
static CTextureObject _toAGrenades;
static CTextureObject _toANapalm;
static CTextureObject _toAElectricity;
static CTextureObject _toAIronBall;
static CTextureObject _toASniperBullets;
static CTextureObject _toASeriousBomb;
// weapon textures
static CTextureObject _toWKnife;
static CTextureObject _toWColt;
static CTextureObject _toWSingleShotgun;
static CTextureObject _toWDoubleShotgun;
static CTextureObject _toWTommygun;
static CTextureObject _toWSniper;
static CTextureObject _toWChainsaw;
static CTextureObject _toWMinigun;
static CTextureObject _toWRocketLauncher;
static CTextureObject _toWGrenadeLauncher;
static CTextureObject _toWFlamer;
static CTextureObject _toWLaser;
static CTextureObject _toWIronCannon;

// powerup textures (ORDER IS THE SAME AS IN PLAYER.ES!)
#define MAX_POWERUPS 4
static CTextureObject _atoPowerups[MAX_POWERUPS];
// tile texture (one has corners, edges and center)
static CTextureObject _toTile;
// sniper mask texture
static CTextureObject _toSniperMask;
static CTextureObject _toSniperWheel;
static CTextureObject _toSniperArrow;
static CTextureObject _toSniperEye;
static CTextureObject _toSniperLed;

// all info about color transitions
struct ColorTransitionTable {
  COLOR ctt_colFine;      // color for values over 1.0
  COLOR ctt_colHigh;      // color for values from 1.0 to 'fMedium'
  COLOR ctt_colMedium;    // color for values from 'fMedium' to 'fLow'
  COLOR ctt_colLow;       // color for values under fLow
  FLOAT ctt_fMediumHigh;  // when to switch to high color   (normalized float!)
  FLOAT ctt_fLowMedium;   // when to switch to medium color (normalized float!)
  BOOL  ctt_bSmooth;      // should colors have smooth transition
};
static struct ColorTransitionTable _cttHUD;


// ammo's info structure
struct AmmoInfo {
  CTextureObject    *ai_ptoAmmo;
  struct WeaponInfo *ai_pwiWeapon1;
  struct WeaponInfo *ai_pwiWeapon2;
  INDEX ai_iAmmoAmmount;
  INDEX ai_iMaxAmmoAmmount;
  INDEX ai_iLastAmmoAmmount;
  TIME  ai_tmAmmoChanged;
  BOOL  ai_bHasWeapon;
};

// weapons' info structure
struct WeaponInfo {
  enum WeaponType  wi_wtWeapon;
  CTextureObject  *wi_ptoWeapon;
  struct AmmoInfo *wi_paiAmmo;
  BOOL wi_bHasWeapon;
};

extern struct WeaponInfo _awiWeapons[18];
static struct AmmoInfo _aaiAmmo[8] = {
  { &_toAShells,        NULL, NULL, 0, 0, 0, -9, FALSE }, //  0
  { &_toABullets,       NULL, NULL, 0, 0, 0, -9, FALSE }, //  1
  { &_toARockets,       NULL, NULL, 0, 0, 0, -9, FALSE }, //  2
  { &_toAGrenades,      NULL, NULL, 0, 0, 0, -9, FALSE }, //  3
  { &_toANapalm,        NULL, NULL, 0, 0, 0, -9, FALSE }, //  4
  { &_toAElectricity,   NULL, NULL, 0, 0, 0, -9, FALSE }, //  5
  { &_toAIronBall,      NULL, NULL, 0, 0, 0, -9, FALSE }, //  6
  { &_toASniperBullets, NULL, NULL, 0, 0, 0, -9, FALSE }, //  7
};
static const INDEX aiAmmoRemap[8] = { 0, 1, 2, 3, 4, 7, 5, 6 };

struct WeaponInfo _awiWeapons[18];

#include "Entities/Common/HudGameData.h"

// Build the weapon/ammo map from this game's enum. The shared entries use enum
// names both games have; the chainsaw/flamer/sniper slots come from the game
// data header (empty for TFE), so no per-game table is compiled here.
static BOOL _bWeaponTableReady = FALSE;
static void HUD_InitWeaponTable(void)
{
  if (_bWeaponTableReady) return;
  for (INDEX i = 0; i < 18; i++) {
    _awiWeapons[i].wi_wtWeapon = WEAPON_NONE;
    _awiWeapons[i].wi_ptoWeapon = NULL;
    _awiWeapons[i].wi_paiAmmo = NULL;
    _awiWeapons[i].wi_bHasWeapon = FALSE;
  }
  _awiWeapons[WEAPON_KNIFE].wi_wtWeapon = WEAPON_KNIFE;
  _awiWeapons[WEAPON_KNIFE].wi_ptoWeapon = &_toWKnife;
  _awiWeapons[WEAPON_COLT].wi_wtWeapon = WEAPON_COLT;
  _awiWeapons[WEAPON_COLT].wi_ptoWeapon = &_toWColt;
  _awiWeapons[WEAPON_DOUBLECOLT].wi_wtWeapon = WEAPON_DOUBLECOLT;
  _awiWeapons[WEAPON_DOUBLECOLT].wi_ptoWeapon = &_toWColt;
  _awiWeapons[WEAPON_SINGLESHOTGUN].wi_wtWeapon = WEAPON_SINGLESHOTGUN;
  _awiWeapons[WEAPON_SINGLESHOTGUN].wi_ptoWeapon = &_toWSingleShotgun;
  _awiWeapons[WEAPON_SINGLESHOTGUN].wi_paiAmmo = &_aaiAmmo[0];
  _awiWeapons[WEAPON_DOUBLESHOTGUN].wi_wtWeapon = WEAPON_DOUBLESHOTGUN;
  _awiWeapons[WEAPON_DOUBLESHOTGUN].wi_ptoWeapon = &_toWDoubleShotgun;
  _awiWeapons[WEAPON_DOUBLESHOTGUN].wi_paiAmmo = &_aaiAmmo[0];
  _awiWeapons[WEAPON_TOMMYGUN].wi_wtWeapon = WEAPON_TOMMYGUN;
  _awiWeapons[WEAPON_TOMMYGUN].wi_ptoWeapon = &_toWTommygun;
  _awiWeapons[WEAPON_TOMMYGUN].wi_paiAmmo = &_aaiAmmo[1];
  _awiWeapons[WEAPON_MINIGUN].wi_wtWeapon = WEAPON_MINIGUN;
  _awiWeapons[WEAPON_MINIGUN].wi_ptoWeapon = &_toWMinigun;
  _awiWeapons[WEAPON_MINIGUN].wi_paiAmmo = &_aaiAmmo[1];
  _awiWeapons[WEAPON_ROCKETLAUNCHER].wi_wtWeapon = WEAPON_ROCKETLAUNCHER;
  _awiWeapons[WEAPON_ROCKETLAUNCHER].wi_ptoWeapon = &_toWRocketLauncher;
  _awiWeapons[WEAPON_ROCKETLAUNCHER].wi_paiAmmo = &_aaiAmmo[2];
  _awiWeapons[WEAPON_GRENADELAUNCHER].wi_wtWeapon = WEAPON_GRENADELAUNCHER;
  _awiWeapons[WEAPON_GRENADELAUNCHER].wi_ptoWeapon = &_toWGrenadeLauncher;
  _awiWeapons[WEAPON_GRENADELAUNCHER].wi_paiAmmo = &_aaiAmmo[3];
  _awiWeapons[WEAPON_LASER].wi_wtWeapon = WEAPON_LASER;
  _awiWeapons[WEAPON_LASER].wi_ptoWeapon = &_toWLaser;
  _awiWeapons[WEAPON_LASER].wi_paiAmmo = &_aaiAmmo[5];
  _awiWeapons[WEAPON_IRONCANNON].wi_wtWeapon = WEAPON_IRONCANNON;
  _awiWeapons[WEAPON_IRONCANNON].wi_ptoWeapon = &_toWIronCannon;
  _awiWeapons[WEAPON_IRONCANNON].wi_paiAmmo = &_aaiAmmo[6];

  HUD_GAME_EXTRA_WEAPONS

  _aaiAmmo[0].ai_pwiWeapon1 = &_awiWeapons[WEAPON_SINGLESHOTGUN];
  _aaiAmmo[0].ai_pwiWeapon2 = &_awiWeapons[WEAPON_DOUBLESHOTGUN];
  _aaiAmmo[1].ai_pwiWeapon1 = &_awiWeapons[WEAPON_TOMMYGUN];
  _aaiAmmo[1].ai_pwiWeapon2 = &_awiWeapons[WEAPON_MINIGUN];
  _aaiAmmo[2].ai_pwiWeapon1 = &_awiWeapons[WEAPON_ROCKETLAUNCHER];
  _aaiAmmo[3].ai_pwiWeapon1 = &_awiWeapons[WEAPON_GRENADELAUNCHER];
  _aaiAmmo[5].ai_pwiWeapon1 = &_awiWeapons[WEAPON_LASER];
  _aaiAmmo[6].ai_pwiWeapon1 = &_awiWeapons[WEAPON_IRONCANNON];

  HUD_GAME_EXTRA_AMMO

  _bWeaponTableReady = TRUE;
}


// compare functions for qsort()
static int qsort_CompareNames( const void *ppPEN0, const void *ppPEN1) {
  CPlayer &en0 = **(CPlayer**)ppPEN0;
  CPlayer &en1 = **(CPlayer**)ppPEN1;
  CTString strName0 = en0.GetPlayerName();
  CTString strName1 = en1.GetPlayerName();
  return strnicmp( strName0, strName1, 8);
}

static int qsort_CompareScores( const void *ppPEN0, const void *ppPEN1) {
  CPlayer &en0 = **(CPlayer**)ppPEN0;
  CPlayer &en1 = **(CPlayer**)ppPEN1;
  SLONG sl0 = en0.m_psGameStats.ps_iScore;
  SLONG sl1 = en1.m_psGameStats.ps_iScore;
  if(      sl0<sl1) return +1;
  else if( sl0>sl1) return -1;
  else              return  0;
}

static int qsort_CompareHealth( const void *ppPEN0, const void *ppPEN1) {
  CPlayer &en0 = **(CPlayer**)ppPEN0;
  CPlayer &en1 = **(CPlayer**)ppPEN1;
  SLONG sl0 = (SLONG)ceil(en0.GetHealth());
  SLONG sl1 = (SLONG)ceil(en1.GetHealth());
  if(      sl0<sl1) return +1;
  else if( sl0>sl1) return -1;
  else              return  0;
}

static int qsort_CompareManas( const void *ppPEN0, const void *ppPEN1) {
  CPlayer &en0 = **(CPlayer**)ppPEN0;
  CPlayer &en1 = **(CPlayer**)ppPEN1;
  SLONG sl0 = en0.m_iMana;
  SLONG sl1 = en1.m_iMana;
  if(      sl0<sl1) return +1;
  else if( sl0>sl1) return -1;
  else              return  0;
}

static int qsort_CompareDeaths( const void *ppPEN0, const void *ppPEN1) {
  CPlayer &en0 = **(CPlayer**)ppPEN0;
  CPlayer &en1 = **(CPlayer**)ppPEN1;
  SLONG sl0 = en0.m_psGameStats.ps_iDeaths;
  SLONG sl1 = en1.m_psGameStats.ps_iDeaths;
  if(      sl0<sl1) return +1;
  else if( sl0>sl1) return -1;
  else              return  0;
}

static int qsort_CompareFrags( const void *ppPEN0, const void *ppPEN1) {
  CPlayer &en0 = **(CPlayer**)ppPEN0;
  CPlayer &en1 = **(CPlayer**)ppPEN1;
  SLONG sl0 = en0.m_psGameStats.ps_iKills;
  SLONG sl1 = en1.m_psGameStats.ps_iKills;
  if(      sl0<sl1) return +1;
  else if( sl0>sl1) return -1;
  else              return -qsort_CompareDeaths(ppPEN0, ppPEN1);
}

#ifndef NDEBUG
static int qsort_CompareLatencies( const void *ppPEN0, const void *ppPEN1) {
  CPlayer &en0 = **(CPlayer**)ppPEN0;
  CPlayer &en1 = **(CPlayer**)ppPEN1;
  SLONG sl0 = (SLONG)ceil(en0.m_tmLatency);
  SLONG sl1 = (SLONG)ceil(en1.m_tmLatency);
  if(      sl0<sl1) return +1;
  else if( sl0>sl1) return -1;
  else              return  0;
}
#endif // NDEBUG

// prepare color transitions
static void PrepareColorTransitions( COLOR colFine, COLOR colHigh, COLOR colMedium, COLOR colLow,
                                     FLOAT fMediumHigh, FLOAT fLowMedium, BOOL bSmooth)
{
  _cttHUD.ctt_colFine     = colFine;
  _cttHUD.ctt_colHigh     = colHigh;   
  _cttHUD.ctt_colMedium   = colMedium;
  _cttHUD.ctt_colLow      = colLow;
  _cttHUD.ctt_fMediumHigh = fMediumHigh;
  _cttHUD.ctt_fLowMedium  = fLowMedium;
  _cttHUD.ctt_bSmooth     = bSmooth;
}



// calculates shake ammount and color value depanding on value change
#define SHAKE_TIME (2.0f)
static COLOR AddShaker( PIX const pixAmmount, INDEX const iCurrentValue, INDEX &iLastValue,
                        TIME &tmChanged, FLOAT &fMoverX, FLOAT &fMoverY)
{
  // update shaking if needed
  fMoverX = fMoverY = 0.0f;
  const TIME tmNow = HUD_LerpedTick();
  if( iCurrentValue != iLastValue) {
    iLastValue = iCurrentValue;
    tmChanged  = tmNow;
  } else {
    // in case of loading (timer got reseted)
    tmChanged = ClampUp( tmChanged, tmNow);
  }
  
  // no shaker?
  const TIME tmDelta = tmNow - tmChanged;
  if( tmDelta > SHAKE_TIME) return NONE;
  ASSERT( tmDelta>=0);
  // shake, baby shake!
  //const FLOAT fAmmount    = _fResolutionScaling * _fCustomScaling * pixAmmount;
  const FLOAT fAmmount    = _fResolutionScaling * _fCustomScalingAdjustment * _fCustomScaling * pixAmmount;
  const FLOAT fMultiplier = (SHAKE_TIME-tmDelta)/SHAKE_TIME *fAmmount;
  const INDEX iRandomizer = (INDEX)((tmNow*511.0f)*fAmmount*iCurrentValue);
  const FLOAT fNormRnd1   = (FLOAT)((iRandomizer ^ (iRandomizer>>9)) & 1023) * 0.0009775f;  // 1/1023 - normalized
  const FLOAT fNormRnd2   = (FLOAT)((iRandomizer ^ (iRandomizer>>7)) & 1023) * 0.0009775f;  // 1/1023 - normalized
  fMoverX = (fNormRnd1 -0.5f) * fMultiplier;
  fMoverY = (fNormRnd2 -0.5f) * fMultiplier;
  // clamp to adjusted ammount (pixels relative to resolution and HUD scale
  fMoverX = Clamp( fMoverX, -fAmmount, fAmmount);
  fMoverY = Clamp( fMoverY, -fAmmount, fAmmount);
  if( tmDelta < SHAKE_TIME/3) return C_WHITE;
  else return NONE;
//return FloatToInt(tmDelta*4) & 1 ? C_WHITE : NONE;
}


// get current color from local color transitions table
// Everything a HUD draw needs: which port, its size, the scaling factors, the
// accent colour (preset, then the player's override) and the fade alpha. Shared by
// the live HUD and the menu's appearance preview so the two cannot disagree.
extern void InitHUD(void);

// The HUD's icons and numbers come from the preset's texture list, and the preset can
// change while the game runs (UI Settings). InitHUD loads them once, at startup, so a
// change used to move the colour and nothing else - reload when the preset does, or
// the preview of another game's HUD is a lie.
static std::string _strHudLoadedPreset;

// Which preset this draw should use: the one the settings preview is pointing at,
// otherwise the one in force.
static BOOL HUD_ResolvePresetForDraw(Se1UiPreset &up)
{
  if (ui_strPreviewHud != "") {
    return SE_ConfigGetUiPreset("hud", (const char *)ui_strPreviewHud, up);
  }
  return SE_ConfigGetUiSelected("hud", ui_strPresetHud, up);
}

static void HUD_EnsurePresetTextures(void)
{
  Se1UiPreset up;
  if (!HUD_ResolvePresetForDraw(up)) return;
  if (up.name == _strHudLoadedPreset) return;
  try {
    InitHUD();   // loads every HUD texture from whichever preset is wanted now
  } catch (const char *strError) {
    CPrintF("[hud] preset '%s' could not be loaded: %s\n", (const char *)up.name.c_str(), strError);
  }
}

static void HUD_ReadColors(const Se1UiPreset &p)
{
  _hl.colAmmoEmpty      = (COLOR)p.color("ammo_empty", C_mdGRAY);
  _hl.colSnoop          = (COLOR)p.color("snoop", SE_COL_ORANGE_NEUTRAL);
  _hl.colSnoopFlash     = (COLOR)p.color("snoop_flash", SE_COL_ORANGE_DARK);
  _hl.colWeaponIcon     = (COLOR)p.color("weapon_icon", 0xccddff00);
  _hl.colWeaponSelected = (COLOR)p.color("weapon_selected", 0xffcc0000);
  _hl.colWeaponEmpty    = (COLOR)p.color("weapon_empty", 0x22334400);
}

static COLOR GetCurrentColor( FLOAT fNormalizedValue)
{
  // if value is in 'low' zone just return plain 'low' alert color
  if( fNormalizedValue < _cttHUD.ctt_fLowMedium) return( _cttHUD.ctt_colLow & 0xFFFFFF00);
  // if value is in out of 'extreme' zone just return 'extreme' color
  if( fNormalizedValue > 1.0f) return( _cttHUD.ctt_colFine & 0xFFFFFF00);
 
  COLOR col;
  // should blend colors?
  if( _cttHUD.ctt_bSmooth)
  { // lets do some interpolations
    FLOAT fd, f1, f2;
    COLOR col1, col2;
    UBYTE ubH,ubS,ubV, ubH2,ubS2,ubV2;
    // determine two colors for interpolation
    if( fNormalizedValue > _cttHUD.ctt_fMediumHigh) {
      f1   = 1.0f;
      f2   = _cttHUD.ctt_fMediumHigh;
      col1 = _cttHUD.ctt_colHigh;
      col2 = _cttHUD.ctt_colMedium;
    } else { // fNormalizedValue > _cttHUD.ctt_fLowMedium == TRUE !
      f1   = _cttHUD.ctt_fMediumHigh;
      f2   = _cttHUD.ctt_fLowMedium;
      col1 = _cttHUD.ctt_colMedium;
      col2 = _cttHUD.ctt_colLow;
    }
    // determine interpolation strength
    fd = (fNormalizedValue-f2) / (f1-f2);
    // convert colors to HSV
    ColorToHSV( col1, ubH,  ubS,  ubV);
    ColorToHSV( col2, ubH2, ubS2, ubV2);
    // interpolate H, S and V components
    ubH = (UBYTE)(ubH*fd + ubH2*(1.0f-fd));
    ubS = (UBYTE)(ubS*fd + ubS2*(1.0f-fd));
    ubV = (UBYTE)(ubV*fd + ubV2*(1.0f-fd));
    // convert HSV back to COLOR
    col = HSVToColor( ubH, ubS, ubV);
  }
  else
  { // simple color picker
    col = _cttHUD.ctt_colMedium;
    if( fNormalizedValue > _cttHUD.ctt_fMediumHigh) col = _cttHUD.ctt_colHigh;
  }
  // all done
  return( col & 0xFFFFFF00);
}



// fill array with players' statistics (returns current number of players in game)
extern INDEX SetAllPlayersStats( INDEX iSortKey)
{
  // determine maximum number of players for this session
  INDEX iPlayers    = 0;
  INDEX iMaxPlayers = _penPlayer->GetMaxPlayers();
  CPlayer *penCurrent;
  // loop thru potentional players 
  for( INDEX i=0; i<iMaxPlayers; i++)
  { // ignore non-existent players
    penCurrent = (CPlayer*)&*_penPlayer->GetPlayerEntity(i);
    if( penCurrent==NULL) continue;
    // fill in player parameters
    _apenPlayers[iPlayers] = penCurrent;
    // advance to next real player
    iPlayers++;
  }
  // sort statistics by some key if needed
  switch( iSortKey) {
  case PSK_NAME:    qsort( _apenPlayers, iPlayers, sizeof(CPlayer*), qsort_CompareNames);   break;
  case PSK_SCORE:   qsort( _apenPlayers, iPlayers, sizeof(CPlayer*), qsort_CompareScores);  break;
  case PSK_HEALTH:  qsort( _apenPlayers, iPlayers, sizeof(CPlayer*), qsort_CompareHealth);  break;
  case PSK_MANA:    qsort( _apenPlayers, iPlayers, sizeof(CPlayer*), qsort_CompareManas);   break;
  case PSK_FRAGS:   qsort( _apenPlayers, iPlayers, sizeof(CPlayer*), qsort_CompareFrags);   break;
  case PSK_DEATHS:  qsort( _apenPlayers, iPlayers, sizeof(CPlayer*), qsort_CompareDeaths);  break;
  default:  break;  // invalid or NONE key specified so do nothing
  }
  // all done
  return iPlayers;
}



// ----------------------- drawing functions

// draw border with filter
static void HUD_DrawBorder( FLOAT fCenterX, FLOAT fCenterY, FLOAT fSizeX, FLOAT fSizeY, COLOR colTiles)
{
  // determine location
  const FLOAT fCenterI  = fCenterX*_pixDPWidth  / 640.0f;
  const FLOAT fCenterJ  = fCenterY*_pixDPHeight / (480.0f * _pDP->dp_fWideAdjustment);
  const FLOAT fSizeI    = _fResolutionScaling * _fCustomScalingAdjustment * fSizeX;
  const FLOAT fSizeJ    = _fResolutionScaling * _fCustomScalingAdjustment * fSizeY;
  const FLOAT fTileSize = 8*_fResolutionScaling * _fCustomScalingAdjustment * _fCustomScaling;
  // determine exact positions
  const FLOAT fLeft  = fCenterI  - fSizeI/2 -1; 
  const FLOAT fRight = fCenterI  + fSizeI/2 +1; 
  const FLOAT fUp    = fCenterJ  - fSizeJ/2 -1; 
  const FLOAT fDown  = fCenterJ  + fSizeJ/2 +1;
  const FLOAT fLeftEnd  = fLeft  + fTileSize;
  const FLOAT fRightBeg = fRight - fTileSize; 
  const FLOAT fUpEnd    = fUp    + fTileSize; 
  const FLOAT fDownBeg  = fDown  - fTileSize; 
  // prepare texture                 
  colTiles |= _ulAlphaHUD;
  // put corners
  _pDP->InitTexture( &_toTile, TRUE); // clamping on!
  _pDP->AddTexture( fLeft, fUp,   fLeftEnd, fUpEnd,   colTiles);
  _pDP->AddTexture( fRight,fUp,   fRightBeg,fUpEnd,   colTiles);
  _pDP->AddTexture( fRight,fDown, fRightBeg,fDownBeg, colTiles);
  _pDP->AddTexture( fLeft, fDown, fLeftEnd, fDownBeg, colTiles);
  // put edges
  _pDP->AddTexture( fLeftEnd,fUp,    fRightBeg,fUpEnd,   0.4f,0.0f, 0.6f,1.0f, colTiles);
  _pDP->AddTexture( fLeftEnd,fDown,  fRightBeg,fDownBeg, 0.4f,0.0f, 0.6f,1.0f, colTiles);
  _pDP->AddTexture( fLeft,   fUpEnd, fLeftEnd, fDownBeg, 0.0f,0.4f, 1.0f,0.6f, colTiles);
  _pDP->AddTexture( fRight,  fUpEnd, fRightBeg,fDownBeg, 0.0f,0.4f, 1.0f,0.6f, colTiles);
  // put center
  _pDP->AddTexture( fLeftEnd, fUpEnd, fRightBeg, fDownBeg, 0.4f,0.4f, 0.6f,0.6f, colTiles);
  _pDP->FlushRenderingQueue();
}


// draw icon texture (if color = NONE, use colortransitions structure)
static void HUD_DrawIcon( FLOAT fCenterX, FLOAT fCenterY, CTextureObject &toIcon,
                          COLOR colDefault, FLOAT fNormValue, BOOL bBlink)
{
  // determine color
  COLOR col = colDefault;
  if( col==NONE) col = GetCurrentColor( fNormValue);
  // determine blinking state
  if( bBlink && fNormValue<=(_cttHUD.ctt_fLowMedium/2)) {
    // activate blinking only if value is <= half the low edge
    INDEX iCurrentTime = (INDEX)(_tmNow*4);
    if( iCurrentTime&1) col = C_vdGRAY;
  }
  // determine location
  const FLOAT fCenterI = fCenterX*_pixDPWidth  / 640.0f;
  const FLOAT fCenterJ = fCenterY*_pixDPHeight / (480.0f * _pDP->dp_fWideAdjustment);
  // determine dimensions
  CTextureData *ptd = (CTextureData*)toIcon.GetData();
  // a preset without this art (TFE's has no sniper/powerup icons) leaves it unset
  if (ptd == NULL) return;
  const FLOAT fHalfSizeI = _fResolutionScaling * _fCustomScalingAdjustment * _fCustomScaling * ptd->GetPixWidth()  *0.5f;
  const FLOAT fHalfSizeJ = _fResolutionScaling * _fCustomScalingAdjustment * _fCustomScaling * ptd->GetPixHeight() *0.5f;
  // done
  _pDP->InitTexture( &toIcon);
  _pDP->AddTexture( fCenterI-fHalfSizeI, fCenterJ-fHalfSizeJ,
                    fCenterI+fHalfSizeI, fCenterJ+fHalfSizeJ, col|_ulAlphaHUD);
  _pDP->FlushRenderingQueue();
}


// draw text (or numbers, whatever)
static void HUD_DrawText( FLOAT fCenterX, FLOAT fCenterY, const CTString &strText,
                          COLOR colDefault, FLOAT fNormValue)
{
  // determine color
  COLOR col = colDefault;
  if( col==NONE) col = GetCurrentColor( fNormValue);
  // determine location
  PIX pixCenterI = (PIX)(fCenterX*_pixDPWidth  / 640.0f);
  PIX pixCenterJ = (PIX)(fCenterY*_pixDPHeight / (480.0f * _pDP->dp_fWideAdjustment));
  // done
  _pDP->SetTextScaling( _fResolutionScaling * _fCustomScalingAdjustment * _fCustomScaling);
  _pDP->PutTextCXY( strText, pixCenterI, pixCenterJ, col|_ulAlphaHUD);
}


// draw bar
static void HUD_DrawBar( FLOAT fCenterX, FLOAT fCenterY, PIX pixSizeX, PIX pixSizeY,
                         enum BarOrientations eBarOrientation, COLOR colDefault, FLOAT fNormValue)
{
  // determine color
  COLOR col = colDefault;
  if( col==NONE) col = GetCurrentColor( fNormValue);
  // determine location and size
  PIX pixCenterI = (PIX)(fCenterX*_pixDPWidth  / 640.0f);
  PIX pixCenterJ = (PIX)(fCenterY*_pixDPHeight / (480.0f * _pDP->dp_fWideAdjustment));
  PIX pixSizeI   = (PIX)(_fResolutionScaling * _fCustomScalingAdjustment * pixSizeX);
  PIX pixSizeJ   = (PIX)(_fResolutionScaling * _fCustomScalingAdjustment * pixSizeY);
  // fill bar background area
  PIX pixLeft  = pixCenterI-pixSizeI/2;
  PIX pixUpper = pixCenterJ-pixSizeJ/2;
  // determine bar position and inner size
  switch( eBarOrientation) {
  case BO_UP:
    pixSizeJ = (PIX) (pixSizeJ*fNormValue);
    break;
  case BO_DOWN:
    pixUpper  = pixUpper + (PIX)ceil(pixSizeJ * (1.0f-fNormValue));
    pixSizeJ = (PIX) (pixSizeJ*fNormValue);
    break;
  case BO_LEFT:
    pixSizeI = (PIX) (pixSizeI*fNormValue);
    break;
  case BO_RIGHT:
    pixLeft   = pixLeft + (PIX)ceil(pixSizeI * (1.0f-fNormValue));
    pixSizeI = (PIX) (pixSizeI*fNormValue);
    break;
  }
  // done
  _pDP->Fill( pixLeft, pixUpper, pixSizeI, pixSizeJ, col|_ulAlphaHUD);
}

static void DrawRotatedQuad( class CTextureObject *_pTO, FLOAT fX, FLOAT fY, FLOAT fSize, ANGLE aAngle, COLOR col)
{
  FLOAT fSinA = Sin(aAngle);
  FLOAT fCosA = Cos(aAngle);
  FLOAT fSinPCos = fCosA*fSize+fSinA*fSize;
  FLOAT fSinMCos = fSinA*fSize-fCosA*fSize;
  FLOAT fI0, fJ0, fI1, fJ1, fI2, fJ2, fI3, fJ3;

  fI0 = fX-fSinPCos;  fJ0 = fY-fSinMCos;
  fI1 = fX+fSinMCos;  fJ1 = fY-fSinPCos;
  fI2 = fX+fSinPCos;  fJ2 = fY+fSinMCos;
  fI3 = fX-fSinMCos;  fJ3 = fY+fSinPCos;
  
  _pDP->InitTexture( _pTO);
  _pDP->AddTexture( fI0, fJ0, 0, 0, col,   fI1, fJ1, 0, 1, col,
                    fI2, fJ2, 1, 1, col,   fI3, fJ3, 1, 0, col);
  _pDP->FlushRenderingQueue();  

}

static void DrawAspectCorrectTextureCentered( class CTextureObject *_pTO, FLOAT fX, FLOAT fY, FLOAT fWidth, COLOR col)
{
  CTextureData *ptd = (CTextureData*)_pTO->GetData();
  FLOAT fTexSizeI = ptd->GetPixWidth();
  FLOAT fTexSizeJ = ptd->GetPixHeight();
  FLOAT fHeight = fWidth*fTexSizeJ/fTexSizeI;
  
  _pDP->InitTexture( _pTO);
  _pDP->AddTexture( fX-fWidth*0.5f, fY-fHeight*0.5f, fX+fWidth*0.5f, fY+fHeight*0.5f, 0, 0, 1, 1, col);
  _pDP->FlushRenderingQueue();
}

// draw sniper mask
static void HUD_DrawSniperMask( void )
{
  // a preset without sniper art has no mask to draw
  if (_toSniperMask.GetData() == NULL) return;
  // determine location
  const FLOAT fSizeI = _pixDPWidth;
  const FLOAT fSizeJ = _pixDPHeight;
  const FLOAT fCenterI = fSizeI/2;  
  const FLOAT fCenterJ = fSizeJ/2;  
  const FLOAT fBlackStrip = (fSizeI-fSizeJ)/2;

  COLOR colMask = C_WHITE|CT_OPAQUE;
  
  CTextureData *ptd = (CTextureData*)_toSniperMask.GetData();
  //const FLOAT fTexSizeI = ptd->GetPixWidth();
  //const FLOAT fTexSizeJ = ptd->GetPixHeight();

  // main sniper mask
  _pDP->InitTexture( &_toSniperMask);
  _pDP->AddTexture( fBlackStrip, 0, fCenterI, fCenterJ, 0.98f, 0.02f, 0, 1.0f, colMask);
  _pDP->AddTexture( fCenterI, 0, fSizeI-fBlackStrip, fCenterJ, 0, 0.02f, 0.98f, 1.0f, colMask);
  _pDP->AddTexture( fBlackStrip, fCenterJ, fCenterI, fSizeJ, 0.98f, 1.0f, 0, 0.02f, colMask);
  _pDP->AddTexture( fCenterI, fCenterJ, fSizeI-fBlackStrip, fSizeJ, 0, 1, 0.98f, 0.02f, colMask);
  _pDP->FlushRenderingQueue();
  _pDP->Fill( 0, 0, fBlackStrip+1, fSizeJ, C_BLACK|CT_OPAQUE);
  _pDP->Fill( fSizeI-fBlackStrip-1, 0, fBlackStrip+1, fSizeJ, C_BLACK|CT_OPAQUE);

  colMask = LerpColor(SE_COL_BLUE_LIGHT, C_WHITE, 0.25f);

  FLOAT _fYResolutionScaling = (FLOAT)_pixDPHeight/480.0f;

  FLOAT fDistance = _penWeapons->m_fRayHitDistance;
  FLOAT aFOV = Lerp(HUD_GAME_SNIPER_FOV_LAST(_penWeapons), HUD_GAME_SNIPER_FOV(_penWeapons),
                    _pTimer->GetLerpFactor());
  CTString strTmp;
  
  // wheel
  FLOAT fZoom = 1.0f/tan(RadAngle(aFOV)*0.5f);  // 2.0 - 8.0
  
  FLOAT fAFact = (Clamp(aFOV, 14.2f, 53.1f)-14.2f)/(53.1f-14.2f); // only for zooms 2x-4x !!!!!!
  ANGLE aAngle = 314.0f+fAFact*292.0f;

  DrawRotatedQuad(&_toSniperWheel, fCenterI, fCenterJ, 40.0f*_fYResolutionScaling,
                  aAngle, colMask|0x44);
  
  FLOAT fTM = _pTimer->GetLerpedCurrentTick();
  
  COLOR colLED;
  if (HUD_GAME_LAST_SNIPER_FIRE(_penWeapons)+1.25f<fTM) { // blinking
    colLED = 0x44FF22BB;
  } else {
    colLED = 0xFF4422DD;
  }

  // reload indicator
  DrawAspectCorrectTextureCentered(&_toSniperLed, fCenterI-37.0f*_fYResolutionScaling,
    fCenterJ+36.0f*_fYResolutionScaling, 15.0f*_fYResolutionScaling, colLED);
    
  if (_fResolutionScaling>=1.0f)
  {
    FLOAT _fIconSize;
    FLOAT _fLeftX,  _fLeftYU,  _fLeftYD;
    FLOAT _fRightX, _fRightYU, _fRightYD;

    if (_fResolutionScaling<=1.3f) {
      _pDP->SetFont( _pfdConsoleFont);
      _pDP->SetTextAspect( 1.0f);
      _pDP->SetTextScaling(1.0f);
      _fIconSize = 22.8f;
      _fLeftX = 159.0f;
      _fLeftYU = 8.0f;
      _fLeftYD = 6.0f;
      _fRightX = 159.0f;
      _fRightYU = 11.0f;
      _fRightYD = 6.0f;
    } else {
      _pDP->SetFont( _pfdDisplayFont);
      _pDP->SetTextAspect( 1.0f);
      _pDP->SetTextScaling(0.7f*_fYResolutionScaling);
      _fIconSize = 19.0f;
      _fLeftX = 162.0f;
      _fLeftYU = 8.0f;
      _fLeftYD = 6.0f;
      _fRightX = 162.0f;
      _fRightYU = 11.0f;
      _fRightYD = 6.0f;
    }
     
    // arrow + distance
    DrawAspectCorrectTextureCentered(&_toSniperArrow, fCenterI-_fLeftX*_fYResolutionScaling,
      fCenterJ-_fLeftYU*_fYResolutionScaling, _fIconSize*_fYResolutionScaling, 0xFFCC3399 );
    if (fDistance>9999.9f) { strTmp.PrintF("---.-");           }
    else if (TRUE)         { strTmp.PrintF("%.1f", fDistance); }
    _pDP->PutTextC( strTmp, fCenterI-_fLeftX*_fYResolutionScaling,
      fCenterJ+_fLeftYD*_fYResolutionScaling, colMask|0xaa);
    
    // eye + zoom level
    DrawAspectCorrectTextureCentered(&_toSniperEye,   fCenterI+_fRightX*_fYResolutionScaling,
      fCenterJ-_fRightYU*_fYResolutionScaling, _fIconSize*_fYResolutionScaling, 0xFFCC3399 ); //SE_COL_ORANGE_L
    strTmp.PrintF("%.1fx", fZoom);
    _pDP->PutTextC( strTmp, fCenterI+_fRightX*_fYResolutionScaling,
      fCenterJ+_fRightYD*_fYResolutionScaling, colMask|0xaa);
  }
}


// helper functions

// fill weapon and ammo table with current state
static void FillWeaponAmmoTables(void)
{
  // ammo quantities
  _aaiAmmo[0].ai_iAmmoAmmount    = _penWeapons->m_iShells;
  _aaiAmmo[0].ai_iMaxAmmoAmmount = _penWeapons->m_iMaxShells;
  _aaiAmmo[1].ai_iAmmoAmmount    = _penWeapons->m_iBullets;
  _aaiAmmo[1].ai_iMaxAmmoAmmount = _penWeapons->m_iMaxBullets;
  _aaiAmmo[2].ai_iAmmoAmmount    = _penWeapons->m_iRockets;
  _aaiAmmo[2].ai_iMaxAmmoAmmount = _penWeapons->m_iMaxRockets;
  _aaiAmmo[3].ai_iAmmoAmmount    = _penWeapons->m_iGrenades;
  _aaiAmmo[3].ai_iMaxAmmoAmmount = _penWeapons->m_iMaxGrenades;
  HUD_GameFillAmmo(_penWeapons, _aaiAmmo);
  _aaiAmmo[5].ai_iAmmoAmmount    = _penWeapons->m_iElectricity;
  _aaiAmmo[5].ai_iMaxAmmoAmmount = _penWeapons->m_iMaxElectricity;
  _aaiAmmo[6].ai_iAmmoAmmount    = _penWeapons->m_iIronBalls;
  _aaiAmmo[6].ai_iMaxAmmoAmmount = _penWeapons->m_iMaxIronBalls;

  // prepare ammo table for weapon possesion
  INDEX i, iAvailableWeapons = _penWeapons->m_iAvailableWeapons;
  for( i=0; i<8; i++) _aaiAmmo[i].ai_bHasWeapon = FALSE;
  // weapon possesion
  for( i=WEAPON_NONE+1; i<WEAPON_LAST; i++)
  {
    if( _awiWeapons[i].wi_wtWeapon!=WEAPON_NONE)
    {
      // regular weapons
      _awiWeapons[i].wi_bHasWeapon = (iAvailableWeapons&(1<<(_awiWeapons[i].wi_wtWeapon-1)));
      if( _awiWeapons[i].wi_paiAmmo!=NULL) _awiWeapons[i].wi_paiAmmo->ai_bHasWeapon |= _awiWeapons[i].wi_bHasWeapon;
    }
  }
}


//<<<<<<< DEBUG FUNCTIONS >>>>>>>

#ifdef ENTITY_DEBUG
CRationalEntity *DBG_prenStackOutputEntity = NULL;
#endif
void HUD_SetEntityForStackDisplay(CRationalEntity *pren)
{
#ifdef ENTITY_DEBUG
  DBG_prenStackOutputEntity = pren;
#endif
  return;
}

#ifdef ENTITY_DEBUG
static void HUD_DrawEntityStack()
{
  CTString strTemp;
  PIX pixFontHeight;
  ULONG pixTextBottom;

  if (tmp_ai[9]==12345)
  {
    if (DBG_prenStackOutputEntity!=NULL)
    {
      pixFontHeight = _pfdConsoleFont->fd_pixCharHeight;
      pixTextBottom = (ULONG) (_pixDPHeight*0.83);
      _pDP->SetFont( _pfdConsoleFont);
      _pDP->SetTextScaling( 1.0f);
    
      INDEX ctStates = DBG_prenStackOutputEntity->en_stslStateStack.Count();
      strTemp.PrintF("-- stack of '%s'(%s)@%gs\n", (const char *) DBG_prenStackOutputEntity->GetName(),
        (const char *) DBG_prenStackOutputEntity->en_pecClass->ec_pdecDLLClass->dec_strName,
        _pTimer->CurrentTick());
      _pDP->PutText( strTemp, 1, pixTextBottom-pixFontHeight*(ctStates+1), _colHUD|_ulAlphaHUD);
      
      for(INDEX iState=ctStates-1; iState>=0; iState--) {
        SLONG slState = DBG_prenStackOutputEntity->en_stslStateStack[iState];
        strTemp.PrintF("0x%08x %s\n", slState, 
          DBG_prenStackOutputEntity->en_pecClass->ec_pdecDLLClass->HandlerNameForState(slState));
        _pDP->PutText( strTemp, 1, pixTextBottom-pixFontHeight*(iState+1), _colHUD|_ulAlphaHUD);
      }
    }
  }
}
#endif
//<<<<<<< DEBUG FUNCTIONS >>>>>>>

// main

// render interface (frontend) to drawport
// (units are in pixels for 640x480 resolution - for other res HUD will be scalled automatically)
#define TXT_WIDTH_SCORE		5
#define TXT_WIDTH_ARMOR		4
#define TXT_WIDTH_HEALTH	4
#define TXT_WIDTH_DEATHS	4
#define TXT_WIDTH_FRAGS		4
#define TXT_WIDTH_MANA		5
#define TXT_WIDTH_PING		3
#define TXT_WIDTH_KILLS		4


// The single-player enemies counter ("Enemies: 12/40") in the top right corner.
static void HUD_DrawEnemies(FLOAT fOneUnit)
{
  const FLOAT fTextScale  = (_fResolutionScaling+1) *0.5f;
  const COLOR colScore  = _colHUD;
    // set font and prepare font parameters
    _pfdDisplayFont->SetVariableWidth();
    _pDP->SetFont( _pfdDisplayFont);
    _pDP->SetTextScaling( fTextScale);
    FLOAT fCharHeight = (_pfdDisplayFont->GetHeight()-2)*fTextScale * 0.9;
    INDEX i=0;
    CTString strKillsC, strKillsT;
	strKillsC.PrintF("%d", _penPlayer->m_psLevelStats.ps_iKills);
	strKillsT.PrintF("%d",_penPlayer->m_psLevelTotal.ps_iKills>9999?9999:_penPlayer->m_psLevelTotal.ps_iKills);

    const FLOAT fCharWidth = (PIX)((_pfdDisplayFont->GetWidth()-2) *fTextScale);
    long textoffset = 1;
	textoffset += (TXT_WIDTH_KILLS /2);
   	//_pDP->PutTextC(strKillsT,			_pixDPWidth - textoffset * fCharWidth, fCharHeight*i+fOneUnit / 2, C_MAGENTA |_ulAlphaHUD); textoffset += (TXT_WIDTH_KILLS/2);
	//_pDP->PutText("/",					_pixDPWidth - textoffset * fCharWidth, fCharHeight*i+fOneUnit / 2, C_MAGENTA |_ulAlphaHUD);	textoffset += 2;
	//_pDP->PutTextC(strKillsC,			_pixDPWidth - textoffset * fCharWidth, fCharHeight*i+fOneUnit / 2, C_MAGENTA |_ulAlphaHUD);	textoffset += (TXT_WIDTH_KILLS/2);
   	_pDP->PutTextC(strKillsT,			_pixDPWidth - textoffset * fCharWidth, fCharHeight*i+fOneUnit / 2, colScore |_ulAlphaHUD); textoffset += (TXT_WIDTH_KILLS/2);
	_pDP->PutText("/",					_pixDPWidth - textoffset * fCharWidth, fCharHeight*i+fOneUnit / 2, colScore |_ulAlphaHUD);	textoffset += 2;
	_pDP->PutTextC(strKillsC,			_pixDPWidth - textoffset * fCharWidth, fCharHeight*i+fOneUnit / 2, colScore |_ulAlphaHUD);	textoffset += (TXT_WIDTH_KILLS/2);
    _pDP->PutTextR("Enemies:",	            _pixDPWidth - textoffset * fCharWidth, fCharHeight*i+fOneUnit / 2, colScore |_ulAlphaHUD);
}

// What the multiplayer list leaves for the score and mana boxes after it.
struct HudPlayerList {
  INDEX iScoreSum;                                  // the squad's score (coop)
  COLOR colScore, colMana, colFrags, colDeaths;     // white when this player leads
};

// The multiplayer list in the top right corner (and the latency readout), drawn in
// the display font; the numbers font is current again afterwards.
static void HUD_DrawPlayerList(FLOAT fOneUnit, BOOL bPlayersRow, HudPlayerList &r)
{
  // determine scaling of normal text and play mode
  const FLOAT fTextScale  = (_fResolutionScaling+1) *0.5f;
  const BOOL bSinglePlay  =  GetSP()->sp_bSinglePlayer;
  const BOOL bCooperative =  GetSP()->sp_bCooperative && !bSinglePlay;
  const BOOL bScoreMatch  = !GetSP()->sp_bCooperative && !GetSP()->sp_bUseFrags;
  const BOOL bFragMatch   = !GetSP()->sp_bCooperative &&  GetSP()->sp_bUseFrags;
  COLOR colScore = _colHUD;
  COLOR colMana = C_lGRAY, colFrags = C_lGRAY, colDeaths = C_lGRAY, colHealth, colArmor;
  FLOAT fValue;
  //COLOR colScore  = _colHUD;
  INDEX iScoreSum = 0;

  // if not in single player mode, we'll have to calc (and maybe printout) other players' info
  if( !bSinglePlay)
  {
    // set font and prepare font parameters
    _pfdDisplayFont->SetVariableWidth();
    _pDP->SetFont( _pfdDisplayFont);
    _pDP->SetTextScaling( fTextScale);
    FLOAT fCharHeight = (_pfdDisplayFont->GetHeight()-2)*fTextScale * 0.9;
    // generate and sort by mana list of active players
    BOOL bMaxScore=TRUE, bMaxMana=TRUE, bMaxFrags=TRUE, bMaxDeaths=TRUE;
    hud_iSortPlayers = Clamp( hud_iSortPlayers, (INDEX)-1, (INDEX)6);
    SortKeys eKey = (SortKeys)hud_iSortPlayers;
    if (hud_iSortPlayers==-1) {
           if (bCooperative) eKey = PSK_HEALTH;
      else if (bScoreMatch)  eKey = PSK_SCORE;
      else if (bFragMatch)   eKey = PSK_FRAGS;
      else { ASSERT(FALSE);  eKey = PSK_NAME; }
    }
    if( bCooperative) eKey = (SortKeys)Clamp( (INDEX)eKey, (INDEX)0, (INDEX)3);
    if( eKey==PSK_HEALTH && (bScoreMatch || bFragMatch)) { eKey = PSK_NAME; }; // prevent health snooping in deathmatch
    INDEX iPlayers = SetAllPlayersStats(eKey);

    _pDP->SetTextScaling( fTextScale * 0.8);

    // loop thru players 
    for( INDEX i=0; i<iPlayers; i++)
    { // get player name and mana
      CPlayer *penPlayer = _apenPlayers[i];
      const CTString strName = penPlayer->GetPlayerName();
      const INDEX iScore  = penPlayer->m_psGameStats.ps_iScore;
      const INDEX iMana   = penPlayer->m_iMana;
      const INDEX iFrags  = penPlayer->m_psGameStats.ps_iKills;
      const INDEX iDeaths = penPlayer->m_psGameStats.ps_iDeaths;
      const INDEX iHealth = ClampDn( (INDEX)ceil( penPlayer->GetHealth()), (INDEX)0);
      const INDEX iArmor  = ClampDn( (INDEX)ceil( penPlayer->m_fArmor), (INDEX)0);
      CTString strScore, strMana, strFrags, strDeaths, strHealth, strArmor, strPing, strKillsC, strKillsT;
      strScore.PrintF(  "%d", iScore);
      strMana.PrintF(   "%d", iMana);
      strFrags.PrintF(  "%d", iFrags);
      strDeaths.PrintF( "%d", iDeaths);
      strHealth.PrintF( "%d", iHealth);
      strArmor.PrintF(  "%d", iArmor);
      // detemine corresponding colors
      colHealth = C_mlRED;
      colMana = colScore = colFrags = colDeaths = colArmor = C_lGRAY;
      if( iMana   > _penPlayer->m_iMana)                      { bMaxMana   = FALSE; colMana   = C_WHITE; }
      if( iScore  > _penPlayer->m_psGameStats.ps_iScore)      { bMaxScore  = FALSE; colScore  = C_WHITE; }
      if( iFrags  > _penPlayer->m_psGameStats.ps_iKills)      { bMaxFrags  = FALSE; colFrags  = C_WHITE; }
      if( iDeaths > _penPlayer->m_psGameStats.ps_iDeaths)     { bMaxDeaths = FALSE; colDeaths = C_WHITE; }
      if( penPlayer==_penPlayer) colScore = colMana = colFrags = colDeaths = _colHUD; // current player
      //if( iHealth>25) colHealth = _colHUD;
//####
	  //const INDEX iHealth = ClampDn( (INDEX)ceil( penPlayer->GetHealth()), 0L);
	  //strHealth.PrintF( "%d", iHealth);
	  fValue = ClampDn( penPlayer->GetHealth(), 0.0f);  // never show negative health
	  if (fValue > 500.0f)
	  {
		//strValue=" ~";
		fValue=999.0f;
	  }
	  strHealth.PrintF( "%d", (SLONG)ceil(fValue));
	      //if( iHealth>25) colHealth = _colHUD;
	      if( fValue>25.0f) colHealth = _colHUD;
	      const INDEX iPing   = ceil(penPlayer->en_tmPing*1000.0f);
	      strPing.PrintF("%d", iPing);
	      strKillsC.PrintF("%d", penPlayer->m_psLevelStats.ps_iKills);
	      strKillsT.PrintF("%d", penPlayer->m_psLevelTotal.ps_iKills>9999?9999:penPlayer->m_psLevelTotal.ps_iKills);
//####
      if( iArmor >25) colArmor  = _colHUD;
      // eventually print it out
      if( hud_iShowPlayers==1 || (hud_iShowPlayers==-1 && !bSinglePlay)) {
        // printout location and info aren't the same for deathmatch and coop play
        const FLOAT fCharWidth = (PIX)((_pfdDisplayFont->GetWidth()-2) *fTextScale);
//####
	    long textoffset = 1;
        INDEX j=i;
        if (bPlayersRow) { j++;}
        
        if( bCooperative)
	    {
	        if (hud_bShowKills)
		    {
		       textoffset += (TXT_WIDTH_KILLS /2);
   	           _pDP->PutTextC(strKillsT,			_pixDPWidth - textoffset * fCharWidth, fCharHeight*j+fOneUnit * 2, C_MAGENTA |_ulAlphaHUD); textoffset += (TXT_WIDTH_KILLS/2);
	           _pDP->PutText("/",					_pixDPWidth - textoffset * fCharWidth, fCharHeight*j+fOneUnit * 2, C_MAGENTA |_ulAlphaHUD);	textoffset += 2;
	           _pDP->PutTextC(strKillsC,			_pixDPWidth - textoffset * fCharWidth, fCharHeight*j+fOneUnit * 2, C_MAGENTA |_ulAlphaHUD);	textoffset += (TXT_WIDTH_KILLS/2);
	        }
	        if (hud_bShowPing)
		    {
	           _pDP->PutTextR("ms",				     _pixDPWidth - textoffset * fCharWidth, fCharHeight*j+fOneUnit * 2, C_YELLOW |_ulAlphaHUD);	textoffset += 2;
	           _pDP->PutTextR(strPing,			     _pixDPWidth - textoffset * fCharWidth, fCharHeight*j+fOneUnit * 2, C_YELLOW |_ulAlphaHUD);	textoffset += TXT_WIDTH_PING+1;
		    }
	       	_pDP->PutTextC(strArmor,			     _pixDPWidth - textoffset * fCharWidth, fCharHeight*j+fOneUnit * 2, colArmor |_ulAlphaHUD);	textoffset += (TXT_WIDTH_ARMOR/2);
	       	_pDP->PutText("/",					     _pixDPWidth - textoffset * fCharWidth, fCharHeight*j+fOneUnit * 2, _colHUD  |_ulAlphaHUD);	textoffset += 2;
	       	_pDP->PutTextC(strHealth,			     _pixDPWidth - textoffset * fCharWidth, fCharHeight*j+fOneUnit * 2, colHealth|_ulAlphaHUD);	textoffset += (TXT_WIDTH_HEALTH/2);
	    }else if( bScoreMatch) {
	        if (hud_bShowPing)
			{
	           _pDP->PutTextR("ms",				     _pixDPWidth - textoffset * fCharWidth, fCharHeight*j+fOneUnit * 2, C_YELLOW |_ulAlphaHUD);	textoffset += 2;
	           _pDP->PutTextR(strPing,				 _pixDPWidth - textoffset * fCharWidth, fCharHeight*j+fOneUnit * 2, C_YELLOW |_ulAlphaHUD);	textoffset += TXT_WIDTH_PING+1;
			}
			_pDP->PutTextC(strMana,                  _pixDPWidth - textoffset * fCharWidth, fCharHeight*j+fOneUnit * 2, colMana |_ulAlphaHUD);	textoffset += (TXT_WIDTH_MANA/2);
			_pDP->PutText("/",                       _pixDPWidth - textoffset * fCharWidth, fCharHeight*j+fOneUnit * 2, _colHUD |_ulAlphaHUD);	textoffset += 2;
			_pDP->PutTextC(strScore,                 _pixDPWidth - textoffset * fCharWidth, fCharHeight*j+fOneUnit * 2, colScore|_ulAlphaHUD);	textoffset += (TXT_WIDTH_SCORE/2);
	    }else { // fragmatch!
	        if (hud_bShowPing)
			{
	           _pDP->PutTextR("ms",				     _pixDPWidth - textoffset * fCharWidth, fCharHeight*j+fOneUnit * 2, C_YELLOW |_ulAlphaHUD);	textoffset += 2;
	           _pDP->PutTextR(strPing,		         _pixDPWidth - textoffset * fCharWidth, fCharHeight*j+fOneUnit * 2, C_YELLOW |_ulAlphaHUD);	textoffset += TXT_WIDTH_PING+1;
			}
			_pDP->PutTextC(strDeaths,                _pixDPWidth - textoffset * fCharWidth, fCharHeight*j+fOneUnit * 2, colDeaths|_ulAlphaHUD);	textoffset += (TXT_WIDTH_DEATHS/2);
			_pDP->PutText("/",                       _pixDPWidth - textoffset * fCharWidth, fCharHeight*j+fOneUnit * 2, _colHUD  |_ulAlphaHUD);	textoffset += 2;
			_pDP->PutTextC(strFrags,                 _pixDPWidth - textoffset * fCharWidth, fCharHeight*j+fOneUnit * 2, colFrags |_ulAlphaHUD);	textoffset += (TXT_WIDTH_FRAGS/2);
	    }
		_pDP->PutTextR(strName,	_pixDPWidth - textoffset * fCharWidth, fCharHeight*j+fOneUnit * 2, colScore |_ulAlphaHUD);
	  }
      // calculate summ of scores (for coop mode)
      iScoreSum += iScore;
    }
//####
 
    // prepare color for local player printouts
    bMaxScore  ? colScore  = C_WHITE : colScore  = C_lGRAY;
    bMaxMana   ? colMana   = C_WHITE : colMana   = C_lGRAY;
    bMaxFrags  ? colFrags  = C_WHITE : colFrags  = C_lGRAY;
    bMaxDeaths ? colDeaths = C_WHITE : colDeaths = C_lGRAY;
  }


  // printout player latency if needed
  if( hud_bShowLatency) {
    CTString strLatency;
    strLatency.PrintF( "%4.0fms", _penPlayer->m_tmLatency*1000.0f);
    PIX pixFontHeight = (PIX)(_pfdDisplayFont->GetHeight() *fTextScale +fTextScale+1);
    _pfdDisplayFont->SetFixedWidth();
    _pDP->SetFont( _pfdDisplayFont);
    _pDP->SetTextScaling( fTextScale);
    _pDP->SetTextCharSpacing( -2.0f*fTextScale);
    _pDP->PutTextR( strLatency, _pixDPWidth, _pixDPHeight-pixFontHeight, C_WHITE|CT_OPAQUE);
  }
  // restore font defaults
  _pfdDisplayFont->SetVariableWidth();
  _pDP->SetFont( &_fdNumbersFont);
  _pDP->SetTextCharSpacing(1);

  r.iScoreSum = iScoreSum;
  r.colScore = colScore;
  r.colMana = colMana;
  r.colFrags = colFrags;
  r.colDeaths = colDeaths;
}

// ----------------------- the HUD's Lua side
// The preset's script (ui/hud/<preset>.lua) lays the HUD out and builds its
// blocks from the primitives below; the player's state comes in as a table each
// frame. A preset whose script is missing or fails draws no HUD (the error is in
// the console).

static sol::table *_ptHudLua = NULL;            // the `hud` table passed to draw
static sol::protected_function *_pfnHudDraw = NULL;
static std::string _strHudScriptPreset;          // preset the script was loaded for
static BOOL _bHudScriptFailed = FALSE;           // report a failing draw only once

static COLOR HUD_LuaColor(const sol::object &o)
{
  return o.is<double>() ? (COLOR)(ULONG)(int64_t)o.as<double>() : (COLOR)NONE;
}
static CTextureObject *HUD_LuaTexture(const sol::object &o)
{
  return o.is<sol::lightuserdata_value>() ? (CTextureObject *)o.as<sol::lightuserdata_value>().value : NULL;
}
static sol::object HUD_LuaTex(sol::state_view L, CTextureObject *pto)
{
  if (pto == NULL || pto->GetData() == NULL) return sol::make_object(L, sol::lua_nil);
  return sol::make_object(L, sol::lightuserdata_value(pto));
}

static void HUD_LuaBuildApi(sol::state &L)
{
  sol::table hud = L.create_table();
  hud["border"] = [](double x, double y, double w, double h, sol::object col) {
    HUD_DrawBorder((FLOAT)x, (FLOAT)y, (FLOAT)w, (FLOAT)h, HUD_LuaColor(col));
  };
  hud["icon"] = [](double x, double y, sol::object tex, sol::object col, double norm, sol::optional<bool> blink) {
    CTextureObject *pto = HUD_LuaTexture(tex);
    if (pto != NULL) HUD_DrawIcon((FLOAT)x, (FLOAT)y, *pto, HUD_LuaColor(col), (FLOAT)norm, blink.value_or(false));
  };
  hud["text"] = [](double x, double y, const std::string &str, sol::object col, double norm) {
    HUD_DrawText((FLOAT)x, (FLOAT)y, str.c_str(), HUD_LuaColor(col), (FLOAT)norm);
  };
  hud["bar"] = [](double x, double y, double w, double h, const std::string &dir, sol::object col, double norm) {
    const BarOrientations eDir = dir == "up" ? BO_UP : dir == "down" ? BO_DOWN : dir == "left" ? BO_LEFT : BO_RIGHT;
    HUD_DrawBar((FLOAT)x, (FLOAT)y, (PIX)(INDEX)w, (PIX)(INDEX)h, eDir, HUD_LuaColor(col), (FLOAT)norm);
  };
  // value colours: fine/high/medium/low and their thresholds, for icons, texts and
  // bars drawn without a colour of their own
  hud["transitions"] = [](double fine, double high, double medium, double low, double medHigh, double lowMed) {
    PrepareColorTransitions((COLOR)(ULONG)(int64_t)fine, (COLOR)(ULONG)(int64_t)high, (COLOR)(ULONG)(int64_t)medium,
                            (COLOR)(ULONG)(int64_t)low, (FLOAT)medHigh, (FLOAT)lowMed, FALSE);
  };
  // the size factor of what is drawn next, and the HUD's overall scale
  hud["adjust"] = [](double f) { _fCustomScalingAdjustment = (FLOAT)f; };
  hud["scaling"] = [](sol::optional<double> f) -> double {
    if (f) _fCustomScaling = (FLOAT)*f;
    return _fCustomScaling;
  };
  // A value that changed shakes for a moment: the colour to draw it in (nil = the
  // value colour) and the offset. `slot` is "health", "armor", "ammo" or an ammo
  // list entry's slot.
  hud["shaker"] = [](sol::this_state ts, double amount, double value, sol::object slot) {
    sol::state_view L(ts);
    CPlayer *penLast = (CPlayer *)_penPlayer;
    if (_penPlayer->IsPredictor()) penLast = (CPlayer *)(((CPlayer *)_penPlayer)->GetPredicted());
    INDEX *piLast = NULL;
    TIME *ptmChanged = NULL;
    if (slot.is<std::string>()) {
      const std::string str = slot.as<std::string>();
      if (str == "health")     { piLast = &penLast->m_iLastHealth; ptmChanged = &penLast->m_tmHealthChanged; }
      else if (str == "armor") { piLast = &penLast->m_iLastArmor;  ptmChanged = &penLast->m_tmArmorChanged; }
      else if (str == "ammo")  { piLast = &penLast->m_iLastAmmo;   ptmChanged = &penLast->m_tmAmmoChanged; }
    } else if (slot.is<double>()) {
      const INDEX i = (INDEX)slot.as<double>();
      if (i >= 0 && i < 8) { piLast = &_aaiAmmo[i].ai_iLastAmmoAmmount; ptmChanged = &_aaiAmmo[i].ai_tmAmmoChanged; }
    }
    FLOAT fMoverX = 0, fMoverY = 0;
    COLOR col = NONE;
    if (piLast != NULL) col = AddShaker((PIX)amount, (INDEX)value, *piLast, *ptmChanged, fMoverX, fMoverY);
    return std::make_tuple(col == NONE ? sol::make_object(L, sol::lua_nil) : sol::make_object(L, (double)col),
                           (double)fMoverX, (double)fMoverY);
  };
  hud["lerp_color"] = [](double a, double b, double f) {
    return (double)LerpColor((COLOR)(ULONG)(int64_t)a, (COLOR)(ULONG)(int64_t)b, (FLOAT)f);
  };
  // a powerup icon blinking out plays its warning sound, once per blink
  hud["powerup_sound"] = [](double norm) {
    if (norm <= _cttHUD.ctt_fLowMedium/2) {
      const INDEX iLastTime = (INDEX)(_tmLast*4);
      const INDEX iCurrentTime = (INDEX)(_tmNow*4);
      if (iCurrentTime&1 & !(iLastTime&1)) HUD_GAME_PLAY_POWERUP_SOUND((CPlayer *)_penPlayer);
    }
  };
  // whole blocks drawn in C++: the enemies counter and the multiplayer list
  hud["enemies"] = [](double fOneUnit) { HUD_DrawEnemies((FLOAT)fOneUnit); };
  hud["players"] = [](sol::this_state ts, double fOneUnit, sol::optional<bool> bPlayersRow) {
    sol::state_view L(ts);
    HudPlayerList pl;
    HUD_DrawPlayerList((FLOAT)fOneUnit, bPlayersRow.value_or(false), pl);
    sol::table t = L.create_table();
    t["score_sum"] = pl.iScoreSum;
    t["score"] = (double)pl.colScore;  t["mana"] = (double)pl.colMana;
    t["frags"] = (double)pl.colFrags;  t["deaths"] = (double)pl.colDeaths;
    return t;
  };
  sol::table c = L.create_table();
  c["white"] = (double)C_WHITE;  c["red"] = (double)C_RED;  c["lgray"] = (double)C_lGRAY;
  c["orange_light"] = (double)SE_COL_ORANGE_LIGHT;  c["bluegreen_light"] = (double)SE_COL_BLUEGREEN_LT;
  hud["colors"] = c;
  _ptHudLua = new sol::table(hud);
}

// Loads the preset's script when the preset changes.
static void HUD_LuaEnsureScript(const Se1UiPreset &up)
{
  if (_ptHudLua != NULL && up.name == _strHudScriptPreset) return;
  sol::state &L = SE_Lua();
  if (_ptHudLua == NULL) HUD_LuaBuildApi(L);
  delete _pfnHudDraw; _pfnHudDraw = NULL;
  _strHudScriptPreset = up.name;
  _bHudScriptFailed = FALSE;
  sol::object result;
  if (!SE_LuaRunFile(("ui/hud/" + up.name + ".lua").c_str(), result)) return;
  sol::object draw = result.is<sol::table>() ? result.as<sol::table>()["draw"] : sol::object();
  if (draw.get_type() != sol::type::function) {
    SE_LuaReport(("ui/hud/" + up.name + ".lua").c_str(), "does not return a table with draw(hud, player)");
    return;
  }
  _pfnHudDraw = new sol::protected_function(draw);
}

// The player's state for this frame, as the script sees it.
static sol::table HUD_LuaPlayer(sol::state_view L, const CPlayer *penOwner)
{
  sol::table p = L.create_table();
  p["health"] = (double)_penPlayer->GetHealth();
  p["armor"] = (double)_penPlayer->m_fArmor;
  p["top_health"] = TOP_HEALTH;
  p["top_armor"] = TOP_ARMOR;

  const INDEX iCurrent = _penWeapons->m_iCurrentWeapon;
  const INDEX iWanted = _penWeapons->m_iWantedWeapon;
  CTextureObject *ptoAmmo = _awiWeapons[iCurrent].wi_paiAmmo != NULL ? _awiWeapons[iCurrent].wi_paiAmmo->ai_ptoAmmo : NULL;
  p["weapon_tex"] = HUD_LuaTex(L, _awiWeapons[iCurrent].wi_ptoWeapon);
  p["wanted_tex"] = HUD_LuaTex(L, _awiWeapons[iWanted].wi_ptoWeapon);
  p["ammo_tex"] = HUD_LuaTex(L, ptoAmmo);
  p["has_ammo_weapon"] = ptoAmmo != NULL;
  p["has_weapon"] = _awiWeapons[iCurrent].wi_ptoWeapon != NULL;
  p["ammo"] = (double)_penWeapons->GetAmmo();
  p["max_ammo"] = (double)_penWeapons->GetMaxAmmo();
  p["infinite_ammo"] = GetSP()->sp_bInfiniteAmmo != 0;

  // the ammo list, in the order it is drawn from the right
  sol::table ammo = L.create_table();
  for (INDEX ii = 7, n = 1; ii >= 0; ii--) {
    const INDEX i = aiAmmoRemap[ii];
    const AmmoInfo &ai = _aaiAmmo[i];
    sol::table a = L.create_table();
    a["slot"] = i;
    a["tex"] = HUD_LuaTex(L, ai.ai_ptoAmmo);
    a["amount"] = ai.ai_iAmmoAmmount;
    a["max"] = ai.ai_iMaxAmmoAmmount;
    a["has_weapon"] = ai.ai_bHasWeapon != 0;
    a["current"] = ptoAmmo == ai.ai_ptoAmmo;
    ammo[n++] = a;
  }
  p["ammo_list"] = ammo;

  // the weapons the player has, in the weapon-change row's order
  sol::table weapons = L.create_table();
  for (INDEX ii = WEAPON_NONE+1, n = 1; ii < WEAPON_LAST; ii++) {
    const WeaponInfo &wi = _awiWeapons[aiWeaponsRemap[ii]];
    if (wi.wi_wtWeapon == WEAPON_NONE || wi.wi_wtWeapon == WEAPON_DOUBLECOLT || !wi.wi_bHasWeapon) continue;
    sol::table w = L.create_table();
    w["tex"] = HUD_LuaTex(L, wi.wi_ptoWeapon);
    w["wanted"] = wi.wi_ptoWeapon == _awiWeapons[iWanted].wi_ptoWeapon;
    w["empty"] = wi.wi_paiAmmo != NULL && wi.wi_paiAmmo->ai_iAmmoAmmount == 0;
    weapons[n++] = w;
  }
  p["weapons"] = weapons;
  p["weapon_change"] = (double)_penWeapons->m_tmWeaponChangeRequired;

  p["bombs"] = (double)HUD_GamePlayerBombCount(_penPlayer);
  p["bomb_fired"] = (double)HUD_GamePlayerBombFired(_penPlayer);
  sol::table powerups = L.create_table();
  const TIME *ptm = HUD_GamePlayerPowerupTimes(_penPlayer);
  const TIME *ptmMax = HUD_GamePlayerPowerupMaxTimes(_penPlayer);
  if (ptm != NULL && ptmMax != NULL) {
    for (INDEX i = 0; i < MAX_POWERUPS; i++) {
      sol::table u = L.create_table();
      u["tex"] = HUD_LuaTex(L, &_atoPowerups[i]);
      u["until"] = (double)ptm[i];
      u["max"] = (double)ptmMax[i];
      powerups[i+1] = u;
    }
  }
  p["powerups"] = powerups;

  p["breathing"] = _penPlayer->IsConnected() && (_penPlayer->GetFlags()&ENF_ALIVE);
  p["oxygen"] = (double)(_penPlayer->en_tmMaxHoldBreath - (HUD_Tick() - _penPlayer->en_tmLastBreathed));

  // the boss's health, else the level's enemy counter, as a fraction; 0 = no bar
  FLOAT fBoss = 0;
  if (_penPlayer->m_penMainMusicHolder != NULL) {
    CMusicHolder &mh = (CMusicHolder&)*_penPlayer->m_penMainMusicHolder;
    if (mh.m_penBoss != NULL && (mh.m_penBoss->en_ulFlags&ENF_ALIVE)) {
      CEnemyBase &eb = (CEnemyBase&)*mh.m_penBoss;
      fBoss = eb.GetHealth()/eb.m_fMaxHealth;
    }
    if (mh.m_penCounter != NULL) {
      CEnemyCounter &ec = (CEnemyCounter&)*mh.m_penCounter;
      if (ec.m_iCount > 0) fBoss = (FLOAT)ec.m_iCount/ec.m_iCountFrom;
    }
  }
  p["boss"] = (double)fBoss;

  const BOOL bSinglePlay = GetSP()->sp_bSinglePlayer;
  p["single_player"] = bSinglePlay != 0;
  p["cooperative"] = GetSP()->sp_bCooperative && !bSinglePlay;
  p["score_match"] = !GetSP()->sp_bCooperative && !GetSP()->sp_bUseFrags;
  p["frag_match"] = !GetSP()->sp_bCooperative && GetSP()->sp_bUseFrags;
  p["show_match_info"] = HUD_GAME_SHOW_MATCH_INFO != 0;
  p["score"] = _penPlayer->m_psGameStats.ps_iScore;
  p["kills"] = _penPlayer->m_psGameStats.ps_iKills;
  p["deaths"] = _penPlayer->m_psGameStats.ps_iDeaths;
  p["mana"] = _penPlayer->m_iMana;
  p["high_score"] = _penPlayer->m_iHighScore;
  p["unread"] = _penPlayer->m_ctUnreadMessages;
  p["inbox_time"] = (double)_penPlayer->m_tmAnimateInbox;
  return p;
}

// Calls the preset's draw; FALSE when there is none or it fails.
static BOOL HUD_LuaDraw(const Se1UiPreset &up, COLOR colBorder, const CPlayer *penOwner)
{
  HUD_LuaEnsureScript(up);
  if (_pfnHudDraw == NULL) return FALSE;
  sol::state &L = SE_Lua();
  sol::table &hud = *_ptHudLua;
  hud["now"] = (double)_tmNow;
  hud["lerped_now"] = (double)HUD_LerpedTick();
  hud["wide"] = (double)_pDP->dp_fWideAdjustment;
  hud["char_width"] = (double)(_fdNumbersFont.GetWidth() + _fdNumbersFont.GetCharSpacing() + 1);
  hud["armor_height"] = (double)_fArmorHeightAdjuster;
  hud["frag_height"] = (double)_fFragScorerHeightAdjuster;
  hud["master"] = (double)_colHUD;
  hud["text_color"] = (double)_colHUDText;
  hud["border_color"] = (double)colBorder;
  hud["ammo_empty"] = (double)_hl.colAmmoEmpty;
  hud["weapon_icon"] = (double)_hl.colWeaponIcon;
  hud["weapon_selected"] = (double)_hl.colWeaponSelected;
  hud["weapon_empty"] = (double)_hl.colWeaponEmpty;
  sol::table tex = L.create_table();
  tex["health"] = HUD_LuaTex(L, &_toHealth);    tex["oxygen"] = HUD_LuaTex(L, &_toOxygen);
  tex["frags"] = HUD_LuaTex(L, &_toFrags);      tex["deaths"] = HUD_LuaTex(L, &_toDeaths);
  tex["hiscore"] = HUD_LuaTex(L, &_toHiScore);  tex["message"] = HUD_LuaTex(L, &_toMessage);
  tex["serious_bomb"] = HUD_LuaTex(L, &_toASeriousBomb);
  sol::table armor = L.create_table();
  for (INDEX i = 0; i < _iArmorIconCount; i++) armor[i+1] = HUD_LuaTex(L, &_atoArmor[i]);
  tex["armor"] = armor;
  sol::table cuts = L.create_table();
  for (size_t i = 0; i < _afArmorCuts.size(); i++) cuts[i+1] = (double)_afArmorCuts[i];
  tex["armor_cuts"] = cuts;
  hud["tex"] = tex;

  sol::protected_function_result r = (*_pfnHudDraw)(hud, HUD_LuaPlayer(L, penOwner));
  if (!r.valid()) {
    if (!_bHudScriptFailed) {
      sol::error e = r;
      SE_LuaReport(("ui/hud/" + up.name + ".lua").c_str(), e.what());
      _bHudScriptFailed = TRUE;
    }
    return FALSE;
  }
  return TRUE;
}

extern void DrawHUD( const CPlayer *penPlayerCurrent, CDrawPort *pdpCurrent, BOOL bSnooping, const CPlayer *penPlayerOwner);

// TFE's Player::DrawHUD passes no owner; the current player owns the view.
extern void DrawHUD( const CPlayer *penPlayerCurrent, CDrawPort *pdpCurrent, BOOL bSnooping)
{
  DrawHUD(penPlayerCurrent, pdpCurrent, bSnooping, penPlayerCurrent);
}

extern void DrawHUD( const CPlayer *penPlayerCurrent, CDrawPort *pdpCurrent, BOOL bSnooping, const CPlayer *penPlayerOwner)
{
  // no player - no info, sorry
  if( penPlayerCurrent==NULL || (penPlayerCurrent->GetFlags()&ENF_DELETED)) return;
  
  // if snooping and owner player ins NULL, return
  if ( bSnooping && penPlayerOwner==NULL) return;
  if ( penPlayerOwner==NULL) penPlayerOwner = penPlayerCurrent;

  // find last values in case of predictor
  CPlayer *penLast = (CPlayer*)penPlayerCurrent;
  if( penPlayerCurrent->IsPredictor()) penLast = (CPlayer*)(((CPlayer*)penPlayerCurrent)->GetPredicted());
  ASSERT( penLast!=NULL);
  if( penLast==NULL) return; // !!!! just in case

  // cache local variables
  hud_fOpacity = Clamp( hud_fOpacity, 0.1f, 1.0f);
  hud_fScaling = Clamp( hud_fScaling, 0.5f, 2.0f);
  _penPlayer  = penPlayerCurrent;
  _penWeapons = (CPlayerWeapons*)&*_penPlayer->m_penWeapons;
  _pDP        = pdpCurrent;
  _pixDPWidth   = _pDP->GetWidth();
  _pixDPHeight  = _pDP->GetHeight();
  _fCustomScaling     = hud_fScaling;
  _fCustomScalingAdjustment = 1.0f;
  _fResolutionScaling = (FLOAT)_pixDPWidth /640.0f;
  _fResolutionScalingY = (FLOAT)_pixDPHeight /480.0f;
  Se1UiPreset uiPreset;
  { // Follow the preview like the textures do, or the preview of the other game's HUD
    // keeps this game's colour.
    const BOOL bUiPreset = HUD_ResolvePresetForDraw(uiPreset);
    _colHUD = bUiPreset ? (COLOR)uiPreset.color("master", 0x4C80BB00) : (COLOR)0x4C80BB00;
    _colHUDText = bUiPreset ? (COLOR)uiPreset.color("text", SE_COL_ORANGE_LIGHT)
                            : (COLOR)SE_COL_ORANGE_LIGHT;
    HUD_ReadColors(bUiPreset ? uiPreset : Se1UiPreset());
    // 0 = no override; the preset's own colour stands.
    if (ui_colHud != 0) _colHUD = (COLOR)ui_colHud;
  }
  _ulAlphaHUD = NormFloatToByte(hud_fOpacity);
  _tmNow = HUD_Tick();

  // adjust borders color in case of spying mode
  COLOR colBorder = _colHUD; 
  
  if( bSnooping) {
    colBorder = _hl.colSnoop;
    if( ((ULONG)(_tmNow*5))&1) {
      colBorder = _hl.colSnoopFlash;
      _fCustomScaling *= 0.933f;
    }
  }

  // draw sniper mask (original mask even if snooping)
  {
    CPlayerWeapons *penOwnerWeapons = (CPlayerWeapons*)&*penPlayerOwner->m_penWeapons;
    if (HUD_GAME_WEAPON_IS_SNIPER(penOwnerWeapons) && HUD_GAME_WEAPON_SNIPING(penOwnerWeapons)) {
      HUD_DrawSniperMask();
    }
  }
   
  // the preset's script draws the rest, in the numbers font
  _pDP->SetFont( &_fdNumbersFont);
  FillWeaponAmmoTables();
  HUD_LuaDraw(uiPreset, colBorder, penPlayerOwner);

  #ifdef ENTITY_DEBUG
  // if entity debug is on, draw entity stack
  HUD_DrawEntityStack();
  #endif

  // draw cheat modes
  if( GetSP()->sp_ctMaxPlayers==1) {
    INDEX iLine=1;
    ULONG ulAlpha = (ULONG) (sin(_tmNow*16)*96 +128);
    PIX pixFontHeight = _pfdConsoleFont->fd_pixCharHeight;
    const COLOR colCheat = _colHUDText;
    _pDP->SetFont( _pfdConsoleFont);
    _pDP->SetTextScaling( 1.0f);
    const FLOAT fchtTM = cht_fTranslationMultiplier; // for text formatting sake :)
    if( fchtTM > 1.0f)  { _pDP->PutTextR( "turbo",     _pixDPWidth-1, _pixDPHeight-pixFontHeight*iLine, colCheat|ulAlpha); iLine++; }
    if( cht_bInvisible) { _pDP->PutTextR( "invisible", _pixDPWidth-1, _pixDPHeight-pixFontHeight*iLine, colCheat|ulAlpha); iLine++; }
    if( cht_bGhost)     { _pDP->PutTextR( "ghost",     _pixDPWidth-1, _pixDPHeight-pixFontHeight*iLine, colCheat|ulAlpha); iLine++; }
    if( cht_bFly)       { _pDP->PutTextR( "fly",       _pixDPWidth-1, _pixDPHeight-pixFontHeight*iLine, colCheat|ulAlpha); iLine++; }
    if( cht_bGod)       { _pDP->PutTextR( "god",       _pixDPWidth-1, _pixDPHeight-pixFontHeight*iLine, colCheat|ulAlpha); iLine++; }
  }

  // in the end, remember the current time so it can be used in the next frame
  _tmLast = _tmNow;

}



// initialize all that's needed for drawing the HUD
// Loads one HUD texture named by the ui/hud preset. A key the preset does not
// carry, or an asset that fails to load, warns and leaves the texture unset
// rather than killing the game the way the old blanket catch did - check.sh
// asserts every shipped preset carries the keys.
// Textures a preset does not carry (the other game's sniper/super art) are left
// unset on purpose; forcing them would dereference null.
static void HUD_ForceTexture(CTextureObject &to)
{
  CTextureData *ptd = (CTextureData*)to.GetData();
  if (ptd != NULL) ptd->Force(TEX_CONSTANT);
}

// The running game's own default HUD preset. A key the drawn preset does not
// carry (TFE's has no sniper or powerup art) falls back to it, so picking the other
// game's look never leaves a widget without an icon the game itself ships.
static Se1UiPreset _upHudGameDefault;

// A key the preset only derives from its `pattern` may name art this game does
// not ship (TFE has no WSniper.tex); count it only if the file is there.
static std::string HUD_TexturePath(const Se1UiPreset &preset, const char *strKey)
{
  std::string strPath = preset.texture(strKey, "");
  if (!strPath.empty() && !preset.listsTexture(strKey)
   && !FileExists(CTFileName(strPath.c_str(), 0))) {
    strPath.clear();
  }
  return strPath;
}

static void HUD_LoadTexture(CTextureObject &to, const Se1UiPreset &preset, const char *strKey,
                            BOOL bOptional)
{
  std::string strPath = HUD_TexturePath(preset, strKey);
  if (strPath.empty()) strPath = HUD_TexturePath(_upHudGameDefault, strKey);
  if (strPath.empty()) {
    // nothing to show; HUD_DrawIcon skips unset textures
    to.SetData(NULL);
    if (!bOptional) {
      CPrintF("[hud] preset '%s' has no texture for '%s'\n", preset.name.c_str(), strKey);
    }
    return;
  }
  try {
    to.SetData_t(CTFileName(strPath.c_str(), 0));   // same as CTFILENAME, from a runtime string
  } catch (const char *strError) {
    CPrintF("[hud] cannot load '%s' for '%s': %s\n", strPath.c_str(), strKey, strError);
  }
}

// Every shipped preset must carry these (tools/check.sh asserts it).
static void HUD_LoadPresetTexture(CTextureObject &to, const Se1UiPreset &preset, const char *strKey)
{
  HUD_LoadTexture(to, preset, strKey, FALSE);
}

// Art only some games have: sniper, powerups, serious bomb, chainsaw.
static void HUD_LoadOptionalTexture(CTextureObject &to, const Se1UiPreset &preset, const char *strKey)
{
  HUD_LoadTexture(to, preset, strKey, TRUE);
}

// Called by the menu when the previewed preset changes, not while a drawport is
// locked: InitHUD re-obtains textures, and doing that in the middle of a HUD draw
// left the preview drawing text but no textured panel.
DECL_DLL void HUD_PreparePreset(void)
{
  HUD_EnsurePresetTextures();
}

DECL_DLL void HUD_RenderPreview(INDEX iDrawportLo, INDEX iDrawportHi);

extern void InitHUD(void)
{
  // Declare the symbols the menu reaches through the shell. This is not generated
  // code, so the declarations survive an ECC rebuild.
  static BOOL bSymbolsDeclared = FALSE;
  if (!bSymbolsDeclared) {
    _pShell->DeclareSymbol("persistent user CTString ui_strPresetHud;", (void *)&ui_strPresetHud);
    _pShell->DeclareSymbol("persistent user CTString ui_strPresetGame;", (void *)&ui_strPresetGame);
    _pShell->DeclareSymbol("persistent user INDEX ui_colHud;",   (void *)&ui_colHud);
    _pShell->DeclareSymbol("persistent user INDEX hud_bMessagesAbovePowerups;", (void *)&hud_bMessagesAbovePowerups);
    _pShell->DeclareSymbol("persistent user INDEX hud_bOldBarPositions;", (void *)&hud_bOldBarPositions);
    _pShell->DeclareSymbol("user CTString ui_strPreviewHud;", (void *)&ui_strPreviewHud);
    _pShell->DeclareSymbol("user INDEX ui_bPreviewFreeze;", (void *)&ui_bPreviewFreeze);
    // The menu draws the HUD appearance through this; the exe cannot link the
    // entity module, so it comes in as a shell symbol (see CMGUIPreview::Render).
    _pShell->DeclareSymbol("void plr_PrepareHudPreset(void);", (void *)&HUD_PreparePreset);
    _pShell->DeclareSymbol("void plr_RenderHudPreview(INDEX, INDEX);", (void *)&HUD_RenderPreview);
    bSymbolsDeclared = TRUE;
  }

  Se1UiPreset up;
  const BOOL bUiPreset = HUD_ResolvePresetForDraw(up);
  _strHudLoadedPreset = bUiPreset ? up.name : std::string();
  if (!bUiPreset) CPrintF("[hud] no ui/hud preset resolved; HUD textures stay unloaded\n");
  HUD_InitWeaponTable();
  _upHudGameDefault = Se1UiPreset();
  SE_ConfigGetUiDefault("hud", _upHudGameDefault);
  try {
    // initialize and load HUD numbers font
    DECLARE_CTFILENAME( fnFont, "Fonts\\Numbers3.fnt");
    _fdNumbersFont.Load_t( fnFont);
    //_fdNumbersFont.SetCharSpacing(0);

    // initialize status bar textures
    HUD_LoadPresetTexture(_toHealth, up, "health");
    HUD_LoadPresetTexture(_toOxygen, up, "oxygen");
    HUD_LoadPresetTexture(_toFrags, up, "frags");
    HUD_LoadPresetTexture(_toDeaths, up, "deaths");
    HUD_LoadPresetTexture(_toScore, up, "score");
    HUD_LoadPresetTexture(_toHiScore, up, "hiscore");
    HUD_LoadPresetTexture(_toMessage, up, "message");
    HUD_LoadPresetTexture(_toMana, up, "mana");
    // Armor art follows the preset: TFE names one icon, TSE three split by
    // value. `[layout.armor] icons` is the list and the old `armor` key is the
    // fallback for presets that predate it.
    _iArmorIconCount = 0;
    _afArmorCuts.clear();
    const Se1UiElement *peArmor = up.layout.element("armor");
    if (bUiPreset && peArmor!=NULL && !peArmor->icons.empty()) {
      _iArmorIconCount = (INDEX)peArmor->icons.size();
      if (_iArmorIconCount>HUD_MAX_ARMOR_ICONS) _iArmorIconCount = HUD_MAX_ARMOR_ICONS;
      for (INDEX i=0; i<_iArmorIconCount; i++) {
        HUD_LoadPresetTexture(_atoArmor[i], up, peArmor->icons[i].c_str());
      }
      _afArmorCuts.assign(peArmor->cuts.begin(), peArmor->cuts.end());
    } else {
      HUD_LoadPresetTexture(_atoArmor[0], up, "armor");
      _iArmorIconCount = 1;
    }
    // initialize ammo textures                    
    HUD_LoadPresetTexture(_toAShells, up, "ashells");
    HUD_LoadPresetTexture(_toABullets, up, "abullets");
    HUD_LoadPresetTexture(_toARockets, up, "arockets");
    HUD_LoadPresetTexture(_toAGrenades, up, "agrenades");
    HUD_LoadPresetTexture(_toANapalm, up, "anapalm");
    HUD_LoadPresetTexture(_toAElectricity, up, "aelectricity");
    HUD_LoadPresetTexture(_toAIronBall, up, "aironball");
    HUD_LoadOptionalTexture(_toASniperBullets, up, "asniperbullets");
    HUD_LoadOptionalTexture(_toASeriousBomb, up, "aseriousbomb");
    // initialize weapon textures
    HUD_LoadPresetTexture(_toWKnife, up, "wknife");
    HUD_LoadPresetTexture(_toWColt, up, "wcolt");
    HUD_LoadPresetTexture(_toWSingleShotgun, up, "wsingleshotgun");
    HUD_LoadPresetTexture(_toWDoubleShotgun, up, "wdoubleshotgun");
    HUD_LoadPresetTexture(_toWTommygun, up, "wtommygun");
    HUD_LoadPresetTexture(_toWMinigun, up, "wminigun");
    HUD_LoadPresetTexture(_toWRocketLauncher, up, "wrocketlauncher");
    HUD_LoadPresetTexture(_toWGrenadeLauncher, up, "wgrenadelauncher");
    HUD_LoadPresetTexture(_toWLaser, up, "wlaser");
    HUD_LoadPresetTexture(_toWIronCannon, up, "wironcannon");
    HUD_LoadOptionalTexture(_toWChainsaw, up, "wchainsaw");
    HUD_LoadOptionalTexture(_toWSniper, up, "wsniper");
    HUD_LoadPresetTexture(_toWFlamer, up, "wflamer");
    // initialize powerup textures (DO NOT CHANGE ORDER!)
    HUD_LoadOptionalTexture(_atoPowerups[0], up, "powerup1");
    HUD_LoadOptionalTexture(_atoPowerups[1], up, "powerup2");
    HUD_LoadOptionalTexture(_atoPowerups[2], up, "powerup3");
    HUD_LoadOptionalTexture(_atoPowerups[3], up, "powerup4");
    // initialize sniper mask texture
    HUD_LoadOptionalTexture(_toSniperMask, up, "snipermask");
    HUD_LoadOptionalTexture(_toSniperWheel, up, "sniperwheel");
    HUD_LoadOptionalTexture(_toSniperArrow, up, "sniperarrow");
    HUD_LoadOptionalTexture(_toSniperEye, up, "snipereye");
    HUD_LoadOptionalTexture(_toSniperLed, up, "sniperled");
    // initialize tile texture
    HUD_LoadPresetTexture(_toTile, up, "tile");
    // set all textures as constant
    HUD_ForceTexture(_toHealth);
    HUD_ForceTexture(_toOxygen);
    HUD_ForceTexture(_toFrags);
    HUD_ForceTexture(_toDeaths);
    HUD_ForceTexture(_toScore);
    HUD_ForceTexture(_toHiScore);
    HUD_ForceTexture(_toMessage);
    HUD_ForceTexture(_toMana);
    for (INDEX i=0; i<_iArmorIconCount; i++) HUD_ForceTexture(_atoArmor[i]);

    HUD_ForceTexture(_toAShells);
    HUD_ForceTexture(_toABullets);
    HUD_ForceTexture(_toARockets);
    HUD_ForceTexture(_toAGrenades);
    HUD_ForceTexture(_toANapalm);
    HUD_ForceTexture(_toAElectricity);
    HUD_ForceTexture(_toAIronBall);
    HUD_ForceTexture(_toASniperBullets);
    HUD_ForceTexture(_toASeriousBomb);

    HUD_ForceTexture(_toWKnife);
    HUD_ForceTexture(_toWColt);
    HUD_ForceTexture(_toWSingleShotgun);
    HUD_ForceTexture(_toWDoubleShotgun);
    HUD_ForceTexture(_toWTommygun);
    HUD_ForceTexture(_toWRocketLauncher);
    HUD_ForceTexture(_toWGrenadeLauncher);
    HUD_ForceTexture(_toWChainsaw);
    HUD_ForceTexture(_toWLaser);
    HUD_ForceTexture(_toWIronCannon);
    HUD_ForceTexture(_toWSniper);
    HUD_ForceTexture(_toWMinigun);
    HUD_ForceTexture(_toWFlamer);
    
    HUD_ForceTexture(_atoPowerups[0]);
    HUD_ForceTexture(_atoPowerups[1]);
    HUD_ForceTexture(_atoPowerups[2]);
    HUD_ForceTexture(_atoPowerups[3]);
    HUD_ForceTexture(_toTile);
    HUD_ForceTexture(_toSniperMask);
    HUD_ForceTexture(_toSniperWheel);
    HUD_ForceTexture(_toSniperArrow);
    HUD_ForceTexture(_toSniperEye);
    HUD_ForceTexture(_toSniperLed);

  }
  catch (const char *strError) {
    FatalError( strError);
  }

}


// clean up
extern void EndHUD(void)
{

}

// The menu draws the HUD's appearance through this (see plr_RenderHudPreview): the
// exe's own renderer has no link-time access to the entity module, so the module
// exposes it as a shell symbol.
//
// It hands DrawHUD() a throwaway CPlayer carrying sample values, so this is the real
// HUD draw - same widgets, same layout, same toggles - not a redrawing of it. A bare
// CEntity default constructor touches neither the world nor the entity array, and
// CEntityPointer is a raw pointer, so a detached player needs nothing from the game
// to be built. The music holder path DrawHUD touches is NULL-guarded, and the sample
// ammo lives on this weapons object rather than in shared state, so nothing here can
// affect a running game.
// A shell function's arguments are 32-bit INDEX, so a 64-bit drawport pointer
// arrives in two halves and is put back together here. Passing it as one INDEX
// truncated it and DrawHUD dereferenced a severed address.
DECL_DLL void HUD_RenderPreview( INDEX iDrawportLo, INDEX iDrawportHi )
{
  const uintptr_t uiDrawport = (uintptr_t)(uint32_t)iDrawportLo
                            | ((uintptr_t)(uint32_t)iDrawportHi << 32);
  CDrawPort *pdp = (CDrawPort *)uiDrawport;
  if (pdp == NULL) return;
  if (_toHealth.GetData() == NULL) {
    InitHUD();
  }
  if (_toHealth.GetData() == NULL) return;   // nothing loaded, nothing to show

  // The fakes are built once and deliberately never destroyed: an entity destructor
  // removes itself from its own world's container, and these have no world, so
  // deleting one walks a null container. Nothing else holds them, so they live for
  // the session - two small objects in exchange for a preview that is safe to draw
  // every frame.
  static CPlayer *sppenPreview = NULL;
  static CPlayerWeapons *sppenPreviewWeapons = NULL;
  if (sppenPreview == NULL) {
    sppenPreviewWeapons = new CPlayerWeapons();
    sppenPreview = new CPlayer();
    // the property defaults the .es declares; a bare constructor leaves counters
    // like the unread messages and serious bombs as garbage
    sppenPreviewWeapons->SetDefaultProperties();
    sppenPreview->SetDefaultProperties();
    sppenPreview->m_penWeapons = sppenPreviewWeapons;

    // a level's enemy counter, so the boss/counter bar is in the picture
    CMusicHolder *penMusic = new CMusicHolder();
    CEnemyCounter *penCounter = new CEnemyCounter();
    penMusic->SetDefaultProperties();
    penCounter->SetDefaultProperties();
    penCounter->m_iCountFrom = 20;
    penCounter->m_iCount = 13;
    penMusic->m_penCounter = penCounter;
    sppenPreview->m_penMainMusicHolder = penMusic;

    sppenPreview->SetHealth(62.0f);
    sppenPreview->m_fArmor = 45.0f;
    sppenPreview->m_iMana = 120;
    sppenPreview->m_psGameStats.ps_iScore = 12345;
    sppenPreview->m_psGameStats.ps_iKills = 27;
    sppenPreview->m_psGameStats.ps_iDeaths = 3;
    sppenPreview->m_iHighScore = 23456;
    sppenPreview->m_tmLatency = 0.045f;

    // A believable loadout on this weapons object, because the HUD reads it for
    // real: GetAmmo()/GetMaxAmmo() size the ammo box from these, and the row of
    // ammo types is drawn only for weapons in the possession mask. Ammo past the
    // maximum scales the drawing past its box (a colt holds 6), which is what made
    // the preview grow stray lines.
    sppenPreviewWeapons->m_iCurrentWeapon = WEAPON_SINGLESHOTGUN;
    sppenPreviewWeapons->m_iWantedWeapon = WEAPON_SINGLESHOTGUN;
    sppenPreviewWeapons->m_iAvailableWeapons =
        1<<(WEAPON_KNIFE-1) | 1<<(WEAPON_COLT-1) | 1<<(WEAPON_SINGLESHOTGUN-1)
      | 1<<(WEAPON_TOMMYGUN-1)   | 1<<(WEAPON_ROCKETLAUNCHER-1);
    sppenPreviewWeapons->m_iColtBullets = 6;
    sppenPreviewWeapons->m_iShells = 23;
    sppenPreviewWeapons->m_iMaxShells = 60;
    sppenPreviewWeapons->m_iBullets = 141;
    sppenPreviewWeapons->m_iMaxBullets = 250;
    sppenPreviewWeapons->m_iRockets = 7;
    sppenPreviewWeapons->m_iMaxRockets = 15;
    sppenPreviewWeapons->m_iGrenades = 0;
    sppenPreviewWeapons->m_iMaxGrenades = 30;
    sppenPreview->m_ctUnreadMessages = 3;
  }

  // Everything that only shows for a moment in play is on all the time here: the
  // weapon-change row, and the new-message box sliding in every few seconds.
  _bHudClockPinned = ui_bPreviewFreeze != 0;
  _tmHudPinned = 2.0f;   // the message box at rest in the middle, nothing blinking
  const TIME tmNow = HUD_Tick();
  sppenPreviewWeapons->m_tmWeaponChangeRequired = tmNow;
  sppenPreview->m_tmAnimateInbox = tmNow - fmod(tmNow, 8.0f);   // 3s slide, 5s at rest
  HUD_GamePreviewSample(sppenPreview, tmNow);

  // DrawHUD reads the session (single player? infinite ammo?) through GetSP(),
  // which in the menu is whatever ran last. Draw a plain single-player game and
  // put the session back.
  CSessionProperties *psp = (CSessionProperties *)_pNetwork->GetSessionProperties();
  const CSessionProperties spSaved = *psp;
  psp->sp_bSinglePlayer = TRUE;
  psp->sp_bCooperative = TRUE;
  psp->sp_bInfiniteAmmo = FALSE;
  psp->sp_ctMaxPlayers = 1;

  // The fourth argument is the owning player for the spy's view; a preview has
  // none, and the real call site passes the same player in single player.
  DrawHUD( sppenPreview, pdp, /*bSnooping=*/FALSE, sppenPreview);
  *psp = spSaved;
  _bHudClockPinned = FALSE;
}
