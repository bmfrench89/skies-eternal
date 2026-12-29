-- The Crewless Ship's fights (docs/crewless-ship.md): six of a ghost ship's crew, each hiding in a town with one of its
-- lanterns, on story battle rows 256 and up, which the disc does not have. Every enemy here is a copy (copy_of) under
-- an id battle/epevent does not use, so no battle of the game changes. Their bodies, motions and moves are the mod's own
-- (model = N, docs/modding/models.md); what they still have of the enemy they are copied from is the voice, the music of the
-- fight, and whatever is not written here:
--
--   fight            row  id  source             what it does here
--   Cinder Moll      256  25  218, Anita (her     Light the Fuse, then Long Fuse on the whole party, sooner
--                             voice alone)        again below half; Powder Toss on the hardest hitter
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

-- A boss's HP by level (the Six-Moon Ring's curve): straight lines between these points.
local boss_hp = { { 30, 10500 }, { 35, 14500 }, { 38, 19500 }, { 40, 22500 }, { 60, 35000 } }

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
-- a boss of the level's HP and rewards; hit, dodge and agile are numbers; colour and elements the Moon Stone and the ratings
-- (green, red, purple, blue, yellow, silver; 10 normal, lower resists, higher is weak); flags what it may do on the board
-- (docs/modding/models.md, "What it may do on the board").
local function sailor(one)
  return function(game)
    local level = LOWEST + lanterns(game)
    if game.flag(PRACTICE) == 0 then level = math.max(level, math.min(99, game.party_level())) end
    local function line(base, k) return whole(base * one.lean[k]) end
    return {
      width = 1, height = 1, flags = one.flags,
      element = one.colour,
      elements = one.elements,
      statuses = { [2] = 0, [3] = 0 },          -- never killed (Eternum) or turned to stone outright
      hp = whole(boss_hp_at(level) * one.share),
      exp = math.min(65535, whole(2.7 * level * level * 1.4 * one.share)),
      gold = math.min(65535, whole(30 * level * 1.8 * one.share)),
      stats = { level, line(3.4 * level + 12, 2), line(3.5 * level + 10, 3), one.agile, line(4 * level + 25, 6) },
      derived = { line(12 * level + 30, 1), line(9.5 * level + 20, 4), line(9.5 * level + 20, 5), one.hit, one.dodge },
      drops = { { chance = -1, count = -1, item = -1 }, { chance = -1, count = -1, item = -1 } },
    }
  end
end

local id = { moll = 25 }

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
})

-- What an enemy remembers from one of its turns to the next, and a blow that is announced: as the Twin Dragon Pagoda's
-- fights do it, whose enemies.lua says why each of these is as it is. round_begins calls forget() and bell(); own_ai asks
-- wound_up() whether the blow comes now, and whether it has made a move since the bell. It sets memory.winds as it chooses
-- the wind-up, and memory.moves for any move.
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

local function wound_up(memory, self)
  local now = memory.wound and memory.made
  local moved = memory.moves or (self.used_move_this_round() and not memory.made)
  if now or not moved then memory.wound = false end
  return now, moved
end

-- target.party_best_magic() compares attack: the API names the disc's two pickers the wrong way round.
local hardest_hitter = target.party_best_magic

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
    local now, moved = wound_up(moll, self)
    if moved then return attack(target.random_party()) end
    moll.moves = true
    if now then
      self.show_part(SPARK, false)              -- the scene has a fuse of its own, which burns down
      return move(moll_moves.long_fuse, target.random_party())
    end
    local every = 4
    if self.hp_percent() < 50 then every = 2 end
    if r - (moll.lit or -10) >= every then
      moll.lit, moll.winds = r, true
      return move(moll_moves.light_the_fuse, target.self())
    end
    if chance(51) then return move(moll_moves.powder_toss, hardest_hitter()) end
    moll.moves = false
    return attack(target.random_party())
  end,
})
