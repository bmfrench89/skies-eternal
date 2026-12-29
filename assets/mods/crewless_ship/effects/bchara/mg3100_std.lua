-- Cinder Moll's scenes: the light, the sound and the moment of the blow of each of her actions. The disc has no
-- such file: this makes it. The motions are in files/bchara/mg310.mld (mg310_std.lua says which action plays which),
-- the pieces of light and the cameras in files/beff/f050001b6.mlk; frames are the motion's, 30 a second.
-- tools/mods/crewless_ship/build_crew.py makes both files and compares these rows with them.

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
-- A light of the battle's own, warm and a flash bright, or as much of that as `part` says: what burns for a while
-- would bleach her.
local function lamp(slot, at, start, finish, rise, fall, near, far, part)
  part = part or 1.0
  add(point_light { control = ABORT, type = 0, start = start, finish = finish, first_duration = rise,
      second_duration = fall, source = at, resource_index = slot,
      target = { 3.0 * part, 1.9 * part, 0.9 * part }, base_first = near, base_second = far })
end
-- The stage goes dark round her, and light again.
local function dusk(start, finish)
  add(stage_light { control = ABORT, start = start, finish = finish, first_duration = 16, second_duration = 24,
      first_source = { 0.42, 0.42, 0.56 }, second_source = { 0.5, 0.5, 0.7 } })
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

-- She comes down on both boots at 20, blows across her gun from 46, and laughs from 76.
show { 5002700, 18, 102 }
sound(4, WIND)
sound(20, LAND)
sound(76, WAKE)
all[#all + 1] = scene_of(system(0))

-- A shot from the hip: it leaves the gun at 30, and meets the one she means at 37 (that one's own scene, 660).
local HIT, BANG = 660, 661
for _, action_of in ipairs { 0x04, 0x05, 0x08 } do
  show { 5002701, 28, 68 }
  sound(30, LAND)
  lamp(2, { -1.0, 11.0, 8.0 }, 29, 33, 1, 8, 12.0, 50.0)
  on_target(36, HIT)
  blow(38)
  all[#all + 1] = scene_of(action(action_of))
end

show { 5002702, 0, 26 }
sound(1, RUSH)
lamp(3, { 0.0, 10.0, 6.0 }, 0, 6, 1, 14, 14.0, 56.0)
all[#all + 1] = scene_of(enemy_move(HIT))

-- Light the Fuse: a match out of her hair, the fuse at 34, and she laughs.
film { 5002750, 0, 106 }
dusk(10, 80)
show { 5002703, 18, 106 }
sound(22, RUSH)
sound(34, CHIME)
sound(58, WAKE)
lamp(1, { 0.0, 10.0, 12.0 }, 30, 92, 6, 14, 10.0, 44.0, 0.3)
all[#all + 1] = scene_of(enemy_move(348))

-- Long Fuse: it burns down to 26, the gun goes off, and the party's ground burns from 34 on.
film { 5002751, 0, 26 }
film { 5002752, 26, 92 }
dusk(2, 78)
show { 5002704, 2, 92 }
show { 5002705, 38, 90 }
sound(4, RUSH)
sound(26, LAND)
sound(36, LAND)
sound(44, AFTER)
lamp(1, { 0.0, 12.0, 10.0 }, 25, 32, 1, 10, 20.0, 80.0)
lamp(2, { 0.0, 16.0, 74.0 }, 34, 72, 3, 18, 26.0, 120.0)
add(allhit { control = ABORT, start = 38, rate = 0.0 })
all[#all + 1] = scene_of(enemy_move(349))

-- Powder Toss: she lights it at her hair, throws it at 40, and it goes off at 56.
film { 5002753, 0, 40 }
film { 5002754, 40, 74 }
show { 5002706, 14, 72 }
sound(20, RUSH)
sound(40, WIND)
on_target(55, BANG)
blow(57)
all[#all + 1] = scene_of(enemy_move(350))

show { 5002707, 0, 36 }
sound(1, LAND)
sound(7, AFTER)
lamp(3, { 0.0, 12.0, 8.0 }, 0, 10, 1, 18, 18.0, 70.0)
all[#all + 1] = scene_of(enemy_move(BANG))

-- Her hair goes out at 8, she sits down hard at 46, and what is left of her goes as embers from 100. DAMAGE SET's
-- second number keeps the battle waiting until the last of it has gone; the rest is as with the pagoda's twins (its
-- mg3000_std.lua says why).
film { 5002755, 0, 170 }
sound(8, RUSH)
sound(46, LAND)
sound(98, AFTER)
show { 5002708, 6, 154 }
add(chara_fade { control = ABORT, fade_out_start = 104, fade_out_duration = 34, fade_in_start = 170, selector = 5 })
add(damage_set { control = ABORT, value = 0, value_12 = 156 })
all[#all + 1] = scene_of(action(0x0E))

return effects(all)
