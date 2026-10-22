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

// A counter on the player.
struct AmmoType {
  std::string key;    // "shells"
  int id;             // the AMMO_* bit of the level markers' take-ammo masks
  int max;            // before the ammo-quantity setting
  int value;          // mana per unit
  std::string label;  // name, the pickup message (`name` is an ECC keyword)
  int stored;         // index in the caller's list of stored types (Ammo_Load)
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

// Loads ammo.lua (once; FatalError when it is missing or wrong). `astrStored`
// lists the types the caller has properties for; every type must be one of them.
void Ammo_Load(const char *const *astrStored, int ctStored);
// Sorted by key.
const std::vector<AmmoType> &Ammo_Types(void);
// The pickup with this id (FatalError when there is none).
const AmmoPickup &Ammo_Pickup(int id);

#endif
