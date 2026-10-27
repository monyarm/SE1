#include "Entities/StdH/StdH.h"
#include <Engine/Base/CRC.h>
#include <Engine/Script/Se1Lua.h>
#include <sol/sol.hpp>
#include <map>
#include "Entities/Common/Weapons.h"
#include "Entities/Common/Projectiles.h"

// projectile -> number -> (cooperative, deathmatch); std::map keeps the checksum's order fixed
static std::map<std::string, std::map<std::string, std::pair<float, float> > > _mapProjectiles;
static bool _bLoaded = false;

static void load(void)
{
  _mapProjectiles.clear();
  SE_LuaRandomSeed(1);
  sol::object result;
  if (!SE_LuaRunFile("projectiles.lua", result) || result.get_type() != sol::type::table) {
    FatalError("projectiles.lua could not be loaded (see the console)");
  }
  for (auto &&kv : result.as<sol::table>()) {
    const std::string strName = kv.first.as<std::string>();
    for (auto &&nv : kv.second.as<sol::table>()) {
      const std::string strKey = nv.first.as<std::string>();
      _mapProjectiles[strName][strKey] = Data_Number(nv.second, ("projectiles.lua: " + strName + "." + strKey).c_str());
    }
  }
  std::string strDump;
  char ach[96];
  for (auto &p : _mapProjectiles) {
    for (auto &n : p.second) {
      snprintf(ach, sizeof(ach), "=%.9g/%.9g\n", n.second.first, n.second.second);
      strDump += p.first + "." + n.first + ach;
    }
  }
  ULONG ulCRC;
  CRC_Start(ulCRC);
  CRC_AddBlock(ulCRC, (UBYTE *)strDump.data(), (ULONG)strDump.size());
  CRC_Finish(ulCRC);
  SE_LuaAddCRC("Scripts\\Lua\\projectiles", ulCRC);
  CPrintF("projectiles.lua: %d projectiles, CRC %08x\n", (int)_mapProjectiles.size(), ulCRC);
}

void Projectiles_Forget(void) { _bLoaded = false; }

void Projectiles_Load(void)
{
  if (!_bLoaded) { _bLoaded = true; load(); }
}

float Projectile_Number(const char *strProjectile, const char *strKey, bool bCooperative)
{
  Projectiles_Load();
  auto itP = _mapProjectiles.find(strProjectile);
  if (itP == _mapProjectiles.end()) FatalError("projectiles.lua has no %s", strProjectile);
  auto itN = itP->second.find(strKey);
  if (itN == itP->second.end()) FatalError("projectiles.lua: %s needs %s", strProjectile, strKey);
  return bCooperative ? itN->second.first : itN->second.second;
}
