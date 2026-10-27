#include "Entities/StdH/StdH.h"
#include <Entities/Global.h>
#include <Engine/Script/Se1Lua.h>
#include <sol/sol.hpp>
#include <Entities/Player.h>
#include <Entities/PlayerWeapons.h>
#include "Entities/Common/Ammo.h"
#include "Entities/Common/Weapons.h"
#include "Entities/Common/Hooks.h"

static sol::protected_function _afnHooks[3];   // on_pickup, on_fire, on_damage
static const char *_astrHooks[3] = { "on_pickup", "on_fire", "on_damage" };
static bool _bLoaded = false;
// the player of the hook running now; actions work only while it is set
static CPlayer *_penHookPlayer = NULL;

// The player's state for a hook, and its actions.
static sol::table HookContext(sol::state &L, CPlayer *pen)
{
  CPlayerWeapons *penWeapons = pen->GetPlayerWeapons();
  sol::table ctx = L.create_table();
  ctx["health"] = (double)pen->GetHealth();
  ctx["armor"] = (double)pen->m_fArmor;
  const WeaponDef *pwd = Weapon_ById(penWeapons->m_iCurrentWeapon);
  ctx["weapon"] = pwd != NULL ? pwd->key : std::string();
  ctx["coop"] = GetSP()->sp_bCooperative != 0;
  sol::table ammo = L.create_table(), maxAmmo = L.create_table();
  for (size_t i = 0; i < Ammo_Types().size(); i++) {
    ammo[Ammo_Types()[i].key] = (double)*penWeapons->AmmoCount((INDEX)i);
    maxAmmo[Ammo_Types()[i].key] = (double)*penWeapons->AmmoMax((INDEX)i);
  }
  ctx["ammo"] = ammo;
  ctx["max_ammo"] = maxAmmo;
  ctx["give_ammo"] = [](const std::string &key, int n) {
    const int iType = Ammo_TypeIndex(key);
    if (_penHookPlayer == NULL || iType < 0) return false;
    CPlayerWeapons *pw = _penHookPlayer->GetPlayerWeapons();
    *pw->AmmoCount(iType) += n;
    pw->ClampAllAmmo();
    return true;
  };
  ctx["give_weapon"] = [](const std::string &key) {
    if (_penHookPlayer == NULL) return false;
    for (size_t i = 0; i < Weapons_Order().size(); i++) {
      const WeaponDef *pwd = Weapon_ById(Weapons_Order()[i]);
      if (pwd->key != key) continue;
      CPlayerWeapons *pw = _penHookPlayer->GetPlayerWeapons();
      const bool bNew = !(pw->m_iAvailableWeapons & (1 << (pwd->id - 1)));
      pw->m_iAvailableWeapons |= 1 << (pwd->id - 1);
      if (bNew) pw->AddDefaultAmmoForWeapon(pwd->id, 0);
      pw->Precache();
      return true;
    }
    return false;
  };
  ctx["message"] = [](const std::string &text) {
    if (_penHookPlayer != NULL) _penHookPlayer->ItemPicked(CTString(text.c_str()), 0);
  };
  ctx["play_sound"] = [](const std::string &path) {
    if (_penHookPlayer == NULL) return;
    try {
      _penHookPlayer->PlaySound(_penHookPlayer->m_soLocalAmbientOnce, CTFileName(CTString(path.c_str())), SOF_3D);
    } catch (const char *strError) {
      CPrintF("hooks.lua: play_sound: %s\n", strError);
    }
  };
  return ctx;
}

// Calls hook iHook for player pen; the result, or nil when it fails (reported).
static sol::object CallHook(int iHook, CPlayer *pen, const sol::table &arg)
{
  sol::state &L = SE_Lua();
  // a fixed point in the player's own random sequence, so math.random agrees everywhere
  SE_LuaRandomSeed((uint32_t)pen->IRnd() + 1);
  sol::table ctx = HookContext(L, pen);
  _penHookPlayer = pen;
  sol::protected_function_result r = _afnHooks[iHook](ctx, arg);
  _penHookPlayer = NULL;
  if (!r.valid()) {
    sol::error e = r;
    SE_LuaReport(_astrHooks[iHook], e.what());
    return sol::make_object(L, sol::lua_nil);
  }
  return r.get<sol::object>();
}

static bool HookFor(int iHook, CPlayer *pen)
{
  Hooks_Load();
  // prediction replays ticks locally; the real simulation runs the hook
  return _afnHooks[iHook].valid() && pen != NULL && !pen->IsPredictor();
}

