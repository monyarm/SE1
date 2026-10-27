#include "Entities/StdH/StdH.h"
#include <Engine/Base/CRC.h>
#include <Engine/Script/Se1Lua.h>
#include <sol/sol.hpp>
#include <algorithm>
#include "Entities/Common/Ammo.h"
#include "Entities/Common/Weapons.h"
#include "Entities/Common/Projectiles.h"
#include "Entities/Common/Hooks.h"
#include "Entities/Common/WeaponData.h"

static const int MAX_WEAPON_ID = 30;   // the available-weapons mask and the wpn_* arrays

static std::vector<WeaponDef> _awdWeapons;   // sorted by key
static int _aiById[MAX_WEAPON_ID + 1];       // index in _awdWeapons, -1 for none
static std::vector<int> _aiOrder;
static std::vector<std::vector<int> > _aaiSlots;
static unsigned int _ulMask = 0, _ulStartMask = 0;
static std::map<int, sol::table> _mapTables;   // id -> its weapons.lua table
static bool _bLoaded = false;

static bool by_key(const WeaponDef &a, const WeaponDef &b) { return a.key < b.key; }

std::pair<float, float> Data_Number(const sol::object &o, const char *strWhat)
{
  if (o.is<double>()) {
    const float f = (float)o.as<double>();
    return std::make_pair(f, f);
  }
  if (o.is<sol::table>()) {
    sol::table pair = o.as<sol::table>();
    sol::optional<double> coop = pair["coop"], dm = pair["dm"];
    if (coop && dm) return std::make_pair((float)*coop, (float)*dm);
  }
  FatalError("%s must be a number or { coop = ..., dm = ... }", strWhat);
  return std::make_pair(0.0f, 0.0f);
}

static int index_of(const std::string &key)
{
  for (size_t i = 0; i < _awdWeapons.size(); i++) if (_awdWeapons[i].key == key) return (int)i;
  return -1;
}

// The id of weapon `key`, which must exist.
static int id_of(const std::string &key, const char *strWhere)
{
  const int i = index_of(key);
  if (i < 0) FatalError("weapons.lua: %s names unknown weapon %s", strWhere, key.c_str());
  return _awdWeapons[i].id;
}

// A list of weapon keys as ids.
static std::vector<int> id_list(const sol::table &t, const char *strWhere)
{
  std::vector<int> ai;
  for (size_t i = 1; i <= t.size(); i++) ai.push_back(id_of(t[i].get<std::string>(), strWhere));
  return ai;
}

template<class T> static T opt(const sol::table &t, const char *strField, T def)
{
  sol::optional<T> o = t[strField];
  return o ? *o : def;
}

