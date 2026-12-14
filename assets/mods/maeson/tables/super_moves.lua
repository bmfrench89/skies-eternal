-- Maeson 1.51, as a Lua patch mod. Written by tools/mods/disc_mod.py from the mod's own
-- files: only the values the mod changes, named by file and number.

return {
  super_moves = {
    [super_moves.cutlass_fury] = {
      power = 35,
      value_1e = 1,
    },
    [super_moves.rain_of_swords] = {
      sp = 10,
      power = 24,
      value_1e = 1,
      description = "Vyse summons the power of lightning to rain down\x0Aupon all the enemies on the screen.        SP 10",
    },
    [super_moves.pirates_wrath] = {
      sp = 14,
      power = 60,
      value_1e = 1,
      description = "Vyse unleashes the wrath of the Air Pirates on\x0Aa single enemy for devastating damage.     SP 14",
    },
    [super_moves.omega_psyclone] = {
      element = element.none,
      sp = 6,
      power = 225,
      value_1e = 1,
      description = "Aika draws the powers of one of the Moons\x0Ato destroy all enemies on the field.      SP 6",
    },
    [super_moves.alpha_storm] = {
      element = element.none,
      sp = 3,
      power = 110,
      value_1e = 1,
      description = "Aika spins her boomerang, summoning a vortex of\x0Aenergy to strike all enemies in a line.    SP 3",
    },
    [super_moves.lambda_burst] = {
      sp = 4,
      power = 150,
      value_1e = 1,
      description = "Aika causes the very ground around her to\x0Aexplode, damaging all enemies on screen.  SP 4 ",
    },
    [super_moves.lunar_glyph] = {
      sp = 1,
      power = 125,
      description = "Fina uses the power of the Silver Moon to damage\x0Aand possibly Stone a single enemy.         SP 1",
    },
    [super_moves.lunar_winds] = {
      sp = 4,
      power = 200,
      description = "Cupil summons a storm to damage and remove any\x0Abeneficial effects from all enemies.       SP 4",
    },
    [super_moves.tackle] = {
      sp = 8,
      power = 40,
      value_1e = 1,
      description = "Drachma concentrates all of his energy into his\x0Ametal arm and charges one enemy.           SP 8",
    },
    [super_moves.hand_of_fate] = {
      sp = 18,
      power = 75,
      value_1e = 1,
      description = "Drachma crushes one enemy with his mighty arm,\x0Acausing instant death to most.             SP 18",
    },
    [super_moves.royal_blade] = {
      sp = 7,
      power = 35,
      value_1e = 1,
      description = "Enrique slashes at a single enemy in a flurry\x0Aof precise sword attacks.                  SP 7",
    },
    [super_moves.the_judgement] = {
      sp = 14,
      power = 60,
      value_1e = 1,
      description = "Enrique summons one enemy to the Coliseum to\x0Abe judged for its crimes.                  SP 14",
    },
    [super_moves.gunslinger] = {
      sp = 10,
      power = 26,
      value_1e = 1,
      description = "Gilder lets loose two handguns at the same time\x0Adamaging all enemies in a straight line.  SP 10",
    },
    [super_moves.the_claudia] = {
      sp = 16,
      power = 33,
      value_1e = 1,
      description = "Gilder calls in the Claudia and fires all of\x0Aher cannons. Attacks all enemies.          SP 16",
    },
    [super_moves.skull_shield] = {
      sp = 4,
      description = "Vyse summons the spirit of an ancient Air Pirate\x0Ato defend and counterattack for his crew.  SP 4",
    },
    [super_moves.delta_shield] = {
      sp = 4,
      description = "Creates an anti-magic shell around all allies\x0Afor 1 turn. (Blocks allies' magic too.)    SP 4",
    },
    [super_moves.epsilon_mirror] = {
      sp = 7,
      description = "Creates a mirror-like aura that envelops Aika\x0Afor 1 turn and restores 10 MP.             SP 7 ",
    },
    [super_moves.lunar_blessing] = {
      sp = 6,
      power = 300,
      description = "Fina calls upon the Silver Moon and blesses each\x0Aparty member with Regeneration.            SP 6 ",
    },
    [super_moves.lunar_cleansing] = {
      sp = 4,
      status = -1,
      description = "Silver Moonlight cleanses all allies of any\x0Aadverse effects except Unconscious.        SP 4",
    },
    [super_moves.justice_shield] = {
      sp = 8,
      description = "Creates a defensive barrier for one turn. All\x0Aphysical damage received is cut in half.   SP 8",
    },
  },
}
