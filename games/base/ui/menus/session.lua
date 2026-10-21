-- The items Start Server and Start Split Screen share: the game type, the
-- difficulty (from difficulties.lua) and the level, each writing its setting as
-- it changes.
local difficulties = require("difficulties")
local session = {}

function session.game_type(order, row)
  return {
    order = order,
    kind = "choice",
    row = row,
    text = "Game type:",
    tip = "choose type of multiplayer game",
    values = game_types,
    get = function()
      return cvar("gam_iStartMode") + 1
    end,
    on_change = function(value)
      setcvar("gam_iStartMode", value - 1)
      validate_level(value - 1) -- a level the game type can be played on
      refresh()
    end,
  }
end

function session.difficulty(order)
  return {
    order = order,
    kind = "choice",
    text = "Difficulty:",
    tip = "choose difficulty level",
    values = difficulties.names,
    get = function()
      return difficulties.index(cvar("gam_iStartDifficulty"))
    end,
    on_change = function(value)
      setcvar("gam_iStartDifficulty", difficulties.level(value))
    end,
  }
end

function session.level(order, action)
  return {
    order = order,
    box = "medium",
    offset = "mod",
    font = "medium",
    align = -1,
    caption = "Level:",
    tip = "choose the level to start",
    text = function()
      return level_title(custom_level())
    end,
    action = action,
  }
end

function session.game_options(order, action)
  return {
    order = order,
    box = "medium",
    offset = "mod",
    font = "medium",
    text = "Game options",
    tip = "adjust game rules",
    action = action,
  }
end

return session
