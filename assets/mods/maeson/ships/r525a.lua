-- Maeson 1.51, as a Lua patch mod. Written by tools/mods/disc_mod.py from the mod's own
-- files: only the values the mod changes, named by file and number.

ship_ai {
  source = { program = 0x3C53D0B2423560B5 },  -- your disc's field/r525a.tec
  turns = {
    -- turn 1
    {
      function(self, party, battle) if roll_at_most(20) then return cannon(2, { lands_in = 2 }) end return focus() end,
      function(self, party, battle) if roll_at_most(50) then return cannon(0) end return magic(spells.wevles) end,
      function(self, party, battle) if roll_at_most(50) then return guard({ skill = 0 }) end return cannon(2, { lands_in = 1 }) end,
      function(self, party, battle) if roll_at_most(50) then return cannon(0) end return magic(spells.crystali) end,
    },
    -- turn 2
    {
      rule(-1, 0, cannon(0), nothing()),
      rule(-1, 0, magic(spells.wevles), nothing()),
      function(self, party, battle) if roll_at_most(80) then return magic(spells.crystales) end return cannon(2, { lands_in = 1 }) end,
      function(self, party, battle) if self.hull_at_most(20) then return magic(spells.sacri) end return focus({ skill = 0 }) end,
    },
    -- turn 3
    {
      function(self, party, battle) if roll_at_most(50) then return magic(spells.crystales) end return magic(spells.wevles) end,
      function(self, party, battle) if roll_at_most(50) then return nothing({ kind = 4, skill = 0 }) end return cannon(2, { lands_in = 1 }) end,
      function(self, party, battle) if roll_at_most(50) then return cannon(0) end return focus() end,
      function(self, party, battle) if roll_at_most(90) then return guard() end return magic(spells.sacri) end,
    },
    -- turn 4
    {
      function(self, party, battle) if roll_at_most(50) then return cannon(0) end return nothing({ kind = 4, skill = 0 }) end,
      rule(-1, 0, cannon(0), nothing()),
      function(self, party, battle) if roll_at_most(50) then return focus() end return nothing({ kind = 4, skill = 0 }) end,
      function(self, party, battle) if battle.previous_round_26_is(plays.focus) then return magic(spells.crystales) end return cannon(0) end,
    },
    -- turn 5
    {
      rule(-1, 0, cannon(0), focus()),
      function(self, party, battle) if battle.previous_round_26_is(plays.focus) then return focus() end return nothing({ kind = 4, skill = 0 }) end,
      function(self, party, battle) if battle.previous_round_26_is(plays.focus) then return magic(spells.sacri) end return nothing({ kind = 4, skill = 0 }) end,
      rule(-1, 0, nothing({ kind = 4, skill = 0 }), nothing()),
    },
  },
}
