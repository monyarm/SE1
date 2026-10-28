-- The rockets ammo type and its pickup (fields: games/Sam1/ammo.lua).
return {
  type = {
    id = 2,
    max = 50,
    value = 150,
    name = "Rockets",
    icon = "arockets",
    old_pack = 12,
  },
  pickup = { id = 3, gives = { rockets = 5 } },
}
