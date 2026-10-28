-- The Second Encounter adds the chainsaw, flamer and sniper rifle, and has its own
-- ids, keys and fallbacks (see games/Sam1/weapons.lua).
local weapons = super()
local t = weapons.types

-- TSE's double shotgun, tommygun and cannon are heard further away (the cannon's shot
-- further still in deathmatch)
for _, w in ipairs({ "double_shotgun", "tommygun", "iron_cannon", "minigun" }) do
  for _, list in ipairs({ "start_steps", "fire_steps", "stop_steps", "spin_up_steps", "burst_end_steps" }) do
    for _, step in ipairs(t[w][list] or {}) do
      if step.params then
        if step.power_volume then
          step.params = { coop = { 100, 25, 2, 1 }, dm = { 150, 30, 2, 1 } }
        else
          step.params[1], step.params[2] = 50, 5
        end
      end
    end
  end
end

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
