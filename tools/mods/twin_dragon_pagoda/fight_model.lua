-- Plays the pagoda's seven fights many times with the mod's own scripts, stats and moves: the game's damage, hit,
-- critical and guard rules (status_rolls.c, command_actions.c) and a simple party that reads the chips. A played
-- party does better than this one, so read its numbers as one fight against another. fight_model.py runs it.
--
--   fight_model.py LEVEL STYLE RUNS [key=value ...]
-- STYLE: attack | heal (one heals or raises) | heal2 (one heals, another raises)
-- keys: mod (the mod's folder), pdef, pmdef (a member's defences), atk (its attack), extra (more members a lane
--       catches), smove (factor on the first member's blow), heal (HP a heal gives to each), cure=1 (a sleeper is
--       woken), aim (wise | boss | helpers), only (part of a fight's name), uses=1 (each move's share of the rounds),
--       p<move> (another power for that move)
-- another mod's fights: mod=<its folder> tables=<its move tables, comma-separated> fights=<name>:<enemy id>[+<id>...],...
local level, style, runs = tonumber(arg[1]), arg[2], tonumber(arg[3])
local o = { pdef = 270 + (level - 38) * 5, pmdef = 300 + (level - 38) * 5, extra = 1, smove = 2.2, heal = 1000,
  aim = 'wise', only = '', atk = 0, poison = 0, pchance = 40, tables = 'twin_dragons,guardians', fights = '' }
for i = 4, #arg do
  local k, v = arg[i]:match('^(%w+)=(.*)$')
  o[k] = tonumber(v) or v
end

-- Just enough of the enemy scripts' API to load enemies.lua and read what it gives.
local M = { enemies = {}, rows = {} }
local function names(kind)
  return setmetatable({}, { __index = function(_, k) return kind .. '.' .. k end })
end
files = { battle = { epevent = 'epevent' } }
element = { green = 0, red = 1, purple = 2, blue = 3, yellow = 4, silver = 5, none = 6 }
status = { poison = 0, death = 1, stone = 2, sleep = 3, confusion = 4, silence = 5, unconscious = 7, weak = 8 }
moves, spells, items, stat, flags = names('moves'), names('spells'), names('items'), names('stat'), names('flags')
member = { vyse = 0, aika = 1, fina = 2, drachma = 3, enrique = 4, gilder = 5 }
patch = setmetatable({
  enemy = function(_, id, t) M.enemies[id] = t end,
  event_battles = function(_, t) for k, v in pairs(t) do M.rows[k] = v end end,
}, { __index = function() return function() end end })
function attack(t) return { kind = 'attack', target = t } end
function guard() return { kind = 'guard' } end
function magic(s, t) return { kind = 'magic', what = s, target = t } end
function move(s, t) return { kind = 'move', what = s, target = t } end
function chance(n) return math.random(0, 99) < n end
target = setmetatable({}, { __index = function(_, k)
  return function(...) return { pick = k, args = { ... } } end
end })
user = setmetatable({}, { __index = function() return 0 end })
game = { party_level = function() return level end, flag = function(n) return n == 0xC17 and 1 or 0 end }
dofile(o.mod .. '/enemies.lua')
math.randomseed(20261224)

-- The mod's own moves, by number, as its tables have them.
local mv = {}
stat = { will = 1, magic_defense = 18 }
for t in o.tables:gmatch('[^,]+') do
  for n, m in pairs(dofile(o.mod .. '/tables/' .. t .. '.lua').moves) do
    mv[n] = { eff = m.effect or 0, tgt = m.targeting, v18 = m.value_18 or 0, pow = o['p' .. n] or m.power or 0,
      el = m.value_1c or -1, will = m.value_1d == 1, name = m.name, chance = m.status_chance or 0 }
  end
end

