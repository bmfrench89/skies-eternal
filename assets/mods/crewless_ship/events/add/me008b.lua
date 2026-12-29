-- events/add/me008b.lua: Cinder Moll in Maramba's port, until the lantern is won. Written by
-- tools/mods/crewless_ship/gen_towns.py, which lists the flags: edit its table and run it again.

-- The disc never fights in this town. After a battle the game loads it again and keeps the flags of the visit, so
-- its people would not be put in place again, and the screen would stay black.
function around.init()
  if var.v15 == 10000 then
    clear(flags.f07F0)
    clear(flags.f0740)
  end
  init_disc()
  return
end

function around.loop()
  if flag(flags.f07F0) == 1 then
    loop_disc()
    return
  end
  set(flags.f07F0)
  if flag(flags.f0C58) == 1 then
    clear(flags.f0C58)
    if var.v15 == 10000 then
      set(flags.f07F1)
    end
  end
  if flag(flags.f0C50) == 1 and flag(flags.f0C40) == 0 then
    request_file_wait(files.a008bcm_mld)
    object_shown(3790, 2)
    object_shown(4790, 2)
  end
  loop_disc()
  if flag(flags.f07F1) == 1 then
    clear(flags.f07F1)
    set(flags.f0C40)
    apply_route_snapshot()
    camera_selector_idle()
    select_ship_map(9000)
    fn_8020170C(30)
    wait(30)
    moll_falls()
  end
  return
end

function moll_falls()
  set(flags.f043F)
  create_slot_object(var.v10)
  wait(1)
  post_type6_tag12(var.v10, 1, none, 1)
  say(text.moll_loses1, 1)
  say(text.moll_loses2, 1)
  fade_to_black(20)
  wait(20)
  object_shown(3790, 0)
  object_shown(4790, 0)
  wait(10)
  fn_8020170C(20)
  wait(20)
  say(text.moll_goes, 1)
  add_item(139)
  say(text.moll_prize, 1)
  create_event_object(var.v10)
  clear(flags.f043F)
  return
end

function M04790()
  available(flag(flags.f0C40) == 0)
  set(flags.f043F)
  create_slot_object(var.v10)
  wait(1)
  post_type6_tag12(var.v10, 1, none, 1)
  say(text.moll_greets1, 1)
  say(text.moll_greets2, 1)
  ask(2, text.moll_ask, 1)
  switch(var.answer, 0, fight, 1, stay)
  ::fight::
  set(flags.f0C58)
  fade_to_black(30)
  wait(30)
  create_event_object(var.v10)
  request_battle(1, 256, 110, 3)
  goto done
  ::stay::
  create_event_object(var.v10)
  clear(flags.f043F)
  ::done::
  return
end
