#include "Entities/StdH/StdH.h"
#include <Engine/Script/Se1Lua.h>
#include <sol/sol.hpp>
#include <algorithm>
#include <Engine/Entities/Precaching.h>
#include <Engine/Templates/Stock_CModelData.h>
#include <Engine/Templates/Stock_CTextureData.h>
#include <Engine/Templates/Stock_CSoundData.h>
#include <Entities/Player.h>
#include <Entities/PlayerWeapons.h>
#include <Entities/PlayerAnimator.h>
#include <Entities/Projectile.h>
#include <Entities/CannonBall.h>
#include "Entities/Common/Ammo.h"
#include "Entities/Common/Weapons.h"
#include "Entities/Common/WeaponData.h"
#include "Entities/Common/HudGameData.h"

extern INDEX hud_bShowWeapon;

#define WD_FLARE_ADD 2   // PlayerWeapons.es FLARE_ADD

int Model_AnimByName(CModelObject &mo, const char *strName)
{
  for (INDEX i = 0; i < mo.GetAnimsCt(); i++) {
    CAnimInfo ai;
    mo.GetAnimInfo(i, ai);
    if (stricmp(ai.ai_AnimName, strName) == 0) return i;
  }
  return -1;
}

static bool Table(CPlayerWeapons *pw, const char *strField, sol::table &t)
{
  sol::table w;
  if (!Weapon_Table(pw->m_iCurrentWeapon, w)) return false;
  sol::optional<sol::table> o = w[strField];
  if (!o) return false;
  t = *o;
  return true;
}

// a string, or { coop = ..., dm = ... } where the game modes differ
static std::string ModeString(const sol::object &o)
{
  if (o.is<std::string>()) return o.as<std::string>();
  if (o.is<sol::table>()) {
    sol::table t = o.as<sol::table>();
    sol::optional<std::string> s = t[GetSP()->sp_bCooperative ? "coop" : "dm"];
    if (s) return *s;
  }
  return "";
}

static bool ItemTable(int iWeapon, sol::table &item);
int WeaponData_ListCount(CPlayerWeapons *pw, const char *strList);

static int AnimOrFail(CModelObject &mo, const std::string &strName)
{
  const int iAnim = Model_AnimByName(mo, strName.c_str());
  if (iAnim < 0) FatalError("weapons.lua: the model has no animation %s", strName.c_str());
  return iAnim;
}

static void SetTexture(CTextureObject &to, const sol::table &t, const char *strField)
{
  sol::optional<std::string> s = t[strField];
  if (s) to.SetData_t(CTFileName(CTString(s->c_str())));
  else to.SetData(NULL);
}

// a model and its textures from a part table { model, texture, reflection, specular, bump }
static void SetPart(CModelObject &mo, const sol::table &t)
{
  sol::optional<std::string> model = t["model"];
  if (!model) FatalError("weapons.lua: a model part needs `model`");
  mo.SetData_t(CTFileName(CTString(model->c_str())));
  SetTexture(mo.mo_toTexture, t, "texture");
  SetTexture(mo.mo_toReflection, t, "reflection");
  SetTexture(mo.mo_toSpecular, t, "specular");
  SetTexture(mo.mo_toBump, t, "bump");
}

// a part's `attachments`, in order: { at = n, model ..., attachments = { ... } }
static void Attach(CModelObject &mo, const sol::table &t)
{
  sol::optional<sol::table> parts = t["attachments"];
  if (!parts) return;
  for (size_t i = 1; i <= parts->size(); i++) {
    sol::table part = (*parts)[i];
    sol::optional<int> at = part["at"];
    if (!at) FatalError("weapons.lua: an attachment needs `at`");
    CModelObject &moPart = mo.AddAttachmentModel(*at)->amo_moModelObject;
    SetPart(moPart, part);
    Attach(moPart, part);
  }
}

// the attachment a path { a, b, ... } leads to under mo, or NULL
static CAttachmentModelObject *AttachmentAt(CModelObject *pmo, const sol::table &path)
{
  CAttachmentModelObject *pamo = NULL;
  for (size_t i = 1; i <= path.size() && pmo != NULL; i++) {
    pamo = pmo->GetAttachmentModel(path[i].get<int>());
    pmo = pamo != NULL ? &pamo->amo_moModelObject : NULL;
  }
  return pamo;
}

bool WeaponData_SetModel(CPlayerWeapons *pw)
{
  sol::table model;
  if (!Table(pw, "model", model)) return false;
  try {
    SetPart(pw->m_moWeapon, model);
    Attach(pw->m_moWeapon, model);
    sol::optional<sol::table> second = model["second"];
    if (second) {
      SetPart(pw->m_moWeaponSecond, *second);
      Attach(pw->m_moWeaponSecond, *second);
      sol::optional<bool> mirror = (*second)["mirror"];
      pw->m_moWeaponSecond.StretchModel(FLOAT3D(mirror && *mirror ? -1.0f : 1.0f, 1.0f, 1.0f));
      if ((*second)["setup"].valid()) {
        pw->m_moWeaponSecond.PlayAnim(AnimOrFail(pw->m_moWeaponSecond, (*second)["setup"].get<std::string>()), 0);
      }
    }
  } catch (const char *strError) {
    FatalError("weapons.lua: %s", strError);
  }
  // the animation the stock code started with the model, if any
  sol::table anims;
  if (Table(pw, "anims", anims) && anims["setup"].valid()) {
    pw->m_moWeapon.PlayAnim(AnimOrFail(pw->m_moWeapon, ModeString(anims["setup"])), 0);
  }
  return true;
}

static bool SecondTable(CPlayerWeapons *pw, sol::table &second)
{
  sol::table model;
  if (!Table(pw, "model", model)) return false;
  sol::optional<sol::table> o = model["second"];
  if (!o) return false;
  second = *o;
  return true;
}

bool WeaponData_SecondFollows(CPlayerWeapons *pw)
{
  sol::table second;
  return SecondTable(pw, second) && second["follow"].get_or(false);
}

bool WeaponData_SecondFlare(CPlayerWeapons *pw, bool bShow)
{
  sol::table second;
  if (!SecondTable(pw, second)) return false;
  sol::optional<sol::table> flare = second["flare"];
  if (!flare) return false;
  sol::optional<sol::table> path = (*flare)["path"];
  CAttachmentModelObject *pamo = path ? AttachmentAt(&pw->m_moWeaponSecond, *path) : NULL;
  if (pamo == NULL) return true;
  if (bShow) {
    const float fSize = (*flare)["size"].get_or(1.0);
    pamo->amo_plRelative.pl_OrientationAngle(3) = (rand()*360.0f)/(float)(RAND_MAX);
    pamo->amo_moModelObject.StretchModel(FLOAT3D(fSize, fSize, fSize));
  } else {
    pamo->amo_moModelObject.StretchModel(FLOAT3D(0, 0, 0));
  }
  return true;
}

int WeaponData_Second(CPlayerWeapons *pw)
{
  sol::table model;
  if (!Table(pw, "model", model)) return -1;
  sol::optional<sol::table> second = model["second"];
  if (!second) return 0;
  return (*second)["mirror"].get_or(false) ? 2 : 1;
}

