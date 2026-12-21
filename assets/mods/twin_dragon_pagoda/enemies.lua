-- The Twin Dragon Pagoda's seven fights (docs/twin-dragon-pagoda.md, slice 3): the six
-- scale guardians and the twin dragons, all on story battle row 255, which no disc script
-- asks for. A guardian's altar sets its fight's flag (0xD20 to 0xD26) before it asks for
-- row 255, and the row's function picks the fight by that flag ("A row that changes with
-- the story" in docs/modding/enemy-scripts.md); the room clears the flag when the party
-- comes back. Every enemy here is a copy (copy_of) under an id battle/epevent does not use
-- (49 to 58), so no battle of the game changes.
--
-- Borrowed looks until slice 7 brings new models: a copy looks like its source and can only
-- do what its source's program does (its model has those motions alone), so each guardian
-- is built from a story enemy whose moves fit it:
--
--   fight            flag    id  source                  what it does here
--   Ikazuchi         0xD20   49  131, the prison warden   Drum Roll (guards a turn), then
--                                                        Electres on the party; Tackle on
--                                                        the hardest hitter; below half it
--                                                        winds up every other turn
--   Utsusemi         0xD21   50  223, Fira                Turning Mirror (each round it
--                                                        shrugs off another Moon Stone; the
--                                                        chips show which), Sacrum below
--                                                        half, Sylenis, Noxus, Drilnos
--   Hayate           0xD22   51  193, Daikokuya           two crow tengu (52, copies of 248)
--                                                        at his side; calls a fallen one back
--                                                        (Bodyguard, summon_instead); the
--                                                        wind shields him while both stand;
--                                                        Golden Flurry (blue, may confuse)
--   Shirasagi        0xD23   53  137, Diatrima            Ring of Sleep, Feather Slash,
--                                                        Circle of Panic; folds its wings
--   Raikirin         0xD24   54  128, Antonio             Heaven's Lance: Assess Damage, then
--                                                        Thunder of Fury; below half, the
--                                                        Storm Mantle (no yellow, weak green)
--   Kiri-orochi      0xD25   55  147, Muraji              two mist shades (56, copies of 100);
--                                                        calls a fallen one back two rounds
--                                                        later, every round once alone; Sacres
--                                                        on the weakest; Wevlum
--   Kinryu, Ginryu   0xD26   57, 58  150, Horsid (both)   the gold dragon: Blast Breath every
--                                                        third round, Terrible Bite; Ginryu
--                                                        quicker and lighter; the last one
--                                                        standing rages
--
-- Ginryu's healing and calling its twin back are left for slice 7: Horsid's program has no
-- heal and no summon, and no other story enemy with both looks like a dragon.
--
-- Numbers are worked out as the battle loads ("Stats that follow the story"), as the
-- Six-Moon Ring's echoes are: from the party's level, never below the floor's (36, 38, 40,
-- and 42 on the summit, about where the story is once the Delphinus flies above the high
-- clouds), on a curve of boss HP by level; each floor's pair a step up from the last.

local floor_level = { 36, 38, 40, 42 }

-- A boss's HP by level (the Six-Moon Ring's curve): straight lines between these points.
local boss_hp = { { 1, 500 }, { 6, 1500 }, { 10, 3000 }, { 14, 4300 }, { 20, 6500 },
  { 25, 8000 }, { 30, 10500 }, { 35, 14500 }, { 38, 19500 }, { 40, 22500 }, { 60, 35000 } }

local function boss_hp_at(level)
  local points = boss_hp
  if level <= points[1][1] then return points[1][2] end
  local i = 2
  while i < #points and level > points[i][1] do i = i + 1 end
  local a, b = points[i - 1], points[i]
  return a[2] + (b[2] - a[2]) * (level - a[1]) / (b[1] - a[1])
end

local function whole(x)
  return math.floor(x + 0.5)
end

-- A pagoda enemy's stats: floor 1 to 4; lean is its leaning on each line (attack, will,
-- vigor, defense, magic defense, quick); share its part of a boss of the level's HP and
-- rewards; hit, dodge and agile its own; might scales attack and will; colour and elements
-- its Moon Stone and ratings (green, red, purple, blue, yellow, silver; 10 normal, lower
-- resists, higher is weak).
local function pagoda_stats(floor, lean, share, hit, dodge, agile, might, colour, elements)
  return function(game)
    local level = math.max(floor_level[floor], game.party_level())
    local power = might or 1
    local function line(base, k, extra) return whole(base * lean[k] * extra) end
    return {
      element = colour,
      elements = elements,
      hp = whole(boss_hp_at(level) * share),
      exp = math.min(65535, whole(2.7 * level * level * 1.4 * share)),
      gold = math.min(65535, whole(30 * level * 1.8 * share)),
      stats = {
        level,
        line(3.4 * level + 12, 2, power),
        line(3.5 * level + 10, 3, 1),
        agile,
        line(4 * level + 25, 6, 1),
      },
      derived = {
        line(12 * level + 30, 1, power),
        line(9.5 * level + 20, 4, 1),
        line(9.5 * level + 20, 5, 1),
        hit,
        dodge,
      },
      drops = { { chance = -1, count = -1, item = -1 }, { chance = -1, count = -1, item = -1 } },
    }
  end
