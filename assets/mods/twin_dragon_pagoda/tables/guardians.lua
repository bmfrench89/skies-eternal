-- The guardians' own moves, as the twins' in twin_dragons.lua: numbers the port keeps free past the disc's 309
-- enemy moves. Only the guardian of each makes it (enemies.lua); which motion each plays is in
-- effects/bchara/mg30N_std.lua, its light in mg30N0_std.lua.
--
-- The damage (battle_action_damage): with value_1d a move goes by the guardian's will, 2 x (will + power) less the
-- target's magic defence; without it by the attack, power in tenths of a blow. The numbers were set in the model of
-- docs/twin-dragon-pagoda.md, "The numbers", not in a fight.
local OF_WILL, OF_BLOWS = 1, 0
local SELF, ONE, ALL = 0, 1, 2 -- itself, one of the party, all of it

local function strikes(name, colour, whom, by, power)
  return { name = name, targeting = whom, power = power, value_1c = colour, value_1d = by, status = status.poison,
    status_chance = 0 } -- no status: the field needs a name, the chance makes it nothing
end

return {
  moves = {
    -- Ikazuchi. Effect 0x15 is what Increm does: attack and defence up by a quarter, once.
    [316] = { name = "Drum Roll", effect = 0x15, targeting = SELF, value_1c = element.yellow },
    [317] = strikes("Thunderclap", element.yellow, ALL, OF_WILL, 680),
    [318] = strikes("Club Smash", element.yellow, ONE, OF_BLOWS, 17),
    [319] = strikes("Thunder Drum", element.yellow, ONE, OF_WILL, 560),
  },
}