static void load(void)
{
  _awdWeapons.clear();
  _aiOrder.clear();
  _aaiSlots.clear();
  _ulMask = _ulStartMask = 0;
  _mapTables.clear();
  SE_LuaRandomSeed(1);
  sol::object result;
  if (!SE_LuaRunFile("weapons.lua", result) || result.get_type() != sol::type::table) {
    FatalError("weapons.lua could not be loaded (see the console)");
  }
  sol::table t = result.as<sol::table>();
  sol::optional<sol::table> types = t["types"], slots = t["slots"], order = t["order"];
  if (!types || !slots || !order) FatalError("weapons.lua must return { types = {...}, slots = {...}, order = {...} }");

  for (auto &&kv : *types) {
    WeaponDef wd;
    wd.key = kv.first.as<std::string>();
    sol::table d = kv.second.as<sol::table>();
    wd.id = opt<int>(d, "id", 0);
    if (wd.id < 1 || wd.id > MAX_WEAPON_ID) FatalError("weapons.lua: %s needs an id from 1 to %d", wd.key.c_str(), MAX_WEAPON_ID);
    wd.item = opt<int>(d, "item", 0);
    wd.label = opt<std::string>(d, "name", "");
    wd.message = opt<std::string>(d, "message", "");
    const std::string strAmmo = opt<std::string>(d, "ammo", "");
    wd.ammo = -1;
    for (size_t i = 0; i < Ammo_Types().size(); i++) if (Ammo_Types()[i].key == strAmmo) wd.ammo = (int)i;
    if (!strAmmo.empty() && wd.ammo < 0) FatalError("weapons.lua: %s uses unknown ammo %s", wd.key.c_str(), strAmmo.c_str());
    wd.min_ammo = opt<int>(d, "min_ammo", 1);
    wd.clip = opt<int>(d, "clip", 0);
    wd.start_ammo = opt<int>(d, "start_ammo", 0);
    wd.start_mana = opt<int>(d, "start_mana", wd.ammo >= 0 ? Ammo_Types()[wd.ammo].value : 0);
    wd.starting = opt<bool>(d, "starting", false);
    wd.icon = opt<std::string>(d, "icon", "");
    wd.hud_row = opt<bool>(d, "hud_row", true);
    static const char *astrView[10] = { "h", "p", "b", "x", "y", "z", "fov", "clip", "fx", "fy" };
    sol::optional<sol::table> view = d["view"];
    wd.has_view = (bool)view;
    for (int i = 0; i < 10; i++) {
      wd.view[i] = 0.0f;
      if (!view) continue;
      sol::optional<double> f = (*view)[astrView[i]];
      if (!f) FatalError("weapons.lua: %s's view needs %s", wd.key.c_str(), astrView[i]);
      wd.view[i] = (float)*f;
    }
    // a number, or { coop = ..., dm = ... } where the game modes differ
    sol::optional<sol::table> fire = d["fire"];
    if (fire) {
      for (auto &&fv : *fire) {
        const std::string strKey = fv.first.as<std::string>();
        if (strKey == "pattern") {
          sol::table t = fv.second.as<sol::table>();
          for (size_t i = 1; i <= t.size(); i++) wd.pattern.push_back((float)t[i].get<double>());
          continue;
        }
        wd.fire[strKey] = Data_Number(fv.second, ("weapons.lua: " + wd.key + "'s fire." + strKey).c_str());
      }
      std::map<std::string, std::pair<float, float> >::const_iterator itPellets = wd.fire.find("pellets");
      if (itPellets != wd.fire.end()) {
        const float fPellets = itPellets->second.first > itPellets->second.second ? itPellets->second.first : itPellets->second.second;
        if (wd.pattern.size() < (size_t)fPellets * 2) {
          FatalError("weapons.lua: %s's fire.pattern needs an x, y pair for each of its %d pellets", wd.key.c_str(), (int)fPellets);
        }
      }
    }
    wd.upgrade = 0;
    _mapTables[wd.id] = d;
    _awdWeapons.push_back(wd);
  }
  std::sort(_awdWeapons.begin(), _awdWeapons.end(), by_key);

  for (int i = 0; i <= MAX_WEAPON_ID; i++) _aiById[i] = -1;
  for (size_t i = 0; i < _awdWeapons.size(); i++) {
    WeaponDef &wd = _awdWeapons[i];
    if (_aiById[wd.id] >= 0) FatalError("weapons.lua: %s and %s share id %d", _awdWeapons[_aiById[wd.id]].key.c_str(), wd.key.c_str(), wd.id);
    _aiById[wd.id] = (int)i;
    for (size_t j = 0; j < i; j++) {
      if (wd.item > 0 && _awdWeapons[j].item == wd.item) FatalError("weapons.lua: %s and %s share item %d", _awdWeapons[j].key.c_str(), wd.key.c_str(), wd.item);
    }
    _ulMask |= 1u << (wd.id - 1);
    if (wd.starting) _ulStartMask |= 1u << (wd.id - 1);
  }
  // the references to other weapons, now that every id is known
  for (auto &&kv : *types) {
    const std::string key = kv.first.as<std::string>();
    WeaponDef &wd = _awdWeapons[index_of(key)];
    sol::table d = kv.second.as<sol::table>();
    sol::optional<std::string> upgrade = d["upgrade"];
    if (upgrade) wd.upgrade = id_of(*upgrade, key.c_str());
    sol::optional<sol::table> out = d["out_of_ammo"];
    if (out) wd.out_of_ammo = id_list(*out, key.c_str());
  }
  _aiOrder = id_list(*order, "order");
  for (size_t i = 0; i < _awdWeapons.size(); i++) {
    if (std::find(_aiOrder.begin(), _aiOrder.end(), _awdWeapons[i].id) == _aiOrder.end()) {
      FatalError("weapons.lua: order leaves out %s", _awdWeapons[i].key.c_str());
    }
  }
  for (size_t i = 1; i <= slots->size(); i++) {
    _aaiSlots.push_back(id_list((*slots)[i].get<sol::table>(), "slots"));
  }

  // the checksum the network check compares between server and clients
  std::string strDump;
  char ach[160];
  for (size_t i = 0; i < _awdWeapons.size(); i++) {
    const WeaponDef &wd = _awdWeapons[i];
    snprintf(ach, sizeof(ach), "|%d|%d|%d|%d|%d|%d|%d|%d|%d|", wd.id, wd.item, wd.ammo, wd.min_ammo, wd.clip,
      wd.start_ammo, wd.start_mana, wd.upgrade, (int)wd.starting);
    strDump += wd.key + ach + wd.label + "|" + wd.message;
    for (int v = 0; v < 10; v++) { snprintf(ach, sizeof(ach), "|%.9g", wd.view[v]); strDump += ach; }
    for (size_t p = 0; p < wd.pattern.size(); p++) { snprintf(ach, sizeof(ach), "|p%.9g", wd.pattern[p]); strDump += ach; }
    for (std::map<std::string, std::pair<float, float> >::const_iterator it = wd.fire.begin(); it != wd.fire.end(); ++it) {
      snprintf(ach, sizeof(ach), "=%.9g/%.9g", it->second.first, it->second.second);
      strDump += "|" + it->first + ach;
    }
    for (size_t j = 0; j < wd.out_of_ammo.size(); j++) { snprintf(ach, sizeof(ach), "|%d", wd.out_of_ammo[j]); strDump += ach; }
    strDump += "\n";
  }
  for (size_t i = 0; i < _aiOrder.size(); i++) { snprintf(ach, sizeof(ach), "o%d|", _aiOrder[i]); strDump += ach; }
  for (size_t s = 0; s < _aaiSlots.size(); s++) {
    strDump += "\ns";
    for (size_t i = 0; i < _aaiSlots[s].size(); i++) { snprintf(ach, sizeof(ach), "|%d", _aaiSlots[s][i]); strDump += ach; }
  }
  ULONG ulCRC;
  CRC_Start(ulCRC);
  CRC_AddBlock(ulCRC, (UBYTE *)strDump.data(), (ULONG)strDump.size());
  CRC_Finish(ulCRC);
  SE_LuaAddCRC("Scripts\\Lua\\weapons", ulCRC);
  CPrintF("weapons.lua: %d weapons, %d slots, CRC %08x\n", (int)_awdWeapons.size(), (int)_aaiSlots.size(), ulCRC);
}

