-- Utsusemi's scenes: the light, the sound and the moment of the blow of each of her actions. The disc has no
-- such file: this makes it. The motions are in files/bchara/mg303.mld (mg303_std.lua says which action plays
-- which), the pieces of light and the cameras in files/beff/f050001af.mlk; frames are the motion's, 30 a
-- second. tools/mods/twin_dragon_pagoda/build_guardians.py makes both files and compares these rows with them.

local ABORT = control.abortable

-- 0x00800000 alone: the effect drawer, in her own space, her pieces of light as their files say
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
-- A shot of a camera of its own: { the camera, its first frame, its last }. mode 0 is her own space, 3 that of
-- the one she acts on.
local function film(shot, mode)
  add(motion_camera { control = ABORT, model = shot[1], flags = 0x08000000, start = shot[2], finish = shot[3],
      mode = mode or 0 })
end
local function lamp(slot, at, start, finish, rise, fall, near, far)
  add(point_light { control = ABORT, type = 0, start = start, finish = finish, first_duration = rise,
      second_duration = fall, source = at, resource_index = slot, target = { 2.0, 2.3, 3.0 }, base_first = near,
      base_second = far })
end
-- The stage goes dark round her, and light again.
local function dusk(start, finish)
  add(stage_light { control = ABORT, start = start, finish = finish, first_duration = 16, second_duration = 24,
      first_source = { 0.40, 0.42, 0.60 }, second_source = { 0.46, 0.48, 0.72 } })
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
-- A scene of this file, by its number less 300, on the one she acts on.
local function on_target(frame, number)
  add(call_effect { control = ABORT, first = frame, second = 0x1D, first_14 = number - 300, selector = 3,
      flags = 0x20000000 })
end

local all = {}

-- The mirror comes down like a moon, its glass opens from 40, and she steps out of it.
show { 5002000, 20, 84 }
sound(4, WIND)
sound(34, CHIME)
sound(44, WAKE)
lamp(1, { 0.0, 32.0, 8.0 }, 34, 60, 8, 20, 16.0, 70.0)
all[#all + 1] = scene_of(system(0))

-- Moonbeam, one for each moon in the order of the mirror (enemies.lua): the mirror rises over her, the light
-- leaves it at 40, and meets the one she means at 45 (that one's own scene, 620 to 625, in the same order).
local STRUCK = 620
local rays = { { 5002001, 26, 62 }, { 5002002, 26, 62 }, { 5002003, 26, 62 }, { 5002004, 26, 62 },
  { 5002005, 26, 62 }, { 5002006, 26, 62 } }
local struck = { { 5002007, 0, 26 }, { 5002008, 0, 26 }, { 5002009, 0, 26 }, { 5002010, 0, 26 },
  { 5002011, 0, 26 }, { 5002012, 0, 26 } }
for i = 1, 6 do
  film { 5002050, 0, 38 }
  film { 5002051, 38, 84 }
  dusk(8, 58)
  sound(10, CHIME)
  show(rays[i])
  sound(28, WAKE)
  sound(40, RUSH)
  on_target(44, STRUCK + i - 1)
  blow(46)
  all[#all + 1] = scene_of(enemy_move(319 + i))

  show(struck[i])
  sound(1, LAND)
  lamp(3, { 0.0, 12.0, 8.0 }, 0, 8, 1, 14, 14.0, 56.0)
  all[#all + 1] = scene_of(enemy_move(STRUCK + i - 1))
end

-- Shattered Moon: she turns once, the moon breaks at 46, and its splinters fall on the whole party.
film { 5002052, 0, 46 }
film { 5002053, 46, 98 }
dusk(8, 76)
sound(14, WIND)
show { 5002013, 30, 92 }
sound(46, CHIME)
sound(60, LAND)
sound(66, AFTER)
lamp(2, { 0.0, 14.0, 74.0 }, 58, 76, 4, 16, 26.0, 110.0)
add(allhit { control = ABORT, start = 64, rate = 0.0 })
all[#all + 1] = scene_of(enemy_move(326))

-- Glint: a look over her sleeve, and at 26 the glass flashes beside her.
local DAZZLED = 626
film { 5002054, 0, 30 }
film({ 5002055, 30, 68 }, 3)
show { 5002014, 24, 48 }
sound(12, WIND)
sound(26, CHIME)
on_target(31, DAZZLED)
blow(33)
all[#all + 1] = scene_of(enemy_move(327))

show { 5002015, 0, 26 }
sound(1, RUSH)
all[#all + 1] = scene_of(enemy_move(DAZZLED))

-- An attack like any other is the same flash without its cameras.
for _, action_of in ipairs { 0x04, 0x05, 0x08 } do
  show { 5002014, 24, 48 }
  sound(26, CHIME)
  on_target(31, DAZZLED)
  blow(33)
  all[#all + 1] = scene_of(action(action_of))
end

-- Moonlight: the mirror hangs over her from 34, and she is healed at 64.
film { 5002056, 0, 102 }
dusk(6, 84)
sound(16, WIND)
show { 5002016, 28, 100 }
sound(34, CHIME)
sound(62, WAKE)
lamp(1, { 0.0, 46.0, 4.0 }, 32, 80, 12, 18, 14.0, 60.0)
blow(64)
all[#all + 1] = scene_of(enemy_move(328))

-- She is drawn back into her mirror by 56; it falls, and what is left of it goes as light. DAMAGE SET's second
-- number keeps the battle waiting until the last of it has gone; the rest is as with the twins (mg3000_std.lua
-- says why).
film { 5002057, 0, 170 }
sound(18, WIND)
show { 5002017, 36, 154 }
sound(54, CHIME)
sound(70, LAND)
sound(90, LAND)
sound(98, AFTER)
add(chara_fade { control = ABORT, fade_out_start = 104, fade_out_duration = 34, fade_in_start = 170, selector = 5 })
add(damage_set { control = ABORT, value = 0, value_12 = 156 })
all[#all + 1] = scene_of(action(0x0E))

return effects(all)
