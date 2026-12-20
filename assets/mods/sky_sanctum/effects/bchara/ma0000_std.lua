-- Six-Moon Tempest: Vyse's new S-move (magic id 62), the whole battle scene, from our own
-- pieces only (the 32 models of files/beff/d240620000.mlk; docs/new-moves.md part 4 beats,
-- tools/mods/six_moon_tempest/tempest_layout.py numbers, SCENE.md for what every command does).
-- Nothing of the disc's scenes is in this file.
--
-- Space. Every piece is in Vyse's own space (putmodel_minus mode 0, point_light type 0): the
-- origin on the ground where he stands, +Z the way he faces, as MOTION CAMERA's mode 0 reads
-- its paths, so pieces and cameras agree. ranbu_haichi stands him at the world's (0, 0, 30)
-- turned to face -Z: the party's side of the battle board is z 30 and up (rows 6 to 8 of 9
-- cells of 15, cell = (67.5 + z) / 15) and the enemies' rows 1 to 5, z -45 to 15, so the
-- enemy half's middle (row 3, z -22.5, taken as -25) is 55 ahead of him. The target is not
-- moved (the partner's position_24 and scale_30 stay 0). One unit is the game's (Vyse is 18
-- tall). Enemies stand where their cells put them: the line is x -25..25 about that middle.

local ABORT = control.abortable

-- putmodel_minus flags: 0x20000000 + 0x00800000 (the disc's usual) + mode 0 in the low nibble
local ACTOR = 0x20800000 -- mode 0: relative to Vyse (follows his position and facing)

-- the 32 models
local SIGIL, COLUMN, SPARKLE, DUST, FLASH_RING = 5000200, 5000210, 5000220, 5000230, 5000240
local MOON, HALO, BLADE = 5000100, 5000110, 5000300 -- + 0..5, order green red purple blue yellow silver
local FULL_MOON, FULL_HALO, SLASH, SLASH_GLOW = 5000400, 5000401, 5000500, 5000501
local CAM = 5000600 -- + 0..4, one per beat

-- the layout (tempest_layout.py)
local MOON_X = { -30, -18, -6, 6, 18, 30 }
local MOON_Y = { 26, 31.12, 33.68, 33.68, 31.12, 26 } -- an arc over the enemies
local ENEMY_Z = 55
local FULL = { 0, 45, 55 } -- where the six moons become one
local SLASH_PATH = { { -34, 22, 40 }, { 0, 10, 55 }, { 34, 2, 70 } } -- start, middle, end

-- each moon's light colour (point_light target), green red purple blue yellow silver
local MOON_LIGHT = {
  { 0.6, 2.4, 0.8 }, { 2.6, 0.6, 0.6 }, { 1.8, 0.7, 2.6 },
  { 0.7, 1.3, 2.8 }, { 2.6, 2.2, 0.6 }, { 2.2, 2.4, 2.8 },
}

-- sounds: ids of the battle's fixed sound table, taken from the disc's scenes by what they
-- play with (never auditioned; swap here to taste)
local SE_DRAW, SE_CHIME, SE_LAND, SE_CONVERGE = 28, 81, 25, 111
local SE_SLASH, SE_SLASH_TAIL, SE_FINISH = 62, 95, 115

-- the crescent slash leads with its convex edge: a roll of the model's crescent (it is drawn
-- convex-up in the XY plane); the sign of a roll is not traced, flip it if the slash trails
local SLASH_ROLL = -90

local commands = {}
local function add(command) commands[#commands + 1] = command end

local function piece(t) -- a putmodel_minus, abortable, at scale 1 unless told
  t.control = ABORT
  t.initial_vector = t.initial_vector or { 1.0, 1.0, 1.0 }
  add(putmodel_minus(t))
end

local function light(t) -- a point_light, abortable
  t.control = ABORT
  add(point_light(t))
end

local function sound(frame, id)
  add(se_request { control = 0x8000, start = frame, channel = 7, sound = id })
end

local function flash(r, g, b, start, finish, fade_in, fade_out) -- a full-screen colour wash
  add(texscreen { control = ABORT, flags = 0x20200000, start = start, finish = finish,
      fade_in_start = start, fade_in = fade_in, fade_out = fade_out, red = r, green = g, blue = b })
end

local function from_to(a, b, frames) -- the per-frame step of a straight move a -> b
  return { (b[1] - a[1]) / frames, (b[2] - a[2]) / frames, (b[3] - a[3]) / frames }
end

-- ========== staging: all 330 frames ==========

-- Vyse stands on a known mark at the party side's middle, facing the enemy half (heading 180
-- turns him to -Z, as the disc's partner at heading -180 faces back down +Z); he goes back at 326
add(ranbu_haichi { control = ABORT, finish = 326, position = { 0.0, 0.0, 30.0 }, scale = 180.0 })

-- the stage's pieces fade away slowly, the foreground over 220 frames and the backdrop over 160
-- (a fade has no hold: it runs to black, so a slow one keeps the arena faintly visible through
-- the first beats), and come back over 20 frames at 296
add(stage_fade { control = ABORT | 0x8000, action = 220, action_16 = 160, threshold_18 = 296,
    action_1a = 20, threshold_1c = 296, action_1e = 20, flags = 0x4000 })
-- cool silver-blue light on the field from 8 to 296, in over 24 frames, back out over 20
add(stage_light { control = ABORT, start = 8, finish = 296, first_duration = 24, second_duration = 20,
    first_source = { 0.45, 0.65, 1.3 }, second_source = { 0.7, 0.7, 0.9 } })
-- Vyse takes the same silver tint the hit scene gives the enemies (the tint colour is shared by the
-- battle: one colour at a time), up to 0.45 by frame 20, out from 285
add(chara_color { control = ABORT, red = 230, green = 235, blue = 255, limit = 0.45, rate_in = 0.03,
    rate_out = -0.025, in_end = 20, out_start = 285, out_end = 305 })

-- ========== beat 1, the draw (0 to 40) ==========
-- a six-moon sigil wakes under Vyse (to 250), the light climbs from his cutlass, sparkles rise
piece { model = SIGIL, flags = ACTOR, start = 2, finish = 250, active = 2, fade_in = 14, fade_out = 20,
    base = { 0.0, 0.2, 0.0 }, word_delta = { 0.0, 1.5, 0.0 } }
-- the column is gone by 50 (it stands beside the moons camera that cuts in at 40)
-- the column grows from a fifth of its height to full over 36 frames (scale y 0.04 + 0.0267 a frame)
piece { model = COLUMN, flags = ACTOR, start = 8, finish = 50, active = 8, fade_in = 8, fade_out = 12,
    base = { 0.0, 0.0, 0.0 }, initial_vector = { 1.0, 0.04, 1.0 }, vector_delta = { 0.0, 0.0267, 0.0 },
    vector_start = 8, vector_count = 36, word_delta = { 0.0, 4.0, 0.0 } }
for k = 0, 13 do -- 14 sparkles round the column, a new one every 3 frames, each rising 2.2 a frame
  local angle = math.rad(k * 137.5)
  local radius = 7 + (k % 3) * 2
  local start = 6 + 3 * k
  piece { model = SPARKLE, flags = ACTOR, start = start, finish = start + 22, active = start, fade_in = 4,
      fade_out = 10, base = { radius * math.cos(angle), 1 + (k % 4) * 2, radius * math.sin(angle) },
      velocity = { 0.0, 2.2, 0.0 } }
end
light { type = 0, start = 0, finish = 24, first_duration = 12, second_duration = 14, source = { 0.0, 12.0, 6.0 },
    resource_index = 1, target = { 1.4, 2.0, 3.2 }, base_first = 12.0, base_second = 60.0 }
sound(4, SE_DRAW)
add(motion_camera { control = ABORT, model = CAM + 0, flags = 0x8000000, start = 0, finish = 40 })

-- ========== beat 2, six moons rise (40 to 110) ==========
-- one every 12 frames at its arc spot: it rises 14 units over 8 frames and holds until 190,
-- with its halo, a chime and a short light
for i = 0, 5 do
  local x, y = MOON_X[i + 1], MOON_Y[i + 1]
  local start = 40 + 12 * i
  local rise = { x, y - 14, ENEMY_Z }
  piece { model = MOON + i, flags = ACTOR, start = start, finish = 190, active = start, fade_in = 8,
      base = rise, velocity = { 0.0, 1.75, 0.0 }, active_end = start, active_reset = start + 8 }
  piece { model = HALO + i, flags = ACTOR, start = start, finish = 190, active = start, fade_in = 8,
      base = rise, velocity = { 0.0, 1.75, 0.0 }, active_end = start, active_reset = start + 8,
      word_delta = { 0.0, 2.0, 0.0 } }
  light { type = 0, start = start, finish = start + 10, first_duration = 6, second_duration = 12,
      source = { x, y, ENEMY_Z }, resource_index = 1 + (i % 2), target = MOON_LIGHT[i + 1],
      base_first = 10.0, base_second = 50.0 }
  sound(start, SE_CHIME)
end
add(motion_camera { control = ABORT, model = CAM + 1, flags = 0x8000000, start = 40, finish = 110 })

-- ========== beat 3, moonfall (110 to 190) ==========
-- every 12 frames from 112 a crescent blade leaves its moon, falls 14 frames onto the line (on
-- the ground at the moon's x), and a ground flash, sparks and a light of the moon's colour mark
-- where it lands
for i = 0, 5 do
  local x, y = MOON_X[i + 1], MOON_Y[i + 1]
  local drop = 112 + 12 * i
  local land = drop + 14
  piece { model = BLADE + i, flags = ACTOR, start = drop, finish = land, active = drop, fade_in = 3,
      fade_out = 3, base = { x, y, ENEMY_Z }, initial = { 0.0, 0.0, 180.0 }, -- point down
      initial_vector = { 1.6, 1.6, 1.6 }, velocity = { 0.0, -(y - 3) / 14, 0.0 } }
  piece { model = FLASH_RING, flags = ACTOR, start = land, finish = land + 6, active = land, fade_in = 2,
      fade_out = 8, base = { x, 0.3, ENEMY_Z }, initial_vector = { 0.4, 0.4, 0.4 },
      vector_delta = { 0.12, 0.12, 0.12 }, vector_start = land, vector_count = 12 }
  for s = 0, 3 do -- four sparks fly out from the landing
    local angle = math.rad(45 + 90 * s)
    piece { model = SPARKLE, flags = ACTOR, start = land, finish = land + 8, active = land, fade_in = 2,
        fade_out = 8, base = { x, 2.0, ENEMY_Z }, velocity = { 1.4 * math.cos(angle), 1.6, 1.4 * math.sin(angle) } }
  end
  light { type = 0, start = land, finish = land + 2, first_duration = 2, second_duration = 8,
      source = { x, 6.0, ENEMY_Z }, resource_index = 3, target = MOON_LIGHT[i + 1],
      base_first = 8.0, base_second = 40.0 }
  sound(land, SE_LAND)
end
add(motion_camera { control = ABORT, model = CAM + 2, flags = 0x8000000, start = 110, finish = 190 })

-- ========== beat 4, convergence (190 to 240) ==========
-- each moon and halo spirals into the full-moon spot in two straight legs of 24 frames: out to
-- the point a quarter turn round the centre at 0.6 of its distance, then in; they shrink on the
-- way. The silver full moon and its halo grow in from 226.
for i = 0, 5 do
  local x, y = MOON_X[i + 1], MOON_Y[i + 1]
  local from = { x, y, ENEMY_Z }
  local turn = { FULL[1] + 0.6 * (FULL[2] - y), FULL[2] + 0.6 * x, ENEMY_Z } -- (x, y - 45) turned 90 degrees
  local first, second = from_to(from, turn, 24), from_to(turn, FULL, 24)
  for _, model in ipairs { MOON + i, HALO + i } do
    piece { model = model, flags = ACTOR, start = 190, finish = 214, base = from, velocity = first }
    piece { model = model, flags = ACTOR, start = 214, finish = 238, fade_out = 6, base = turn, velocity = second,
        vector_delta = { -0.025, -0.025, -0.025 }, vector_start = 214, vector_count = 24 }
  end
end
piece { model = FULL_MOON, flags = ACTOR, start = 226, finish = 292, active = 226, fade_in = 14, fade_out = 10,
    base = FULL, initial_vector = { 0.5, 0.5, 0.5 }, vector_delta = { 0.025, 0.025, 0.025 },
    vector_start = 226, vector_count = 20, word_delta = { 0.0, 1.0, 0.0 } }
piece { model = FULL_HALO, flags = ACTOR, start = 228, finish = 292, active = 228, fade_in = 14, fade_out = 10,
    base = FULL, initial_vector = { 0.4, 0.4, 0.4 }, vector_delta = { 0.03, 0.03, 0.03 },
    vector_start = 228, vector_count = 20, word_delta = { 0.0, -1.0, 0.0 } }
light { type = 0, start = 196, finish = 232, first_duration = 30, second_duration = 14, source = { 0.0, 45.0, ENEMY_Z },
    resource_index = 1, target = { 2.0, 2.2, 3.0 }, base_first = 20.0, base_second = 90.0 }
sound(192, SE_CONVERGE)
add(motion_camera { control = ABORT, model = CAM + 3, flags = 0x8000000, start = 190, finish = 240 })

-- ========== beat 5, the tempest (240 to 290) ==========
-- a silver crescent and its glow dive through the line in two legs of 18 frames (244 to 280),
-- crossing the middle at 262, where ALLHIT's ring reaches the first target and the screen flashes
for _, model in ipairs { SLASH, SLASH_GLOW } do
  local grow = (model == SLASH_GLOW) and 1.3 or 1.0
  piece { model = model, flags = ACTOR, start = 244, finish = 262, active = 244, fade_in = 4,
      base = SLASH_PATH[1], initial = { 0.0, 0.0, SLASH_ROLL },
      initial_vector = { 0.5 * grow, 0.5 * grow, 0.5 * grow }, velocity = from_to(SLASH_PATH[1], SLASH_PATH[2], 18),
      vector_delta = { 0.0133 * grow, 0.0133 * grow, 0.0133 * grow }, vector_start = 244, vector_count = 36 }
  piece { model = model, flags = ACTOR, start = 262, finish = 280, fade_out = 8,
      base = SLASH_PATH[2], initial = { 0.0, 0.0, SLASH_ROLL },
      initial_vector = { 0.5 * grow + 0.0133 * grow * 18, 0.5 * grow + 0.0133 * grow * 18, 0.5 * grow + 0.0133 * grow * 18 },
      velocity = from_to(SLASH_PATH[2], SLASH_PATH[3], 18),
      vector_delta = { 0.0133 * grow, 0.0133 * grow, 0.0133 * grow }, vector_start = 262, vector_count = 18 }
end
-- the hit: a ring grows from the stage centre at 7 a frame from 258 and selects every enemy it
-- reaches, the first target (55 out) at about 262
add(allhit { control = ABORT, start = 258, rate = 7.0 })
flash(255, 255, 255, 262, 264, 2, 18)
for _, x in ipairs { -20, 0, 20 } do -- the line lights up under the crescent
  piece { model = FLASH_RING, flags = ACTOR, start = 262, finish = 268, active = 262, fade_in = 2, fade_out = 10,
      base = { x, 0.3, ENEMY_Z }, initial_vector = { 0.6, 0.6, 0.6 }, vector_delta = { 0.15, 0.15, 0.15 },
      vector_start = 262, vector_count = 12 }
end
light { type = 0, start = 258, finish = 266, first_duration = 4, second_duration = 16, source = { 0.0, 14.0, ENEMY_Z },
    resource_index = 2, target = { 3.0, 3.0, 3.4 }, base_first = 30.0, base_second = 110.0 }
sound(246, SE_SLASH)
sound(249, SE_SLASH_TAIL)
sound(262, SE_LAND)
sound(266, SE_FINISH)
add(motion_camera { control = ABORT, model = CAM + 4, flags = 0x8000000, start = 240, finish = 290 })

-- ========== beat 6, the finish (290 to 330) ==========
-- moon dust falls over the field (16 motes, a pair every 2 frames from 288), the light comes
-- back (stage_fade at 296, stage_light out by 316, Vyse's tint out by 305), and the battle's own
-- camera takes over at 290 (the disc's all-enemy S-move ends the same way)
for k = 0, 15 do
  local start = 288 + (k % 8) * 2
  piece { model = DUST, flags = ACTOR, start = start, finish = start + 24, active = start, fade_in = 4, fade_out = 10,
      base = { -45 + k * 6 + (k * 7) % 5, 46 + (k % 4) * 4, 35 + (k * 11) % 36 },
      velocity = { 0.15 * ((k % 3) - 1), -1.5, 0.0 } }
end
add(system_camera { control = ABORT | 0x8000, flags = 0x84001000, start = 290, finish = 340, mode = 10 })

return effects {
  patch = files.bchara.ma0000_std,
  scene(move(62))(commands),
}
