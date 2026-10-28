-- The difficulty levels, for every menu that offers them (`require "difficulties"`).
-- Each level is difficulties/<id>.lua in any layer: `level` is the engine's value
-- (CSessionProperties::GameDifficulty, -1 to 3); a game family adds or changes
-- levels in its own layer (games/Sam1/difficulties/), and one returning false takes a
-- level out.
-- `unlock`, when set, is a shell symbol that has to be non-zero for the level to show.
local difficulties = {}

difficulties.levels = items("difficulties")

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
