-- The Dragon Pearl: Aika's S-move (magic id 63), the whole battle scene, 310 frames of our own
-- pieces only (the models and cameras of files/beff/d240630000.mlk, made by
-- tools/mods/dragon_pearl/build.py; docs/new-moves.md part 5, and SCENE.md beside the build
-- script for what happens in each beat). Nothing of the disc's scenes is in this file.
--
-- Space. Every piece is in Aika's own space (putmodel_minus mode 0): the origin on the ground
-- where she stands, +Z the way she faces, as MOTION CAMERA's mode 0 reads its paths.
-- ranbu_haichi stands her at the world's (0, 0, 30) facing the enemies, whose middle is then 55
-- ahead of her (the Six-Moon Tempest's scene has the sums). One unit is the game's.
--
-- Time. Every piece moves by the motion in its own file, a row a frame from the frame its
-- command starts at (phase_step 1), so what happens inside a piece is not in this file: the
-- dragons' flight, the pearl's path and the falling scales are worked out by the build script
-- for exactly these frames. Changing a row below means building the archive again with the same
-- change in pearl_layout.py; the script compares the two.

local ABORT = control.abortable

-- 0x00800000 alone: the effect drawer, relative to Aika, solid parts drawn as solid. The still
-- pieces of light elsewhere add 0x20000000, which puts everything in the see-through pass.
local PIECE = 0x00800000

-- the pieces: model, first frame, last frame, frames of fade in, frames of fade out
local PIECES = {
  { 5001200, 2, 280, 0, 0 }, -- the sigil under her, the two dragons drawn in light
  { 5001400, 4, 278, 16, 20 }, -- the night over the field and the dark lake in it
  { 5001300, 10, 254, 0, 0 }, -- the pearl
  { 5001100, 41, 265, 0, 0 }, -- the gold dragon
  { 5001101, 41, 265, 0, 0 }, -- the silver dragon
  { 5001240, 112, 238, 0, 0 }, -- what they leave along the enemy line: rings, blows, glints
  { 5001310, 250, 281, 0, 0 }, -- the burst
  { 5001230, 252, 309, 0, 0 }, -- gold scales that drift down
  { 5001231, 252, 309, 0, 0 }, -- silver ones
}

-- the cameras, one a beat: model, first frame, last frame
local CAMERAS = {
  { 5001600, 0, 44 }, -- the pearl wakes
  { 5001601, 44, 78 }, -- two dragons rise
  { 5001602, 78, 112 }, -- they wind round the pearl
  { 5001603, 112, 146 }, -- gold comes down on the line, silver behind it
  { 5001604, 146, 183 }, -- and both come back
  { 5001605, 183, 240 }, -- they close into one ring
  { 5001606, 240, 280 }, -- the pearl falls
}

local ENEMY_Z = 55
local HIGH = { 0.0, 40.0, ENEMY_Z } -- where the pearl hangs over the enemies
local GOLD, SILVER, PEARL = { 3.0, 2.2, 0.9 }, { 1.6, 2.1, 3.0 }, { 3.0, 2.8, 2.5 } -- light

-- sounds: ids of the battle's fixed sound table, the ones the Six-Moon Tempest plays (never
-- auditioned; swap here to taste)
local SE_WAKE, SE_CHIME, SE_LAND, SE_WIND = 28, 81, 25, 111
local SE_RUSH, SE_AFTER = 62, 115

local commands = {}
local function add(command) commands[#commands + 1] = command end

local function light(slot, colour, at, start, finish, rise, fall, near, far)
  add(point_light { control = ABORT, type = 0, start = start, finish = finish, first_duration = rise,
      second_duration = fall, source = at, resource_index = slot, target = colour, base_first = near,
      base_second = far })
end

local function sound(frame, id)
  add(se_request { control = 0x8000, start = frame, channel = 7, sound = id })
end

-- ========== staging ==========

-- Aika stands on a known mark at the party side's middle, facing the enemy half; back at 306
add(ranbu_haichi { control = ABORT, finish = 306, position = { 0.0, 0.0, 30.0 }, scale = 180.0 })
-- the stage's pieces are gone at 20, when the night is whole over them (a column left standing
-- would stand in the night), and are there again from 281: with the first picture of the battle's
-- own camera, behind the night as it thins
add(stage_fade { control = ABORT | 0x8000, threshold = 4, action = 16, threshold_14 = 4, action_16 = 16,
    threshold_18 = 281, action_1a = 16, threshold_1c = 281, action_1e = 16, flags = 0x4000 })
