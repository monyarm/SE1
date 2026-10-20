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

static inline void HUD_GameFillAmmo(CPlayerWeapons *pw, struct AmmoInfo *aai) {
  // TFE has neither napalm nor sniper bullets; the weapons that use them are
  // absent, and the preset does not show those slots.
  aai[4].ai_iAmmoAmmount = 0;
  aai[4].ai_iMaxAmmoAmmount = 0;
  aai[7].ai_iAmmoAmmount = 0;
  aai[7].ai_iMaxAmmoAmmount = 0;
}

static inline INDEX HUD_GamePlayerBombCount(const CPlayer *p) { return 0; }
static inline TIME HUD_GamePlayerBombFired(const CPlayer *p) { return -10.0f; }
static inline const TIME *HUD_GamePlayerPowerupTimes(const CPlayer *p) { return NULL; }
static inline const TIME *HUD_GamePlayerPowerupMaxTimes(const CPlayer *p) { return NULL; }

static inline void HUD_GamePreviewSample(CPlayer *p, TIME tmNow) {}

// Weapons TFE never had: nothing to add to the shared table.
#define HUD_GAME_EXTRA_WEAPONS
#define HUD_GAME_EXTRA_AMMO

// Display order for the weapon-change row. TFE's enum leaves holes (chainsaw,
// flamer, sniper, pipebomb, ghostbuster, nuke); indexing order is numeric.
static const INDEX aiWeaponsRemap[19] = {
  0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18
};

#endif
