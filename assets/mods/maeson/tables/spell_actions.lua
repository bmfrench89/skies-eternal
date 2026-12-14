-- Maeson 1.51, as a Lua patch mod. Written by tools/mods/disc_mod.py from the mod's own
-- files: only the values the mod changes, named by file and number.

return {
  spell_actions = {
    [spells.sylenis] = {
      status_chance = 30,
    },
    [spells.panika] = {
      status_chance = 30,
    },
    [spells.driln] = {
      status_chance = 30,
    },
    [spells.drilnos] = {
      status_chance = 50,
    },
    [spells.sacrum] = {
      value_18 = 1500,
    },
    [spells.noxi] = {
      power = 80,
    },
    [spells.noxus] = {
      power = 200,
    },
    [spells.eterni] = {
      effect = 17,
      power = 230,
      value_1c = 5,
      value_1d = 1,
      value_1e = 0,
      value_1f = 0,
      status = status.poison,
      status_chance = 0,
    },
    [spells.eternes] = {
      effect = 8,
      power = 200,
      value_1c = 5,
      value_1d = 1,
      value_1e = 0,
      value_1f = 0,
      status = status.stone,
      status_chance = 65,
    },
    [spells.eternum] = {
      power = 425,
    },
    [spells.wevli] = {
      power = 85,
    },
    [spells.wevles] = {
      power = 145,
    },
    [spells.wevlen] = {
      power = 375,
    },
    [spells.pyri] = {
      power = 70,
    },
    [spells.pyres] = {
      power = 130,
    },
    [spells.pyrum] = {
      power = 200,
    },
    [spells.crystali] = {
      power = 90,
    },
    [spells.crystales] = {
      power = 160,
    },
    [spells.crystalum] = {
      power = 250,
    },
    [spells.crystalen] = {
      power = 425,
    },
    [spells.pyrulen] = {
      power = 325,
    },
    [spells.wevlum] = {
      targeting = 160,
      power = 225,
    },
    [spells.electri] = {
      power = 85,
    },
    [spells.electres] = {
      targeting = 110,
      power = 145,
    },
    [spells.electrum] = {
      power = 220,
    },
    [spells.electrulen] = {
      power = 375,
    },
  },
}
