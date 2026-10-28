-- The electricity ammo type and its pickup (fields: games/Sam1/ammo.lua).
return {
  type = {
    id = 5,
    max = 400,
    value = 250,
    name = "Cells",
    icon = "aelectricity",
    old_pack = 15,
  },
  pickup = { id = 5, gives = { electricity = 50 } },
}
