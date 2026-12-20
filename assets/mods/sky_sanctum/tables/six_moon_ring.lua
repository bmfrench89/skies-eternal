-- The Six-Moon Ring's prizes (events/me360d.lua): an accessory for each trial's first win,
-- and the Legend's Trial's sword. Accessories 223 to 226 are four of the disc's seventeen
-- unused records (223 to 239, each named "dummy accessory" in Japanese, priced 0 and
-- sorted last), and weapon 79 the last of its six unused weapons (74 to 79; the bundled
-- smugglers_hollow and rare_finds mods use 74 to 78), so nothing of the game changes.
-- Their descriptions are longer than the short text the unused records share on the disc,
-- so the game keeps them in its text extension block (docs/game-tables.md, "description").
--
-- Each is a little above the best the story offers when its trial opens: the Crest is
-- above the Captain's Hat (attack 80) and the Chance Ring (defense and magic defense 75)
-- in all-round worth, the Cutlass a little above the Sky Fang (attack 255, hit 224).
-- every_status -10 is the Everlasting Gem's ward against every adverse effect.
-- sort_by_kind places each among the accessories it is most like, sort_by_name in the
-- alphabetical order; a value two share sorts them by id.
local everyone = who.vyse | who.aika | who.fina | who.drachma | who.enrique | who.gilder

return {
  accessories = {
    -- The Deckhand's Trial, from the first visit (about level 8).
    [223] = {
      name = "Deckhand's Band",
      who = everyone,
      sell_percent = 50,
      sort_by_kind = 19, -- with the Warrior's Rune
      sort_by_name = 14, -- after the Cupil Ring (14), before the Defensive Aura (15)
      price = 3000,
      bonuses = {
        { stat = stat.attack, value = 15 },
        { stat = stat.defense, value = 15 },
        { stat = stat.hit, value = 20 },
        { stat = stat.quick, value = 10 },
      },
      description = "A plain band won in the Six-Moon Ring's first\x0Atrial. Boosts Attack, Defense, Hit and Quick.",
    },
    -- The Pirate's Trial, once Ixa'taka's king is met (about level 20).
    [224] = {
      name = "Pirate's Charm",
      who = everyone,
      sell_percent = 50,
      sort_by_kind = 7, -- with the Warrior's Heart
      sort_by_name = 38, -- after the Ominous Mask (38), before Prophet's Sand (39)
      price = 8000,
      bonuses = {
        { stat = stat.attack, value = 30 },
        { stat = stat.will, value = 30 },
        { stat = stat.defense, value = 25 },
        { stat = stat.magic_defense, value = 25 },
      },
      description = "A charm of the Ring's second trial. Boosts\x0AAttack, Will, Defense and Magic Defense.",
    },
    -- The Captain's Trial, once the Blue Crystal is won (about level 30).
    [225] = {
      name = "Moonlit Medal",
      who = everyone,
      sell_percent = 50,
      sort_by_kind = 28, -- with the Everlasting Gem
      sort_by_name = 35, -- after the Moondust Ring (35), before Nocturnal Sight (36)
      price = 15000,
      bonuses = {
        { stat = stat.every_status, value = -10 },
        { stat = stat.defense, value = 45 },
        { stat = stat.magic_defense, value = 45 },
        { stat = stat.quick, value = 20 },
      },
      description = "The Captain's Trial medal. Wards off all\x0Aadverse effects; boosts Defenses and Quick.",
    },
    -- The Legend's Trial, after the Rains of Destruction (about level 38).
    [226] = {
      name = "Six-Moon Crest",
      who = everyone,
      sell_percent = 50,
      sort_by_kind = 61, -- with the Captain's Hat
      sort_by_name = 47, -- after the Silvite Ring (47), before the Skull Cap (48)
      price = 30000,
      bonuses = {
        { stat = stat.attack, value = 70 },
        { stat = stat.will, value = 70 },
        { stat = stat.defense, value = 60 },
        { stat = stat.magic_defense, value = 60 },
      },
      description = "The crest of the Ring's legends, lit by six\x0Amoons. Greatly boosts Attack, Will, Defenses.",
    },
  },
  weapons = {
    -- The Legend's Trial too: Vyse's.
    [79] = {
      name = "Six-Moon Cutlass",
      member = member.vyse,
      sell_percent = 50,
      sort_by_kind = 17, -- after the Sky Fang (17)
      sort_by_name = 53, -- after the Silver Arm (53), before the Sky Cutlass (54)
      effect = -1,
      price = 50000,
      attack = 270,
      hit = 230,
      bonuses = { { stat = stat.quick, value = 25 } },
      description = "A blade forged of six moons' light, the Ring's\x0Afinal prize. Sharper than the Sky Fang.",
    },
  },
}
