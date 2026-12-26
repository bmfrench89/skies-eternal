-- The twin dragons' own moves, on the numbers the port keeps free past the disc's 309 enemy moves
-- (docs/modding/tables.md, "moves"). Only the two of enemies.lua make them; which motion each plays
-- is in effects/bchara/mg300_std.lua and mg301_std.lua, its light in mg3000_std.lua and
-- mg3010_std.lua. A field that is not here is 0, as in the free records.
--
-- The damage (battle_action_damage): with value_1d a move goes by the dragon's will, 2 x (will +
-- power) less the target's magic defence; without it by its attack, power in tenths of a blow. The
-- numbers were set in the model of docs/twin-dragon-pagoda.md, "The numbers", not in a fight.
local OF_WILL, OF_BLOWS = 1, 0
local ONE, ALL, ALLY = 1, 2, 3 -- one of the party, all of it, one of the enemies

local function strikes(name, colour, whom, by, power)
  return { name = name, targeting = whom, power = power, value_1c = colour, value_1d = by, status = status.poison,
    status_chance = 0 } -- no status: the field needs a name, the chance makes it nothing
end

return {
  moves = {
    [309] = strikes("Golden Breath", element.yellow, ALL, OF_WILL, 580),
    [310] = strikes("Golden Fang", element.yellow, ONE, OF_BLOWS, 17),
    [311] = strikes("Moonlight Breath", element.silver, ALL, OF_WILL, 500),
    [312] = strikes("Silver Fang", element.silver, ONE, OF_BLOWS, 17),
    -- heals one of its own side by value_18, as the spells of Sacri's line do
    [313] = { name = "Moonlit Balm", effect = 0x1F, targeting = ALLY, value_18 = 1200, value_1c = element.silver },
    -- Muraji's Call Allies (the disc's move 67), for the enemy of the number in value_18: Kinryu
    [314] = { copy_of = 67, name = "Call of the Twin", effect = 0x2B, targeting = 0, value_18 = 57 },
    [315] = strikes("Twin Thunder", element.yellow, ALL, OF_WILL, 700),
  },
}
