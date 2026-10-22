-- The Second Encounter adds the chainsaw, flamer and sniper rifle, and has its own
-- ids, keys and fallbacks (see games/Sam1/weapons.lua).
local weapons = base_script()
local t = weapons.types

t.laser.id = 12
t.iron_cannon.id = 14
t.chainsaw = {
  icon = "wchainsaw",
  id = 10,
  item = 11,
  name = "'Bonecracker' P-LAH Chainsaw",
  message = "DataMP\\Messages\\Weapons\\chainsaw.txt",
}
t.flamer = {
  icon = "wflamer",
  id = 11,
  item = 9,
  name = "XOP Flamethrower",
  message = "DataMP\\Messages\\Weapons\\flamer.txt",
  ammo = "napalm",
  start_ammo = 50,
  start_mana = 15,
}
t.sniper = {
  icon = "wsniper",
  id = 13,
  item = 8,
  name = "RAPTOR 16mm Sniper",
  message = "DataMP\\Messages\\Weapons\\sniper.txt",
  ammo = "sniper_bullets",
  start_ammo = 15,
  start_mana = 10,
}

local basic = weapons.basic
for _, w in ipairs(basic) do
  t[w].out_of_ammo = basic
end
t.sniper.out_of_ammo = basic
t.iron_cannon.out_of_ammo = weapons.list({ "rocket_launcher", "grenade_launcher" }, basic)
t.rocket_launcher.out_of_ammo = weapons.list({ "rocket_launcher", "grenade_launcher" }, basic)
t.grenade_launcher.out_of_ammo = t.rocket_launcher.out_of_ammo
t.laser.out_of_ammo = weapons.list({ "laser", "flamer" }, basic)
t.flamer.out_of_ammo = t.laser.out_of_ammo
t.chainsaw.out_of_ammo = t.laser.out_of_ammo

weapons.slots = {
  { "chainsaw", "knife" },
  { "double_colt", "colt" },
  { "double_shotgun", "single_shotgun" },
  { "minigun", "tommygun" },
  { "rocket_launcher", "grenade_launcher" },
  { "flamer", "sniper" },
  { "laser" },
  { "iron_cannon" },
}

weapons.order = {
  "knife",
  "chainsaw",
  "colt",
  "double_colt",
  "single_shotgun",
  "double_shotgun",
  "tommygun",
  "minigun",
  "rocket_launcher",
  "grenade_launcher",
  "flamer",
  "sniper",
  "laser",
  "iron_cannon",
}

return weapons
