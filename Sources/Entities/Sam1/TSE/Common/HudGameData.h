#ifndef SE_INCL_HUDGAMEDATA_H
#define SE_INCL_HUDGAMEDATA_H
#ifdef PRAGMA_ONCE
  #pragma once
#endif

// TSE's half of the shared HUD's game data. The shared renderer includes
// "Entities/Common/HudGameData.h"; the TSE include layer shadows this file, so
// the same HUD code sees the real sniper, serious-bomb and powerup state.

#define HUD_GAME_WEAPON_IS_SNIPER(pw) ((pw)->m_iCurrentWeapon == WEAPON_SNIPER)
#define HUD_GAME_WEAPON_SNIPING(pw) ((pw)->m_bSniping)
#define HUD_GAME_SNIPER_FOV(pw) ((pw)->m_fSniperFOV)
#define HUD_GAME_SNIPER_FOV_LAST(pw) ((pw)->m_fSniperFOVlast)
#define HUD_GAME_LAST_SNIPER_FIRE(pw) ((pw)->m_tmLastSniperFire)
#define HUD_GAME_PLAY_POWERUP_SOUND(p) ((p)->PlayPowerUpSound())
extern INDEX hud_bShowMatchInfo;   // defined in TSE Player.es
#define HUD_GAME_SHOW_MATCH_INFO hud_bShowMatchInfo

static inline void HUD_GameFillAmmo(CPlayerWeapons *pw, struct AmmoInfo *aai) {
  aai[4].ai_iAmmoAmmount    = pw->m_iNapalm;
  aai[4].ai_iMaxAmmoAmmount = pw->m_iMaxNapalm;
  aai[7].ai_iAmmoAmmount    = pw->m_iSniperBullets;
  aai[7].ai_iMaxAmmoAmmount = pw->m_iMaxSniperBullets;
}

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

// TSE-only weapon table entries. Expanded inside HUD_InitWeaponTable(), after
// the common entries, so both games share the rest.
#define HUD_GAME_EXTRA_WEAPONS \
  _awiWeapons[WEAPON_CHAINSAW] = { WEAPON_CHAINSAW, &_toWChainsaw, NULL, FALSE }; \
  _awiWeapons[WEAPON_FLAMER]   = { WEAPON_FLAMER, &_toWFlamer, &_aaiAmmo[4], FALSE }; \
  _awiWeapons[WEAPON_SNIPER]   = { WEAPON_SNIPER, &_toWSniper, &_aaiAmmo[7], FALSE };

#define HUD_GAME_EXTRA_AMMO \
  _aaiAmmo[4].ai_pwiWeapon1 = &_awiWeapons[WEAPON_FLAMER]; \
  _aaiAmmo[7].ai_pwiWeapon1 = &_awiWeapons[WEAPON_SNIPER];

// Defined by the generated PlayerWeapons.cpp; TSE's chain order.
extern const INDEX aiWeaponsRemap[19];

#endif
