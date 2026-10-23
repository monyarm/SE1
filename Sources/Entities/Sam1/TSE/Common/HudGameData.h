#ifndef SE_INCL_HUDGAMEDATA_H
#define SE_INCL_HUDGAMEDATA_H
#ifdef PRAGMA_ONCE
  #pragma once
#endif

// TSE's half of the shared HUD's game data. The shared renderer includes
// "Entities/Common/HudGameData.h"; the TSE include layer shadows this file, so
// the same HUD code sees the real sniper, serious-bomb and powerup state.

#include "Entities/Common/WeaponData.h"

// a weapon with a scope (weapons.lua zoom)
#define HUD_GAME_WEAPON_IS_SNIPER(pw) WeaponData_HasZoom((pw)->m_iCurrentWeapon)
#define HUD_GAME_WEAPON_SNIPING(pw) ((pw)->m_bSniping)
#define HUD_GAME_SNIPER_FOV(pw) ((pw)->m_fSniperFOV)
#define HUD_GAME_SNIPER_FOV_LAST(pw) ((pw)->m_fSniperFOVlast)
#define HUD_GAME_LAST_SNIPER_FIRE(pw) ((pw)->m_tmLastSniperFire)
#define HUD_GAME_PLAY_POWERUP_SOUND(p) ((p)->PlayPowerUpSound())
extern INDEX hud_bShowMatchInfo;   // defined in TSE Player.es
#define HUD_GAME_SHOW_MATCH_INFO hud_bShowMatchInfo

static inline INDEX HUD_GamePlayerBombCount(const CPlayer *p) {
  return p->m_iSeriousBombCount;
}
static inline TIME HUD_GamePlayerBombFired(const CPlayer *p) {
  return p->m_tmSeriousBombFired;
}
static inline const TIME *HUD_GamePlayerPowerupTimes(const CPlayer *p) {
  return (const TIME *)&p->m_tmInvisibility;
}
static inline const TIME *HUD_GamePlayerPowerupMaxTimes(const CPlayer *p) {
  return (const TIME *)&p->m_tmInvisibilityMax;
}

// The settings preview's sample: two serious bombs and two powerups running.
static inline void HUD_GamePreviewSample(CPlayer *p, TIME tmNow) {
  p->m_iSeriousBombCount = 2;
  TIME *ptm = (TIME *)&p->m_tmInvisibility;
  TIME *ptmMax = (TIME *)&p->m_tmInvisibilityMax;
  ptm[0] = tmNow+20.0f;  ptmMax[0] = 30.0f;
  ptm[2] = tmNow+12.0f;  ptmMax[2] = 30.0f;
}

// weapons.lua's sniper shot (WeaponData.cpp)
static inline BOOL WD_GameSniperShot(CPlayerWeapons *pw, FLOAT fX, FLOAT fY, FLOAT fRange, FLOAT fDamage, FLOAT fImprecision) {
  pw->FireSniperBullet(fX, fY, fRange, fDamage, fImprecision);
  pw->m_tmLastSniperFire = _pTimer->CurrentTick();
  return TRUE;
}

// and its flamer: a flame chained to the last, the stream's start / stop times, and
// the last flame's link
static inline BOOL WD_GameChainProjectile(CPlayerWeapons *pw, CEntity *pen) {
  // link the last flame with this one (if not NULL or deleted), and this one to the weapons
  if (pw->m_penFlame!=NULL && !(pw->m_penFlame->GetFlags()&ENF_DELETED)) {
    ((CProjectile&)*pw->m_penFlame).m_penParticles = pen;
  }
  ((CProjectile&)*pen).m_penParticles = pw;
  pw->m_penFlame = pen;
  return TRUE;
}
static inline void WD_GameFlameTimes(CPlayerWeapons *pw, BOOL bStart) {
  if (bStart) {
    pw->m_tmFlamerStart = _pTimer->CurrentTick();
    pw->m_tmFlamerStop = 1e9;
  } else {
    pw->m_tmFlamerStop = _pTimer->CurrentTick();
  }
}
static inline void WD_GameFlameUnlink(CPlayerWeapons *pw) {
  if (pw->m_penFlame!=NULL && !(pw->m_penFlame->GetFlags()&ENF_DELETED)) {
    ((CProjectile&)*pw->m_penFlame).m_penParticles = NULL;
    pw->m_penFlame = NULL;
  }
}

// and its chainsaw: the engine's sound channel and one cut
static inline CSoundObject *WD_GameAmbient(CPlayer &pl) { return &pl.m_soWeaponAmbient; }
static inline BOOL WD_GameChainsawCut(CPlayerWeapons *pw, FLOAT fRange, FLOAT fWide, FLOAT fThickness, FLOAT fDamage) {
  pw->CutWithChainsaw(0, 0, fRange, fWide, fThickness, fDamage);
  return TRUE;
}

#endif
