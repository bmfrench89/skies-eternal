-- The Crewless Ship's fights (docs/crewless-ship.md): six of a ghost ship's crew, each hiding in a town with one of its
-- lanterns, on story battle rows 256 and up, which the disc does not have. Every enemy here is a copy (copy_of) under
-- an id battle/epevent does not use, so no battle of the game changes. Their bodies, motions and moves are the mod's own
-- (model = N, docs/modding/models.md); what they still have of the enemy they are copied from is the voice, the music of the
-- fight, and whatever is not written here:
--
--   fight            row  id  source             what it does here
--   Cinder Moll      256  25  218, Anita (her     Light the Fuse, then Long Fuse on the whole party, sooner
--                             voice alone)        again below half; Powder Toss on the hardest hitter
--   Mossy Teague     257  26  208, Barta          Yesterday's Stew over all, Second Helping for himself,
--                                                 Hot Ladle on the best caster
--   High Ansa        258  27  178, Tara, and two  Eight Bells when a crow is missing; Sunglint on the best
--                         28  crows (248)         caster
--   Doc Hale         259  29  228, Simon          Bedside Manner, then The Operation on who still sleeps, or
--                                                 Cold Compress on all when nobody does
--   Copper Voss      260  30  193, Daikokuya      Overdrive, harder with each of three lamps; then Full Steam
--                                                 on all, and a round to cool down
--   Mother Hush      261  31  188, Pura           Not a Word on the best caster, Quiet Mending below three
--                                                 fifths, Dead Reckoning on all
--   Captain          262  33  114, Simon, and two  Lantern Blade in the colour his sword burns with, which
--     Blackwick           34  deckhands (248)     changes every other round, and his weak point with it; All
--                                                 Hands when a deckhand is missing; below half Last Light on
--                                                 all, a round after his light dims
--
-- Numbers are worked out as the battle loads ("Stats that follow the story"): from the party's level, never below 36 and
-- one more for each lantern already won, so the six can be hunted in any order.

-- Whose lantern is won: 0xC40 Moll, then Teague, Ansa, Hale, Voss and Hush (events/add).
local FIRST_LANTERN, CREW = 0xC40, 6
local LOWEST = 36
-- Set in a save by hand, never by the mod: the fights then stay at their own level however strong the party is, so that one
-- can be tried with levels to spare.
local PRACTICE = 0xC7F

local function lanterns(game)
  local n = 0
  for i = 0, CREW - 1 do n = n + game.flag(FIRST_LANTERN + i) end
  return n
end

-- A boss's HP by level: straight lines between these points. It rises more gently than the Six-Moon Ring's from level 36 on,
-- for these fights were to last about as long for a strong party as for a weak one.
local boss_hp = { { 30, 10500 }, { 35, 14500 }, { 36, 16000 }, { 41, 19800 }, { 60, 28000 } }

local function boss_hp_at(level)
  local i = 2
  while i < #boss_hp and level > boss_hp[i][1] do i = i + 1 end
  local a, b = boss_hp[i - 1], boss_hp[i]
  return a[2] + (b[2] - a[2]) * (level - a[1]) / (b[1] - a[1])
end

local function whole(x)
  return math.floor(x + 0.5)
end

-- One of the crew. lean: the leaning on each line (attack, will, vigor, defense, magic defense, quick); share: the part of
-- a boss of the level's HP and rewards (`pays` = false: no rewards); hit, dodge and agile are numbers; colour and elements the Moon Stone and the ratings
-- (green, red, purple, blue, yellow, silver; 10 normal, lower resists, higher is weak); flags what it may do on the board
-- (docs/modding/models.md, "What it may do on the board"); above, levels more than the crew.
local function sailor(one)
  return function(game)
    local level = LOWEST + lanterns(game) + (one.above or 0)
    if game.flag(PRACTICE) == 0 then level = math.max(level, math.min(99, game.party_level() + (one.above or 0))) end
    local function line(base, k) return whole(base * one.lean[k]) end
    local pays = one.pays == false and 0 or one.share
    return {
      width = 1, height = 1, flags = one.flags,
      element = one.colour,
      elements = one.elements,
      statuses = { [2] = 0, [3] = 0 },          -- never killed (Eternum) or turned to stone outright
      hp = whole(boss_hp_at(level) * one.share),
      exp = math.min(65535, whole(2.7 * level * level * 1.4 * pays)),
      gold = math.min(65535, whole(30 * level * 1.8 * pays)),
      stats = { level, line(3.4 * level + 12, 2), line(3.5 * level + 10, 3), one.agile, line(4 * level + 25, 6) },
      derived = { line(12 * level + 30, 1), line(9.5 * level + 20, 4), line(9.5 * level + 20, 5), one.hit, one.dodge },
      drops = { { chance = -1, count = -1, item = -1 }, { chance = -1, count = -1, item = -1 } },
    }
  end