bool WeaponData_IdleAnim(CPlayerWeapons *pw)
{
  sol::table anims;
  if (!Table(pw, "anims", anims)) return false;
  // a second model that follows the first idles with it
  if (WeaponData_SecondFollows(pw)) {
    pw->m_moWeaponSecond.PlayAnim(AnimOrFail(pw->m_moWeaponSecond, ModeString(anims["idle"])), AOF_LOOPING|AOF_NORESTART|AOF_SMOOTHCHANGE);
  }
  pw->m_moWeapon.PlayAnim(AnimOrFail(pw->m_moWeapon, ModeString(anims["idle"])), AOF_LOOPING|AOF_NORESTART|AOF_SMOOTHCHANGE);
  return true;
}

float WeaponData_Boring(CPlayerWeapons *pw)
{
  sol::table anims;
  if (!Table(pw, "anims", anims)) return -1.0f;
  sol::optional<sol::table> boring = anims["boring"];
  if (!boring || boring->size() == 0) return 0.0f;
  // a random one only when there is a choice (the stock code took no random number otherwise)
  const size_t iPick = boring->size() > 1 ? pw->IRnd() % boring->size() : 0;
  // boring_either: one of the two models, at random
  CModelObject &mo = anims["boring_either"].get_or(false) && !(pw->IRnd()&1) ? pw->m_moWeaponSecond : pw->m_moWeapon;
  const int iAnim = AnimOrFail(mo, (*boring)[1 + iPick].get<std::string>());
  mo.PlayAnim(iAnim, AOF_SMOOTHCHANGE);
  return mo.GetAnimLength(iAnim);
}

int WeaponData_Anim(CPlayerWeapons *pw, const char *strWhich)
{
  sol::table anims;
  if (!Table(pw, "anims", anims)) return -1;
  return AnimOrFail(pw->m_moWeapon, ModeString(anims[strWhich]));
}

bool WeaponData_Flare(CPlayerWeapons *pw, bool bShow)
{
  sol::table flare;
  if (!Table(pw, "flare", flare)) return false;
  sol::optional<sol::table> path = flare["path"];
  CAttachmentModelObject *pamo = path ? AttachmentAt(&pw->m_moWeapon, *path) : NULL;
  if (pamo == NULL) return true;
  if (bShow) {
    const float fSize = flare["size"].get_or(1.0);
    pamo->amo_plRelative.pl_OrientationAngle(3) = (rand()*360.0f)/(float)(RAND_MAX);
    pamo->amo_moModelObject.StretchModel(FLOAT3D(fSize, fSize, fSize));
  } else {
    pamo->amo_moModelObject.StretchModel(FLOAT3D(0, 0, 0));
  }
  return true;
}

int WeaponData_StepCount(CPlayerWeapons *pw)
{
  sol::table steps;
  return Table(pw, "fire_steps", steps) ? (int)steps.size() : 0;
}

static FLOAT3D Vec3(const sol::table &t, const char *strField)
{
  sol::optional<sol::table> v = t[strField];
  if (!v) return FLOAT3D(0, 0, 0);
  return FLOAT3D((FLOAT)(*v)[1].get<double>(), (FLOAT)(*v)[2].get<double>(), (FLOAT)(*v)[3].get<double>());
}

// a fire-table number, or a plain number
static FLOAT Number(CPlayerWeapons *pw, const sol::object &o)
{
  if (o.is<std::string>()) return pw->FireNumber(pw->m_iCurrentWeapon, o.as<std::string>().c_str());
  return o.is<double>() ? (FLOAT)o.as<double>() : 0.0f;
}

// an empty shell, smoke puff or bubble the HUD draws: { eject = type, pos, speed,
// jitter (times a random 0..1 added per axis), up = "player" | "weapon", when }
static void Eject(CPlayerWeapons *pw, const sol::table &step)
{
  static const struct { const char *str; EmptyShellType est; } aTypes[] = {
    { "bullet", ESL_BULLET }, { "shotgun", ESL_SHOTGUN }, { "bubble", ESL_BUBBLE },
    { "bullet_smoke", ESL_BULLET_SMOKE }, { "shotgun_smoke", ESL_SHOTGUN_SMOKE }, { "colt_smoke", ESL_COLT_SMOKE },
  };
  const std::string strType = step["eject"].get<std::string>();
  EmptyShellType est = ESL_BULLET;
  bool bFound = false;
  for (size_t i = 0; i < sizeof(aTypes)/sizeof(aTypes[0]); i++) {
    if (strType == aTypes[i].str) { est = aTypes[i].est; bFound = true; }
  }
  if (!bFound) FatalError("weapons.lua: unknown eject type %s", strType.c_str());

  CPlayer &pl = *pw->GetPlayer();

  // pos_third: where it comes from when the view is a third-person or other camera
  CPlacement3D plShell;
  if (step["pos_third"].valid() && (pl.m_penCamera != NULL || pl.m_pen3rdPersonView != NULL)) {
    pw->CalcWeaponPosition3rdPersonView(Vec3(step, "pos_third"), plShell, FALSE);
  } else {
    pw->CalcWeaponPosition(Vec3(step, "pos"), plShell, FALSE);
  }
  FLOATmatrix3D m;
  MakeRotationMatrixFast(m, plShell.pl_OrientationAngle);
  if (!hud_bShowWeapon) return;

  ShellLaunchData &sld = pl.m_asldData[pl.m_iFirstEmptySLD];
  sld.sld_vPos = plShell.pl_PositionVector;
  const FLOAT3D vSpeed = Vec3(step, "speed");
  sol::optional<sol::table> jitter = step["jitter"];
  FLOAT3D vSpeedRelative = vSpeed;
  if (jitter) {
    const FLOAT3D vJitter = Vec3(step, "jitter");
    // one expression, so the three random numbers come in the order the stock code took them
    vSpeedRelative = FLOAT3D(pw->FRnd()*vJitter(1)+vSpeed(1), pw->FRnd()*vJitter(2)+vSpeed(2), pw->FRnd()*vJitter(3)+vSpeed(3));
  }
  sld.sld_vSpeed = vSpeedRelative*m;
  const std::string strUp = step["up"].get_or(std::string("weapon"));
  const FLOATmatrix3D &mUp = strUp == "player" ? pl.GetRotationMatrix() : m;
  sld.sld_vUp = FLOAT3D(mUp(1,2), mUp(2,2), mUp(3,2));
  sld.sld_tmLaunch = _pTimer->CurrentTick();
  sld.sld_estType = est;
  pl.m_iFirstEmptySLD = (pl.m_iFirstEmptySLD+1) % MAX_FLYING_SHELLS;
}

// a `projectile` step's type: a number, or the name the projectile class's type enum
// gives it (ProjectileType: "Rocket", "Grenade", "Flame", "Laser", ...); -1 if unknown
static int ProjectileType(const sol::table &step)
{
  sol::object o = step["projectile"];
  if (o.get_type() == sol::type::number) return o.as<int>();
  if (o.get_type() != sol::type::string) return -1;
  const std::string str = o.as<std::string>();
  CEntityPropertyEnumType &epet = step["class"].get_or(std::string()) == "cannonball" ? CannonBallType_enum : ProjectileType_enum;
  for (INDEX i = 0; i < epet.epet_ctValues; i++) {
    if (stricmp(epet.epet_aepevValues[i].epev_strName, str.c_str()) == 0) return epet.epet_aepevValues[i].epev_iValue;
  }
  return -1;
}

