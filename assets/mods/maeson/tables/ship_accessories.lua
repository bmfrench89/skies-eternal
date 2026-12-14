-- Maeson 1.51, as a Lua patch mod. Written by tools/mods/disc_mod.py from the mod's own
-- files: only the values the mod changes, named by file and number.

return {
  ship_accessories = {
    [items.rogue_figure] = {
      bonuses = { { stat = 2, _pad_1 = 0, value = 4 }, { stat = 3, _pad_1 = 0, value = 20 }, { stat = 6, _pad_1 = 0, value = 0 }, { stat = 4, _pad_1 = 0, value = 4 } },
    },
    [items.pryn_figure] = {
      bonuses = { { stat = 2, _pad_1 = 0, value = 7 }, { stat = 3, _pad_1 = 0, value = 30 }, { stat = 6, _pad_1 = 0, value = 3 }, { stat = 4, _pad_1 = 0, value = 7 } },
    },
    [items.pyrynn_figure] = {
      bonuses = { { stat = 2, _pad_1 = 0, value = 10 }, { stat = 3, _pad_1 = 0, value = 45 }, { stat = 6, _pad_1 = 0, value = 3 }, { stat = 4, _pad_1 = 0, value = 10 } },
    },
    [items.arcwhale_figure] = {
      bonuses = { { stat = 2, _pad_1 = 0, value = 25 }, { stat = 3, _pad_1 = 0, value = 60 }, { stat = 6, _pad_1 = 0, value = 8 }, { stat = 4, _pad_1 = 0, value = 25 } },
    },
    [items.quetya_figure] = {
      bonuses = { { stat = 2, _pad_1 = 0, value = 35 }, { stat = 3, _pad_1 = 0, value = 100 }, { stat = 6, _pad_1 = 0, value = 5 }, { stat = 4, _pad_1 = 0, value = 45 } },
      price = 8000,
    },
    [items.giant_figure] = {
      bonuses = { { stat = 2, _pad_1 = 0, value = 17 }, { stat = 3, _pad_1 = 0, value = 80 }, { stat = 6, _pad_1 = 0, value = 5 }, { stat = 4, _pad_1 = 0, value = 17 } },
    },
    [items.bluheim_figure] = {
      bonuses = { { stat = 2, _pad_1 = 0, value = 20 }, { stat = 3, _pad_1 = 0, value = 120 }, { stat = 6, _pad_1 = 0, value = 5 }, { stat = 4, _pad_1 = 0, value = 20 } },
    },
    [items.goddess_figure] = {
      bonuses = { { stat = 2, _pad_1 = 0, value = 25 }, { stat = 3, _pad_1 = 0, value = 150 }, { stat = 6, _pad_1 = 0, value = 5 }, { stat = 4, _pad_1 = 0, value = 25 } },
      price = 9000,
    },
    [items.vyse_figure] = {
      bonuses = { { stat = 2, _pad_1 = 0, value = 35 }, { stat = 3, _pad_1 = 0, value = 170 }, { stat = 6, _pad_1 = 0, value = 5 }, { stat = 4, _pad_1 = 0, value = 35 } },
    },
    [items.spherical_figure] = {
      bonuses = { { stat = 2, _pad_1 = 0, value = 20 }, { stat = 3, _pad_1 = 0, value = 200 }, { stat = 6, _pad_1 = 0, value = 5 }, { stat = 4, _pad_1 = 0, value = 20 } },
    },
    [items.engine_cover] = {
      bonuses = { { stat = 2, _pad_1 = 0, value = 2 }, { stat = 3, _pad_1 = 0, value = 2 }, { stat = 6, _pad_1 = 0, value = 0 }, { stat = 4, _pad_1 = 0, value = 10 } },
    },
    [items.turbo_kit] = {
      bonuses = { { stat = 2, _pad_1 = 0, value = 2 }, { stat = 3, _pad_1 = 0, value = 2 }, { stat = 6, _pad_1 = 0, value = 2 }, { stat = 4, _pad_1 = 0, value = 20 } },
    },
    [items.bore_up_kit] = {
      bonuses = { { stat = 2, _pad_1 = 0, value = 4 }, { stat = 3, _pad_1 = 0, value = 4 }, { stat = 6, _pad_1 = 0, value = 2 }, { stat = 4, _pad_1 = 0, value = 30 } },
    },
    [items.twin_propellers] = {
      bonuses = { { stat = 2, _pad_1 = 0, value = 6 }, { stat = 3, _pad_1 = 0, value = 4 }, { stat = 6, _pad_1 = 0, value = 4 }, { stat = 4, _pad_1 = 0, value = 40 } },
    },
    [items.air_intake] = {
      bonuses = { { stat = 2, _pad_1 = 0, value = 10 }, { stat = 3, _pad_1 = 0, value = 8 }, { stat = 6, _pad_1 = 0, value = 6 }, { stat = 4, _pad_1 = 0, value = 80 } },
    },
    [items.twin_turbo] = {
      bonuses = { { stat = 2, _pad_1 = 0, value = 12 }, { stat = 3, _pad_1 = 0, value = 10 }, { stat = 6, _pad_1 = 0, value = 8 }, { stat = 4, _pad_1 = 0, value = 100 } },
    },
    [items.timing_valve] = {
      bonuses = { { stat = 2, _pad_1 = 0, value = 25 }, { stat = 3, _pad_1 = 0, value = 25 }, { stat = 6, _pad_1 = 0, value = 10 }, { stat = 4, _pad_1 = 0, value = 10 } },
    },
    [items.triple_turbo] = {
      bonuses = { { stat = 2, _pad_1 = 0, value = 10 }, { stat = 3, _pad_1 = 0, value = 15 }, { stat = 6, _pad_1 = 0, value = 15 }, { stat = 4, _pad_1 = 0, value = 130 } },
    },
    [items.high_torque_kit] = {
      bonuses = { { stat = 2, _pad_1 = 0, value = 30 }, { stat = 3, _pad_1 = 0, value = 30 }, { stat = 6, _pad_1 = 0, value = 15 }, { stat = 4, _pad_1 = 0, value = 140 } },
    },
    [items.double_shaft] = {
      bonuses = { { stat = 2, _pad_1 = 0, value = 20 }, { stat = 3, _pad_1 = 0, value = 20 }, { stat = 6, _pad_1 = 0, value = 15 }, { stat = 4, _pad_1 = 0, value = 160 } },
    },
    [items.armored_deck] = {
      bonuses = { { stat = 2, _pad_1 = 0, value = 10 }, { stat = 3, _pad_1 = 0, value = 3 }, { stat = 6, _pad_1 = 0, value = 0 }, { stat = 4, _pad_1 = 0, value = 0 } },
    },
    [items.steel_deck] = {
      bonuses = { { stat = 2, _pad_1 = 0, value = 20 }, { stat = 3, _pad_1 = 0, value = 6 }, { stat = 6, _pad_1 = 0, value = 0 }, { stat = 4, _pad_1 = 0, value = 2 } },
    },
    [items.slanted_deck] = {
      bonuses = { { stat = 2, _pad_1 = 0, value = 30 }, { stat = 3, _pad_1 = 0, value = 9 }, { stat = 6, _pad_1 = 0, value = 0 }, { stat = 4, _pad_1 = 0, value = 4 } },
      price = 3000,
    },
    [items.compound_deck] = {
      bonuses = { { stat = 2, _pad_1 = 0, value = 40 }, { stat = 3, _pad_1 = 0, value = 9 }, { stat = 6, _pad_1 = 0, value = 0 }, { stat = 4, _pad_1 = 0, value = 4 } },
    },
    [items.heavy_armor_deck] = {
      bonuses = { { stat = 2, _pad_1 = 0, value = 55 }, { stat = 3, _pad_1 = 0, value = 12 }, { stat = 6, _pad_1 = 0, value = 0 }, { stat = 4, _pad_1 = 0, value = 6 } },
    },
    [items.alloy_deck] = {
      bonuses = { { stat = 2, _pad_1 = 0, value = 80 }, { stat = 3, _pad_1 = 0, value = 50 }, { stat = 6, _pad_1 = 0, value = 10 }, { stat = 4, _pad_1 = 0, value = 50 } },
      price = 8000,
    },
    [items.dragon_deck] = {
      bonuses = { { stat = 2, _pad_1 = 0, value = 150 }, { stat = 3, _pad_1 = 0, value = 25 }, { stat = 6, _pad_1 = 0, value = 5 }, { stat = 4, _pad_1 = 0, value = 10 } },
      price = 11000,
    },
    [items.ancient_deck] = {
      bonuses = { { stat = 2, _pad_1 = 0, value = 150 }, { stat = 3, _pad_1 = 0, value = 15 }, { stat = 6, _pad_1 = 0, value = 10 }, { stat = 4, _pad_1 = 0, value = 15 } },
      price = 11000,
    },
    [items.silver_deck] = {
      bonuses = { { stat = 2, _pad_1 = 0, value = 150 }, { stat = 3, _pad_1 = 0, value = 10 }, { stat = 6, _pad_1 = 0, value = 5 }, { stat = 4, _pad_1 = 0, value = 25 } },
    },
    [items.sparkling_deck] = {
      bonuses = { { stat = 2, _pad_1 = 0, value = 300 }, { stat = 3, _pad_1 = 0, value = 0 }, { stat = 6, _pad_1 = 0, value = 0 }, { stat = 4, _pad_1 = 0, value = 0 } },
    },
    [items.intercom] = {
      name = "Blazing Hull",
      bonuses = { { stat = 2, _pad_1 = 0, value = 100 }, { stat = 3, _pad_1 = 0, value = 70 }, { stat = 6, _pad_1 = 0, value = 5 }, { stat = 4, _pad_1 = 0, value = 80 } },
      price = 5000,
      description = "Decorated with firey details. Sports high \x0ADefense compared to other hulls.       ",
    },
    [items.enhanced_kitchen] = {
      name = "Exquisite Cover",
      bonuses = { { stat = 2, _pad_1 = 0, value = 20 }, { stat = 3, _pad_1 = 0, value = 10 }, { stat = 6, _pad_1 = 0, value = 5 }, { stat = 4, _pad_1 = 0, value = 20 } },
      price = 3000,
      description = "Made to avoid sand... But, did they really had\x0Ato use such expensive silk? ",
    },
    [items.floor_heater] = {
      name = "Chained Shields",
      bonuses = { { stat = 2, _pad_1 = 0, value = 15 }, { stat = 3, _pad_1 = 0, value = 15 }, { stat = 6, _pad_1 = 0, value = 0 }, { stat = 4, _pad_1 = 0, value = 20 } },
      price = 2500,
      description = "Small plates connected with chains for\x0Areducing slightly the damage taken.  ",
    },
    [items.air_purifier] = {
      name = "Odd Machinery",
      bonuses = { { stat = 2, _pad_1 = 0, value = 80 }, { stat = 3, _pad_1 = 0, value = 80 }, { stat = 6, _pad_1 = 0, value = 5 }, { stat = 4, _pad_1 = 0, value = 80 } },
      price = 5000,
      description = "Almost incomprohensible in design. Somehow, it \x0Ahelps balancing a ship's abilities.  ",
    },
    [items.yafutoman_alcove] = {
      name = "Yafutoman Hull",
      bonuses = { { stat = 2, _pad_1 = 0, value = 25 }, { stat = 3, _pad_1 = 0, value = 100 }, { stat = 6, _pad_1 = 0, value = 5 }, { stat = 4, _pad_1 = 0, value = 60 } },
      price = 6000,
      description = "Heavily decorated with Yafutoma art. It helps   \x0Aresist magical hits.",
    },
    [items.soundproofing] = {
      name = "Velvet Hides",
      bonuses = { { stat = 2, _pad_1 = 0, value = 70 }, { stat = 3, _pad_1 = 0, value = 70 }, { stat = 6, _pad_1 = 0, value = 20 }, { stat = 4, _pad_1 = 0, value = 70 } },
      price = 5000,
      description = "Hide from an unknown creature found in   \x0Athe Raja's mouth. It's rather tough and large.",
    },
    [items.expensive_wheel] = {
      bonuses = { { stat = 2, _pad_1 = 0, value = 70 }, { stat = 3, _pad_1 = 0, value = 80 }, { stat = 6, _pad_1 = 0, value = 5 }, { stat = 4, _pad_1 = 0, value = 100 } },
      price = 5000,
      description = "A custom-made wheel, ergonomically designed in\x0AValua. Raises movility and it's stylish.",
    },
    [items.chandelier] = {
      name = "Moon Hull",
      bonuses = { { stat = 2, _pad_1 = 0, value = 100 }, { stat = 3, _pad_1 = 0, value = 20 }, { stat = 6, _pad_1 = 0, value = 0 }, { stat = 4, _pad_1 = 0, value = 20 } },
      price = 8000,
      description = "Luxurious hull made of moonstones. It provides\x0Agood physical protection first and foremost.",
    },
    [items.wooden_doll] = {
      name = "Ancient Sail",
      bonuses = { { stat = 2, _pad_1 = 0, value = 50 }, { stat = 3, _pad_1 = 0, value = 50 }, { stat = 6, _pad_1 = 0, value = 10 }, { stat = 4, _pad_1 = 0, value = 120 } },
      price = 5000,
      description = "Enchanted sail. Old, yet in great shape.  \x0ADespite its size, feels extremely light.  ",
    },
    [items.indoor_plant] = {
      name = "Moon Mirrors",
      bonuses = { { stat = 2, _pad_1 = 0, value = 70 }, { stat = 3, _pad_1 = 0, value = 100 }, { stat = 6, _pad_1 = 0, value = 5 }, { stat = 4, _pad_1 = 0, value = 80 } },
      price = 5000,
      description = "Beautiful reflective plates that hang on both  \x0Asides of a ship, granting some extra toughness.",
    },
  },
}
