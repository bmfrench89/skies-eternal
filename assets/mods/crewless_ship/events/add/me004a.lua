-- events/add/me004a.lua: Old Tallow, the lamplighter, and his board on Sailors' Island. Written by
-- tools/mods/crewless_ship/gen_towns.py (gen_corner.py), which lists the flags: edit its texts and run it again.

function around.loop()
  if flag(flags.f07F0) == 0 then
    set(flags.f07F0)
    if byte.b6 >= 10 or flag(flags.f0C50) == 1 then
      request_file_wait(files.a004acm_mld)
      set(flags.f07F1)
      set(flags.f07F2)                       -- the next round shows it, unless the game begins in the inn
    end
  elseif flag(flags.f07F1) == 1 then
    if flag(flags.f0400) == 1 and flag(flags.f07F2) == 0 then
      set(flags.f07F2)
      corner_hidden()
    elseif flag(flags.f0400) == 0 and flag(flags.f07F2) == 1 then
      clear(flags.f07F2)
      corner_shown()
    end
  end
  loop_disc()
  return
end

function corner_shown()
  object_shown(3780, 2)
  object_shown(3790, 2)
  object_shown(4790, 2)
  object_shown(4791, 2)
  if flag(flags.f0C48) == 1 then
    object_shown(3801, 2)
    if flag(flags.f0C52) == 0 then
      object_shown(3781, 2)
      object_shown(3791, 2)
    end
  end
  if flag(flags.f0C49) == 1 then
    object_shown(3802, 2)
    if flag(flags.f0C52) == 0 then
      object_shown(3782, 2)
      object_shown(3792, 2)
    end
  end
  if flag(flags.f0C4A) == 1 then
    object_shown(3803, 2)
    if flag(flags.f0C52) == 0 then
      object_shown(3783, 2)
      object_shown(3793, 2)
    end
  end
  if flag(flags.f0C4B) == 1 then
    object_shown(3804, 2)
    if flag(flags.f0C52) == 0 then
      object_shown(3784, 2)
      object_shown(3794, 2)
    end
  end
  if flag(flags.f0C4C) == 1 then
    object_shown(3805, 2)
    if flag(flags.f0C52) == 0 then
      object_shown(3785, 2)
      object_shown(3795, 2)
    end
  end
  if flag(flags.f0C4D) == 1 then
    object_shown(3806, 2)
    if flag(flags.f0C52) == 0 then
      object_shown(3786, 2)
      object_shown(3796, 2)
    end
  end
  return
end

function corner_hidden()
  object_shown(3780, 0)
  object_shown(3790, 0)
  object_shown(4790, 0)
  object_shown(4791, 0)
  object_shown(3781, 0)
  object_shown(3791, 0)
  object_shown(3801, 0)
  object_shown(3782, 0)
  object_shown(3792, 0)
  object_shown(3802, 0)
  object_shown(3783, 0)
  object_shown(3793, 0)
  object_shown(3803, 0)
  object_shown(3784, 0)
  object_shown(3794, 0)
  object_shown(3804, 0)
  object_shown(3785, 0)
  object_shown(3795, 0)
  object_shown(3805, 0)
  object_shown(3786, 0)
  object_shown(3796, 0)
  object_shown(3806, 0)
  return
end

function face_to_face()
  post_object_tag04(3790, -13.5, 32, 108, 0, 312, 0, none)
  post_object_tag04(var.v10, -23, 32, 113, 0, 118, 0, none)
  post_type6_tag12(3790, 1, none, 1)
  camera_path_targets({{0, 47, 135, -21, 42.5, 107, 1}})
  return
end

