-- The Twin Dragon Pagoda's seven fights (docs/twin-dragon-pagoda.md, slice 3): the six
-- scale guardians and the twin dragons, all on story battle row 255, which no disc script
-- asks for. A guardian's altar sets its fight's flag (0xD20 to 0xD26) before it asks for
-- row 255, and the row's function picks the fight by that flag ("A row that changes with
-- the story" in docs/modding/enemy-scripts.md); the room clears the flag when the party
-- comes back. Every enemy here is a copy (copy_of) under an id battle/epevent does not use
-- (49 to 58), so no battle of the game changes.
--
-- Their bodies, motions and moves are the pagoda's own (model = N, docs/modding/models.md). What they still
-- have of the enemy they are copied from is the voice, the music of the fight, and whatever is not written here:
--
--   fight            flag    id  source                  what it does here
--   Ikazuchi         0xD20   49  131, the prison warden   Drum Roll, then Thunderclap on the
--                                (its voice alone)        whole party; Club Smash on the hardest
--                                                        hitter, Thunder Drum on anyone; below
--                                                        half he winds up every other turn
--   Utsusemi         0xD21   50  223, Fira (its           Turning Mirror (each round she
--                                voice alone)            shrugs off another Moon Stone; the
--                                                        moon in the glass and the chips
--                                                        show which), a Moonbeam of its
--                                                        colour, Glint, Shattered Moon on
--                                                        the whole party, Moonlight below
--                                                        half
--   Hayate           0xD22   51  193, Daikokuya (his     two crow tengu (52, copies of 248,
--                                voice alone)            their voice alone) at his side; Crow
--                                                        Call brings a fallen one back; a
--                                                        whirlwind shields him while both
--                                                        stand; Gale Fan on the whole party
--                                                        (may confuse), Falling Star, Wind
--                                                        Scythe
--   Shirasagi        0xD23   53  137, Diatrima (its      Lullaby every third turn (one falls
--                                voice alone)            asleep; the halo announces it, and
--                                                        silence stops it); two turns later
--                                                        Frozen Dream on who still sleeps,
--                                                        else Frost Wing on the whole party;
--                                                        three Moon Feathers heal her
--   Raikirin         0xD24   54  128, Antonio (its       Gathering Storm, and with what his
--                                voice alone)            horn caught Heaven's Lance; Twin
--                                                        Hoof on the weakest; below half the
--                                                        Storm Mantle (no yellow, weak to
--                                                        green, hits harder), and Thunder
--                                                        Gallop on the whole party
--   Kiri-orochi      0xD25   55  147, Muraji (its        two mist shades (56, copies of 100,
--                                voice alone)            their voice alone); Mist Call brings
--                                                        a fallen one back in the third round
--                                                        without it, at once when alone (mist
--                                                        at his jaws announces it); Breath of
--                                                        Three on the whole party while both
--                                                        stand; Mist Balm on the wounded;
--                                                        Crushing Coil
--   Kinryu, Ginryu   0xD26   57, 58  150, Horsid (its     the gold dragon breathes on all every
--                                    voice alone)         third turn; the silver one heals, and
--                                                        calls a fallen Kinryu back once; the
--                                                        last one standing rages
--
-- Numbers are worked out as the battle loads ("Stats that follow the story"), as the
-- Six-Moon Ring's echoes are: from the party's level, one more on each floor, never below the
-- floor's own (36, 38, 40, and 42 on the summit, about where the story is once the Delphinus
-- flies above the high clouds), on a curve of boss HP by level. The leanings
-- were set in a model of the battle's damage rules (docs/twin-dragon-pagoda.md, "The numbers"),
-- and all seven fights were then won on the device by a plain party of level 38 (slice 9).

local floor_level = { 36, 38, 40, 42 }

-- Set in a save by hand, never by the mod: the guardians then stay at their floor's own level however strong the
-- party is, so that a fight can be tried with levels to spare (docs/twin-dragon-pagoda.md, "Notes (version 26)").
local PRACTICE = 0xD3F

