-- Maeson 1.51, as a Lua patch mod. Written by tools/mods/disc_mod.py from the mod's own
-- files: only the values the mod changes, named by file and number.

return {
  ship_cannons = {
    [items.g_type_cannon] = {
      attack = 60,
      hit = 90,
    },
    [items.b_type_cannon] = {
      hit = 80,
      sp = 5,
    },
    [items.ancient_cannon] = {
      sp = 8,
    },
    [items.x_cannon] = {
      hit = 95,
      sp = 9,
    },
    [items._3cannon_410] = {
      attack = 60,
      hit = 90,
      sp = 1,
    },
    [items._3blaster] = {
      hit = 95,
      range = 2,
      sp = 1,
    },
    [items._5cannon_412] = {
      range = 2,
      sp = 1,
    },
    [items._8cannon] = {
      sp = 2,
    },
    [items._12cannon] = {
      attack = 270,
      hit = 80,
      range = 3,
      sp = 3,
    },
    [items._10cannon] = {
      hit = 105,
      sp = 2,
      price = 4000,
    },
    [items._10cannon_coil] = {
      attack = 180,
      hit = 100,
      range = 2,
      sp = 2,
      price = 2500,
    },
    [items._12blaster] = {
      attack = 230,
      hit = 95,
      sp = 3,
      price = 4800,
    },
    [items._3cannon_418] = {
      attack = 330,
      hit = 120,
      range = 2,
      sp = 3,
      price = 5110,
    },
    [items._5cannon_419] = {
      attack = 380,
      sp = 3,
    },
    [items.guided_torpedo] = {
      attack = 100,
      hit = 80,
    },
    [items.shock_torpedo] = {
      attack = 140,
      hit = 75,
    },
    [items.valuan_torpedo] = {
      attack = 200,
      hit = 65,
    },
    [items.heavy_torpedo] = {
      hit = 75,
    },
    [items.serpent_torpedo] = {
      attack = 350,
      hit = 60,
    },
    [items.flash_torpedo] = {
      attack = 300,
      hit = 85,
      range = 2,
      price = 5360,
    },
    [items.arcwhale_torpedo] = {
      hit = 75,
      sp = 5,
    },
    [items.dragon_torpedo] = {
      sp = 5,
    },
    [items.moon_cannon] = {
      hit = 80,
    },
    [items.moon_gun] = {
      attack = 440,
      hit = 90,
      sp = 4,
    },
    [items.moon_torpedo] = {
      hit = 60,
      sp = 6,
    },
    [items.pyril_cannon] = {
      attack = 330,
      price = 9000,
    },
    [items.wevl_cannon] = {
      attack = 250,
      hit = 150,
      sp = 3,
      price = 6000,
    },
    [items.electril_torpedo] = {
      hit = 75,
      sp = 6,
    },
    [items.crystil_cannon] = {
      hit = 75,
    },
  },
}
