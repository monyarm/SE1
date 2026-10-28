-- The tommygun (fields: games/Sam1/weapons.lua).
return {
  model = {
    model = "Models\\Weapons\\TommyGun\\TommyGun.mdl",
    texture = "Models\\Weapons\\Hand.tex",
    attachments = {
      { -- body
        at = 0,
        model = "Models\\Weapons\\TommyGun\\Body.mdl",
        texture = "Models\\Weapons\\TommyGun\\Body.tex",
        reflection = "Models\\ReflectionTextures\\LightMetal01.tex",
        specular = "Models\\SpecularTextures\\Medium.tex",
        attachments = {
          { -- flare
            at = 0,
            model = "Models\\Effects\\Weapons\\Flare01\\Flare.mdl",
            texture = "Models\\Effects\\Weapons\\Flare01\\Flare.tex",
          },
        },
      },
      { -- slider
        at = 1,
        model = "Models\\Weapons\\TommyGun\\Slider.mdl",
        texture = "Models\\Weapons\\TommyGun\\Body.tex",
        specular = "Models\\SpecularTextures\\Medium.tex",
      },
    },
  },
  flare = { path = { 0, 0 }, size = 0.5 },
  anims = { idle = "WAIT1", boring = { "WAIT2", "WAIT3" }, bring_up = "ACTIVATE", put_down = "DEACTIVATE" },
  third_person = {
    at = 6, -- the body's tommygun attachment
    model = "Models\\Weapons\\TommyGun\\TommyGunItem.mdl",
    texture = "Models\\Weapons\\TommyGun\\Body.tex",
    attachments = {
      { -- body
        at = 0,
        model = "Models\\Weapons\\TommyGun\\Body.mdl",
        texture = "Models\\Weapons\\TommyGun\\Body.tex",
        reflection = "Models\\ReflectionTextures\\LightMetal01.tex",
        specular = "Models\\SpecularTextures\\Medium.tex",
        attachments = {
          { -- flare
            at = 0,
            model = "Models\\Effects\\Weapons\\Flare02\\Flare.mdl",
            texture = "Models\\Effects\\Weapons\\Flare02\\Flare.tex",
          },
        },
      },
      { -- slider
        at = 1,
        model = "Models\\Weapons\\TommyGun\\Slider.mdl",
        texture = "Models\\Weapons\\TommyGun\\Body.tex",
        reflection = "Models\\ReflectionTextures\\LightMetal01.tex",
        specular = "Models\\SpecularTextures\\Medium.tex",
      },
    },
    flare = { 0, 0 },
  },
  body = "shotgun",
  -- while fire is held: the looping sound, light and body animation
  start_steps = {
    { count_shots = true },
    {
      sound = "Models\\Weapons\\TommyGun\\Sounds\\_Fire.wav",
      channel = "weapon0",
      params = { 25, 1, 1.5, 1 },
      loop = true,
    },
    { light = 3, loop = true }, -- the tommygun light animation
    { body_anim = "SHOTGUN_FIRESHORT", loop = true },
  },
  fire_steps = {
    { bullets = true },
    { range_sound = 50 },
    { rumble = "Tommygun_fire" },
    { ammo = 1 },
    { flare = true },
    { anim = "FIRE", loop = true, no_restart = true },
    {
      eject = "bullet",
      pos = { 0.2, 0.0, -0.31 },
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
    { wait = "refire" },
  },
  -- when it stops: smoke for every six shots, and the sound muted
  stop_steps = {
    {
      smoke = true,
      pos = { -0.06, 0.1, -0.6 },
      speed = { -0.06, 0.0, -0.06 },
      per = 6,
      max = 100,
      size = 0.5,
      grow = 75,
    },
    { channel = "weapon0", params = { 25, 1, 0, 1 } },
    { light = 5 }, -- none
    { body_anim = false },
  },
  fire = { refire = 0.1, range = 500, damage = 10, jitter = 0.01, size = 0.5 },
  view = { h = 4, p = 3, b = 0, x = 0.121, y = -0.213, z = -0.285, fov = 49, clip = 0.1, fx = 0, fy = 0 },
  icon = "wtommygun",
  id = 6,
  item = 4,
  name = "M1-A2 Tommygun",
  message = "Data\\Messages\\Weapons\\tommygun.txt",
  ammo = "bullets",
  start_ammo = 50,
}
