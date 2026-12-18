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