// smoke from the barrel after a burst: one puff per `per` shots since count_shots
// (at most `max` shots), each a tick later and bigger the longer the burst (size + shots/grow)
static void Smoke(CPlayerWeapons *pw, const sol::table &step)
{
  CPlayer &pl = *pw->GetPlayer();
  const WeaponDef *pwd = Weapon_ById(pw->m_iCurrentWeapon);
  if (pl.m_pstState == PST_DIVE || !hud_bShowWeapon || pwd == NULL || pwd->ammo < 0) return;
  const INDEX ctFired = ClampUp(pw->m_iBulletsOnFireStart - *pw->AmmoCount(pwd->ammo), (INDEX)step["max"].get_or(100));
  const double fPer = step["per"].get_or(1.0);
  // whole: one puff per whole `per` shots (else per started `per`)
  const bool bWhole = step["whole"].get_or(false);
  const bool bThird = step["pos_third"].valid() && (pl.m_penCamera != NULL || pl.m_pen3rdPersonView != NULL);
  const FLOAT3D vJitter = Vec3(step, "jitter");
  const bool bJitter = step["jitter"].valid();
  const FLOAT fSize = (FLOAT)step["size"].get_or(1.0), fGrow = (FLOAT)step["grow"].get_or(1.0);
  const FLOAT3D vPos = Vec3(step, "pos"), vSpeed = Vec3(step, "speed");
  const INDEX ctPuffs = bWhole ? INDEX(ctFired/(INDEX)fPer) : 0;
  for (INDEX iSmoke = 0; bWhole ? iSmoke < ctPuffs : iSmoke < ctFired/fPer; iSmoke++) {
    ShellLaunchData &sld = pl.m_asldData[pl.m_iFirstEmptySLD];
    CPlacement3D plPipe;
    if (bThird) {
      pw->CalcWeaponPosition3rdPersonView(Vec3(step, "pos_third"), plPipe, FALSE);
    } else {
      pw->CalcWeaponPosition(vPos, plPipe, FALSE);
    }
    FLOATmatrix3D m;
    MakeRotationMatrixFast(m, plPipe.pl_OrientationAngle);
    sld.sld_vPos = plPipe.pl_PositionVector + pl.en_vCurrentTranslationAbsolute*iSmoke*_pTimer->TickQuantum;
    sld.sld_vUp = FLOAT3D(m(1,2), m(2,2), m(3,2));
    sld.sld_tmLaunch = _pTimer->CurrentTick() + iSmoke*_pTimer->TickQuantum;
    sld.sld_estType = ESL_BULLET_SMOKE;
    sld.sld_fSize = fSize + ctFired/fGrow;
    // jitter: times a random 0..1 added per axis (the minigun's puffs drift up)
    FLOAT3D vSpeedRelative = vSpeed;
    if (bJitter) vSpeedRelative = FLOAT3D(vSpeed(1) + (vJitter(1) != 0 ? pw->FRnd()*vJitter(1) : 0), vSpeed(2) + (vJitter(2) != 0 ? pw->FRnd()*vJitter(2) : 0), vSpeed(3) + (vJitter(3) != 0 ? pw->FRnd()*vJitter(3) : 0));
    sld.sld_vSpeed = vSpeedRelative*m + pl.en_vCurrentTranslationAbsolute;
    pl.m_iFirstEmptySLD = (pl.m_iFirstEmptySLD+1) % MAX_FLYING_SHELLS;
  }
}

// { falloff, hotspot, volume, pitch }, or { coop = {...}, dm = {...} }; fVolume is added
// to the volume
static void SetParams(CSoundObject &so, const sol::table &t, FLOAT fVolume = 0.0f)
{
  sol::optional<sol::table> mode = t[GetSP()->sp_bCooperative ? "coop" : "dm"];
  const sol::table &p = mode ? *mode : t;
  so.Set3DParameters((FLOAT)p[1].get<double>(), (FLOAT)p[2].get<double>(), (FLOAT)p[3].get<double>() + fVolume, (FLOAT)p[4].get<double>());
}

// the ticks since a charge step began (a charged shot's power)
static INDEX ChargePower(CPlayerWeapons *pw)
{
  return INDEX((_pTimer->CurrentTick() - pw->m_aMiniGun)/_pTimer->TickQuantum);
}

static CSoundObject &Channel(CPlayer &pl, const std::string &str);

// a step's `channel`: a name, or { odd = ..., even = ... } by the weapon's ammo count
static CSoundObject &StepChannel(CPlayerWeapons *pw, const sol::table &step)
{
  CPlayer &pl = *pw->GetPlayer();
  sol::optional<sol::table> parity = step["channel"];
  if (parity) {
    const WeaponDef *pwd = Weapon_ById(pw->m_iCurrentWeapon);
    const bool bOdd = pwd != NULL && pwd->ammo >= 0 && (*pw->AmmoCount(pwd->ammo) & 1);
    return Channel(pl, (*parity)[bOdd ? "odd" : "even"].get<std::string>());
  }
  return Channel(pl, step["channel"].get_or(std::string("weapon0")));
}

static CSoundObject &Channel(CPlayer &pl, const std::string &str)
{
  // "free": the first weapon channel not playing (of 0 and 1)
  if (str == "free") return pl.m_soWeapon0.IsPlaying() ? pl.m_soWeapon1 : pl.m_soWeapon0;
  // the weapon's engine (TSE's chainsaw)
  if (str == "ambient") {
    CSoundObject *pso = WD_GameAmbient(pl);
    if (pso == NULL) FatalError("weapons.lua: this game has no ambient weapon channel");
    return *pso;
  }
  if (str == "weapon1") return pl.m_soWeapon1;
  if (str == "weapon2") return pl.m_soWeapon2;
  if (str == "weapon3") return pl.m_soWeapon3;
  return pl.m_soWeapon0;
}

