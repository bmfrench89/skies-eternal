-- events/me362z.lua: the Twin Dragon Pagoda's The Summit (route 362z, a room of
-- the mod's own: files/field/a362z.mld). Written by
-- tools/mods/twin_dragon_pagoda/gen_rooms.py from its table: edit that and run it again.
-- The room's keys and what they are here:
--
--   4000  the stair down, south    door to 362y
--   4600  the censer in the middle twins: Kinryu and Ginryu's fight
--   4601  the pearl's altar, north pearl
--   4602  the rail, north-west     note
--   4603  the rail, north-east     note
--   4604  the puddle, south-west   note
--   4605  the round stone, south-east door to 362a, once 0xD0C is set
--
-- The flags are listed in gen_rooms.py.
local text = require "text/me362z"

date(2026, 12, 20, 0)

function init()
  set(flags.f043F)
  fade_layer_level(1)
  fade_layer_enabled(1)
  pagoda_music()
  if flag(flags.f0D2D) == 1 and flag(flags.f0D2E) == 0 and flag(flags.f0D2F) == 0 then
    route_command_kind1(0, 33, 0, 31, 180)
    camera_effect1_vector28(0, 22, 26, 0)
  else
    route_command_kind1(0, 0, 0, 46, 180)
    camera_effect1_vector28(0, 22, 26, 0)
  end
  clear(flags.f0D2D)
  clear(flags.f0D2E)
  clear(flags.f0D2F)
  if flag(flags.f0D0C) == 0 then
    object_shown(5008, 0)
    object_shown(5009, 0)
    object_shown(5011, 0)
  else
    object_shown(5005, 0)
    object_shown(5006, 0)
    object_shown(5007, 0)
    object_shown(5020, 0)
    object_shown(5021, 0)
    object_shown(5023, 0)
  end
  if flag(flags.f0D0D) == 1 then
    object_shown(5010, 0)
    object_shown(5011, 0)
  end
  object_shown(5019, 0)
  clear(flags.f0D3D)
  clear(flags.f0D00)
  return
end

function loop()
  if flag(flags.f0D00) == 0 then
    fn_8020170C(30)
    set(flags.f0D00)
    if flag(flags.f0D26) == 1 then
      clear(flags.f0D26)
      if var.v15 == 10000 then
        set(flags.f0D0C)
        object_shown(5005, 0)
        wait(15)
        say(text.k4600_won, 1)
        object_shown(5020, 0)
        object_shown(5021, 0)
        object_shown(5019, 1)
        object_shown(5008, 1)
        object_shown(5006, 0)
        object_shown(5007, 0)
        object_shown(5023, 0)
        object_shown(5019, 0)
        object_shown(5009, 1)
        object_shown(5011, 1)
        wait(20)
        say(text.k4600_breaks, 1)
      end
    end
    if flag(flags.f0D0C) == 0 then
      wait(15)
      say(text.entry, 1)
    end
    clear(flags.f043F)
  end
  if flag(flags.f0D0C) == 0 and flag(flags.f0D3D) == 0 then
    set(flags.f0D3D)
    go.later(70, function() object_shown(5019, 1) end)
    go.later(74, function() object_shown(5019, 0) end)
    go.later(84, function() object_shown(5019, 1) end)
    go.later(92, function() object_shown(5019, 0) end)
    go.later(210, function() clear(flags.f0D3D) end)
  end
  return
end

-- The music: the dungeon theme Mt. Kazai's halls play (M0250), and the Great Silver
-- Shrine's sounds (M5280000), as Smugglers' Hollow does.
function pagoda_music()
  dispatch_prefixed(files.M0250)
  dispatch_prefixed(files.M5280000)
  release_playback()
  music_request(2, 0, 30)
  return
end

function M04000()
  set(flags.f043F)
  create_slot_object(var.v10)
  wait(1)
  post_type6_tag12(var.v10, 1, none, 1)
  ask(2, text.k4000, 1)
  switch(var.answer, 0, go, 1, stay)
  ::go::
  fade_to_black(30)
  create_event_object(var.v10)
  clear(flags.f043F)
  set(flags.f0D2E)
  warp_request_stage(files.me362y_sct)
  goto done
  ::stay::
  create_event_object(var.v10)
  clear(flags.f043F)
  ::done::
  return
end

function M04600()
  set(flags.f043F)
  create_slot_object(var.v10)
  wait(1)
  post_type6_tag12(var.v10, 1, none, 1)
  if flag(flags.f0D0C) == 1 then
    say(text.k4600_after, 1)
    goto stay
  end
  say(text.k4600, 1)
  ask(2, text.k4600_ask, 1)
  switch(var.answer, 0, fight, 1, stay)
  ::fight::
  set(flags.f0D26)
  fade_to_black(30)
  wait(30)
  create_event_object(var.v10)
  request_battle(1, 255, 200, 3)
  goto done
  ::stay::
  create_event_object(var.v10)
  clear(flags.f043F)
  ::done::
  return
end

function M04601()
  set(flags.f043F)
  create_slot_object(var.v10)
  wait(1)
  post_type6_tag12(var.v10, 1, none, 1)
  if flag(flags.f0D0C) == 0 then
    say(text.k4601, 1)
  elseif flag(flags.f0D0D) == 0 then
    say(text.k4601_awake, 1)
    set(flags.f0D0D)
    party_learn(party.aika, 63)
    object_shown(5010, 0)
    object_shown(5011, 0)
    say(text.k4601_learned, 1)
  else
    party_learn(party.aika, 63)
    say(text.k4601_after, 1)
  end
  create_event_object(var.v10)
  clear(flags.f043F)
  return
end

function M04602()
  set(flags.f043F)
  create_slot_object(var.v10)
  wait(1)
  post_type6_tag12(var.v10, 1, none, 1)
  if flag(flags.f0D0C) == 0 then
    say(text.k4602, 1)
  else
    say(text.k4602_after, 1)
  end
  create_event_object(var.v10)
  clear(flags.f043F)
  return
end

function M04603()
  set(flags.f043F)
  create_slot_object(var.v10)
  wait(1)
  post_type6_tag12(var.v10, 1, none, 1)
  say(text.k4603, 1)
  create_event_object(var.v10)
  clear(flags.f043F)
  return
end

function M04604()
  set(flags.f043F)
  create_slot_object(var.v10)
  wait(1)
  post_type6_tag12(var.v10, 1, none, 1)
  if flag(flags.f0D0C) == 0 then
    say(text.k4604, 1)
  else
    say(text.k4604_after, 1)
  end
  create_event_object(var.v10)
  clear(flags.f043F)
  return
end

function M04605()
  set(flags.f043F)
  create_slot_object(var.v10)
  wait(1)
  post_type6_tag12(var.v10, 1, none, 1)
  if flag(flags.f0D0C) == 0 then
    say(text.k4605_shut, 1)
    goto stay
  end
  ask(2, text.k4605, 1)
  switch(var.answer, 0, go, 1, stay)
  ::go::
  fade_to_black(30)
  create_event_object(var.v10)
  clear(flags.f043F)
  set(flags.f0D2E)
  warp_request_stage(files.me362a_sct)
  goto done
  ::stay::
  create_event_object(var.v10)
  clear(flags.f043F)
  ::done::
  return
end
