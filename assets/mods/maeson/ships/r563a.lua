-- Maeson 1.51, as a Lua patch mod. Written by tools/mods/disc_mod.py from the mod's own
-- files: only the values the mod changes, named by file and number.

ship_ai {
  source = { program = 0x6EF738664C34EE35 },  -- your disc's field/r563a.tec
  turns = {
    -- turn 1
    {
      function(self, party, battle) if self.hull_at_most(99) then return focus({ skill = 0 }) end return magic(spells.quika) end,
      function(self, party, battle) if roll_at_most(50) then return guard({ skill = 0 }) end return magic(spells.pyrum) end,
      function(self, party, battle) if roll_at_most(50) then return focus({ skill = 0 }) end return magic(spells.electrum) end,
      function(self, party, battle) if roll_at_most(50) then return cannon(0) end return magic(spells.pyrum) end,
    },
    -- turn 2
    {
      function(self, party, battle) if roll_at_most(50) then return nothing({ kind = 4, skill = 0 }) end return magic(spells.electrum) end,
      rule(-1, 0, guard({ skill = 0 }), magic(spells.pyrum)),
      function(self, party, battle) if roll_at_most(50) then return nothing({ kind = 4, skill = 0 }) end return magic(spells.electrum) end,
      function(self, party, battle) if party.hull_at_most(90) then return nothing({ kind = 4, skill = 0 }) end return magic(spells.driln) end,
    },
    -- turn 3
    {
      function(self, party, battle) if roll_at_most(50) then return nothing({ kind = 4, skill = 0 }) end return magic(spells.pyrum) end,
      function(self, party, battle) if roll_at_most(50) then return guard({ skill = 0 }) end return magic(spells.electrum) end,
      function(self, party, battle) if roll_at_most(50) then return nothing({ kind = 4, skill = 0 }) end return magic(spells.pyrum) end,
      function(self, party, battle) if roll_at_most(50) then return focus({ skill = 0 }) end return magic(spells.electrum) end,
    },
    -- turn 4
    {
      function(self, party, battle) if roll_at_most(50) then return nothing({ kind = 4, skill = 0 }) end return magic(spells.pyrum) end,
      cannon(0),
      function(self, party, battle) if roll_at_most(50) then return nothing({ kind = 4, skill = 0 }) end return magic(spells.electrum) end,
      function(self, party, battle) if self.hull_at_most(40) then return magic(spells.driln) end return magic(spells.pyrum) end,
    },
    -- turn 5
    {
      function(self, party, battle) if roll_at_most(50) then return nothing({ kind = 4, skill = 0 }) end return magic(spells.electrum) end,
      function(self, party, battle) if roll_at_most(50) then return guard({ skill = 0 }) end return magic(spells.pyrum) end,
      function(self, party, battle) if roll_at_most(50) then return nothing({ kind = 4, skill = 0 }) end return magic(spells.electrum) end,
      function(self, party, battle) if self.hull_at_most(40) then return magic(spells.quika) end return magic(spells.pyrum) end,
    },
  },
}