static FLOAT HookDamage(CPlayer *pen, CEntity *penOther, enum DamageType dmtType, FLOAT fAmount, bool bDealt)
{
  sol::state &L = SE_Lua();
  sol::table arg = L.create_table();
  arg["amount"] = (double)fAmount;
  arg["type"] = (int)dmtType;
  arg["dealt"] = bDealt;
  arg["other_is_player"] = penOther != NULL && IsOfClass(penOther, "Player");
  sol::object o = CallHook(2, pen, arg);
  return o.is<double>() ? (FLOAT)o.as<double>() : fAmount;
}

// The engine's damage filter: damage players deal or take goes through on_damage.
static FLOAT FilterDamage(CEntity *penInflictor, CEntity *penTarget, enum DamageType dmtType, FLOAT fAmount)
{
  if (penInflictor != NULL && IsOfClass(penInflictor, "Player") && HookFor(2, (CPlayer *)penInflictor)) {
    fAmount = HookDamage((CPlayer *)penInflictor, penTarget, dmtType, fAmount, true);
  }
  if (fAmount > 0 && penTarget != NULL && IsOfClass(penTarget, "Player") && HookFor(2, (CPlayer *)penTarget)) {
    fAmount = HookDamage((CPlayer *)penTarget, penInflictor, dmtType, fAmount, false);
  }
  return fAmount;
}

static const CEntityEvent *NamedStateReturnEvent(void)
{
  static EEnd eEnd;
  return &eEnd;
}

void Hooks_Forget(void) { _bLoaded = false; }

void Hooks_Load(void)
{
  if (_bLoaded) return;
  _bLoaded = true;
  for (int i = 0; i < 3; i++) _afnHooks[i] = sol::protected_function();
  _pDamageFilter = NULL;
  sol::object result;
  if (!SE_LuaRunFile("hooks.lua", result) || result.get_type() != sol::type::table) {
    FatalError("hooks.lua could not be loaded (see the console)");
  }
  sol::table t = result.as<sol::table>();
  int ctHooks = 0;
  for (int i = 0; i < 3; i++) {
    sol::object fn = t[_astrHooks[i]];
    if (fn.get_type() == sol::type::function) { _afnHooks[i] = fn.as<sol::protected_function>(); ctHooks++; }
    else if (fn.valid() && fn.get_type() != sol::type::lua_nil) FatalError("hooks.lua: %s must be a function", _astrHooks[i]);
  }
  if (_afnHooks[2].valid()) _pDamageFilter = &FilterDamage;
  // a procedure dropped on load (it changed since the save) returns EEnd to its caller
  _pNamedStateReturnEvent = &NamedStateReturnEvent;
  // which hooks exist changes what the game does, so the join check compares it
  SE_LuaAddCRC("Scripts\\Lua\\hooks", 1 + (_afnHooks[0].valid() ? 2 : 0) + (_afnHooks[1].valid() ? 4 : 0) + (_afnHooks[2].valid() ? 8 : 0));
  if (ctHooks > 0) CPrintF("hooks.lua: %d hook(s)\n", ctHooks);
}

int Hooks_Pickup(CPlayer *penPlayer, const char *strKind, const char *strKey, int *aiAmounts)
{
  if (!HookFor(0, penPlayer)) return HOOK_DEFAULT;
  sol::state &L = SE_Lua();
  sol::table arg = L.create_table();
  arg["kind"] = std::string(strKind);
  arg["key"] = std::string(strKey);
  if (aiAmounts != NULL) {
    sol::table gives = L.create_table();
    for (size_t i = 0; i < Ammo_Types().size(); i++) {
      if (aiAmounts[i] != 0) gives[Ammo_Types()[i].key] = aiAmounts[i];
    }
    arg["gives"] = gives;
  }
  sol::object o = CallHook(0, penPlayer, arg);
  if (o.is<bool>() && !o.as<bool>()) return HOOK_REFUSE;
  if (aiAmounts != NULL && o.is<sol::table>()) {
    sol::table t = o.as<sol::table>();
    for (size_t i = 0; i < Ammo_Types().size(); i++) {
      sol::optional<int> n = t[Ammo_Types()[i].key];
      aiAmounts[i] = n ? *n : 0;
    }
    return HOOK_CHANGED;
  }
  return HOOK_DEFAULT;
}

bool Hooks_Fire(CPlayer *penPlayer, const char *strWeapon, float &fDamage)
{
  fDamage = 1.0f;
  if (!HookFor(1, penPlayer)) return true;
  sol::state &L = SE_Lua();
  sol::table arg = L.create_table();
  arg["weapon"] = std::string(strWeapon);
  sol::object o = CallHook(1, penPlayer, arg);
  if (o.is<bool>() && !o.as<bool>()) return false;
  if (o.is<sol::table>()) {
    sol::optional<double> d = o.as<sol::table>()["damage"];
    if (d) fDamage = (float)*d;
  }
  return true;
}
