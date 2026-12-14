-- Maeson 1.51, as a Lua patch mod. Written by tools/mods/disc_mod.py from the mod's own
-- files: only the values the mod changes, named by file and number.

return {
  ship_items = {
    [items.repair_kit] = {
      price = 150,
    },
    [items.deluxe_kit] = {
      price = 400,
    },
    [items.magic_kit] = {
      price = 5000,
      power = 2000,
      description = "Repair materials mixed with Green Moon Dust\x0Afor greater restorative power. Gives 20,000 HP.",
    },
    [items.complete_kit] = {
      name = "Fabulous Kit",
      effect = 100,
      price = 5000,
      sort_by_name = 22,
      power = 2000,
      description = "High-quality repair materials using pure\x0AMoon Stones. Gives 20,000 HP.",
    },
    [items.gear_grease] = {
      price = 8000,
    },
    [items.apa_wax] = {
      value_13 = 1,
      price = 3000,
      description = "Applying this wax to the ship and cannons\x0Aimproves Attack and Defense Power for 1 turn. ",
    },
    [items.apo_wax] = {
      value_13 = 2,
      price = 6000,
      description = "Applying this wax to the ship and cannons\x0Aimproves Attack and Defense Power for 2 turns.",
    },
    [items.speed_wax] = {
      price = 2500,
    },
    [items.hybrid_wax] = {
      value_13 = 1,
      price = 8000,
    },
    [items.heat_sensor] = {
      price = 6000,
    },
    [items.rudder_grease] = {
      price = 8000,
    },
    [items.machine_oil] = {
      price = 8000,
    },
    [items.light_alloy] = {
      price = 4000,
    },
    [items.hex_shell] = {
      price = 12000,
    },
    [items.magic_shell] = {
      price = 12000,
    },
    [items.crystal_ball] = {
      price = 5000,
    },
  },
}
