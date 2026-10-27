#ifndef SE_INCL_WEAPONS_H
#define SE_INCL_WEAPONS_H
#ifdef PRAGMA_ONCE
  #pragma once
#endif

#include <map>
#include <sol/forward.hpp>
#include <string>
#include <vector>

// The player's weapons, from the game's `weapons.lua` (games/Sam1/weapons.lua and
// the game's layer over it). Loaded once, after ammo.lua, with the same result on
// every machine; a checksum of it joins the network file check. Firing, models
// and animations stay in PlayerWeapons.es.
struct WeaponDef {
  std::string key;      // "single_shotgun"
  int id;               // WeaponType: saved in m_iCurrentWeapon and the available-weapons mask
  int item;             // WeaponItemType of its pickup, 0 when it has none
  std::string label;    // name, the pickup message (`name` is an ECC keyword)
  std::string message;  // Netricsa message sent on pickup in cooperative
  int ammo;             // Ammo_Types() index, -1 for none
  int min_ammo;         // ammo needed to select it
  int clip;             // >0: the colt clip (m_iColtBullets) is its ammo, of this size
  int start_ammo;       // the least ammo it comes with
  int start_mana;       // mana per unit of that ammo
  int upgrade;          // id given instead when it is picked up again, 0 for none
  bool starting;        // every player has it
  std::string icon;     // the HUD preset's texture key
  bool hud_row;         // shown in the weapon-change row
  // the view model's place (`view` in weapons.lua): angles h, p, b; position x, y, z;
  // fov; clip distance; and the firing source fx, fy, which projectiles start from
  bool has_view;
  float view[10];
  // `fire` in weapons.lua: the numbers its fire code reads by name (range, damage,
  // ...), each a value for cooperative and one for deathmatch
  std::map<std::string, std::pair<float, float> > fire;
  // fire.pattern: where pellets go, as x, y pairs
  std::vector<float> pattern;
  std::vector<int> out_of_ammo;   // ids tried, in order, when it runs dry
};

// A number from the data, or { coop = ..., dm = ... } where the game modes differ, as
// (cooperative, deathmatch); FatalError naming `strWhat` otherwise.
std::pair<float, float> Data_Number(const sol::object &o, const char *strWhat);

// Loads weapons.lua (once; FatalError when it is missing or wrong).
void Weapons_Load(void);
void Weapons_Forget(void);   // the next Weapons_Load reads weapons.lua again
// The weapon with this id, NULL when there is none.
const WeaponDef *Weapon_ById(int id);
// The weapon a pickup gives, NULL when there is none.
const WeaponDef *Weapon_ByItem(int item);
// A number from weapon `id`'s fire table, for cooperative or deathmatch;
// FatalError when the weapon or the number is missing.
float Weapon_Fire(int id, const char *strKey, bool bCooperative);
// Weapon `id`'s whole definition from weapons.lua (model, item, anims, body, fire
// steps ... that the data-driven weapon code reads); FALSE when there is none.
bool Weapon_Table(int id, sol::table &t);
// Weapon `id`'s pellet pattern (x, y pairs; FatalError when it has none).
float *Weapon_FirePattern(int id);
// The ids in cycling (and weapon-row) order.
const std::vector<int> &Weapons_Order(void);
// The position of `id` in Weapons_Order(), -1 when it isn't there.
int Weapons_OrderOf(int id);
// The number keys: slot i (from 1) is Weapons_Slots()[i-1], strongest first.
const std::vector<std::vector<int> > &Weapons_Slots(void);
// Bits (1<<(id-1)) of every weapon, and of the starting ones.
unsigned int Weapons_Mask(void);
unsigned int Weapons_StartMask(void);

#endif
