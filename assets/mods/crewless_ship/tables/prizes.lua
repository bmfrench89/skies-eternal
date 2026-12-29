-- What the crew leave behind: armor from record 59 on (item 139) and accessories from record 67 on (item 227), of the disc's
-- unused ones (139 to 159, 223 to 239), so nothing of the game changes. Each is a little better than what the shops have by
-- then, for the one who can least do without it.
return {
  armor = {
    [139] = {
      name = "Fuseproof Coat",
      who = who.aika,
      sell_percent = 50,
      sort_by_kind = 48, -- by kind: with the Vengeance Armor (48), before the Swift Dress (49)
      sort_by_name = 21, -- by name: after the Flame Mantle (20), before the Gaia Cape (22)
      price = 5600,
      bonuses = { { stat = stat.defense, value = 150 }, { stat = stat.magic_defense, value = 160 },
        { stat = stat.red, value = -4 }, { stat = stat.quick, value = 5 } },
      description = "A gunner's coat that has seen every kind of\x0Afire. Defends the wearer against Red damage.",
    },
    [140] = {
      name = "Cast-Iron Apron",
      who = who.drachma | who.vyse | who.gilder,
      sell_percent = 50,
      sort_by_kind = 54, -- with the Plated Armor (54)
      sort_by_name = 8, -- after the Caravan Armor (7)
      price = 5900,
      bonuses = { { stat = stat.defense, value = 178 }, { stat = stat.magic_defense, value = 142 },
        { stat = stat.poison, value = -10 }, { stat = stat.quick, value = -8 } },
      description = "Heavy as a stove, and nothing gets through it.\x0AProtects the wearer from Poison.",
    },
    [141] = {
      name = "Winter Mantle",
      who = who.enrique | who.vyse | who.gilder,
      sell_percent = 50,
      sort_by_kind = 53, -- after the Gaia Cape (52)
      sort_by_name = 61, -- the last by name
      price = 6100,
      bonuses = { { stat = stat.defense, value = 164 }, { stat = stat.magic_defense, value = 176 },
        { stat = stat.sleep, value = -10 }, { stat = stat.purple, value = -4 } },
      description = "A surgeon's cloak that the cold itself wore thin.\x0AWards off Sleep and Purple damage.",
    },
    [142] = {
      name = "Quiet Veil",
      who = who.fina | who.aika,
      sell_percent = 50,
      sort_by_kind = 55, -- with the Robe of Truth (55)
      sort_by_name = 46, -- after the Plated Armor (45)
      price = 6300,
      bonuses = { { stat = stat.defense, value = 152 }, { stat = stat.magic_defense, value = 188 },
        { stat = stat.silence, value = -10 }, { stat = stat.will, value = 15 } },
      description = "Whoever wears it is never at a loss for words.\x0AProtects the wearer from Silence.",
    },
  },
  accessories = {
    [227] = {
      name = "Lookout's Lens",
      who = who.gilder | who.vyse | who.aika,
      sell_percent = 50,
      sort_by_kind = 48, -- with the Critical Vision (48)
      sort_by_name = 30, -- with the Lover's Ring (30)
      price = 6900,
      bonuses = { { stat = stat.hit, value = 70 }, { stat = stat.attack, value = 32 }, { stat = stat.dodge, value = 10 } },
      description = "One glass of a spyglass that never missed a sail.\x0AMakes the wearer's blows strong and sure.",
    },
    [228] = {
      name = "Storm Goggles",
      who = who.vyse | who.enrique | who.aika,
      sell_percent = 50,
      sort_by_kind = 47, -- with the Nocturnal Sight (47)
      sort_by_name = 52, -- with The Unseen Hand (52)
      price = 7100,
      bonuses = { { stat = stat.attack, value = 24 }, { stat = stat.hit, value = 50 }, { stat = stat.counter, value = 20 },
        { stat = stat.yellow, value = -4 } },
      description = "The lenses darken just before lightning strikes.\x0AThe wearer sees a blow coming, and answers it.",
    },
    [229] = {
      name = "Last Lantern",
      who = who.vyse | who.aika | who.fina | who.drachma | who.enrique | who.gilder,
      sell_percent = 0, -- cannot be sold
      sort_by_kind = 60, -- after all the others
      sort_by_name = 30, -- with the Lover's Ring (30)
      price = 0,
      bonuses = { { stat = stat.defense, value = 40 }, { stat = stat.magic_defense, value = 60 }, { stat = stat.will, value = 25 },
        { stat = stat.quick, value = 20 } },
      description = "It burns in six colors and never goes out.\x0AA ship that has its lights will find its way home.",
    },
  },
}
