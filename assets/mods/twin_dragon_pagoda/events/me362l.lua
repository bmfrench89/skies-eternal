-- events/me362l.lua: the Twin Dragon Pagoda's 2C Bell Garden (route 362l, a room of
-- the mod's own: files/field/a362l.mld). Written by
-- tools/mods/twin_dragon_pagoda/gen_rooms.py from its table: edit that and run it again.
-- The room's keys and what they are here:
--
--   4000  the rope bridge, east    door to 362k
--   4600  the seat under the red gate altar: Hayate's fight, the Gold Scale II
--   4601  the chest                chest (once the Gold Scale II is won)
--   4602  a small bell, north-east bell 1 of 5
--   4603  a great bell, north      bell 2 of 5
--   4604  a great bell, south      bell 3 of 5
--   4605  a small bell, south-east bell 4 of 5
--   4606  the middle bell, north-west bell 5 of 5
--
-- The flags are listed in gen_rooms.py.
local text = require "text/me362l"

date(2026, 12, 20, 0)

function init()
  set(flags.f043F)
  fade_layer_level(1)
  fade_layer_enabled(1)
  pagoda_music()
  route_command_kind1(0, 34, 0, 0, 270)
  camera_effect1_vector28(25, 22, 0, 0)
  clear(flags.f0D2D)
  clear(flags.f0D2E)
  clear(flags.f0D2F)
  if flag(flags.f0D04) == 1 then
    object_shown(5002, 0)
    object_shown(5102, 0)
    object_shown(5003, 0)
  end
  if flag(flags.f0D38) == 0 then
    object_shown(5015, 0)
  end
  if flag(flags.f0D14) == 0 then
    object_shown(5001, 0)
    object_shown(5101, 0)
  else
    object_shown(5000, 0)
  end
  if flag(flags.f0D34) == 0 then
    object_shown(5010, 0)
  end
  if flag(flags.f0D35) == 0 then
    object_shown(5011, 0)
  end
  if flag(flags.f0D36) == 0 then
    object_shown(5012, 0)
  end
  if flag(flags.f0D37) == 0 then
    object_shown(5013, 0)
  end
  if flag(flags.f0D38) == 0 then
    object_shown(5014, 0)
  end
  clear(flags.f0D00)
  return
end

function loop()
  if flag(flags.f0D00) == 0 then
    fn_8020170C(30)
    set(flags.f0D00)
    if flag(flags.f0D22) == 1 then
      clear(flags.f0D22)
      if var.v15 == 10000 then
        set(flags.f0D04)
        set(flags.f0D29)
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
  warp_request_stage(files.me362k_sct)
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
  if flag(flags.f0D38) == 0 and flag(flags.f0D29) == 0 then
    say(text.k4600_asleep, 1)
    goto stay
  end
  if flag(flags.f0D29) == 1 then
    say(text.k4600_empty, 1)
    goto stay
  end
  say(text.k4600, 1)
  ask(2, text.k4600_ask, 1)
  switch(var.answer, 0, fight, 1, stay)
  ::fight::
  set(flags.f0D22)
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
  if flag(flags.f0D04) == 0 then
    say(text.k4601_barred, 1)
  elseif flag(flags.f0D14) == 0 then
    get_item_count(253)
    if var.v36 >= 99 then
      say(text.k4601_full, 1)
      goto shut
    end
    add_item(253)
    set(flags.f0D14)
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
  if flag(flags.f0D34) == 1 then
    say(text.sounds, 1)
    goto stay
  end
  ask(2, text.k4602, 1)
  switch(var.answer, 0, ring, 1, stay)
  ::ring::
  object_shown(5010, 1)
  wait(20)
  if flag(flags.f0D37) == 1 and flag(flags.f0D35) == 0 then
    object_shown(5010, 0)
    clear(flags.f0D34)
    object_shown(5011, 0)
    clear(flags.f0D35)
    object_shown(5012, 0)
    clear(flags.f0D36)
    object_shown(5013, 0)
    clear(flags.f0D37)
    object_shown(5014, 0)
    clear(flags.f0D38)
    say(text.silence, 1)
    goto stay
  end
  if flag(flags.f0D37) == 1 and flag(flags.f0D36) == 0 then
    object_shown(5010, 0)
    clear(flags.f0D34)
    object_shown(5011, 0)
    clear(flags.f0D35)
    object_shown(5012, 0)
    clear(flags.f0D36)
    object_shown(5013, 0)
    clear(flags.f0D37)
    object_shown(5014, 0)
    clear(flags.f0D38)
    say(text.silence, 1)
    goto stay
  end
  set(flags.f0D34)
  ::stay::
  create_event_object(var.v10)
  clear(flags.f043F)
  return
end

