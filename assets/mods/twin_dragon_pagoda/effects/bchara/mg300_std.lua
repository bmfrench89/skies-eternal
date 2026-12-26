-- Kinryu's action records: which motion of its model (files/bchara/mg300.mld) plays for each thing
-- the battle asks of a fighter. The disc has no such file: this makes it (docs/modding/models.md,
-- "A new enemy's model"). MOTIONS is the model's list, in its order; tools/mods/twin_dragon_pagoda/
-- build_twins.py makes both and compares them.
local MOTIONS = { "stand", "tired", "come", "fly", "bite", "call", "breathe", "guard", "hit", "great hit",
  "fall", "dodge" }

local function motion(name)
  for i, one in ipairs(MOTIONS) do
    if one == name then return i - 1 end
  end
  error("mg300.mld has no motion " .. name)
end

local ONCE = 0x08000000 -- plays once and holds its last frame
local STANDS = 0x00800000 -- goes on for ever: the battle does not wait for its end
local TRAVELS = 0x01000000 -- goes on until it has arrived
local AGAIN = 0x04000000 -- starts over when it is asked for while it plays
local AHEAD = 0x10000000 -- does not turn to its target first
local BIG = 0x00400000 -- three squares wide and deep: the others keep their distance, the cameras too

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
  -- the dragon itself: how fast it flies, how many degrees it turns a frame, how high its name stands
  record { action = 0x00, type = 0, slot = "enemy", flags = BIG, speed = 1.5, blend = 5.0, height = 10 },
  record { action = 0x01, type = 1, slot = "entrance", motion = motion("come"), flags = ONCE, blend = 1.0 },
  act(0x02, "stand", STANDS, 8.0),
  act(0x03, "stand", 0, 4.0), -- turning to the one it goes for
  act(0x04, "bite", ONCE, 5.0), -- its attack, beside the one it bites
  act(0x05, "bite", ONCE, 5.0), -- and from where it stands
  act(0x06, "fly", TRAVELS, 6.0),
  act(0x07, "tired", STANDS, 8.0), -- standing, badly hurt
  act(0x08, "bite", ONCE, 5.0), -- a critical one
  record { action = 0x09, type = 1, slot = 11, motion = motion("bite"), flags = ONCE, speed = 4.0, blend = 1.0 },
  record { action = 0x0A, type = 1, slot = 12, motion = motion("bite"), flags = ONCE, speed = 4.0, blend = 1.0 },
  struck(0x0B, "hit", AGAIN | ONCE, 0.0),
  struck(0x0C, "guard", AGAIN | ONCE, 3.0),
  struck(0x0D, "dodge", AGAIN | ONCE, 2.0),
  struck(0x20, "great hit", AGAIN | ONCE, 0.0),
  record { action = 0x0E, type = 1, slot = 13, motion = motion("fall"), flags = ONCE, speed = 6.0, blend = 1.0 },
  -- its own moves, by their numbers in tables/twin_dragons.lua
  act(0x1D, "breathe", ONCE | AHEAD, 8.0, 309), -- Golden Breath
  act(0x1D, "bite", ONCE, 5.0, 310), -- Golden Fang
  act(0x1D, "breathe", ONCE | AHEAD, 8.0, 315), -- Twin Thunder
}
