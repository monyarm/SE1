-- The iron cannon (fields: games/Sam1/weapons.lua).
return {
  model = {
    model = "Models\\Weapons\\Cannon\\Cannon.mdl",
    texture = "Models\\Weapons\\Cannon\\Body.tex",
    attachments = {
      {
        at = 0,
        model = "Models\\Weapons\\Cannon\\Body.mdl",
        texture = "Models\\Weapons\\Cannon\\Body.tex",
        reflection = "Models\\ReflectionTextures\\LightMetal01.tex",
        specular = "Models\\SpecularTextures\\Medium.tex",
      },
    },
  },
  anims = {
    idle = "WAIT01",
    boring = { "WAIT02", "WAIT03", "WAIT04" },
    bring_up = "ACTIVATE",
    put_down = "DEACTIVATE",
  },
  -- held fire draws the cannon back (charge); the ball flies further the longer
  draw = { push = 1, shake = 2 },
  third_person = {
    at = 7, -- the body's cannon attachment
    model = "Models\\Weapons\\Cannon\\Cannon.mdl",
    texture = "Models\\Weapons\\Cannon\\Body.tex",
    attachments = {
      {
        at = 0,
        model = "Models\\Weapons\\Cannon\\Body.mdl",
        texture = "Models\\Weapons\\Cannon\\Body.tex",
        reflection = "Models\\ReflectionTextures\\LightMetal01.tex",
        specular = "Models\\SpecularTextures\\Medium.tex",
      },
    },
  },
  body = "minigun",
  single_shot = true,
  fire_steps = {
    {
      sound = "Models\\Weapons\\Cannon\\Sounds\\Prepare.wav",
      channel = { odd = "weapon0", even = "weapon1" },
      params = { 25, 1, 3, 1 },
    },
    { rumble = "Canon_prepare" },
    { charge = "charge_time", pull = 0.25, power_start = false },
    { channel = { odd = "weapon0", even = "weapon1" }, params = { 25, 1, 0, 1 } }, -- the prepare sound off
    { body_anim = "MINIGUN_FIRELONG" },
    {
      sound = "Models\\Weapons\\Cannon\\Sounds\\Fire.wav",
      channel = { odd = "weapon2", even = "weapon3" },
      params = { 100, 25, 2, 1 },
      power_volume = 0.05,
    },
    { anim = "FIRE" },
    {
      projectile = 0,
      class = "cannonball",
      power = "launch_power",
      power_step = "power_step",
    },
    { rumble = "Canon" },
    { ammo = 1 },
    { range_sound = 30 },
    { release = true, speedup = 2, until_anim = "FIRE" },
  },
  fire = { launch_power = 60, power_step = 4, charge_time = 1 },
  view = {
    h = 2.5,
    p = 6,
    b = 0,
    x = 0.225,
    y = -0.345,
    z = -0.57,
    fov = 57,
    clip = 0.1,
    fx = 0.25,
    fy = -0.5,
  },
  icon = "wironcannon",
  item = 12,
  name = "SBC Cannon",
  message = "Data\\Messages\\Weapons\\cannon.txt",
  ammo = "ironballs",
  start_ammo = 1,
}