-- A boss's HP by level (the Six-Moon Ring's curve): straight lines between these points.
local boss_hp = { { 1, 500 }, { 6, 1500 }, { 10, 3000 }, { 14, 4300 }, { 20, 6500 },
  { 25, 8000 }, { 30, 10500 }, { 35, 14500 }, { 38, 19500 }, { 40, 22500 }, { 60, 35000 } }

local function boss_hp_at(level)
  local points = boss_hp
  if level <= points[1][1] then return points[1][2] end
  local i = 2
  while i < #points and level > points[i][1] do i = i + 1 end
  local a, b = points[i - 1], points[i]
  return a[2] + (b[2] - a[2]) * (level - a[1]) / (b[1] - a[1])
end

local function whole(x)
  return math.floor(x + 0.5)
end

-- A pagoda enemy's stats: floor 1 to 4; lean is its leaning on each line (attack, will,
-- vigor, defense, magic defense, quick); share its part of a boss of the level's HP and
-- rewards; hit, dodge and agile its own; might scales attack and will; colour and elements
-- its Moon Stone and ratings (green, red, purple, blue, yellow, silver; 10 normal, lower
-- resists, higher is weak). pays is its part of the rewards where that isn't its share: an
-- enemy pays each time it falls, so one that can be called back pays nothing and its caller
-- pays for it. An attack goes by attack and a spell by will: a leaning far from 1 on either
-- sets what that one attack or spell does.
local no_quick_end = { [2] = 0, [3] = 0 }  -- never killed (Eternum) or turned to stone outright
local function pagoda_stats(floor, lean, share, hit, dodge, agile, might, colour, elements, pays)
  pays = pays or share
  return function(game)
    local level = floor_level[floor]
    if game.flag(PRACTICE) == 0 then level = math.max(level, math.min(99, game.party_level() + floor - 1)) end
    local power = might or 1
    local function line(base, k, extra) return whole(base * lean[k] * extra) end
    return {
      element = colour,
      elements = elements,
      statuses = pays > 0 and no_quick_end or nil,                -- a helper can be
      hp = whole(boss_hp_at(level) * share),
      exp = math.min(65535, whole(2.7 * level * level * 1.4 * pays)),
      gold = math.min(65535, whole(30 * level * 1.8 * pays)),
      stats = {
        level,
        line(3.4 * level + 12, 2, power),
        line(3.5 * level + 10, 3, 1),
        agile,
        line(4 * level + 25, 6, 1),
      },
      derived = {
        line(12 * level + 30, 1, power),
        line(9.5 * level + 20, 4, 1),
        line(9.5 * level + 20, 5, 1),
        hit,
        dodge,
      },
      drops = { { chance = -1, count = -1, item = -1 }, { chance = -1, count = -1, item = -1 } },
    }
  end
end

-- pagoda_stats' numbers in a body of the pagoda's own: how many squares wide and deep it is, and what it
-- may do on the board (docs/modding/models.md, "What it may do on the board"). A helper can be killed outright.
-- statuses: how readily each status takes hold of it, where that isn't the source's (10 is normal, 0 never).
local function body(squares, flags, numbers, helper, statuses)
  return function(game)
    local stats = numbers(game)
    stats.width, stats.height, stats.flags = squares, squares, flags
    if not helper then stats.statuses = statuses or no_quick_end end
    return stats
  end
end

-- The ids, and the flag of each fight.
local id = {
  ikazuchi = 49, utsusemi = 50, hayate = 51, crow = 52, shirasagi = 53, raikirin = 54,
  kiri = 55, shade = 56, kinryu = 57, ginryu = 58,
}

local function row(enemies, options)
  local slots = {
    { kind = 254, x = 4, y = 8 },
    { kind = 254, x = 6, y = 8 },
    { kind = 254, x = 3, y = 7 },
    { kind = 254, x = 7, y = 7 },
  }
  for i = 1, 7 do
    slots[4 + i] = enemies[i] or { kind = 255, x = -1, y = -1 }
  end
  local r = { group = 12, slots = slots, formation = 242, event_04 = 1, event_05 = 1 }
  for k, v in pairs(options or {}) do
    r[k] = v
  end
  return r
