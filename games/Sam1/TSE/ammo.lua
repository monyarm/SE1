-- The Second Encounter adds napalm and sniper bullets (see games/Sam1/ammo.lua).
local ammo = base_script()

ammo.types.napalm = { id = 4, max = 500, value = 200, name = "Napalm" }
ammo.types.sniper_bullets = { id = 8, max = 50, value = 200, name = "Sniper bullets" }

ammo.pickups.napalm = { id = 10, gives = { napalm = 100 } }
ammo.pickups.sniper_bullets = { id = 11, gives = { sniper_bullets = 5 } }

return ammo
