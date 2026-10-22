-- The Serious Sam weapons both games share; each game's weapons.lua adds its own,
-- the ids that differ, and the slots, order and out-of-ammo lists
-- (games/Sam1/TFE/weapons.lua, games/Sam1/TSE/weapons.lua).
--
-- A weapon (in `types`, keyed by name):
--   id           its WeaponType, saved in savegames and level markers' weapon masks
--   item         its pickup's WeaponItemType (level files store it)
--   name         the pickup message; message: the Netricsa message (cooperative)
--   ammo         the ammo type (ammo.lua) it fires; none means it never runs dry
--   min_ammo     ammo needed to select it (default 1)
--   clip         its ammo is the colt clip, of this size
--   start_ammo   the least ammo it comes with (more when a marker asks for a ratio)
--   start_mana   mana per unit of that ammo (default: the ammo type's value)
--   upgrade      the weapon given instead when it is picked up again
--   starting     every player has it
--   icon         the HUD preset's texture key; hud_row = false keeps it out of the
--                weapon-change row (the double colt shares the colt's icon)
--   out_of_ammo  the weapons tried, in order, when it runs dry
--   model, flare, anims, draw, barrels, single_shot, change_after_stop, third_person, body, start_steps, fire_steps, stop_steps: a
--                weapon described in full, with no
--                C++ of its own (see Sources/Entities/Common/WeaponData.h): its view
--                model and attachments by path (attachment numbers are the model's;
--                model.second is a second view model, mirror = true for a left hand),
--                animation names, how a charged weapon's view model is drawn back,
--                third-person model on the body, body stance
--                (colt/shotgun/minigun) and the steps of a shot
--   view         the view model's angles (h, p, b), position (x, y, z), fov and clip
--                distance, and the firing source (fx, fy) its shots start from
--   fire         the numbers its fire code reads: range and damage; melee wide and
--                thickness; pellets, stretch and jitter; machine-gun jitter and bullet
--                size; the sniper's imprecision and zoomed_* values. Each is a number
--                or { coop = ..., dm = ... } (cooperative and deathmatch). Damage of
--                the chainsaw is per second. Delays in seconds: shell_delay (until the
--                shell is ejected), refire, fire_delay, start_delay; pattern: the
--                pellets' x, y pairs.
-- `slots` are the controls' ctl_bSelectWeapon[n] (strongest first; pressing it
-- again flips between them), which each game's default controls bind to keys, and
-- `order` is the next/previous weapon order and the weapon row's.
-- New weapons need an id from 1 to 30 and, for now, firing code.
local weapons = {}

weapons.types = {
  knife = {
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
            ifeel = "Knife_back",
          },
          {
            anim = "ATTACK02",
            wait = 0.35,
            sound = "Models\\Weapons\\Knife\\Sounds\\Back.wav",
            channel = "weapon1",
            ifeel = "Knife_back",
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
  },
  colt = {
    fire = { range = 500, damage = 10 },
    view = { h = -1, p = 0, b = 0, x = 0.19, y = -0.21, z = -0.1, fov = 57, clip = 0.1, fx = 0, fy = 0 },
    icon = "wcolt",
    id = 2,
    item = 1,
    name = "Shofield .45 w/ TMAR",
    message = "Data\\Messages\\Weapons\\colt.txt",
    clip = 6,
    starting = true,
    upgrade = "double_colt",
  },
  double_colt = {
    fire = { range = 500, damage = 10 },
    id = 3,
    icon = "wcolt",
    clip = 6,
    hud_row = false,
    view = { h = -1, p = 0, b = 0, x = 0.19, y = -0.21, z = -0.1, fov = 57, clip = 0.1, fx = 0, fy = 0 },
  },
  single_shotgun = {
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
      { bullets = "pellets" },
      { recoil = true },
      { range_sound = 60 },
      { ifeel = "Snglshotgun_fire" },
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
  },
  double_shotgun = {
    model = {
      model = "Models\\Weapons\\DoubleShotgun\\DoubleShotgun.mdl",
      texture = "Models\\Weapons\\Hand.tex",
      attachments = {
        { -- barrels
          at = 1,
          model = "Models\\Weapons\\DoubleShotgun\\Dshotgunbarrels.mdl",
          texture = "Models\\Weapons\\DoubleShotgun\\Barrels.tex",
          reflection = "Models\\ReflectionTextures\\BWRiples01.tex",
          specular = "Models\\SpecularTextures\\Medium.tex",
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
          model = "Models\\Weapons\\DoubleShotgun\\Dshotgunhandle.mdl",
          texture = "Models\\Weapons\\DoubleShotgun\\Handle.tex",
          reflection = "Models\\ReflectionTextures\\LightMetal01.tex",
          specular = "Models\\SpecularTextures\\Medium.tex",
        },
        { -- switch
          at = 2,
          model = "Models\\Weapons\\DoubleShotgun\\Switch.mdl",
          texture = "Models\\Weapons\\DoubleShotgun\\Switch.tex",
          reflection = "Models\\ReflectionTextures\\LightMetal01.tex",
          specular = "Models\\SpecularTextures\\Medium.tex",
        },
        { -- shells
          at = 3,
          model = "Models\\Weapons\\DoubleShotgun\\Ammo.mdl",
          texture = "Models\\Weapons\\DoubleShotgun\\Ammo.tex",
        },
      },
      -- the left hand, holding the next two shells
      second = {
        model = "Models\\Weapons\\DoubleShotgun\\HandWithAmmo.mdl",
        texture = "Models\\Weapons\\Hand.tex",
      },
    },
    flare = { path = { 1, 0 }, size = 1.75 },
    anims = {
      setup = "WAIT1",
      idle = "WAIT1",
      boring = { "WAIT2", "WAIT3", "WAIT4" },
      bring_up = "ACTIVATE",
      put_down = "DEACTIVATE",
    },
    third_person = {
      at = 4, -- the body's double shotgun attachment
      model = "Models\\Weapons\\DoubleShotgun\\DoubleShotgunItem.mdl",
      texture = "Models\\Weapons\\DoubleShotgun\\Handle.tex",
      attachments = {
        { -- barrels
          at = 1,
          model = "Models\\Weapons\\DoubleShotgun\\Dshotgunbarrels.mdl",
          texture = "Models\\Weapons\\DoubleShotgun\\Barrels.tex",
          reflection = "Models\\ReflectionTextures\\BWRiples01.tex",
          specular = "Models\\SpecularTextures\\Medium.tex",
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
          model = "Models\\Weapons\\DoubleShotgun\\Dshotgunhandle.mdl",
          texture = "Models\\Weapons\\DoubleShotgun\\Handle.tex",
          reflection = "Models\\ReflectionTextures\\LightMetal01.tex",
          specular = "Models\\SpecularTextures\\Medium.tex",
        },
        { -- switch
          at = 2,
          model = "Models\\Weapons\\DoubleShotgun\\Switch.mdl",
          texture = "Models\\Weapons\\DoubleShotgun\\Switch.tex",
          reflection = "Models\\ReflectionTextures\\LightMetal01.tex",
          specular = "Models\\SpecularTextures\\Medium.tex",
        },
      },
      flare = { 1, 0 },
    },
    body = "shotgun",
    fire_steps = {
      { body_anim = "SHOTGUN_FIRELONG" },
      { bullets = "pellets" },
      { recoil = true },
      { range_sound = 70 },
      { ifeel = "Dblshotgun_fire" },
      { ammo = 2 },
      { flare = true },
      { light = 4 },
      { anim = { coop = "FIRE", dm = "FIREFAST" } },
      { anim = { coop = "FIRE", dm = "FIREFAST" }, model = "second" },
      {
        sound = "Models\\Weapons\\DoubleShotgun\\Sounds\\Fire.wav",
        channel = "weapon0",
        params = { 25, 1, 1.5, 1 },
      },
      -- a bubble or a smoke puff from each pipe
      { eject = "bubble", when = "diving", pos = { -0.11, 0.1, -0.3 }, speed = { -0.1, 0.0, 0.01 } },
      { eject = "bubble", when = "diving", pos = { -0.11, 0.1, -0.3 }, speed = { 0.1, 0.0, -0.2 } },
      { eject = "shotgun_smoke", when = "dry", pos = { 0.2, 0.0, -1.25 }, speed = { -1.0, 0.0, -12.5 } },
      { eject = "shotgun_smoke", when = "dry", pos = { 0.2, 0.0, -1.25 }, speed = { 1.0, 0.0, -12.5 } },
      { wait = "shell_delay" },
      { sound = "Models\\Weapons\\DoubleShotgun\\Sounds\\Reload.wav", channel = "weapon1", if_ammo = true },
      { wait_anim = { coop = "FIRE", dm = "FIREFAST" }, minus = "shell_delay" },
    },
    fire = {
      shell_delay = { coop = 0.25, dm = 0.15 },
      pattern = {
        -0.3,
        0.15,
        0.0,
        0.15,
        0.3,
        0.15,
        -0.4,
        0.05,
        -0.1,
        0.05,
        0.1,
        0.05,
        0.4,
        0.05,
        -0.3,
        -0.05,
        0.0,
        -0.05,
        0.3,
        -0.05,
        -0.4,
        -0.15,
        -0.1,
        -0.15,
        0.1,
        -0.15,
        0.4,
        -0.15,
      },
      range = 500,
      damage = 10,
      pellets = 14,
      stretch = 0.3,
      jitter = 0.03,
    },
    view = { h = 2, p = 1, b = 0, x = 0.13, y = -0.21, z = -0.364, fov = 52.5, clip = 0.1, fx = 0, fy = 0 },
    icon = "wdoubleshotgun",
    id = 5,
    item = 3,
    name = "Double Barrel Coach Gun",
    message = "Data\\Messages\\Weapons\\doubleshotgun.txt",
    ammo = "shells",
    min_ammo = 2,
    start_ammo = 20,
  },
  tommygun = {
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
      { bullets = "machine" },
      { range_sound = 50 },
      { ifeel = "Tommygun_fire" },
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
  },
  minigun = {
    fire = { range = 750, damage = 10, jitter = { coop = 0.01, dm = 0.03 }, size = { coop = 0.5, dm = 0 } },
    view = { h = 2, p = 0, b = 0, x = 0.137, y = -0.24, z = -0.328, fov = 66.9, clip = 0.1, fx = 0, fy = 0 },
    icon = "wminigun",
    id = 7,
    item = 5,
    name = "XM214-A Minigun",
    message = "Data\\Messages\\Weapons\\minigun.txt",
    ammo = "bullets",
    start_ammo = 100,
  },
  rocket_launcher = {
    model = {
      model = "Models\\Weapons\\RocketLauncher\\RocketLauncher.mdl",
      texture = "Models\\Weapons\\RocketLauncher\\Body.tex",
      attachments = { -- body, rotating part, three rockets
        {
          at = 0,
          model = "Models\\Weapons\\RocketLauncher\\Body.mdl",
          texture = "Models\\Weapons\\RocketLauncher\\Body.tex",
          reflection = "Models\\ReflectionTextures\\LightMetal01.tex",
          specular = "Models\\SpecularTextures\\Medium.tex",
        },
        {
          at = 1,
          model = "Models\\Weapons\\RocketLauncher\\RotatingPart.mdl",
          texture = "Models\\Weapons\\RocketLauncher\\RotatingPart.tex",
          reflection = "Models\\ReflectionTextures\\LightMetal01.tex",
          specular = "Models\\SpecularTextures\\Medium.tex",
        },
        {
          at = 2,
          model = "Models\\Weapons\\RocketLauncher\\Projectile\\Rocket.mdl",
          texture = "Models\\Weapons\\RocketLauncher\\Projectile\\Rocket.tex",
          reflection = "Models\\ReflectionTextures\\LightMetal01.tex",
          specular = "Models\\SpecularTextures\\Medium.tex",
        },
        {
          at = 3,
          model = "Models\\Weapons\\RocketLauncher\\Projectile\\Rocket.mdl",
          texture = "Models\\Weapons\\RocketLauncher\\Projectile\\Rocket.tex",
          reflection = "Models\\ReflectionTextures\\LightMetal01.tex",
          specular = "Models\\SpecularTextures\\Medium.tex",
        },
        {
          at = 4,
          model = "Models\\Weapons\\RocketLauncher\\Projectile\\Rocket.mdl",
          texture = "Models\\Weapons\\RocketLauncher\\Projectile\\Rocket.tex",
          reflection = "Models\\ReflectionTextures\\LightMetal01.tex",
          specular = "Models\\SpecularTextures\\Medium.tex",
        },
      },
    },
    anims = { idle = "WAIT1", boring = { "WAIT2" }, bring_up = "ACTIVATE", put_down = "DEACTIVATE" },
    third_person = {
      at = 11, -- the body's rocket launcher attachment
      model = "Models\\Weapons\\RocketLauncher\\RocketLauncherItem.mdl",
      texture = "Models\\Weapons\\RocketLauncher\\Body.tex",
      attachments = { -- body, rotating part, four rockets
        {
          at = 0,
          model = "Models\\Weapons\\RocketLauncher\\Body.mdl",
          texture = "Models\\Weapons\\RocketLauncher\\Body.tex",
          reflection = "Models\\ReflectionTextures\\LightMetal01.tex",
          specular = "Models\\SpecularTextures\\Medium.tex",
        },
        {
          at = 1,
          model = "Models\\Weapons\\RocketLauncher\\RotatingPart.mdl",
          texture = "Models\\Weapons\\RocketLauncher\\RotatingPart.tex",
          reflection = "Models\\ReflectionTextures\\LightMetal01.tex",
          specular = "Models\\SpecularTextures\\Medium.tex",
        },
        {
          at = 2,
          model = "Models\\Weapons\\RocketLauncher\\Projectile\\Rocket.mdl",
          texture = "Models\\Weapons\\RocketLauncher\\Projectile\\Rocket.tex",
          reflection = "Models\\ReflectionTextures\\LightMetal01.tex",
          specular = "Models\\SpecularTextures\\Medium.tex",
        },
        {
          at = 3,
          model = "Models\\Weapons\\RocketLauncher\\Projectile\\Rocket.mdl",
          texture = "Models\\Weapons\\RocketLauncher\\Projectile\\Rocket.tex",
          reflection = "Models\\ReflectionTextures\\LightMetal01.tex",
          specular = "Models\\SpecularTextures\\Medium.tex",
        },
        {
          at = 4,
          model = "Models\\Weapons\\RocketLauncher\\Projectile\\Rocket.mdl",
          texture = "Models\\Weapons\\RocketLauncher\\Projectile\\Rocket.tex",
          reflection = "Models\\ReflectionTextures\\LightMetal01.tex",
          specular = "Models\\SpecularTextures\\Medium.tex",
        },
        {
          at = 5,
          model = "Models\\Weapons\\RocketLauncher\\Projectile\\Rocket.mdl",
          texture = "Models\\Weapons\\RocketLauncher\\Projectile\\Rocket.tex",
          reflection = "Models\\ReflectionTextures\\LightMetal01.tex",
          specular = "Models\\SpecularTextures\\Medium.tex",
        },
      },
    },
    body = "minigun",
    fire_steps = {
      { body_anim = "MINIGUN_FIRELONG" },
      { anim = "FIRE" },
      { projectile = "rocket" },
      { recoil = true },
      { range_sound = 20 },
      { ifeel = "Rocketlauncher_fire" },
      { ammo = 1 },
      { sound = "Models\\Weapons\\RocketLauncher\\Sounds\\_Fire.wav", channel = "free" },
      { wait = "fire_delay" },
      { show = { 2 }, visible = false }, -- the rocket leaves the tube
      { wait_anim = "FIRE", minus = "fire_delay" },
      { show = { 2 }, visible = true },
    },
    fire = { fire_delay = 0.05 },
    view = {
      h = 2,
      p = 1,
      b = 0,
      x = 0.17,
      y = -0.325,
      z = -0.24,
      fov = 66,
      clip = 0.1,
      fx = -0.1,
      fy = 0.11,
    },
    icon = "wrocketlauncher",
    id = 8,
    item = 6,
    name = "XPML21 Rocket Launcher",
    message = "Data\\Messages\\Weapons\\rocketlauncher.txt",
    ammo = "rockets",
    start_ammo = 5,
  },
  grenade_launcher = {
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
      { projectile = "grenade" },
      { range_sound = 10 },
      { ifeel = "Gnadelauncher" },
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
  },
  laser = {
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
      { projectile = "laser" }, -- from the barrel firing
      { ifeel = "Laser_fire" },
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
  },
  iron_cannon = {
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
      { ifeel = "Canon_prepare" },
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
      { projectile = "cannonball" },
      { ifeel = "Canon" },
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
  },
}

-- `first`, then `rest`: for out-of-ammo lists
function weapons.list(first, rest)
  local l = {}
  for _, w in ipairs(first) do
    l[#l + 1] = w
  end
  for _, w in ipairs(rest or {}) do
    l[#l + 1] = w
  end
  return l
end

-- what the bullet and shell weapons fall back to
weapons.basic = { "minigun", "tommygun", "double_shotgun", "single_shotgun", "double_colt", "colt", "knife" }

return weapons
