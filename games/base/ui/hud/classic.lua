-- The classic Serious Sam HUD: health and armor at the bottom left, the current
-- weapon and ammo in the middle, the ammo list and powerups at the bottom right,
-- the weapon-change row above them, the oxygen and boss bars at the top, and the
-- score, high score and unread messages.
--
-- A preset script calls `classic.preset{...}` with its layout; the numbers are in
-- 640x480 HUD units. `hud` holds the drawing primitives and the frame's metrics,
-- `p` the player's state (see Entities/Common/HUD.cpp, HUD_LuaPlayer).

local classic = {}

-- Defaults for every layout key; a preset names only what it changes.
classic.defaults = {
  unit = 32,
  advance = 36,
  next = 40, -- icon box size and the steps between boxes
  left = 6,
  top = 6, -- screen margins
  border_scale = 0.7, -- border scale, shared by every block
  health = 0.5,
  armor = 0.5,
  ammo = 0.5,
  ammo_list = 0.5, -- per-block icon/text scale
  weapon_row = nil, -- weapon-change row icons; nil = by hud_bWeaponsIconScale
  weapon_empty_border = 0.9, -- border of a weapon with no ammo in that row
  ammo_medium = 0.30,
  ammo_low = 0.15, -- current-ammo value colour thresholds
  ammo_x = 175,
  weapon_only_x = 205, -- current weapon box, with and without ammo
  col_adjust = 0, -- ammo value column shift at hud_fScaling 0.5
  armor_row_offset = 0, -- added to the armor row's height factor
  kills = true, -- single-player enemies counter
  players_row = false, -- player list starts one row lower
  messages_at_top = false, -- unread-messages box at the top, sliding down
  messages_above_powerups = false, -- bottom box over the powerup row, not on it
  tint_icons = false, -- icons in the HUD colour (TFE) instead of white
  tint_values = false, -- value colours are the HUD colour, not a gradient
  mana_icon = false, -- deathmatch mana row shows its icon
}

-- A copy of `base` with `changes` applied.
function classic.extend(base, changes)
  local l = {}
  for k, v in pairs(base) do
    l[k] = v
  end
  for k, v in pairs(changes or {}) do
    l[k] = v
  end
  return l
end

local function ceil_int(v)
  return string.format("%d", math.ceil(v))
end
local function trunc(v)
  return v >= 0 and math.floor(v) or math.ceil(v)
end
local function clamp(v, lo, hi)
  if v < lo then
    return lo
  elseif v > hi then
    return hi
  end
  return v
end

-- x of an icon whose box (width boxw) is centred at x+adv, so the pair sits in the
-- middle of the screen
local function centered_pair(adv, boxw, half)
  return 320 - (adv + boxw / 2 - half) / 2
end

