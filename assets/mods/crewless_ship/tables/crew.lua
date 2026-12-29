-- The crew's own moves: numbers the port keeps free past the disc's 309 enemy moves, after the Twin Dragon Pagoda's (309 to
-- 347). Only the pirate of each makes it (enemies.lua); which motion each plays is in effects/bchara/mg31N_std.lua, its
-- light in mg31N0_std.lua.
--
-- The damage (battle_action_damage): with value_1d a move goes by the pirate's will, 2 x (will + power) less the target's
-- magic defence; without it by the attack, power in tenths of a blow. The numbers were set in the fight model
-- (tools/mods/twin_dragon_pagoda/fight_model.py), not in a fight: each is to be about a quarter above the disc's own bounties
-- of the level, in HP and in what it deals.
local OF_WILL, OF_BLOWS = 1, 0
local SELF, ONE, ALL = 0, 1, 2 -- itself, one of the party, all of it

local function strikes(name, colour, whom, by, power)
  return { name = name, targeting = whom, power = power, value_1c = colour, value_1d = by, status = status.poison,
    status_chance = 0 } -- no status: the field needs a name, the chance makes it nothing
end

local moves = {
  -- Cinder Moll. Effect 2 is nothing at all: Light the Fuse is what is to come
  [348] = { name = "Light the Fuse", effect = 2, targeting = SELF, value_1c = element.red },
  [349] = strikes("Long Fuse", element.red, ALL, OF_WILL, 680),
  [350] = strikes("Powder Toss", element.red, ONE, OF_WILL, 700),
  -- Mossy Teague. Effect 4: a blow that may poison, by a roll of value_1e against value_1f that status_chance sets the
  -- bar for. Effect 0x1F gives him back value_18
  [351] = { name = "Yesterday's Stew", effect = 4, targeting = ALL, power = 560, value_1c = element.green,
    value_1d = OF_WILL, value_1e = stat.will, value_1f = stat.magic_defense, status = status.poison, status_chance = 50 },
  [352] = strikes("Hot Ladle", element.green, ONE, OF_WILL, 1000),
  [353] = { name = "Second Helping", effect = 0x1F, targeting = SELF, value_18 = 1200, value_1c = element.green },
  -- High Ansa. Effect 0x2B brings the enemy of value_18, a crow
  [354] = { name = "Eight Bells", effect = 0x2B, targeting = SELF, value_18 = 28, value_1c = element.blue },
  [355] = strikes("Sunglint", element.blue, ONE, OF_WILL, 1150),
  -- Doc Hale. Effect 9: sleep and no harm, by the same roll as the stew's; it lasts until a blow lands or a cure comes
  [356] = { name = "Bedside Manner", effect = 9, targeting = ONE, value_1c = element.purple, value_1e = stat.will,
    value_1f = stat.magic_defense, status = status.sleep, status_chance = 12 },
  [357] = strikes("The Operation", element.purple, ONE, OF_WILL, 1700),
  [358] = strikes("Cold Compress", element.purple, ALL, OF_WILL, 540),
  -- Copper Voss: the same blow, harder with every lamp that burns on his copper hand, and then all of it at once
  [359] = strikes("Overdrive I", element.yellow, ONE, OF_WILL, 620),
  [360] = strikes("Overdrive II", element.yellow, ONE, OF_WILL, 820),
  [361] = strikes("Overdrive III", element.yellow, ONE, OF_WILL, 1100),
  [362] = strikes("Full Steam", element.yellow, ALL, OF_WILL, 680),
  -- Mother Hush. Effect 0x47: a blow that may leave silence
  [363] = { name = "Not a Word", effect = 0x47, targeting = ONE, power = 620, value_1c = element.silver,
    value_1d = OF_WILL, value_1e = stat.will, value_1f = stat.magic_defense, status = status.silence,
    status_chance = 20 },
  [364] = { name = "Quiet Mending", effect = 0x1F, targeting = SELF, value_18 = 1400, value_1c = element.silver },
  [365] = strikes("Dead Reckoning", element.silver, ALL, OF_WILL, 600),
  -- Captain Blackwick; 366 to 371 are below. All Hands brings the enemy of value_18, a deckhand
  [372] = { name = "All Hands", effect = 0x2B, targeting = SELF, value_18 = 34, value_1c = element.silver },
  [373] = { name = "The Light Dims", effect = 2, targeting = SELF, value_1c = element.silver },
  [374] = strikes("Last Light", element.silver, ALL, OF_WILL, 1050),
}
-- The captain's Lantern Blade, once in the colour of each lantern, in the order they were won
for i, light in ipairs({ "red", "green", "blue", "purple", "yellow", "silver" }) do
  moves[365 + i] = strikes("Lantern Blade", element[light], ONE, OF_WILL, 1100)
end

return { moves = moves }
