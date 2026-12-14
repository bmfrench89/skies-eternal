-- Maeson 1.51, as a Lua patch mod. Written by tools/mods/disc_mod.py from the mod's own
-- files: only the values the mod changes, named by file and number.

ship_ai {
  source = { program = 0x29F0DA6C61700C23 },  -- your disc's field/r556a.tec
  turns = {
    -- turn 1
    {
      function(self, party, battle) if party.hull_at_most(50) then return nothing({ kind = 4 }) end return magic(spells.pyres) end,
      function(self, party, battle) if party.hull_at_most(20) then return nothing({ kind = 4 }) end return magic(spells.pyres) end,
      function(self, party, battle) if roll_at_most(30) then return guard({ skill = 0 }) end return focus({ skill = 0 }) end,
      function(self, party, battle) if roll_at_most(10) then return guard({ skill = 0 }) end return cannon(1) end,
    },
    -- turn 2
    {
      function(self, party, battle) if party.hull_at_most(20) then return nothing({ kind = 4 }) end return magic(spells.pyres) end,
      function(self, party, battle) if self.hull_at_most(40) then return magic(spells.sacri) end return cannon(0) end,
      function(self, party, battle) if roll_at_most(30) then return guard({ skill = 0 }) end return nothing({ kind = 4 }) end,
      function(self, party, battle) if roll_at_most(30) then return guard({ skill = 0 }) end return magic(spells.pyres) end,
    },
    -- turn 3
    {
      function(self, party, battle) if self.hull_at_most(20) then return magic(spells.sacri) end return cannon(1, { lands_in = 3 }) end,
      function(self, party, battle) if self.hull_at_most(10) then return magic(spells.sacri) end return magic(spells.pyres) end,
      function(self, party, battle) if roll_at_most(50) then return focus({ skill = 0 }) end return guard({ skill = 0 }) end,
      function(self, party, battle) if self.hull_at_most(10) then return magic(spells.sacri) end return magic(spells.pyres) end,
    },
    -- turn 4
    {
      function(self, party, battle) if roll_at_most(50) then return cannon(1, { lands_in = 2 }) end return focus({ skill = 0 }) end,
      function(self, party, battle) if self.hull_at_most(30) then return guard({ skill = 0 }) end return nothing({ kind = 4 }) end,
      function(self, party, battle) if roll_at_most(30) then return magic(spells.sacri) end return focus({ skill = 0 }) end,
      function(self, party, battle) if roll_at_most(50) then return focus({ skill = 0 }) end return cannon(0) end,
    },
  },
}
