-- The Second Encounter's chainsaw (fields: games/Sam1/weapons.lua).
return {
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
    { rumble = "ChainsawIdle" },
  },
  put_down_steps = {
    { sound = "ModelsMP\\Weapons\\Chainsaw\\Sounds\\BringDown.wav", channel = "ambient", smooth = true },
    { rumble_stop = "ChainsawIdle" },
  },
  start_steps = {
    {
      sound = "ModelsMP\\Weapons\\Chainsaw\\Sounds\\BeginFire.wav",
      channel = "weapon0",
      params = { 50, 5, 1.5, 1 },
    },
    { rumble = "ChainsawBeginFire" },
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
    { rumble_stop = "ChainsawIdle" },
    { rumble = "ChainsawFire" },
    { anim = "FIRE", loop = true, no_restart = true },
    { part_anim = "ROTATE", part = { 1, 0 }, loop = true },
  },
  fire_steps = {
    { wait = 0.05 },
    { melee = "chainsaw", scale = 0.05 }, -- damage is per second
  },
  stop_steps = {
    { sound = "ModelsMP\\Weapons\\Chainsaw\\Sounds\\EndFire.wav", channel = "weapon0", smooth = true },
    { rumble_stop = "ChainsawFire" },
    { rumble = "ChainsawEnd" },
    { rumble = "ChainsawIdle" },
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
