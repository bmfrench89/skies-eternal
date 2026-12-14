-- Maeson 1.51, as a Lua patch mod. Written by tools/mods/disc_mod.py from the mod's own
-- files: only the values the mod changes, named by file and number.

ship_ai {
  source = { program = 0x53EBC22E42C73459 },  -- your disc's field/r541a.tec
  turns = {
    -- turn 1
    {
      function(self, party, battle) if roll_at_most(30) then return guard({ skill = 0 }) end return cannon(2, { lands_in = 1 }) end,
      function(self, party, battle) if roll_at_most(50) then return magic(spells.sylenis) end return cannon(0) end,
      function(self, party, battle) if roll_at_most(10) then return magic(spells.pyrulen) end return cannon(1, { lands_in = 1 }) end,
      function(self, party, battle) if roll_at_most(20) then return guard({ skill = 0 }) end return cannon(0) end,
    },
    -- turn 2
    {
      function(self, party, battle) if roll_at_most(50) then return focus({ skill = 0 }) end return guard({ skill = 0 }) end,
      function(self, party, battle) if roll_at_most(65) then return cannon(1, { lands_in = 1 }) end return magic(spells.drilnos) end,
      function(self, party, battle) if self.hull_at_most(70) then return magic(spells.sacres) end return magic(spells.pyrulen) end,
      function(self, party, battle) if roll_at_most(30) then return cannon(0) end return cannon(1) end,
    },
    -- turn 3
    {
      function(self, party, battle) if roll_at_most(80) then return focus() end return cannon(1, { lands_in = 2 }) end,
      function(self, party, battle) if roll_at_most(50) then return magic(spells.pyrulen) end return cannon(0) end,
      function(self, party, battle) if roll_at_most(50) then return magic(spells.pyrulen) end return cannon(2, { lands_in = 1 }) end,
      function(self, party, battle) if roll_at_most(50) then return guard({ skill = 0 }) end return cannon(0) end,
    },
  },
}
