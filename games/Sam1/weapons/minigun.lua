-- The minigun (fields: games/Sam1/weapons.lua).
return {
  model = {
    model = "Models\\Weapons\\MiniGun\\MiniGun.mdl",
    texture = "Models\\Weapons\\Hand.tex",
    attachments = {
      { -- barrels
        at = 1,
        model = "Models\\Weapons\\MiniGun\\Barrels.mdl",
        texture = "Models\\Weapons\\MiniGun\\Barrels.tex",
        reflection = "Models\\ReflectionTextures\\LightMetal01.tex",
        specular = "Models\\SpecularTextures\\Medium.tex",
      },
      { -- body
        at = 0,
        model = "Models\\Weapons\\MiniGun\\Body.mdl",
        texture = "Models\\Weapons\\MiniGun\\Body.tex",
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
      { -- engine
        at = 2,
        model = "Models\\Weapons\\MiniGun\\Engine.mdl",
        texture = "Models\\Weapons\\MiniGun\\Barrels.tex",
        reflection = "Models\\ReflectionTextures\\LightMetal01.tex",
        specular = "Models\\SpecularTextures\\Medium.tex",
      },
    },
  },
  flare = { path = { 0, 0 }, size = 1.25 },
  anims = {
    idle = "WAIT1",
    boring = { "WAIT2", "WAIT3", "WAIT4" },
    bring_up = "ACTIVATE",
    put_down = "DEACTIVATE",
  },
  third_person = {
    at = 10, -- the body's minigun attachment
    model = "Models\\Weapons\\MiniGun\\MiniGunItem.mdl",
    texture = "Models\\Weapons\\MiniGun\\Body.tex",
    spin_part = { 1 },
    attachments = {
      { -- barrels
        at = 1,
        model = "Models\\Weapons\\MiniGun\\Barrels.mdl",
        texture = "Models\\Weapons\\MiniGun\\Barrels.tex",
        reflection = "Models\\ReflectionTextures\\LightMetal01.tex",
        specular = "Models\\SpecularTextures\\Medium.tex",
      },
      { -- body
        at = 0,
        model = "Models\\Weapons\\MiniGun\\Body.mdl",
        texture = "Models\\Weapons\\MiniGun\\Body.tex",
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
      { -- engine
        at = 2,
        model = "Models\\Weapons\\MiniGun\\Engine.mdl",
        texture = "Models\\Weapons\\MiniGun\\Barrels.tex",
        reflection = "Models\\ReflectionTextures\\LightMetal01.tex",
        specular = "Models\\SpecularTextures\\Medium.tex",
      },
    },
    flare = { 0, 0 },
  },
  body = "minigun",
  -- it spins up while fire is held (to fire full_speed, in spin_up_time), fires a bullet
  -- a tick (shot_steps) and spins down (in spin_down_time); the barrels turn
  spin_part = { 1 },
  spin_up_steps = {
    { channel = "weapon0", params = { 25, 1, 2, 1 } }, -- fire
    { channel = "weapon1", params = { 25, 1, 1, 1 } }, -- spin
    { channel = "weapon2", params = { 25, 1, 1, 1 } }, -- click
    { sound = "Models\\Weapons\\MiniGun\\Sounds\\Click.wav", channel = "weapon2" },
    { sound = "Models\\Weapons\\MiniGun\\Sounds\\RotateUp.wav", channel = "weapon1", offset_spin = 0.5 },
    { rumble = "Minigun_rotateup" },
  },
  spin_steps = {
    {
      sound = "Models\\Weapons\\MiniGun\\Sounds\\Rotate.wav",
      channel = "weapon1",
      loop = true,
      smooth = true,
    },
    { rumble = "Minigun_rotate" },
  },
  burst_start_steps = {
    { sound = "Models\\Weapons\\MiniGun\\Sounds\\Fire.wav", channel = "weapon0", loop = true },
    { light = 3, loop = true },
    { body_anim = "MINIGUN_FIRESHORT", loop = true },
  },
  -- ammo picked up while spinning dry
  burst_resume_steps = {
    { sound = "Models\\Weapons\\MiniGun\\Sounds\\Fire.wav", channel = "weapon0", loop = true },
    { rumble = "Minigun_fire" },
    { light = 3, loop = true },
    { body_anim = "MINIGUN_FIRESHORT", loop = true },
  },
  burst_count_steps = { { count_shots = true } },
  shot_steps = {
    { bullets = true },
    { recoil = true },
    { range_sound = 60 },
    { ammo = 1 },
    { flare = true },
    {
      eject = "bullet",
      pos = { 0.2, 0.0, -0.31 },
      pos_third = { 0.2, 0.2, -0.31 },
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
  },
  -- out of ammo while spinning
  burst_dry_steps = {
    { sound = "Sounds\\Misc\\Silence.wav", channel = "weapon0" },
    { light = 5, loop = true }, -- none
    { body_anim = false },
  },
  -- a puff for every ten shots of the burst
  smoke_steps = {
    {
      smoke = true,
      pos = { -0.06, 0.0, -0.6 },
      pos_third = { 0.25, 0.3, -2.5 },
      speed = { -0.06, 0.0, -0.06 },
      jitter = { 0.0, 0.25, 0.0 },
      per = 10,
      whole = true,
      max = 200,
      size = 0.75,
      grow = 50,
    },
  },
  burst_end_steps = {
    { body_anim = false },
    { channel = "weapon0", params = { 25, 1, 0, 1 } }, -- the fire sound muted
    { light = 5, loop = true },
  },
  spin_down_steps = {
    { sound = "Models\\Weapons\\MiniGun\\Sounds\\Click.wav", channel = "weapon3" },
    {
      sound = "Models\\Weapons\\MiniGun\\Sounds\\RotateDown.wav",
      channel = "weapon1",
      smooth = true,
      offset_spin_down = 1.5,
    },
    { rumble_stop = "Minigun_rotate" },
    { rumble = "Minigun_rotatedown" },
  },
  fire = {
    full_speed = 500,
    spin_up_time = 0.5,
    spin_down_time = 3,
    range = 750,
    damage = 10,
    jitter = { coop = 0.01, dm = 0.03 },
    size = { coop = 0.5, dm = 0 },
  },
  view = { h = 2, p = 0, b = 0, x = 0.137, y = -0.24, z = -0.328, fov = 66.9, clip = 0.1, fx = 0, fy = 0 },
  icon = "wminigun",
  id = 7,
  item = 5,
  name = "XM214-A Minigun",
  message = "Data\\Messages\\Weapons\\minigun.txt",
  ammo = "bullets",
  start_ammo = 100,
}
