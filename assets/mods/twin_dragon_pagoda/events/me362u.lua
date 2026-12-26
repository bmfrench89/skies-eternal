-- events/me362u.lua: the Twin Dragon Pagoda's 3D Gold Altar (route 362u, a room of
-- the mod's own: files/field/a362u.mld). Written by
-- tools/mods/twin_dragon_pagoda/gen_rooms.py from its table: edit that and run it again.
-- The room's keys and what they are here:
--
--   4000  the golden doors, east   door to 362t
--   4600  the altar before the kirin altar: Raikirin's fight, the Gold Scale III
--   4601  the chest, south-west    chest (once the Gold Scale III is won)
--   4602  the cracked wall, north  hidden to 362v
--   4603  the peeling wall, south  note
--   4604  the incense              note
--
-- The flags are listed in gen_rooms.py.
local text = require "text/me362u"

date(2026, 12, 20, 0)

function init()
  set(flags.f043F)
  fade_layer_level(1)
  fade_layer_enabled(1)
  pagoda_music()
  if flag(flags.f0D2D) == 1 and flag(flags.f0D2E) == 0 and flag(flags.f0D2F) == 0 then
    route_command_kind1(0, 16, 0, -24, 0)
    camera_effect1_vector28(0, 22, -26, 0)
  else
    route_command_kind1(0, 34, 0, 0, 270)
    camera_effect1_vector28(25, 22, 0, 0)
  end
  clear(flags.f0D2D)
  clear(flags.f0D2E)
  clear(flags.f0D2F)
  if flag(flags.f0D06) == 1 then
    object_shown(5002, 0)
    object_shown(5102, 0)
    object_shown(5003, 0)
  end
  if flag(flags.f0D18) == 0 then
    object_shown(5001, 0)
    object_shown(5101, 0)
  else
    object_shown(5000, 0)
  end
  if flag(flags.f0D0F) == 0 then
    object_shown(5006, 0)
  else
    object_shown(5005, 0)
  end
  clear(flags.f0D00)
  return
end

function loop()
  if flag(flags.f0D00) == 0 then
    fn_8020170C(30)
    set(flags.f0D00)
    if flag(flags.f0D24) == 1 then
      clear(flags.f0D24)
      if var.v15 == 10000 then
        set(flags.f0D06)
        set(flags.f0D2B)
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
  warp_request_stage(files.me362t_sct)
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
  if flag(flags.f0D2B) == 1 then
    say(text.k4600_empty, 1)
    goto stay
  end
  say(text.k4600, 1)
  ask(2, text.k4600_ask, 1)
  switch(var.answer, 0, fight, 1, stay)
  ::fight::
  set(flags.f0D24)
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
  if flag(flags.f0D06) == 0 then
    say(text.k4601_barred, 1)
  elseif flag(flags.f0D18) == 0 then
    get_item_count(265)
    if var.v36 >= 99 then
      say(text.k4601_full, 1)
      goto shut
    end
    add_item(265)
    set(flags.f0D18)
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

function M04602()
  set(flags.f043F)
  create_slot_object(var.v10)
  wait(1)
  post_type6_tag12(var.v10, 1, none, 1)
  if flag(flags.f0D0F) == 0 then
    say(text.k4602_found, 1)
    set(flags.f0D0F)
    object_shown(5005, 0)
    object_shown(5006, 1)
  end
  ask(2, text.k4602, 1)
  switch(var.answer, 0, go, 1, stay)
  ::go::
  fade_to_black(30)
  create_event_object(var.v10)
  clear(flags.f043F)
  warp_request_stage(files.me362v_sct)
  goto done
  ::stay::
  create_event_object(var.v10)
  clear(flags.f043F)
  ::done::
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
  say(text.k4604, 1)
  create_event_object(var.v10)
  clear(flags.f043F)
  return
end