end

local fights = {
  { 0xD20, row({ { kind = id.ikazuchi, x = 5, y = 2 } }) },
  { 0xD21, row({ { kind = id.utsusemi, x = 5, y = 2 } }) },
  { 0xD22, row({
      { kind = id.hayate, x = 5, y = 2 },
      { kind = id.crow, x = 2, y = 3 },
      { kind = id.crow, x = 8, y = 3 },
    }, { summons_fill_fallen = true }) },
  { 0xD23, row({ { kind = id.shirasagi, x = 5, y = 2 } }) },
  { 0xD24, row({ { kind = id.raikirin, x = 5, y = 2 } }) },
  { 0xD25, row({
      { kind = id.kiri, x = 5, y = 2 },
      { kind = id.shade, x = 3, y = 3 },
      { kind = id.shade, x = 8, y = 3 },
    }, { summons_fill_fallen = true }) },
  { 0xD26, row({
      { kind = id.kinryu, x = 2, y = 1 },                          -- the near corner of their 3 by 3
      { kind = id.ginryu, x = 6, y = 1 },
    }, { summons_fill_fallen = true, summons_hp = 40 }) },
}

patch.event_battles(files.battle.epevent, {
  [255] = function(game)
    for _, fight in ipairs(fights) do
      if game.flag(fight[1]) == 1 then return fight[2] end
    end
  end,
})

-- What an enemy remembers from one of its turns to the next: turn(memory) counts them, from
-- 1 (own_ai is asked once a round), and the fight keeps what else it needs beside the count.
-- A script's variables outlive the battle, so each fight's round_begins forgets them in the
-- first round. own_ai can't: when the party opens with a crew special the enemies are not
-- asked in round 1, and the fight would go on where the last one stopped (a Thunderclap that
-- no Drum Roll came before).
--
-- A rule about the round before asks used_move_this_round() in round_begins, and one against
-- two moves running asks in own_ai as well. In a classic battle the two agree. With
-- --live-battles an enemy is asked whenever it is ready, and the answer starts afresh at each
-- bell, just after round_begins: only that function hears of the round before, and only own_ai
-- of a move that came after the bell.
local function turn(memory)
  memory.turn = (memory.turn or 0) + 1
  return memory.turn
end

local function forget(memory, battle)
  if battle.round_is(1) then
    for key in pairs(memory) do memory[key] = nil end
  end
end

-- A blow that is announced: the enemy winds up in one round, and strikes in the next or not at all. A
-- wind-up that sleep or confusion stopped, or a blow they kept it from, is lost. It makes one move a
-- round, in a live battle too: two would leave one mark, and round_begins could not tell which it was.
-- round_begins calls bell(). own_ai asks wound_up(): whether the blow comes now, and whether it has made
-- a move since the bell; it sets memory.winds as it chooses the wind-up, and memory.moves for any move.
local function bell(memory, self)
  memory.made = self.used_move_this_round()
  memory.wound = memory.winds or (memory.wound and memory.made)    -- chosen in the last round, or only made in it
  memory.winds, memory.moves = false, false
end

local function wound_up(memory, self)
  local now = memory.wound and memory.made
  local moved = memory.moves or (self.used_move_this_round() and not memory.made)
  if now or not moved then memory.wound = false end
  return now, moved
end

-- target.party_best_magic() compares attack and target.party_best_attack() compares will: the
-- API names the disc's two pickers the wrong way round (docs/modding/enemy-api.md).
local hardest_hitter = target.party_best_magic
local best_caster = target.party_best_attack