void Weapons_Forget(void) { _bLoaded = false; }

// at each level start (SE_LuaLoadGameplay): the gameplay data again, from that level's scripts
static void load_gameplay(void)
{
  Ammo_Forget();
  Weapons_Forget();
  Projectiles_Forget();
  Hooks_Forget();
  WeaponData_ForgetPrecache();
  Weapons_Load();
  Projectiles_Load();
  Hooks_Load();
}

void Weapons_Load(void)
{
  SE_LuaAddGameplayLoader(&load_gameplay);
  Ammo_Load();
  if (_bLoaded) return;
  _bLoaded = true;
  load();
}

const WeaponDef *Weapon_ById(int id)
{
  if (id < 1 || id > MAX_WEAPON_ID || _aiById[id] < 0) return NULL;
  return &_awdWeapons[_aiById[id]];
}

const WeaponDef *Weapon_ByItem(int item)
{
  for (size_t i = 0; i < _awdWeapons.size(); i++) if (item > 0 && _awdWeapons[i].item == item) return &_awdWeapons[i];
  return NULL;
}

float Weapon_Fire(int id, const char *strKey, bool bCooperative)
{
  const WeaponDef *pwd = Weapon_ById(id);
  if (pwd == NULL) FatalError("weapons.lua has no weapon with id %d", id);
  std::map<std::string, std::pair<float, float> >::const_iterator it = pwd->fire.find(strKey);
  if (it == pwd->fire.end()) FatalError("weapons.lua: %s needs fire.%s", pwd->key.c_str(), strKey);
  return bCooperative ? it->second.first : it->second.second;
}

bool Weapon_Table(int id, sol::table &t)
{
  std::map<int, sol::table>::const_iterator it = _mapTables.find(id);
  if (it == _mapTables.end()) return false;
  t = it->second;
  return true;
}

float *Weapon_FirePattern(int id)
{
  const WeaponDef *pwd = Weapon_ById(id);
  if (pwd == NULL || pwd->pattern.empty()) FatalError("weapons.lua: weapon %d needs fire.pattern", id);
  return const_cast<float *>(&pwd->pattern[0]);
}

const std::vector<int> &Weapons_Order(void) { return _aiOrder; }

int Weapons_OrderOf(int id)
{
  std::vector<int>::const_iterator it = std::find(_aiOrder.begin(), _aiOrder.end(), id);
  return it == _aiOrder.end() ? -1 : (int)(it - _aiOrder.begin());
}

const std::vector<std::vector<int> > &Weapons_Slots(void) { return _aaiSlots; }
unsigned int Weapons_Mask(void) { return _ulMask; }
unsigned int Weapons_StartMask(void) { return _ulStartMask; }
