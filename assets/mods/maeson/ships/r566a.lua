-- Maeson 1.51, as a Lua patch mod. Written by tools/mods/disc_mod.py from the mod's own
-- files: only the values the mod changes, named by file and number.

ship_ai {
  source = { program = 0xC5E91AD106DC1464 },  -- your disc's field/r566a.tec
  turns = {
    -- turn 1
    {
      function(self, party, battle) if roll_at_most(50) then return nothing({ kind = 4, skill = 0 }) end return focus({ skill = 0 }) end,
      function(self, party, battle) if self.hull_at_most(30) then return cannon(0) end return magic(spells.crystales) end,
      function(self, party, battle) if self.hull_at_most(30) then return cannon(1) end return magic(spells.electrum) end,
      function(self, party, battle) if self.hull_at_most(30) then return magic(spells.sacri) end return focus({ skill = 0 }) end,
    },
    -- turn 2
    {
      magic(spells.electrum),
      magic(spells.electrum),
      function(self, party, battle) if self.hull_at_most(30) then return cannon(0) end return magic(spells.crystales) end,
      function(self, party, battle) if self.hull_at_most(30) then return cannon(0) end return magic(spells.electrum) end,
    },
    -- turn 3
    {
      function(self, party, battle) if roll_at_most(10) then return magic(spells.quika) end return focus({ skill = 0 }) end,
      rule(-1, 0, nothing({ kind = 4, skill = 0 }), magic(spells.wevlum)),
      rule(-1, 0, nothing({ kind = 4, skill = 0 }), focus({ skill = 0 })),
      function(self, party, battle) if self.hull_at_most(30) then return cannon(0) end return magic(spells.electrum) end,
    },
    -- turn 4
    {
      function(self, party, battle) if self.hull_at_most(30) then return cannon(0) end return magic(spells.wevlum) end,
      function(self, party, battle) if self.hull_at_most(30) then return cannon(1, { lands_in = 3 }) end return focus({ skill = 0 }) end,
      function(self, party, battle) if self.hull_at_most(30) then return focus({ skill = 0 }) end return magic(spells.electrum) end,
      function(self, party, battle) if self.hull_at_most(30) then return cannon(0) end return magic(spells.electrum) end,
    },
  },
}
