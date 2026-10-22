-- The First Encounter's weapon ids, keys and fallbacks (see games/Sam1/weapons.lua).
local weapons = base_script()
local t = weapons.types

t.laser.id = 14
t.iron_cannon.id = 16

local basic = weapons.basic
for _, w in ipairs(basic) do
  t[w].out_of_ammo = basic
end
t.iron_cannon.out_of_ammo = weapons.list({ "rocket_launcher", "grenade_launcher" }, basic)
t.rocket_launcher.out_of_ammo = weapons.list({ "rocket_launcher", "grenade_launcher" }, basic)
t.grenade_launcher.out_of_ammo = t.rocket_launcher.out_of_ammo
t.laser.out_of_ammo = weapons.list({ "laser" }, basic)

weapons.slots = {
  { "knife" },
  { "double_colt", "colt" },
  { "double_shotgun", "single_shotgun" },
  { "minigun", "tommygun" },
  { "rocket_launcher" },
  { "grenade_launcher" },
  {},
  { "laser" },
  { "iron_cannon" },
}

weapons.order = {
  "knife",
  "colt",
  "double_colt",
  "single_shotgun",
  "double_shotgun",
  "tommygun",
  "minigun",
  "rocket_launcher",
  "grenade_launcher",
  "laser",
  "iron_cannon",
}

return weapons
