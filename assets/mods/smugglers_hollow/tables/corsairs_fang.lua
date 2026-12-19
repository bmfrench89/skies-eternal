-- Smugglers' Hollow: the Corsair's Fang, the sword in the hollow's chest (events/me361a.lua).
-- Weapon 74 (0x4A) is the first of the disc's six unused records (74 to 79, each named
-- "dummy weapon" in Japanese, priced 0 and sorted last), so no weapon of the game changes.
-- Its description is longer than the short text the six share on the disc, so the game
-- keeps it in its text extension block (docs/game-tables.md, "description").
--
-- An early find: a little above the Sky Cutlass (45), with better aim and a touch of speed.
return {
  weapons = {
    [74] = {
      name = "Corsair's Fang",
      member = member.vyse,
      sell_percent = 50,
      sort_by_kind = 2, -- by kind: after the Sky Cutlass (2), before the Assassin Blade (3)
      sort_by_name = 5, -- by name: after Boomerang (5), before Cupicone (6)
      effect = -1,
      price = 900,
      attack = 46,
      hit = 94,
      bonuses = { { stat = stat.quick, value = 4 } },
      description = "A smuggler's cutlass, hidden in a wreck below\x0APirate Isle. Light and quick in the hand.",
    },
  },
}
