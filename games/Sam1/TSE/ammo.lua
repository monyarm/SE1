-- The Second Encounter adds napalm and sniper bullets (see games/Sam1/ammo.lua).
local ammo = base_script()

ammo.types.napalm = {
  id = 4,
  max = 500,
  value = 200,
  name = "Napalm",
  icon = "anapalm",
  old_save = { count = 48, max = 49 },
  old_pack = 14,
}
ammo.types.sniper_bullets = {
  id = 8,
  max = 50,
  value = 200,
  name = "Sniper bullets",
  icon = "asniperbullets",
  old_save = { count = 54, max = 55 },
  old_pack = 17,
}

ammo.pickups.napalm = { id = 10, gives = { napalm = 100 } }
ammo.pickups.sniper_bullets = { id = 11, gives = { sniper_bullets = 5 } }
ammo.hud_order =
  { "shells", "bullets", "rockets", "grenades", "napalm", "sniper_bullets", "electricity", "ironballs" }

return ammo
