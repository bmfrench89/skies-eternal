-- The Long Night in her battle (route 584, events/add/me584a.lua; what she does is ships/r584a.lua): record 15 of the
-- enemy ships, one the disc leaves unused. The disc's ships of that part of the story have 45,000 to 60,000 HP and
-- guns of 250 to 330; her HP is near the top and her guns are in the middle. She burns in all six colors, so none of
-- them harms her much, the silver one least resisted.
return {
  enemy_ships = {
    [15] = {
      name = "The Long Night",
      hp = 56000,
      stats = { 240, 250, 300, 105, 20, 12 },
      elements = { 8, 8, 8, 8, 8, 12 },
      weapons = { { kind = 0, attack = 300, value_4 = 0, hit = 85, value_8 = 6 } },
      experience = 12000,
      gold = 0,
    },
  },
}
