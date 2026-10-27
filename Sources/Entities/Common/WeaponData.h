#ifndef SE_INCL_WEAPONDATA_H
#define SE_INCL_WEAPONDATA_H
#ifdef PRAGMA_ONCE
  #pragma once
#endif

#include <vector>

// Weapons that weapons.lua describes in full (their `model`, `anims`, `third_person`, `body`
// and `fire` steps): the per-weapon code the stock weapons have in C++, done from the
// data. Assets are named by path and load from the installed game. Each function
// returns FALSE (or -1) when the weapon isn't described that way, so the caller keeps
// its C++ case.

class CPlayerWeapons;
class CModelObject;

// the view model (`model`), and its idle animation
bool WeaponData_SetModel(CPlayerWeapons *pw);
// the second view model (model.second): 0 none, 1 drawn as is, 2 mirrored; -1 if not data
int WeaponData_Second(CPlayerWeapons *pw);
// model.second.follow: it plays the first's idle, bring-up and put-down animations too
bool WeaponData_SecondFollows(CPlayerWeapons *pw);
// its muzzle flare (model.second.flare); false if it has none
bool WeaponData_SecondFlare(CPlayerWeapons *pw, bool bShow);
bool WeaponData_IdleAnim(CPlayerWeapons *pw);
// a random `anims.boring` animation; its length, or -1
float WeaponData_Boring(CPlayerWeapons *pw);
// `anims.<strWhich>` (bring_up, put_down) of the view model, or -1
int WeaponData_Anim(CPlayerWeapons *pw, const char *strWhich);
// show or hide the muzzle flare (`flare`)
bool WeaponData_Flare(CPlayerWeapons *pw, bool bShow);
// the shot: `fire_steps`; RunStep does one and returns the seconds to wait after it
int WeaponData_StepCount(CPlayerWeapons *pw);
float WeaponData_RunStep(CPlayerWeapons *pw, int iStep);
// start_steps / stop_steps: run when a burst starts and when it ends (FireDataStart,
// FireDataStop); like fire_steps, RunListStep returns the wait after a step
bool WeaponData_HasList(CPlayerWeapons *pw, const char *strList);
int WeaponData_ListCount(CPlayerWeapons *pw, const char *strList);
float WeaponData_RunListStep(CPlayerWeapons *pw, const char *strList, int iStep);
// bring_up_steps / put_down_steps / ready_steps (once the weapon is up): run at once
void WeaponData_RunInstant(CPlayerWeapons *pw, const char *strList);
// iUpgrade is iWeapon's upgrade (the double colt the colt's)
bool WeaponData_Upgrades(int iWeapon, int iUpgrade);
// spin_part: the barrels a spinning weapon turns (m_aMiniGun); SpinReset takes their angle
bool WeaponData_SpinBarrels(CPlayerWeapons *pw);
void WeaponData_SpinReset(CPlayerWeapons *pw);
// single_shot: one shot per press (FireDataSingle), the iron cannon's way
bool WeaponData_SingleShot(CPlayerWeapons *pw);
// change_after_stop: running dry changes weapon after the stop_steps, not after the shot
bool WeaponData_ChangeAfterStop(CPlayerWeapons *pw);
// show again every attachment a `show` step may have hidden (a shot cut short)
void WeaponData_ShowAll(CPlayerWeapons *pw);
// the firing source's offset (x, y) for the barrel firing next (`barrels`), else left as is
void WeaponData_BarrelOffset(CPlayerWeapons *pw, FLOAT &fDX, FLOAT &fDY);
// a charged weapon's view-model offset while drawn (`draw`: part, push, shake)
bool WeaponData_DrawOffset(CPlayerWeapons *pw, FLOAT3D &vPos);

// the third-person model (`third_person`), attached to the player's torso model
bool WeaponData_SetItem(int iWeapon, CModelObject *pmoTorso);
bool WeaponData_RemoveItem(int iWeapon, CModelObject *pmoTorso);
// turn the third-person model's spin_part (the minigun's barrels on the body)
void WeaponData_SpinItem(int iWeapon, CModelObject *pmoTorso, FLOAT aAngle);
bool WeaponData_HasSecondItem(int iWeapon);
// bSecond: the second item's (third_person.second); false if there is none
bool WeaponData_ItemFlare(int iWeapon, CModelObject *pmoTorso, bool bShow, bool bSecond = false);
// the player's body animation for a weapon's stance (`body`) in a state: the body model's
// <STANCE>_<strState> (<STANCE>_SWIM_<strState> swimming); -1 if none
int WeaponData_StanceAnim(int iWeapon, CModelObject *pmoBody, const char *strState, bool bSwim);
// an animation's swim variant (KNIFE_ATTACK -> KNIFE_SWIM_ATTACK), or itself
int WeaponData_SwimAnim(CModelObject *pmoBody, int iAnim);

// cut_shake.scale: how much the view shakes while the weapon cuts (0 if it doesn't)
float WeaponData_CutShakeScale(int iWeapon);
// zoom: the scope's fovs, widest (unzoomed) first; ZoomDiscrete steps fFOV one level in
// (iDirection > 0) or out, false if there was none to step to
bool WeaponData_HasZoom(int iWeapon);
bool WeaponData_ZoomDiscrete(int iWeapon, FLOAT &fFOV, int iDirection);
// the firing source (fx, fy) of the weapon flames come from; false if none shoots flames
bool WeaponData_FlameSource(int iWeapon, FLOAT &fX, FLOAT &fY);

// precache the assets of the available data-described weapons (bit id-1 of
// ulAvailable): every model, texture and sound path their data names
// and, through pPrecacheProjectile, the projectile classes their steps launch
// (iType WD_CANNONBALL: the cannonball class)
#define WD_CANNONBALL 1000
void WeaponData_Precache(unsigned int ulAvailable, void (*pPrecacheProjectile)(int iType));
// drops what it precached, for weapons.lua loaded again
void WeaponData_ForgetPrecache(void);

// an animation of a model by name (case-insensitive), -1 if it has none
int Model_AnimByName(CModelObject &mo, const char *strName);

#endif
