-- The Second Encounter adds the chainsaw, flamer and sniper rifle, and has its own
-- ids, keys and fallbacks (see games/Sam1/weapons.lua).
local weapons = base_script()
local t = weapons.types

t.laser.id = 12
t.iron_cannon.id = 14
-- TSE moved the cannon's view model
t.iron_cannon.fire.size = 3
for _, step in ipairs(t.iron_cannon.fire_steps) do
  if step.class == "cannonball" then
    step.size = "size" -- TSE cannonballs have a size
  end
end
t.iron_cannon.view =
  { h = 2.5, p = 6, b = 0, x = 0.17, y = -0.3, z = -0.625, fov = 50, clip = 0.1, fx = 0.25, fy = -0.5 }
t.chainsaw = {
  model = {
    model = "ModelsMP\\Weapons\\Chainsaw\\Chainsaw.mdl",
    texture = "Models\\Weapons\\Hand.tex",
    attachments = {
      { -- body
        at = 0,
        model = "ModelsMP\\Weapons\\Chainsaw\\Body.mdl",
        texture = "ModelsMP\\Weapons\\Chainsaw\\Body.tex",
        reflection = "Models\\ReflectionTextures\\LightMetal01.tex",
        specular = "Models\\SpecularTextures\\Medium.tex",
      },
      { -- blade
        at = 1,
        model = "ModelsMP\\Weapons\\Chainsaw\\Blade.mdl",
        texture = "ModelsMP\\Weapons\\Chainsaw\\Blade.tex",
        reflection = "Models\\ReflectionTextures\\LightMetal01.tex",
        specular = "Models\\SpecularTextures\\Medium.tex",
        attachments = {
          {
            at = 0,
            model = "ModelsMP\\Weapons\\Chainsaw\\Teeth.mdl",
            texture = "ModelsMP\\Weapons\\Chainsaw\\Teeth.tex",
          },
        },
      },
    },
  },
  anims = {
    idle = "WAIT1",
    boring = { "WAIT2", "WAIT3", "WAIT4" },
    bring_up = "ACTIVATE",
    put_down = "DEACTIVATE",
  },
  third_person = {
    at = 10, -- the body's minigun attachment
    model = "ModelsMP\\Weapons\\Chainsaw\\ChainsawForPlayer.mdl",
    texture = "ModelsMP\\Weapons\\Chainsaw\\Body.tex",
    attachments = {
      { -- body
        at = 0,
        model = "ModelsMP\\Weapons\\Chainsaw\\BodyForPlayer.mdl",
        texture = "ModelsMP\\Weapons\\Chainsaw\\Body.tex",
        reflection = "Models\\ReflectionTextures\\BWRiples02.tex",
        specular = "Models\\SpecularTextures\\Medium.tex",
      },
      { -- blade
        at = 1,
        model = "ModelsMP\\Weapons\\Chainsaw\\Blade.mdl",
        texture = "ModelsMP\\Weapons\\Chainsaw\\Blade.tex",
        reflection = "Models\\ReflectionTextures\\LightMetal01.tex",
        specular = "Models\\SpecularTextures\\Medium.tex",
        attachments = {
          {
            at = 0,
            model = "ModelsMP\\Weapons\\Chainsaw\\Teeth.mdl",
            texture = "ModelsMP\\Weapons\\Chainsaw\\Teeth.tex",
          },
        },
      },
    },
  },
  body = "minigun",
  -- the engine runs on the ambient channel while the chainsaw is out
  bring_up_steps = {
    { channel = "ambient", params = { 30, 3, 1, 1 } },
    { sound = "ModelsMP\\Weapons\\Chainsaw\\Sounds\\BringUp.wav", channel = "ambient", loop = true },
  },
  ready_steps = {
    { channel = "ambient", params = { 30, 3, 1, 1 } },
    {
      sound = "ModelsMP\\Weapons\\Chainsaw\\Sounds\\Idle.wav",
      channel = "ambient",
      loop = true,
      smooth = true,
    },
    { ifeel = "ChainsawIdle" },
  },
  put_down_steps = {
    { sound = "ModelsMP\\Weapons\\Chainsaw\\Sounds\\BringDown.wav", channel = "ambient", smooth = true },
    { ifeel_stop = "ChainsawIdle" },
  },
  start_steps = {
    {
      sound = "ModelsMP\\Weapons\\Chainsaw\\Sounds\\BeginFire.wav",
      channel = "weapon0",
      params = { 50, 5, 1.5, 1 },
    },
    { ifeel = "ChainsawBeginFire" },
    { anim = "WAIT2FIRE" }, -- down to cutting height
    { wait_anim = "WAIT2FIRE", minus = 0.05 },
    { body_anim = "MINIGUN_FIRELONG" },
    { third_anim = "ROTATE", part = { 1, 0 }, loop = true, no_restart = true }, -- the teeth
    { channel = "ambient", params = { 30, 3, 0.5, 1 } }, -- the engine quieter
    {
      sound = "ModelsMP\\Weapons\\Chainsaw\\Sounds\\Fire.wav",
      channel = "weapon0",
      loop = true,
      smooth = true,
    },
    { ifeel_stop = "ChainsawIdle" },
    { ifeel = "ChainsawFire" },
    { anim = "FIRE", loop = true, no_restart = true },
    { part_anim = "ROTATE", part = { 1, 0 }, loop = true },
  },
  fire_steps = {
    { wait = 0.05 },
    { melee = "chainsaw", scale = 0.05 }, -- damage is per second
  },
  stop_steps = {
    { sound = "ModelsMP\\Weapons\\Chainsaw\\Sounds\\EndFire.wav", channel = "weapon0", smooth = true },
    { ifeel_stop = "ChainsawFire" },
    { ifeel = "ChainsawEnd" },
    { ifeel = "ChainsawIdle" },
    { channel = "ambient", params = { 30, 3, 1, 1 } },
    { anim = "FIRE2WAIT" },
    { wait_anim = "FIRE2WAIT" },
    { part_anim = "DEFAULT", part = { 1, 0 } },
    { third_anim = "DEFAULT", part = { 1, 0 } },
  },
  fire = { range = 3, wide = 2, thickness = 1, damage = { coop = 200, dm = 250 } },
  cut_shake = { scale = 0.35 },
  view = { h = 5, p = 6, b = -1, x = 0.125, y = -0.29, z = -0.405, fov = 73.5, clip = 0.1, fx = 0, fy = 0 },
  icon = "wchainsaw",
  id = 10,
  item = 11,
  name = "'Bonecracker' P-LAH Chainsaw",
  message = "DataMP\\Messages\\Weapons\\chainsaw.txt",
}
t.flamer = {
  model = {
    model = "ModelsMP\\Weapons\\Flamer\\Flamer.mdl",
    texture = "Models\\Weapons\\Hand.tex",
    attachments = {
      { -- body
        at = 0,
        model = "ModelsMP\\Weapons\\Flamer\\Body.mdl",
        texture = "ModelsMP\\Weapons\\Flamer\\Body.tex",
        reflection = "Models\\ReflectionTextures\\LightMetal01.tex",
        specular = "Models\\SpecularTextures\\Medium.tex",
      },
      { -- fuel reservoir
        at = 1,
        model = "ModelsMP\\Weapons\\Flamer\\FuelReservoir.mdl",
        texture = "ModelsMP\\Weapons\\Flamer\\FuelReservoir.tex",
        reflection = "Models\\ReflectionTextures\\LightMetal01.tex",
        specular = "Models\\SpecularTextures\\Medium.tex",
      },
      { -- pilot flame
        at = 2,
        model = "ModelsMP\\Weapons\\Flamer\\Flame.mdl",
        texture = "ModelsMP\\Effects\\Flame\\Flame.tex",
      },
    },
  },
  anims = {
    idle = "WAIT01",
    boring = { "WAIT02", "WAIT03", "WAIT04", "WAIT05" },
    bring_up = "ACTIVATE",
    put_down = "DEACTIVATE",
  },
  third_person = {
    at = 5, -- the body's flamer attachment
    model = "ModelsMP\\Weapons\\Flamer\\FlamerItem.mdl",
    texture = "ModelsMP\\Weapons\\Flamer\\Body.tex",
    attachments = {
      { -- body
        at = 0,
        model = "ModelsMP\\Weapons\\Flamer\\Body.mdl",
        texture = "ModelsMP\\Weapons\\Flamer\\Body.tex",
        reflection = "Models\\ReflectionTextures\\BWRiples02.tex",
        specular = "Models\\SpecularTextures\\Medium.tex",
      },
      { -- fuel reservoir
        at = 1,
        model = "ModelsMP\\Weapons\\Flamer\\FuelReservoir.mdl",
        texture = "ModelsMP\\Weapons\\Flamer\\FuelReservoir.tex",
        reflection = "Models\\ReflectionTextures\\LightMetal01.tex",
        specular = "Models\\SpecularTextures\\Medium.tex",
      },
      { -- pilot flame
        at = 2,
        model = "ModelsMP\\Weapons\\Flamer\\Flame.mdl",
        texture = "ModelsMP\\Effects\\Flame\\Flame.tex",
      },
    },
  },
  body = "shotgun",
  -- a stream of linked flames while fire is held; out of fuel, it changes weapon only
  -- after the stream has stopped
  change_after_stop = true,
  start_steps = {
    { flame_times = "start" },
    { anim = "FIRESTART" },
    { wait_anim = "FIRESTART" },
    {
      sound = "ModelsMP\\Weapons\\Flamer\\Sounds\\Fire.wav",
      channel = "weapon0",
      params = { 50, 5, 2, 0.31 },
      loop = true,
    },
    { ifeel = "FlamethrowerFire" },
    {
      sound = "ModelsMP\\Weapons\\Flamer\\Sounds\\Start.wav",
      channel = "weapon2",
      params = { 50, 5, 2, 0.3 },
    },
    { ifeel = "FlamethrowerStart" },
    { projectile = "Flame", offset = { 0, 0, -0.15 }, chain = true },
    { ammo = 1 },
    { wait = "start_delay" },
  },
  fire_steps = {
    { projectile = "Flame", offset = { 0, 0, -0.15 }, chain = true },
    { ammo = 1 },
    { range_sound = 30 },
    { wait = "refire" },
  },
  stop_steps = {
    { flame_times = "stop" },
    { sound = "ModelsMP\\Weapons\\Flamer\\Sounds\\Stop.wav", channel = "weapon0", smooth = true },
    { ifeel_stop = "FlamethrowerFire" },
    { ifeel = "FlamethrowerStop" },
    { projectile = "Flame", offset = { 0, 0, -0.15 }, chain = true },
    { flame_unlink = true },
    { anim = "FIREEND" },
    { wait_anim = "FIREEND" },
  },
  fire = { start_delay = 0.05, refire = 0.1 },
  view = {
    h = 4.6,
    p = 2.8,
    b = 0,
    x = 0.204,
    y = -0.306,
    z = -0.57,
    fov = 50,
    clip = 0.1,
    fx = 0.05,
    fy = 0.03,
  },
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
  model = {
    model = "ModelsMP\\Weapons\\Sniper\\Sniper.mdl",
    texture = "ModelsMP\\Weapons\\Sniper\\Body.tex",
    attachments = {
      {
        at = 0,
        model = "ModelsMP\\Weapons\\Sniper\\Body.mdl",
        texture = "ModelsMP\\Weapons\\Sniper\\Body.tex",
        reflection = "Models\\ReflectionTextures\\LightMetal01.tex",
        specular = "Models\\SpecularTextures\\Medium.tex",
        attachments = {
          {
            at = 0,
            model = "Models\\Effects\\Weapons\\Flare01\\Flare.mdl",
            texture = "Models\\Effects\\Weapons\\Flare01\\Flare.tex",
          },
        },
      },
    },
  },
  flare = { path = { 0, 0 }, size = 0.5 },
  anims = { idle = "WAIT01", boring = { "WAIT01" }, bring_up = "ACTIVATE", put_down = "DEACTIVATE" },
  third_person = {
    at = 5, -- the body's flamer attachment holds the sniper too
    model = "ModelsMP\\Weapons\\Sniper\\Sniper.mdl",
    texture = "ModelsMP\\Weapons\\Sniper\\Body.tex",
    attachments = {
      {
        at = 0,
        model = "ModelsMP\\Weapons\\Sniper\\Body.mdl",
        texture = "ModelsMP\\Weapons\\Sniper\\Body.tex",
        reflection = "Models\\ReflectionTextures\\LightMetal01.tex",
        specular = "Models\\SpecularTextures\\Medium.tex",
        attachments = {
          {
            at = 0,
            model = "Models\\Effects\\Weapons\\Flare02\\Flare.mdl",
            texture = "Models\\Effects\\Weapons\\Flare02\\Flare.tex",
          },
        },
      },
    },
    flare = { 0, 0 },
  },
  body = "shotgun",
  fire_steps = {
    { bullets = true }, -- zoomed: from the view's centre, with the zoomed_* numbers
    { range_sound = 50 },
    { ammo = 1 },
    { flare = true, when = "unzoomed" },
    { light = 4 },
    {
      sound = "ModelsMP\\Weapons\\Sniper\\Sounds\\Fire.wav",
      channel = "weapon0",
      params = { coop = { 50, 5, 1.5, 1 }, dm = { 250, 75, 1.5, 1 } },
    },
    { ifeel = "SniperFire" },
    { anim = "FIRE" },
    { wait = "shell_delay" },
    {
      eject = "bullet",
      pos = { 0.2, 0.0, -0.15 },
      speed = { 2.0, 5.0, -2.0 },
      jitter = { 1.0, 1.0, -1.0 },
      up = "player",
    },
    {
      eject = "bubble",
      when = "diving",
      pos = { 0.2, 0.0, -0.31 },
      speed = { 0.3, 0.0, 0.0 },
      up = "player",
    },
    { wait = "refire", minus = "shell_delay" },
  },
  fire = {
    range = 1000,
    damage = { coop = 75, dm = 30 },
    imprecision = 5,
    zoomed_range = 1500,
    zoomed_damage = { coop = 300, dm = 90 },
    zoomed_imprecision = 0,
    shell_delay = 1.0,
    refire = 1.35,
  },
  zoom = { 90.0, 53.1, 28.0, 14.2 }, -- the scope's fovs, unzoomed first
  view = { h = 4, p = 2.5, b = -0.5, x = 0.095, y = -0.26, z = -0.85, fov = 23, clip = 0.1, fx = 0, fy = 0 },
  icon = "wsniper",
  id = 13,
  item = 8,
  name = "RAPTOR 16mm Sniper",
  message = "DataMP\\Messages\\Weapons\\sniper.txt",
  ammo = "sniper_bullets",
  start_ammo = 15,
  start_mana = 10,
}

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

-- TSE's minigun sounds start from the top, however far it has spun
for _, list in ipairs({ "spin_up_steps", "spin_down_steps" }) do
  for _, step in ipairs(t.minigun[list]) do
    step.offset_spin, step.offset_spin_down = nil, nil
  end
end

-- deathmatch values TFE didn't have
t.knife.fire.damage = { coop = 100, dm = 50 }
t.colt.fire.damage = { coop = 10, dm = 20 }
t.tommygun.fire.jitter = { coop = 0.01, dm = 0.03 }
t.tommygun.fire.size = { coop = 0.5, dm = 0 }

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
