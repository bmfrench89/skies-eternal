-- Ginryu's scenes, as Kinryu's (mg3000_std.lua says how they are made): its pieces of light are in
-- files/beff/f050001ad.mlk, its motions in files/bchara/mg301.mld.

local ABORT = control.abortable

-- 0x00800000 alone: the effect drawer, in the dragon's own space, its pieces of light as their files say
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
-- A shot of a camera of its own: { the camera, its first frame, its last } (twin_cameras.py).
local function film(shot, mode)
  add(motion_camera { control = ABORT, model = shot[1], flags = 0x08000000, start = shot[2], finish = shot[3],
      mode = mode or 0 })
end
local function lamp(slot, at, start, finish, rise, fall, near, far)
  add(point_light { control = ABORT, type = 0, start = start, finish = finish, first_duration = rise,
      second_duration = fall, source = at, resource_index = slot, target = { 0.45, 0.62, 0.95 }, base_first = near,
      base_second = far })
end
-- Sounds by their numbers in the battle's fixed table, the ones the two S-moves use (never auditioned).
local WAKE, CHIME, LAND, WIND, RUSH, AFTER = 28, 81, 25, 111, 62, 115
local function sound(frame, id)
  add(se_request { control = 0x8000, start = frame, channel = 7, sound = id })
end
-- The blow lands at a frame of the motion instead of at its end. The turn is still over when the motion is.
-- (A command that only holds the turn, 0x10000000 alone, sends the one who is hit an action of its own.)
local LANDS = 0x20000000
local function blow(frame)
  add(set_command { control = ABORT, options = LANDS, countdown = frame })
end

local all = {}

-- It comes down out of the storm, touches its square at 52 and cries out from 84.
sound(6, WIND)
show { 5001803, 52, 86 }
sound(53, LAND)
lamp(2, { 0.0, 8.0, 10.0 }, 52, 60, 4, 20, 14.0, 60.0)
show { 5001802, 80, 124 }
sound(86, WAKE)
all[#all + 1] = scene_of(system(0))

-- Its bite closes at 30, on the one beside it, or a critical one.
local function bite()
  sound(20, RUSH)
  blow(30)
end
for _, action_of in ipairs { 0x04, 0x08 } do
  bite()
  show { 5001801, 28, 44 }
  all[#all + 1] = scene_of(action(action_of))
end

-- From where it stands (its plain attack when it cannot get there, and Silver Fang) a maw of light does it:
-- the one it bites (selector 3) plays the scene JAWS of this file, which closes ten frames on.
-- (0x20000000: a scene of this file, by its number less 300.)
local JAWS = 610
all[#all + 1] = scene(enemy_move(JAWS)) {
  putmodel_minus { control = ABORT, model = 5001806, flags = LIGHT, start = 0, finish = 26, active = 0,
      initial_vector = { 1.0, 1.0, 1.0 }, phase_step = 1.0 },
}
local function bite_from_afar()
  bite()
  add(call_effect { control = ABORT, first = 20, second = 0x1D, first_14 = JAWS - 300, selector = 3,
      flags = 0x20000000 })
end
bite_from_afar()
all[#all + 1] = scene_of(action(0x05))
bite_from_afar()
film { 5001852, 0, 20 }
film { 5001853, 20, 74 }
all[#all + 1] = scene_of(enemy_move(312)) -- Silver Fang

-- Moonlight Breath: it draws breath until 46, then the stream sweeps the party, who all feel it at 54.
local function breath()
  film { 5001850, 0, 46 }
  film { 5001851, 46, 124 }
  sound(8, WIND)
  add(stage_light { control = ABORT, start = 6, finish = 96, first_duration = 30, second_duration = 24,
      first_source = { 0.42, 0.52, 0.72 }, second_source = { 0.6, 0.6, 0.7 } })
  lamp(1, { 0.0, 30.0, 26.0 }, 14, 46, 28, 6, 8.0, 40.0)
  show { 5001800, 46, 104 }
  sound(46, RUSH)
  sound(54, AFTER)
  lamp(2, { 0.0, 10.0, 78.0 }, 48, 92, 6, 14, 24.0, 100.0)
  add(allhit { control = ABORT, start = 54, rate = 0.0 })
end
breath()
all[#all + 1] = scene_of(enemy_move(311)) -- Moonlight Breath

-- Moonlit Balm: it raises its head and calls the moon. At 32 the one it heals (selector 3) is shown (mode
-- 3: the camera is in that one's space) and plays its side of it, the scene of damage_std.lua; its health
-- comes back 30 frames later (0x800, with 0x1000 to keep the end of the motion from giving it again).
sound(10, CHIME)
film { 5001854, 0, 32 }
film({ 5001855, 32, 92 }, 3)
add(call_effect { control = ABORT, first = 32, second = 0x1D, first_14 = 313, selector = 3, mode = 30,
    flags = 0x1800 })
lamp(1, { 0.0, 40.0, 10.0 }, 10, 60, 14, 14, 10.0, 60.0)
all[#all + 1] = scene_of(enemy_move(313))

-- Call of the Twin: at 30, in the middle of its cry, its twin comes down again. It takes the slot of the
-- one that fell, the first (4), so the camera of its return is played by that slot's fighter (CALL EFFECT's
-- selector 4), ten frames on, when it is there: wherever it comes down, the camera is before it.
local RETURN = 614
film { 5001856, 0, 126 }
all[#all + 1] = scene_of(enemy_move(RETURN))
sound(12, WAKE)
show { 5001802, 14, 58 }
film { 5001854, 0, 41 }
sound(30, WIND)
add(call_chara { control = ABORT, ready = 30 })
add(call_effect { control = ABORT, first = 40, second = 0x1D, first_14 = RETURN - 300, selector = 4, value = 4,
    flags = 0x20000000 })
all[#all + 1] = scene_of(enemy_move(314))

-- It falls, and goes as light. DAMAGE SET's second number keeps the battle waiting until the last of
-- it has gone. CHARA FADE's 5 is the dragon itself: the battle's own camera would undo the fade every
-- frame, a camera of ours does not. The fade's end, at 164, is just after the battle has stopped drawing
-- the dragon, and no later: the battle goes on only when the fade is over.
film { 5001857, 0, 164 }
sound(4, WAKE)
sound(58, LAND)
show { 5001804, 70, 146 }
sound(74, AFTER)
add(chara_fade { control = ABORT, fade_out_start = 84, fade_out_duration = 40, fade_in_start = 164, selector = 5 })
add(damage_set { control = ABORT, value = 0, value_12 = 150 })
all[#all + 1] = scene_of(action(0x0E))

return effects(all)