end

local id = { moll = 25, teague = 26, ansa = 27, crow = 28, hale = 29, voss = 30, hush = 31,
  blackwick = 33, deckhand = 34 }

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

patch.event_battles(files.battle.epevent, {
  [256] = row({ { kind = id.moll, x = 5, y = 2 } }),
  [257] = row({ { kind = id.teague, x = 5, y = 2 } }),
  [258] = row({
    { kind = id.ansa, x = 5, y = 2 },
    { kind = id.crow, x = 2, y = 3 },
    { kind = id.crow, x = 8, y = 3 },
  }, { summons_fill_fallen = true }),
  [259] = row({ { kind = id.hale, x = 5, y = 2 } }),
  [260] = row({ { kind = id.voss, x = 5, y = 2 } }),
  [261] = row({ { kind = id.hush, x = 5, y = 2 } }),
  [262] = row({
    { kind = id.blackwick, x = 5, y = 2 },
    { kind = id.deckhand, x = 2, y = 3 },
    { kind = id.deckhand, x = 8, y = 3 },
  }, { summons_fill_fallen = true }),
})

-- What an enemy remembers from one of its turns to the next, and a blow that is announced: as the Twin Dragon Pagoda's
-- fights do it, whose enemies.lua says why each of these is as it is. round_begins calls forget() and bell(), after which
-- memory.made says whether a move was made in the round before. own_ai asks moved(): whether it has made or chosen one since
-- the bell, for it makes one a round at the most (in a live battle it may be asked more often); does() is a move() that
-- moved() hears of. Whoever winds up asks wound_up(), whether the blow comes now, and sets memory.winds as it chooses the
-- wind-up.
local function turn(memory)
  memory.turn = (memory.turn or 0) + 1
  return memory.turn
end

local function forget(memory, battle)
  if battle.round_is(1) then
    for key in pairs(memory) do memory[key] = nil end
  end
end

local function bell(memory, self)
  memory.made = self.used_move_this_round()
  memory.wound = memory.winds or (memory.wound and memory.made)
  memory.winds, memory.moves = false, false
end

local function moved(memory, self)
  return memory.moves or (self.used_move_this_round() and not memory.made)
end

local function does(memory, what, whom)
  memory.moves = true
  return move(what, whom)
end

local function wound_up(memory, self)
  local now, busy = memory.wound and memory.made, moved(memory, self)
  if now or not busy then memory.wound = false end
  return now, busy
end

-- target.party_best_magic() compares attack: the API names the disc's two pickers the wrong way round.
local hardest_hitter = target.party_best_magic
local best_caster = target.party_best_attack

-- Cinder Moll, the gunner, with the red lantern. She lights the long fuse in one round, and in the next it burns the whole
-- party: about a third of its HP, half that from one on guard. The fuse hisses and sparks on her gun from the one to the
-- other, so the party can see it as it chooses; sleep or confusion puts it out. She does it every fourth round, and every
-- other one below half. Weak to blue, resists red.
local moll_moves = { light_the_fuse = 348, long_fuse = 349, powder_toss = 350 }
local SPARK = 82 -- the part of her model that is the lit end of the fuse (build_crew.py)
local moll = {}
patch.enemy(files.battle.epevent, id.moll, {
  copy_of = 218,
  model = 310,
  stats = sailor { share = 0.8, lean = { 1.05, 1.05, 1.0, 1.0, 1.0, 1.05 }, hit = 100, dodge = 15, agile = 20,
    colour = element.red, elements = { 10, 4, 10, 15, 10, 10 }, flags = 0x8A4 },
  round_begins = function(self, battle)
    forget(moll, battle)
    bell(moll, self)
    self.show_part(SPARK, moll.wound and moll.made and true or false)
  end,
  own_ai = function(self, battle, party, enemies)
    local r = turn(moll)
    local now, busy = wound_up(moll, self)
    if busy then return attack(target.random_party()) end
    if now then
      self.show_part(SPARK, false)              -- the scene has a fuse of its own, which burns down
      return does(moll, moll_moves.long_fuse, target.random_party())
    end
    local every = 4
    if self.hp_percent() < 50 then every = 2 end
    if r - (moll.lit or -10) >= every then
      moll.lit, moll.winds = r, true
      return does(moll, moll_moves.light_the_fuse, target.self())
    end
    if chance(51) then return does(moll, moll_moves.powder_toss, hardest_hitter()) end
    return attack(target.random_party())
  end,
})

