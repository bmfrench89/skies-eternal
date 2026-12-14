-- Maeson 1.51, as a Lua patch mod. Written by tools/mods/disc_mod.py from the mod's own
-- files: only the values the mod changes, named by file and number.

ship_ai {
  source = { program = 0xEC08276265FF5947 },  -- your disc's field/r507a.tec
  turns = {
    -- turn 1
    {
      rule(-1, 0, magic(spells.increm), cannon(0)),
      rule(-1, 0, magic(spells.pyres), cannon(0)),
      rule(-1, 0, focus({ skill = 1 }), cannon(0)),
      function(self, party, battle) if party.hull_at_most(50) then return magic(spells.pyres) end return magic(spells.wevles) end,
    },
    -- turn 2
    {
      function(self, party, battle) if self.hull_at_most(50) then return cannon(0) end return magic(spells.pyres) end,
      rule(-1, 0, cannon(2, { lands_in = 1 }), cannon(0)),
      function(self, party, battle) if self.hull_at_most(50) then return cannon(0) end return magic(spells.wevles) end,
      rule(-1, 0, guard(), cannon(0)),
    },
    -- turn 3
    {
      rule(-1, 0, cannon(1, { lands_in = 2 }), cannon(0)),
      rule(-1, 0, cannon(2, { lands_in = 1 }), cannon(0)),
      function(self, party, battle) if self.hull_at_most(50) then return cannon(0) end return magic(spells.wevles) end,
      function(self, party, battle) if self.hull_at_most(30) then return magic(spells.sacri) end return guard() end,
    },
    -- turn 4
    {
      rule(-1, 0, cannon(1, { lands_in = 2 }), cannon(0)),
      rule(-1, 0, cannon(2, { lands_in = 1 }), cannon(0)),
      function(self, party, battle) if self.hull_at_most(50) then return cannon(0) end return magic(spells.wevles) end,
      function(self, party, battle) if self.hull_at_most(30) then return magic(spells.sacri) end return magic(spells.increm) end,
    },
    -- turn 5
    {
      rule(-1, 0, cannon(1, { lands_in = 2 }), cannon(0)),
      rule(-1, 0, nothing({ kind = 4, skill = 1 }), cannon(0)),
      rule(-1, 0, cannon(2, { lands_in = 1 }), cannon(0)),
      function(self, party, battle) if self.hull_at_most(50) then return cannon(0) end return magic(spells.pyres) end,
    },
    -- turn 6
    {
      function(self, party, battle) if self.hull_at_most(30) then return magic(spells.sacri) end return magic(spells.increm) end,
      rule(-1, 0, cannon(2, { lands_in = 2 }), cannon(0)),
      rule(-1, 0, cannon(1, { lands_in = 1 }), cannon(0)),
      function(self, party, battle) if self.hull_at_most(50) then return cannon(0) end return magic(spells.pyri) end,
    },
    -- turn 7
    {
      rule(-1, 0, focus({ skill = 1 }), cannon(0)),
      rule(-1, 0, cannon(1, { lands_in = 2 }), cannon(0)),
      rule(-1, 0, cannon(2, { lands_in = 1 }), cannon(0)),
      function(self, party, battle) if self.hull_at_most(50) then return cannon(0) end return magic(spells.wevlen) end,
    },
    -- turn 8
    {
      rule(-1, 0, focus({ skill = 1 }), cannon(0)),
      rule(-1, 0, cannon(2, { lands_in = 2 }), cannon(0)),
      rule(-1, 0, cannon(1, { lands_in = 1 }), cannon(0)),
      function(self, party, battle) if self.hull_at_most(50) then return cannon(0) end return magic(spells.wevlen) end,
    },
    -- turn 9
    {
      rule(-1, 0, cannon(1, { lands_in = 2 }), cannon(0)),
      rule(-1, 0, nothing({ kind = 4, skill = 1 }), cannon(0)),
      rule(-1, 0, cannon(2, { lands_in = 1 }), cannon(0)),
      function(self, party, battle) if self.hull_at_most(50) then return cannon(0) end return magic(spells.pyri) end,
    },
  },
}
