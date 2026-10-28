-- The knife (fields: games/Sam1/weapons.lua).
return {
  model = {
    model = "Models\\Weapons\\Knife\\Knife.mdl",
    texture = "Models\\Weapons\\Hand.tex",
    attachments = {
      {
        at = 0,
        model = "Models\\Weapons\\Knife\\KnifeItem.mdl",
        texture = "Models\\Weapons\\Knife\\KnifeItem.tex",
        reflection = "Models\\ReflectionTextures\\BWRiples02.tex",
        specular = "Models\\SpecularTextures\\Weak.tex",
      },
    },
  },
  anims = { setup = "WAIT1", idle = "WAIT1", boring = { "WAIT1" }, bring_up = "PULL", put_down = "PULLOUT" },
  third_person = {
    at = 2, -- the body's knife attachment
    model = "Models\\Weapons\\Knife\\KnifeItem.mdl",
    texture = "Models\\Weapons\\Knife\\KnifeItem.tex",
    reflection = "Models\\ReflectionTextures\\BWRiples02.tex",
    specular = "Models\\SpecularTextures\\Weak.tex",
  },
  body = "colt",
  fire_steps = {
    { body_anim = "KNIFE_ATTACK" },
    -- wait: until the blade cuts
    {
      swing = {
        {
          anim = "ATTACK01",
          wait = 0.25,
          sound = "Models\\Weapons\\Knife\\Sounds\\Back.wav",
          channel = "weapon0",
          rumble = "Knife_back",
        },
        {
          anim = "ATTACK02",
          wait = 0.35,
          sound = "Models\\Weapons\\Knife\\Sounds\\Back.wav",
          channel = "weapon1",
          rumble = "Knife_back",
        },
      },
    },
    { melee = true },
    { swing_rest = true },
  },
  fire = { range = 3, wide = 2, thickness = 0.5, damage = 100 },
  id = 1,
  icon = "wknife",
  starting = true,
  view = { h = -1, p = 10, b = 6, x = 0.23, y = -0.28, z = -0.44, fov = 41.5, clip = 0.1, fx = 0, fy = 0 },
}
