-- Mossy Teague's scenes: the light, the sound and the moment of the blow of each of his actions. The disc has no
-- such file: this makes it. The motions are in files/bchara/mg311.mld (mg311_std.lua says which action plays which),
-- the pieces of light and the cameras in files/beff/f050001b7.mlk; frames are the motion's, 30 a second.
-- tools/mods/crewless_ship/build_crew.py makes both files and compares these rows with them.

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
-- A light of the battle's own, green and a flash bright, or as much of that as `part` says: what burns for a while
-- would bleach him.
local function lamp(slot, at, start, finish, rise, fall, near, far, part)
  part = part or 1.0
  add(point_light { control = ABORT, type = 0, start = start, finish = finish, first_duration = rise,
      second_duration = fall, source = at, resource_index = slot,
      target = { 1.4 * part, 3.0 * part, 0.6 * part }, base_first = near, base_second = far })
end
-- The stage goes dark round him, and light again.
local function dusk(start, finish)
  add(stage_light { control = ABORT, start = start, finish = finish, first_duration = 16, second_duration = 24,
      first_source = { 0.40, 0.50, 0.42 }, second_source = { 0.48, 0.60, 0.50 } })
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

-- He hits the deck at 18, bounces onto it again at 33, catches his ladle at 40, and laughs from 58.
show { 5002800, 16, 72 }
sound(2, WIND)
sound(18, LAND)
sound(33, LAND)
sound(58, WAKE)
all[#all + 1] = scene_of(system(0))

-- A ladle of stew: it leaves the bowl at 31, and meets the one he means at 39 (that one's own scene, 662).
local SPLAT, LADLE = 662, 663
for _, action_of in ipairs { 0x04, 0x05, 0x08 } do
  show { 5002801, 28, 56 }
  sound(28, WIND)
  on_target(38, SPLAT)
  blow(40)
  all[#all + 1] = scene_of(action(action_of))
end

show { 5002802, 0, 30 }
sound(0, LAND)
lamp(3, { 0.0, 10.0, 6.0 }, 0, 6, 1, 14, 14.0, 50.0)
all[#all + 1] = scene_of(enemy_move(SPLAT))

-- Yesterday's Stew: the pot comes off at 14, he stirs from 31 to 57, and heaves it at 71.
film { 5002850, 0, 66 }
film { 5002851, 66, 116 }
dusk(8, 100)
show { 5002803, 14, 80 }
show { 5002804, 68, 112 }
show { 5002805, 84, 116 }
sound(14, CHIME)
sound(32, RUSH)
sound(48, RUSH)
sound(70, WIND)
sound(83, LAND)
sound(90, AFTER)
lamp(1, { 0.0, 14.0, 12.0 }, 22, 64, 8, 10, 10.0, 40.0, 0.3)
lamp(2, { 0.0, 16.0, 74.0 }, 82, 112, 3, 16, 26.0, 120.0)
add(allhit { control = ABORT, start = 86, rate = 0.0 })
all[#all + 1] = scene_of(enemy_move(351))

-- Hot Ladle: the bowl glows at 30, he leaps, and it strikes the deck at 45. The ladle of light that falls on the one
-- he means is that one's own scene, 663, which lands 9 frames in.
film { 5002852, 0, 46 }
film({ 5002853, 46, 84 }, 3)
dusk(6, 66)
show { 5002806, 10, 74 }
sound(12, CHIME)
sound(36, WIND)
sound(45, LAND)
lamp(1, { 0.0, 18.0, 8.0 }, 26, 44, 8, 6, 10.0, 44.0, 0.4)
lamp(2, { 0.0, 4.0, 14.0 }, 44, 52, 1, 10, 18.0, 70.0)
on_target(46, LADLE)
blow(55)
all[#all + 1] = scene_of(enemy_move(352))

show { 5002807, 0, 34 }
sound(1, RUSH)
sound(9, LAND)
sound(14, AFTER)
lamp(3, { 0.0, 12.0, 8.0 }, 8, 18, 1, 16, 18.0, 70.0)
all[#all + 1] = scene_of(enemy_move(LADLE))

-- Second Helping: he drinks from 13, wipes his beard and pats his belly.
show { 5002808, 6, 86 }
sound(16, RUSH)
sound(38, CHIME)
sound(58, WAKE)
lamp(1, { 0.0, 10.0, 12.0 }, 36, 76, 8, 16, 10.0, 44.0, 0.3)
all[#all + 1] = scene_of(enemy_move(353))

-- He takes off his pot at 23, finds it empty, sits down on it at 98, and what is left of him goes as embers and moss
-- from 112. DAMAGE SET's second number keeps the battle waiting until the last of it has gone; the rest is as with
-- the pagoda's twins (its mg3000_std.lua says why).
film { 5002854, 0, 176 }
sound(22, WIND)
sound(56, AFTER)
sound(98, LAND)
sound(110, AFTER)
show { 5002809, 6, 170 }
add(chara_fade { control = ABORT, fade_out_start = 116, fade_out_duration = 34, fade_in_start = 176, selector = 5 })
add(damage_set { control = ABORT, value = 0, value_12 = 162 })
all[#all + 1] = scene_of(action(0x0E))

return effects(all)
