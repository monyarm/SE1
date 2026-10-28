-- The laser (fields: games/Sam1/weapons.lua).
return {
  model = {
    model = "Models\\Weapons\\Laser\\Laser.mdl",
    texture = "Models\\Weapons\\Hand.tex",
    attachments = {
      { -- body
        at = 0,
        model = "Models\\Weapons\\Laser\\Body.mdl",
        texture = "Models\\Weapons\\Laser\\Body.tex",
        reflection = "Models\\ReflectionTextures\\LightMetal01.tex",
        specular = "Models\\SpecularTextures\\Medium.tex",
      },
      { -- barrel, left up
        at = 1,
        model = "Models\\Weapons\\Laser\\Barrel.mdl",
        texture = "Models\\Weapons\\Laser\\Barrel.tex",
        reflection = "Models\\ReflectionTextures\\LightMetal01.tex",
        specular = "Models\\SpecularTextures\\Medium.tex",
      },
      { -- left down
        at = 2,
        model = "Models\\Weapons\\Laser\\Barrel.mdl",
        texture = "Models\\Weapons\\Laser\\Barrel.tex",
        reflection = "Models\\ReflectionTextures\\LightMetal01.tex",
        specular = "Models\\SpecularTextures\\Medium.tex",
      },
      { -- right up
        at = 3,
        model = "Models\\Weapons\\Laser\\Barrel.mdl",
        texture = "Models\\Weapons\\Laser\\Barrel.tex",
        reflection = "Models\\ReflectionTextures\\LightMetal01.tex",
        specular = "Models\\SpecularTextures\\Medium.tex",
      },
      { -- right down
        at = 4,
        model = "Models\\Weapons\\Laser\\Barrel.mdl",
        texture = "Models\\Weapons\\Laser\\Barrel.tex",
        reflection = "Models\\ReflectionTextures\\LightMetal01.tex",
        specular = "Models\\SpecularTextures\\Medium.tex",
      },
    },
  },
  anims = { idle = "WAIT01", boring = { "WAIT02" }, bring_up = "ACTIVATE", put_down = "DEACTIVATE" },
  -- fired in turn: the attachment, the firing source's offset (x, y) and the sound channel
  barrels = {
    { part = { 1 }, offset = { 0.0, 0.0 }, channel = "weapon0" }, -- left up
    { part = { 2 }, offset = { -0.1, -0.3 }, channel = "weapon2" }, -- left down
    { part = { 3 }, offset = { 0.8, 0.0 }, channel = "weapon3" }, -- right up
    { part = { 4 }, offset = { 0.9, -0.3 }, channel = "weapon1" }, -- right down
  },
  third_person = {
    at = 9, -- the body's laser attachment
    model = "Models\\Weapons\\Laser\\LaserItem.mdl",
    texture = "Models\\Weapons\\Laser\\Body.tex",
    attachments = {
      { -- body
        at = 0,
        model = "Models\\Weapons\\Laser\\Body.mdl",
        texture = "Models\\Weapons\\Laser\\Body.tex",
        reflection = "Models\\ReflectionTextures\\LightMetal01.tex",
        specular = "Models\\SpecularTextures\\Medium.tex",
      },
      { -- barrel, left up
        at = 1,
        model = "Models\\Weapons\\Laser\\Barrel.mdl",
        texture = "Models\\Weapons\\Laser\\Barrel.tex",
        reflection = "Models\\ReflectionTextures\\LightMetal01.tex",
        specular = "Models\\SpecularTextures\\Medium.tex",
      },
      { -- left down
        at = 2,
        model = "Models\\Weapons\\Laser\\Barrel.mdl",
        texture = "Models\\Weapons\\Laser\\Barrel.tex",
        reflection = "Models\\ReflectionTextures\\LightMetal01.tex",
        specular = "Models\\SpecularTextures\\Medium.tex",
      },
      { -- right up
        at = 3,
        model = "Models\\Weapons\\Laser\\Barrel.mdl",
        texture = "Models\\Weapons\\Laser\\Barrel.tex",
        reflection = "Models\\ReflectionTextures\\LightMetal01.tex",
        specular = "Models\\SpecularTextures\\Medium.tex",
      },
      { -- right down
        at = 4,
        model = "Models\\Weapons\\Laser\\Barrel.mdl",
        texture = "Models\\Weapons\\Laser\\Barrel.tex",
        reflection = "Models\\ReflectionTextures\\LightMetal01.tex",
        specular = "Models\\SpecularTextures\\Medium.tex",
      },
    },
  },
  body = "shotgun",
  start_steps = { { body_anim = "SHOTGUN_FIRESHORT", loop = true } },
  fire_steps = {
    { wait = "refire" },
    { anim = "FIRE", loop = true, no_restart = true },
    { projectile = "Laser", from_barrel = true }, -- from the barrel firing
    { rumble = "Laser_fire" },
    { ammo = 1 },
    { range_sound = 20 },
    { barrel = { anim = "FIRE", sound = "Models\\Weapons\\Laser\\Sounds\\_Fire.wav" } },
  },
  stop_steps = { { body_anim = false } },
  fire = { refire = 0.1 },
  view = {
    h = 1,
    p = 3,
    b = 0,
    x = 0.141,
    y = -0.174,
    z = -0.175,
    fov = 70.5,
    clip = 0.1,
    fx = -0.1,
    fy = -0.4,
  },
  icon = "wlaser",
  item = 10,
  name = "XL2 Lasergun",
  message = "Data\\Messages\\Weapons\\laser.txt",
  ammo = "electricity",
  start_ammo = 50,
  start_mana = 15,
}
