-- The Second Encounter's sniper bullets (fields: games/Sam1/ammo.lua).
return {
  type = {
    id = 8,
    max = 50,
    value = 200,
    name = "Sniper bullets",
    icon = "asniperbullets",
    old_pack = 17,
  },
  pickup = { id = 11, gives = { sniper_bullets = 5 } },
}