-- Gold I: Ikazuchi, the Thunder Oni, in a body and with moves of his own (files/bchara/mg302.mld,
-- tables/guardians.lua). Drum Roll is his wind-up, and the first one raises his attack and defence by a
-- quarter for good; Thunderclap follows it. It takes two fifths of the HP of the whole party, half that
-- from one on guard. Silenced his drums are too, so he only has his club. Weak to green, resists yellow.
local ika_moves = { drum_roll = 316, thunderclap = 317, club_smash = 318, thunder_drum = 319 }
local ika = {}
patch.enemy(files.battle.epevent, id.ikazuchi, {
  copy_of = 131,
  model = 302,
  stats = body(2, 0x845, pagoda_stats(1, { 0.95, 1.0, 1.1, 1.1, 0.9, 0.9 }, 0.54, 100, 10, 15, 1.0,
    element.yellow, { 15, 10, 10, 10, 4, 10 }, 0.45)),
  round_begins = function(self, battle)
    forget(ika, battle)
    bell(ika, self)
  end,
  own_ai = function(self, battle, party, enemies)
    local r = turn(ika)
    local drums = not self.has_status(0x200)
    local now, moved = wound_up(ika, self)
    if moved then return attack(target.random_party()) end
    ika.moves = true
    if now and drums then return move(ika_moves.thunderclap, target.random_party()) end
    local every = 4
    if self.hp_percent() < 50 then every = 2 end
    if r % every == 0 and drums then
      ika.winds = true
      return move(ika_moves.drum_roll, target.self())
    end
    if chance(41) then return move(ika_moves.club_smash, hardest_hitter()) end
    if drums and chance(21) then return move(ika_moves.thunder_drum, target.random_party()) end
    ika.moves = false
    return attack(target.random_party())
  end,
})

-- Silver I: Utsusemi, the Mirror Maiden, in a body and with moves of her own (files/bchara/mg303.mld,
-- tables/guardians.lua). As each round begins her mirror turns to another Moon Stone, which she then all but
-- shrugs off: its moon stands in the glass behind her, and the chips show it too, so the party knows which one
-- to leave alone as it chooses. Her beams have that moon's colour. Glint strikes the best caster and may
-- silence; Shattered Moon falls on the whole party, more often below half; Moonlight heals her below half, at
-- most every third round of hers.
local mirror = {
  { 10, 10, 10, 10, 2, 6 },   -- yellow
  { 2, 10, 10, 10, 10, 6 },   -- green
  { 10, 10, 10, 2, 10, 6 },   -- blue
  { 10, 2, 10, 10, 10, 6 },   -- red
  { 10, 10, 10, 10, 10, 2 },  -- silver
  { 10, 10, 2, 10, 10, 6 },   -- purple
}
local utsu_moves = { moonbeam = 319, shattered_moon = 326, glint = 327, moonlight = 328 } -- a beam: and its stone
local FIRST_MOON = 74 -- the part of her model with the first of the mirror's six moons (build_guardians.py)
local utsu = {}
patch.enemy(files.battle.epevent, id.utsusemi, {
  copy_of = 223,
  model = 303,
  stats = body(2, 0x8A4, pagoda_stats(1, { 0.6, 1.25, 0.9, 0.9, 1.2, 1.1 }, 0.55, 100, 20, 20, 1.4,
    element.silver, mirror[1], 0.45)),
  round_begins = function(self, battle)
    forget(utsu, battle)
    utsu.stone = (utsu.stone or 0) % #mirror + 1
    self.set_elements(mirror[utsu.stone])                          -- Turning Mirror
    for i = 1, #mirror do self.show_part(FIRST_MOON + i - 1, i == utsu.stone) end
  end,
  own_ai = function(self, battle, party, enemies)
    local r = turn(utsu)
    if self.hp_percent() < 50 and r - (utsu.healed or -10) >= 3 then
      utsu.healed = r
      return move(utsu_moves.moonlight, target.self())
    end
    if chance(21) then return move(utsu_moves.glint, best_caster()) end
    if chance(21) or (self.hp_percent() < 50 and chance(31)) then
      return move(utsu_moves.shattered_moon, target.random_party())
    end
    return move(utsu_moves.moonbeam + (utsu.stone or 1), target.random_party())
  end,
})

