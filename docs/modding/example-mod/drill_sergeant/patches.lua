-- The Drill Sergeant: an example mod for docs/modding/enemy-scripts.md.
--
-- Made up from start to finish: nothing here comes from a disc. It turns the soldier of
-- the game's first battle (enemy 0 of battle/epevent) into a small boss with a pattern
-- of its own. Copy the drill_sergeant folder into <dir>/mods/ and play with
-- --scripts <dir>.
--
-- The ai below replaces the ai of the soldier's program, so every enemy that shares
-- that program (the other soldiers made from the same record) plays it too. The stats
-- reach only the records of battle/epevent's enemy 0.

patch.enemy(files.battle.epevent, 0, {
  stats = {
    -- (no name: the record's name is the developers' Japanese label, which the US game
    -- does not show; the name in battle comes from elsewhere)
    hp = 300,
    exp = 60,
    gold = 200,
    -- the first drop row only; the other three keep what the disc has
    drops = { { chance = 100, count = 2, item = items.moonberry } },
  },

  ai = function(self, battle, party, enemies)
    -- Round 1: he sizes the party up.
    if battle.round_is(1) then return guard() end

    -- Down to a quarter: no more holding back, finish off the weakest.
    if self.hp_at_most(1/4) then return attack(target.party_least_hp()) end

    -- Down to half: go for whoever is healthiest, or brace.
    if self.hp_at_most(1/2) then
      if chance(51) then return attack(target.party_most_hp()) end
      return guard()
    end

    -- A long fight: single out the hardest hitter (this picker compares attack, whatever its
    -- name says: docs/modding/enemy-api.md).
    if battle.round_at_least(5) then return attack(target.party_best_magic()) end

    return attack(target.random_party())
  end,
})
