-- events/me362x.lua: the Twin Dragon Pagoda's 3F Silver Altar (route 362x, a room of
-- the mod's own: files/field/a362x.mld). Written by
-- tools/mods/twin_dragon_pagoda/gen_rooms.py from its table: edit that and run it again.
-- The room's keys and what they are here:
--
--   4000  the door, west           door to 362w
--   4600  the altar under the serpent's heads altar: Kiri-orochi's fight, the Silver Scale III
--   4601  the chest, south-east    chest (once the Silver Scale III is won)
--
-- The flags are listed in gen_rooms.py.
local text = require "text/me362x"

date(2026, 12, 20, 0)

function init()
  set(flags.f043F)
  fade_layer_level(1)
  fade_layer_enabled(1)
  pagoda_music()
  route_command_kind1(0, -25, 0, 0, 90)
  camera_effect1_vector28(-25, 22, 0, 0)
  clear(flags.f0D2D)
  clear(flags.f0D2E)
  clear(flags.f0D2F)
  if flag(flags.f0D07) == 1 then
    object_shown(5002, 0)
    object_shown(5102, 0)
    object_shown(5003, 0)
  end
  if flag(flags.f0D1A) == 0 then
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
    if flag(flags.f0D25) == 1 then
      clear(flags.f0D25)
      if var.v15 == 10000 then
        set(flags.f0D07)
        set(flags.f0D2C)
        wait(15)
        say(text.k4600_won, 1)
        object_shown(5002, 0)
        object_shown(5102, 0)
        object_shown(5003, 0)
      end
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
  set(flags.f0D2D)
  warp_request_stage(files.me362w_sct)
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
  if flag(flags.f0D2C) == 1 then
    say(text.k4600_empty, 1)
    goto stay
  end
  say(text.k4600, 1)
  ask(2, text.k4600_ask, 1)
  switch(var.answer, 0, fight, 1, stay)
  ::fight::
  set(flags.f0D25)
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
  if flag(flags.f0D07) == 0 then
    say(text.k4601_barred, 1)
  elseif flag(flags.f0D1A) == 0 then
    get_item_count(260)
    if var.v36 >= 99 then
      say(text.k4601_full, 1)
      goto shut
    end
    add_item(260)
    set(flags.f0D1A)
    object_shown(5000, 0)
    object_shown(5001, 1)
    object_shown(5101, 1)
    say(text.k4601, 1)
  else
    say(text.k4601_empty, 1)
  end
  ::shut::
  create_event_object(var.v10)
  clear(flags.f043F)
  return
end
