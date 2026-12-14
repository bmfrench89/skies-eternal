-- Maeson 1.51, as a Lua patch mod. Written by tools/mods/disc_mod.py from the mod's own
-- files: only the values the mod changes, named by file and number.

return {
  items = {
    [items.sacri_crystal] = {
      power = 300,
      value_1f = 0,
      description = "An enchanted crystal created by Mages of the\x0AGreen Moon. Restores 300 HP to one ally.",
    },
    [items.sacres_crystal] = {
      price = 150,
      power = 700,
      description = "An enchanted crystal created by Mages of the\x0AGreen Moon. Restores 700 HP to one ally.",
    },
    [items.sacrum_crystal] = {
      price = 700,
      power = 800,
      value_1f = 0,
      description = "nchanted crystal created by Mages of the\x0AGreen Moon. Restores 800 HP to all allies.     ",
    },
    [items.sacrulen_crystal] = {
      effect = 31,
      price = 2000,
      power = 3000,
      value_1f = 0,
      description = "An enchanted crystal created by Mages of the\x0AGreen Moon. Restores 3000 HP to one ally.",
    },
    [items.magic_droplet] = {
      price = 60,
      value_1f = 0,
    },
    [items.magic_dew] = {
      price = 800,
      power = 6,
      description = "A more concentrated form of the Magic Droplet.\x0ARestores 6 MP to one ally.  ",
    },
    [items.aura_of_valor] = {
      value_1f = 0,
    },
    [items.curia_crystal] = {
      price = 50,
    },
    [items.risan_crystal] = {
      price = 750,
      status_chance = 70,
      description = "An ensorcelled crystal that has a 70% chance of\x0Areviving one ally, with 50% of their maximum HP.",
    },
    [items.riselem_crystal] = {
      price = 2000,
    },
    [items.glyph_of_might] = {
      price = 8000,
      value_1f = -1,
    },
    [items.glyph_of_speed] = {
      price = 4000,
    },
    [items.healing_salve] = {
      price = 500,
    },
    [items.paranta_seed] = {
      price = 10000,
      power = 5,
      value_1f = 0,
      description = "The seed of a Paranta Tree, which blooms under\x0Aa full Red Moon. Increases Power by 5.",
    },
    [items.icyl_seed] = {
      price = 10000,
      power = 5,
      value_1f = 0,
      description = "The seed of an Icyl Tree, which blooms under a\x0Afull Purple Moon. Increases Will by 5.",
    },
    [items.zaal_seed] = {
      price = 10000,
      power = 5,
      value_1f = 0,
      description = "The seed of a Zaal Tree, which blooms under a\x0Afull Yellow Moon. Increases Vigor by 5.",
    },
    [items.dexus_seed] = {
      value_1f = 0,
    },
    [items.sylph_seed] = {
      price = 10000,
      power = 5,
      value_1f = 0,
      description = "The seed of a Sylph Tree, which blooms under a\x0Afull Blue Moon. Increases Quick by 5.",
    },
    [items.vidal_seed] = {
      price = 10000,
      power = 50,
      value_1f = 0,
      description = "The seed of a Vidal Tree, which blooms under a\x0Afull Green Moon. Increases Max HP by 50.",
    },
    [items.magus_seed] = {
      price = 10000,
      power = 2,
      value_1f = 0,
      description = "The seed of a Magus Tree, which blooms under a\x0Afull Silver Moon. Increases Max MP by 5.",
    },
    [items.pyri_box] = {
      price = 3400,
    },
    [items.pyrum_box] = {
      price = 5200,
    },
    [items.crystales_box] = {
      price = 3800,
    },
    [items.crystalen_box] = {
      price = 7000,
    },
    [items.wevles_box] = {
      price = 3800,
    },
    [items.wevlen_box] = {
      price = 7000,
    },
    [items.electri_box] = {
      price = 3400,
    },
    [items.electrum_box] = {
      price = 5200,
    },
    [items.sacri_box] = {
      price = 5800,
      power = 400,
      value_1f = 0,
    },
    [items.sacrum_box] = {
      price = 7200,
      power = 800,
    },
    [items.riselem_box] = {
      price = 9500,
    },
    [items.sylenis_box] = {
      price = 2600,
    },
    [items.panika_box] = {
      price = 3200,
    },
    [items.driln_box] = {
      price = 4600,
    },
    [items.slipara_box] = {
      price = 5200,
    },
    [items.eternum_box] = {
      price = 20000,
    },
    [items.sky_sardis] = {
      sell_percent = 80,
      price = 50,
      power = 400,
      value_1f = 0,
      description = "A common fish at the bottom of the food chain.\x0AEating one of these will recover 400 HP.   ",
    },
    [items.red_sardis] = {
      sell_percent = 80,
      price = 150,
      power = 900,
      value_1f = 0,
      description = "A type of fish that doesn't taste very good,\x0Abut it will restore a nice 900 HP.     ",
    },
    [items.flying_fish] = {
      effect = 48,
      sell_percent = 80,
      price = 100,
      power = 3,
      value_1f = 0,
      description = "Most commonly found near Mid Ocean. \x0ARestores 3 MP.          ",
    },
    [items.spiked_sunfish] = {
      effect = 48,
      sell_percent = 80,
      price = 250,
      power = 6,
      value_1f = 0,
      description = "Spiked Sunfish travel in schools, in order to\x0Aavoid predators. Restores 6 MP if eaten.   ",
    },
    [items.abirik_cham] = {
      value_1f = 0,
    },
    [items.ilchymix] = {
      effect = 49,
      power = 100,
      value_1f = 0,
      description = "Ilchymis' special mix of herbs, this amazing\x0Apotion will fully restore the party's MP.       ",
    },
    [items.kabal_skewer] = {
      usable = 4,
      sell_percent = 20,
      price = 500,
      power = 20,
      value_1f = 0,
      description = "A traditional Nasr dish featuring grilled Kabal\x0Ameat. Restores an ally's MP by 20.",
    },
    [items.moms_skewer] = {
      value_1f = 0,
    },
    [items.tropica] = {
      value_1f = 0,
    },
    [items.uralas_lunch] = {
      effect = 47,
      value_1f = 0,
    },
    [items.polly_special] = {
      effect = 47,
      value_1f = 0,
    },
    [items.drajik_fish] = {
      usable = 4,
      effect = 31,
      target = 2,
      power = 1500,
      description = "An ancient Fish. It will recover 1500 HP to\x0A the entire party. Lives near the Dark Rift.   ",
    },
    [items.kite_ray] = {
      effect = 59,
      sell_percent = 80,
      price = 450,
      power = 15,
      value_1f = 0,
      description = "From Valua. If eaten, it raises your  \x0AHP by 15 points.        ",
    },
    [items.stealth_ray] = {
      effect = 60,
      sell_percent = 80,
      price = 800,
      power = 1,
      value_1f = 0,
      description = "Large rays near Sailor's Island. \x0AIf eaten your MP will increase by 1.    ",
    },
    [items.spear_squid] = {
      effect = 59,
      sell_percent = 80,
      price = 400,
      power = 5,
      value_1f = 0,
      description = "These creatures are found in windy areas. \x0AThey raise HP by 5 if eaten. \x0A        ",
    },
    [items.drill_squid] = {
      effect = 60,
      sell_percent = 80,
      price = 594,
      power = 2,
      value_1f = 0,
      description = "Larger than a Spear Squid, can make a\x0Adecent meal that raises MP by 2.  ",
    },
    [items.grule] = {
      target = 2,
      sell_percent = 80,
      price = 600,
      power = 1000,
      value_1f = 0,
      description = "A fish found near the Dark Rift. Despite its \x0Aappearance, it restores 1,000 HP to the team.",
    },
    [items.rainbow_grule] = {
      effect = 54,
      sell_percent = 80,
      price = 800,
      power = 2,
      value_1f = 0,
      description = "A fish that uses a glowing tentacle as a lure\x0Ato catch fish. Eat it to raise Power by 2.      ",
    },
    [items.sky_jellyfish] = {
      usable = 0,
      effect = 255,
      target = 2,
      price = 500,
      power = 0,
      value_1f = 0,
      description = "Its body is a translucent white. Moderately\x0Avaluable, it sells for a nice ammount.   ",
    },
    [items.silverfish] = {
      effect = 55,
      sell_percent = 80,
      price = 800,
      power = 2,
      value_1f = 0,
      description = "A rare fish found at high altitude above the Mid\x0AOcean. Eating it raises Will by 2. ",
    },
    [items.romuhai_fish] = {
      effect = 48,
      sell_percent = 80,
      price = 500,
      power = 10,
      value_1f = 0,
      description = "Has fins that look like Wings. Eaten raw in   \x0Athe East... It restores 10 MP.     ",
    },
    [items.hamahai_fish] = {
      effect = 56,
      sell_percent = 80,
      price = 800,
      power = 2,
      value_1f = 0,
      description = "Found at high altitudes above the Yafutoma region. Tasty and raises Vigor by 2.            ",
    },
    [items.nerath_eel] = {
      usable = 0,
      effect = 255,
      target = 2,
      price = 800,
      power = 0,
      value_1f = 0,
      description = "An eel found in dark areas. It is  \x0Anot edible, but it sells well.    ",
    },
    [items.great_nerath_eel] = {
      effect = 58,
      sell_percent = 80,
      power = 2,
      value_1f = 0,
      description = "A Nerath Eel that lived for years. A delicacy.\x0ARaises Quick by 2 if eaten.          ",
    },
    [items.red_dragon] = {
      effect = 59,
      price = 1500,
      power = 30,
      value_1f = 0,
      description = "Very little is known about this fish.\x0AIt will raise HP by 30.         ",
    },
    [items.gold_dragon] = {
      effect = 57,
      sell_percent = 80,
      power = 1,
      value_1f = 0,
      description = "An extremely rare creature.\x0ARaises Agile by 1 if eaten.                            ",
    },
  },
}
