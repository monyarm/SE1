-- The Second Encounter's ammo list: it adds napalm and sniper bullets (ammo/).
local ammo = super()

ammo.hud_order =
  { "shells", "bullets", "rockets", "grenades", "napalm", "sniper_bullets", "electricity", "ironballs" }

return ammo