static float RunListStep(CPlayerWeapons *pw, const char *strList, int iStep)
{
  sol::table steps;
  if (!Table(pw, strList, steps) || iStep < 0 || iStep >= (int)steps.size()) return -1.0f;
  const bool bShot = strcmp(strList, "fire_steps") == 0;
  sol::table step = steps[iStep + 1];
  CPlayer &pl = *pw->GetPlayer();
  const WeaponDef *pwd = Weapon_ById(pw->m_iCurrentWeapon);
  // a looping step sets m_iFireRepeat to stay; anything else moves on
  const INDEX iRepeat = pw->m_iFireRepeat;
  pw->m_iFireRepeat = 0;
  const FLOAT tmNow = _pTimer->CurrentTick();
  const FLOAT tmTick = _pTimer->TickQuantum;

  // the first step checks there is ammo for the shot
  if (bShot && iStep == 0 && iRepeat == 0 && pwd != NULL && pwd->ammo >= 0 && *pw->AmmoCount(pwd->ammo) < pwd->min_ammo) {
    pw->m_bFireWeapon = pw->m_bHasAmmo = FALSE;
    return -1.0f;
  }

  // when: the step only runs diving / dry (not diving) / zoomed / unzoomed (the sniper scope)
  // clip_empty / clip_full (the colt's clip)
  sol::optional<std::string> when = step["when"];
  if (when && iRepeat == 0) {
    const bool bDiving = pl.m_pstState == PST_DIVE, bZoomed = HUD_GAME_WEAPON_SNIPING(pw) != FALSE;
    const bool bEmpty = pw->m_iColtBullets == 0, bFull = pwd != NULL && pw->m_iColtBullets >= pwd->clip;
    if ((*when == "diving" && !bDiving) || (*when == "dry" && bDiving) || (*when == "zoomed" && !bZoomed) || (*when == "unzoomed" && bZoomed)
     || (*when == "clip_empty" && !bEmpty) || (*when == "clip_full" && !bFull)) return 0.0f;
  }

  // if_ammo: the step only runs while there is ammo for another shot
  if (step["if_ammo"].get_or(false) && !pw->HasAmmo((WeaponType)pw->m_iCurrentWeapon)) return 0.0f;

  // loop / no_restart: the animation's flags (anim, body_anim, light) or a looping sound
  const ULONG ulAnimFlags = (step["loop"].get_or(false) ? AOF_LOOPING : 0) | (step["no_restart"].get_or(false) ? AOF_NORESTART : 0);

  if (step["body_anim"].valid()) {
    // false: back from the firing animation
    if (step["body_anim"].get_type() == sol::type::boolean) {
      pw->GetAnimator()->FireAnimationOff();
    } else {
      const int iAnim = Model_AnimByName(*pw->GetAnimator()->GetBody(), step["body_anim"].get<std::string>().c_str());
      if (iAnim >= 0) pw->GetAnimator()->FireAnimation(iAnim, ulAnimFlags);
    }
  } else if (step["bullets"].valid()) {
    // a hitscan shot, shaped by the fire numbers the weapon has: range, damage, size
    // (default 0.1); pattern (pellets, stretch, jitter: a fixed spread); jitter alone (a
    // random spread); imprecision (a scope: zoomed, from the view's centre with the
    // zoomed_* numbers)
    const FLOAT fX = pwd->view[8], fY = pwd->view[9];
    const bool bScope = pwd->fire.count("imprecision") > 0;
    if (bScope) {
      const bool bZoomed = HUD_GAME_WEAPON_SNIPING(pw) != FALSE;
      if (!WD_GameSniperShot(pw, bZoomed ? 0.0f : fX, bZoomed ? 0.0f : fY,
          pw->FireNumber(pwd->id, bZoomed ? "zoomed_range" : "range"), pw->FireNumber(pwd->id, bZoomed ? "zoomed_damage" : "damage"),
          pw->FireNumber(pwd->id, bZoomed ? "zoomed_imprecision" : "imprecision"))) {
        FatalError("weapons.lua: this game has no scoped bullets");
      }
    } else {
      const bool bPattern = !pwd->pattern.empty();
      pw->FireDataBullets(fX, fY, pw->FireNumber(pwd->id, "range"), pw->FireNumber(pwd->id, "damage"),
        pwd->fire.count("size") ? pw->FireNumber(pwd->id, "size") : 0.1f,
        bPattern ? (INDEX)pw->FireNumber(pwd->id, "pellets") : 0, bPattern ? Weapon_FirePattern(pwd->id) : NULL,
        bPattern ? pw->FireNumber(pwd->id, "stretch") : 0.0f,
        pwd->fire.count("jitter") > 0, pwd->fire.count("jitter") ? pw->FireNumber(pwd->id, "jitter") : 0.0f);
    }
  } else if (step["range_sound"].valid()) {
    pw->SpawnRangeSound(Number(pw, step["range_sound"]));
  } else if (step["ifeel"].valid()) {
    if (_pNetwork->IsPlayerLocal(pw->m_penPlayer)) IFeel_PlayEffect(step["ifeel"].get<std::string>().c_str());
  } else if (step["ifeel_stop"].valid()) {
    if (_pNetwork->IsPlayerLocal(pw->m_penPlayer)) IFeel_StopEffect(step["ifeel_stop"].get<std::string>().c_str());
  } else if (step["flame_times"].valid()) {
    // the flamer's stream starts / stops now (its particles read these)
    WD_GameFlameTimes(pw, step["flame_times"].get<std::string>() == "start");
  } else if (step["flame_unlink"].valid()) {
    // the last flame leads to nothing
    WD_GameFlameUnlink(pw);
  } else if (step["ammo"].valid()) {
    if (pwd->ammo >= 0 && !GetSP()->sp_bInfiniteAmmo) *pw->AmmoCount(pwd->ammo) -= (INDEX)Number(pw, step["ammo"]);
  } else if (step["flare"].valid()) {
    pw->SetFlare(0, WD_FLARE_ADD);
  } else if (step["light"].valid()) {
    pw->PlayLightAnim((INDEX)step["light"].get<int>(), ulAnimFlags);
  } else if (step["recoil"].valid()) {
    pw->DoRecoil();
  } else if (step["anim"].valid()) {
    // model = "second": the second view model
    CModelObject &mo = step["model"].get_or(std::string("")) == "second" ? pw->m_moWeaponSecond : pw->m_moWeapon;
    mo.PlayAnim(AnimOrFail(mo, ModeString(step["anim"])), ulAnimFlags);
  } else if (step["sound"].valid()) {
    try {
      CSoundObject &so = StepChannel(pw, step);
      // params: the channel's 3D falloff, hotspot, volume and pitch before it plays
      // power_volume: louder by this much per tick of charge
      if (step["params"].valid()) SetParams(so, step["params"], step["power_volume"].valid() ? ChargePower(pw)*(FLOAT)step["power_volume"].get<double>() : 0.0f);
      // offset_spin / offset_spin_down: start into the sound by the spin's progress
      FLOAT fOffset = -1.0f;
      if (step["offset_spin"].valid() || step["offset_spin_down"].valid()) {
        const FLOAT fSpin = pw->m_aMiniGunSpeed/pw->FireNumber(pw->m_iCurrentWeapon, "full_speed");
        fOffset = step["offset_spin"].valid() ? fSpin*(FLOAT)step["offset_spin"].get<double>() : (1-fSpin)*(FLOAT)step["offset_spin_down"].get<double>();
      }
      pw->PlaySound(so,
        CTFileName(CTString(step["sound"].get<std::string>().c_str())), SOF_3D|SOF_VOLUMETRIC|(step["loop"].get_or(false) ? SOF_LOOP : 0)|(step["smooth"].get_or(false) ? SOF_SMOOTHCHANGE : 0));
      if (fOffset >= 0.0f) so.SetOffset(fOffset);
    } catch (const char *strError) {
      FatalError("weapons.lua: %s", strError);
    }
  } else if (step["params"].valid()) {
    // a channel's 3D parameters alone (volume 0 mutes a looping sound)
    SetParams(StepChannel(pw, step), step["params"]);
  } else if (step["count_shots"].valid()) {
    // remember the ammo, so smoke can tell how many shots a burst took
    if (pwd->ammo >= 0) pw->m_iBulletsOnFireStart = *pw->AmmoCount(pwd->ammo);
  } else if (step["smoke"].valid()) {
    Smoke(pw, step);
  } else if (step["eject"].valid()) {
    Eject(pw, step);
  } else if (step["projectile"].valid()) {
    // from the firing source, moved by offset (and the barrel firing's offset);
    // speed, power and size are fire numbers, power_* per tick of a charge step
    const int iType = ProjectileType(step);
    if (iType < 0) FatalError("weapons.lua: weapon %d: unknown projectile", pw->m_iCurrentWeapon);
    FLOAT3D vOffset = Vec3(step, "offset");
    if (step["from_barrel"].get_or(false)) WeaponData_BarrelOffset(pw, vOffset(1), vOffset(2));
    if (step["class"].get_or(std::string()) == "cannonball") {
      pw->LaunchCannonBall(iType, vOffset, Number(pw, step["power"]) + ChargePower(pw)*Number(pw, step["power_step"]),
        step["size"].valid() ? Number(pw, step["size"]) : 1.0f);
    } else {
      // speed unset leaves the projectile's own
      const BOOL bSpeed = step["speed"].valid();
      CEntity *pen = pw->LaunchProjectile(iType, vOffset, bSpeed,
        bSpeed ? Number(pw, step["speed"]) + ChargePower(pw)*Number(pw, step["power_speed"]) : 0.0f);
      // chain: each one links to the next (the flamer's stream)
      if (step["chain"].get_or(false) && !WD_GameChainProjectile(pw, pen)) FatalError("weapons.lua: this game can't chain projectiles");
    }
  } else if (step["clip_shot"].valid()) {
    pw->m_iColtBullets--;
  } else if (step["refill"].valid()) {
    pw->m_iColtBullets = pwd->clip;
  } else if (step["mirror"].valid()) {
    // the shots that follow come from the mirrored (second) model
    pw->m_bMirrorFire = step["mirror"].get<bool>();
  } else if (step["second_flare"].valid()) {
    pw->m_iSecondFlare = WD_FLARE_ADD;
    pw->GetAnimator()->m_iSecondFlare = WD_FLARE_ADD;
  } else if (step["random_anim"].valid()) {
    // one of the animations at random, remembered (m_iAnim) for anim_last and wait_last
    sol::table anims = step["random_anim"];
    CModelObject &mo = step["model"].get_or(std::string("")) == "second" ? pw->m_moWeaponSecond : pw->m_moWeapon;
    pw->m_iAnim = AnimOrFail(mo, anims[1 + pw->IRnd() % anims.size()].get<std::string>());
    mo.PlayAnim(pw->m_iAnim, 0);
  } else if (step["anim_last"].valid()) {
    CModelObject &mo = step["model"].get_or(std::string("")) == "second" ? pw->m_moWeaponSecond : pw->m_moWeapon;
    mo.PlayAnim(pw->m_iAnim, ulAnimFlags);
  } else if (step["wait_last"].valid()) {
    // that animation's length, times scale, less minus
    return pw->m_moWeapon.GetAnimLength(pw->m_iAnim)*(FLOAT)step["scale"].get_or(1.0) - (FLOAT)step["minus"].get_or(0.0);
  } else if (step["stop"].valid()) {
    return -1.0f;
  } else if (step["run"].valid()) {
    // another list's steps, one per run of this step (its waits are this step's)
    const std::string strList = step["run"].get<std::string>();
    const int ct = WeaponData_ListCount(pw, strList.c_str());
    if (iRepeat >= ct) return 0.0f;
    const FLOAT fWait = RunListStep(pw, strList.c_str(), iRepeat);
    if (pw->m_iFireRepeat != 0) FatalError("weapons.lua: %s can't loop inside run", strList.c_str());
    if (fWait < 0.0f) return fWait;
    if (iRepeat + 1 < ct) pw->m_iFireRepeat = iRepeat + 1;
    return fWait;
  } else if (step["swing"].valid()) {
    // a random one of the swings: its animation (kept in m_iAnim), the time until it
    // cuts (m_fAnimWaitTime), its sound and force-feedback effect
    sol::table swings = step["swing"];
    sol::table swing = swings[1 + pw->IRnd() % swings.size()];
    pw->m_iAnim = AnimOrFail(pw->m_moWeapon, swing["anim"].get<std::string>());
    pw->m_fAnimWaitTime = (FLOAT)swing["wait"].get_or(0.0);
    if (swing["sound"].valid()) {
      try {
        pw->PlaySound(Channel(pl, swing["channel"].get_or(std::string("weapon0"))),
          CTFileName(CTString(swing["sound"].get<std::string>().c_str())), SOF_3D|SOF_VOLUMETRIC);
      } catch (const char *strError) {
        FatalError("weapons.lua: %s", strError);
      }
    }
    if (swing["ifeel"].valid() && _pNetwork->IsPlayerLocal(pw->m_penPlayer)) IFeel_PlayEffect(swing["ifeel"].get<std::string>().c_str());
    pw->m_moWeapon.PlayAnim(pw->m_iAnim, 0);
  } else if (step["melee"].valid() && step["melee"].get_type() == sol::type::string) {
    // melee = "chainsaw": one cut, its damage scaled by `scale` (damage is per second)
    if (!WD_GameChainsawCut(pw, pw->FireNumber(pwd->id, "range"), pw->FireNumber(pwd->id, "wide"),
        pw->FireNumber(pwd->id, "thickness"), pw->FireNumber(pwd->id, "damage")*(FLOAT)step["scale"].get_or(1.0))) {
      FatalError("weapons.lua: this game has no chainsaw");
    }
  } else if (step["part_anim"].valid() || step["third_anim"].valid()) {
    // an attachment's animation: part = its path under the view model (part_anim), or
    // under the third-person model on the body (third_anim)
    const bool bThird = step["third_anim"].valid();
    CAttachmentModelObject *pamo = NULL;
    if (bThird) {
      sol::table item;
      CModelObject *pmoBody = pw->GetAnimator()->GetBody();
      if (ItemTable(pw->m_iCurrentWeapon, item) && pmoBody != NULL) {
        CAttachmentModelObject *pamoItem = pmoBody->GetAttachmentModel(item["at"].get<int>());
        pamo = pamoItem != NULL ? AttachmentAt(&pamoItem->amo_moModelObject, step["part"].get<sol::table>()) : NULL;
      }
    } else {
      pamo = AttachmentAt(&pw->m_moWeapon, step["part"].get<sol::table>());
    }
    if (pamo != NULL) {
      CModelObject &mo = pamo->amo_moModelObject;
      mo.PlayAnim(AnimOrFail(mo, step[bThird ? "third_anim" : "part_anim"].get<std::string>()), ulAnimFlags);
    }
  } else if (step["melee"].valid()) {
    // cut (fire numbers range, wide, thickness, damage); a miss tries again halfway
    // through the swing's wait
    const BOOL bHit = pw->CutWithKnife(0, 0, pw->FireNumber(pwd->id, "range"), pw->FireNumber(pwd->id, "wide"),
      pw->FireNumber(pwd->id, "thickness"), pw->FireNumber(pwd->id, "damage"));
    if (iRepeat == 0 && !bHit) {
      pw->m_iFireRepeat = 1;
      return pw->m_fAnimWaitTime/2;
    }
    return iRepeat == 0 ? pw->m_fAnimWaitTime : pw->m_fAnimWaitTime/2;
  } else if (step["swing_rest"].valid()) {
    // the rest of the swing's animation, if a tick or more
    const FLOAT fRest = pw->m_moWeapon.GetAnimLength(pw->m_iAnim) - pw->m_fAnimWaitTime;
    return fRest >= _pTimer->TickQuantum ? fRest : 0.0f;
  } else if (step["barrel"].valid()) {
    // the barrel firing (`barrels`, m_iLaserBarrel): its animation and sound, then the next one
    sol::table barrels;
    if (!Table(pw, "barrels", barrels) || barrels.size() == 0) FatalError("weapons.lua: weapon %d has no barrels", pw->m_iCurrentWeapon);
    sol::table barrel = barrels[1 + pw->m_iLaserBarrel % barrels.size()];
    sol::table what = step["barrel"];
    CAttachmentModelObject *pamo = AttachmentAt(&pw->m_moWeapon, barrel["part"].get<sol::table>());
    if (pamo != NULL && what["anim"].valid()) {
      pamo->amo_moModelObject.PlayAnim(AnimOrFail(pamo->amo_moModelObject, what["anim"].get<std::string>()), 0);
    }
    if (what["sound"].valid()) {
      try {
        pw->PlaySound(Channel(pl, barrel["channel"].get_or(std::string("weapon0"))),
          CTFileName(CTString(what["sound"].get<std::string>().c_str())), SOF_3D|SOF_VOLUMETRIC);
      } catch (const char *strError) {
        FatalError("weapons.lua: %s", strError);
      }
    }
    pw->m_iLaserBarrel = (pw->m_iLaserBarrel + 1) % barrels.size();
  } else if (step["show"].valid()) {
    // show or hide a view-model attachment (path from the model)
    CAttachmentModelObject *pamo = AttachmentAt(&pw->m_moWeapon, step["show"].get<sol::table>());
    const FLOAT f = step["visible"].get_or(true) ? 1.0f : 0.0f;
    if (pamo != NULL) pamo->amo_moModelObject.StretchModel(FLOAT3D(f, f, f));
  } else if (step["charge"].valid()) {
    // pull back while fire is held, at most `charge` seconds; one tick per run
    // pull: the first tick's pull back, less each tick after; power_start = false leaves the
    // stock grenade launcher's second copy of the start alone
    if (iRepeat == 0) {
      pw->m_aMiniGun = tmNow;
      if (step["power_start"].get_or(true)) pw->m_aMiniGunSpeed = tmNow;
      pw->m_aMiniGunLast = 0.0f;                       // the pull per tick
      pw->m_fWeaponDrawPower = 0.0f;
      pw->m_tmDrawStartTime = tmNow;
    } else {
      const INDEX iPower = INDEX((tmNow - pw->m_aMiniGun)/tmTick);
      pw->m_aMiniGunLast = (FLOAT)step["pull"].get_or(0.125)/(iPower + 2);
      pw->m_fWeaponDrawPowerOld = pw->m_fWeaponDrawPower;
      pw->m_fWeaponDrawPower += pw->m_aMiniGunLast;
    }
    if (pw->HoldingFire() && tmNow - pw->m_aMiniGun < Number(pw, step["charge"])) {
      pw->m_iFireRepeat = iRepeat + 1;
      return tmTick;
    }
    pw->m_tmDrawStartTime = 0.0f;
  } else if (step["release"].valid()) {
    // spring back, faster each tick, then clear the draw
    if (iRepeat == 0) pw->m_aMiniGun = tmNow;
    pw->m_fWeaponDrawPowerOld = pw->m_fWeaponDrawPower;
    if (iRepeat > 0) {
      pw->m_fWeaponDrawPower = ClampDn(pw->m_fWeaponDrawPower - pw->m_aMiniGunLast, 0.0f);
      pw->m_aMiniGunLast *= (FLOAT)step["speedup"].get_or(10.0);
    }
    // until_anim: and not before that animation has played
    const bool bAnim = step["until_anim"].valid()
      && tmNow - pw->m_aMiniGun < pw->m_moWeapon.GetAnimLength(AnimOrFail(pw->m_moWeapon, step["until_anim"].get<std::string>()));
    if (pw->m_fWeaponDrawPower > 0.0f || bAnim) {
      pw->m_iFireRepeat = iRepeat + 1;
      return tmTick;
    }
    pw->ResetWeaponMovingOffset();
  } else if (step["wait"].valid()) {
    return Number(pw, step["wait"]) - (step["minus"].valid() ? Number(pw, step["minus"]) : 0.0f);
  } else if (step["wait_anim"].valid()) {
    // the rest of an animation: its length less `minus` (seconds already waited)
    const int iAnim = AnimOrFail(pw->m_moWeapon, ModeString(step["wait_anim"]));
    return pw->m_moWeapon.GetAnimLength(iAnim)*(FLOAT)step["scale"].get_or(1.0) - (step["minus"].valid() ? Number(pw, step["minus"]) : 0.0f);
  } else {
    FatalError("weapons.lua: weapon %d's fire step %d has no known kind", pw->m_iCurrentWeapon, iStep + 1);
  }
  return 0.0f;
}

