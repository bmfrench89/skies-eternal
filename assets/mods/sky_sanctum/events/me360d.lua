-- events/me360d.lua: Sky Sanctum's Six-Moon Ring (route 360d, a copy of the player's disc
-- room 028e made by files/field/*.from), reached by the Sanctum Core's star chart. An arena:
-- six rounds, one echo of a past foe for each moon in the chips' order (green, red, purple,
-- blue, yellow, silver), story battle rows 247, 248, 249, 252, 253 and 254 (enemies.lua).
-- The room's door and five things to look at keep their keys and get the Ring's parts:
--
--   4000  the door      the gate, back up to the Sanctum Core (me360b)
--   4600  the flowers   the green brazier (a line of lore)
--   4601  the flowers   the silver brazier (a line of lore)
--   4602  the doll      the champions' tablet: the trials won
--   4603  the device    the altar: a trial is chosen and begun
--   4604  the bed       the moon font: HP and MP back
--
-- Four trials, each harder: the Deckhand's from the first visit, then the Pirate's, the
-- Captain's and the Legend's, each once the one before it is won and the story has reached
-- the stage the game's own list of story stages names (unlock_choices: Ixa'taka's king,
-- flag 0x0D5; the Blue Crystal won, 0x140; the Rains of Destruction, 0x209). The enemies
-- are as strong as the trial and the party's level make them (enemies.lua), and each
-- trial rests the party less (ring_rest). After each round the player fights
-- on or leaves, which ends the trial. A lost round is the game over screen, as for every
-- story battle.
--
-- Flags (none of the disc's scripts use 0xC00 to 0xDFF):
--   0xC01  the room has faded in since it loaded (each Sanctum room clears it as it starts)
--   0xC0A  the welcome was shown
--   0xC10 to 0xC13  the Deckhand's, Pirate's, Captain's and Legend's Trials were won
--   0xC14 to 0xC17  the trial being fought, one of the four (none: no trial)
--   0xC18  a round's battle was asked for
--   0xC30 to 0xC35  the trial's rounds won so far, green to silver (0xC20 to 0xC24 are
--                   Smugglers' Hollow's)
--
-- var.v15 is 10000 when the room loads back from a battle, as in the disc's scripts.
local text = require "text/me360d"

date(2026, 12, 20, 0)

function init()
  set(flags.f043F)
  fade_layer_level(1)
  fade_layer_enabled(1)
  route_command_kind1(0, -16, -1, 19, 120)
  camera_effect5(12, 26, 41.3, none, none, none, 0)
  clear(flags.f0C01)
  return
end

function loop()
  if flag(flags.f0C01) == 0 then
    fn_8020170C(30)
    set(flags.f0C01)
    if flag(flags.f0C0A) == 0 then
      wait(15)
      say(text.welcome, 1)
      set(flags.f0C0A)
    end
    if flag(flags.f0C18) == 1 then
      clear(flags.f0C18)
      if var.v15 == 10000 then
        -- back from a round's battle, and not on the game over screen: it was won
        round_won()
        return
      end
      end_trial()
    end
    clear(flags.f043F)
  end
  return
end

-- The trial is over (won, left, or a load that came back without its battle).
function end_trial()
  clear(flags.f0C14)
  clear(flags.f0C15)
  clear(flags.f0C16)
  clear(flags.f0C17)
  clear(flags.f0C30)
  clear(flags.f0C31)
  clear(flags.f0C32)
  clear(flags.f0C33)
  clear(flags.f0C34)
  clear(flags.f0C35)
  return
end

-- Asks for the next round's battle: the first of the six not yet won.
function next_battle()
  set(flags.f0C18)
  fade_to_black(30)
  wait(30)
  create_event_object(var.v10)
  if flag(flags.f0C30) == 0 then
    request_battle(1, 247, 62, 3)
  elseif flag(flags.f0C31) == 0 then
    request_battle(1, 248, 62, 3)
  elseif flag(flags.f0C32) == 0 then
    request_battle(1, 249, 62, 3)
  elseif flag(flags.f0C33) == 0 then
    request_battle(1, 252, 62, 3)
  elseif flag(flags.f0C34) == 0 then
    request_battle(1, 253, 62, 3)
  else
    request_battle(1, 254, 62, 3)
  end
  return
end

-- A round was won: the next one, or the prize.
function round_won()
  create_slot_object(var.v10)
  wait(1)
  if flag(flags.f0C30) == 0 then
    set(flags.f0C30)
    say(text.won_1, 1)
  elseif flag(flags.f0C31) == 0 then
    set(flags.f0C31)
    say(text.won_2, 1)
  elseif flag(flags.f0C32) == 0 then
    set(flags.f0C32)
    say(text.won_3, 1)
  elseif flag(flags.f0C33) == 0 then
    set(flags.f0C33)
    say(text.won_4, 1)
  elseif flag(flags.f0C34) == 0 then
    set(flags.f0C34)
    say(text.won_5, 1)
  else
    set(flags.f0C35)
  end
  if flag(flags.f0C35) == 1 then
    prize()
    end_trial()
    create_event_object(var.v10)
    clear(flags.f043F)
    return
  end
  ring_rest()
  fight_on()
  return
end

-- The Ring restores the party between rounds: after every round of the Deckhand's Trial,
-- after the second and the fourth of the Pirate's, after the third of the Captain's, never
-- in the Legend's. Called once the round just won has its flag (0xC30 to 0xC34).
function ring_rest()
  if flag(flags.f0C14) == 1 then
    restore_party()
  elseif flag(flags.f0C15) == 1 then
    if flag(flags.f0C32) == 0 then
      if flag(flags.f0C31) == 1 then
        restore_party()
      end
    elseif flag(flags.f0C34) == 0 then
      if flag(flags.f0C33) == 1 then
        restore_party()
      end
    end
  elseif flag(flags.f0C16) == 1 then
    if flag(flags.f0C33) == 0 then
      if flag(flags.f0C32) == 1 then
        restore_party()
      end
    end
  end
  return
end

function restore_party()
  party_restore_hp()
  party_restore_mp()
  say(text.restored, 1)
  return
end

-- Between rounds: fight on, or leave (the trial ends).
function fight_on()
  if flag(flags.f0C31) == 0 then
    ask(2, text.next_2, 1)
  elseif flag(flags.f0C32) == 0 then
    ask(2, text.next_3, 1)
  elseif flag(flags.f0C33) == 0 then
    ask(2, text.next_4, 1)
  elseif flag(flags.f0C34) == 0 then
    ask(2, text.next_5, 1)
  else
    ask(2, text.next_6, 1)
  end
  switch(var.answer, 0, fight, 1, quit)
  ::fight::
  next_battle()
  goto done
  ::quit::
  say(text.quit, 1)
  end_trial()
  create_event_object(var.v10)
  clear(flags.f043F)
  ::done::
  return
end

-- The six rounds are won: the trial's prize, the first time and after.
function prize()
  say(text.cleared, 1)
  if flag(flags.f0C14) == 1 then
    if flag(flags.f0C10) == 0 then
      set(flags.f0C10)
      add_item(223)
      var.gold = var.gold + 3000
      say(text.prize_1, 1)
    else
      add_item(258)
      var.gold = var.gold + 1500
      say(text.again_1, 1)
    end
  elseif flag(flags.f0C15) == 1 then
    if flag(flags.f0C11) == 0 then
      set(flags.f0C11)
      add_item(224)
      var.gold = var.gold + 10000
      say(text.prize_2, 1)
    else
      add_item(258)
      var.gold = var.gold + 5000
      say(text.again_2, 1)
    end
  elseif flag(flags.f0C16) == 1 then
    if flag(flags.f0C12) == 0 then
      set(flags.f0C12)
      add_item(225)
      var.gold = var.gold + 25000
      say(text.prize_3, 1)
    else
      add_item(258)
      add_item(258)
      var.gold = var.gold + 12000
      say(text.again_3, 1)
    end
  else
    if flag(flags.f0C13) == 0 then
      set(flags.f0C13)
      add_item(226)
      add_item(79)
      var.gold = var.gold + 50000
      say(text.prize_4, 1)
      -- The Legend's Trial teaches Vyse Six-Moon Tempest (magic id 62, tables/six_moon_tempest.lua).
      party_learn(party.vyse, 62)
      say(text.learn_4, 1)
    else
      add_item(258)
      add_item(258)
      add_item(258)
      var.gold = var.gold + 25000
      say(text.again_4, 1)
      -- A game that won the Legend's Trial before mod version 12 gets the S-move now (it
      -- teaches nothing twice).
      party_learn(party.vyse, 62)
    end
  end
  return
end

-- Starts the trial whose flag (0xC14 to 0xC17) is set: its rules, then round one.
function begin_trial()
  clear(flags.f0C30)
  clear(flags.f0C31)
  clear(flags.f0C32)
  clear(flags.f0C33)
  clear(flags.f0C34)
  clear(flags.f0C35)
  if flag(flags.f0C14) == 1 then
    say(text.rules_1, 1)
  elseif flag(flags.f0C15) == 1 then
    say(text.rules_2, 1)
  elseif flag(flags.f0C16) == 1 then
    say(text.rules_3, 1)
  else
    say(text.rules_4, 1)
  end
  next_battle()
  return
end

-- The altar: the hardest open trial first, or an easier one.
function M04603()
  set(flags.f043F)
  create_slot_object(var.v10)
  wait(1)
  post_type6_tag12(var.v10, 1, none, 1)
  end_trial()
  if flag(flags.f0C12) == 1 and flag(flags.f0209) == 1 then
    ask(3, text.first_4, 2)
    switch(var.answer, 0, legend, 1, easier, 2, away)
  elseif flag(flags.f0C11) == 1 and flag(flags.f0140) == 1 then
    ask(3, text.first_3, 2)
    switch(var.answer, 0, captain, 1, easier, 2, away)
  elseif flag(flags.f0C10) == 1 and flag(flags.f00D5) == 1 then
    ask(3, text.first_2, 2)
    switch(var.answer, 0, pirate, 1, easier, 2, away)
  else
    ask(2, text.first_1, 1)
    switch(var.answer, 0, deckhand, 1, away)
  end
  ::easier::
  ask(3, text.pick_a, 2)
  switch(var.answer, 0, deckhand, 1, pirate, 2, more)
  ::more::
  ask(3, text.pick_b, 2)
  switch(var.answer, 0, captain, 1, legend, 2, away)
  ::deckhand::
  set(flags.f0C14)
  goto begin
  ::pirate::
  if flag(flags.f0C10) == 1 and flag(flags.f00D5) == 1 then
    set(flags.f0C15)
    goto begin
  end
  goto sealed
  ::captain::
  if flag(flags.f0C11) == 1 and flag(flags.f0140) == 1 then
    set(flags.f0C16)
    goto begin
  end
  goto sealed
  ::legend::
  if flag(flags.f0C12) == 1 and flag(flags.f0209) == 1 then
    set(flags.f0C17)
    goto begin
  end
  ::sealed::
  say(text.sealed, 1)
  goto away
  ::begin::
  begin_trial()
  goto done
  ::away::
  -- a hint when the next trial waits only on the story
  if flag(flags.f0C13) == 0 then
    if flag(flags.f0C12) == 1 and flag(flags.f0209) == 0 then
      say(text.stirring, 1)
    elseif flag(flags.f0C11) == 1 and flag(flags.f0C12) == 0 and flag(flags.f0140) == 0 then
      say(text.stirring, 1)
    elseif flag(flags.f0C10) == 1 and flag(flags.f0C11) == 0 and flag(flags.f00D5) == 0 then
      say(text.stirring, 1)
    end
  end
  create_event_object(var.v10)
  clear(flags.f043F)
  ::done::
  return
end

-- The champions' tablet.
function M04602()
  set(flags.f043F)
  create_slot_object(var.v10)
  wait(1)
  post_type6_tag12(var.v10, 1, none, 1)
  if flag(flags.f0C13) == 1 then
    say(text.record_4, 1)
  elseif flag(flags.f0C12) == 1 then
    say(text.record_3, 1)
  elseif flag(flags.f0C11) == 1 then
    say(text.record_2, 1)
  elseif flag(flags.f0C10) == 1 then
    say(text.record_1, 1)
  else
    say(text.record_0, 1)
  end
  create_event_object(var.v10)
  clear(flags.f043F)
  return
end

-- The moon font.
function M04604()
  set(flags.f043F)
  create_slot_object(var.v10)
  wait(1)
  post_type6_tag12(var.v10, 1, none, 1)
  party_restore_hp()
  party_restore_mp()
  say(text.font, 1)
  create_event_object(var.v10)
  clear(flags.f043F)
  return
end

-- The braziers.
function M04600()
  set(flags.f043F)
  create_slot_object(var.v10)
  wait(1)
  post_type6_tag12(var.v10, 1, none, 1)
  say(text.lore_green, 1)
  create_event_object(var.v10)
  clear(flags.f043F)
  return
end

function M04601()
  set(flags.f043F)
  create_slot_object(var.v10)
  wait(1)
  post_type6_tag12(var.v10, 1, none, 1)
  say(text.lore_silver, 1)
  create_event_object(var.v10)
  clear(flags.f043F)
  return
end

-- The gate, back up to the Sanctum Core.
function M04000()
  set(flags.f043F)
  create_slot_object(var.v10)
  wait(1)
  post_type6_tag12(var.v10, 1, none, 1)
  ask(2, text.leave, 1)
  switch(var.answer, 0, go_up, 1, stay)
  ::go_up::
  end_trial()
  fade_to_black(30)
  create_event_object(var.v10)
  clear(flags.f043F)
  warp_request_stage(files.me360b_sct)
  goto done
  ::stay::
  create_event_object(var.v10)
  clear(flags.f043F)
  ::done::
  return
end
