-- The audio options: auto-adjust, quality and sound system apply on APPLY, the
-- volumes at once (see main.lua for the fields).
local STEPS = 50 -- slider positions for a volume of 1

-- the sound systems: SDL's own choice, then each SDL audio driver
local drivers = { "" }
local driver_names = { "Default" }
for _, name in ipairs(audio_drivers()) do
  drivers[#drivers + 1] = name
  driver_names[#driver_names + 1] = name
end

-- what the menu shows until APPLY
local state = {}
local function load()
  state.auto = cvar("sam_bAutoAdjustAudio") ~= 0 and 2 or 1
  state.frequency = sound_format() + 1
  state.api = 1
  for i, name in ipairs(drivers) do
    if name == cvar("snd_strDriver") then
      state.api = i
    end
  end
end

-- choosing a quality or system by hand turns auto-adjust off
local function manual(field)
  return function(value)
    state[field] = value
    state.auto = 1
    refresh()
  end
end

local function volume(cvar_name)
  return {
    get = function()
      return math.floor(cvar(cvar_name) * STEPS + 0.5)
    end,
    on_change = function(position)
      setcvar(cvar_name, position / STEPS)
    end,
  }
end

local sound = volume("snd_fSoundVolume")
local music = volume("snd_fMusicVolume")

return {
  name = "AudioOptions",
  title = "AUDIO",
  on_open = load,
  items = {
    auto = {
      order = 10,
      kind = "choice",
      row = 0,
      text = "AUTO-ADJUST",
      tip = "adjust quality to fit your system",
      values = { "No", "Yes" },
      get = function()
        return state.auto
      end,
      on_change = function(value)
        state.auto = value
      end,
    },
    frequency = {
      order = 20,
      kind = "choice",
      text = "FREQUENCY",
      tip = "select sound quality or turn sound off",
      values = { "No sound", "11kHz", "22kHz", "44kHz" },
      default = true,
      get = function()
        return state.frequency
      end,
      on_change = manual("frequency"),
    },
    api = {
      order = 30,
      kind = "choice",
      text = "SOUND SYSTEM",
      tip = "choose the sound system (SDL audio driver) to use",
      values = driver_names,
      get = function()
        return state.api
      end,
      on_change = manual("api"),
    },
    sound_volume = {
      order = 40,
      kind = "slider",
      text = "SOUND EFFECTS VOLUME",
      tip = "adjust volume of in-game sound effects",
      max = STEPS,
      get = sound.get,
      on_change = sound.on_change,
    },
    music_volume = {
      order = 50,
      kind = "slider",
      text = "MUSIC VOLUME",
      tip = "adjust volume of in-game music",
      max = STEPS,
      get = music.get,
      on_change = music.on_change,
    },
    apply = {
      order = 60,
      text = "APPLY",
      row = 4,
      tip = "activate selected options",
      action = function()
        setcvar("sam_bAutoAdjustAudio", state.auto - 1)
        if state.auto == 2 then
          audio_auto_adjust()
        else
          setcvar("snd_strDriver", drivers[state.api])
          set_sound_format(state.frequency - 1)
        end
        load()
        refresh()
      end,
    },
  },
}