-- Gold II: Hayate, the Tengu Lord, and two crow tengu, in bodies and with moves of their own (files/bchara/
-- mg304.mld and mg305.mld, tables/guardians.lua). A round that begins with both crows standing finds him in the
-- middle of a whirlwind, which shields him (every rating far down): the party sees it as it chooses. When one falls
-- he blows his conch, and another comes. He makes no move two rounds running, so there is a round between two
-- calls. Gale Fan falls on the whole party and may confuse; Falling Star is for the hardest hitter, Wind Scythe for
-- the best caster. Weak to red, resists blue. He pays for his crows, who pay nothing however many he calls.
local hayate_moves = { gale_fan = 329, crow_call = 330, wind_scythe = 331, falling_star = 332, feather_dart = 333 }
local hayate_open = { 10, 15, 10, 4, 10, 10 }
local hayate_shielded = { 4, 6, 4, 2, 4, 4 }
local WIND = 88 -- the part of his model that is the whirlwind round him (build_guardians.py)
local hayate = {}
patch.enemy(files.battle.epevent, id.hayate, {
  copy_of = 193,
  model = 304,
  stats = body(2, 0x845, pagoda_stats(2, { 1.0, 1.1, 1.0, 1.0, 1.0, 1.0 }, 0.35, 100, 15, 15, 0.8,
    element.blue, hayate_open, 0.6)),
  round_begins = function(self, battle, party, enemies)
    hayate.moved = self.used_move_this_round()
    local shielded = enemies.count_is(3)
    self.set_elements(shielded and hayate_shielded or hayate_open)
    self.show_part(WIND, shielded)
  end,
  own_ai = function(self, battle, party, enemies)
    if hayate.moved or self.used_move_this_round() then return attack(target.random_party()) end
    if not enemies.count_is(3) and battle.room_to_summon() and (self.is_last_enemy() or chance(61)) then
      return move(hayate_moves.crow_call, target.self())
    end
    if chance(41) then return move(hayate_moves.gale_fan, target.random_party()) end
    if chance(41) then return move(hayate_moves.falling_star, hardest_hitter()) end
    if chance(51) then return move(hayate_moves.wind_scythe, best_caster()) end
    return attack(target.party_least_hp())
  end,
})

patch.enemy(files.battle.epevent, id.crow, {
  copy_of = 248,
  model = 305,
  stats = body(1, 0x865, pagoda_stats(2, { 0.8, 0.7, 0.8, 0.8, 0.8, 1.2 }, 0.1, 100, 20, 20, 0.8,
    element.blue, { 10, 13, 10, 6, 10, 10 }, 0), true),
  own_ai = function(self, battle, party, enemies)
    if chance(31) then return move(hayate_moves.feather_dart, target.random_party()) end
    if chance(21) then return guard() end
    return attack(target.random_party())
  end,
})

