-- The Dragon Pearl (magic id 63, tables/dragon_pearl.lua): Aika's action records for it, added
-- to the battle's action table. The 0x18 record plays a motion of Aika's own model without flag
-- 0x80000, which would load an external motion named for the move that exists nowhere
-- (docs/new-moves.md, part 2); the 0x1E record is the move's approach. The numbers are the
-- Tempest's records', which are Vyse's: 64 is the motion his combo S-moves' records name, and
-- which motion of Aika's it is only a run shows (with a number her model lacks she would keep the
-- pose she has). If it does not suit her, look first in her own 0x18 records with value 60 and 61,
-- the combos' (--extract-scripts writes them to effects/bchara/ma001_std.lua). It must not be her
-- casting motion, the one of her record 0x15: the game would play the move as a spell.
return actions {
  patch = files.bchara.ma001_std,
  record { action = 0x18, type = 1, slot = 8, motion = 64, flags = 0x88000000, value = 63,
      speed = 2.5182962e-06, blend = 1.0 },
  record { action = 0x1E, type = 1, slot = 8, flags = 0x90800000, value = 63, height = 3,
      speed = 5.0, blend = 0.3 },
}