-- Mossy Teague, the cook, with the green lantern. Yesterday's Stew goes over the whole party in his second round and then
-- every fifth, every fourth below half: a light blow, and one in two or so is poisoned. Below three fifths of his HP he has
-- a Second Helping himself, three in a fight at the most and never within four rounds of the last, so blows in between tell.
-- Heavy and slow; weak to purple, resists green.
local teague_moves = { stew = 351, hot_ladle = 352, second_helping = 353 }
local teague = {}
patch.enemy(files.battle.epevent, id.teague, {
  copy_of = 208,
  model = 311,
  stats = sailor { share = 0.72, lean = { 1.1, 0.95, 1.1, 1.1, 0.9, 0.85 }, hit = 100, dodge = 8, agile = 10,
    colour = element.green, elements = { 4, 10, 15, 10, 10, 10 }, flags = 0x8A4 },
  round_begins = function(self, battle)
    forget(teague, battle)
    bell(teague, self)
  end,
  own_ai = function(self, battle, party, enemies)
    if moved(teague, self) then return attack(target.random_party()) end
    local r = turn(teague)
    if self.hp_percent() < 60 and (teague.helpings or 0) < 3 and r - (teague.ate or -10) >= 4 then
      teague.ate, teague.helpings = r, (teague.helpings or 0) + 1
      return does(teague, teague_moves.second_helping, target.self())
    end
    local every = 5
    if self.hp_percent() < 50 then every = 4 end
    if r >= 2 and r - (teague.served or -10) >= every then
      teague.served = r
      return does(teague, teague_moves.stew, target.random_party())
    end
    if chance(51) then return does(teague, teague_moves.hot_ladle, best_caster()) end
    return attack(target.random_party())
  end,
})

-- High Ansa, the lookout, with the blue lantern, and the ship's two crows. When one falls she may ring Eight Bells, and
-- another comes; when both are down she does it at once, but never two rounds running, so there is a round to rush her in.
-- Sunglint, from her spyglass, is for the best caster, and never comes in the round after another move. She is quick and
-- hard to hit, and has less HP than the others. Weak to yellow, resists blue. The crows pay nothing, however many she calls.
local ansa_moves = { eight_bells = 354, sunglint = 355 }
local ansa = {}
patch.enemy(files.battle.epevent, id.ansa, {
  copy_of = 178,
  model = 312,
  stats = sailor { share = 0.38, lean = { 1.15, 1.05, 0.95, 0.95, 1.05, 1.2 }, hit = 110, dodge = 22, agile = 28,
    colour = element.blue, elements = { 10, 10, 10, 4, 15, 10 }, flags = 0x8A4 },
  round_begins = function(self, battle)
    forget(ansa, battle)
    bell(ansa, self)
    ansa.rung = ansa.made and ansa.rings        -- her last move, if she made it, was Eight Bells
  end,
  own_ai = function(self, battle, party, enemies)
    if moved(ansa, self) then return attack(target.random_party()) end
    if not ansa.rung and not enemies.count_is(3) and battle.room_to_summon()
      and (self.is_last_enemy() or (not ansa.made and chance(31))) then
      ansa.rings = true
      return does(ansa, ansa_moves.eight_bells, target.self())
    end
    if not ansa.made and chance(71) then
      ansa.rings = false
      return does(ansa, ansa_moves.sunglint, best_caster())
    end
    return attack(target.random_party())
  end,
})

patch.enemy(files.battle.epevent, id.crow, {
  copy_of = 248,
  model = 313,
  stats = sailor { share = 0.08, pays = false, lean = { 1.0, 0.7, 0.8, 0.8, 0.8, 1.2 }, hit = 100, dodge = 20, agile = 25,
    colour = element.blue, elements = { 10, 10, 10, 6, 13, 10 }, flags = 0x865 },
  own_ai = function(self, battle, party, enemies)
    if chance(21) then return guard() end
    return attack(target.random_party())
  end,
})