-- Silver II: Shirasagi, the Snow Heron, in a body and with moves of her own (files/bchara/mg306.mld,
-- tables/guardians.lua). Her fight goes by threes. First the Lullaby, on one who is awake: a halo of snow
-- crystals stands behind her head as the round begins, so the party knows, and silence stops the song. In the
-- next round she leaves the sleeper be, which is the party's time to bring a cure. In the third Frozen Dream
-- falls on one who still sleeps; if nobody does, Frost Wing falls on them all. Below half she spends the second
-- round on a Moon Feather, which heals her: she has three, and they can be counted on her back. Weak to red,
-- resists purple.
local shira_moves = { lullaby = 334, frost_wing = 335, frozen_dream = 336, moon_feather = 337 }
local ASLEEP = 0x400
local MOON_FEATHERS = 3
local FIRST_FEATHER = 86 -- the part of her model with the first of the three (build_guardians.py)
local HALO = 89 -- and the halo
local can_be_silenced = { [2] = 0, [3] = 0, [6] = 10 } -- no_quick_end, and silence, whatever Diatrima is to it
local shira = {}
patch.enemy(files.battle.epevent, id.shirasagi, {
  copy_of = 137,
  model = 306,
  stats = body(2, 0x845, pagoda_stats(2, { 1.25, 1.1, 1.0, 1.0, 1.1, 1.15 }, 0.5, 100, 20, 20, 0.95,
    element.purple, { 10, 15, 4, 10, 10, 10 }), false, can_be_silenced),
  round_begins = function(self, battle)
    forget(shira, battle)
    for i = 1, MOON_FEATHERS do self.show_part(FIRST_FEATHER + i - 1, i > (shira.spent or 0)) end
    self.show_part(HALO, (shira.turn or 0) % 3 == 0 and not self.has_status(0x200))
  end,
  own_ai = function(self, battle, party, enemies)
    local step = turn(shira) % 3
    if step == 1 and not self.has_status(0x200) then
      return move(shira_moves.lullaby, target.random_party_without_status(ASLEEP))
    end
    if step == 2 and self.hp_percent() < 50 and (shira.spent or 0) < MOON_FEATHERS then
      shira.spent = (shira.spent or 0) + 1                         -- even if sleep stops her now
      return move(shira_moves.moon_feather, target.self())
    end
    if step == 0 then
      if party.count_with_status(ASLEEP) > 0 then
        return move(shira_moves.frozen_dream, target.random_party_with_status(ASLEEP))
      end
      return move(shira_moves.frost_wing, target.random_party())
    end
    return attack(target.random_party_without_status(ASLEEP))
  end,
})

-- Gold III: Raikirin, Herald of Kinryu, in a body and with moves of his own (files/bchara/mg307.mld,
-- tables/guardians.lua). Gathering Storm is his wind-up: his horn catches a bolt and holds it, for all to see as
-- they choose, and Heaven's Lance goes through one of them with it. Twin Hoof is for the one with the fewest HP.
-- Below half he spends a round on the Storm Mantle, once: from then on yellow all but passes him by, green cuts
-- deep, he hits harder, the lance comes far more often, and Thunder Gallop goes over the whole party.
local rai_moves = { gathering_storm = 338, heavens_lance = 339, twin_hoof = 340, storm_mantle = 341,
  thunder_gallop = 342 }
local MANTLE = 81 -- the part of his model that is the storm on his back (build_guardians.py)
local CHARGE = 82 -- and what his horn has caught
local rai = {}
patch.enemy(files.battle.epevent, id.raikirin, {
  copy_of = 128,
  model = 307,
  stats = body(2, 0x845, pagoda_stats(3, { 1.2, 1.0, 1.15, 1.1, 1.0, 0.95 }, 0.5, 100, 10, 15, 1.0,
    element.yellow, { 12, 10, 10, 10, 5, 10 })),
  round_begins = function(self, battle)
    forget(rai, battle)
    bell(rai, self)
    -- it is on him once it is made: sleep can stop it, and a live battle may only make it after the bell
    rai.mantle = rai.mantle or ((rai.wraps or rai.late) and rai.made)
    rai.wraps, rai.late = false, rai.wraps
    if rai.mantle then self.set_elements(17, 10, 10, 10, 1, 10) end
    self.show_part(MANTLE, rai.mantle and true or false)
    self.show_part(CHARGE, rai.wound and rai.made and true or false)
  end,
  own_ai = function(self, battle, party, enemies)
    local now, moved = wound_up(rai, self)
    if moved then return attack(target.random_party()) end
    rai.moves = true
    if now then return move(rai_moves.heavens_lance, target.random_party()) end
    if self.hp_percent() < 50 and not rai.mantle then
      rai.wraps = true
      return move(rai_moves.storm_mantle, target.self())
    end
    if (rai.mantle and chance(41)) or chance(21) then
      rai.winds = true
      return move(rai_moves.gathering_storm, target.self())
    end
    if rai.mantle and chance(61) then return move(rai_moves.thunder_gallop, target.random_party()) end
    if chance(61) then return move(rai_moves.twin_hoof, target.party_least_hp()) end
    rai.moves = false
    return attack(target.random_party())
  end,
})

