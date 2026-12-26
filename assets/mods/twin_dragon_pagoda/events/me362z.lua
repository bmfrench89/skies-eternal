-- events/me362z.lua: the Twin Dragon Pagoda's The Summit (route 362z, a copy of the
-- player's disc room 028e made by files/field/*.from). Written by
-- tools/mods/twin_dragon_pagoda/gen_rooms.py from its table: edit that and run it again.
-- The room's keys and what they are here:
--
--   4000  the door                 door to 362y
--   4600  the flowers              twins: Kinryu and Ginryu's fight
--   4601  the flowers              pearl
--   4602  the doll                 note
--   4603  the device               note
--   4604  the bed                  note
--
-- The flags are listed in gen_rooms.py.
local text = require "text/me362z"

date(2026, 12, 20, 0)

function init()
  set(flags.f043F)
  fade_layer_level(1)
  fade_layer_enabled(1)
  pagoda_music()
  route_command_kind1(0, -16, -1, 19, 120)
  camera_effect5(12, 26, 41.3, none, none, none, 0)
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
        wait(15)
        say(text.k4600_won, 1)
      end
    end
    if flag(flags.f0D0C) == 0 then
      wait(15)
      say(text.entry, 1)
    end
    clear(flags.f043F)
  end
  return
end

-- The music: the dungeon theme Mt. Kazai's halls play (M0250), with the copied room's own
-- sounds (M5280000, the Great Silver Shrine's), as Smugglers' Hollow does.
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
  say(text.k4602, 1)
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
