#ifndef SE_INCL_HUDGAMEDATA_H
#define SE_INCL_HUDGAMEDATA_H
#ifdef PRAGMA_ONCE
  #pragma once
#endif

// The one place the shared HUD asks for state TFE does not have. The TSE module
// shadows this file (Entities/Sam1/TSE/Common/HudGameData.h) with the real
// sniper, serious-bomb and powerup fields. The widgets that use them are off in
// every TFE preset, so these inert answers are never drawn - they only keep the
// renderer compiling for both games without adding serialized ES properties.

#define HUD_GAME_WEAPON_IS_SNIPER(pw) FALSE
#define HUD_GAME_WEAPON_SNIPING(pw) FALSE
#define HUD_GAME_SNIPER_FOV(pw) 0.0f
#define HUD_GAME_SNIPER_FOV_LAST(pw) 0.0f
#define HUD_GAME_LAST_SNIPER_FIRE(pw) (-10.0f)
#define HUD_GAME_PLAY_POWERUP_SOUND(p) ((void)0)
#define HUD_GAME_SHOW_MATCH_INFO FALSE   // TFE has no match-info toggle

static inline INDEX HUD_GamePlayerBombCount(const CPlayer *p) { return 0; }
static inline TIME HUD_GamePlayerBombFired(const CPlayer *p) { return -10.0f; }
static inline const TIME *HUD_GamePlayerPowerupTimes(const CPlayer *p) { return NULL; }
static inline const TIME *HUD_GamePlayerPowerupMaxTimes(const CPlayer *p) { return NULL; }

static inline void HUD_GamePreviewSample(CPlayer *p, TIME tmNow) {}

// weapons.lua's sniper shot (WeaponData.cpp): TFE has no sniper bullet, so a script
// asking for one fails
static inline BOOL WD_GameSniperShot(CPlayerWeapons *pw, FLOAT fX, FLOAT fY, FLOAT fRange, FLOAT fDamage, FLOAT fImprecision) { return FALSE; }
// and its flamer (TFE has none)
static inline BOOL WD_GameChainProjectile(CPlayerWeapons *pw, CEntity *pen) { return FALSE; }
static inline void WD_GameFlameTimes(CPlayerWeapons *pw, BOOL bStart) {}
static inline void WD_GameFlameUnlink(CPlayerWeapons *pw) {}
// and its chainsaw (TFE has none)
static inline CSoundObject *WD_GameAmbient(CPlayer &pl) { return NULL; }
static inline BOOL WD_GameChainsawCut(CPlayerWeapons *pw, FLOAT fRange, FLOAT fWide, FLOAT fThickness, FLOAT fDamage) { return FALSE; }

#endif