bool WeaponData_DrawOffset(CPlayerWeapons *pw, FLOAT3D &vPos)
{
  sol::table draw;
  if (!Table(pw, "draw", draw)) return false;
  const FLOAT fMove = Lerp(pw->m_fWeaponDrawPowerOld, pw->m_fWeaponDrawPower, _pTimer->GetLerpFactor());
  sol::optional<sol::table> part = draw["part"];
  CAttachmentModelObject *pamo = part ? AttachmentAt(&pw->m_moWeapon, *part) : NULL;
  if (pamo != NULL) pamo->amo_plRelative.pl_PositionVector(3) = fMove;
  vPos(3) += fMove*(FLOAT)draw["push"].get_or(1.0);
  if (pw->m_tmDrawStartTime != 0.0f) {
    const FLOAT tmPassed = _pTimer->GetLerpedCurrentTick() - pw->m_tmDrawStartTime;
    const FLOAT fShake = (FLOAT)draw["shake"].get_or(1.0);
    vPos(1) += Sin(tmPassed*360.0f*10)*0.0125f*tmPassed/fShake;
    vPos(2) += Sin(tmPassed*270.0f*8)*0.01f*tmPassed/fShake;
  }
  return true;
}

void WeaponData_BarrelOffset(CPlayerWeapons *pw, FLOAT &fDX, FLOAT &fDY)
{
  sol::table barrels;
  if (!Table(pw, "barrels", barrels) || barrels.size() == 0) return;
  sol::table barrel = barrels[1 + pw->m_iLaserBarrel % barrels.size()];
  sol::optional<sol::table> offset = barrel["offset"];
  if (!offset) return;
  fDX = (FLOAT)(*offset)[1].get<double>();
  fDY = (FLOAT)(*offset)[2].get<double>();
}

