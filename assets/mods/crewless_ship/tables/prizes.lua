-- What the crew leave behind: armor from record 59 on (item 139), of the disc's unused ones (139 to 159), so nothing of the
-- game changes. Each is a little better than what the shops have by then, for the one who can least do without it.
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
  },
}
