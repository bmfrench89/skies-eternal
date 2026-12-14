-- Maeson 1.51, as a Lua patch mod. Written by tools/mods/disc_mod.py from the mod's own
-- files: only the values the mod changes, named by file and number.

return {
  armor = {
    [items.finas_robe] = {
      bonuses = { { stat = stat.defense, _pad_1 = 0, value = 55 }, { stat = stat.magic_defense, _pad_1 = 0, value = 65 }, { stat = stat.none, _pad_1 = 0, value = 0 }, { stat = stat.none, _pad_1 = 0, value = 0 } },
    },
    [items.enriques_coat] = {
      bonuses = { { stat = stat.defense, _pad_1 = 0, value = 120 }, { stat = stat.magic_defense, _pad_1 = 0, value = 130 }, { stat = stat.hit, _pad_1 = 0, value = 10 }, { stat = stat.dodge, _pad_1 = 0, value = 5 } },
    },
    [items.gilders_mail] = {
      bonuses = { { stat = stat.defense, _pad_1 = 0, value = 116 }, { stat = stat.magic_defense, _pad_1 = 0, value = 100 }, { stat = stat.hit, _pad_1 = 0, value = 10 }, { stat = stat.none, _pad_1 = 0, value = 0 } },
    },
    [items.light_robe] = {
      who = 58,
      price = 170,
      bonuses = { { stat = stat.defense, _pad_1 = 0, value = 30 }, { stat = stat.magic_defense, _pad_1 = 0, value = 37 }, { stat = stat.will, _pad_1 = 0, value = 5 }, { stat = stat.none, _pad_1 = 0, value = 0 } },
    },
    [items.valuan_uniform] = {
      bonuses = { { stat = stat.defense, _pad_1 = 0, value = 37 }, { stat = stat.magic_defense, _pad_1 = 0, value = 30 }, { stat = stat.hit, _pad_1 = 0, value = 5 }, { stat = stat.none, _pad_1 = 0, value = 0 } },
    },
    [items.sailor_uniform] = {
      bonuses = { { stat = stat.defense, _pad_1 = 0, value = 45 }, { stat = stat.magic_defense, _pad_1 = 0, value = 45 }, { stat = stat.quick, _pad_1 = 0, value = 5 }, { stat = stat.none, _pad_1 = 0, value = 0 } },
    },
    [items.mystic_dress] = {
      bonuses = { { stat = stat.defense, _pad_1 = 0, value = 42 }, { stat = stat.magic_defense, _pad_1 = 0, value = 50 }, { stat = stat.weak, _pad_1 = 0, value = -10 }, { stat = stat.none, _pad_1 = 0, value = 0 } },
      description = "A dress made of magically resistant fabric that\x0Aenables the wearer to resist Weak.       ",
    },
    [items.valuan_armor] = {
      bonuses = { { stat = stat.defense, _pad_1 = 0, value = 52 }, { stat = stat.magic_defense, _pad_1 = 0, value = 45 }, { stat = stat.none, _pad_1 = 0, value = 0 }, { stat = stat.none, _pad_1 = 0, value = 0 } },
      description = "An old suit of armor worn by guards in the\x0AValuan Imperial Palace.",
    },
    [items.elastamor] = {
      description = "A tight-fitting suit that resists damage from\x0AYellow type attacks. ",
    },
    [items.raincoat] = {
      bonuses = { { stat = stat.defense, _pad_1 = 0, value = 56 }, { stat = stat.magic_defense, _pad_1 = 0, value = 56 }, { stat = stat.blue, _pad_1 = 0, value = -2 }, { stat = stat.none, _pad_1 = 0, value = 0 } },
    },
    [items.nasrean_mail] = {
      description = "Durable, lightweight outfit made for desert\x0Atravel. Defends the wearer against Red damage. ",
    },
    [items.ceramic_armor] = {
      bonuses = { { stat = stat.defense, _pad_1 = 0, value = 75 }, { stat = stat.magic_defense, _pad_1 = 0, value = 65 }, { stat = stat.dodge, _pad_1 = 0, value = 5 }, { stat = stat.none, _pad_1 = 0, value = 0 } },
    },
    [items.agile_robe] = {
      bonuses = { { stat = stat.defense, _pad_1 = 0, value = 65 }, { stat = stat.magic_defense, _pad_1 = 0, value = 70 }, { stat = stat.hit, _pad_1 = 0, value = 10 }, { stat = stat.dodge, _pad_1 = 0, value = 5 } },
    },
    [items.miners_overalls] = {
      bonuses = { { stat = stat.defense, _pad_1 = 0, value = 90 }, { stat = stat.magic_defense, _pad_1 = 0, value = 80 }, { stat = stat.stone, _pad_1 = 0, value = -2 }, { stat = stat.none, _pad_1 = 0, value = 0 } },
      description = "Thick overalls, worn by miners. Very handy\x0Aas it protects from the Stone status.     ",
    },
    [items.fiber_robe] = {
      bonuses = { { stat = stat.defense, _pad_1 = 0, value = 75 }, { stat = stat.magic_defense, _pad_1 = 0, value = 95 }, { stat = stat.will, _pad_1 = 0, value = 10 }, { stat = stat.none, _pad_1 = 0, value = 0 } },
    },
    [items.golden_armor] = {
      bonuses = { { stat = stat.defense, _pad_1 = 0, value = 95 }, { stat = stat.magic_defense, _pad_1 = 0, value = 75 }, { stat = stat.attack, _pad_1 = 0, value = 10 }, { stat = stat.none, _pad_1 = 0, value = 0 } },
    },
    [items.ixatakan_armor] = {
      description = "A cloth tunic worn in the jungle, designed to\x0Aprotect its user from Green damage. ",
    },
    [items.caravan_armor] = {
      who = 63,
      price = 2350,
      bonuses = { { stat = stat.defense, _pad_1 = 0, value = 75 }, { stat = stat.magic_defense, _pad_1 = 0, value = 75 }, { stat = stat.red, _pad_1 = 0, value = -2 }, { stat = stat.purple, _pad_1 = 0, value = -2 } },
      description = "Thick armor that protects from Red and \x0APurple damage. ",
    },
    [items.daccats_tunic] = {
      description = "A Legendary Tunic said to have been worn by\x0ADaccat. Protects the user from Blue damage.",
    },
    [items.soranchu_robe] = {
      who = 63,
      bonuses = { { stat = stat.defense, _pad_1 = 0, value = 136 }, { stat = stat.magic_defense, _pad_1 = 0, value = 136 }, { stat = stat.will, _pad_1 = 0, value = 15 }, { stat = stat.none, _pad_1 = 0, value = 0 } },
    },
    [items.captains_cloak] = {
      who = 63,
      price = 8000,
      bonuses = { { stat = stat.defense, _pad_1 = 0, value = 145 }, { stat = stat.magic_defense, _pad_1 = 0, value = 145 }, { stat = stat.will, _pad_1 = 0, value = 20 }, { stat = stat.none, _pad_1 = 0, value = 0 } },
    },
    [items.blessed_robe] = {
      price = 7000,
      description = "Robe blessed in holy water, it's light weight\x0Aallows the wearer to be more Agile.",
    },
    [items.insulated_mail] = {
      price = 7777,
      description = "An insulated tunic made from very thin fabric.\x0AProtects the wearer from Purple damage.",
    },
    [items.vengeance_armor] = {
      price = 8400,
      bonuses = { { stat = stat.defense, _pad_1 = 0, value = 165 }, { stat = stat.magic_defense, _pad_1 = 0, value = 150 }, { stat = stat.counter, _pad_1 = 0, value = 20 }, { stat = stat.none, _pad_1 = 0, value = 0 } },
    },
    [items.swift_dress] = {
      price = 7600,
      bonuses = { { stat = stat.defense, _pad_1 = 0, value = 155 }, { stat = stat.magic_defense, _pad_1 = 0, value = 170 }, { stat = stat.quick, _pad_1 = 0, value = 20 }, { stat = stat.none, _pad_1 = 0, value = 0 } },
      description = "An enchanted dress that increases the wearer's\x0AQuick.",
    },
    [items.gaia_cape] = {
      who = 63,
      price = 9500,
      bonuses = { { stat = stat.defense, _pad_1 = 0, value = 155 }, { stat = stat.magic_defense, _pad_1 = 0, value = 155 }, { stat = stat.will, _pad_1 = 0, value = 35 }, { stat = stat.quick, _pad_1 = 0, value = 5 } },
    },
    [items.robe_of_faith] = {
      price = 8500,
      bonuses = { { stat = stat.defense, _pad_1 = 0, value = 155 }, { stat = stat.magic_defense, _pad_1 = 0, value = 155 }, { stat = stat.hit, _pad_1 = 0, value = 30 }, { stat = stat.dodge, _pad_1 = 0, value = 15 } },
    },
    [items.plated_armor] = {
      price = 9000,
      bonuses = { { stat = stat.defense, _pad_1 = 0, value = 190 }, { stat = stat.magic_defense, _pad_1 = 0, value = 170 }, { stat = stat.none, _pad_1 = 0, value = 0 }, { stat = stat.none, _pad_1 = 0, value = 0 } },
    },
    [items.robe_of_truth] = {
      price = 8000,
      bonuses = { { stat = stat.defense, _pad_1 = 0, value = 170 }, { stat = stat.magic_defense, _pad_1 = 0, value = 190 }, { stat = stat.none, _pad_1 = 0, value = 0 }, { stat = stat.none, _pad_1 = 0, value = 0 } },
    },
    [items.berzerker_mail] = {
      who = 63,
      bonuses = { { stat = stat.defense, _pad_1 = 0, value = 155 }, { stat = stat.magic_defense, _pad_1 = 0, value = 155 }, { stat = stat.attack, _pad_1 = 0, value = 25 }, { stat = stat.hit, _pad_1 = 0, value = 15 } },
    },
    [items.focus_robe] = {
      bonuses = { { stat = stat.defense, _pad_1 = 0, value = 110 }, { stat = stat.magic_defense, _pad_1 = 0, value = 110 }, { stat = stat.will, _pad_1 = 0, value = 75 }, { stat = stat.none, _pad_1 = 0, value = 0 } },
      description = "A Robe that allows the wearer to mentally\x0Achannel energy, increasing her Will.",
    },
    [items.nasr_combat_mail] = {
      description = "An old uniform worn in the Valua-Nasr War.\x0AIt boosts Attack power and Will.  ",
    },
    [items.daccats_armor] = {
      bonuses = { { stat = stat.defense, _pad_1 = 0, value = 108 }, { stat = stat.magic_defense, _pad_1 = 0, value = 108 }, { stat = stat.sleep, _pad_1 = 0, value = -10 }, { stat = stat.none, _pad_1 = 0, value = 0 } },
      description = "Protects from Sleep, and is engraved\x0Awith Daccat's Seal.",
    },
    [items.victory_mail] = {
      description = "Enchanted suit of armor that raises the Attack\x0Apower and Will of the wearer.",
    },
    [items.flame_mantle] = {
      who = 63,
      bonuses = { { stat = stat.defense, _pad_1 = 0, value = 75 }, { stat = stat.magic_defense, _pad_1 = 0, value = 70 }, { stat = stat.red, _pad_1 = 0, value = -2 }, { stat = stat.none, _pad_1 = 0, value = 0 } },
      description = "A dress created to protect from \x0ARed attacks.     ",
    },
    [items.ghost_mail] = {
      bonuses = { { stat = stat.defense, _pad_1 = 0, value = 126 }, { stat = stat.magic_defense, _pad_1 = 0, value = 126 }, { stat = stat.will, _pad_1 = 0, value = 10 }, { stat = stat.none, _pad_1 = 0, value = 0 } },
    },
    [items.light_coat] = {
      description = "A lightweight coat that increases the wearer's\x0ADodge.  ",
    },
    [items.fiber_mail] = {
      bonuses = { { stat = stat.defense, _pad_1 = 0, value = 165 }, { stat = stat.magic_defense, _pad_1 = 0, value = 140 }, { stat = stat.attack, _pad_1 = 0, value = 10 }, { stat = stat.none, _pad_1 = 0, value = 0 } },
    },
    [items.moon_robe] = {
      bonuses = { { stat = stat.defense, _pad_1 = 0, value = 140 }, { stat = stat.magic_defense, _pad_1 = 0, value = 165 }, { stat = stat.none, _pad_1 = 0, value = 0 }, { stat = stat.none, _pad_1 = 0, value = 0 } },
    },
  },
}