-- Silver III: Kiri-orochi, Herald of Ginryu, and two mist shades, in bodies and with moves of their own
-- (files/bchara/mg308.mld and mg309.mld, tables/guardians.lua). None of them leaves its place: they bite from
-- where they are. While both shades stand, Breath of Three goes over the whole party. The third round that begins
-- with one of them missing finds mist at his jaws, for all to see as they choose, and he calls one back; once he is
-- alone, the first does. He never calls two rounds running. Mist Balm heals him at half his HP or less, else a
-- shade that is, and not two rounds running either; Crushing Coil is for the one who strikes hardest. He pays for
-- his shades, who pay nothing however many he calls. Weak to yellow, resists silver.
local kiri_moves = {
  mist_call = 343, mist_balm = 344, breath_of_three = 345, crushing_coil = 346, hushing_mist = 347,
}
local MIST = 74 -- the part of his model that is the mist at his jaws (build_guardians.py)
local kiri = {}
patch.enemy(files.battle.epevent, id.kiri, {
  copy_of = 147,
  model = 308,
  stats = body(2, 0x8A4, pagoda_stats(3, { 1.0, 1.2, 0.9, 0.95, 1.2, 1.0 }, 0.4, 100, 20, 15, 1.0,
    element.silver, { 10, 10, 10, 10, 15, 4 }, 0.65)),
  round_begins = function(self, battle, party, enemies)
    forget(kiri, battle)
    kiri.called, kiri.calls = kiri.calls, false                    -- in the round before, and in this one
    kiri.healed, kiri.heals = kiri.heals, false
    if kiri.called or enemies.count_is(3) then kiri.misses = 0 end
    if not enemies.count_is(3) then kiri.misses = (kiri.misses or 0) + 1 end
    kiri.will_call = not kiri.called and ((kiri.misses or 0) >= 3 or self.is_last_enemy())
    self.show_part(MIST, kiri.will_call)
  end,
  own_ai = function(self, battle, party, enemies)
    if kiri.will_call and battle.room_to_summon() then
      kiri.will_call, kiri.calls = false, true
      return move(kiri_moves.mist_call, target.self())
    end
    if not (kiri.healed or kiri.heals) then
      if self.hp_percent() <= 50 then
        if chance(51) then
          kiri.heals = true
          return move(kiri_moves.mist_balm, target.self())
        end
      elseif enemies.any_hp_at_most(1/2) and chance(51) then
        kiri.heals = true
        return move(kiri_moves.mist_balm, target.enemy_least_hp()) -- a shade: it has the fewest HP
      end
    end
    if enemies.count_is(3) and chance(31) then return move(kiri_moves.breath_of_three, target.random_party()) end
    if chance(41) then return move(kiri_moves.crushing_coil, hardest_hitter()) end
    if chance(21) then return guard() end
    return attack(target.random_party())
  end,
})

patch.enemy(files.battle.epevent, id.shade, {
  copy_of = 100,
  model = 309,
  stats = body(1, 0x8A4, pagoda_stats(3, { 0.85, 0.8, 0.8, 0.85, 0.9, 1.25 }, 0.1, 100, 25, 25, 0.8,
    element.silver, { 10, 10, 10, 10, 13, 6 }, 0), true),
  own_ai = function(self, battle, party, enemies)
    if chance(31) then return move(kiri_moves.hushing_mist, best_caster()) end
    if chance(21) then return guard() end
    return attack(target.party_least_hp())
  end,
})

