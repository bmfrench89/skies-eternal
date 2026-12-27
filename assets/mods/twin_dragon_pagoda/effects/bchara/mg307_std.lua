-- Raikirin's action records: which motion of his model (files/bchara/mg307.mld) plays for each thing
-- the battle asks of a fighter. The disc has no such file: this makes it (docs/modding/models.md,
-- "A new enemy's model"). MOTIONS is the model's list, in its order; tools/mods/twin_dragon_pagoda/
-- build_guardians.py makes both and compares them.
local MOTIONS = { "stand", "tired", "come", "run", "strike", "storm", "lance", "twin", "mantle", "gallop", "guard",
  "hit", "great hit", "dodge", "fall" }

local function motion(name)
  for i, one in ipairs(MOTIONS) do
    if one == name then return i - 1 end
  end
  error("mg307.mld has no motion " .. name)
end

local ONCE = 0x08000000 -- plays once and holds its last frame
local STANDS = 0x00800000 -- goes on for ever: the battle does not wait for its end
local TRAVELS = 0x01000000 -- goes on until it has arrived
local AGAIN = 0x04000000 -- starts over when it is asked for while it plays
local AHEAD = 0x10000000 -- does not turn to his target first
local BIG = 0x00400000 -- two squares wide and deep: the others keep their distance, the cameras too

-- An action: what, which motion, flags, how many frames it blends in from the pose before.
local function act(action, name, flags, blend_in, value)
  return record { action = action, type = 1, slot = "acting", motion = motion(name), flags = flags,
      value = value, speed = blend_in, blend = 1.0 }
end
local function struck(action, name, flags, blend_in)
  return record { action = action, type = 1, slot = "reaction", motion = motion(name), flags = flags,
      speed = blend_in, blend = 1.0 }
end

return actions {
  -- he himself: how far he runs a frame (his strides are made for it: SPEED in raikirin_moves.py), how many degrees
  -- he turns, how high his number stands
  record { action = 0x00, type = 0, slot = "enemy", flags = BIG, speed = 2.3, blend = 9.0, height = 8 },
  record { action = 0x01, type = 1, slot = "entrance", motion = motion("come"), flags = ONCE, blend = 1.0 },
  act(0x02, "stand", STANDS, 8.0),
  act(0x03, "stand", 0, 5.0), -- turning to the one he goes for
  act(0x04, "strike", ONCE, 5.0), -- his attack, beside the one he strikes
  act(0x05, "strike", ONCE, 5.0), -- and from where he stands
  act(0x06, "run", TRAVELS, 5.0),
  act(0x07, "tired", STANDS, 8.0), -- standing, badly hurt
  act(0x08, "strike", ONCE, 5.0), -- a critical one
  record { action = 0x09, type = 1, slot = 11, motion = motion("strike"), flags = ONCE, speed = 4.0, blend = 1.0 },
  record { action = 0x0A, type = 1, slot = 12, motion = motion("strike"), flags = ONCE, speed = 4.0, blend = 1.0 },
  struck(0x0B, "hit", AGAIN | ONCE, 0.0),
  struck(0x0C, "guard", AGAIN | ONCE, 3.0),
  struck(0x0D, "dodge", AGAIN | ONCE, 2.0),
  struck(0x20, "great hit", AGAIN | ONCE, 0.0),
  record { action = 0x0E, type = 1, slot = 13, motion = motion("fall"), flags = ONCE, speed = 6.0, blend = 1.0 },
  -- his own moves, by their numbers in tables/guardians.lua
  act(0x1D, "storm", ONCE | AHEAD, 6.0, 338), -- Gathering Storm
  act(0x1D, "lance", ONCE, 6.0, 339), -- Heaven's Lance
  act(0x1D, "twin", ONCE, 6.0, 340), -- Twin Hoof
  act(0x1D, "mantle", ONCE | AHEAD, 6.0, 341), -- Storm Mantle
  act(0x1D, "gallop", ONCE | AHEAD, 6.0, 342), -- Thunder Gallop
}
