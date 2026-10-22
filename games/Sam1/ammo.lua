-- The ammo types and ammo pickups of the Serious Sam games; the game's own
-- ammo.lua extends this with base_script() (games/Sam1/TSE/ammo.lua).
--
-- Ammo types are the counters on the player:
--   id     the type's number in the level markers' take-ammo masks (AMMO_*)
--   max    the most a player can carry, before the ammo-quantity setting
--   value  mana per unit picked up
--   name   the pickup message
--   icon   the HUD preset's texture key
--   pack   a new ammo pack's amount (default: max)
--   old_save, old_pack: the property numbers this type had in PlayerWeapons (count,
--          max) and AmmoPack before ammo became data, so old saves and levels load;
--          new types leave them out
-- Pickups are the level items, found by `id`, their AmmoItemType number in level
-- files. Each gives one type, multiplied by the ammo-quantity setting when it
-- spawns, and is refused when the player is full. `per_pickup` marks the two
-- legacy packs, which give several types, are multiplied when picked and never
-- refused; `name` is their message.
-- New entries can leave `id` out; they can't be placed in old-format levels.
local ammo = {}

ammo.types = {
  bullets = {
    id = 0,
    max = 500,
    value = 10,
    name = "Bullets",
    icon = "abullets",
    old_save = { count = 40, max = 41 },
    old_pack = 11,
  },
  shells = {
    id = 1,
    max = 100,
    value = 70,
    name = "Shells",
    icon = "ashells",
    old_save = { count = 42, max = 43 },
    old_pack = 10,
  },
  rockets = {
    id = 2,
    max = 50,
    value = 150,
    name = "Rockets",
    icon = "arockets",
    old_save = { count = 44, max = 45 },
    old_pack = 12,
  },
  grenades = {
    id = 3,
    max = 50,
    value = 150,
    name = "Grenades",
    icon = "agrenades",
    old_save = { count = 46, max = 47 },
    old_pack = 13,
  },
  electricity = {
    id = 5,
    max = 400,
    value = 250,
    name = "Cells",
    icon = "aelectricity",
    old_save = { count = 50, max = 51 },
    old_pack = 15,
  },
  ironballs = {
    id = 7,
    max = 30,
    value = 700,
    name = "Cannonballs",
    icon = "aironball",
    old_save = { count = 52, max = 53 },
    old_pack = 16,
  },
}

ammo.pickups = {
  shells = { id = 1, gives = { shells = 10 } },
  bullets = { id = 2, gives = { bullets = 50 } },
  rockets = { id = 3, gives = { rockets = 5 } },
  grenades = { id = 4, gives = { grenades = 5 } },
  electricity = { id = 5, gives = { electricity = 50 } },
  ironballs = { id = 7, gives = { ironballs = 4 } },
  serious_pack = {
    id = 8,
    name = "All Ammo",
    per_pickup = true,
    gives = { shells = 100, bullets = 500, grenades = 50, rockets = 50, electricity = 400, ironballs = 30 },
  },
  backpack = {
    id = 9,
    name = "Ammo pack",
    per_pickup = true,
    gives = { shells = 20, bullets = 200, rockets = 5 },
  },
}

-- the HUD's ammo list, left to right
ammo.hud_order = { "shells", "bullets", "rockets", "grenades", "electricity", "ironballs" }

return ammo
