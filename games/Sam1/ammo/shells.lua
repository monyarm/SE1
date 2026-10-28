-- The shells ammo type and its pickup (fields: games/Sam1/ammo.lua).
return {
  type = {
    id = 1,
    max = 100,
    value = 70,
    name = "Shells",
    icon = "ashells",
    old_pack = 10,
  },
  pickup = { id = 1, gives = { shells = 10 } },
}