function M04790()
  set(flags.f043F)
  create_slot_object(var.v10)
  create_slot_object(3790)
  wait(1)
  post_type6_tag12(var.v10, 1, none, 1)
  camera_pose_from_live()
  face_to_face()
  if flag(flags.f0C50) == 0 then
    say(text.tallow_meets1, 1)
    say(text.tallow_meets2, 1)
    say(text.tallow_meets3, 1)
    post_type6_tag13(3790, 2, none, 1)
    say(text.tallow_meets4, 1)
    post_type6_tag12(3790, 1, none, 1)
    ask(2, text.tallow_asks, 1)
    if var.answer == 0 then
      set(flags.f0C50)
      say(text.tallow_yes, 1)
    else
      say(text.tallow_no, 1)
    end
  else
    clear(flags.f07F3)
    if flag(flags.f0C40) == 1 and flag(flags.f0C48) == 0 then
      moll_hangs()
    end
    if flag(flags.f0C41) == 1 and flag(flags.f0C49) == 0 then
      teague_hangs()
    end
    if flag(flags.f0C42) == 1 and flag(flags.f0C4A) == 0 then
      ansa_hangs()
    end
    if flag(flags.f0C43) == 1 and flag(flags.f0C4B) == 0 then
      hale_hangs()
    end
    if flag(flags.f0C44) == 1 and flag(flags.f0C4C) == 0 then
      voss_hangs()
    end
    if flag(flags.f0C45) == 1 and flag(flags.f0C4D) == 0 then
      hush_hangs()
    end
    if flag(flags.f0C51) == 0 and flag(flags.f0C48) == 1 and flag(flags.f0C49) == 1 and flag(flags.f0C4A) == 1 and flag(flags.f0C4B) == 1 and flag(flags.f0C4C) == 1 and flag(flags.f0C4D) == 1 then
      set(flags.f0C51)
      say(text.tallow_all1, 1)
      say(text.tallow_all2, 1)
    elseif flag(flags.f07F3) == 1 then
      clear(flags.f07F3)
    elseif flag(flags.f0C40) == 0 then
      say(text.tallow_moll, 1)
    elseif flag(flags.f0C41) == 0 then
      say(text.tallow_teague, 1)
    elseif flag(flags.f0C42) == 0 then
      say(text.tallow_ansa, 1)
    elseif flag(flags.f0C43) == 0 then
      say(text.tallow_hale, 1)
    elseif flag(flags.f0C44) == 0 then
      say(text.tallow_voss, 1)
    elseif flag(flags.f0C45) == 0 then
      say(text.tallow_hush, 1)
    elseif flag(flags.f0C52) == 1 then
      say(text.tallow_home1, 1)
      say(text.tallow_home2, 1)
      say(text.tallow_home3, 1)
    else
      say(text.tallow_comes1, 1)
      say(text.tallow_comes2, 1)
      ask(2, text.tallow_comes_ask, 1)
      if var.answer == 0 then
        fade_to_black(30)
        wait(30)
        camera_effect_end(1)
        create_event_object(3790)
        create_event_object(var.v10)
        ship_route_warp_start(files.me584a_sct)
        jump(to_the_ship)
      end
      say(text.tallow_comes_no, 1)
    end
  end
  camera_effect_end(1)
  post_object_tag04(3790, -13.5, 32, 108, 0, 346, 0, none)
  post_type6_tag12(3790, 0, none, 1)
  create_event_object(3790)
  create_event_object(var.v10)
  clear(flags.f043F)
  return
end

function to_the_ship()
  return
end

function moll_hangs()
  say(text.moll_brings, 1)
  fade_to_black(15)
  wait(15)
  post_object_tag04(3790, -68, 32, 107.6, 0, 180, 0, none)
  post_object_tag04(var.v10, -19.5, 32, 112, 0, 280, 0, none)
  post_type6_tag12(3790, 0, none, 1)
  camera_path_targets({{-54.2, 49.5, 146.6, -57.6, 45.5, 104.6, 1}})
  fn_8020170C(15)
  wait(20)
  go.post_type6_tag13(3790, 3, none, 1)
  wait(48)
  object_shown(3781, 2)
  object_shown(3791, 2)
  go.sound_effect_priority(0, 5, 7, 1)
  wait(40)
  object_shown(3801, 2)
  set(flags.f0C48)
  set(flags.f07F3)
  wait(20)
  say(text.moll_hung, 1)
  fade_to_black(15)
  wait(15)
  face_to_face()
  wait(2)
  fn_8020170C(15)
  wait(15)
  return
