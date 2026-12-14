-- Maeson 1.51, as a Lua patch mod. Written by tools/mods/disc_mod.py from the mod's own
-- files: only the values the mod changes, named by file and number.

ship_ai {
  source = { program = 0x1210CBC1EF15664C },  -- your disc's field/r547a.tec
  turns = {
    -- turn 1
    {
      rule(-1, 0, nothing({ kind = 4, skill = 2 }), cannon(0)),
      function(self, party, battle) if roll_at_most(80) then return magic(spells.driln) end return magic(spells.sylenis) end,
      rule(-1, 0, guard(), cannon(0)),
      cannon(0),
    },
    -- turn 2
    {
      rule(-1, 0, nothing({ kind = 4, skill = 2 }), cannon(0)),
      function(self, party, battle) if roll_at_most(80) then return magic(spells.driln) end return magic(spells.sylenis) end,
      function(self, party, battle) if roll_at_most(50) then return magic(spells.pyrulen) end return magic(spells.crystalen) end,
      cannon(0),
    },
    -- turn 3
    {
      rule(-1, 0, nothing({ kind = 4, skill = 2 }), cannon(0)),
      rule(-1, 0, magic(spells.sylenis), cannon(0)),
      function(self, party, battle) if roll_at_most(50) then return magic(spells.pyrulen) end return magic(spells.crystalen) end,
      cannon(0),
    },
    -- turn 4
    {
      rule(-1, 0, magic(spells.quika), cannon(0)),
      function(self, party, battle) if roll_at_most(50) then return magic(spells.pyrulen) end return magic(spells.crystalen) end,
      function(self, party, battle) if roll_at_most(50) then return magic(spells.pyrulen) end return magic(spells.crystalen) end,
      cannon(0),
    },
    -- turn 5
    {
      rule(-1, 0, magic(spells.quika), cannon(0)),
      function(self, party, battle) if roll_at_most(50) then return magic(spells.pyrulen) end return magic(spells.crystalen) end,
      cannon(0),
      function(self, party, battle) if battle.state_3_or_two_cannon_hits() then return guard() end return nothing({ kind = 4, skill = 2 }) end,
    },
    -- turn 6
    {
      function(self, party, battle) if roll_at_most(80) then return magic(spells.driln) end return magic(spells.sylenis) end,
      function(self, party, battle) if roll_at_most(50) then return magic(spells.pyrulen) end return magic(spells.crystalen) end,
      cannon(0),
      function(self, party, battle) if battle.state_3_or_two_cannon_hits() then return guard() end return nothing({ kind = 4, skill = 2 }) end,
    },
    -- turn 7
    {
      rule(-1, 0, nothing({ kind = 4, skill = 2 }), cannon(0)),
      rule(-1, 0, nothing({ kind = 4, skill = 2 }), cannon(0)),
      rule(-1, 0, nothing({ kind = 4, skill = 2 }), cannon(0)),
      rule(-1, 0, nothing({ kind = 4, skill = 2 }), cannon(0)),
    },
    -- turn 8
    {
      rule(-1, 0, nothing({ kind = 4, skill = 2 }), cannon(0)),
      rule(-1, 0, nothing({ kind = 4, skill = 2 }), cannon(0)),
      rule(-1, 0, nothing({ kind = 4, skill = 2 }), cannon(0)),
      rule(-1, 0, nothing({ kind = 4, skill = 2 }), cannon(0)),
    },
    -- turn 9
    {
      rule(-1, 0, nothing({ kind = 4, skill = 2 }), cannon(0)),
      rule(-1, 0, nothing({ kind = 4, skill = 2 }), cannon(0)),
      rule(-1, 0, nothing({ kind = 4, skill = 2 }), cannon(0)),
      rule(-1, 0, nothing({ kind = 4, skill = 2 }), cannon(0)),
    },
    -- turn 10
    {
      rule(-1, 0, cannon(1), cannon(0)),
      function(self, party, battle) if roll_at_most(50) then return magic(spells.wevlen) end return magic(spells.electrulen) end,
      function(self, party, battle) if roll_at_most(50) then return magic(spells.wevlen) end return magic(spells.electrulen) end,
      function(self, party, battle) if roll_at_most(50) then return magic(spells.wevlen) end return magic(spells.electrulen) end,
    },
    -- turn 11
    {
      rule(-1, 0, cannon(1), cannon(0)),
      function(self, party, battle) if roll_at_most(50) then return magic(spells.wevlen) end return magic(spells.electrulen) end,
      rule(-1, 0, cannon(1), cannon(0)),
      function(self, party, battle) if roll_at_most(50) then return magic(spells.wevlen) end return magic(spells.electrulen) end,
    },
    -- turn 12
    {
      rule(-1, 0, cannon(1), cannon(0)),
      function(self, party, battle) if roll_at_most(50) then return magic(spells.wevlen) end return magic(spells.electrulen) end,
      rule(-1, 0, cannon(1), cannon(0)),
      function(self, party, battle) if roll_at_most(50) then return magic(spells.wevlen) end return magic(spells.electrulen) end,
    },
    -- turn 13
    {
      function(self, party, battle) if roll_at_most(50) then return magic(spells.wevlen) end return magic(spells.electrulen) end,
      rule(-1, 0, cannon(1), cannon(0)),
      function(self, party, battle) if roll_at_most(50) then return magic(spells.wevlen) end return magic(spells.electrulen) end,
      function(self, party, battle) if roll_at_most(50) then return magic(spells.wevlen) end return magic(spells.electrulen) end,
    },
    -- turn 14
    {
      rule(-1, 0, cannon(1), cannon(0)),
      function(self, party, battle) if roll_at_most(50) then return magic(spells.wevlen) end return magic(spells.electrulen) end,
      rule(-1, 0, cannon(1), cannon(0)),
      function(self, party, battle) if roll_at_most(50) then return magic(spells.wevlen) end return magic(spells.electrulen) end,
    },
    -- turn 15
    {
      rule(-1, 0, cannon(3), cannon(0)),
      rule(-1, 0, magic(spells.driln), cannon(0)),
      rule(-1, 0, magic(spells.quika), cannon(0)),
      function(self, party, battle) if party.hull_at_most(50) then return cannon(1) end return cannon(3) end,
    },
    -- turn 16
    {
      rule(-1, 0, cannon(1), cannon(0)),
      rule(-1, 0, nothing({ kind = 4, skill = 2 }), cannon(0)),
      rule(-1, 0, cannon(3), cannon(0)),
      function(self, party, battle) if battle.state_3_or_two_cannon_hits() then return guard() end return nothing({ kind = 4, skill = 2 }) end,
    },
    -- turn 17
    {
      rule(-1, 0, magic(spells.quika), cannon(0)),
      rule(-1, 0, cannon(3), cannon(0)),
      function(self, party, battle) if battle.state_3_or_two_cannon_hits() then return guard() end return nothing({ kind = 4, skill = 2 }) end,
      function(self, party, battle) if party.hull_at_most(50) then return cannon(1) end return cannon(3) end,
    },
    -- turn 18
    {
      function(self, party, battle) if party.hull_at_most(50) then return nothing({ kind = 4, skill = 2 }) end return magic(spells.driln) end,
      function(self, party, battle) if roll_at_most(50) then return magic(spells.pyrulen) end return magic(spells.crystalen) end,
      function(self, party, battle) if roll_at_most(50) then return magic(spells.wevlen) end return magic(spells.electrulen) end,
      rule(-1, 0, cannon(2), cannon(0)),
    },
    -- turn 19
    {
      function(self, party, battle) if roll_at_most(50) then return magic(spells.wevlen) end return magic(spells.crystalen) end,
      rule(-1, 0, cannon(2), cannon(0)),
      function(self, party, battle) if roll_at_most(50) then return magic(spells.pyrulen) end return magic(spells.electrulen) end,
      rule(-1, 0, cannon(2), cannon(0)),
    },
  },
}