void WeaponData_ShowAll(CPlayerWeapons *pw)
{
  sol::table steps;
  if (!Table(pw, "fire_steps", steps)) return;
  for (int i = 1; i <= (int)steps.size(); i++) {
    sol::table step = steps[i];
    if (!step["show"].valid()) continue;
    CAttachmentModelObject *pamo = AttachmentAt(&pw->m_moWeapon, step["show"].get<sol::table>());
    if (pamo != NULL) pamo->amo_moModelObject.StretchModel(FLOAT3D(1, 1, 1));
  }
}

float WeaponData_RunStep(CPlayerWeapons *pw, int iStep)
{
  return RunListStep(pw, "fire_steps", iStep);
}

bool WeaponData_HasList(CPlayerWeapons *pw, const char *strList)
{
  sol::table steps;
  return Table(pw, strList, steps);
}

int WeaponData_ListCount(CPlayerWeapons *pw, const char *strList)
{
  sol::table steps;
  return Table(pw, strList, steps) ? (int)steps.size() : 0;
}

float WeaponData_RunListStep(CPlayerWeapons *pw, const char *strList, int iStep)
{
  return RunListStep(pw, strList, iStep);
}

void WeaponData_RunInstant(CPlayerWeapons *pw, const char *strList)
{
  for (int i = 0; i < WeaponData_ListCount(pw, strList); i++) {
    if (RunListStep(pw, strList, i) != 0.0f || pw->m_iFireRepeat != 0) {
      FatalError("weapons.lua: weapon %d's %s step %d waits; it can't", pw->m_iCurrentWeapon, strList, i + 1);
    }
  }
}

