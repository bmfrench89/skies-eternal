-- Kiri-orochi's scenes: the light, the sound and the moment of the blow of each of his actions. The disc has no
-- such file: this makes it. The motions are in files/bchara/mg308.mld (mg308_std.lua says which action plays
-- which), the pieces of light and the cameras in files/beff/f050001b4.mlk; frames are the motion's, 30 a
-- second. tools/mods/twin_dragon_pagoda/build_guardians.py makes both files and compares these rows with them.

local ABORT = control.abortable

-- 0x00800000 alone: the effect drawer, in his own space, his pieces of light as their files say
local LIGHT = 0x00800000

local commands = {}
local function add(command) commands[#commands + 1] = command end
-- What is gathered since the last one, as the scene of an action.
local function scene_of(key)
  local made = scene(key)(commands)
  commands = {}
  return made
end

-- A piece of light: { its model, its first frame, its last }, each made for that many frames.
local function show(piece)
  add(putmodel_minus { control = ABORT, model = piece[1], flags = LIGHT, start = piece[2], finish = piece[3],
      active = piece[2], initial_vector = { 1.0, 1.0, 1.0 }, phase_step = 1.0 })
end
-- A shot of a camera of its own: { the camera, its first frame, its last }. mode 0 is his own space, 3 that of
-- the one he acts on.
local function film(shot, mode)
  add(motion_camera { control = ABORT, model = shot[1], flags = 0x08000000, start = shot[2], finish = shot[3],
      mode = mode or 0 })
end
local function lamp(slot, at, start, finish, rise, fall, near, far)
  add(point_light { control = ABORT, type = 0, start = start, finish = finish, first_duration = rise,
      second_duration = fall, source = at, resource_index = slot, target = { 1.6, 2.3, 3.2 }, base_first = near,
      base_second = far })
end
-- The stage goes dark round him, and light again.
local function dusk(start, finish)
  add(stage_light { control = ABORT, start = start, finish = finish, first_duration = 16, second_duration = 24,
      first_source = { 0.38, 0.44, 0.60 }, second_source = { 0.44, 0.52, 0.74 } })
end
-- Sounds by their numbers in the battle's fixed table, the ones the two S-moves use (never auditioned).
local WAKE, CHIME, LAND, WIND, RUSH, AFTER = 28, 81, 25, 111, 62, 115
local function sound(frame, id)
  add(se_request { control = 0x8000, start = frame, channel = 7, sound = id })
end
-- The blow lands at a frame of the motion instead of at its end. The turn is still over when the motion is.
local LANDS = 0x20000000
local function blow(frame)
  add(set_command { control = ABORT, options = LANDS, countdown = frame })
end
-- A scene of this file, by its number less 300, on the one he acts on.
local function on_target(frame, number)
  add(call_effect { control = ABORT, first = frame, second = 0x1D, first_14 = number - 300, selector = 3,
      flags = 0x20000000 })
end

local all = {}

-- The mist on his place opens; he stands up out of it by 30, and hisses at 62.
sound(2, WIND)
show { 5002500, 4, 104 }
sound(18, WAKE)
lamp(2, { 0.0, 30.0, 14.0 }, 18, 40, 10, 20, 16.0, 70.0)
sound(62, RUSH)
all[#all + 1] = scene_of(system(0))

-- He stays in his coil when he bites: at 24 his jaws are as far as his neck goes, and mist closes on the one he means
-- as jaws, at 25 (that one's own scene).
local MAW, CRUSHED, HEALED = 660, 661, 662
for _, action_of in ipairs { 0x04, 0x05, 0x08 } do
  sound(19, RUSH)
  on_target(15, MAW)
  blow(26)
  sound(26, LAND)
  all[#all + 1] = scene_of(action(action_of))
end
show { 5002501, 0, 26 }
all[#all + 1] = scene_of(enemy_move(MAW))

-- The mist that runs out of his jaws while he is about to call: a part of him, seen from a frame on or not any more.
-- Its number is the one enemies.lua knows it by, which sets it right as the next round begins.
local MIST = 74
local function part(frame, number, shown)
  add(set_command { control = ABORT, options = 0x00040000, countdown = frame, value = shown and number or -number })
end

-- Mist Call: he throws his head up, and at 44 his mist falls to the ground and runs over it; at 58 a shade stands up
-- out of it. From then on it is the one he acts on, so the second camera, in that one's space, is before it
-- wherever it rises. Its own entrance (mg3090_std.lua) brings its light and its sound.
film { 5002550, 0, 58 }
film({ 5002551, 58, 104 }, 3)
dusk(6, 86)
show { 5002502, 32, 104 }
sound(14, WAKE)
sound(38, WIND)
sound(44, LAND)
part(40, MIST, false)
add(call_chara { control = ABORT, ready = 54 })
all[#all + 1] = scene_of(enemy_move(343))

-- Mist Balm: a moon stands over him, and from 34 the one it falls on is shown (mode 3: the camera is in that one's
-- space), who has a light of its own for it; the health comes back at 64.
film { 5002552, 0, 34 }
film({ 5002553, 34, 92 }, 3)
show { 5002503, 14, 92 }
sound(12, CHIME)
on_target(34, HEALED)
blow(64)
lamp(1, { 0.0, 56.0, 6.0 }, 12, 64, 14, 16, 14.0, 80.0)
all[#all + 1] = scene_of(enemy_move(344))

show { 5002506, 0, 60 }
sound(4, CHIME)
lamp(3, { 0.0, 14.0, 12.0 }, 4, 40, 14, 16, 12.0, 60.0)
all[#all + 1] = scene_of(enemy_move(HEALED))

-- Breath of Three: he draws the mist in, and from 42 breathes it over the whole party, his shades with him; they all
-- feel it at 58.
film { 5002554, 0, 42 }
film { 5002555, 42, 118 }
dusk(4, 98)
show { 5002504, 36, 116 }
sound(8, WIND)
sound(30, WAKE)
sound(42, RUSH)
sound(56, WIND)
sound(60, AFTER)
lamp(2, { 0.0, 12.0, 76.0 }, 50, 90, 8, 16, 26.0, 110.0)
add(allhit { control = ABORT, start = 58, rate = 0.0 })
all[#all + 1] = scene_of(enemy_move(345))

-- Crushing Coil: his coils draw together, and from 36 a serpent of mist lies round the one he means, which closes
-- with them at 48 (that one's own scene).
film { 5002556, 0, 44 }
film({ 5002557, 44, 90 }, 3)
dusk(4, 66)
sound(10, WIND)
sound(26, WAKE)
on_target(35, CRUSHED)
sound(48, LAND)
blow(50)
all[#all + 1] = scene_of(enemy_move(346))

show { 5002505, 0, 40 }
sound(1, RUSH)
sound(14, AFTER)
lamp(3, { 0.0, 12.0, 8.0 }, 10, 18, 2, 14, 14.0, 60.0)
all[#all + 1] = scene_of(enemy_move(CRUSHED))

-- He stands up once more to his whole height, sinks, and lies on the ground at 76; and goes as the mist he came in.
-- DAMAGE SET's second number keeps the battle waiting until the last of it has gone; the rest is as with the twins
-- (mg3000_std.lua says why).
film { 5002558, 0, 176 }
sound(14, WAKE)
sound(76, LAND)
show { 5002507, 78, 162 }
sound(86, AFTER)
add(chara_fade { control = ABORT, fade_out_start = 98, fade_out_duration = 42, fade_in_start = 176, selector = 5 })
add(damage_set { control = ABORT, value = 0, value_12 = 162 })
all[#all + 1] = scene_of(action(0x0E))

return effects(all)
