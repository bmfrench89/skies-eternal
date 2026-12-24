-- Sky Sanctum's boss, the Aether Warden: story battle row 250, which no disc script asks
-- for, with the story battles' enemy 99 (whose only row, 249, no disc script asks for
-- either), so no battle of the game changes. The Boss Altar in the Sanctum Core starts it
-- (events/me360b.lua).
--
-- As in the original, its Moon Stone ratings shift with its HP (10 is normal, lower
-- resists, higher is weak; green, red, purple, blue, yellow, silver):
--   60% and up   silver and blue shield     { 15, 12, 12, 3, 12, 2 }
--   25% to 60%   red and yellow overdrive   { 12, 2, 15, 15, 3, 12 }
--   below 25%    a prism that turns each round through three sets
-- self.hp_percent() and self.set_elements() are the fork's (docs/modding/enemy-scripts.md,
-- "Phases"). Enemy 99 knows one move of its own, Thunder of Fury: the Warden fights with
-- that, attacks and guards, harder as it weakens.

patch.event_battles(files.battle.epevent, {
  [250] = {
    group = 12,
    slots = {
      { kind = 0, x = 4, y = 8 },
      { kind = 1, x = 6, y = 8 },
      { kind = 2, x = 3, y = 7 },
      { kind = 5, x = 7, y = 7 },
      { kind = 99, x = 5, y = 2 },
      { kind = 255, x = -1, y = -1 },
      { kind = 255, x = -1, y = -1 },
      { kind = 255, x = -1, y = -1 },
      { kind = 255, x = -1, y = -1 },
      { kind = 255, x = -1, y = -1 },
      { kind = 255, x = -1, y = -1 },
    },
    formation = 242,
    event_04 = 1,
    event_05 = 1,
  },
})

local shield = { 15, 12, 12, 3, 12, 2 }
local overdrive = { 12, 2, 15, 15, 3, 12 }
local prism = {
  { 2, 18, 12, 12, 4, 15 },
  { 15, 4, 2, 18, 12, 12 },
  { 12, 15, 4, 2, 18, 12 },
}
local turn = 0

patch.enemy(files.battle.epevent, 99, {
  stats = {
    element = element.silver,
    exp = 4500,
    gold = 2500,
    hp = 18000,
    elements = shield,
    -- The second is death: anything but 0 there, and one Eternum fells him from full HP.
    statuses = { 10, 0, 0, 10, 10, 0, 0, 5, 10, 10, 10, 10, 10, 10, 10 },
    stats = { 55, 180, 120, 35, 210 },
    derived = { 620, 360, 350, 115, 12 },
    drops = { { chance = 100, count = 1, item = items.gold_pollen } },
  },
  own_ai = function(self, battle, party, enemies)
    local hp = self.hp_percent()
    turn = turn + 1
    if hp >= 60 then
      self.set_elements(shield)
      if chance(31) then return attack(target.random_party()) end
      return move(moves.thunder_of_fury, target.random_party())
    elseif hp >= 25 then
      self.set_elements(overdrive)
      if chance(71) then return move(moves.thunder_of_fury, target.random_party()) end
      return attack(target.party_least_hp())
    end
    self.set_elements(prism[turn % 3 + 1])
    if chance(11) then return guard() end
    if chance(51) then return move(moves.thunder_of_fury, target.random_party()) end
    return attack(target.party_least_hp())
  end,
})

-- The Astral Trial: story battle row 251 (no disc script asks for it), started from the
-- Aether Pinnacle's conduit (events/me360c.lua). Its five enemies are new: copy_of adds
-- them to the story battles' file under ids it does not use (docs/modding/enemy-scripts.md,
-- "New story-battle enemies"), so no disc battle changes. Each looks like the enemy it
-- copies, and does only what that enemy's own program does, attacks and guards included
-- (its model has the motions and effects of those alone; another stalls the battle): the
-- Astral Sovereign is enemy 154 with its Blaster and lasers, each Prism Core an enemy
-- that casts its Moon Stone's magic. Stats as the original mod's.

