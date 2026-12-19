-- Rare Finds: four weapons no shop sells, each a rare drop of one kind of enemy (drops.lua).
-- Weapons 75 to 78 are four of the disc's six unused records (74 to 79, each named "dummy
-- weapon" in Japanese, priced 0 and sorted last; the bundled smugglers_hollow mod uses 74),
-- so no weapon of the game changes. Their descriptions are longer than the short text the
-- six share on the disc, so the game keeps them in its text extension block
-- (docs/game-tables.md, "description").
--
-- Each is a little better than what its wielder can buy where it drops, and no better than
-- the next town's. sort_by_kind places it among its wielder's weapons, sort_by_name in the
-- alphabetical order; a value two weapons share sorts them by id.
return {
  weapons = {
    -- Aika, the Temple of Pyrynn. Next to the Dancing Arc (65) and the temple's own rare
    -- Storm Wing (69): more attack and aim than either, no effect.
    [75] = {
      name = "Gale Crescent",
      member = member.aika,
      sell_percent = 50,
      sort_by_kind = 23, -- after the Storm Wing (23), before the Hunting Arc (24)
      sort_by_name = 30, -- after Frostblade (30), before Gilder Special (31)
      effect = -1,
      price = 1500,
      attack = 74,
      hit = 125,
      bonuses = { { stat = stat.quick, value = 5 } },
      description = "A crescent of desert bronze that rides the hot\x0Awinds back to the hand. Quick and true.",
    },
    -- Drachma, the Valuan sewers. Above the Beak Hand (60), below the Excavation Arm (73).
    [76] = {
      name = "Harpoon Arm",
      member = member.drachma,
      sell_percent = 50,
      sort_by_kind = 52, -- after the Beak Hand (52), before the Excavation Arm (53)
      sort_by_name = 33, -- after Grendel Wing (33), before Hook Hand (34)
      effect = -1,
      price = 1200,
      attack = 66,
      hit = 90,
      bonuses = { { stat = stat.power, value = 4 } },
      description = "An old whaler's harpoon fixed to an iron arm.\x0AHeavier, and surer, than it looks.",
    },
    -- Gilder, Daccat's island. Above the Daccat Custom (120), the island's other rare
    -- pistol, with the Flutter Blade's effect: a hit may leave the foe confused.
    [77] = {
      name = "Heartbreaker",
      member = member.gilder,
      sell_percent = 50,
      sort_by_kind = 68, -- after the Daccat Custom (68), before the Valuan Pistol (69)
      sort_by_name = 33, -- after Grendel Wing (33), before Hook Hand (34)
      effect = 3, -- weapon_effects 3: confusion, the Flutter Blade's
      price = 4800,
      attack = 128,
      hit = 105,
      description = "A gilded pistol won in a duel over a lady's\x0Ahonor. Its shots may leave a foe confused.",
    },
    -- Enrique, Glacia. Between the Stoneblade (171) and Soltis's rare Serpent Strike (179).
    [78] = {
      name = "Prince's Sabre",
      member = member.enrique,
      sell_percent = 50,
      sort_by_kind = 64, -- after the Stoneblade (64), before the Serpent Strike (65)
      sort_by_name = 48, -- after Pirate Cutlass (48), before Rapier (49)
      effect = -1,
      price = 10500,
      attack = 176,
      hit = 100,
      bonuses = { { stat = stat.will, value = 8 } },
      description = "A sabre of the Valuan royal line, lost in the\x0Aice. It steadies the will of its bearer.",
    },
  },
}