end

-- The ids, and the flag of each fight.
local id = {
  ikazuchi = 49, utsusemi = 50, hayate = 51, crow = 52, shirasagi = 53, raikirin = 54,
  kiri = 55, shade = 56, kinryu = 57, ginryu = 58,
}

local function row(enemies, options)
  local slots = {
    { kind = 254, x = 4, y = 8 },
    { kind = 254, x = 6, y = 8 },
    { kind = 254, x = 3, y = 7 },
    { kind = 254, x = 7, y = 7 },
  }
  for i = 1, 7 do
    slots[4 + i] = enemies[i] or { kind = 255, x = -1, y = -1 }
  end
  local r = { group = 12, slots = slots, formation = 242, event_04 = 1, event_05 = 1 }
  for k, v in pairs(options or {}) do
    r[k] = v
  end
  return r
end

local fights = {
  { 0xD20, row({ { kind = id.ikazuchi, x = 5, y = 2 } }) },
  { 0xD21, row({ { kind = id.utsusemi, x = 5, y = 2 } }) },
  { 0xD22, row({
      { kind = id.hayate, x = 5, y = 2 },
      { kind = id.crow, x = 3, y = 3 },
      { kind = id.crow, x = 7, y = 3 },
    }, { summons_fill_fallen = true, summon_instead = { [248] = id.crow } }) },
  { 0xD23, row({ { kind = id.shirasagi, x = 5, y = 2 } }) },
  { 0xD24, row({ { kind = id.raikirin, x = 5, y = 2 } }) },
  { 0xD25, row({
      { kind = id.kiri, x = 5, y = 2 },
      { kind = id.shade, x = 3, y = 3 },
      { kind = id.shade, x = 7, y = 3 },
    }, { summons_fill_fallen = true, summon_instead = { [60] = id.shade } }) },
  { 0xD26, row({
      { kind = id.kinryu, x = 3, y = 2 },
      { kind = id.ginryu, x = 7, y = 2 },
    }) },
}

patch.event_battles(files.battle.epevent, {
  [255] = function(game)
    for _, fight in ipairs(fights) do
      if game.flag(fight[1]) == 1 then return fight[2] end
    end
  end,
})

-- A fight's own count of its rounds: own_ai is asked once a round, on the enemy's turn,
-- and the count starts again in round 1 (it is kept between battles otherwise).
local function counter()
  local c = { round = 0 }
  function c.tick(battle)
    if battle.round_is(1) then c.round = 0 end
    c.round = c.round + 1
    return c.round
  end
  return c
end

-- Gold I: Ikazuchi, the Thunder Oni. Weak to green, resists yellow.
local ika = counter()
local ika_wound = false
patch.enemy(files.battle.epevent, id.ikazuchi, {
  copy_of = 131,
  stats = pagoda_stats(1, { 1.15, 0.9, 1.1, 1.1, 0.9, 0.9 }, 0.45, 100, 10, 15, 1.0,
    element.yellow, { 15, 10, 10, 10, 4, 10 }),
  own_ai = function(self, battle, party, enemies)
    local r = ika.tick(battle)
    if r == 1 then ika_wound = false end
    if ika_wound then
      ika_wound = false
      return magic(spells.electres, target.random_party())        -- Thunderclap
    end
    local every = 4
    if self.hp_percent() < 50 then every = 2 end
    if r % every == 0 then
      ika_wound = true
      return guard()                                               -- Drum Roll
    end
    if chance(41) then return move(moves.tackle, target.party_best_attack()) end  -- Club Smash
    if chance(21) then return move(moves.sonic_wave, target.random_party()) end
    return attack(target.random_party())
  end,
})