end

function teague_hangs()
  say(text.teague_brings, 1)
  fade_to_black(15)
  wait(15)
  post_object_tag04(3790, -61.2, 32, 107.6, 0, 180, 0, none)
  post_object_tag04(var.v10, -19.5, 32, 112, 0, 280, 0, none)
  post_type6_tag12(3790, 0, none, 1)
  camera_path_targets({{-50.12, 49.5, 146.6, -52.16, 45.5, 104.6, 1}})
  fn_8020170C(15)
  wait(20)
  go.post_type6_tag13(3790, 3, none, 1)
  wait(48)
  object_shown(3782, 2)
  object_shown(3792, 2)
  go.sound_effect_priority(0, 5, 7, 1)
  wait(40)
  object_shown(3802, 2)
  set(flags.f0C49)
  set(flags.f07F3)
  wait(20)
  say(text.teague_hung, 1)
  fade_to_black(15)
  wait(15)
  face_to_face()
  wait(2)
  fn_8020170C(15)
  wait(15)
  return
end

function ansa_hangs()
  say(text.ansa_brings, 1)
  fade_to_black(15)
  wait(15)
  post_object_tag04(3790, -54.4, 32, 107.6, 0, 180, 0, none)
  post_object_tag04(var.v10, -19.5, 32, 112, 0, 280, 0, none)
  post_type6_tag12(3790, 0, none, 1)
  camera_path_targets({{-46.04, 49.5, 146.6, -46.72, 45.5, 104.6, 1}})
  fn_8020170C(15)
  wait(20)
  go.post_type6_tag13(3790, 3, none, 1)
  wait(48)
  object_shown(3783, 2)
  object_shown(3793, 2)
  go.sound_effect_priority(0, 5, 7, 1)
  wait(40)
  object_shown(3803, 2)
  set(flags.f0C4A)
  set(flags.f07F3)
  wait(20)
  say(text.ansa_hung, 1)
  fade_to_black(15)
  wait(15)
  face_to_face()
  wait(2)
  fn_8020170C(15)
  wait(15)
  return
end

function hale_hangs()
  say(text.hale_brings, 1)
  fade_to_black(15)
  wait(15)
  post_object_tag04(3790, -47.6, 32, 107.6, 0, 180, 0, none)
  post_object_tag04(var.v10, -19.5, 32, 112, 0, 280, 0, none)
  post_type6_tag12(3790, 0, none, 1)
  camera_path_targets({{-41.96, 49.5, 146.6, -41.28, 45.5, 104.6, 1}})
  fn_8020170C(15)
  wait(20)
  go.post_type6_tag13(3790, 3, none, 1)
  wait(48)
  object_shown(3784, 2)
  object_shown(3794, 2)
  go.sound_effect_priority(0, 5, 7, 1)
  wait(40)
  object_shown(3804, 2)
  set(flags.f0C4B)
  set(flags.f07F3)
  wait(20)
  say(text.hale_hung, 1)
  fade_to_black(15)
  wait(15)
  face_to_face()
  wait(2)
  fn_8020170C(15)
  wait(15)
  return
end