patch.event_battles(files.battle.epevent, {
  [251] = {
    group = 12,
    slots = {
      { kind = 0, x = 4, y = 8 },
      { kind = 1, x = 6, y = 8 },
      { kind = 2, x = 3, y = 7 },
      { kind = 5, x = 7, y = 7 },
      { kind = 203, x = 5, y = 2 },
      { kind = 204, x = 2, y = 3 },
      { kind = 206, x = 3, y = 2 },
      { kind = 207, x = 7, y = 2 },
      { kind = 253, x = 8, y = 3 },
      { kind = 255, x = -1, y = -1 },
      { kind = 255, x = -1, y = -1 },
    },
    formation = 242,
    event_04 = 1,
    event_05 = 1,
  },
})

-- The Astral Sovereign: resists every Moon Stone while the trial holds; below a quarter of
-- its HP the starlight shielding it breaks and every rating returns to normal.
patch.enemy(files.battle.epevent, 203, {
  copy_of = 154,
  stats = {
    element = element.silver,
    exp = 6000,
    gold = 4000,
    hp = 24000,
    elements = { 2, 2, 2, 3, 2, 3 },
    statuses = { 10, 0, 0, 10, 10, 0, 0, 5, 10, 10, 10, 10, 10, 10, 10 },
    stats = { 60, 200, 135, 42, 230 },
    derived = { 680, 380, 370, 120, 14 },
    drops = { { chance = 100, count = 1, item = items.gold_pollen } },
  },
  own_ai = function(self, battle, party, enemies)
    local hp = self.hp_percent()
    if hp < 25 then
      self.set_elements(10, 10, 10, 10, 10, 10)
    end
    if self.take_aimed() then
      if chance(51) then return move(moves.blaster, target.random_party()) end
      return move(moves.laser_blast_31, target.party_least_hp())
    end
    if hp < 25 then
      if chance(51) then return move(moves.blaster, target.random_party()) end
      return attack(target.party_least_hp())
    end
    if battle.round_is(1) or chance(21) then return move(moves.target_search_9, target.self()) end
    if chance(31) then return move(moves.laser_blast_31, target.random_party_without_status(0x4000)) end
    return attack(target.random_party())
  end,
})

-- The four Prism Cores, each of one Moon Stone: it resists its own colour, is weak to the
-- one opposite, and casts its own magic, more often once it is down to half its HP. The
-- Pyro Core's enemy never attacks, so it guards instead.
local function prism_core(id, source, colour, elements, quick, derived, spell, attacks)
  patch.enemy(files.battle.epevent, id, {
    copy_of = source,
    stats = {
      element = colour,
      exp = 600,
      gold = 400,
      hp = 3200,
      elements = elements,
      statuses = { 10, 10, 0, 10, 10, 0, 0, 10, 10, 10, 10, 10, 10, 10, 10 },
      stats = { 50, 140, 95, 30, quick },
      derived = derived,
      drops = { { chance = -1, count = -1, item = -1 }, { chance = -1, count = -1, item = -1 } },
    },
    own_ai = function(self, battle, party, enemies)
      if self.hp_at_most(1/2) and chance(41) then return magic(spell, target.random_party()) end
      if chance(41) then return magic(spell, target.random_party()) end
      if chance(21) or not attacks then return guard() end
      return attack(target.random_party())
    end,
  })
end

-- Pyro (red), Aero (green), Cryo (purple) and Volt (yellow).
prism_core(204, 198, element.red, { 10, 2, 18, 12, 12, 12 }, 195, { 430, 280, 310, 108, 10 }, spells.pyrum, false)
prism_core(206, 100, element.green, { 2, 18, 12, 12, 10, 12 }, 215, { 410, 270, 320, 110, 12 }, spells.wevlen, true)
prism_core(207, 73, element.purple, { 12, 18, 2, 12, 10, 12 }, 200, { 420, 290, 320, 108, 10 }, spells.crystales, true)
prism_core(253, 102, element.yellow, { 18, 12, 10, 12, 2, 12 }, 210, { 430, 280, 310, 110, 11 }, spells.electrum, true)

