-- Serious Sam's effects (see games/base/rumble.lua): weapons, pickups, the player's
-- wounds and moves. Weapons name theirs in their steps (`ifeel = ...`).
local r = super()

local function set(names, low, high, ms)
  for _, name in ipairs(names) do
    r[name] = { low = low, high = high, ms = ms }
  end
end

-- weapons
set({ "Knife_back", "Colt_reload" }, 0.1, 0.3, 60)
set({ "Colt_fire", "Laser_fire", "Tommygun_fire", "Minigun_fire" }, 0.2, 0.5, 60)
set({ "Snglshotgun_fire", "SniperFire" }, 0.5, 0.7, 120)
set({ "Dblshotgun_fire", "Gnadelauncher", "Rocketlauncher_fire" }, 0.7, 0.8, 160)
set({ "Canon" }, 1, 1, 300)
set({ "Canon_prepare", "Minigun_rotateup", "Minigun_rotatedown" }, 0.1, 0.2, 200)
set({ "Minigun_rotate", "ChainsawIdle", "FlamethrowerFire" }, 0.15, 0.3, 120)
set({ "ChainsawBeginFire", "ChainsawFire" }, 0.4, 0.6, 150)
set({ "ChainsawEnd", "FlamethrowerStart", "FlamethrowerStop", "SniperZoom" }, 0.1, 0.2, 80)
set({ "SeriousBombBlow" }, 1, 1, 800)

-- pickups
set({ "PU_Ammo", "PU_Key", "PU_Weapon", "PU_HealthPill", "PU_ArmourShard" }, 0, 0.3, 60)
set(
  { "PU_HealthSmall", "PU_HealthMedium", "PU_ArmourSmall", "PU_ArmourMedium", "PU_ArmourHelm" },
  0.1,
  0.4,
  100
)
set({ "PU_HealthLarge", "PU_HealthSuper", "PU_ArmourStrong", "PU_ArmourSuper" }, 0.3, 0.5, 200)
set({ "PU_Invulnerability", "PU_SeriousBomb", "PU_FastShoes" }, 0.4, 0.6, 300)

-- the player
set({ "WoundWeak" }, 0.3, 0.3, 100)
set({ "WoundMedium" }, 0.6, 0.5, 180)
set({ "WoundStrong" }, 1, 0.8, 300)
set({ "WoundWater", "DiveIn" }, 0.2, 0.1, 150)
set({ "Death", "DeathWater" }, 1, 1, 700)
set({ "Jump" }, 0, 0.15, 40)
set({ "Land" }, 0.3, 0.2, 70)

return r
