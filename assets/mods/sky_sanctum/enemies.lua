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
    statuses = { 10, 10, 0, 10, 10, 0, 0, 5, 10, 10, 10, 10, 10, 10, 10 },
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
    statuses = { 10, 10, 0, 10, 10, 0, 0, 5, 10, 10, 10, 10, 10, 10, 10 },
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
    if battle.round_is(1) or chance(26) then return move(moves.target_search_9, target.self()) end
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
