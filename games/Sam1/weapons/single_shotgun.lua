-- The single shotgun (fields: games/Sam1/weapons.lua).
return {
  -- everything else the weapon does, from data (Sources/Entities/Common/WeaponData.h)
  model = {
    model = "Models\\Weapons\\SingleShotgun\\SingleShotgun.mdl",
    texture = "Models\\Weapons\\Hand.tex",
    attachments = {
      { -- barrels
        at = 1,
        model = "Models\\Weapons\\SingleShotgun\\Barrels.mdl",
        texture = "Models\\Weapons\\SingleShotgun\\Barrels.tex",
        reflection = "Models\\ReflectionTextures\\DarkMetal.tex",
        specular = "Models\\SpecularTextures\\Weak.tex",
        attachments = {
          { -- flare
            at = 0,
            model = "Models\\Effects\\Weapons\\Flare01\\Flare.mdl",
            texture = "Models\\Effects\\Weapons\\Flare01\\Flare.tex",
          },
        },
      },
      { -- handle
        at = 0,
        model = "Models\\Weapons\\SingleShotgun\\Handle.mdl",
        texture = "Models\\Weapons\\SingleShotgun\\Handle.tex",
        reflection = "Models\\ReflectionTextures\\DarkMetal.tex",
        specular = "Models\\SpecularTextures\\Medium.tex",
      },
      { -- slider
        at = 2,
        model = "Models\\Weapons\\SingleShotgun\\Slider.mdl",
        texture = "Models\\Weapons\\SingleShotgun\\Barrels.tex",
        reflection = "Models\\ReflectionTextures\\DarkMetal.tex",
        specular = "Models\\SpecularTextures\\Medium.tex",
      },
    },
  },
  flare = { path = { 1, 0 }, size = 1.0 },
  anims = {
    setup = "WAIT1",
    idle = "WAIT1",
    boring = { "WAIT2", "WAIT3" },
    bring_up = "ACTIVATE",
    put_down = "DEACTIVATE",
  },
  third_person = {
    at = 3, -- the body's single shotgun attachment
    model = "Models\\Weapons\\SingleShotgun\\SingleShotgunItem.mdl",
    texture = "Models\\Weapons\\SingleShotgun\\Handle.tex",
    attachments = {
      { -- barrels
        at = 1,
        model = "Models\\Weapons\\SingleShotgun\\Barrels.mdl",
        texture = "Models\\Weapons\\SingleShotgun\\Barrels.tex",
        reflection = "Models\\ReflectionTextures\\DarkMetal.tex",
        specular = "Models\\SpecularTextures\\Weak.tex",
        attachments = {
          { -- flare
            at = 0,
            model = "Models\\Effects\\Weapons\\Flare02\\Flare.mdl",
            texture = "Models\\Effects\\Weapons\\Flare02\\Flare.tex",
          },
        },
      },
      { -- handle
        at = 0,
        model = "Models\\Weapons\\SingleShotgun\\Handle.mdl",
        texture = "Models\\Weapons\\SingleShotgun\\Handle.tex",
        reflection = "Models\\ReflectionTextures\\DarkMetal.tex",
        specular = "Models\\SpecularTextures\\Medium.tex",
      },
      { -- slider
        at = 2,
        model = "Models\\Weapons\\SingleShotgun\\Slider.mdl",
        texture = "Models\\Weapons\\SingleShotgun\\Barrels.tex",
        reflection = "Models\\ReflectionTextures\\DarkMetal.tex",
        specular = "Models\\SpecularTextures\\Medium.tex",
      },
    },
    flare = { 1, 0 },
  },
  body = "shotgun",
  fire_steps = {
    { body_anim = "SHOTGUN_FIRELONG" },
    { bullets = true },
    { recoil = true },
    { range_sound = 60 },
    { rumble = "Snglshotgun_fire" },
    { ammo = 1 },
    { flare = true },
    { light = 4 }, -- the colt/shotgun light animation
    { anim = { coop = "FIRE1", dm = "FIRE1FAST" } },
    { sound = "Models\\Weapons\\SingleShotgun\\Sounds\\_Fire.wav", channel = "weapon0" },
    { eject = "bubble", when = "diving", pos = { 0.2, 0.0, -0.31 }, speed = { 0.3, 0.0, 0.0 } },
    { eject = "shotgun_smoke", when = "dry", pos = { 0.2, 0.0, -1.25 }, speed = { 0.0, 0.0, -12.5 } },
    { wait = "shell_delay" },
    {
      eject = "shotgun",
      pos = { 0.2, 0.0, -0.31 },
      speed = { 2.0, 5.0, -2.0 },
      jitter = { 1.0, 1.0, -1.0 },
      up = "player",
    },
    { wait_anim = { coop = "FIRE1", dm = "FIRE1FAST" }, minus = "shell_delay" },
  },
  fire = {
    size = { coop = 0.1, dm = 0.3 }, -- the pellets
    shell_delay = { coop = 0.5, dm = 0.375 },
    pattern = { -0.3, 0.1, 0.0, 0.1, 0.3, 0.1, -0.4, -0.1, -0.1, -0.1, 0.1, -0.1, 0.4, -0.1 },
    range = 500,
    damage = 10,
    pellets = 7,
    stretch = 0.2,
    jitter = 0.03,
  },
  view = { h = 2, p = 2, b = 0, x = 0.12, y = -0.22, z = -0.34, fov = 41, clip = 0.1, fx = 0, fy = 0 },
  icon = "wsingleshotgun",
  id = 4,
  item = 2,
  name = "12 Gauge Pump Action Shotgun",
  message = "Data\\Messages\\Weapons\\singleshotgun.txt",
  ammo = "shells",
  start_ammo = 10,
}