function classic.draw(hud, p, l)
  local c = hud.colors
  local master = hud.master
  local function icon_color(col)
    if l.tint_icons then
      return col
    end
    return c.white
  end

  -- value colours: a gradient, or the HUD colour throughout
  local colMax, colTop = c.bluegreen_light, c.orange_light
  local colMid = hud.lerp_color(colTop, c.red, 0.5)
  if l.tint_values then
    colMax, colTop, colMid = master, master, master
  end
  local colBorder = hud.border_color

  local scaling = hud.scaling()
  local chrUnit = hud.char_width * scaling
  local top, left = l.top, l.left
  local bottom = trunc(480 * hud.wide - top)
  local right = 640 - left
  local oneUnit = l.unit * scaling
  local advUnit = l.advance * scaling
  local nextUnit = l.next * scaling
  local halfUnit = oneUnit * 0.5
  local value, norm, col, row, colDefault, dx, dy, _

  -- health
  value = math.max(p.health, 0) -- never show negative health
  norm = value / p.top_health
  if value > 300 then
    value = 999
  end
  local str = ceil_int(value)
  hud.adjust(l.health)
  hud.transitions(colMax, colTop, colMid, c.red, 0.5, 0.25)
  row = bottom - halfUnit
  col = left + halfUnit
  colDefault, dx, dy = hud.shaker(5, value, "health")
  hud.adjust(l.border_scale)
  hud.border(col + dx, row + dy, oneUnit, oneUnit, colBorder)
  col = col + advUnit + chrUnit * 3 / 2 - halfUnit
  hud.border(col, row, chrUnit * 3, oneUnit, colBorder)
  hud.adjust(l.health)
  hud.text(col, row, str, colDefault, norm)
  col = col - (advUnit + chrUnit * 3 / 2 - halfUnit)
  hud.icon(col + dx, row + dy, hud.tex.health, icon_color(master), norm, true)

  -- armor, when there is any
  value = p.armor
  if value > 0 then
    norm = value / p.top_armor
    str = ceil_int(value)
    hud.transitions(colMax, colTop, colMid, c.lgray, 0.5, 0.25)
    row = bottom - (nextUnit + halfUnit) * (hud.armor_height + l.armor_row_offset)
    col = left + halfUnit
    -- the value keeps its value colour; the shake only moves the box
    _, dx, dy = hud.shaker(3, value, "armor")
    hud.adjust(l.border_scale)
    hud.border(col + dx, row + dy, oneUnit, oneUnit, colBorder)
    col = col + advUnit + chrUnit * 3 / 2 - halfUnit
    hud.border(col, row, chrUnit * 3, oneUnit, colBorder)
    hud.adjust(l.armor)
    hud.text(col, row, str, nil, norm)
    col = col - (advUnit + chrUnit * 3 / 2 - halfUnit)
    -- the icon for the armor's size: the first whose cut the value doesn't pass
    local icons, cuts, i = hud.tex.armor, hud.tex.armor_cuts, 1
    while i < #icons and i <= #cuts and value > cuts[i] + 0.5 do
      i = i + 1
    end
    hud.icon(col + dx, row + dy, icons[i], icon_color(master), norm, false)
  end

  -- the current weapon, with its ammo when it uses any
  if p.has_ammo_weapon and not p.infinite_ammo then
    value = p.ammo
    norm = value / p.max_ammo
    str = ceil_int(value)
    hud.transitions(colMax, colTop, colMid, c.red, l.ammo_medium, l.ammo_low)
    local drawAmmoIcon = hud.scaling() <= 1
    row = bottom - halfUnit
    -- the legacy HUD shifted the value half again further once scaled up
    local colAdjustment = l.col_adjust * (cvar("hud_fScaling") > 0.5 and 1.5 or 1)
    col = l.ammo_x + halfUnit
    _, dx, dy = hud.shaker(4, value, "ammo")
    hud.adjust(l.border_scale)
    hud.border(col + dx, row + dy, oneUnit * 1.5, oneUnit, colBorder)
    col = col + advUnit + chrUnit * 3 / 2 - halfUnit
    col = col + colAdjustment
    hud.border(col, row, chrUnit * 3, oneUnit, colBorder)
    col = col - colAdjustment
    if drawAmmoIcon then
      col = col + advUnit + chrUnit * 3 / 2 - halfUnit
      hud.border(col, row, oneUnit, oneUnit, colBorder)
      hud.adjust(l.ammo)
      hud.icon(col, row, p.ammo_tex, icon_color(master), norm, true)
      col = col - (advUnit + chrUnit * 3 / 2 - halfUnit)
    end
    hud.adjust(l.ammo)
    col = col + colAdjustment
    hud.text(col, row, str, nil, norm)
    col = col - colAdjustment
    col = col - (advUnit + chrUnit * 3 / 2 - halfUnit)
    hud.icon(col + dx, row + dy, p.weapon_tex, icon_color(master), norm, not drawAmmoIcon)
  elseif p.has_weapon then
    -- knife or colt: ammo is irrelevant
    row = bottom - halfUnit
    col = l.weapon_only_x + halfUnit
    hud.adjust(l.border_scale)
    hud.border(col, row, oneUnit * 1.5, oneUnit, colBorder)
    hud.adjust(l.ammo)
    hud.icon(col, row, p.weapon_tex, icon_color(master), norm, false)
  end

  -- the ammo list, from the right, with the serious bomb first
  hud.transitions(colMax, colTop, colMid, c.red, 0.5, 0.25)
  hud.scaling(math.max(hud.scaling() * 0.8, 0.5))
  local oneUnitS, advUnitS, halfUnitS = oneUnit * 0.8, advUnit * 0.8, halfUnit * 0.8
  row = bottom - halfUnitS
  col = right - halfUnitS
  local barPos = halfUnitS * 0.7

  local bombs = p.bombs
  local bombFiring = false
  local BOMB_FIRE_TIME = 1.5
  if p.bomb_fired + BOMB_FIRE_TIME > hud.lerped_now then
    bombs = math.min(bombs + 1, 3)
    bombFiring = true
  end
  if bombs > 0 then
    norm = bombs / 3
    local colBombBorder, colBombIcon = master, c.white
    local colBombBar = bombs == 1 and c.red or hud.text_color
    if bombFiring then
      local f = (hud.lerped_now - p.bomb_fired) / BOMB_FIRE_TIME
      colBombBorder = hud.lerp_color(colBombBorder, c.red, f)
      colBombIcon = hud.lerp_color(colBombIcon, c.red, f)
      colBombBar = hud.lerp_color(colBombBar, c.red, f)
    end
    hud.adjust(l.border_scale)
    hud.border(col, row, oneUnitS, oneUnitS, colBombBorder)
    hud.adjust(l.ammo_list)
    hud.icon(col, row, hud.tex.serious_bomb, colBombIcon, norm, false)
    hud.bar(col + barPos, row, trunc(oneUnitS / 5), trunc(oneUnitS - 2), "down", colBombBar, norm)
    col = col - advUnitS
  end

  if not p.infinite_ammo then
    for _, a in ipairs(p.ammo_list) do
      if a.amount > 0 or a.has_weapon then
        local colIcon = icon_color(master)
        if a.amount == 0 then
          colIcon = hud.ammo_empty
        end
        if a.current then
          colIcon = c.white
        end
        norm = a.amount / a.max
        local colBar
        colBar, _, dy = hud.shaker(4, a.amount, a.slot) -- the list only shakes up and down
        hud.adjust(l.border_scale)
        hud.border(col, row + dy, oneUnitS, oneUnitS, colBorder)
        hud.adjust(l.ammo_list)
        hud.icon(col, row + dy, a.tex, colIcon, norm, false)
        hud.bar(col + barPos, row + dy, trunc(oneUnitS / 5), trunc(oneUnitS - 2), "down", colBar, norm)
        col = col - advUnitS
      end
    end
  end

  -- powerups running out, in the row above
  hud.transitions(colMax, colTop, colMid, c.red, 0.66, 0.33)
  row = bottom - oneUnitS - advUnitS
  local rowPowerupsTop = row - halfUnitS
  col = right - halfUnitS
  for _, u in ipairs(p.powerups) do
    local left_ = u["until"] - hud.now
    if left_ > 0 then
      norm = left_ / u.max
      hud.adjust(l.border_scale)
      hud.border(col, row, oneUnitS, oneUnitS, colBorder)
      hud.adjust(l.ammo_list)
      hud.icon(col, row, u.tex, icon_color(master), norm, true)
      hud.bar(col + barPos, row, trunc(oneUnitS / 5), trunc(oneUnitS - 2), "down", nil, norm)
      hud.powerup_sound(norm)
      col = col - advUnitS
    end
  end

  if p.single_player and cvar("hud_bShowKills") ~= 0 and l.kills then
    hud.enemies(oneUnit)
  end

  -- the weapon-change row, while a change is in progress
  hud.scaling(cvar("hud_fScaling"))
  local onScreen = clamp(cvar("hud_tmWeaponsOnScreen"), 0, 10)
  if hud.now - p.weapon_change < onScreen then
    row = bottom - halfUnit - 3 * nextUnit
    col = 320 - (#p.weapons * advUnit - halfUnit) / 2
    local rowIconScale = l.weapon_row or (cvar("hud_bWeaponsIconScale") ~= 0 and 0.75 or 0.5)
    for _, w in ipairs(p.weapons) do
      local colWeaponBorder = master
      local colIcon = l.tint_icons and master or hud.weapon_icon
      if w.wanted then
        colIcon, colWeaponBorder = hud.weapon_selected, hud.weapon_selected
      end
      if w.empty then
        hud.adjust(l.weapon_empty_border)
        hud.border(col, row, oneUnit, oneUnit, hud.weapon_empty)
        hud.adjust(rowIconScale)
        hud.icon(col, row, w.tex, hud.weapon_empty, 1, false)
      else
        hud.adjust(1)
        hud.border(col, row, oneUnit, oneUnit, colWeaponBorder)
        hud.adjust(rowIconScale)
        hud.icon(col, row, w.tex, colIcon, 1, false)
      end
      col = col + advUnit
    end
  end
  hud.adjust(1)

  -- the top of the screen uses smaller icons
  local upperSize = math.max(hud.scaling() * 0.5, 0.5) / hud.scaling()
  hud.scaling(hud.scaling() * upperSize)
  chrUnit = chrUnit * upperSize
  oneUnit = oneUnit * upperSize
  halfUnit = halfUnit * upperSize
  advUnit = advUnit * upperSize
  nextUnit = nextUnit * upperSize

  -- oxygen, while holding breath
  local oxygenOnScreen = false
  value = p.oxygen
  local oldBars = cvar("hud_bOldBarPositions") ~= 0
  if p.breathing and value < 30 then
    row = top + oneUnit + nextUnit
    local adv = advUnit + oneUnit * 4 / 2 - halfUnit
    col = oldBars and 280 or centered_pair(adv, oneUnit * 4, halfUnit)
    hud.transitions(colMax, colTop, colMid, c.red, 0.5, 0.25)
    norm = math.max(value / 30, 0)
    hud.border(col, row, oneUnit, oneUnit, colBorder)
    hud.border(col + adv, row, oneUnit * 4, oneUnit, colBorder)
    hud.bar(col + adv, row, trunc(oneUnit * 4 * 0.975), trunc(oneUnit * 0.9375), "left", nil, norm)
    hud.icon(col, row, hud.tex.oxygen, icon_color(master), norm, true)
    oxygenOnScreen = true
  end

  -- the boss's health, or the level's enemy counter
  if p.boss > 0 then
    hud.transitions(colMax, colMax, colTop, c.red, 0.5, 0.25)
    row = top + oneUnit + nextUnit
    local adv = advUnit + oneUnit * 16 / 2 - halfUnit
    col = oldBars and 184 or centered_pair(adv, oneUnit * 16, halfUnit)
    if oxygenOnScreen then
      row = row + nextUnit
    end
    hud.border(col, row, oneUnit, oneUnit, colBorder)
    hud.border(col + adv, row, oneUnit * 16, oneUnit, colBorder)
    hud.bar(col + adv, row, trunc(oneUnit * 16 * 0.995), trunc(oneUnit * 0.9375), "left", nil, p.boss)
    hud.icon(col, row, hud.tex.health, icon_color(master), p.boss, false)
  end

  -- the multiplayer list (C++), which also gives the score and mana colours
  local list = hud.players(oneUnit, l.players_row)
  local colScore, colMana = list.score, list.mana

  local widthAdj = 8
  local score, mana = p.score, p.mana
  if p.frag_match then
    if not p.show_match_info then
      widthAdj = 4
    end
    score, mana = p.kills, p.deaths
  elseif p.cooperative then
    score = list.score_sum -- the squad's score
  end

  local showScore = cvar("hud_bShowScore") ~= 0
  if showScore then
    row = top + halfUnit
    col = left + halfUnit
    local adv = advUnit + chrUnit * widthAdj / 2 - halfUnit
    hud.border(col, row, oneUnit, oneUnit, colBorder)
    hud.border(col + adv, row, chrUnit * widthAdj, oneUnit, colBorder)
    hud.text(col + adv, row, string.format("%d", score), colScore, 1)
    hud.icon(col, row, hud.tex.frags, icon_color(colScore), 1, false)
  end

  if p.score_match or p.frag_match then
    row = top + nextUnit + halfUnit * hud.frag_height
    col = left + halfUnit
    local adv = advUnit + chrUnit * widthAdj / 2 - halfUnit
    hud.border(col, row, oneUnit, oneUnit, colBorder)
    hud.border(col + adv, row, chrUnit * widthAdj, oneUnit, colBorder)
    hud.text(col + adv, row, string.format("%d", mana), colMana, 1)
    if l.mana_icon then
      hud.icon(col, row, hud.tex.deaths, icon_color(colMana), 1, false)
    end
  end

  if (p.single_player or p.cooperative) and showScore then
    -- the high score, coloured while beaten
    local beating = p.score > p.high_score
    row = top + halfUnit
    col = 320 - oneUnit - chrUnit * 8 / 2
    local adv = advUnit + chrUnit * 8 / 2 - halfUnit
    hud.border(col, row, oneUnit, oneUnit, colBorder)
    hud.border(col + adv, row, chrUnit * 8, oneUnit, colBorder)
    hud.text(col + adv, row, string.format("%d", math.max(p.high_score, p.score)), nil, beating and 0 or 1)
    hud.icon(col, row, hud.tex.hiscore, icon_color(master), 1, false)

    -- unread messages; a new one slides into the middle and back
    if cvar("hud_bShowMessages") ~= 0 and p.unread > 0 then
      local atTop = l.messages_at_top
      local abovePowerups = l.messages_above_powerups or cvar("hud_bMessagesAbovePowerups") ~= 0
      if atTop then
        row = top + halfUnit
      elseif abovePowerups then
        row = rowPowerupsTop - halfUnit - 2
      else
        row = bottom - (nextUnit + halfUnit) * hud.armor_height - 21
      end
      col = right - halfUnit - advUnit - chrUnit * 4
      local tmIn, tmOut, tmStay = 0.5, 0.5, 2.0
      local delta = hud.lerped_now - p.inbox_time
      local colMsg = master
      if delta > 0 and delta < tmIn + tmStay + tmOut and p.single_player then
        local ratio
        if delta < tmIn then
          ratio = delta / tmIn
        elseif delta > tmIn + tmStay then
          ratio = (tmIn + tmStay + tmOut - delta) / tmOut
        else
          ratio = 1
        end
        if atTop then
          row = row + advUnit * 5 * ratio
        else
          row = row - advUnit * 5 * ratio
        end
        local mid = centered_pair(advUnit + chrUnit * 4 / 2 - halfUnit, chrUnit * 4, halfUnit)
        col = col + (mid - col) * ratio
        colMsg = hud.lerp_color(master, c.white + 0xFF, ratio)
      end
      local advMsg = advUnit + chrUnit * 4 / 2 - halfUnit
      hud.border(col, row, oneUnit, oneUnit, colMsg)
      hud.border(col + advMsg, row, chrUnit * 4, oneUnit, colMsg)
      hud.text(col + advMsg, row, string.format("%d", p.unread), colMsg, 1)
      hud.icon(col, row, hud.tex.message, icon_color(colMsg), 0, true)
    end
  end
end

-- A preset: its layout over the defaults, and the draw that uses it.
function classic.preset(layout)
  local l = classic.extend(classic.defaults, layout)
  return {
    layout = l,
    draw = function(hud, p)
      classic.draw(hud, p, l)
    end,
  }
end

return classic
