-- The Serious Sam weapons both games share; each game's weapons.lua adds its own,
-- the ids that differ, and the slots, order and out-of-ammo lists
-- (games/Sam1/TFE/weapons.lua, games/Sam1/TSE/weapons.lua).
--
-- A weapon (in `types`, keyed by name):
--   id           its WeaponType, saved in savegames and level markers' weapon masks
--   item         its pickup's WeaponItemType (level files store it)
--   name         the pickup message; message: the Netricsa message (cooperative)
--   ammo         the ammo type (ammo.lua) it fires; none means it never runs dry
--   min_ammo     ammo needed to select it (default 1)
--   clip         its ammo is the colt clip, of this size
--   start_ammo   the least ammo it comes with (more when a marker asks for a ratio)
--   start_mana   mana per unit of that ammo (default: the ammo type's value)
--   upgrade      the weapon given instead when it is picked up again
--   starting     every player has it
--   out_of_ammo  the weapons tried, in order, when it runs dry
-- `slots` are the number keys (strongest first; the key flips between them) and
-- `order` is the next/previous weapon order and the weapon row's.
-- New weapons need an id from 1 to 30 and, for now, firing code.
local weapons = {}

weapons.types = {
  knife = { id = 1, starting = true },
  colt = {
    id = 2,
    item = 1,
    name = "Shofield .45 w/ TMAR",
    message = "Data\\Messages\\Weapons\\colt.txt",
    clip = 6,
    starting = true,
    upgrade = "double_colt",
  },
  double_colt = { id = 3, clip = 6 },
  single_shotgun = {
    id = 4,
    item = 2,
    name = "12 Gauge Pump Action Shotgun",
    message = "Data\\Messages\\Weapons\\singleshotgun.txt",
    ammo = "shells",
    start_ammo = 10,
  },
  double_shotgun = {
    id = 5,
    item = 3,
    name = "Double Barrel Coach Gun",
    message = "Data\\Messages\\Weapons\\doubleshotgun.txt",
    ammo = "shells",
    min_ammo = 2,
    start_ammo = 20,
  },
  tommygun = {
    id = 6,
    item = 4,
    name = "M1-A2 Tommygun",
    message = "Data\\Messages\\Weapons\\tommygun.txt",
    ammo = "bullets",
    start_ammo = 50,
  },
  minigun = {
    id = 7,
    item = 5,
    name = "XM214-A Minigun",
    message = "Data\\Messages\\Weapons\\minigun.txt",
    ammo = "bullets",
    start_ammo = 100,
  },
  rocket_launcher = {
    id = 8,
    item = 6,
    name = "XPML21 Rocket Launcher",
    message = "Data\\Messages\\Weapons\\rocketlauncher.txt",
    ammo = "rockets",
    start_ammo = 5,
  },
  grenade_launcher = {
    id = 9,
    item = 7,
    name = "MKIII Grenade Launcher",
    message = "Data\\Messages\\Weapons\\grenadelauncher.txt",
    ammo = "grenades",
    start_ammo = 5,
    start_mana = 100,
  },
  laser = {
    item = 10,
    name = "XL2 Lasergun",
    message = "Data\\Messages\\Weapons\\laser.txt",
    ammo = "electricity",
    start_ammo = 50,
    start_mana = 15,
  },
  iron_cannon = {
    item = 12,
    name = "SBC Cannon",
    message = "Data\\Messages\\Weapons\\cannon.txt",
    ammo = "ironballs",
    start_ammo = 1,
  },
}

-- `first`, then `rest`: for out-of-ammo lists
function weapons.list(first, rest)
  local l = {}
  for _, w in ipairs(first) do
    l[#l + 1] = w
  end
  for _, w in ipairs(rest or {}) do
    l[#l + 1] = w
  end
  return l
end

-- what the bullet and shell weapons fall back to
weapons.basic = { "minigun", "tommygun", "double_shotgun", "single_shotgun", "double_colt", "colt", "knife" }

return weapons
