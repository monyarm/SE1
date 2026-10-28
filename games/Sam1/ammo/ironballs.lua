-- The ironballs ammo type and its pickup (fields: games/Sam1/ammo.lua).
return {
  type = {
    id = 7,
    max = 30,
    value = 700,
    name = "Cannonballs",
    icon = "aironball",
    old_pack = 16,
  },
  pickup = { id = 7, gives = { ironballs = 4 } },
}
