-- The grenades ammo type and its pickup (fields: games/Sam1/ammo.lua).
return {
  type = {
    id = 3,
    max = 50,
    value = 150,
    name = "Grenades",
    icon = "agrenades",
    old_pack = 13,
  },
  pickup = { id = 4, gives = { grenades = 5 } },
}
