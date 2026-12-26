-- events/me362e.lua: the Twin Dragon Pagoda's 1D Storeroom (route 362e, a room of
-- the mod's own: files/field/a362e.mld). Written by
-- tools/mods/twin_dragon_pagoda/gen_rooms.py from its table: edit that and run it again.
-- The room's keys and what they are here:
--
--   4000  the door, south          door to 362c
--   4600  the chest under the window chest
--   4601  the notice by the door   note
--
-- The flags are listed in gen_rooms.py.
local text = require "text/me362e"

date(2026, 12, 20, 0)

function init()
  set(flags.f043F)
  fade_layer_level(1)
  fade_layer_enabled(1)
  pagoda_music()
  route_command_kind1(0, 4, 0, 8, 180)
  camera_effect1_vector28(0, 21, 21, 0)
  clear(flags.f0D2D)
  clear(flags.f0D2E)
  clear(flags.f0D2F)
  if flag(flags.f0D11) == 0 then
    object_shown(5001, 0)
    object_shown(5101, 0)
  else
    object_shown(5000, 0)
  end
  clear(flags.f0D00)
  return
end

function loop()
  if flag(flags.f0D00) == 0 then
    fn_8020170C(30)
    set(flags.f0D00)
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
  warp_request_stage(files.me362c_sct)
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
  if flag(flags.f0D11) == 0 then
    get_item_count(242)
    if var.v36 >= 99 then
      say(text.k4600_full, 1)
      goto shut
    end
    add_item(242)
    add_item(242)
    add_item(242)
    set(flags.f0D11)
    object_shown(5000, 0)
    object_shown(5001, 1)
    object_shown(5101, 1)
    say(text.k4600, 1)
  else
    say(text.k4600_empty, 1)
  end
  ::shut::
  create_event_object(var.v10)
  clear(flags.f043F)
  return
end

function M04601()
  set(flags.f043F)
  create_slot_object(var.v10)
  wait(1)
  post_type6_tag12(var.v10, 1, none, 1)
  say(text.k4601, 1)
  create_event_object(var.v10)
  clear(flags.f043F)
  return
end
