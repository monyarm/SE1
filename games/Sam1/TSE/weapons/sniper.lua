-- The Second Encounter's sniper (fields: games/Sam1/weapons.lua).
return {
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
    { rumble = "SniperFire" },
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