-- Silver I: Utsusemi, the Mirror Maiden. Each round her mirror turns to another Moon
-- Stone, which she then all but shrugs off; Moonlight (Sacrum) below half, at most every
-- third round of hers.
local mirror = {
  { 10, 10, 10, 10, 2, 6 },   -- yellow
  { 2, 10, 10, 10, 10, 6 },   -- green
  { 10, 10, 10, 2, 10, 6 },   -- blue
  { 10, 2, 10, 10, 10, 6 },   -- red
  { 10, 10, 10, 10, 10, 2 },  -- silver
  { 10, 10, 2, 10, 10, 6 },   -- purple
}
local utsu = counter()
local utsu_healed = -10
patch.enemy(files.battle.epevent, id.utsusemi, {
  copy_of = 223,
  stats = pagoda_stats(1, { 0.6, 1.25, 0.9, 0.9, 1.2, 1.1 }, 0.4, 100, 20, 20, 0.85,
    element.silver, mirror[1]),
  own_ai = function(self, battle, party, enemies)
    local r = utsu.tick(battle)
    if r == 1 then utsu_healed = -10 end
    self.set_elements(mirror[r % #mirror + 1])                     -- Turning Mirror
    if self.hp_percent() < 50 and r - utsu_healed >= 3 then
      utsu_healed = r
      return magic(spells.sacrum, target.self())                   -- Moonlight
    end
    if chance(31) then return magic(spells.sylenis, target.self()) end  -- Glint
    if self.hp_percent() < 50 and chance(31) then return magic(spells.pyrulen, target.self()) end
    if chance(51) then return magic(spells.noxus, target.self()) end
    if chance(41) then return magic(spells.drilnos, target.self()) end
    return magic(spells.noxus, target.self())
  end,
})

-- Gold II: Hayate, the Tengu Lord, with two crow tengu. While both crows stand the wind
-- shields him (every rating far down); when one falls he calls another (his Bodyguard,
-- which summon_instead turns into a crow). Weak to red, resists blue.
local hayate_open = { 10, 15, 10, 4, 10, 10 }
local hayate_shielded = { 4, 6, 4, 2, 4, 4 }
patch.enemy(files.battle.epevent, id.hayate, {
  copy_of = 193,
  stats = pagoda_stats(2, { 1.0, 1.1, 1.0, 1.0, 1.0, 1.0 }, 0.4, 100, 15, 15, 0.9,
    element.blue, hayate_open),
  own_ai = function(self, battle, party, enemies)
    local both = enemies.count_is(3)
    if both then self.set_elements(hayate_shielded) else self.set_elements(hayate_open) end
    if not both and battle.room_to_summon() and (self.is_last_enemy() or chance(61)) then
      return move(moves.bodyguard_282, target.self())             -- calls a crow
    end
    if self.used_move_this_round() then return attack(target.random_party()) end
    if chance(41) then return move(moves.golden_flurry, target.self()) end  -- Gale Fan
    return attack(target.party_least_hp())
  end,
})

patch.enemy(files.battle.epevent, id.crow, {
  copy_of = 248,
  stats = pagoda_stats(2, { 0.8, 0.7, 0.8, 0.8, 0.8, 1.2 }, 0.1, 100, 20, 20, 0.8,
    element.blue, { 10, 13, 10, 6, 10, 10 }),
  own_ai = function(self, battle, party, enemies)
    if chance(31) then return move(moves.wind_slash, target.random_party()) end
    if chance(21) then return guard() end
    return attack(target.random_party())
  end,
})

-- Silver II: Shirasagi, the Snow Heron. Sleep every third round of hers, its feathers, and
-- now and then panic; below half it sometimes folds its wings. Weak to red, resists purple.
local shira = counter()
patch.enemy(files.battle.epevent, id.shirasagi, {
  copy_of = 137,
  stats = pagoda_stats(2, { 0.95, 1.0, 1.0, 1.0, 1.1, 1.15 }, 0.45, 100, 20, 20, 0.95,
    element.purple, { 10, 15, 4, 10, 10, 10 }),
  own_ai = function(self, battle, party, enemies)
    local r = shira.tick(battle)
    if r % 3 == 1 then
      return move(moves.ring_of_sleep, target.random_party_without_status(0x400))  -- Lullaby
    end
    if self.hp_percent() < 50 and chance(31) then return guard() end
    if chance(21) then return move(moves.circle_of_panic, target.random_party_without_status(0x800)) end
    if chance(51) then return move(moves.feather_slash, target.random_party()) end  -- Frost Wing
    return attack(target.random_party_without_status(0x400))
  end,
})

-- Gold III: Raikirin, Herald of Kinryu. Heaven's Lance: a turn spent reading the party
-- (Assess Damage), then Thunder of Fury. Below half, the Storm Mantle: yellow all but
-- passes it by, green cuts deep, and the lance comes far more often.
local rai = counter()
local rai_charged = false
patch.enemy(files.battle.epevent, id.raikirin, {
  copy_of = 128,
  stats = pagoda_stats(3, { 1.2, 1.0, 1.15, 1.1, 1.0, 0.95 }, 0.5, 100, 10, 15, 1.0,
    element.yellow, { 12, 10, 10, 10, 5, 10 }),
  own_ai = function(self, battle, party, enemies)
    local r = rai.tick(battle)
    if r == 1 then rai_charged = false end
    local mantle = self.hp_percent() < 50
    if mantle then self.set_elements(17, 10, 10, 10, 1, 10) else self.set_elements(12, 10, 10, 10, 5, 10) end
    if rai_charged then
      rai_charged = false
      return move(moves.thunder_of_fury, target.random_party())     -- Heaven's Lance
    end
    if (mantle and chance(51)) or chance(21) then
      rai_charged = true
      return move(moves.assess_damage_34, target.self())
    end
    return attack(target.party_least_hp())                          -- Twin Hoof
  end,
})

-- Silver III: Kiri-orochi, Herald of Ginryu, with two mist shades. Two rounds of its own
-- after a shade falls it calls one back (Call Allies, turned into a shade); alone, every
-- round. Sacres heals the weakest of them. Weak to yellow, resists silver.
local kiri = counter()
local kiri_fell = 0
patch.enemy(files.battle.epevent, id.kiri, {
  copy_of = 147,
  stats = pagoda_stats(3, { 0.7, 1.3, 0.9, 0.95, 1.2, 1.0 }, 0.45, 100, 20, 15, 0.9,
    element.silver, { 10, 10, 10, 10, 15, 4 }),
  own_ai = function(self, battle, party, enemies)
    local r = kiri.tick(battle)
    if r == 1 then kiri_fell = 0 end
    if self.is_last_enemy() then
      if battle.room_to_summon() then return move(moves.call_allies_67, target.self()) end
    elseif not enemies.count_is(3) then
      if kiri_fell == 0 then kiri_fell = r end
      if r >= kiri_fell + 2 and battle.room_to_summon() then
        kiri_fell = 0
        return move(moves.call_allies_67, target.self())
      end
    else
      kiri_fell = 0
    end
    if enemies.any_hp_at_most(1/2) and chance(51) then
      return magic(spells.sacres, target.enemy_least_hp())         -- Mist Balm
    end
    if chance(31) then return guard() end
    return magic(spells.wevlum, target.random_party())
  end,
})

patch.enemy(files.battle.epevent, id.shade, {
  copy_of = 100,
  stats = pagoda_stats(3, { 0.85, 0.8, 0.8, 0.85, 0.9, 1.25 }, 0.1, 100, 25, 25, 0.8,
    element.silver, { 10, 10, 10, 10, 13, 6 }),
  own_ai = function(self, battle, party, enemies)
    if chance(21) then return magic(spells.sylenis, target.party_best_attack()) end
    if chance(21) then return guard() end
    return attack(target.party_least_hp())
  end,
})

-- The summit: Kinryu and Ginryu, both Horsid's gold dragon until slice 7 gives Ginryu its
-- silver one. Kinryu strikes hard and breathes every third round of its own; Ginryu is
-- quicker and lighter and bites. The last one standing rages: Kinryu breathes almost every
-- round, Ginryu goes for the weakest.
local kin = counter()
patch.enemy(files.battle.epevent, id.kinryu, {
  copy_of = 150,
  stats = pagoda_stats(4, { 1.25, 1.05, 1.15, 1.1, 1.0, 0.85 }, 0.55, 100, 10, 10, 1.0,
    element.yellow, { 12, 10, 10, 10, 4, 10 }),
  own_ai = function(self, battle, party, enemies)
    local r = kin.tick(battle)
    if self.is_last_enemy() then
      if chance(71) then return move(moves.blast_breath, target.random_party()) end
      return move(moves.terrible_bite_64, target.party_best_attack())
    end
    if r % 3 == 0 then return move(moves.blast_breath, target.random_party()) end
    if chance(41) then return move(moves.terrible_bite_64, target.random_party_without_status(0x1000)) end
    return attack(target.party_most_hp())
  end,
})

patch.enemy(files.battle.epevent, id.ginryu, {
  copy_of = 150,
  stats = pagoda_stats(4, { 0.9, 1.15, 1.0, 1.0, 1.15, 1.3 }, 0.5, 100, 25, 25, 0.9,
    element.silver, { 10, 10, 10, 10, 12, 4 }),
  own_ai = function(self, battle, party, enemies)
    if self.is_last_enemy() then
      if chance(51) then return move(moves.terrible_bite_64, target.party_least_hp()) end
      return move(moves.blast_breath, target.random_party())
    end
    if chance(51) then return move(moves.terrible_bite_64, target.random_party_without_status(0x1000)) end
    if chance(21) then return move(moves.blast_breath, target.random_party()) end
    return attack(target.party_least_hp())
  end,
})
