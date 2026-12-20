-- events/me361a.lua: Smugglers' Hollow (route 361a, a copy of the player's disc room 122b,
-- Robinson's shack, made by files/field/*.from). The mod's own script, in place of the
-- copied room's: only the entries below do anything here.
--
-- The copied room is the inside of a wrecked ship's hull. Its castaway (3000) and the three
-- things that go with him (1001 to 1003) are put away, as the disc's room does once he has
-- joined the crew. The player comes in at the door in the south wall, facing north.
--
--   4000          the door                  back to the ship, where it stood beside Pirate
--                                           Isle (events/add/me099.lua, around.init)
--   4001          the chest at (40, 1.7)    the Corsair's Fang (weapon 74), once
--   4500 to 4502  heaps of sailcloth
--   4503          dried fish
--   4504          a bunk
--   4505          the ledger on the desk
--   4506          the lamp
--
-- The chest is drawn open while game flag 0x860 is set: the disc room's own chest (its
-- chest number is 96), which this copy shares. While the player is here, 0x860 shows the
-- Fang's chest instead: init keeps the disc's value in 0xC21 and puts the Fang's in its
-- place, and the door puts the disc's back. 0xC22 says 0xC21 holds it, so a save made here
-- (--save-anywhere) and loaded again keeps the disc's value.
--
-- Flags: 0xC20 the Fang was taken (grant_pickup sets it); 0xC21 the disc chest's flag while
-- here; 0xC22 0xC21 holds it; 0xC23 the room has faded in since it loaded; 0xC24 the welcome
-- was shown. The bundled mods' flag ranges are listed in assets/mods/README.md.
local text = require "text/me361a"

date(2026, 12, 19, 0)

function init()
  set(flags.f043F)
  fade_layer_level(1)
  fade_layer_enabled(1)
  hollow_music()
  lend_chest()
  route_command_kind1(0, 0, 8, -44, 0)
  camera_effect1_vector1c(0, 22, -59, 0)
  clear(flags.f0C23)
  return
end

function loop()
  if flag(flags.f0C23) == 0 then
    create_slot_object(3000)
    create_slot_object(1001)
    create_slot_object(1002)
    create_slot_object(1003)
    wait(1)
    create_objects_tag1e(0, 3000, 1001, 1002, 1003)
    create_event_object(3000)
    create_event_object(1001)
    create_event_object(1002)
    create_event_object(1003)
    fn_8020170C(30)
    set(flags.f0C23)
    if flag(flags.f0C24) == 0 then
      wait(15)
      say(text.welcome, 1)
      set(flags.f0C24)
    end
    clear(flags.f043F)
  end
  return
end

-- The hollow's music: the Shrine Island dungeon's, with the copied room's own sounds.
function hollow_music()
  dispatch_prefixed(files.M0250)
  dispatch_prefixed(files.m5220000)
  release_playback()
  music_request(2, 0, 30)
  return
end

-- 0x860 shows the Fang's chest while the player is here (see the top of the file).
function lend_chest()
  if flag(flags.f0C22) == 0 then
    if flag(flags.f0860) == 1 then
      set(flags.f0C21)
    else
      clear(flags.f0C21)
    end
    set(flags.f0C22)
  end
  if flag(flags.f0C20) == 1 then
    set(flags.f0860)
  else
    clear(flags.f0860)
  end
  return
end

-- And the disc room's chest gets its own back as the player leaves.
function return_chest()
  if flag(flags.f0C22) == 1 then
    if flag(flags.f0C21) == 1 then
      set(flags.f0860)
    else
      clear(flags.f0860)
    end
    clear(flags.f0C22)
  end
  return
end

function M04001()
  set(flags.f043F)
  if flag(flags.f0C20) == 0 then
    sound_effect_priority(0, 5, 7, 1)
    set(flags.f0860)
  end
  grant_pickup(74, 0xC20)
  clear(flags.f043F)
  return
end

function M04000()
  set(flags.f043F)
  create_slot_object(var.v10)
  wait(1)
  post_type6_tag12(var.v10, 1, none, 1)
  ask(2, text.door, 1)
  switch(var.answer, 0, leave, 1, stay)
  ::leave::
  return_chest()
  create_event_object(var.v10)
  convert_duration(30)
  go.fade_to_black(30)
  wait(30)
  warp_request_stage(files.me099a_sct)
  goto done
  ::stay::
  create_event_object(var.v10)
  clear(flags.f043F)
  ::done::
  return
end

-- The things to look at: Vyse says what he sees.
function look_begin()
  set(flags.f043F)
  create_slot_object(var.v10)
  wait(1)
  post_type6_tag12(var.v10, 1, none, 1)
  return
end

function look_end()
  create_event_object(var.v10)
  clear(flags.f043F)
  return
end

function M04500()
  look_begin()
  say(text.sailcloth, 1)
  look_end()
  return
end

function M04501()
  look_begin()
  say(text.sailcloth, 1)
  look_end()
  return
end

function M04502()
  look_begin()
  say(text.sailcloth, 1)
  look_end()
  return
end

function M04503()
  look_begin()
  say(text.fish, 1)
  look_end()
  return
end

function M04504()
  look_begin()
  say(text.bunk, 1)
  look_end()
  return
end

function M04505()
  look_begin()
  say(text.ledger, 1)
  say(text.ledger_1, unset)
  say(text.ledger_2, unset)
  say(text.ledger_3, 1)
  look_end()
  return
end

function M04506()
  look_begin()
  say(text.lamp, 1)
  look_end()
  return
end
