#ifndef SE_INCL_AMMO_H
#define SE_INCL_AMMO_H
#ifdef PRAGMA_ONCE
  #pragma once
#endif

#include <string>
#include <vector>

// The ammo types and ammo pickups, from the game's `ammo.lua` (games/Sam1/ammo.lua,
// extended per game). Loaded once, with the same result on every machine; a
// checksum of it joins the network file check.

// The most ammo types ammo.lua may define (callers keep per-type arrays this long).
#define AMMO_MAX_TYPES 64

// A counter on the player.
struct AmmoType {
  std::string key;    // "shells"
  int id;             // the AMMO_* bit of the level markers' take-ammo masks
  int max;            // before the ammo-quantity setting
  int value;          // mana per unit
  std::string label;  // name, the pickup message (`name` is an ECC keyword)
  std::string icon;   // the HUD preset's texture key
  int pack;           // a new ammo pack's amount (`pack`, default max)
  // the properties this type had before it became data, for old saves and levels
  // (`old_save = { count, max }` in PlayerWeapons, `old_pack` in AmmoPack); -1 if none
  int old_count, old_max, old_pack;
};

// A level item, found by its AmmoItemType number.
struct AmmoPickup {
  std::string key;
  int id;
  std::string label;  // name, the message of a per_pickup pack
  // Legacy packs (backpack, serious pack): the amounts are multiplied by the
  // ammo-quantity setting when picked, and the pack is never refused. Other
  // pickups give one type, multiplied when they spawn, and are refused when full.
  bool per_pickup;
  std::vector<std::pair<int, int> > gives;   // (Ammo_Types() index, amount)
};

// Loads ammo.lua (once; FatalError when it is missing or wrong).
void Ammo_Load(void);
void Ammo_Forget(void);   // the next Ammo_Load reads ammo.lua again
// The index of type `key` in Ammo_Types(), -1 when there is none.
int Ammo_TypeIndex(const std::string &key);
// The types the HUD's ammo list shows, left to right (Ammo_Types() indices).
const std::vector<int> &Ammo_HudOrder(void);
// Sorted by key.
const std::vector<AmmoType> &Ammo_Types(void);
// The pickup with this id (FatalError when there is none).
const AmmoPickup &Ammo_Pickup(int id);

#endif
