#include "Entities/StdH/StdH.h"
#include <Engine/Base/CRC.h>
#include <Engine/Script/Se1Lua.h>
#include <sol/sol.hpp>
#include <algorithm>
#include "Entities/Common/Ammo.h"

static std::vector<AmmoType> _aatTypes;
static std::vector<AmmoPickup> _aapPickups;
static std::vector<int> _aiHudOrder;
static bool _bLoaded = false;

static bool by_key_type(const AmmoType &a, const AmmoType &b) { return a.key < b.key; }
static bool by_key_pickup(const AmmoPickup &a, const AmmoPickup &b) { return a.key < b.key; }

static int type_index(const std::string &key)
{
  for (size_t i = 0; i < _aatTypes.size(); i++) if (_aatTypes[i].key == key) return (int)i;
  return -1;
}

// A field that must be there.
template<class T> static T field(const sol::table &t, const std::string &key, const char *strField)
{
  sol::optional<T> o = t[strField];
  if (!o) FatalError("ammo.lua: %s needs %s", key.c_str(), strField);
  return *o;
}

static void load(void)
{
  _aatTypes.clear();
  _aapPickups.clear();
  _aiHudOrder.clear();
  SE_LuaRandomSeed(1);
  sol::object result;
  if (!SE_LuaRunFile("ammo.lua", result) || result.get_type() != sol::type::table) {
    FatalError("ammo.lua could not be loaded (see the console)");
  }
  sol::table t = result.as<sol::table>();
  sol::optional<sol::table> types = t["types"], pickups = t["pickups"];
  if (!types || !pickups) FatalError("ammo.lua must return { types = {...}, pickups = {...} }");

  for (auto &&kv : *types) {
    AmmoType at;
    at.key = kv.first.as<std::string>();
    sol::table d = kv.second.as<sol::table>();
    sol::optional<int> id = d["id"];
    at.id = id ? *id : -1;
    at.max = field<int>(d, at.key, "max");
    at.value = field<int>(d, at.key, "value");
    at.label = field<std::string>(d, at.key, "name");
    sol::optional<std::string> icon = d["icon"];
    at.icon = icon ? *icon : "";
    sol::optional<int> pack = d["pack"];
    at.pack = pack ? *pack : at.max;
    at.old_count = at.old_max = at.old_pack = -1;
    sol::optional<sol::table> old = d["old_save"];
    if (old) {
      at.old_count = field<int>(*old, at.key, "count");
      at.old_max = field<int>(*old, at.key, "max");
    }
    sol::optional<int> oldPack = d["old_pack"];
    if (oldPack) at.old_pack = *oldPack;
    _aatTypes.push_back(at);
  }
  std::sort(_aatTypes.begin(), _aatTypes.end(), by_key_type);
  if (_aatTypes.size() > AMMO_MAX_TYPES) FatalError("ammo.lua defines more than %d ammo types", AMMO_MAX_TYPES);

  for (auto &&kv : *pickups) {
    AmmoPickup ap;
    ap.key = kv.first.as<std::string>();
    sol::table d = kv.second.as<sol::table>();
    sol::optional<int> id = d["id"];
    ap.id = id ? *id : -1;
    sol::optional<std::string> name = d["name"];
    ap.label = name ? *name : "";
    sol::optional<bool> per = d["per_pickup"];
    ap.per_pickup = per && *per;
    for (auto &&g : field<sol::table>(d, ap.key, "gives")) {
      const std::string type = g.first.as<std::string>();
      const int iType = type_index(type);
      if (iType < 0) FatalError("ammo.lua: %s gives unknown ammo type %s", ap.key.c_str(), type.c_str());
      ap.gives.push_back(std::make_pair(iType, g.second.as<int>()));
    }
    std::sort(ap.gives.begin(), ap.gives.end());
    if (!ap.per_pickup && ap.gives.size() != 1) FatalError("ammo.lua: %s must give exactly one type", ap.key.c_str());
    if (ap.per_pickup && ap.label.empty()) FatalError("ammo.lua: %s needs name", ap.key.c_str());
    _aapPickups.push_back(ap);
  }
  std::sort(_aapPickups.begin(), _aapPickups.end(), by_key_pickup);

  for (size_t i = 0; i < _aapPickups.size(); i++) {
    for (size_t j = 0; j < i; j++) {
      if (_aapPickups[i].id >= 0 && _aapPickups[i].id == _aapPickups[j].id) {
        FatalError("ammo.lua: %s and %s share id %d", _aapPickups[j].key.c_str(), _aapPickups[i].key.c_str(), _aapPickups[i].id);
      }
    }
  }

  sol::optional<sol::table> hud = t["hud_order"];
  if (hud) {
    for (size_t i = 1; i <= hud->size(); i++) {
      const std::string key = (*hud)[i].get<std::string>();
      const int iType = type_index(key);
      if (iType < 0) FatalError("ammo.lua: hud_order names unknown ammo type %s", key.c_str());
      _aiHudOrder.push_back(iType);
    }
  }

  // the checksum the network check compares between server and clients
  std::string strDump;
  char ach[64];
  for (size_t i = 0; i < _aatTypes.size(); i++) {
    const AmmoType &at = _aatTypes[i];
    snprintf(ach, sizeof(ach), "|%d|%d|%d|%d|%d|%d|%d|", at.id, at.max, at.value, at.pack, at.old_count, at.old_max, at.old_pack);
    strDump += "type|" + at.key + ach + at.label + "\n";
  }
  for (size_t i = 0; i < _aapPickups.size(); i++) {
    const AmmoPickup &ap = _aapPickups[i];
    snprintf(ach, sizeof(ach), "|%d|%d|", ap.id, (int)ap.per_pickup);
    strDump += "pickup|" + ap.key + ach + ap.label;
    for (size_t g = 0; g < ap.gives.size(); g++) {
      snprintf(ach, sizeof(ach), "|%d=%d", ap.gives[g].first, ap.gives[g].second);
      strDump += ach;
    }
    strDump += "\n";
  }
  ULONG ulCRC;
  CRC_Start(ulCRC);
  CRC_AddBlock(ulCRC, (UBYTE *)strDump.data(), (ULONG)strDump.size());
  CRC_Finish(ulCRC);
  SE_LuaAddCRC("Scripts\\Lua\\ammo", ulCRC);
  CPrintF("ammo.lua: %d types, %d pickups, CRC %08x\n", (int)_aatTypes.size(), (int)_aapPickups.size(), ulCRC);
}

void Ammo_Forget(void) { _bLoaded = false; }

void Ammo_Load(void)
{
  if (_bLoaded) return;
  _bLoaded = true;
  load();
}

int Ammo_TypeIndex(const std::string &key)
{
  Ammo_Load();
  return type_index(key);
}

const std::vector<int> &Ammo_HudOrder(void) { return _aiHudOrder; }

const std::vector<AmmoType> &Ammo_Types(void) { return _aatTypes; }

const AmmoPickup &Ammo_Pickup(int id)
{
  for (size_t i = 0; i < _aapPickups.size(); i++) if (_aapPickups[i].id == id) return _aapPickups[i];
  FatalError("ammo.lua has no pickup with id %d", id);
  return _aapPickups[0];
}
