-- The grenade launcher (fields: games/Sam1/weapons.lua).
return {
  model = {
    model = "Models\\Weapons\\GrenadeLauncher\\GrenadeLauncher.mdl",
    texture = "Models\\Weapons\\GrenadeLauncher\\Body.tex",
    attachments = {
      { -- body
        at = 1,
        model = "Models\\Weapons\\GrenadeLauncher\\Body.mdl",
        texture = "Models\\Weapons\\GrenadeLauncher\\Body.tex",
        reflection = "Models\\ReflectionTextures\\LightMetal01.tex",
        specular = "Models\\SpecularTextures\\Medium.tex",
      },
      { -- moving pipe
        at = 2,
        model = "Models\\Weapons\\GrenadeLauncher\\MovingPipe.mdl",
        texture = "Models\\Weapons\\GrenadeLauncher\\MovingPipe.tex",
        reflection = "Models\\ReflectionTextures\\LightMetal01.tex",
        specular = "Models\\SpecularTextures\\Medium.tex",
      },
      { -- grenade
        at = 0,
        model = "Models\\Weapons\\GrenadeLauncher\\GrenadeBack.mdl",
        texture = "Models\\Weapons\\GrenadeLauncher\\MovingPipe.tex",
        reflection = "Models\\ReflectionTextures\\LightMetal01.tex",
        specular = "Models\\SpecularTextures\\Medium.tex",
      },
    },
  },
  anims = { idle = "WAIT1", boring = { "WAIT2" }, bring_up = "ACTIVATE", put_down = "DEACTIVATE" },
  -- held fire pulls the moving pipe back (charge); the view model follows half as far
  draw = { part = { 2 }, push = 0.5, shake = 6 },
  third_person = {
    at = 8, -- the body's grenade launcher attachment
    model = "Models\\Weapons\\GrenadeLauncher\\GrenadeLauncherItem.mdl",
    texture = "Models\\Weapons\\GrenadeLauncher\\Body.tex",
    attachments = {
      { -- body
        at = 1,
        model = "Models\\Weapons\\GrenadeLauncher\\Body.mdl",
        texture = "Models\\Weapons\\GrenadeLauncher\\Body.tex",
        reflection = "Models\\ReflectionTextures\\LightMetal01.tex",
        specular = "Models\\SpecularTextures\\Medium.tex",
      },
      { -- moving pipe
        at = 2,
        model = "Models\\Weapons\\GrenadeLauncher\\MovingPipe.mdl",
        texture = "Models\\Weapons\\GrenadeLauncher\\MovingPipe.tex",
        reflection = "Models\\ReflectionTextures\\LightMetal01.tex",
        specular = "Models\\SpecularTextures\\Medium.tex",
      },
      { -- grenade
        at = 0,
        model = "Models\\Weapons\\GrenadeLauncher\\GrenadeBack.mdl",
        texture = "Models\\Weapons\\GrenadeLauncher\\MovingPipe.tex",
        reflection = "Models\\ReflectionTextures\\LightMetal01.tex",
        specular = "Models\\SpecularTextures\\Medium.tex",
      },
    },
  },
  body = "minigun",
  fire_steps = {
    { charge = "charge_time" }, -- a grenade flies further the longer it was charged
    { projectile = "Grenade", speed = "launch_speed", power_speed = "power_speed" },
    { range_sound = 10 },
    { rumble = "Gnadelauncher" },
    { ammo = 1 },
    { sound = "Models\\Weapons\\GrenadeLauncher\\Sounds\\_Fire.wav", channel = "weapon0" },
    { body_anim = "MINIGUN_FIRELONG" },
    { release = true },
    { wait = "refire", if_ammo = true },
  },
  fire = { refire = 0.25, launch_speed = 20, power_speed = 5, charge_time = 0.75 },
  view = { h = 2, p = 6, b = 0, x = 0.14, y = -0.41, z = -0.335001, fov = 44.5, clip = 0.1, fx = 0, fy = 0 },
  icon = "wgrenadelauncher",
  id = 9,
  item = 7,
  name = "MKIII Grenade Launcher",
  message = "Data\\Messages\\Weapons\\grenadelauncher.txt",
  ammo = "grenades",
  start_ammo = 5,
  start_mana = 100,
}