function voss_hangs()
  say(text.voss_brings, 1)
  fade_to_black(15)
  wait(15)
  post_object_tag04(3790, -40.8, 32, 107.6, 0, 180, 0, none)
  post_object_tag04(var.v10, -19.5, 32, 112, 0, 280, 0, none)
  post_type6_tag12(3790, 0, none, 1)
  camera_path_targets({{-37.88, 49.5, 146.6, -35.84, 45.5, 104.6, 1}})
  fn_8020170C(15)
  wait(20)
  go.post_type6_tag13(3790, 3, none, 1)
  wait(48)
  object_shown(3785, 2)
  object_shown(3795, 2)
  go.sound_effect_priority(0, 5, 7, 1)
  wait(40)
  object_shown(3805, 2)
  set(flags.f0C4C)
  set(flags.f07F3)
  wait(20)
  say(text.voss_hung, 1)
  fade_to_black(15)
  wait(15)
  face_to_face()
  wait(2)
  fn_8020170C(15)
  wait(15)
  return
end

function hush_hangs()
  say(text.hush_brings, 1)
  fade_to_black(15)
  wait(15)
  post_object_tag04(3790, -34, 32, 107.6, 0, 180, 0, none)
  post_object_tag04(var.v10, -19.5, 32, 112, 0, 280, 0, none)
  post_type6_tag12(3790, 0, none, 1)
  camera_path_targets({{-33.8, 49.5, 146.6, -30.4, 45.5, 104.6, 1}})
  fn_8020170C(15)
  wait(20)
  go.post_type6_tag13(3790, 3, none, 1)
  wait(48)
  object_shown(3786, 2)
  object_shown(3796, 2)
  go.sound_effect_priority(0, 5, 7, 1)
  wait(40)
  object_shown(3806, 2)
  set(flags.f0C4D)
  set(flags.f07F3)
  wait(20)
  say(text.hush_hung, 1)
  fade_to_black(15)
  wait(15)
  face_to_face()
  wait(2)
  fn_8020170C(15)
  wait(15)
  return
end

-- The board: whoever is still wanted, one poster after the other
function M04791()
  set(flags.f043F)
  create_slot_object(var.v10)
  wait(1)
  post_type6_tag12(var.v10, 1, none, 1)
  post_object_tag04(var.v10, -78, 32, 113, 0, 90, 0, none)
  camera_pose_from_live()
  camera_path_targets({{-44, 47, 140.6, -44, 44.5, 104.6, 1}})
  wait(20)
  if flag(flags.f0C48) == 0 then
    camera_path_targets({{-61, 42.6, 121.6, -61, 40.4, 104.6, 12}})
    say(text.moll_poster, 1)
  end
  if flag(flags.f0C49) == 0 then
    camera_path_targets({{-54.2, 42.6, 121.6, -54.2, 40.4, 104.6, 12}})
    say(text.teague_poster, 1)
  end
  if flag(flags.f0C4A) == 0 then
    camera_path_targets({{-47.4, 42.6, 121.6, -47.4, 40.4, 104.6, 12}})
    say(text.ansa_poster, 1)
  end
  if flag(flags.f0C4B) == 0 then
    camera_path_targets({{-40.6, 42.6, 121.6, -40.6, 40.4, 104.6, 12}})
    say(text.hale_poster, 1)
  end
  if flag(flags.f0C4C) == 0 then
    camera_path_targets({{-33.8, 42.6, 121.6, -33.8, 40.4, 104.6, 12}})
    say(text.voss_poster, 1)
  end
  if flag(flags.f0C4D) == 0 then
    camera_path_targets({{-27, 42.6, 121.6, -27, 40.4, 104.6, 12}})
    say(text.hush_poster, 1)
  end
  if flag(flags.f0C52) == 1 then
    say(text.board_gone, 1)
  elseif flag(flags.f0C48) == 1 and flag(flags.f0C49) == 1 and flag(flags.f0C4A) == 1 and flag(flags.f0C4B) == 1 and flag(flags.f0C4C) == 1 and flag(flags.f0C4D) == 1 then
    say(text.board_empty, 1)
  end
  post_object_tag04(var.v10, -44, 32, 114.1, 0, 180, 0, none)
  camera_effect_end(1)
  create_event_object(var.v10)
  clear(flags.f043F)
  return
end
