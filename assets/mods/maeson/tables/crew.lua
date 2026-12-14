-- Maeson 1.51, as a Lua patch mod. Written by tools/mods/disc_mod.py from the mod's own
-- files: only the values the mod changes, named by file and number.

return {
  crew = {
    [crew.lawrence] = {
      bonuses = { { stat = 4, _pad_1 = 0, value = 40 } },
    },
    [crew.don] = {
      bonuses = { { stat = 6, _pad_1 = 0, value = 20 } },
    },
    [crew.brabham] = {
      bonuses = { { stat = 2, _pad_1 = 0, value = 40 } },
    },
    [crew.hans] = {
      bonuses = { { stat = 3, _pad_1 = 0, value = 40 } },
    },
    [crew.belle] = {
      bonuses = { { stat = 64, _pad_1 = 0, value = 45 } },
    },
    [crew.tikatika] = {
      bonuses = { { stat = 81, _pad_1 = 0, value = 65 } },
    },
    [crew.domingo] = {
      ship_sp = 5,
      description = "Using the Crew Command of Domingo increases \x0Ayour chances of delivering critical hits.",
    },
    [crew.polly] = {
      ship_sp = 4,
    },
    [crew.ilchymis] = {
      ship_sp = 10,
    },
    [crew.marco] = {
      ship_sp = 6,
    },
    [crew.robinson] = {
      ship_sp = 6,
    },
    [crew.merida] = {
      bonuses = { { stat = 4, _pad_1 = 0, value = 20 } },
      description = "Merida's dances will raise the morale, boosting\x0Athe ship's Quick. ",
    },
    [crew.moegi] = {
      ship_sp = 12,
    },
    [crew.pinta] = {
      ship_sp = 12,
    },
  },
}