bool WeaponData_Upgrades(int iWeapon, int iUpgrade)
{
  const WeaponDef *pwd = Weapon_ById(iWeapon);
  return pwd != NULL && iUpgrade != 0 && pwd->upgrade == iUpgrade;
}

bool WeaponData_SpinBarrels(CPlayerWeapons *pw)
{
  sol::table w;
  if (!Weapon_Table(pw->m_iCurrentWeapon, w)) return false;
  sol::optional<sol::table> part = w["spin_part"];
  CAttachmentModelObject *pamo = part ? AttachmentAt(&pw->m_moWeapon, *part) : NULL;
  if (pamo == NULL) return false;
  pamo->amo_plRelative.pl_OrientationAngle(3) = Lerp(pw->m_aMiniGunLast, pw->m_aMiniGun, _pTimer->GetLerpFactor());
  return true;
}

void WeaponData_SpinReset(CPlayerWeapons *pw)
{
  sol::table w;
  if (!Weapon_Table(pw->m_iCurrentWeapon, w)) return;
  sol::optional<sol::table> part = w["spin_part"];
  CAttachmentModelObject *pamo = part ? AttachmentAt(&pw->m_moWeapon, *part) : NULL;
  if (pamo != NULL) pw->m_aMiniGunLast = pw->m_aMiniGun = pamo->amo_plRelative.pl_OrientationAngle(3);
}

bool WeaponData_SingleShot(CPlayerWeapons *pw)
{
  sol::table w;
  return Weapon_Table(pw->m_iCurrentWeapon, w) && w["single_shot"].get_or(false);
}

bool WeaponData_ChangeAfterStop(CPlayerWeapons *pw)
{
  sol::table w;
  return Weapon_Table(pw->m_iCurrentWeapon, w) && w["change_after_stop"].get_or(false);
}

static bool ItemTable(int iWeapon, sol::table &item)
{
  sol::table w;
  if (!Weapon_Table(iWeapon, w)) return false;
  sol::optional<sol::table> o = w["third_person"];
  if (!o) return false;
  item = *o;
  return true;
}

bool WeaponData_SetItem(int iWeapon, CModelObject *pmoTorso)
{
  sol::table item;
  if (!ItemTable(iWeapon, item)) return false;
  try {
    // third_person.second: a second item (the left colt)
    sol::optional<sol::table> second = item["second"];
    if (second) {
      CModelObject &mo2 = pmoTorso->AddAttachmentModel((*second)["at"].get<int>())->amo_moModelObject;
      SetPart(mo2, *second);
      Attach(mo2, *second);
    }
    CModelObject &mo = pmoTorso->AddAttachmentModel(item["at"].get<int>())->amo_moModelObject;
    SetPart(mo, item);
    Attach(mo, item);
  } catch (const char *strError) {
    FatalError("weapons.lua: %s", strError);
  }
  return true;
}

bool WeaponData_RemoveItem(int iWeapon, CModelObject *pmoTorso)
{
  sol::table item;
  if (!ItemTable(iWeapon, item)) return false;
  sol::optional<sol::table> second = item["second"];
  if (second) pmoTorso->RemoveAttachmentModel((*second)["at"].get<int>());
  pmoTorso->RemoveAttachmentModel(item["at"].get<int>());
  return true;
}

void WeaponData_SpinItem(int iWeapon, CModelObject *pmoTorso, FLOAT aAngle)
{
  sol::table item;
  if (!ItemTable(iWeapon, item)) return;
  sol::optional<sol::table> part = item["spin_part"];
  CAttachmentModelObject *pamoItem = part ? pmoTorso->GetAttachmentModel(item["at"].get<int>()) : NULL;
  CAttachmentModelObject *pamo = pamoItem != NULL ? AttachmentAt(&pamoItem->amo_moModelObject, *part) : NULL;
  if (pamo != NULL) pamo->amo_plRelative.pl_OrientationAngle(3) = aAngle;
}

bool WeaponData_HasSecondItem(int iWeapon)
{
  sol::table item;
  return ItemTable(iWeapon, item) && item["second"].valid();
}

bool WeaponData_ItemFlare(int iWeapon, CModelObject *pmoTorso, bool bShow, bool bSecond)
{
  sol::table item;
  if (!ItemTable(iWeapon, item)) return false;
  if (bSecond) {
    sol::optional<sol::table> second = item["second"];
    if (!second) return false;
    item = *second;
  }
  sol::optional<sol::table> flare = item["flare"];
  CAttachmentModelObject *pamoItem = pmoTorso->GetAttachmentModel(item["at"].get<int>());
  CAttachmentModelObject *pamo = (flare && pamoItem != NULL) ? AttachmentAt(&pamoItem->amo_moModelObject, *flare) : NULL;
  if (pamo == NULL) return true;
  if (bShow) {
    pamo->amo_plRelative.pl_OrientationAngle(3) = (rand()*360.0f)/(float)(RAND_MAX);
    pamo->amo_moModelObject.StretchModel(FLOAT3D(1, 1, 1));
  } else {
    pamo->amo_moModelObject.StretchModel(FLOAT3D(0, 0, 0));
  }
  return true;
}

// references held for the life of the process, like a class's components
static std::vector<CModelData *> _apmdPrecached;
static std::vector<CTextureData *> _aptdPrecached;
static std::vector<CSoundData *> _apsdPrecached;
static std::vector<int> _aiPrecached;   // weapon ids done

void WeaponData_ForgetPrecache(void)
{
  for (size_t i = 0; i < _apmdPrecached.size(); i++) _pModelStock->Release(_apmdPrecached[i]);
  for (size_t i = 0; i < _aptdPrecached.size(); i++) _pTextureStock->Release(_aptdPrecached[i]);
  for (size_t i = 0; i < _apsdPrecached.size(); i++) _pSoundStock->Release(_apsdPrecached[i]);
  _apmdPrecached.clear();
  _aptdPrecached.clear();
  _apsdPrecached.clear();
  _aiPrecached.clear();
}

