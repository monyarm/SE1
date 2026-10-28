-- The Serious Sam weapons. Each is a file of its own, weapons/<name>.lua, in any
-- layer: the ones both games share are here (games/Sam1/weapons/), and each game's
-- layer adds its own and changes the ones that differ (super() gives the version
-- below). A layer's weapons/<name>.lua that returns false takes the weapon out. This
-- file holds what spans weapons, and each game's weapons.lua sets the slots, order
-- and out-of-ammo lists (games/Sam1/TFE/weapons.lua, games/Sam1/TSE/weapons.lua).
--
-- A weapon (weapons/<name>.lua, in `types` by name):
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
--   icon         the HUD preset's texture key; hud_row = false keeps it out of the
--                weapon-change row (the double colt shares the colt's icon)
--   out_of_ammo  the weapons tried, in order, when it runs dry
--   The rest describes the weapon in full (Sources/Entities/Common/WeaponData.h):
--   model        the view model by path, its texture/reflection/specular/bump and
--                `attachments` ({ at = the model's attachment number, ... }, nested);
--                model.second is a second view model (mirror, follow: it shares the
--                first's animations, setup, flare)
--   flare        the muzzle flare's attachment path and size
--   anims        animation names: setup, idle, boring (one at random; boring_either:
--                on either model), bring_up, put_down
--   third_person the model on the player's body (at = the body's attachment), its
--                flare path, spin_part, and an optional second item
--   body         the body stance: colt, shotgun or minigun
--   draw, barrels, spin_part, single_shot, change_after_stop: a charged weapon's
--                drawn-back view model; barrels fired in turn; the barrels a spinning
--                weapon turns; one shot per press; change weapon after stop_steps
--   *_steps      lists of steps: fire_steps (a shot, repeated while fire is held),
--                start_steps / stop_steps (a held burst's start and end),
--                reload_steps, bring_up_steps / put_down_steps / ready_steps, and a
--                spinning weapon's spin_up_steps, spin_steps, burst_*_steps,
--                shot_steps, smoke_steps, spin_down_steps. A step is a table with one
--                kind (anim, sound, bullets, projectile, eject, wait, ...; see
--                WeaponData.cpp RunListStep) and may carry when (diving, dry, zoomed,
--                unzoomed, clip_empty, clip_full) and if_ammo
--   view         the view model's angles (h, p, b), position (x, y, z), fov and clip
--                distance, and the firing source (fx, fy) its shots start from
--   fire         the numbers its fire code reads: range and damage; melee wide and
--                thickness; pellets, stretch and jitter; machine-gun jitter and bullet
--                size; the sniper's imprecision and zoomed_* values. Each is a number
--                or { coop = ..., dm = ... } (cooperative and deathmatch). Damage of
--                the chainsaw is per second. Delays in seconds: shell_delay (until the
--                shell is ejected), refire, fire_delay, start_delay; pattern: the
--                pellets' x, y pairs.
--   zoom         the scope's fovs, unzoomed first (the use key zooms in; zoom keys step
--                through the rest)
--   cut_shake    { scale = ... }: how much the view shakes while the weapon cuts
-- `slots` are the controls' ctl_bSelectWeapon[n] (strongest first; pressing it
-- again flips between them), which each game's default controls bind to keys, and
-- `order` is the next/previous weapon order and the weapon row's.
-- New weapons need an id from 1 to 30 and, for now, firing code.
local weapons = {}

weapons.types = items("weapons")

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