-- Doc Hale, the surgeon, with the purple lantern. His rounds go by threes, by twos below half: Bedside Manner on one who is
-- awake, and in the round after it The Operation, a blow that takes most of the HP of whoever still sleeps. A cure, or a
-- blow of the party's own, wakes the patient in time; then he opens his bag for all of them instead, which is far weaker.
-- Weak to red, resists purple.
local hale_moves = { bedside_manner = 356, the_operation = 357, cold_compress = 358 }
local ASLEEP, SILENT = 0x400, 0x200
local hale = {}
patch.enemy(files.battle.epevent, id.hale, {
  copy_of = 228,
  model = 314,
  stats = sailor { share = 0.8, lean = { 0.95, 1.15, 0.95, 0.95, 1.1, 1.0 }, hit = 100, dodge = 12, agile = 18,
    colour = element.purple, elements = { 10, 15, 4, 10, 10, 10 }, flags = 0x8A4 },
  round_begins = function(self, battle)
    forget(hale, battle)
    bell(hale, self)
  end,
  own_ai = function(self, battle, party, enemies)
    if moved(hale, self) then return attack(target.random_party_without_status(ASLEEP)) end
    local r = turn(hale)
    if hale.patient then
      hale.patient = false
      if party.count_with_status(ASLEEP) > 0 then
        return does(hale, hale_moves.the_operation, target.random_party_with_status(ASLEEP))
      end
      return does(hale, hale_moves.cold_compress, target.random_party())
    end
    local every = 3
    if self.hp_percent() < 50 then every = 2 end
    if r - (hale.called or -10) >= every then
      hale.called, hale.patient = r, true
      return does(hale, hale_moves.bedside_manner, target.random_party_without_status(ASLEEP))
    end
    return attack(target.random_party_without_status(ASLEEP))
  end,
})

-- Copper Voss, the engineer, with the yellow lantern. One more lamp burns on his copper hand after each Overdrive, one a
-- round, and each is harder than the last. With all three lit he lets it go: Full Steam, on the whole party. Then the hand
-- must cool, and he guards for a round; below two fifths of his HP he no longer waits for it. The lamps are there to be read
-- as the party chooses, and a blow he was kept from neither lights nor spends one. Weak to green, resists yellow.
local voss_moves = { overdrive = { 359, 360, 361 }, full_steam = 362 }
local LAMP = 80 -- the part of his model that is the first of the three lit lamps (build_crew.py says so)
local voss = {}
patch.enemy(files.battle.epevent, id.voss, {
  copy_of = 193,
  model = 315,
  stats = sailor { share = 0.74, lean = { 1.1, 1.0, 1.1, 1.15, 0.9, 0.9 }, hit = 100, dodge = 8, agile = 12,
    colour = element.yellow, elements = { 15, 10, 10, 10, 4, 10 }, flags = 0x8A4 },
  round_begins = function(self, battle)
    forget(voss, battle)
    bell(voss, self)
    local steamed = voss.made and voss.steams
    if steamed then
      voss.lamps = 0
    elseif voss.made then
      voss.lamps = (voss.lamps or 0) + 1
    end
    voss.rests = steamed and self.hp_percent() >= 40
    for i = 1, 3 do self.show_part(LAMP + i - 1, i <= (voss.lamps or 0)) end
  end,
  own_ai = function(self, battle, party, enemies)
    if voss.rests then return guard() end
    if moved(voss, self) then return attack(target.random_party()) end
    local lamps = voss.lamps or 0
    voss.steams = lamps == 3
    if voss.steams then return does(voss, voss_moves.full_steam, target.random_party()) end
    if lamps == 2 then return does(voss, voss_moves.overdrive[3], hardest_hitter()) end
    return does(voss, voss_moves.overdrive[lamps + 1], target.random_party())
  end,
})