static void PrecacheTexture(const sol::table &t, const char *strField)
{
  sol::optional<std::string> s = t[strField];
  if (s) _aptdPrecached.push_back(_pTextureStock->Obtain_t(CTFileName(CTString(s->c_str()))));
}

static void PrecachePart(const sol::table &part)
{
  sol::optional<std::string> model = part["model"];
  if (model) _apmdPrecached.push_back(_pModelStock->Obtain_t(CTFileName(CTString(model->c_str()))));
  PrecacheTexture(part, "texture");
  PrecacheTexture(part, "reflection");
  PrecacheTexture(part, "specular");
  PrecacheTexture(part, "bump");
  sol::optional<sol::table> parts = part["attachments"];
  if (parts) for (size_t i = 1; i <= parts->size(); i++) PrecachePart((*parts)[i]);
  sol::optional<sol::table> second = part["second"];
  if (second) PrecachePart(*second);
}

void WeaponData_Precache(unsigned int ulAvailable, void (*pPrecacheProjectile)(int iType))
{
  CTmpPrecachingNow tpn;
  for (size_t i = 0; i < Weapons_Order().size(); i++) {
    const int id = Weapons_Order()[i];
    if (!(ulAvailable & (1u << (id - 1)))) continue;
    if (std::find(_aiPrecached.begin(), _aiPrecached.end(), id) != _aiPrecached.end()) continue;
    sol::table w;
    if (!Weapon_Table(id, w)) continue;
    _aiPrecached.push_back(id);
    try {
      sol::optional<sol::table> model = w["model"], third = w["third_person"];
      if (model) PrecachePart(*model);
      if (third) PrecachePart(*third);
      for (const char *strList : { "start_steps", "fire_steps", "stop_steps", "bring_up_steps", "put_down_steps", "ready_steps",
          "reload_steps", "spin_up_steps", "spin_steps", "burst_start_steps", "burst_resume_steps", "shot_steps", "spin_down_steps" }) {
        sol::optional<sol::table> steps = w[strList];
        if (!steps) continue;
        for (size_t s = 1; s <= steps->size(); s++) {
          sol::optional<std::string> sound = (*steps)[s]["sound"];
          if (sound) _apsdPrecached.push_back(_pSoundStock->Obtain_t(CTFileName(CTString(sound->c_str()))));
          sol::optional<sol::table> barrel = (*steps)[s]["barrel"];
          sol::optional<std::string> barrelSound = barrel ? (*barrel)["sound"] : sol::optional<std::string>();
          if (barrelSound) _apsdPrecached.push_back(_pSoundStock->Obtain_t(CTFileName(CTString(barrelSound->c_str()))));
          sol::optional<sol::table> swings = (*steps)[s]["swing"];
          for (size_t i = 1; swings && i <= swings->size(); i++) {
            sol::optional<std::string> swingSound = (*swings)[i]["sound"];
            if (swingSound) _apsdPrecached.push_back(_pSoundStock->Obtain_t(CTFileName(CTString(swingSound->c_str()))));
          }
          sol::table step = (*steps)[s];
          if (step["projectile"].valid() && ProjectileType(step) >= 0) {
            pPrecacheProjectile(step["class"].get_or(std::string()) == "cannonball" ? WD_CANNONBALL : ProjectileType(step));
          }
        }
      }
    } catch (const char *strError) {
      CPrintF("weapons.lua: precaching weapon %d: %s\n", id, strError);
    }
  }
}

int WeaponData_StanceAnim(int iWeapon, CModelObject *pmoBody, const char *strState, bool bSwim)
{
  sol::table w;
  if (pmoBody == NULL || !Weapon_Table(iWeapon, w)) return -1;
  std::string str = w["body"].get_or(std::string());
  if (str.empty()) return -1;
  for (char &c : str) c = (char)toupper((unsigned char)c);
  // swimming: the swim variant if the model has one (REDRAWSLOW and DEACTIVATETOWALK don't)
  if (bSwim) {
    const int iSwim = Model_AnimByName(*pmoBody, (str + "_SWIM_" + strState).c_str());
    if (iSwim >= 0) return iSwim;
  }
  return Model_AnimByName(*pmoBody, (str + "_" + strState).c_str());
}

int WeaponData_SwimAnim(CModelObject *pmoBody, int iAnim)
{
  if (pmoBody == NULL) return iAnim;
  CAnimInfo ai;
  pmoBody->GetAnimInfo(iAnim, ai);
  // insert SWIM_ after the first word
  std::string str = ai.ai_AnimName;
  const size_t i = str.find('_');
  if (i == std::string::npos) return iAnim;
  str.insert(i + 1, "SWIM_");
  const int iSwim = Model_AnimByName(*pmoBody, str.c_str());
  return iSwim >= 0 ? iSwim : iAnim;
}

float WeaponData_CutShakeScale(int iWeapon)
{
  sol::table w;
  if (!Weapon_Table(iWeapon, w)) return 0.0f;
  sol::optional<sol::table> shake = w["cut_shake"];
  return shake ? (FLOAT)(*shake)["scale"].get_or(0.0) : 0.0f;
}

bool WeaponData_HasZoom(int iWeapon)
{
  sol::table w;
  return Weapon_Table(iWeapon, w) && w["zoom"].get_type() == sol::type::table;
}

bool WeaponData_ZoomDiscrete(int iWeapon, FLOAT &fFOV, int iDirection)
{
  sol::table w;
  if (!Weapon_Table(iWeapon, w)) return false;
  sol::optional<sol::table> zoom = w["zoom"];
  if (!zoom) return false;
  const int ct = (int)zoom->size();
  // in: the first (widest first) fov narrower than now; out: the nearest wider one, but
  // never back to the first, unzoomed fov (leaving the scope is the use key's job)
  for (int i = iDirection > 0 ? 1 : ct; iDirection > 0 ? i <= ct : i > 1; i += iDirection > 0 ? 1 : -1) {
    const FLOAT f = (FLOAT)(*zoom)[i].get<double>();
    if (iDirection > 0 ? f < fFOV : f > fFOV) {
      fFOV = f;
      return true;
    }
  }
  return false;
}

bool WeaponData_FlameSource(int iWeapon, FLOAT &fX, FLOAT &fY)
{
  // the weapon a flame comes from: the current one if it shoots flames, else the first
  // that does (a flame keeps burning after a weapon change)
  const std::vector<int> &aiOrder = Weapons_Order();
  for (int k = -1; k < (int)aiOrder.size(); k++) {
    const int id = k < 0 ? iWeapon : aiOrder[k];
    sol::table w;
    if (!Weapon_Table(id, w)) continue;
    for (const char *strList : { "start_steps", "fire_steps", "stop_steps" }) {
      sol::optional<sol::table> steps = w[strList];
      for (size_t i = 1; steps && i <= steps->size(); i++) {
        // (the chained projectile is the flamer's stream)
        if ((*steps)[i]["chain"].get_or(false)) {
          const WeaponDef *pwd = Weapon_ById(id);
          fX = pwd->view[8];
          fY = pwd->view[9];
          return true;
        }
      }
    }
  }
  return false;
}
