-- Captain Blackwick's action records: which motion of his model (files/bchara/mg317.mld) plays for each thing the
-- battle asks of a fighter. The disc has no such file: this makes it (docs/modding/models.md, "A new enemy's
-- model"). MOTIONS is the model's list, in its order; tools/mods/crewless_ship/build_crew.py makes both and
-- compares them.
local MOTIONS = { "stand", "tired", "come", "cut", "blade", "hands", "dims", "last", "guard", "hit", "great hit",
  "dodge", "fall" }

local function motion(name)
  for i, one in ipairs(MOTIONS) do
    if one == name then return i - 1 end
  end
  error("mg317.mld has no motion " .. name)
end

local ONCE = 0x08000000 -- plays once and holds its last frame
local STANDS = 0x00800000 -- goes on for ever: the battle does not wait for its end
local AGAIN = 0x04000000 -- starts over when it is asked for while it plays
local AHEAD = 0x10000000 -- does not turn to his target first

-- An action: what, which motion, flags, how many frames it blends in from the pose before.
local function act(action, name, flags, blend_in, value)
  return record { action = action, type = 1, slot = "acting", motion = motion(name), flags = flags,
      value = value, speed = blend_in, blend = 1.0 }
end
local function struck(action, name, flags, blend_in)
  return record { action = action, type = 1, slot = "reaction", motion = motion(name), flags = flags,
      speed = blend_in, blend = 1.0 }
end

local records = {
  -- he himself: he cuts from where he is, so his first number (how far he walks a frame) is never asked for;
  -- then how many degrees he turns, and how high his number stands
  record { action = 0x00, type = 0, slot = "enemy", flags = 0, speed = 1.0, blend = 8.0, height = 6 },
  record { action = 0x01, type = 1, slot = "entrance", motion = motion("come"), flags = ONCE, blend = 1.0 },
  act(0x02, "stand", STANDS, 8.0),
  act(0x03, "stand", 0, 6.0), -- turning to the one he means
  act(0x04, "cut", ONCE, 6.0), -- his attack
  act(0x05, "cut", ONCE, 6.0),
  act(0x06, "stand", STANDS, 8.0), -- a walk, which his flags don't let him take
  act(0x07, "tired", STANDS, 12.0), -- standing, badly hurt
  act(0x08, "cut", ONCE, 6.0), -- a critical one
  record { action = 0x09, type = 1, slot = 11, motion = motion("cut"), flags = ONCE, speed = 4.0, blend = 1.0 },
  record { action = 0x0A, type = 1, slot = 12, motion = motion("cut"), flags = ONCE, speed = 4.0, blend = 1.0 },
  struck(0x0B, "hit", AGAIN | ONCE, 0.0),
  struck(0x0C, "guard", AGAIN | ONCE, 3.0),
  struck(0x0D, "dodge", AGAIN | ONCE, 2.0),
  struck(0x20, "great hit", AGAIN | ONCE, 0.0),
  record { action = 0x0E, type = 1, slot = 13, motion = motion("fall"), flags = ONCE, speed = 6.0, blend = 1.0 },
  -- his own moves, by their numbers in tables/crew.lua
  act(0x1D, "hands", ONCE | AHEAD, 6.0, 372), -- All Hands
  act(0x1D, "dims", ONCE | AHEAD, 6.0, 373), -- The Light Dims
  act(0x1D, "last", ONCE | AHEAD, 6.0, 374), -- Last Light
}
-- Lantern Blade: one motion, a move number for each colour (red, green, blue, purple, yellow, silver)
for move = 366, 371 do records[#records + 1] = act(0x1D, "blade", ONCE, 6.0, move) end

return actions(records)
