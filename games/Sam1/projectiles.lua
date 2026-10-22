-- The player weapons' projectiles; the game's projectiles.lua changes what differs
-- (games/Sam1/TSE/projectiles.lua). Enemy projectiles are still built into the game.
--
-- Each number is a value, or { coop = ..., dm = ... } where the game modes differ:
--   speed, lift        launch speed forward and up (the grenade's speed comes from
--                      the grenade launcher's fire table); the flame adds the
--                      player's own speed
--   fly_time           seconds before it expires
--   damage             on a hit; range_damage, hot_spot, fall_off: its explosion
--   sound_range        how far enemies hear it
--   wait_after_death   how long the entity lingers after exploding
--   damage_max         (cannonball) the hit damage at full speed
-- A player's cannonball uses these; the level cannons keep their own numbers.
return {
  rocket = {
    speed = 30,
    fly_time = 30,
    damage = { coop = 100, dm = 75 },
    range_damage = { coop = 50, dm = 75 },
    hot_spot = 4,
    fall_off = 8,
    sound_range = 50,
    wait_after_death = 1.125,
  },
  grenade = {
    lift = 5,
    fly_time = 3,
    damage = 75,
    range_damage = 100,
    hot_spot = 4,
    fall_off = 8,
    sound_range = 50,
    wait_after_death = 0,
  },
  flame = { speed = 15, fly_time = 0.7, damage = 10, sound_range = 0, wait_after_death = 0.3 },
  laser = { speed = 120, fly_time = 4, damage = 20, sound_range = 0, wait_after_death = 0 },
  cannonball = { damage_max = 750, range_damage = 6.25, hot_spot = 2, fall_off = 16, fly_time = 10 },
}
