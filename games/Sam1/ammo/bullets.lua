-- The bullets ammo type and its pickup (fields: games/Sam1/ammo.lua).
return {
  type = {
    id = 0,
    max = 500,
    value = 10,
    name = "Bullets",
    icon = "abullets",
    old_pack = 11,
  },
  pickup = { id = 2, gives = { bullets = 50 } },
}
