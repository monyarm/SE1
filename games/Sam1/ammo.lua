-- The ammo types and ammo pickups of the Serious Sam games. Each is ammo/<name>.lua
-- in any layer, returning { type = ..., pickup = ... } (a pack that gives several
-- types has only `pickup`); a layer's file that returns false takes it out. The
-- game's own ammo.lua sets the HUD's list (games/Sam1/TSE/ammo.lua).
--
-- Ammo types are the counters on the player:
--   id     the type's number in the level markers' take-ammo masks (AMMO_*)
--   max    the most a player can carry, before the ammo-quantity setting
--   value  mana per unit picked up
--   name   the pickup message
--   icon   the HUD preset's texture key
--   pack   a new ammo pack's amount (default: max)
--   old_pack: the property number this type had in AmmoPack before ammo became
--          data, so old levels load; new types leave it out
-- Pickups are the level items, found by `id`, their AmmoItemType number in level
-- files. Each gives one type, multiplied by the ammo-quantity setting when it
-- spawns, and is refused when the player is full. `per_pickup` marks the two
-- legacy packs, which give several types, are multiplied when picked and never
-- refused; `name` is their message.
-- New entries can leave `id` out; they can't be placed in old-format levels.
local ammo = {}

ammo.types, ammo.pickups = {}, {}
for name, a in pairs(items("ammo")) do
  ammo.types[name] = a.type
  ammo.pickups[name] = a.pickup
end

-- the HUD's ammo list, left to right
ammo.hud_order = { "shells", "bullets", "rockets", "grenades", "electricity", "ironballs" }

return ammo
