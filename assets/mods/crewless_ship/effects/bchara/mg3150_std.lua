-- Copper Voss's scenes: the light, the sound and the moment of the blow of each of his actions. The disc has no
-- such file: this makes it. The motions are in files/bchara/mg315.mld (mg315_std.lua says which action plays which),
-- the pieces of light and the cameras in files/beff/f050001bb.mlk; frames are the motion's, 30 a second.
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
-- A light of the battle's own, yellow and a flash bright, or as much of that as `part` says: what lasts would bleach
-- him.
local function lamp(slot, at, start, finish, rise, fall, near, far, part)
  part = part or 1.0
  add(point_light { control = ABORT, type = 0, start = start, finish = finish, first_duration = rise,
      second_duration = fall, source = at, resource_index = slot,
      target = { 3.0 * part, 2.4 * part, 0.6 * part }, base_first = near, base_second = far })
end
-- The stage goes dark round him, and light again.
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
-- A scene of this file, by its number less 300, on the one he acts on.
local function on_target(frame, number)
  add(call_effect { control = ABORT, first = frame, second = 0x1D, first_14 = number - 300, selector = 3,
      flags = 0x20000000 })
end

local all = {}

-- He drops out of the steam onto his fist at 20, clenches his fingers one by one, and the slit lights at 80.
show { 5003200, 0, 116 }
sound(4, WIND)
sound(20, LAND)
sound(54, CHIME)
sound(66, CHIME)
sound(80, WAKE)
lamp(3, { 0.0, 10.0, 8.0 }, 20, 24, 1, 12, 12.0, 48.0)
all[#all + 1] = scene_of(system(0))

-- The spanner: it leaves his fist at 24, meets the one he means at 36 (that one's own scene, 671) and is back at 52.
local CLANG, JOLT, THUNDER = 671, 672, 673
for _, action_of in ipairs { 0x04, 0x05, 0x08 } do
  show { 5003201, 22, 66 }
  sound(24, WIND)
  sound(52, CHIME)
  on_target(35, CLANG)
  blow(37)
  all[#all + 1] = scene_of(action(action_of))
end

show { 5003202, 0, 32 }
sound(1, LAND)
lamp(3, { 0.0, 10.0, 6.0 }, 0, 6, 1, 14, 14.0, 56.0)
all[#all + 1] = scene_of(enemy_move(CLANG))

-- Overdrive I, II and III: the arm goes back, the valve hisses, and at 42 the fist of lightning leaves his; it lands
-- at 48. Only the third is filmed, and the stage goes dark for it.
local DRIVES = { { 359, { 5003203, 10, 76 }, JOLT }, { 360, { 5003204, 10, 76 }, JOLT },
  { 361, { 5003205, 10, 76 }, THUNDER } }
for k, drive in ipairs(DRIVES) do
  local move, piece, lands = drive[1], drive[2], drive[3]
  if k == 3 then
    film { 5003250, 0, 42 }
    film { 5003251, 42, 84 }
    dusk(2, 68)
    sound(26, CHIME)
  end
  show(piece)
  sound(12, RUSH)
  sound(42, LAND)
  lamp(1, { 4.0, 12.0, 8.0 }, 22, 46, 14, 8, 10.0, 44.0, 0.3)
  lamp(2, { 0.0, 12.0, 12.0 }, 41, 45, 1, 10, 14.0, 60.0, 0.4 + 0.2 * k)
  on_target(47, lands)
  blow(49)
  all[#all + 1] = scene_of(enemy_move(move))
end

show { 5003206, 0, 32 }
sound(1, LAND)
lamp(3, { 0.0, 12.0, 8.0 }, 0, 8, 1, 16, 16.0, 64.0)
all[#all + 1] = scene_of(enemy_move(JOLT))

show { 5003207, 0, 42 }
sound(1, LAND)
sound(9, AFTER)
lamp(2, { 0.0, 16.0, 10.0 }, 0, 12, 1, 20, 24.0, 96.0)
all[#all + 1] = scene_of(enemy_move(THUNDER))

-- Full Steam: the hand comes down at 30, the boiler shakes and whistles, the net runs over the party's ground from
-- 34 and they are struck at 42. Then he hangs his head and shakes the hand.
film { 5003252, 0, 36 }
film { 5003253, 36, 92 }
dusk(4, 88)
show { 5003208, 8, 120 }
show { 5003209, 30, 100 }
sound(12, RUSH)
sound(30, LAND)
sound(34, WIND)
sound(40, LAND)
sound(48, AFTER)
sound(82, RUSH)
lamp(1, { 0.0, 8.0, 14.0 }, 29, 36, 1, 12, 20.0, 80.0)
lamp(2, { 0.0, 16.0, 74.0 }, 36, 68, 3, 18, 26.0, 120.0)
add(allhit { control = ABORT, start = 42, rate = 0.0 })
all[#all + 1] = scene_of(enemy_move(362))

-- His gauge bursts at 10, he taps it, the boiler blows a last ring at 66, he sits down hard at 82 and the light in
-- his mask goes out at 100. From 112 he goes, as embers. DAMAGE SET's second number keeps the battle waiting
-- until the last of it has gone; the rest is as with the pagoda's twins (its mg3000_std.lua says why).
film { 5003254, 0, 176 }
sound(10, LAND)
sound(30, CHIME)
sound(40, CHIME)
sound(66, RUSH)
sound(82, LAND)
sound(110, AFTER)
show { 5003210, 6, 162 }
lamp(3, { 0.0, 10.0, 8.0 }, 9, 13, 1, 12, 12.0, 48.0)
add(chara_fade { control = ABORT, fade_out_start = 116, fade_out_duration = 34, fade_in_start = 176, selector = 5 })
add(damage_set { control = ABORT, value = 0, value_12 = 168 })
all[#all + 1] = scene_of(action(0x0E))

return effects(all)
