-- The difficulty levels, for every menu that offers them (`require "difficulties"`).
-- `level` is the engine's value (CSessionProperties::GameDifficulty, -1 to 3); a
-- game family adds or changes levels with base_script() (games/Sam1/difficulties.lua).
-- `unlock`, when set, is a shell symbol that has to be non-zero for the level to show.
local difficulties = {}

difficulties.levels = {
  tourist = { order = 10, level = -1, name = "Tourist", tip = "for non-FPS players" },
  easy = { order = 20, level = 0, name = "Easy", tip = "for unexperienced FPS players" },
  normal = { order = 30, level = 1, name = "Normal", tip = "for experienced FPS players", default = true },
  hard = { order = 40, level = 2, name = "Hard", tip = "for players who know the game" },
}

-- The levels on offer now, in order: the locked ones are left out.
function difficulties.list()
  local list = {}
  for id, d in pairs(difficulties.levels) do
    if not d.unlock or cvar(d.unlock) ~= 0 then
      local entry = { id = id }
      for k, v in pairs(d) do
        entry[k] = v
      end
      list[#list + 1] = entry
    end
  end
  table.sort(list, function(a, b)
    return a.order < b.order
  end)
  return list
end

-- The names of list(), for a choice, and the position of an engine level in it.
function difficulties.names()
  local names = {}
  for i, d in ipairs(difficulties.list()) do
    names[i] = d.name
  end
  return names
end
function difficulties.index(level)
  for i, d in ipairs(difficulties.list()) do
    if d.level == level then
      return i
    end
  end
  return 1
end
function difficulties.level(index)
  local d = difficulties.list()[index]
  return d and d.level or 1
end

return difficulties