-- The party: 14,672 HP in all at level 38 (seen in a log), 105 a level a member.
local function party_hp(l) return 3668 + 105 * (l - 38) end
local function party_atk(l) return o.atk > 0 and o.atk or 349 + 6 * (l - 38) end

local rnd = math.random
local function roll(base, rating, guard)
  local x = math.max(base, 0) * (0.975 + 0.05 * rnd())
  if rating then x = x * rating / 10 end
  if guard then x = x / 2 end
  return math.min(9999, math.floor(x))
end

local fights = {
  { 'Ikazuchi', { 49 } }, { 'Utsusemi', { 50 } }, { 'Hayate', { 51, 52, 52 } }, { 'Shirasagi', { 53 } },
  { 'Raikirin', { 54 } }, { 'Kiri-orochi', { 55, 56, 56 } }, { 'Twins', { 57, 58 } },
}
if o.fights ~= '' then
  fights = {}
  for name, list in o.fights:gmatch('([^,:]+):([%d+]+)') do
    local ids = {}
    for one in list:gmatch('%d+') do ids[#ids + 1] = tonumber(one) end
    fights[#fights + 1] = { name, ids }
  end
end

local function play(ids, tally)
  local party, foes = {}, {}
  for i = 1, 4 do party[i] = { hp = party_hp(level), max = party_hp(level), atk = party_atk(level), slot = i } end
  local dealt, kos = 0, 0
  local function spawn(id)
    local e = M.enemies[id]
    local s = e.stats(game)
    return { id = id, hp = s.hp, max = s.hp, atk = s.derived[1], def = s.derived[2], mdef = s.derived[3],
      dodge = s.derived[5], will = s.stats[2], vigor = s.stats[3], agile = s.stats[4],
      el = { table.unpack(s.elements or { 10, 10, 10, 10, 10, 10 }) }, e = e, used = false }
  end
  for i, id in ipairs(ids) do foes[i] = spawn(id) end
  local round = 0
  local function alive(t) local n = 0 for _, m in ipairs(t) do if m.hp > 0 then n = n + 1 end end return n end
  local function pick(list, f)
    local best
    for _, m in ipairs(list) do if m.hp > 0 and (not best or f(m, best)) then best = m end end
    return best
  end
  local function any(list)
    local c = {}
    for _, m in ipairs(list) do if m.hp > 0 then c[#c + 1] = m end end
    return c[rnd(#c)]
  end
  local function aim(t, me, p)
    if p and p.aimed and p.aimed.hp > 0 then return p.aimed end
    if not t then return any(party) end
    if t.pick == 'party_best_magic' then return party[1].hp > 0 and party[1] or any(party) end
    if t.pick == 'party_best_attack' then return party[4].hp > 0 and party[4] or any(party) end
    if t.pick == 'party_least_hp' then return pick(party, function(a, b) return a.hp < b.hp end) end
    if t.pick == 'party_most_hp' then return pick(party, function(a, b) return a.hp > b.hp end) end
    if t.pick == 'enemy_least_hp' then return pick(foes, function(a, b) return a.hp < b.hp end) end
    if t.pick == 'self' then return me end
    if t.pick:find('^random_party_with') and t.args[1] == 0x400 then
      local want, c = t.pick == 'random_party_with_status', {}
      for _, m in ipairs(party) do if m.hp > 0 and (m.asleep or false) == want then c[#c + 1] = m end end
      if #c > 0 then return c[rnd(#c)] end
    end
    return any(party)
  end
  local function hurt(m, x)
    if m.hp <= 0 then return end
    m.hp = m.hp - x
    dealt = dealt + x
    if m.hp <= 0 then
      m.hp, kos = 0, kos + 1
      m.asleep, m.confused, m.poison, m.silent = false, false, false, false
    end
  end
  local battle = {
    round_is = function(n) return round == n end,
    round_at_least = function(n) return round >= n end,
    room_to_summon = function() return true end,
    spirit_at_most = function() return false end,
  }
  local enemies = {
    count_is = function(n) return alive(foes) == n end,
    count_at_most = function(n) return alive(foes) <= n end,
    any_hp_at_most = function(f)
      for _, e in ipairs(foes) do if e.hp > 0 and e.hp <= e.max * f then return true end end
      return false
    end,
  }
  local askparty = { count_with_status = function(bits)
      local n = 0
      for _, m in ipairs(party) do if m.hp > 0 and m.asleep and bits == 0x400 then n = n + 1 end end
      return n
    end, any_has_status = function() return false end, any_word0_positive = function() return false end }
  local function me(e)
    return {
      hp_percent = function() return math.floor(e.hp * 100 / e.max) end,
      hp_at_most = function(f) return e.hp <= e.max * f end,
      has_status = function() return false end,
      used_destruction_lately = function() return false end,
      word0_is_zero = function() return (e.regen or 0) == 0 end,
      used_healing_move = function() return false end,
      is_last_enemy = function() return alive(foes) == 1 end,
      used_move_this_round = function() return e.used end,
      show_part = function() end,
      set_elements = function(a, ...) e.el = type(a) == 'table' and { table.unpack(a) } or { a, ... } end,
    }
  end
  while round < 200 do
    round = round + 1
    for _, e in ipairs(foes) do
      if e.hp > 0 and e.e.round_begins then e.e.round_begins(me(e), battle, askparty, enemies) end
    end
    -- Phase 1: the party's orders, on what it can see now.
    local orders, healer, raised = {}, false, false
    local missing, low = 0, false
    for _, m in ipairs(party) do
      if m.hp > 0 then missing = missing + (m.max - m.hp); if m.hp < m.max * 0.5 then low = true end end
    end
    local dead
    for _, m in ipairs(party) do if m.hp <= 0 then dead = m end end
    for i = 4, 1, -1 do
      local m = party[i]
      if m.hp > 0 and not m.asleep and not m.confused then
        if style == 'heal2' and dead and not raised then orders[m] = 'raise'; raised = true
        elseif style == 'heal2' and not healer and (missing > 3000 or low) then orders[m] = 'heal'; healer = true
        elseif style == 'heal' and dead and not healer then orders[m] = 'raise'; healer = true
        elseif style == 'heal' and not healer and (missing > 4000 or low) then orders[m] = 'heal'; healer = true
        else orders[m] = 'attack' end
      end
    end
    local victim
    local boss = foes[1].hp > 0 and foes[1] or nil
    local function helper()
      return pick(foes, function(a, b)
        return (a ~= foes[1] and b == foes[1]) or ((a == foes[1]) == (b == foes[1]) and a.hp < b.hp)
      end)
    end
    if o.aim == 'helpers' or #ids == 1 then victim = helper()
    elseif o.aim == 'boss' then victim = boss or helper()
    elseif ids[1] == 51 then victim = (boss and boss.el[1] >= 10) and boss or helper()  -- him while the chips show it
    elseif ids[1] == 55 then victim = boss or helper()
    else victim = helper() end
    -- A cure for one who sleeps (cure=1): the healer's turn, or anyone's when the healer sleeps.
    if o.cure == 1 then
      local sleeper
      for _, m in ipairs(party) do if m.hp > 0 and m.asleep then sleeper = m end end
      if sleeper then
        for i = 4, 1, -1 do
          local m = party[i]
          if orders[m] and orders[m] ~= 'raise' then orders[m] = 'cure'; break end
        end
      end
    end
    -- Phase 2: each enemy decides.
    local plans = {}
    for _, e in ipairs(foes) do
      e.guarding = false
      if e.hp > 0 and not e.fresh then
        plans[e] = e.e.own_ai(me(e), battle, askparty, enemies)
        plans[e].aimed = plans[e].target and plans[e].target.pick ~= 'self' and aim(plans[e].target, e) or nil
        e.used = false
        if plans[e].kind == 'guard' then e.guarding = true end
      end
      e.fresh = false
    end
    -- The round, in a random order.
    local order = {}
    for m in pairs(orders) do order[#order + 1] = { p = m, k = rnd() } end
    for e in pairs(plans) do order[#order + 1] = { e = e, k = rnd() } end
    table.sort(order, function(a, b) return a.k < b.k end)
    for _, t0 in ipairs(order) do
      if alive(foes) == 0 or alive(party) == 0 then break end
      if t0.p and t0.p.hp > 0 and not t0.p.asleep then
        local m = t0.p
        if orders[m] == 'heal' then
          for _, q in ipairs(party) do if q.hp > 0 then q.hp = math.min(q.max, q.hp + o.heal) end end
        elseif orders[m] == 'cure' then
          for _, q in ipairs(party) do if q.hp > 0 and q.asleep then q.asleep = false; break end end
        elseif orders[m] == 'raise' then
          for _, q in ipairs(party) do if q.hp <= 0 then q.hp = math.floor(q.max / 2); break end end
        else
          local t = victim.hp > 0 and victim or any(foes)
          if rnd(0, 100) >= t.dodge / 2 then
            local crit = rnd(0, 100) <= 10
            local base = 2 * m.atk - (crit and 0 or t.def)
            if m == party[1] and o.smove > 1 then base = (2 * m.atk - t.def) * o.smove end
            local x = roll(base, 10, t.guarding)
            local best = math.max(table.unpack(t.el))
            if best < 10 then x = math.floor(x * best / 10) end  -- a shield on every stone cannot be got round
            t.hp = t.hp - x
          end
        end
      elseif t0.e and t0.e.hp > 0 then
        local e, p = t0.e, plans[t0.e]
        if p.kind == 'attack' then
          local t = aim(p.target, e, p)
          if t and rnd(0, 100) >= 10 then
            local crit = rnd(0, 100) <= e.agile
            hurt(t, roll(2 * e.atk - (crit and 0 or o.pdef)))
            t.asleep = false
          end
          tally.attack = (tally.attack or 0) + 1
        elseif p.kind == 'move' or p.kind == 'magic' then
          local key = tonumber(p.what) or tonumber(p.what:match('^moves%.(%d+)$')) or p.what:match('%.(.*)')
          local d = mv[key] or error('the model does not know the move ' .. tostring(key))
          if p.kind == 'move' then e.used = true end
          local said = d.name or key; tally[said] = (tally[said] or 0) + 1
          if d.eff == 43 then
            for i, f in ipairs(foes) do if f.hp <= 0 then
              foes[i] = spawn(d.v18 == 57 and 57 or ids[2])
              foes[i].fresh = false
              if d.v18 == 57 then foes[i].hp = math.floor(foes[i].max * (o.back or 40) / 100) end
              break end end
          elseif d.eff == 0x15 then
            if not e.up then e.up, e.atk, e.def = true, e.atk + e.atk // 4, e.def + e.def // 4 end
          elseif d.eff == 31 then
            local t = aim(p.target, e)
            t.hp = math.min(t.max, t.hp + (d.v18 > 0 and d.v18 or 1000))
          elseif d.eff == 9 then
            local t, r = aim(p.target, e, p), rnd(0, 99); if r >= 90 then r = 100 elseif r < 10 then r = 0 end
            if e.will * r / o.pmdef > d.chance then t.asleep = true; tally.slept = (tally.slept or 0) + 1 end
          elseif d.eff == 11 then
            local t = aim(p.target, e); if rnd(0, 99) >= 10 then t.confused = true end
          elseif d.eff == 5 then
            for _, t in ipairs(party) do if t.hp > 0 and rnd() < 0.6 then hurt(t, t.hp) end end
          elseif d.eff == 6 then
            local t = aim(p.target, e); if t then hurt(t, t.hp) end
          elseif d.eff == 68 and rnd() < 0.4 then
            local t = aim(p.target, e); if t then hurt(t, t.hp) end
          elseif d.eff == 33 then e.regen = 600
          elseif d.pow > 0 then
            local base
            if d.eff == 0x47 then
              local t, r = aim(p.target, e), rnd(0, 99); if r >= 90 then r = 100 elseif r < 10 then r = 0 end
              tally.silenced = (tally.silenced or 0) + (e.will * r / o.pmdef > d.chance and 1 or 0)
            end
            if p.kind == 'magic' or d.will then base = 2 * (e.will + d.pow) - o.pmdef
            else base = (2 * e.atk - o.pdef) * d.pow / 10 end
            if d.tgt == 2 then
              for _, t in ipairs(party) do if t.hp > 0 then
                hurt(t, roll(base)); t.asleep = false
                if d.eff == 0x46 and t.hp > 0 then
                  local r = rnd(0, 99); if r >= 90 then r = 100 elseif r < 10 then r = 0 end
                  if e.will * r / o.pmdef > d.chance then
                    t.confused, tally.confused = true, (tally.confused or 0) + 1
                  end
                end
                if d.eff == 4 and o.poison > 0 and t.hp > 0 then
                  local r = rnd(0, 99); if r >= 90 then r = 100 elseif r < 10 then r = 0 end
                  if e.will * r / o.pmdef > o.pchance then t.poison = 3 end
                end
              end end
            else
              local t = aim(p.target, e, p)
              if key == 336 and not t.asleep then tally.woken = (tally.woken or 0) + 1 end
              hurt(t, roll(base)); t.asleep = false
              if d.tgt ~= 1 then
                local n = o.extra
                for _, q in ipairs(party) do if n > 0 and q ~= t and q.hp > 0 then
                  hurt(q, roll(base))
                  q.asleep, n = false, n - 1
                end end
              end
            end
          end
        else
          tally.guard = (tally.guard or 0) + 1
        end
      end
    end
    for _, e in ipairs(foes) do if e.hp > 0 and e.regen then e.hp = math.min(e.max, e.hp + e.regen) end end
    for _, m in ipairs(party) do if m.confused and rnd(0, 99) < 25 then m.confused = false end end
    for _, m in ipairs(party) do if m.poison and m.hp > 0 then
      hurt(m, o.poison); m.poison = m.poison and m.poison > 1 and m.poison - 1 or false
    end end
    if alive(foes) == 0 then return true, round, dealt, kos end
    if alive(party) == 0 then return false, round, dealt, kos end
  end
  return false, round, dealt, kos
end

print(('party L%d (%d HP a member, attack %d, defences %d and %d), %s, extra %d, smove %.1f, heal %d'):format(level,
  party_hp(level), party_atk(level), o.pdef, o.pmdef, style, o.extra, o.smove, o.heal))
for _, f in ipairs(fights) do
  if f[1]:find(o.only, 1, true) then
    local wins, rounds, dmg, ko = 0, 0, 0, 0
    local tally = {}
    for _ = 1, runs do
      local w, r, d, k = play(f[2], tally)
      if w then wins = wins + 1 end
      rounds, dmg, ko = rounds + r, dmg + d, ko + k
    end
    local uses = {}
    for k, v in pairs(tally) do uses[#uses + 1] = ('%s %.0f'):format(k, 100 * v / rounds) end
    table.sort(uses)
    local hp = 0
    for _, id in ipairs(f[2]) do hp = hp + M.enemies[id].stats(game).hp end
    print(('  %-12s %6d HP  win %5.1f%%  rounds %5.1f  %4.1f%% of the party a round  KOs %4.1f%s'):format(f[1], hp,
      100 * wins / runs, rounds / runs, 100 * dmg / rounds / (4 * party_hp(level)), ko / runs,
      o.uses and '   | ' .. table.concat(uses, ', ') or ''))
  end
end
