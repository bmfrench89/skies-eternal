-- Maeson 1.51, as a Lua patch mod. Written by tools/mods/disc_mod.py from the mod's own
-- files: only the values the mod changes, named by file and number.

return {
  accessories = {
    [items.gemstone_ring] = {
      who = 63,
      sort_by_kind = 4,
      bonuses = { { stat = stat.magic_defense, _pad_1 = 0, value = 25 }, { stat = stat.defense, _pad_1 = 0, value = 15 }, { stat = stat.none, _pad_1 = 0, value = 0 }, { stat = stat.none, _pad_1 = 0, value = 0 } },
    },
    [items.prophets_sand] = {
      who = 63,
      sort_by_kind = 5,
      price = 1200,
      bonuses = { { stat = stat.magic_defense, _pad_1 = 0, value = 65 }, { stat = stat.will, _pad_1 = 0, value = 10 }, { stat = stat.none, _pad_1 = 0, value = 0 }, { stat = stat.none, _pad_1 = 0, value = 0 } },
    },
    [items.meditation_ring] = {
      who = 63,
    },
    [items.moondust_ring] = {
      who = 63,
      sort_by_kind = 2,
      price = 2400,
      bonuses = { { stat = stat.will, _pad_1 = 0, value = 30 }, { stat = stat.magic_defense, _pad_1 = 0, value = 15 }, { stat = stat.defense, _pad_1 = 0, value = 15 }, { stat = stat.none, _pad_1 = 0, value = 0 } },
    },
    [items.lovers_ring] = {
      who = 63,
      sort_by_kind = 1,
    },
    [items.jade_swirl_ring] = {
      who = 63,
      sort_by_kind = 3,
      price = 3600,
      bonuses = { { stat = stat.magic_defense, _pad_1 = 0, value = 30 }, { stat = stat.will, _pad_1 = 0, value = 40 }, { stat = stat.none, _pad_1 = 0, value = 0 }, { stat = stat.none, _pad_1 = 0, value = 0 } },
    },
    [items.cupil_ring] = {
      sort_by_kind = 8,
      bonuses = { { stat = stat.death, _pad_1 = 0, value = -10 }, { stat = stat.silver, _pad_1 = 0, value = -2 }, { stat = stat.magic_defense, _pad_1 = 0, value = 30 }, { stat = stat.will, _pad_1 = 0, value = 50 } },
      description = "A ring that looks like Cupil. Boosts Spirit and\x0AResistance to Silver Attacks, and Death.       ",
    },
    [items.warriors_heart] = {
      who = 63,
      sort_by_kind = 6,
    },
    [items.throkryns_scale] = {
      who = 63,
      sort_by_kind = 9,
    },
    [items.thryllaks_scale] = {
      who = 63,
      sort_by_kind = 10,
      price = 2800,
      bonuses = { { stat = stat.attack, _pad_1 = 0, value = 30 }, { stat = stat.defense, _pad_1 = 0, value = 15 }, { stat = stat.none, _pad_1 = 0, value = 0 }, { stat = stat.none, _pad_1 = 0, value = 0 } },
      description = "A scale of a Thryllak, an animal stronger than\x0Aa Throkryn. Raises Attack and Defense.",
    },
    [items.maroccas_shell] = {
      who = 63,
      sort_by_kind = 12,
      bonuses = { { stat = stat.defense, _pad_1 = 0, value = 10 }, { stat = stat.none, _pad_1 = 0, value = 0 }, { stat = stat.none, _pad_1 = 0, value = 0 }, { stat = stat.none, _pad_1 = 0, value = 0 } },
    },
    [items.buroccas_shell] = {
      who = 63,
      sort_by_kind = 13,
      bonuses = { { stat = stat.defense, _pad_1 = 0, value = 40 }, { stat = stat.attack, _pad_1 = 0, value = 10 }, { stat = stat.none, _pad_1 = 0, value = 0 }, { stat = stat.none, _pad_1 = 0, value = 0 } },
      description = "The shell of a Burocca, harder than the\x0AMarocca's. Boosts Defense and Attack.",
    },
    [items.crylhounds_claw] = {
      who = 63,
      sort_by_kind = 15,
      bonuses = { { stat = stat.hit, _pad_1 = 0, value = 30 }, { stat = stat.attack, _pad_1 = 0, value = 5 }, { stat = stat.none, _pad_1 = 0, value = 0 }, { stat = stat.none, _pad_1 = 0, value = 0 } },
      description = "A weapon modification used by Valuan Soldiers.\x0AImproves Hit and Attack Power.  ",
    },
    [items.hunters_hand] = {
      who = 63,
      sort_by_kind = 16,
      bonuses = { { stat = stat.hit, _pad_1 = 0, value = 30 }, { stat = stat.power, _pad_1 = 0, value = 20 }, { stat = stat.none, _pad_1 = 0, value = 0 }, { stat = stat.none, _pad_1 = 0, value = 0 } },
      description = "A gauntlet worn by Ixa'takan men while hunting. \x0AImproves Hit and Attack Power. ",
    },
    [items.thiefs_aura] = {
      who = 63,
      sort_by_kind = 17,
      price = 550,
      bonuses = { { stat = stat.dodge, _pad_1 = 0, value = 13 }, { stat = stat.defense, _pad_1 = 0, value = 3 }, { stat = stat.none, _pad_1 = 0, value = 0 }, { stat = stat.none, _pad_1 = 0, value = 0 } },
      description = "A ring with a black stone that improves the\x0Awearer's Dodge and Defense. ",
    },
    [items.quetya_feather] = {
      who = 63,
      sort_by_kind = 18,
      price = 1250,
      bonuses = { { stat = stat.dodge, _pad_1 = 0, value = 25 }, { stat = stat.defense, _pad_1 = 0, value = 10 }, { stat = stat.none, _pad_1 = 0, value = 0 }, { stat = stat.none, _pad_1 = 0, value = 0 } },
      description = "A feather ornament imbued with the power of the\x0AQuetya. Improves Dodge and Defense. ",
    },
    [items.vigoros_chain] = {
      sort_by_kind = 11,
      bonuses = { { stat = stat.attack, _pad_1 = 0, value = 25 }, { stat = stat.hit, _pad_1 = 0, value = 30 }, { stat = stat.none, _pad_1 = 0, value = 0 }, { stat = stat.none, _pad_1 = 0, value = 0 } },
      description = "Vigoro's idea of a fashion statement. Improves\x0AHit and Attack Power. ",
    },
    [items.sailors_buckler] = {
      who = 63,
      sort_by_kind = 20,
      bonuses = { { stat = stat.defense, _pad_1 = 0, value = 15 }, { stat = stat.dodge, _pad_1 = 0, value = 15 }, { stat = stat.magic_defense, _pad_1 = 0, value = 15 }, { stat = stat.none, _pad_1 = 0, value = 0 } },
      description = "A light, but small shield worn by sailors.\x0AImproves Dodge and Defense. ",
    },
    [items.warriors_rune] = {
      who = 63,
      sort_by_kind = 21,
      bonuses = { { stat = stat.attack, _pad_1 = 0, value = 15 }, { stat = stat.defense, _pad_1 = 0, value = 10 }, { stat = stat.hit, _pad_1 = 0, value = 20 }, { stat = stat.dodge, _pad_1 = 0, value = 10 } },
      description = "A ring with mystic engravings. Increases Attack\x0APower, Defense, Hit and Dodge.  ",
    },
    [items.ancient_bracer] = {
      who = 63,
      sort_by_kind = 22,
      bonuses = { { stat = stat.attack, _pad_1 = 0, value = 25 }, { stat = stat.defense, _pad_1 = 0, value = 20 }, { stat = stat.hit, _pad_1 = 0, value = 30 }, { stat = stat.dodge, _pad_1 = 0, value = 15 } },
      description = "A bracer used by ancient gladiators. Improves\x0AAttack Power, Defense, Hit and Dodge.  ",
    },
    [items.counter_bracer] = {
      who = 63,
      sort_by_kind = 23,
      description = "Improves the chances of counterattacking foes.\x0AAlso raises Attack Power and Hit.          ",
    },
    [items.defensive_aura] = {
      sort_by_kind = 14,
      description = "Renders the wearer invulnerable to Normal\x0AAttacks, and improves Defense as well.",
    },
    [items.ivy_band] = {
      sort_by_kind = 24,
      bonuses = { { stat = stat.poison, _pad_1 = 0, value = -10 }, { stat = stat.green, _pad_1 = 0, value = -2 }, { stat = stat.defense, _pad_1 = 0, value = 20 }, { stat = stat.magic_defense, _pad_1 = 0, value = 20 } },
      description = "Boosts Defense & Magic Defense, protects from\x0APoison and lowers Green type damage.   ",
    },
    [items.silvite_ring] = {
      sort_by_kind = 29,
      bonuses = { { stat = stat.death, _pad_1 = 0, value = -10 }, { stat = stat.silver, _pad_1 = 0, value = -2 }, { stat = stat.defense, _pad_1 = 0, value = 20 }, { stat = stat.magic_defense, _pad_1 = 0, value = 20 } },
      description = "Boosts Defense & Magic Defense, protects from\x0ADeath and lowers Silver type damage.   ",
    },
    [items.gem_of_fluidity] = {
      sort_by_kind = 31,
      bonuses = { { stat = stat.stone, _pad_1 = 0, value = -10 }, { stat = stat.defense, _pad_1 = 0, value = 25 }, { stat = stat.magic_defense, _pad_1 = 0, value = 25 }, { stat = stat.none, _pad_1 = 0, value = 0 } },
      description = "Boosts Defense, Magic Defense and protects\x0Aagainst Stone.",
    },
    [items.wind_gem_ring] = {
      sort_by_kind = 27,
      bonuses = { { stat = stat.sleep, _pad_1 = 0, value = -10 }, { stat = stat.blue, _pad_1 = 0, value = -2 }, { stat = stat.defense, _pad_1 = 0, value = 20 }, { stat = stat.magic_defense, _pad_1 = 0, value = 20 } },
      description = "Boosts Defense & Magic Defense, protects from\x0ASleep and lowers Blue type damage.   ",
    },
    [items.eye_of_truth] = {
      bonuses = { { stat = stat.confusion, _pad_1 = 0, value = -10 }, { stat = stat.red, _pad_1 = 0, value = -2 }, { stat = stat.defense, _pad_1 = 0, value = 20 }, { stat = stat.magic_defense, _pad_1 = 0, value = 20 } },
      description = "Boosts Defense & Magic Defense, protects from\x0AConfusion and lowers Red type damage.     ",
    },
    [items.revered_voice] = {
      bonuses = { { stat = stat.silence, _pad_1 = 0, value = -10 }, { stat = stat.purple, _pad_1 = 0, value = -2 }, { stat = stat.defense, _pad_1 = 0, value = 20 }, { stat = stat.magic_defense, _pad_1 = 0, value = 20 } },
      description = "Boosts Defense & Magic Defense, protects from\x0ASilence and lowers Purple type damage.   ",
    },
    [items.everlasting_gem] = {
      sort_by_kind = 30,
      bonuses = { { stat = stat.status_6, _pad_1 = 0, value = -10 }, { stat = stat.defense, _pad_1 = 0, value = 25 }, { stat = stat.magic_defense, _pad_1 = 0, value = 25 }, { stat = stat.none, _pad_1 = 0, value = 0 } },
      description = "Boosts Defense, Magic Defense and protects\x0Aagainst Fatigue. ",
    },
    [items.behemoths_ring] = {
      sort_by_kind = 28,
      bonuses = { { stat = stat.weak, _pad_1 = 0, value = -10 }, { stat = stat.yellow, _pad_1 = 0, value = -2 }, { stat = stat.defense, _pad_1 = 0, value = 20 }, { stat = stat.magic_defense, _pad_1 = 0, value = 20 } },
      description = "Boosts Defense & Magic Defense, protects from\x0AWeak and lowers Yellow type damage.   ",
    },
    [items.constitution_gem] = {
      sort_by_kind = 33,
    },
    [items.nomadic_veil] = {
      sort_by_kind = 36,
      bonuses = { { stat = stat.defense, _pad_1 = 0, value = 12 }, { stat = stat.magic_defense, _pad_1 = 0, value = 12 }, { stat = stat.none, _pad_1 = 0, value = 0 }, { stat = stat.none, _pad_1 = 0, value = 0 } },
    },
    [items.radiant_fur] = {
      sort_by_kind = 37,
      price = 4000,
      bonuses = { { stat = stat.defense, _pad_1 = 0, value = 30 }, { stat = stat.magic_defense, _pad_1 = 0, value = 30 }, { stat = stat.counter, _pad_1 = 0, value = 15 }, { stat = stat.none, _pad_1 = 0, value = 0 } },
    },
    [items.sand_storm_ring] = {
      sort_by_kind = 38,
      bonuses = { { stat = stat.attack, _pad_1 = 0, value = 10 }, { stat = stat.will, _pad_1 = 0, value = 10 }, { stat = stat.none, _pad_1 = 0, value = 0 }, { stat = stat.none, _pad_1 = 0, value = 0 } },
    },
    [items.skull_cap] = {
      sort_by_kind = 39,
      bonuses = { { stat = stat.attack, _pad_1 = 0, value = 25 }, { stat = stat.will, _pad_1 = 0, value = 25 }, { stat = stat.none, _pad_1 = 0, value = 0 }, { stat = stat.none, _pad_1 = 0, value = 0 } },
    },
    [items.mages_bane] = {
      sort_by_kind = 34,
      bonuses = { { stat = stat.defense, _pad_1 = 0, value = 5 }, { stat = stat.magic_defense, _pad_1 = 0, value = 5 }, { stat = stat.attack, _pad_1 = 0, value = 5 }, { stat = stat.will, _pad_1 = 0, value = 5 } },
    },
    [items.blue_rogue_patch] = {
      sort_by_kind = 35,
      price = 7600,
      bonuses = { { stat = stat.defense, _pad_1 = 0, value = 20 }, { stat = stat.magic_defense, _pad_1 = 0, value = 20 }, { stat = stat.attack, _pad_1 = 0, value = 20 }, { stat = stat.will, _pad_1 = 0, value = 20 } },
      description = "Can be worn to show determination. Improves\x0AAttack, Defense, Will and Magic Defense. ",
    },
    [items.assassin_ring] = {
      sort_by_kind = 40,
      description = "A ring crafted in Nasr. Improves chances for\x0Aa First Strike, and Hit. ",
    },
    [items.stealth_ring] = {
      sort_by_kind = 43,
      bonuses = { { stat = stat.party_51, _pad_1 = 0, value = 100 }, { stat = stat.quick, _pad_1 = 0, value = 15 }, { stat = stat.dodge, _pad_1 = 0, value = 10 }, { stat = stat.none, _pad_1 = 0, value = 0 } },
      description = "A ring that improves Agile and Dodge. It \x0Aalso helps running away from battles a lot.   ",
    },
    [items.dhabu_hide] = {
      sort_by_kind = 45,
      price = 3500,
      bonuses = { { stat = stat.quick, _pad_1 = 0, value = 50 }, { stat = stat.attack, _pad_1 = 0, value = 10 }, { stat = stat.will, _pad_1 = 0, value = 10 }, { stat = stat.none, _pad_1 = 0, value = 0 } },
    },
    [items.ominous_mask] = {
      who = 63,
      sort_by_kind = 46,
      bonuses = { { stat = stat.flag_44, _pad_1 = 0, value = 1 }, { stat = stat.attack, _pad_1 = 0, value = 60 }, { stat = stat.defense, _pad_1 = 0, value = 60 }, { stat = stat.none, _pad_1 = 0, value = 0 } },
    },
    [items.flash_ribbon] = {
      who = 63,
      sort_by_kind = 52,
      bonuses = { { stat = stat.quick, _pad_1 = 0, value = 5 }, { stat = stat.dodge, _pad_1 = 0, value = 3 }, { stat = stat.none, _pad_1 = 0, value = 0 }, { stat = stat.none, _pad_1 = 0, value = 0 } },
      description = "A Ribbon that improves Aika's Dodge and\x0AQuick.",
    },
    [items.the_unseen_hand] = {
      who = 63,
      sort_by_kind = 19,
      bonuses = { { stat = stat.quick, _pad_1 = 0, value = 30 }, { stat = stat.dodge, _pad_1 = 0, value = 10 }, { stat = stat.none, _pad_1 = 0, value = 0 }, { stat = stat.none, _pad_1 = 0, value = 0 } },
    },
    [items.crescent_amulet] = {
      who = 63,
      sort_by_kind = 44,
      bonuses = { { stat = stat.quick, _pad_1 = 0, value = 20 }, { stat = stat.defense, _pad_1 = 0, value = 30 }, { stat = stat.magic_defense, _pad_1 = 0, value = 30 }, { stat = stat.none, _pad_1 = 0, value = 0 } },
    },
    [items.skyseer_goggles] = {
      who = 32,
      sort_by_kind = 51,
      bonuses = { { stat = stat.hit, _pad_1 = 0, value = 5 }, { stat = stat.party_54, _pad_1 = 0, value = 40 }, { stat = stat.none, _pad_1 = 0, value = 0 }, { stat = stat.none, _pad_1 = 0, value = 0 } },
      description = "Vyse's eyepatch helps avoid random encounters\x0Awhile wearing it.      ",
    },
    [items.nocturnal_sight] = {
      who = 63,
      sort_by_kind = 41,
      bonuses = { { stat = stat.hit, _pad_1 = 0, value = 60 }, { stat = stat.attack, _pad_1 = 0, value = 10 }, { stat = stat.will, _pad_1 = 0, value = 10 }, { stat = stat.none, _pad_1 = 0, value = 0 } },
      description = "This enchantment highly raises Hit, and boosts\x0AWill and attack. ",
    },
    [items.critical_vision] = {
      who = 63,
      sort_by_kind = 42,
      bonuses = { { stat = stat.hit, _pad_1 = 0, value = 50 }, { stat = stat.attack, _pad_1 = 0, value = 20 }, { stat = stat.will, _pad_1 = 0, value = 20 }, { stat = stat.none, _pad_1 = 0, value = 0 } },
      description = "An improved Night Vision. Raises Hit, Attack  \x0Aand Will of the wearer.",
    },
    [items.gem_of_purity] = {
      who = 7,
      sort_by_kind = 48,
      bonuses = { { stat = stat.every_status, _pad_1 = 0, value = -3 }, { stat = stat.defense, _pad_1 = 0, value = 10 }, { stat = stat.none, _pad_1 = 0, value = 0 }, { stat = stat.none, _pad_1 = 0, value = 0 } },
    },
    [items.shard_of_purity] = {
      who = 7,
      sort_by_kind = 50,
      bonuses = { { stat = stat.every_status, _pad_1 = 0, value = -9 }, { stat = stat.defense, _pad_1 = 0, value = 40 }, { stat = stat.none, _pad_1 = 0, value = 0 }, { stat = stat.none, _pad_1 = 0, value = 0 } },
    },
    [items.fortune_ring] = {
      who = 63,
      sort_by_kind = 7,
      bonuses = { { stat = stat.dodge, _pad_1 = 0, value = 100 }, { stat = stat.defense, _pad_1 = 0, value = 10 }, { stat = stat.none, _pad_1 = 0, value = 0 }, { stat = stat.none, _pad_1 = 0, value = 0 } },
    },
    [items.black_map] = {
      sort_by_kind = 61,
      bonuses = { { stat = stat.party_54, _pad_1 = 0, value = 100 }, { stat = stat.party_50, _pad_1 = 0, value = 25 }, { stat = stat.power, _pad_1 = 0, value = 0 }, { stat = stat.party_53, _pad_1 = 0, value = 0 } },
    },
    [items.white_map] = {
      sort_by_kind = 62,
      bonuses = { { stat = stat.party_54, _pad_1 = 0, value = 2 }, { stat = stat.party_50, _pad_1 = 0, value = 0 }, { stat = stat.power, _pad_1 = 0, value = 0 }, { stat = stat.party_51, _pad_1 = 0, value = 100 } },
    },
    [items.captains_hat] = {
      who = 56,
      sort_by_kind = 47,
      bonuses = { { stat = stat.power, _pad_1 = 0, value = 30 }, { stat = stat.will, _pad_1 = 0, value = 30 }, { stat = stat.quick, _pad_1 = 0, value = 20 }, { stat = stat.none, _pad_1 = 0, value = 0 } },
      description = "A gift from a Nasrian Air Pirate. Raises Power,\x0AWill and Agile. Great for Ship Batles!  ",
    },
    [items.mesh_tights] = {
      who = 56,
      sort_by_kind = 60,
    },
    [items.black_eyepatch] = {
      who = 63,
      sort_by_kind = 53,
      bonuses = { { stat = stat.attack, _pad_1 = 0, value = 8 }, { stat = stat.counter, _pad_1 = 0, value = 15 }, { stat = stat.none, _pad_1 = 0, value = 0 }, { stat = stat.none, _pad_1 = 0, value = 0 } },
    },
    [items.silver_veil] = {
      who = 63,
      sort_by_kind = 54,
    },
    [items.imperial_crest] = {
      sort_by_kind = 56,
      bonuses = { { stat = stat.defense, _pad_1 = 0, value = 25 }, { stat = stat.magic_defense, _pad_1 = 0, value = 25 }, { stat = stat.will, _pad_1 = 0, value = 10 }, { stat = stat.none, _pad_1 = 0, value = 0 } },
    },
    [items.gilders_amulet] = {
      who = 63,
      sort_by_kind = 55,
      bonuses = { { stat = stat.defense, _pad_1 = 0, value = 15 }, { stat = stat.magic_defense, _pad_1 = 0, value = 15 }, { stat = stat.attack, _pad_1 = 0, value = 10 }, { stat = stat.will, _pad_1 = 0, value = 10 } },
      description = "Worn around Gilder's neck. Improves Defense,\x0AMagic Defense, Attack Power and Will. ",
    },
    [items.valuan_medallion] = {
      sort_by_kind = 57,
      description = "Enchanted medallion worn by officers in the\x0AArmada. Negates Death attacks.",
    },
    [items.immunity_ring] = {
      who = 7,
      sort_by_kind = 49,
      bonuses = { { stat = stat.every_status, _pad_1 = 0, value = -6 }, { stat = stat.defense, _pad_1 = 0, value = 20 }, { stat = stat.none, _pad_1 = 0, value = 0 }, { stat = stat.none, _pad_1 = 0, value = 0 } },
    },
    [items.thermo_ring] = {
      price = 4050,
      bonuses = { { stat = stat.red, _pad_1 = 0, value = -5 }, { stat = stat.purple, _pad_1 = 0, value = -5 }, { stat = stat.quick, _pad_1 = 0, value = 10 }, { stat = stat.will, _pad_1 = 0, value = 10 } },
      description = "A ring that increases resistance to Red and \x0APurple damage. ",
    },
    [items.slayer_ring] = {
      price = 3500,
      bonuses = { { stat = stat.will, _pad_1 = 0, value = 10 }, { stat = stat.defense, _pad_1 = 0, value = 10 }, { stat = stat.hit, _pad_1 = 0, value = 15 }, { stat = stat.quick, _pad_1 = 0, value = 10 } },
      description = "Raises Defense, Hit, Will and Quick.  \x0AIts background is unknown.",
    },
    [items.chance_ring] = {
      bonuses = { { stat = stat.every_status, _pad_1 = 0, value = 90 }, { stat = stat.defense, _pad_1 = 0, value = 60 }, { stat = stat.magic_defense, _pad_1 = 0, value = 60 }, { stat = stat.none, _pad_1 = 0, value = 0 } },
    },
  },
}