-- The Six-Moon Ring (events/me360d.lua): four trials of six rounds, each round an echo of
-- a past foe, one for each moon in the chips' order. Story battle rows 247, 248, 249, 252,
-- 253 and 254; no disc script asks for any of them (252 to 254 hold no battle at all on
-- the disc). Their party slots are kind 254, which the fork fills with the party the
-- player has when the battle starts (docs/modding/enemy-scripts.md, "A battle for the
-- party you have"), whoever the fourth member is by then.
--
-- The echoes are copies of the story's bosses (copy_of), with their models, their Moon
-- Stone ratings and only their own moves: Diatrima, Vigoro, Nirvinus, Jao, Mao and Muraji,
-- Galcian, Ramirez. Their numbers are worked out as each battle loads, by a stats function
-- ("Stats that follow the story"), from the trial being fought (flags 0xC14 to 0xC17, set
-- at the Ring's altar) and the party's level, never below the trial's floor (8, 20, 30,
-- 38: about where the story is when the trial opens):
--   HP       a curve of this mod's own through the story's bosses (about 2,250 at level 8,
--            6,500 at 20, 10,500 at 30, 19,500 at 38), times the trial's share (55% of
--            it in the Deckhand's, 45% in the Legend's, which has no rest between rounds)
--            and the round's (the rounds grow from the first to the sixth)
--   attack, will, vigor, defense, magic defense, quick
--            lines through the story's bosses, times the echo's own leaning (Ramirez's
--            magic is far above the line); the easier trials keep less of the leaning
--            (its square root in the Deckhand's, all of it in the Legend's), and power on
--            attack and will (0.9 in the Deckhand's, 1.05 in the Legend's). A hit takes
--            about a sixth of a member's HP at the Deckhand's floor and a quarter at the
--            Legend's (damage is attack times 2, less defence)
--   exp      about a third of a level a round (2.7 x level squared), more in later trials
-- The later trials also fight harder: the Deckhand's echoes leave out their worst moves
-- (little instant death or confusion), the Legend's use everything their originals did.
-- Measured on the Thor with a test party at each floor (2026-12-20).

local ring_floor = { 8, 20, 30, 38 }
local ring_hp = { 0.55, 0.5, 0.45, 0.45 }    -- of a boss of the level, before the round's share
local ring_power = { 0.9, 1.0, 1.0, 1.05 }   -- on attack and will
local ring_keep = { 0.5, 0.65, 0.8, 1.0 }    -- how much of an echo's leaning it keeps
local ring_exp = { 1.0, 1.15, 1.3, 1.45 }
local ring_gold = { 1.0, 1.3, 1.6, 2.0 }

-- The trial being fought, 1 (the Deckhand's) to 4 (the Legend's); 1 outside the Ring.
local function ring_trial()
  if game.flag(0xC17) == 1 then return 4 end
  if game.flag(0xC16) == 1 then return 3 end
  if game.flag(0xC15) == 1 then return 2 end
  return 1
end

-- A boss's HP by level: straight lines between these points, and on past the last two.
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

