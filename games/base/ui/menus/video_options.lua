-- The video options: the choices wait for APPLY (see main.lua for the fields).
-- Window sizes follow the aspect ratio; a full screen mode asks to be kept.
local state, adapters, aspects

local function sizes()
  local a = aspects[state.aspect]
  return video_resolutions(a.w, a.h)
end

-- the list position of the entry matching `fits`, else the first
local function find(list, fits)
  for i, entry in ipairs(list) do
    if fits(entry) then
      return i
    end
  end
  return 1
end

local function load()
  local v = video_current()
  adapters = video_adapters()
  aspects = video_aspects()
  state = {
    api = 1,
    adapter = v.adapter + 1,
    setup = v.setup + 1,
    custom = v.setup == 3, -- "Custom" is offered only while it is the setting
    fullscreen = v.fullscreen and 2 or 1,
    borderless = v.borderless and 2 or 1,
    depth = v.depth + 1,
    changed = false,
  }
  state.aspect = find(aspects, function(a)
    return a.w == v.aspect_w and a.h == v.aspect_h
  end)
  state.resolution = find(sizes(), function(r)
    return r.w == v.width
  end)
end

-- what the adapter allows: some run only full screen, some only in 16 bits
local function constrain()
  local a = adapters[state.adapter] or {}
  if a.fullscreen_only then
    state.fullscreen, state.borderless = 2, 1
  end
  if state.fullscreen == 1 then
    state.depth = 1 -- a window takes the desktop's colours
  elseif a.only_16bit then
    state.depth = 2
  end
end

local function choice(order, row, text, tip, field, values, after)
  return {
    order = order,
    kind = "choice",
    row = row,
    text = text,
    tip = tip,
    values = values,
    get = function()
      return state[field]
    end,
    on_change = function(value)
      state[field] = value
      if after then
        after(value)
      end
      constrain()
      state.changed = true
      refresh()
    end,
  }
end

local function fullscreen_only()
  return (adapters[state.adapter] or {}).fullscreen_only
end

local function no_yes()
  return { "No", "Yes" }
end

local m = {
  name = "VideoOptions",
  title = "VIDEO",
  on_open = function()
    load()
    constrain()
  end,
  items = {
    api = choice(10, 0, "GRAPHICS API", "choose graphics API to be used", "api", { "OpenGL" }),
    adapter = choice(20, nil, "DISPLAY ADAPTER", "choose display adapter to be used", "adapter", function()
      local names = {}
      for i, a in ipairs(adapters) do
        names[i] = a.name
      end
      return names
    end),
    setup = choice(
      30,
      nil,
      "PREFERENCES",
      "balance between speed and rendering quality, depending on your system",
      "setup",
      function()
        local list = { "Speed", "Normal", "Quality" }
        if state.custom then
          list[4] = "Custom"
        end
        return list
      end
    ),
    aspect = choice(40, nil, "ASPECT RATIO", "select video aspect ratio", "aspect", function()
      local list = {}
      for i, a in ipairs(aspects) do
        list[i] = a.w .. ":" .. a.h
      end
      return list
    end, function()
      -- keep the window width, now at the new ratio
      local width = (sizes()[state.resolution] or {}).w
      state.resolution = find(sizes(), function(r)
        return r.w == width
      end)
    end),
    resolution = choice(50, nil, "RESOLUTION", "select video mode resolution", "resolution", function()
      local list = {}
      for i, r in ipairs(sizes()) do
        list[i] = r.w .. "x" .. r.h
      end
      return list
    end),
    fullscreen = choice(
      60,
      nil,
      "FULL SCREEN",
      "make game run in a window or in full screen",
      "fullscreen",
      no_yes,
      function(value)
        if value == 2 then
          state.borderless = 1
        end
      end
    ),
    borderless = choice(
      70,
      nil,
      "BORDERLESS MODE",
      "make game run in a borderless window",
      "borderless",
      no_yes,
      function(value)
        if value == 2 then
          state.fullscreen = 1
        end
      end
    ),
    depth = choice(80, nil, "BITS PER PIXEL", "select number of colors used for display", "depth", {
      "Desktop",
      "16 BPP",
      "32 BPP",
    }),
    rendering = {
      order = 90,
      box = "medium",
      offset = "mod",
      font = "medium",
      row = 8.5,
      text = "RENDERING OPTIONS",
      tip = "manually adjust rendering settings",
      action = actions.rendering_options,
    },
    apply = {
      order = 100,
      text = "APPLY",
      row = 7,
      tip = "apply selected options",
      enabled = function()
        return state.changed
      end,
      action = function()
        local r = sizes()[state.resolution]
        local a = aspects[state.aspect]
        video_apply({
          adapter = state.adapter - 1,
          setup = state.setup - 1,
          fullscreen = state.fullscreen == 2,
          borderless = state.borderless == 2,
          depth = state.depth - 1,
          width = r.w,
          height = r.h,
          aspect_w = a.w,
          aspect_h = a.h,
        })
        load()
        constrain()
        refresh()
      end,
    },
  },
}

-- what can be changed: an adapter list of one, a full-screen-only adapter, and
-- the colour depth (SDL always runs at the desktop's)
m.items.adapter.enabled = function()
  return #adapters > 1
end
m.items.fullscreen.enabled = function()
  return not fullscreen_only()
end
m.items.borderless.enabled = m.items.fullscreen.enabled
m.items.depth.enabled = false

return m
