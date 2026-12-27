-- The guardians' own moves, as the twins' in twin_dragons.lua: numbers the port keeps free past the disc's 309
-- enemy moves. Only the guardian of each makes it (enemies.lua); which motion each plays is in
-- effects/bchara/mg30N_std.lua, its light in mg30N0_std.lua.
--
-- The damage (battle_action_damage): with value_1d a move goes by the guardian's will, 2 x (will + power) less the
-- target's magic defence; without it by the attack, power in tenths of a blow. The numbers were set in the model of
-- docs/twin-dragon-pagoda.md, "The numbers", not in a fight.
local OF_WILL, OF_BLOWS = 1, 0
local SELF, ONE, ALL, ALLY = 0, 1, 2, 3 -- itself, one of the party, all of it, one of its own side

local function strikes(name, colour, whom, by, power)
  return { name = name, targeting = whom, power = power, value_1c = colour, value_1d = by, status = status.poison,
    status_chance = 0 } -- no status: the field needs a name, the chance makes it nothing
end

-- Utsusemi's moons, in the order her mirror turns them away (enemies.lua): her beam has the colour of the one
-- it shows, and each its own number from 320 on, since a move has one colour.
local MOONS = { "Yellow", "Green", "Blue", "Red", "Silver", "Purple" }

local moves = {
  -- Ikazuchi. Effect 0x15 is what Increm does: attack and defence up by a quarter, once.
  [316] = { name = "Drum Roll", effect = 0x15, targeting = SELF, value_1c = element.yellow },
  [317] = strikes("Thunderclap", element.yellow, ALL, OF_WILL, 680),
  [318] = strikes("Club Smash", element.yellow, ONE, OF_BLOWS, 17),
  [319] = strikes("Thunder Drum", element.yellow, ONE, OF_WILL, 560),
  -- Utsusemi; 320 to 325 are below
  [326] = strikes("Shattered Moon", element.silver, ALL, OF_WILL, 400),
  -- effect 0x47: a blow that may leave silence. Her will (value_1e) against the target's magic defence (value_1f)
  -- decides, and the chance is what the roll must pass
  [327] = { name = "Glint", effect = 0x47, targeting = ONE, power = 330,
    value_1c = element.silver, value_1d = OF_WILL,
    value_1e = stat.will, value_1f = stat.magic_defense, status = status.silence, status_chance = 30 },
  -- heals herself by value_18, as the spells of Sacri's line do
  [328] = { name = "Moonlight", effect = 0x1F, targeting = SELF, value_18 = 1000, value_1c = element.silver },
  -- Hayate. Effect 0x46: a blow that may confuse, by the same roll as Glint's
  [329] = { name = "Gale Fan", effect = 0x46, targeting = ALL, power = 760, value_1c = element.blue,
    value_1d = OF_WILL, value_1e = stat.will, value_1f = stat.magic_defense, status = status.confusion,
    status_chance = 33 },
  -- brings the enemy of value_18, a crow tengu, as the disc's calls do
  [330] = { name = "Crow Call", effect = 0x2B, targeting = SELF, value_18 = 52, value_1c = element.blue },
  [331] = strikes("Wind Scythe", element.blue, ONE, OF_WILL, 900),
  [332] = strikes("Falling Star", element.blue, ONE, OF_BLOWS, 32),
  -- his crows
  [333] = strikes("Feather Dart", element.blue, ONE, OF_WILL, 470),
  -- Shirasagi. Effect 9: sleep and no harm, by the same roll. Sleep lasts until a blow lands or a cure comes
  [334] = { name = "Lullaby", effect = 9, targeting = ONE, value_1c = element.purple, value_1e = stat.will,
    value_1f = stat.magic_defense, status = status.sleep, status_chance = 12 },
  [335] = strikes("Frost Wing", element.purple, ALL, OF_WILL, 560),
  [336] = strikes("Frozen Dream", element.purple, ONE, OF_WILL, 1650),
  [337] = { name = "Moon Feather", effect = 0x1F, targeting = SELF, value_18 = 1000, value_1c = element.purple },
  -- Raikirin. Effect 2 is nothing at all (battle_action_handler_noop): Gathering Storm is what is to come
  [338] = { name = "Gathering Storm", effect = 2, targeting = SELF, value_1c = element.yellow },
  [339] = strikes("Heaven's Lance", element.yellow, ONE, OF_WILL, 1450),
  [340] = strikes("Twin Hoof", element.yellow, ONE, OF_BLOWS, 16),
  [341] = { name = "Storm Mantle", effect = 0x15, targeting = SELF, value_1c = element.yellow },
  [342] = strikes("Thunder Gallop", element.yellow, ALL, OF_WILL, 760),
  -- Kiri-orochi. His call brings the enemy of value_18, a mist shade; his balm heals one of his own by value_18
  [343] = { name = "Mist Call", effect = 0x2B, targeting = SELF, value_18 = 56, value_1c = element.silver },
  [344] = { name = "Mist Balm", effect = 0x1F, targeting = ALLY, value_18 = 1000, value_1c = element.silver },
  [345] = strikes("Breath of Three", element.silver, ALL, OF_WILL, 460),
  [346] = strikes("Crushing Coil", element.silver, ONE, OF_WILL, 640),
  -- his shades. Effect 0x47: a blow that may leave silence, by the same roll as Glint's
  [347] = { name = "Hushing Mist", effect = 0x47, targeting = ONE, power = 320, value_1c = element.silver,
    value_1d = OF_WILL, value_1e = stat.will, value_1f = stat.magic_defense, status = status.silence,
    status_chance = 30 },
}
for i, moon in ipairs(MOONS) do
  moves[319 + i] = strikes(moon .. " Moonbeam", element[moon:lower()], ONE, OF_WILL, 580)
end

return { moves = moves }
