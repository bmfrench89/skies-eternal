-- Utsusemi's action records: which motion of her model (files/bchara/mg303.mld) plays for each thing the
-- battle asks of a fighter. The disc has no such file: this makes it (docs/modding/models.md, "A new
-- enemy's model"). MOTIONS is the model's list, in its order; tools/mods/twin_dragon_pagoda/
-- build_guardians.py makes both and compares them.
local MOTIONS = { "stand", "tired", "come", "ray", "shards", "glint", "moonlight", "hit", "great hit", "dodge",
  "fall" }

local function motion(name)
  for i, one in ipairs(MOTIONS) do
    if one == name then return i - 1 end
  end
  error("mg303.mld has no motion " .. name)
end

local ONCE = 0x08000000 -- plays once and holds its last frame
local STANDS = 0x00800000 -- goes on for ever: the battle does not wait for its end
local AGAIN = 0x04000000 -- starts over when it is asked for while it plays
local AHEAD = 0x10000000 -- does not turn to her target first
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

local all = {
  -- she herself: she floats where she is, so her first number (how far she walks a frame) is never asked for;
  -- then how many degrees she turns, and how high her number stands
  record { action = 0x00, type = 0, slot = "enemy", flags = BIG, speed = 1.0, blend = 7.0, height = 8 },
  record { action = 0x01, type = 1, slot = "entrance", motion = motion("come"), flags = ONCE, blend = 1.0 },
  act(0x02, "stand", STANDS, 10.0),
  act(0x03, "stand", 0, 6.0), -- turning to the one she means
  act(0x04, "glint", ONCE, 6.0), -- an attack: her program makes none, and confusion may
  act(0x05, "glint", ONCE, 6.0),
  act(0x06, "stand", STANDS, 8.0), -- a walk, which her flags don't let her take
  act(0x07, "tired", STANDS, 12.0), -- standing, badly hurt
  act(0x08, "glint", ONCE, 6.0),
  record { action = 0x09, type = 1, slot = 11, motion = motion("glint"), flags = ONCE, speed = 4.0, blend = 1.0 },
  record { action = 0x0A, type = 1, slot = 12, motion = motion("glint"), flags = ONCE, speed = 4.0, blend = 1.0 },
  struck(0x0B, "hit", AGAIN | ONCE, 0.0),
  struck(0x0C, "hit", AGAIN | ONCE, 0.0), -- on guard, which she never is
  struck(0x0D, "dodge", AGAIN | ONCE, 2.0),
  struck(0x20, "great hit", AGAIN | ONCE, 0.0),
  record { action = 0x0E, type = 1, slot = 13, motion = motion("fall"), flags = ONCE, speed = 6.0, blend = 1.0 },
  -- her own moves, by their numbers in tables/guardians.lua
  act(0x1D, "ray", ONCE, 6.0, 320), -- Moonbeam, one for each moon
  act(0x1D, "ray", ONCE, 6.0, 321),
  act(0x1D, "ray", ONCE, 6.0, 322),
  act(0x1D, "ray", ONCE, 6.0, 323),
  act(0x1D, "ray", ONCE, 6.0, 324),
  act(0x1D, "ray", ONCE, 6.0, 325),
  act(0x1D, "shards", ONCE | AHEAD, 6.0, 326), -- Shattered Moon
  act(0x1D, "glint", ONCE, 6.0, 327),
  act(0x1D, "moonlight", ONCE | AHEAD, 6.0, 328),
}

return actions(all)
