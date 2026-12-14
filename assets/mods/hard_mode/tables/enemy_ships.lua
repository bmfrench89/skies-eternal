-- Skies of Arcadia Legends: Hard Mode 1.0, as a Lua patch mod. Written by tools/mods/disc_mod.py from the mod's own
-- files: only the values the mod changes, named by file and number.

return {
  enemy_ships = {
    [enemy_ships.valuan_warship] = {
      stats = { [1] = 60, [3] = 40 },
      weapons = { { kind = 0, attack = 175, value_4 = 0, hit = 85, value_8 = 6 }, { kind = 1, attack = 120, value_4 = 1, hit = 80, value_8 = 6 } },
    },
    [enemy_ships.valuan_spellship] = {
      stats = { [1] = 85, [3] = 50 },
      weapons = { { kind = 0, attack = 175, value_4 = 0, hit = 80, value_8 = 6 }, { kind = 1, attack = 120, value_4 = 1, hit = 85, value_8 = 6 } },
    },
    [enemy_ships.valuan_cruiser] = {
      stats = { [1] = 60, [2] = 55, [3] = 35 },
      weapons = { { kind = 0, attack = 160, value_4 = 0, hit = 80, value_8 = 6 }, { kind = 1, attack = 90, value_4 = 2, hit = 90, value_8 = 6 } },
    },
    [enemy_ships.valuan_gunboat] = {
      weapons = { { kind = 0, attack = 180, value_4 = 0, hit = 70, value_8 = 6 }, { kind = 1, attack = 140, value_4 = 2, hit = 85, value_8 = 6 }, { kind = 2, attack = 220, value_4 = 2, hit = 40, value_8 = 6 } },
    },
    [enemy_ships.valuan_mage_ship] = {
      hp = 30000,
      stats = { [1] = 450, [2] = 110, [3] = 275, [4] = 193 },
      weapons = { { kind = 0, attack = 420, value_4 = 0, hit = 70, value_8 = 6 }, { kind = 1, attack = 360, value_4 = 2, hit = 85, value_8 = 6 }, { kind = 2, attack = 480, value_4 = 2, hit = 40, value_8 = 6 } },
    },
    [enemy_ships.valuan_destroyer] = {
      hp = 57000,
      stats = { [1] = 480, [2] = 220, [3] = 275, [4] = 201 },
      weapons = { { kind = 0, attack = 500, value_4 = 0, hit = 80, value_8 = 6 }, { kind = 1, attack = 600, value_4 = 3, hit = 90, value_8 = 6 }, { kind = 2, attack = 800, value_4 = 3, hit = 50, value_8 = 6 } },
    },
    [enemy_ships.valuan_spectre] = {
      hp = 57000,
      stats = { [1] = 800, [2] = 165, [3] = 407, [4] = 201 },
      weapons = { { kind = 0, attack = 500, value_4 = 0, hit = 80, value_8 = 6 }, { kind = 1, attack = 300, value_4 = 3, hit = 90, value_8 = 6 }, { kind = 2, attack = 700, value_4 = 3, hit = 50, value_8 = 6 } },
      drops = { { rate = 0, item = items.triple_turbo }, { rate = 6, item = items.floor_heater } },
    },
    [enemy_ships.galcians_elite] = {
      hp = 150000,
      stats = { [1] = 625, [2] = 766, [3] = 777 },
      weapons = { { kind = 0, attack = 990, value_4 = 0, hit = 105, value_8 = 6 }, { kind = 1, attack = 750, value_4 = 3, hit = 105, value_8 = 6 }, { kind = 2, attack = 1200, value_4 = 3, hit = 95, value_8 = 6 } },
      drops = { { rate = 0, item = items.captains_stripe }, { rate = 6, item = items.moon_torpedo }, { rate = 0, item = items.double_shaft } },
    },
    [enemy_ships.gregorio_cruiser] = {
      hp = 43750,
      stats = { [1] = 200, [2] = 375, [3] = 338, [4] = 111 },
      weapons = { { kind = 0, attack = 500, value_4 = 0, hit = 90, value_8 = 6 }, { kind = 1, attack = 400, value_4 = 2, hit = 80, value_8 = 6 }, { kind = 2, attack = 500, value_4 = 2, hit = 60, value_8 = 6 } },
      drops = { { rate = 0, item = items.deluxe_kit } },
    },
    [enemy_ships.gregorio_gunboat] = {
      hp = 52500,
      stats = { [1] = 240, [2] = 405, [3] = 375, [4] = 119, [5] = 10 },
      weapons = { { kind = 0, attack = 608, value_4 = 0, hit = 90, value_8 = 6 }, { kind = 1, attack = 495, value_4 = 3, hit = 85, value_8 = 6 }, { kind = 2, attack = 563, value_4 = 3, hit = 70, value_8 = 6 } },
    },
    [enemy_ships.lynx] = {
      weapons = { { kind = 0, attack = 190, value_4 = 0, hit = 90, value_8 = 6 }, { kind = 1, attack = 160, value_4 = 2, hit = 88, value_8 = 6 }, { kind = 2, attack = 130, value_4 = 2, hit = 60, value_8 = 6 } },
    },
    [enemy_ships.chameleon_12] = {
      hp = 40000,
      stats = { [1] = 230 },
      weapons = { { kind = 0, attack = 275, value_4 = 0, hit = 90, value_8 = 6 }, { kind = 1, attack = 230, value_4 = 1, hit = 70, value_8 = 6 }, { kind = 2, attack = 270, value_4 = 2, hit = 70, value_8 = 6 }, { kind = 3, attack = 550, value_4 = 0, hit = -1, value_8 = 6 } },
    },
    [enemy_ships.chameleon_13] = {
      hp = 50000,
      stats = { [1] = 230 },
      weapons = { { kind = 0, attack = 270, value_4 = 0, hit = 100, value_8 = 6 }, { kind = 1, attack = 280, value_4 = 1, hit = 70, value_8 = 6 }, { kind = 2, attack = 300, value_4 = 2, hit = 70, value_8 = 6 }, { kind = 3, attack = 700, value_4 = 0, hit = -1, value_8 = 6 } },
      drops = { { rate = 0, item = items.captains_stripe }, { rate = 4, item = items.hunter_torpedo } },
    },
    [enemy_ships.chameleon_14] = {
      hp = 70000,
      stats = { [1] = 600, [2] = 300, [4] = 204 },
      weapons = { { kind = 0, attack = 600, value_4 = 0, hit = 60, value_8 = 6 }, { kind = 1, attack = 500, value_4 = 2, hit = 70, value_8 = 6 }, { kind = 2, attack = 1100, value_4 = 3, hit = 70, value_8 = 6 } },
      drops = { { rate = 0, item = items.captains_stripe }, { rate = 0, item = items.magic_shell }, { rate = 0, item = items.twin_turbo } },
    },
    [enemy_ships.auriga] = {
      hp = 87500,
      stats = { [1] = 500, [2] = 450, [3] = 375, [4] = 136, [6] = 15 },
      weapons = { { kind = 0, attack = 750, value_4 = 0, hit = 95, value_8 = 6 }, { kind = 1, attack = 625, value_4 = 3, hit = 90, value_8 = 6 }, { kind = 2, attack = 750, value_4 = 3, hit = 80, value_8 = 6 }, { kind = 3, attack = 1250, value_4 = 0, hit = -1, value_8 = 6 } },
      drops = { { rate = 0, item = items.captains_stripe }, { rate = 0, item = items._12cannon }, { rate = 0, item = items.heavy_armor_deck } },
    },
    [enemy_ships.draco] = {
      hp = 90000,
      stats = { [1] = 480, [2] = 250, [3] = 330, [4] = 205 },
      weapons = { { kind = -1, attack = -1, value_4 = -1, hit = -1, value_8 = -1 }, { kind = 1, attack = 375, value_4 = 0, hit = 80, value_8 = 6 }, { kind = 2, attack = 625, value_4 = 2, hit = 80, value_8 = 6 }, { kind = 3, attack = 1360, value_4 = 0, hit = -1, value_8 = 6 } },
    },
    [enemy_ships.hydra] = {
      stats = { [1] = 630, [2] = 911, [3] = 833 },
      weapons = { { kind = 0, attack = 963, value_4 = 0, hit = 125, value_8 = 6 }, { kind = 1, attack = 1080, value_4 = 3, hit = 125, value_8 = 6 }, { kind = 1, attack = 1110, value_4 = 3, hit = 125, value_8 = 6 }, { kind = 3, attack = 3190, value_4 = 0, hit = -1, value_8 = 6 } },
    },
    [enemy_ships.black_pirates] = {
      stats = { [1] = 90, [2] = 50, [3] = 20, [4] = 65 },
      weapons = { { kind = 0, attack = 190, value_4 = 0, hit = 70, value_8 = 6 }, { kind = 2, attack = 120, value_4 = 1, hit = 60, value_8 = 6 } },
    },
    [enemy_ships.spell_pirates] = {
      stats = { [1] = 180, [2] = 160, [3] = 290 },
      weapons = { { kind = 0, attack = 240, value_4 = 0, hit = 80, value_8 = 6 }, { kind = 2, attack = 300, value_4 = 1, hit = 40, value_8 = 6 } },
    },
    [enemy_ships.blackbeard] = {
      stats = { [1] = 75, [2] = 70, [3] = 50, [4] = 55, [5] = 15 },
      weapons = { { kind = 0, attack = 160, value_4 = 0, hit = 75, value_8 = 6 } },
      drops = { { rate = 0, item = items.captains_stripe }, { rate = 0, item = items.repair_kit } },
    },
    [enemy_ships.recumen] = {
      weapons = { { kind = 3, attack = 500, value_4 = 0, hit = -1, value_8 = 6 } },
    },
    [enemy_ships.grendel] = {
      weapons = { { kind = 3, attack = 380, value_4 = 0, hit = -1, value_8 = 6 }, { kind = 3, attack = 400, value_4 = 0, hit = -1, value_8 = 6 }, { kind = 3, attack = 600, value_4 = 0, hit = -1, value_8 = 6 } },
      drops = { { rate = 0, item = items.captains_stripe }, { rate = 0, item = items.complete_kit }, { rate = 0, item = items.grendel_wing } },
    },
    [enemy_ships.bluheim] = {
      stats = { [1] = 525, [2] = 400, [3] = 385, [4] = 207 },
      weapons = { { kind = 3, attack = 600, value_4 = 0, hit = -1, value_8 = 6 }, { kind = 3, attack = 700, value_4 = 0, hit = -1, value_8 = 6 }, { kind = 3, attack = 1100, value_4 = 0, hit = -1, value_8 = 6 }, { kind = 3, attack = 500, value_4 = 0, hit = -1, value_8 = 6 } },
    },
    [enemy_ships.yeligar] = {
      stats = { [1] = 600, [2] = 700, [3] = 430, [4] = 200, [5] = 15, [6] = 20 },
      weapons = { { kind = 3, attack = 1650, value_4 = 0, hit = -1, value_8 = 6 }, { kind = 3, attack = 1200, value_4 = 0, hit = -1, value_8 = 6 }, { kind = 3, attack = 2000, value_4 = 0, hit = -1, value_8 = 6 } },
    },
    [enemy_ships.zelos] = {
      stats = { [1] = 900, [2] = 825, [3] = 963 },
      weapons = { { kind = 3, attack = 2000, value_4 = 0, hit = -1, value_8 = 6 }, { kind = 3, attack = 2250, value_4 = 0, hit = -1, value_8 = 6 }, { kind = 3, attack = 2500, value_4 = 0, hit = -1, value_8 = 6 }, { kind = 3, attack = 2600, value_4 = 1, hit = -1, value_8 = 6 } },
      gold = 16795,
    },
    [enemy_ships.anguila] = {
      hp = 61600,
      stats = { [1] = 600, [2] = 300, [3] = 300, [4] = 137 },
      weapons = { { kind = 3, attack = 650, value_4 = 0, hit = -1, value_8 = 6 }, { kind = 3, attack = 800, value_4 = 0, hit = -1, value_8 = 6 } },
      drops = { { rate = 0, item = items.captains_stripe }, { rate = 0, item = items.heavy_torpedo }, { rate = 7, item = items.timing_valve } },
    },
    [enemy_ships.raja] = {
      stats = { [1] = 540, [2] = 100, [4] = 136 },
      weapons = { { kind = 3, attack = 920, value_4 = 0, hit = -1, value_8 = 6 } },
    },
    [enemy_ships.raja_embla] = {
      stats = { [1] = 600, [2] = 200, [4] = 204 },
      weapons = { { kind = 3, attack = 1080, value_4 = 0, hit = -1, value_8 = 6 } },
    },
    [enemy_ships.obispo] = {
      stats = { [1] = 330, [2] = 350, [3] = 450, [4] = 134, [5] = 12 },
      weapons = { { kind = 3, attack = 750, value_4 = 0, hit = -1, value_8 = 6 } },
      drops = { { rate = 0, item = items.captains_stripe }, { rate = 7, item = items.crystal_ball }, { rate = 0, item = items.alloy_deck } },
    },
    [enemy_ships.roc] = {
      hp = 135000,
      stats = { [1] = 250, [3] = 450, [4] = 180 },
      weapons = { { kind = 3, attack = 1050, value_4 = 0, hit = -1, value_8 = 6 }, { kind = -1, attack = -1, value_4 = -1, hit = -1, value_8 = -1 }, { kind = -1, attack = -1, value_4 = -1, hit = -1, value_8 = -1 }, { kind = 3, attack = 1600, value_4 = 0, hit = -1, value_8 = 6 } },
      drops = { { rate = 0, item = items.captains_stripe }, { rate = 7, item = items.gold_bullion }, { rate = 6, item = items.wooden_doll } },
    },
    [enemy_ships.giant_looper] = {
      hp = 37500,
      stats = { [4] = 195 },
      weapons = { { kind = 3, attack = 1500, value_4 = 0, hit = -1, value_8 = 6 } },
      drops = { { rate = 0, item = items.captains_stripe }, { rate = 0, item = items.thermal_grease }, { rate = 0, item = items.hex_shell } },
    },
    [enemy_ships.alania] = {
      hp = 104000,
      stats = { [1] = 500, [2] = 300, [3] = 375, [4] = 170 },
      weapons = { { kind = 3, attack = 1120, value_4 = 0, hit = -1, value_8 = 6 }, { kind = 3, attack = 880, value_4 = 0, hit = -1, value_8 = 6 } },
      drops = { { rate = 0, item = items.captains_stripe }, { rate = 6, item = items.goddess_figure }, { rate = 6, item = items.air_purifier } },
    },
    [enemy_ships.fortress_gates] = {
      stats = { [1] = 450 },
      weapons = { { kind = 0, attack = 1000, value_4 = 2, hit = 80, value_8 = 6 }, { kind = 1, attack = 1000, value_4 = 2, hit = 80, value_8 = 6 }, { kind = 2, attack = 1000, value_4 = 2, hit = 80, value_8 = 6 }, { kind = 3, attack = 1000, value_4 = 2, hit = 80, value_8 = 6 } },
    },
    [enemy_ships.gadianos] = {
      hp = 40000,
      stats = { [2] = 525, [4] = 298, [6] = 45 },
      weapons = { { kind = 3, attack = 700, value_4 = 0, hit = -1, value_8 = 6 }, { kind = 3, attack = 1000, value_4 = 0, hit = -1, value_8 = 6 } },
      drops = { { rate = 0, item = items.complete_kit }, { rate = 0, item = items.moon_gun }, { rate = 0, item = items.sparkling_deck } },
    },
    [enemy_ships.gaditaos] = {
      hp = 40000,
      stats = { [2] = 525, [4] = 298 },
      weapons = { { kind = 3, attack = 700, value_4 = 0, hit = -1, value_8 = 6 }, { kind = 3, attack = 1000, value_4 = 0, hit = -1, value_8 = 6 } },
    },
    [enemy_ships.the_blackbeard] = {
      hp = 60000,
      stats = { [1] = 700, [2] = 400, [3] = 270, [4] = 200 },
      weapons = { { kind = 0, attack = 700, value_4 = 0, hit = 85, value_8 = 6 } },
      drops = { { rate = 0, item = items.captains_stripe }, { rate = 0, item = items.hybrid_wax }, { rate = 0, item = items.spherical_figure } },
    },
    [enemy_ships.tenkou_spellship] = {
      hp = 75000,
      stats = { [1] = 500, [2] = 450, [3] = 450, [4] = 204 },
      weapons = { { kind = 0, attack = 750, value_4 = 0, hit = 80, value_8 = 6 }, { kind = 1, attack = 660, value_4 = 2, hit = 75, value_8 = 6 }, { kind = 2, attack = 750, value_4 = 3, hit = 60, value_8 = 6 } },
      drops = { { rate = 0, item = items.captains_stripe }, { rate = 0, item = items.pyro_bomb }, { rate = 7, item = items.crystal_ball } },
    },
  },
}
