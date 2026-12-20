-- Six-Moon Tempest (magic id 62, tables/six_moon_tempest.lua): Vyse's action records for it,
-- added to the battle's action table. The 0x18 record plays a motion of Vyse's own model (64,
-- as the combo S-moves' records do) without flag 0x80000, which would load an external motion
-- named for the move (E6706224) that exists nowhere (docs/new-moves.md, part 2); the 0x1E
-- record is the move's approach. The numbers are those proven on the Thor with the move's
-- scene (2026-12-20).
return actions {
  patch = files.bchara.ma000_std,
  record { action = 0x18, type = 1, slot = 8, motion = 64, flags = 0x88000000, value = 62,
      speed = 2.5182962e-06, blend = 1.0 },
  record { action = 0x1E, type = 1, slot = 8, flags = 0x90800000, value = 62, height = 3,
      speed = 5.0, blend = 0.3 },
}