-- Mother Hush, the navigator, with the silver lantern. Not a Word is for the best caster, every third round while that one
-- can still speak, and it often leaves silence. Below three fifths of her HP she takes a round for Quiet Mending, three
-- times at the most and never within four rounds of the last. Dead Reckoning goes over the whole party every fourth round.
-- Weak to silver, and resists nothing.
local hush_moves = { not_a_word = 363, quiet_mending = 364, dead_reckoning = 365 }
local hush = {}
patch.enemy(files.battle.epevent, id.hush, {
  copy_of = 188,
  model = 316,
  stats = sailor { share = 0.8, lean = { 0.95, 1.15, 0.9, 0.95, 1.2, 1.05 }, hit = 105, dodge = 18, agile = 20,
    colour = element.silver, elements = { 10, 10, 10, 10, 10, 15 }, flags = 0x8A4 },
  round_begins = function(self, battle)
    forget(hush, battle)
    bell(hush, self)
  end,
  own_ai = function(self, battle, party, enemies)
    if moved(hush, self) then return attack(target.random_party()) end
    local r = turn(hush)
    if self.hp_percent() < 60 and (hush.mended or 0) < 3 and r - (hush.rested or -10) >= 4 then
      hush.rested, hush.mended = r, (hush.mended or 0) + 1
      return does(hush, hush_moves.quiet_mending, target.self())
    end
    if r >= 2 and r - (hush.reckoned or -10) >= 4 then
      hush.reckoned = r
      return does(hush, hush_moves.dead_reckoning, target.random_party())
    end
    if r - (hush.hushed or -10) >= 3 then
      hush.hushed = r
      if party.count_with_status(SILENT) == 0 then return does(hush, hush_moves.not_a_word, best_caster()) end
      return does(hush, hush_moves.not_a_word, target.random_party_without_status(SILENT))
    end
    return attack(target.random_party())
  end,
})

-- Captain Blackwick, on the deck of the Long Night. His sword and his lantern burn in one of the six colours, another one
-- every other round, and that says two things to a party that looks as it chooses: what Lantern Blade will strike with, and
-- what he cannot bear, which is what the pirate with that lantern could not. Two deckhands stand with him; All Hands brings
-- a fallen one back, five rounds after the last call at the soonest. Below half the light dims in one round, every fifth, and
-- in the next Last Light breaks over the whole party: guard. Sleep or confusion in between puts it out.
local captain_moves = { lantern_blade = 366, all_hands = 372, the_light_dims = 373, last_light = 374 }
local LIGHTS = 6
-- The parts of his model (build_crew.py says so): the first of six burning blades, and of six lit lanterns
local BLADE = 83
local LANTERN = 89
local bears = {                 -- red, green, blue, purple, yellow, silver
  { 10, 4, 10, 15, 10, 10 }, { 4, 10, 15, 10, 10, 10 }, { 10, 10, 10, 4, 15, 10 },
  { 10, 15, 4, 10, 10, 10 }, { 15, 10, 10, 10, 4, 10 }, { 10, 10, 10, 10, 10, 15 },
}
local captain = {}
patch.enemy(files.battle.epevent, id.blackwick, {
  copy_of = 114,
  model = 317,
  stats = sailor { share = 0.65, above = 1, lean = { 1.05, 1.0, 1.0, 1.0, 1.0, 1.05 }, hit = 110, dodge = 14, agile = 20,
    colour = element.silver, elements = bears[1], flags = 0x8A4 },
  round_begins = function(self, battle)
    forget(captain, battle)
    bell(captain, self)
    captain.round = (captain.round or 0) + 1
    captain.light = math.floor((captain.round - 1) / 2) % LIGHTS + 1
    self.set_elements(table.unpack(bears[captain.light]))
    for i = 1, LIGHTS do
      self.show_part(BLADE + i - 1, i == captain.light)
      self.show_part(LANTERN + i - 1, i == captain.light)
    end
  end,
  own_ai = function(self, battle, party, enemies)
    local r = turn(captain)
    local now, busy = wound_up(captain, self)
    if busy then return attack(target.random_party()) end
    if now then return does(captain, captain_moves.last_light, target.random_party()) end
    if self.hp_percent() < 50 and r - (captain.dimmed or -10) >= 5 then
      captain.dimmed, captain.winds = r, true
      return does(captain, captain_moves.the_light_dims, target.self())
    end
    if not enemies.count_is(3) and battle.room_to_summon() and r - (captain.called or -10) >= 5 then
      captain.called = r
      return does(captain, captain_moves.all_hands, target.self())
    end
    if chance(71) then
      return does(captain, captain_moves.lantern_blade + (captain.light or 1) - 1, hardest_hitter())
    end
    return attack(target.random_party())
  end,
})

patch.enemy(files.battle.epevent, id.deckhand, {
  copy_of = 248,
  model = 318,
  stats = sailor { share = 0.04, pays = false, lean = { 0.75, 0.7, 0.9, 0.9, 0.8, 0.8 }, hit = 95, dodge = 10, agile = 14,
    colour = element.silver, elements = { 10, 10, 10, 10, 10, 13 }, flags = 0x8A4 },
  own_ai = function(self, battle, party, enemies)
    if chance(21) then return guard() end
    return attack(target.random_party())
  end,
})