-- An echo's stats: lean is its leaning on each line (attack, will, vigor, defense, magic
-- defense, quick), share its part of the round's HP and rewards (the round's weight, split
-- among the round's enemies), hit, dodge and agile its own; might (1 if left out) scales
-- its attack and will in every trial: for a round of several echoes that all act, one that
-- acts twice, and the last two rounds, which the Pirate's and Captain's Trials fight back
-- to back (measured on the Thor, 2026-12-20).
local function echo_stats(lean, share, hit, dodge, agile, might)
  return function(game)
    local t = ring_trial()
    local level = math.max(ring_floor[t], game.party_level())
    local keep, power = ring_keep[t], ring_power[t] * (might or 1)
    local function line(base, k, extra) return whole(base * lean[k] ^ keep * extra) end
    return {
      hp = whole(boss_hp_at(level) * ring_hp[t] * share),
      exp = math.min(65535, whole(2.7 * level * level * ring_exp[t] * share)),
      gold = math.min(65535, whole(30 * level * ring_gold[t] * share)),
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

local function ring_row(enemies)
  local slots = {
    { kind = 254, x = 4, y = 8 },
    { kind = 254, x = 6, y = 8 },
    { kind = 254, x = 3, y = 7 },
    { kind = 254, x = 7, y = 7 },
  }
  for i = 1, 7 do
    slots[4 + i] = enemies[i] or { kind = 255, x = -1, y = -1 }
  end
  return { group = 12, slots = slots, formation = 242, event_04 = 1, event_05 = 1 }
end

-- The echoes' ids: ones battle/epevent does not use.
local echo = { green = 41, red = 42, purple = 43, jao = 44, mao = 45, muraji = 46, yellow = 47, silver = 48 }

patch.event_battles(files.battle.epevent, {
  [247] = ring_row({ { kind = echo.green, x = 5, y = 2 } }),
  [248] = ring_row({ { kind = echo.red, x = 5, y = 3 } }),
  [249] = ring_row({ { kind = echo.purple, x = 5, y = 2 } }),
  [252] = ring_row({
    { kind = echo.jao, x = 3, y = 3 },
    { kind = echo.mao, x = 7, y = 3 },
    { kind = echo.muraji, x = 5, y = 2 },
  }),
  [253] = ring_row({ { kind = echo.yellow, x = 5, y = 2 } }),
  [254] = ring_row({ { kind = echo.silver, x = 5, y = 2 } }),
})

-- Round 1, green: Diatrima (137). Sleep and its feathers; confusion from the Pirate's on.
patch.enemy(files.battle.epevent, echo.green, {
  copy_of = 137,
  stats = echo_stats({ 1.0, 0.9, 0.8, 0.9, 0.9, 1.15 }, 0.8, 105, 15, 15),
  own_ai = function(self, battle, party, enemies)
    local t = ring_trial()
    if self.used_move_this_round() then
      if chance(31) then return move(moves.feather_slash, target.random_party()) end
      if chance(81) then return attack(target.random_party_without_status(0x400)) end
      return guard()
    end
    if t >= 2 and chance(31) then
      return move(moves.circle_of_panic, target.random_party_without_status(0x800))
    end
    if chance(31) then return move(moves.ring_of_sleep, target.random_party_without_status(0x400)) end
    if self.hp_at_most(1/2) and chance(51) then return move(moves.feather_slash, target.random_party()) end
    if chance(41) then return move(moves.feather_slash, target.random_party()) end
    return attack(target.random_party_without_status(0x400))
  end,
})

-- Round 2, red: Vigoro (149). Cannons and fists, two a round (so each hits as one of a
-- pair of echoes would: might 0.8); in the Legend's, the fists find the weakest.
patch.enemy(files.battle.epevent, echo.red, {
  copy_of = 149,
  stats = echo_stats({ 0.9, 0.8, 1.6, 1.0, 0.95, 0.9 }, 0.9, 95, 20, 20, 0.8),
  own_ai = function(self, battle, party, enemies)
    local t = ring_trial()
    if self.used_move_this_round() then
      if chance(41) then return attack(target.random_party()) end
      if chance(61) then return move(moves.random_fire, target.random_party()) end
      return move(moves.cannon_fire, target.random_party())
    end
    if t >= 4 and chance(31) then return attack(target.party_least_hp()) end
    if t == 1 and chance(41) then return attack(target.random_party()) end
    if chance(21) then return attack(target.random_party()) end
    if chance(41) then return move(moves.random_fire, target.random_party()) end
    return move(moves.cannon_fire, target.random_party())
  end,
})

-- Round 3, purple: Nirvinus (148). The Avalauncher, and the Death Laser: rare in the
-- Deckhand's, a little less so in each trial after, a second action's too in the Legend's,
-- and aimed at the hardest hitter below half HP there. Two actions a round, as the red's
-- (might 0.8).
patch.enemy(files.battle.epevent, echo.purple, {
  copy_of = 148,
  stats = echo_stats({ 0.85, 0.9, 1.3, 1.0, 1.1, 1.15 }, 1.0, 100, 15, 15, 0.8),
  own_ai = function(self, battle, party, enemies)
    local t = ring_trial()
    if battle.round_is(1) then
      if chance(71) then return move(moves.avalauncher, target.random_party()) end
      return attack(target.random_party())
    end
    if self.used_move_this_round() then
      if chance(31) then return attack(target.random_party()) end
      if t >= 4 and chance(21) then return move(moves.death_laser, target.random_party()) end
      return move(moves.avalauncher, target.random_party())
    end
    if t >= 4 and self.hp_at_most(1/2) and chance(31) then
      return move(moves.death_laser, target.party_best_magic())
    end
    if t == 1 then
      if chance(11) then return move(moves.death_laser, target.random_party()) end
    elseif chance(21) then
      return move(moves.death_laser, target.random_party())
    end
    if chance(21) then return attack(target.random_party()) end
    return move(moves.avalauncher, target.random_party())
  end,
})

-- Round 4, blue: Jao (145), Mao (146) and Muraji (147), who sharpens and heals them and
-- never calls more allies. The round's HP is shared: Muraji has the most of the three. All
-- three act, so each hits softer than a lone echo (might), and before the Captain's Jao and
-- Mao keep their specials to their first action and Muraji heals less often. (Neither
-- guards: their programs never did, and a copy can do only what its source did.)
patch.enemy(files.battle.epevent, echo.jao, {
  copy_of = 145,
  stats = echo_stats({ 0.95, 1.0, 0.85, 0.95, 0.95, 1.2 }, 0.33, 125, 25, 25, 0.65),
  own_ai = function(self, battle, party, enemies)
    local t = ring_trial()
    if self.used_move_this_round() and t <= 2 then return attack(target.random_party()) end
    if self.used_move_this_round() or t == 1 then
      if chance(61) then return attack(target.random_party()) end
      return move(moves.irnagun, target.random_party())
    end
    if chance(41) then return attack(target.random_party()) end
    return move(moves.irnagun, target.random_party())
  end,
})

patch.enemy(files.battle.epevent, echo.mao, {
  copy_of = 146,
  stats = echo_stats({ 0.95, 1.0, 0.85, 0.95, 0.95, 1.2 }, 0.33, 125, 25, 25, 0.65),
  own_ai = function(self, battle, party, enemies)
    local t = ring_trial()
    if self.used_move_this_round() and t <= 2 then return attack(target.random_party()) end
    if self.used_move_this_round() or t == 1 then
      if chance(61) then return attack(target.random_party()) end
      return move(moves.tatatimorutto, target.random_party())
    end
    if chance(21) then return attack(target.random_party()) end
    return move(moves.tatatimorutto, target.random_party())
  end,
})

patch.enemy(files.battle.epevent, echo.muraji, {
  copy_of = 147,
  stats = echo_stats({ 0.6, 1.3, 0.85, 0.85, 1.15, 0.95 }, 0.45, 0, 25, 0, 0.8),
  own_ai = function(self, battle, party, enemies)
    local t = ring_trial()
    if battle.round_is(1) then
      if chance(51) then return magic(spells.increm, target.self()) end
      return magic(spells.wevlum, target.random_party())
    end
    if t >= 2 and battle.round_is(2) then return magic(spells.quika, target.self()) end
    if self.hp_at_most(1/4) then return magic(spells.sacres, target.self()) end
    if t >= 3 and enemies.any_hp_at_most(1/2) and chance(51) then
      return magic(spells.sacres, target.enemy_least_hp())
    end
    if t <= 2 and enemies.any_hp_at_most(1/2) and chance(31) then
      return magic(spells.sacres, target.enemy_least_hp())
    end
    if chance(41) then return magic(spells.wevlum, target.random_party()) end
    if t >= 2 and chance(51) then return magic(spells.increm, target.random_enemy_unflagged()) end
    if chance(51) then return guard() end
    return magic(spells.wevlum, target.random_party())
  end,
})

-- Round 5, yellow: Galcian (151). Terminal and Electrulen; Eternum (one ally, an instant
-- knockout) from the Pirate's on, rarely, then more often each trial; Eternes (all of them)
-- from the Captain's, sometimes, and half the time in the Legend's (always, the run showed,
-- leaves no party standing). Neglora answers the party's boosts, as his own did.
local function galcian_all(t)
  if (t >= 4 and chance(51)) or (t == 3 and chance(31)) then
    return magic(spells.eternes, target.self())
  end
  return magic(spells.electrulen, target.random_party())
end

local function galcian_one(t)
  if (t >= 4 and chance(71)) or (t == 3 and chance(41)) or (t == 2 and chance(21)) then
    return magic(spells.eternum, target.random_party())
  end
  return move(moves.terminal, target.random_party())
end

patch.enemy(files.battle.epevent, echo.yellow, {
  copy_of = 151,
  stats = echo_stats({ 1.0, 1.45, 0.85, 1.0, 1.0, 1.0 }, 0.95, 120, 10, 15, 0.9),
  own_ai = function(self, battle, party, enemies)
    local t = ring_trial()
    if battle.round_is(1) then
      if chance(51) then return move(moves.terminal, target.random_party()) end
      if chance(41) then return galcian_all(t) end
      return magic(spells.electrulen, target.random_party())
    end
    if not self.used_destruction_lately() and (party.any_has_status(0x100000)
        or party.any_has_status(0x200000) or party.any_word0_positive()) then
      if chance(31) then return move(moves.neglora, target.self()) end
    end
    if self.used_move_this_round() then
      if chance(21) then return galcian_all(t) end
      if chance(21) then return galcian_one(t) end
      if chance(41) then return magic(spells.electrulen, target.random_party()) end
      if chance(41) then return move(moves.devolver, target.self()) end
      return attack(target.random_party())
    end
    if chance(41) then return move(moves.terminal, target.random_party()) end
    if chance(11) then return galcian_all(t) end
    if chance(21) then return galcian_one(t) end
    if chance(41) then return magic(spells.electrulen, target.random_party()) end
    if battle.spirit_at_most(1/2) and chance(21) then return move(moves.devolver, target.self()) end
    return attack(target.random_party())
  end,
})

-- Round 6, silver: Ramirez (153). Silver Tundra, Drilnos and the Silver Eclipse (rarely in
-- the Deckhand's); Eternum from the Captain's on (later than Galcian's); the Lunar
-- Blessing (a regeneration) from the Captain's on; and Destruction against the party's boosts.
-- Its second action is the Silver Eclipse less often before the Legend's. In the Legend's,
-- with no rest before it, it has 15% less HP and casts Eternum on half its single picks, not
-- all: a reviving test party without magic won the five rounds before it and lost this one
-- twice, Ramirez at 21% and 27%, as each Eternum cost a turn and a Riselem (2026-12-20).
local function ramirez_one(t)
  if (t >= 4 and chance(51)) or (t == 3 and chance(31)) then
    return magic(spells.eternum, target.random_party())
  end
  return move(moves.silver_tundra, target.random_party())
end

local silver_stats = echo_stats({ 1.1, 1.5, 0.85, 1.0, 1.0, 1.15 }, 0.95, 120, 20, 20, 0.8)

patch.enemy(files.battle.epevent, echo.silver, {
  copy_of = 153,
  stats = function(game)
    local numbers = silver_stats(game)
    if ring_trial() == 4 then numbers.hp = whole(numbers.hp * 0.85) end
    return numbers
  end,
  own_ai = function(self, battle, party, enemies)
    local t = ring_trial()
    if not self.used_destruction_lately() and (party.any_has_status(0x100000)
        or party.any_has_status(0x200000) or party.any_word0_positive()) then
      if chance(31) then return move(moves.destruction_46, target.self()) end
    end
    if battle.round_is(1) then
      if chance(51) then return magic(spells.drilnos, target.self()) end
      return move(moves.silver_tundra, target.random_party())
    end
    if t >= 3 and self.word0_is_zero() then
      if battle.round_is(3) and chance(51) then return move(moves.lunar_blessing, target.self()) end
      if self.hp_at_most(1/2) and chance(21) then return move(moves.lunar_blessing, target.self()) end
    end
    if self.used_move_this_round() then
      if (t >= 4 and chance(31)) or ((t == 2 or t == 3) and chance(21)) then
        return move(moves.silver_eclipse_90, target.self())
      end
      if chance(51) then return move(moves.silver_tundra, target.random_party()) end
      if chance(71) then return ramirez_one(t) end
      return attack(target.random_party())
    end
    if t == 1 then
      if chance(11) then return move(moves.silver_eclipse_90, target.self()) end
    elseif chance(21) then
      return move(moves.silver_eclipse_90, target.self())
    end
    if chance(21) then return magic(spells.drilnos, target.self()) end
    if chance(51) then return move(moves.silver_tundra, target.random_party()) end
    if chance(31) then return ramirez_one(t) end
    return attack(target.random_party())
  end,
})