-- The summit: Kinryu and Ginryu, in bodies of their own (files/bchara/mg300.mld and mg301.mld,
-- made by tools/mods/twin_dragon_pagoda/build_twins.py) and with moves of their own, which no
-- other enemy makes (tables/twin_dragons.lua; what each looks like is in effects/bchara). They
-- take up three squares by three, stay on theirs until they strike by hand, and can dodge (the
-- flags of docs/modding/models.md, "What it may do on the board"). From Horsid they keep the voice
-- and the fight's music.
--
-- Kinryu strikes hard, and breathes on the whole party every third turn. Ginryu is quicker and
-- lighter: with one of the two at half its HP or less it heals the weaker, never two turns running,
-- and once in the fight it calls a fallen Kinryu back, two of its turns after he fell (the turn
-- between is on guard: the warning) and with part of his HP (summons_hp). So who falls first is the
-- party's choice: Ginryu, whose balm then ends, or Kinryu, who has to be beaten twice. The one left
-- for good rages. Both act every round, so each has less than a lone boss's strength and HP. Kinryu
-- can fall twice and pays nothing; Ginryu pays for both. Their defences are a story boss's of their
-- level (Galcian, Ramirez), and the whole fight is about a quarter longer and harder than one of those
-- (docs/twin-dragon-pagoda.md, "Notes (version 27)").
local twin_moves = {
  golden_breath = 309, golden_fang = 310, moonlight_breath = 311, silver_fang = 312,
  moonlit_balm = 313, call_of_the_twin = 314, twin_thunder = 315,
}

local function dragon(numbers) return body(3, 0x865, numbers) end

local kin = {}
patch.enemy(files.battle.epevent, id.kinryu, {
  copy_of = 150,
  model = 300,
  stats = dragon(pagoda_stats(4, { 1.25, 1.05, 1.15, 0.95, 0.86, 0.85 }, 0.42, 100, 10, 10, 0.75,
    element.yellow, { 13, 10, 10, 10, 7, 10 }, 0)),
  round_begins = function(self, battle) forget(kin, battle) end,
  own_ai = function(self, battle, party, enemies)
    local r = turn(kin)
    if self.is_last_enemy() then
      if r % 2 == 0 then return move(twin_moves.twin_thunder, target.random_party()) end
      return move(twin_moves.golden_fang, hardest_hitter())
    end
    if r % 3 == 0 then return move(twin_moves.golden_breath, target.random_party()) end
    if chance(41) then return move(twin_moves.golden_fang, target.random_party_without_status(0x1000)) end
    return attack(target.party_most_hp())
  end,
})

-- Whether Ginryu's call was made, or she fell asleep before it: he stands beside her then, or, if
-- he fell again at once, she has made a move this round. That says nothing when she had already
-- made one as she chose to call, which only a live battle allows.
local gin = {}
local function hears_whether_he_came(self)
  if gin.calls and (not self.is_last_enemy() or (gin.calls == "her only move" and self.used_move_this_round())) then
    gin.calls, gin.called = nil, true
  end
end

patch.enemy(files.battle.epevent, id.ginryu, {
  copy_of = 150,
  model = 301,
  stats = dragon(pagoda_stats(4, { 0.9, 1.15, 1.0, 0.86, 0.95, 1.3 }, 0.37, 100, 25, 25, 0.7,
    element.silver, { 10, 10, 10, 10, 13, 7 }, 1.05)),
  round_begins = function(self, battle)
    forget(gin, battle)
    hears_whether_he_came(self)
  end,
  own_ai = function(self, battle, party, enemies)
    local r = turn(gin)
    hears_whether_he_came(self)
    if self.is_last_enemy() then
      gin.alone = gin.alone or r
      if not gin.called and r == gin.alone + 1 then return guard() end -- she draws breath for the call
      if not gin.called and r >= gin.alone + 2 and battle.room_to_summon() then
        gin.calls = self.used_move_this_round() and "after another" or "her only move"
        return move(twin_moves.call_of_the_twin, target.self())
      end
      if gin.called and r % 2 == 0 then return move(twin_moves.moonlight_breath, target.random_party()) end
      return move(twin_moves.silver_fang, target.party_least_hp())
    end
    if enemies.any_hp_at_most(1/2) and r > (gin.healed or 0) + 1 and chance(51) then
      gin.healed = r
      return move(twin_moves.moonlit_balm, target.enemy_least_hp())
    end
    if chance(41) then return move(twin_moves.silver_fang, target.random_party_without_status(0x1000)) end
    if chance(21) then return move(twin_moves.moonlight_breath, target.random_party()) end
    return attack(target.party_least_hp())
  end,
})
