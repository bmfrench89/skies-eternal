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

return {
  moves = {
    -- Cinder Moll. Effect 2 is nothing at all: Light the Fuse is what is to come
    [348] = { name = "Light the Fuse", effect = 2, targeting = SELF, value_1c = element.red },
    [349] = strikes("Long Fuse", element.red, ALL, OF_WILL, 680),
    [350] = strikes("Powder Toss", element.red, ONE, OF_WILL, 700),
  },
}