function M04603()
  set(flags.f043F)
  create_slot_object(var.v10)
  wait(1)
  post_type6_tag12(var.v10, 1, none, 1)
  if flag(flags.f0D35) == 1 then
    say(text.sounds, 1)
    goto stay
  end
  ask(2, text.k4603, 1)
  switch(var.answer, 0, ring, 1, stay)
  ::ring::
  object_shown(5011, 1)
  wait(20)
  if flag(flags.f0D34) == 0 and flag(flags.f0D37) == 0 then
    object_shown(5010, 0)
    clear(flags.f0D34)
    object_shown(5011, 0)
    clear(flags.f0D35)
    object_shown(5012, 0)
    clear(flags.f0D36)
    object_shown(5013, 0)
    clear(flags.f0D37)
    object_shown(5014, 0)
    clear(flags.f0D38)
    say(text.silence, 1)
    goto stay
  end
  set(flags.f0D35)
  ::stay::
  create_event_object(var.v10)
  clear(flags.f043F)
  return
end

function M04604()
  set(flags.f043F)
  create_slot_object(var.v10)
  wait(1)
  post_type6_tag12(var.v10, 1, none, 1)
  if flag(flags.f0D36) == 1 then
    say(text.sounds, 1)
    goto stay
  end
  ask(2, text.k4604, 1)
  switch(var.answer, 0, ring, 1, stay)
  ::ring::
  object_shown(5012, 1)
  wait(20)
  if flag(flags.f0D34) == 0 and flag(flags.f0D37) == 0 then
    object_shown(5010, 0)
    clear(flags.f0D34)
    object_shown(5011, 0)
    clear(flags.f0D35)
    object_shown(5012, 0)
    clear(flags.f0D36)
    object_shown(5013, 0)
    clear(flags.f0D37)
    object_shown(5014, 0)
    clear(flags.f0D38)
    say(text.silence, 1)
    goto stay
  end
  set(flags.f0D36)
  ::stay::
  create_event_object(var.v10)
  clear(flags.f043F)
  return
end

function M04605()
  set(flags.f043F)
  create_slot_object(var.v10)
  wait(1)
  post_type6_tag12(var.v10, 1, none, 1)
  if flag(flags.f0D37) == 1 then
    say(text.sounds, 1)
    goto stay
  end
  ask(2, text.k4605, 1)
  switch(var.answer, 0, ring, 1, stay)
  ::ring::
  object_shown(5013, 1)
  wait(20)
  if flag(flags.f0D34) == 1 and flag(flags.f0D35) == 0 then
    object_shown(5010, 0)
    clear(flags.f0D34)
    object_shown(5011, 0)
    clear(flags.f0D35)
    object_shown(5012, 0)
    clear(flags.f0D36)
    object_shown(5013, 0)
    clear(flags.f0D37)
    object_shown(5014, 0)
    clear(flags.f0D38)
    say(text.silence, 1)
    goto stay
  end
  if flag(flags.f0D34) == 1 and flag(flags.f0D36) == 0 then
    object_shown(5010, 0)
    clear(flags.f0D34)
    object_shown(5011, 0)
    clear(flags.f0D35)
    object_shown(5012, 0)
    clear(flags.f0D36)
    object_shown(5013, 0)
    clear(flags.f0D37)
    object_shown(5014, 0)
    clear(flags.f0D38)
    say(text.silence, 1)
    goto stay
  end
  set(flags.f0D37)
  ::stay::
  create_event_object(var.v10)
  clear(flags.f043F)
  return
end

function M04606()
  set(flags.f043F)
  create_slot_object(var.v10)
  wait(1)
  post_type6_tag12(var.v10, 1, none, 1)
  if flag(flags.f0D38) == 1 then
    say(text.sounds, 1)
    goto stay
  end
  ask(2, text.k4606, 1)
  switch(var.answer, 0, ring, 1, stay)
  ::ring::
  object_shown(5014, 1)
  wait(20)
  if flag(flags.f0D34) == 0 then
    object_shown(5010, 0)
    clear(flags.f0D34)
    object_shown(5011, 0)
    clear(flags.f0D35)
    object_shown(5012, 0)
    clear(flags.f0D36)
    object_shown(5013, 0)
    clear(flags.f0D37)
    object_shown(5014, 0)
    clear(flags.f0D38)
    say(text.silence, 1)
    goto stay
  end
  if flag(flags.f0D37) == 0 then
    object_shown(5010, 0)
    clear(flags.f0D34)
    object_shown(5011, 0)
    clear(flags.f0D35)
    object_shown(5012, 0)
    clear(flags.f0D36)
    object_shown(5013, 0)
    clear(flags.f0D37)
    object_shown(5014, 0)
    clear(flags.f0D38)
    say(text.silence, 1)
    goto stay
  end
  set(flags.f0D38)
  object_shown(5015, 1)
  wait(20)
  say(text.awake, 1)
  ::stay::
  create_event_object(var.v10)
  clear(flags.f043F)
  return
end