-- moonlight on the field from 8 to 276, in over 24 frames, back out over 20
add(stage_light { control = ABORT, start = 8, finish = 276, first_duration = 24, second_duration = 20,
    first_source = { 0.7, 0.8, 1.25 }, second_source = { 0.75, 0.75, 0.9 } })
-- Aika takes the pearl's tint, the one the hit scene gives the enemies (the battle has one tint
-- colour at a time), up to 0.45 by frame 20, out from 266
add(chara_color { control = ABORT, red = 250, green = 240, blue = 225, limit = 0.45, rate_in = 0.03,
    rate_out = -0.025, in_end = 20, out_start = 266, out_end = 286 })

-- ========== the pieces and the cameras ==========

for _, p in ipairs(PIECES) do
  add(putmodel_minus { control = ABORT, model = p[1], flags = PIECE, start = p[2], finish = p[3], active = p[2],
      fade_in = p[4], fade_out = p[5], initial_vector = { 1.0, 1.0, 1.0 }, phase_step = 1.0 })
end
for _, c in ipairs(CAMERAS) do
  add(motion_camera { control = ABORT, model = c[1], flags = 0x8000000, start = c[2], finish = c[3] })
end

-- ========== the pearl's and the dragons' light on Aika and the enemies ==========

light(1, PEARL, { 0.0, 24.0, 6.0 }, 12, 47, 18, 14, 12.0, 60.0) -- over her head
light(2, GOLD, { 12.0, 14.0, 6.0 }, 42, 58, 6, 14, 10.0, 50.0) -- gold rises on her left
light(3, SILVER, { -12.0, 14.0, 6.0 }, 49, 66, 6, 14, 10.0, 50.0) -- silver on her right
light(1, PEARL, HIGH, 66, 236, 16, 8, 16.0, 80.0) -- over the enemies until it falls
for _, start in ipairs { 118, 154 } do -- each dragon sweeps the line twice, silver 5 frames after gold
  light(2, GOLD, { 0.0, 12.0, ENEMY_Z }, start, start + 14, 5, 8, 14.0, 70.0)
  light(3, SILVER, { 0.0, 12.0, ENEMY_Z }, start + 5, start + 19, 5, 8, 14.0, 70.0)
end
light(2, PEARL, { 0.0, 14.0, ENEMY_Z }, 248, 256, 4, 16, 30.0, 110.0) -- the burst

-- ========== sound ==========

sound(4, SE_WAKE)
sound(22, SE_CHIME) -- the pearl
sound(42, SE_RUSH) -- gold rises
sound(50, SE_RUSH) -- silver
sound(80, SE_WIND) -- they wind round the pearl
for _, start in ipairs { 114, 120, 152, 158 } do sound(start, SE_RUSH) end -- gold, silver, gold, silver
for _, at in ipairs { 128, 134, 162, 168 } do sound(at, SE_LAND) end -- each at the line's middle
sound(192, SE_WIND) -- the ring closes
sound(240, SE_RUSH) -- the pearl falls
sound(252, SE_LAND)
sound(256, SE_AFTER)
sound(272, SE_CHIME) -- the scales

-- ========== the hit ==========

-- a ring grows from the stage centre at 7 a frame from 248 and selects every enemy it reaches,
-- the first of them at about 252, where the pearl lands and the screen goes white
add(allhit { control = ABORT, start = 248, rate = 7.0 })
add(texscreen { control = ABORT, flags = 0x20200000, start = 251, finish = 254, fade_in_start = 251, fade_in = 2,
    fade_out = 12, red = 255, green = 250, blue = 238 })

-- the battle's own camera takes over while the scales fall
add(system_camera { control = ABORT | 0x8000, flags = 0x84001000, start = 280, finish = 330, mode = 10 })

return effects {
  patch = files.bchara.ma0010_std,
  scene(move(63))(commands),
}
