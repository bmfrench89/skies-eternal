# Live battles (prototype)

`--live-battles` turns every battle into a live one: the first playable cut of the
real-time battle mode in the development notes
("The prototype"). It is a prototype: it keeps the classic battle's own code for every
action and changes only when actions happen and who moves the leader. Without the flag
nothing in it runs (every hook returns at once), so the classic battle plays as retail.

No balance work has been done for it yet. Enemies keep the classic battle's numbers and
scripts, which were tuned for turns, so some fights and enemies are far too easy or too
hard in real time.

The flag is the only way in. The launcher and the game's Options pages offered the mode until 2.0.3;
it came out for 2.1 (Endymion, 2026-12-29), because it isn't a current focus and players took a
prototype for more than it is. A `live_battles = on` left in a player's `launcher.ini` does nothing.

The code is in `src/features/live_battle/` (`live_battle.c` runs it, `live_battle_hud.cpp`
draws its debug panel), reaching the battle through the typed calls of
`src/game/include/battle_access.h`.

## Playing it

```
skies-eternal <disc> --live-battles --save-anywhere
```

| Control | What it does |
| --- | --- |
| Stick | Move the leader (camera-relative). Other bodies, the walls and the stage's blocked cells stop them. |
| A | Strike the locked enemy, or any enemy in reach: the classic weapon attack, swung from where the leader stands. |
| R (hold) | Guard: the game's guard bit, so a hit does half. Pressed just before a weapon hit lands, a timed guard: the leader counters. Moving while guarding is slower. |
| X | Open the command ring (needs a full charge). The fight crawls (a tenth of its speed) while it is open. Magic, S-moves, Items and Focus play as scenes. B on the ring closes it. |
| L | Move the lock to the next enemy. |
| D-pad left/right | Change the leader. |
| C stick | Turn the camera around the leader (left/right) and raise or lower it. |

The panel at the top right shows each combatant's HP and readiness (`>` the leader,
`*` the lock), the round's progress to its bell, what is acting and queued, Spirit by
where it came from, and what a strike is worth. An enemy winding up has a banner at the
top (its move and target), and a red line to its target while the follow camera is on.

## How it works

- **Battle time** is counted in steps (30 a second), so a recorded session replays
  exactly. A round is 8 seconds of it; the bell rings at the end of a round at the next
  moment no action is playing, and runs the classic upkeep as it is (Spirit,
  regeneration, statuses, countdowns). Battle time stops for scene actions and the bell.
- **Readiness** fills once a round at the fight's average Quick, faster or slower by a
  combatant's own Quick (held to 0.6 to 1.6 times). Full readiness is an enemy's turn
  (its own script chooses, then it winds up), an ally's classic Attack (on the leader's
  lock or the nearest enemy), or the leader's one command charge for the ring.
- **Start modes:** a first strike starts the party full and the enemies at half speed
  until the first bell; an ambush the reverse; a normal battle spreads everyone between
  0 and 0.6.
- **Actions play one at a time** through the classic phases 3 to 5, as an order of one
  (`battle_action_start`): the hit chain reads the one acting slot and phase 3 readies
  everyone else to be hit, so the classic handlers need that context. Weapon attacks
  are live (battle time runs; the leader keeps moving unless the attack is theirs or at
  them); everything else is a scene.
- **A strike** does a share of a classic attack: the strike's time over the round's,
  times 1.5, so a leader striking without pause does one and a half classic attacks a
  round. The share is measured from the last strike (1.2 seconds until then).
- **The leader's piece** follows the model cell by cell, so the enemies' pathing and
  every area find them where they stand. When an action starts, the game's own
  placement puts each model on its cell's centre.

With `--fps-lead` and `SKIES_FPS=live=1` the leader answers the stick between the battle's steps, at
the display's rate (prototype; the development notes, "The next tick, early").
The battle itself still takes 30 steps a second, so a session replays the same with it on or off.

A walker used to stand still for a tick in five and then take a double step, and to jump back up to
8 units for a tick after setting off. The walk motion has a target of its own (the character's state
+0x110 and +0x118), which the mode never moved, and `battle_actor_move_finished` kept stepping the model
to it. `battle_slot_place` now moves it with the model (2026-12-22): no stall or jump was left in the
same run. The enemies' and allies' walks change with it, so a session with live battles recorded before
then plays out differently.

## Light hits (stage A2)

Endymion chose light hits after the first cut (2026-11-16; the design's "Light hits" and
"How a light hit lands"). A weapon blow is no longer the classic attack played as an
action: it is a **light hit**, one swing played outside the classic phases, so the
leader, the allies and the enemies can all be mid-swing at once.

- **The leader** swings on A at once, at the lock. The chain is the first swing (motion 5)
  twice, then motion 6 as its finisher: A pressed during a swing starts the next one as
  soon as the attacker is free, `strike_recovery` steps after the swing's hit; pressed
  while the rest of the last swing plays, it starts at once and replaces it.
- **The allies** on Fight walk to the leader's lock (or the nearest enemy) and swing the
  same chain again and again; their readiness now only charges commands.
- **An enemy's plain attack** winds up as before, then walks into reach and swings. If
  it is not in reach in `enemy_reach_seconds`, it plays the classic attack.
- **The hit lands from the swing's own hit event.** `battle_actor_apply_action_event`
  calls the mode (`skies_live_battle_event_begin`), which makes the attacker the acting
  slot for the moment of the landing, tests reach then (out of reach is a miss), and
  rolls the blow with the game's own resolver; the event's own code then lands it, shows
  the number and starts the reaction.
- **A blow lands only if its swing reached its hit frame.** A swing that never started
  (its character never took it up within `light_timeout`), or was cut before its hit
  frame (by a whole blow, or anything else that took its character out of the swing),
  lands nothing and the log says "dropped"; an enemy whose plain attack is dropped keeps
  half its readiness. A swing that plays `hit_margin` frames past its hit frame with no
  event, or ends by itself with none, the mode lands itself (`light_fallback`). A hit
  event that then comes late is swallowed. The hit frame
  is measured from each slot's own hit events (a party member's kept from battle to
  battle); until then it comes from the measured table in `live_battle.c` (Vyse 22 and 42
  frames into motions 5 and 6, Aika 21 and 51, Fina 43 and 51, Enrique 17 and 67), else
  `hit_frame` and `hit_frame_2`.
- **Flinches.** A light blow (a share: the leader's and the allies' strikes) starts the
  reaction only on an idle target, and not within `flinch_gap` steps of its last flinch.
  A target winding up, walking in, mid-swing or playing a classic action takes the damage
  and the number and carries on: `battle_actor_run_action_step` asks the mode
  (`skies_live_battle_quiet_hit`) before it starts the target's reaction (the dodge, the
  counter events, or event 0x0B, the hit reaction), and skips it for a quiet blow. A whole
  blow (an enemy's plain attack, or any counter) staggers its target whatever it is doing
  and cuts its swing if that has not landed; a staggered or flinching fighter neither
  walks nor swings for `stagger_steps`. Scenes are never interrupted.
- **The tail is cut.** The attacker is free `strike_recovery` steps after its hit; the next
  swing then replaces the rest of the motion. A character playing a motion reads its
  motion record only once the motion ends, so the mode switches it to its idle event
  (event 2, `battle_slot_cut_motion`) with the record put back to idle, then asks for the
  swing, which the idle event takes up about 8 frames later. Before each request the
  character gets back bit 0 of its state's +0xEC (`battle_slot_enable_actions`), which a
  hit reaction clears and a walk after it never sets again.
- **What the classic game waits for is let go.** Three waits assume the classic order of
  play, where a striker's action ends before anyone strikes back
  (the development notes):
  - a hit reaction waits for its striker's action to end (the character at its state's
    +0x48). When the striker is itself waiting in a reaction for this one, or is gone,
    or has not ended its action in `hold_cap` frames, the reaction stops waiting
    (`battle_slot_release_hold`; "stops waiting" in the log). While a classic action
    plays, only two that wait for each other are let go, after `settle_frames`: one may be
    the actor, whose move then never starts.
  - an effect a swing attaches waits for its target to react (or to start), holding its
    MLD files, and every classic action and bell waits for those
    (`battle_resources_ready`). When a light swing is over (free, its tail ended, or
    dropped), its effects still waiting are ended (`battle_slot_end_swing_effects`;
    "ends N effects" in the log): a blow that came round as if the target had reacted, a
    dropped swing's not yet started ones removed.
  - phase 5 waits for every slot's ready byte, which an idle character put back to idle
    never sets (the game's own fallback takes 240 frames a slot). In phase 5 the mode
    settles such a character after `settle_frames`, in its plain idle (event 2) or in
    the weak stance a hurt enemy idles in (event 7). Phase 4, while the action plays, has
    no fallback at all (`battle_slot_readiness_filter` leaves it out), so there an actor
    in that state would wait for good; the mode settles it the same way, and only it: the
    others' bytes are clear because they wait for its blow, and one set early leaves a
    fighter the blow knocks out standing, its fall never asked for.
  - every action waits while the character is marked busy (0x80000 at its state's +0xF0),
    which only a hit reaction's handler sets and clears. A blow that puts the character in
    another event before the reaction's wait is over (a counter) leaves the mark set, and
    the next classic action of that character never ends. The mode clears it once the
    event that took over has ended (`battle_slot_release_busy`; "busy flag" in the log).
- **A swing left in a reacting character's record is taken out.** A character in a hit
  reaction takes no request up, and plays what its motion record asks for once the
  reaction ends, even in the middle of a classic action. A swing that is over, dropped or
  never taken up while its character reacts has the record put back to idle
  (`battle_slot_cancel_request`), whichever reaction it is in: 11, a dodge (13) or the
  second reaction (32). A stagger during a swing's tail leaves the tail to end
  so. A finisher played so in a scene started the game's own counter on its target and
  held phase 5 for good.
- **Each party hit is a share of a classic blow**: its length (from the swing's start to
  the attacker being free, the battle's mean) over the round, times `leader_bonus` for the leader, so a round of
  continuous hits is one and a half classic attacks for the leader and one for an ally.
  The weapon's status is kept at that share of its chance, and the counter build-up rises
  by that share of its usual step. Enemy plain attacks are whole blows.
- **A counter** is the target's own swing back; its blow was rolled with the hit it
  answers and lands when that swing comes round.
- **A knock-out** asks for the fall (motion 14) and then retires the slot as the upkeep
  does; when a side is gone, phase 5 decides victory or defeat.
- Classic actions (scenes, and the plain attacks that could not reach) wait until no
  swing is in the air, and no new swing starts while one plays, because phase 5 puts
  every motion back to idle.

## Slow time

While the command ring is open the fight crawls at a tenth of its speed behind it: a swing in the
air goes on through its arc, a spark hangs, a blow about to land lands late. The ring, its menus,
the HUD and the camera run at full speed.

The game steps and draws in the same callbacks, so a fight that only steps one tick in ten would be
drawn one tick in ten. `src/features/live_battle/slow_time.c` keeps what a step drew instead, with
the frame replay `--fps` and photo mode use (aurora's `aurora_replay_*`), whether those are on or
not. Each tick is one of two kinds:

- **A step:** every task runs, and the tick's graphics stream is kept. Its picture is that stream
  drawn again a tenth of the way from the step before it, the ring and HUD as the tick drew them.
- **A rest:** the fight's tasks are left out of the scheduler's pass (`skies_slow_time_skips`). The
  kept step is drawn into the frame, a tenth further on each tick, without its ring and HUD and
  under this tick's camera (`aurora_replay_draw_under`); then the ring and HUD run and draw over it.

The camera runs on at full speed, so between two steps it may turn right round, as it does when it
swings to the leader's target. `aurora_replay_camera_apart` keeps its move out of the blend: each
fighter goes from where it stood to where it stands, whatever the camera did, and no turn of the
camera is taken for a cut. Where the camera does cut, the step kept won't do, since the game leaves
out what the old camera didn't see: the fight steps once under the new camera, drawn as it is, the
next step is kept, and the slowed time goes on from there.

So every picture moves, and the fight's own steps stay whole: its timing, its hits and its random
draws are those of full speed, spread out. The mode's clock, its swings' timers and its orders run
on steps only; on a rest it reads the controller, runs the ring and keeps what was pressed for the
next step. The speed eases down as the ring opens and up as it closes, over about eight ticks each
way.

The fight is every task under the battle's layer but a short list in `slow_time.c`: the ring and its
menus, the window the Magic and S-move lists open in, the gauge, the status boxes and target box, the portraits, the cameras that turn to a target,
the music's mood and the file loaders (which draw nothing, and which the menus wait for).

The ring no longer waits for the other fighters' swings to end (`ring_mid_swing`), only for the
leader's own and for a classic action; no new swing starts while it is open. If a blow landing
behind the ring takes down the leader or the last enemy, the ring closes.

With the 2.0 scene on (`SKIES_SCENE`) the step's draws pair by item as between ticks; a rest records
nothing in the scene.

There is one picture a tick while the ring is open, also under `--fps`: the camera moves 30 times a
second there.

**First runs** (Mac, 83d584d, 2026-12-22, the session 35 deck battle; the ring open from 12658 to
12804, 21 steps of the fight). Every picture could be made, no fighter, stage or sky was missing, the
HUD was never doubled, and all 199 pictures are the same with the scene on. With live battles off,
s35-sail plays as before. Four faults, fixed and run again on b6c72aa the same day:

- The Magic list opened 13 frames late and lost its text, and stayed up after the choice: its window
  (`battle_menu_display_task`) ran at the fight's speed.
- The fight stood still for the 14 pictures of the camera's swing to Vyse, taken for a cut.
- The view jumped at 12752 and drifted back over ten pictures: the camera's move was in the blend.
- Zivilyn Bane's Burst never ended (17974, ten frames after a ring closed): see phase 4 above. The log
  has the actor idle (event 2, record 0, ready 0) with nobody in a reaction, as read from the code.

A fifth showed in the second ring, whose S-move choice cuts from the close-up to the wide view (13747):
the fight stood still and the enemy was missing until the next step (13756). With the cut rule above
(e5226b9) the enemy is there from the first picture and the fight moves on. A cut is told by how far
the camera moves in a tick, not how far it turns: a swing past the leader turns up to 117 degrees in
one at 10 units, while the cuts move 33 units or more and the swings 18 at most.

**Pictures in slow time** (the same day, a ring opened over two swings at 17356, every picture looked
at). Two more faults, both fixed: when the ring's camera swung 136 degrees in one step the enemy came
into view with nothing of its own in the step before, and its body was blended from the leftover
pieces of a fighter with the same shapes (now only draws of one task pair); and for the two frames
before the ring's camera takes over, the game's own, left where the last scene had it, showed the
fight from the other side (now the follow camera holds until then). Still so: the ring's camera
flies through the leader on its way round, which fills about three pictures with their back.

**Battles to their end** (the same day): with other choices in the ring the sparring fight stopped once
more, at 16938 (two hit reactions waiting on each other during a Burst, the development notes).
With that fixed, both sparring fights run to 24,000 with every scene ending (13 and 14 of them), the deck
battle with the enemy at its real strength is over at 16650, and s35-sail's random battle is won at 21590.

## Tunables

`SKIES_LIVE` holds `name=value` pairs separated by commas, for example
`SKIES_LIVE=round=6,ring_scale=0.2,log=1`.

| Name | Default | What |
| --- | --- | --- |
| `round` | 8 | seconds of battle time a round lasts |
| `ring_scale` | 0.1 | battle speed while the ring is open (0 a full stop) |
| `slow` | 1 | the fight itself slows with the ring ("Slow time"); 0 slows only its clock, the fighters moving at full speed, as the first cuts did |
| `ring_mid_swing` | 1 | the ring opens over the other fighters' swings; 0 waits until none is in the air |
| `ring_over_effects` | 0 | 1 opens it while their blows' effect files are still loaded too. Without it the ring waits for every effect to end, which is nearly always the lull after the blows (X at 13119, open at 13154, Mac, 2026-12-23). Not yet run |
| `leader_bonus` | 1.5 | classic attacks a round a leader striking without pause does |
| `strike_seconds` | 1.2 | what a strike takes until one is measured |
| `run_speed`, `guard_speed` | 1.6, 0.7 | units a step |
| `body` | 7 | the leader's radius (5 let Vyse walk into Zivilyn Bane) |
| `guard_window`, `guard_window_per_chance` | 5, 0.1 | steps before a hit a guard press counts as timed, and more per point of counter chance |
| `windup_attack`, `windup_special` | 0.6, 1.4 | seconds an enemy winds up |
| `quick_min`, `quick_max` | 0.6, 1.6 | the readiness speed's limits |
| `start_spread` | 0.6 | readiness at a normal start: 0 to this |
| `cam_distance`, `cam_height`, `cam_look_height` | 48, 26, 10 | the follow camera |
| `ring_camera` | 1 | the camera while the ring is open: 1 stays behind the leader's back, pulled back until everyone is in the picture (Endymion, 2026-12-22), 0 the game's close-up of the leader |
| `ring_cam_near`, `ring_cam_far`, `ring_cam_side`, `ring_cam_rise`, `ring_cam_shift` | 62, 150, 0.35, 0.7, 8 | how far behind the leader that is, at least and at most; how far round from straight behind (radians), so the leader doesn't hide the target; its height for each unit back; how far it stands to the left, so the ring covers nobody (more or less when a fighter would be cut off) |
| `cam_target_weight`, `cam_turn`, `cam_ease`, `cam_orbit` | 0.4, 0.06, 0.18, 0.05 | how it frames the lock and moves |
| `aspect` | 1.333 | the picture the overlay's lines are drawn over, width over height |
| `flip_x`, `yaw_sign`, `yaw_offset` | 0, 1, 0 | calibration of the stick and the models' facing (right as they are: checked on the deck) |
| `walk_motion` | 1 | play the walk motion while moving |
| `move_during_actions` | 1 | the leader moves while others act |
| `ring_needs_charge` | 1 | X needs a charge |
| `auto_lock` | 1 | the lock moves on when its target falls |
| `log` | 1 | log every action, bell, hit and timed guard (`skies::live`); 2 adds a phase trace (a line when the phase, step, acting slot, acting task or waits change, and every 300 frames with each slot's state and what the scheduler waits on while none does), a line when what `battle_loaders_idle` waits on changes (with the MLD files held) and the leader's position every 10 frames; 3 adds a line a frame for each swing in the air (its stage, motion record, ready byte and character state) and a line when a character's state, record, ready byte, +0xEC bit 0 or +0x134 changes (with +0xEC, +0xF0, its event handler's step and whom a reaction waits for) |
| `autoplay` | 0 | the leader plays themself: walks to the lock and strikes |
| `autoplay_ring` | 0 | and opens the ring with a charge once every this many rounds (the autopilot's `cast` plays it) |
| `autoplay_guard` | 2 | and guards weapon hits aimed at them: 1 holds R, 2 presses it again and again (timed) |
| `light_hits` | 1 | weapon blows are light hits (below); 0 plays them as classic attacks, as the first cut did |
| `strike_recovery` | 8 | steps after a light hit's hit before the attacker is free (the next swing replaces the rest of the motion) |
| `light_timeout` | 90 | frames a swing may wait to start, or play, before the mode stops waiting for it |
| `light_fallback` | 1 | land a light hit whose swing played through its hit frame with no hit event |
| `hit_frame`, `hit_frame_2` | 23, 43 | frames into motion 5 and 6 a blow lands, for a fighter with no measured hit frame |
| `hit_margin` | 6 | frames past the hit frame the mode waits for the hit event before landing the blow itself |
| `flinch_gap` | 45 | steps after a flinch before a light blow flinches that target again |
| `stagger_steps` | 15 | steps a flinching or staggered fighter neither walks nor swings |
| `tail_cut` | 1 | a party member's next swing cuts the rest of its last; 0 waits for the motion to end |
| `quiet_hits` | 1 | a light blow on a busy target skips the game's reaction; 0 always plays it |
| `hold_cap` | 60 | frames a hit reaction waits for its striker's action to end before the mode lets it go |
| `settle_frames` | 12 | frames an idle character may keep its ready byte clear in phase 5 (in phase 4 only the acting one) before the mode sets it |
| `light_steps` | 20 | a party light hit's length in steps until one is measured (it sets the hit's share) |
| `ally_fight` | 1 | allies close with their target and strike continuously |
| `enemy_walk` | 1 | an enemy's plain attack walks into reach |
| `enemy_reach_seconds` | 4 | and plays the classic attack (which paths) if not in reach by then |
| `ai_speed` | 1.2 | units a step an ally or enemy walks |
| `from` | 0 | battles set up before this frame stay classic, so a replay can reach a later battle (the s35-sail battle: `from=13500`) |
| `hud` | 0 | keep the battle HUD up through actions (below): 1 the SP gauge and the leader's status box, 2 the gauge and all four boxes |

## Keeping the HUD up

The classic battle shows its HUD only while a command is chosen: the SP gauge at the top
and the chooser's status box (level, HP, MP) beside the command ring. Once actions play,
the gauge gives way to the action banner or nothing, and the box goes with the ring. In
a live battle actions play all the time, so a viewer never sees HP and SP move.
`SKIES_LIVE=hud=1` keeps the gauge and the leader's box on screen for the whole battle;
`hud=2` keeps all four party boxes, side by side as the ring's X view lays them out.
Off by default.

- **The gauge** is `battle_gauge_hud_task` (fn_80027C04), which draws when
  `battle_frame_counter_phase` returns 0 (phase 1, choosing) and hides otherwise. With
  `hud` on, `skies_live_battle_gauge_phase` turns a hidden phase into 0 while a live
  battle runs, so the gauge stays and its value animates as Spirit comes and goes. A
  phase that shows an action banner (Sacri, Burst, an S-move's name) is left alone, so
  the banner still replaces the gauge while it is up, as in the classic battle.
- **The boxes** are a second copy of the ring's status panel (`battle_status_panel_task`,
  0x80022F74) made by `battle_party_panel_open` when the live battle starts, under the
  battle's interface task, and drawn by `hud_panel_task` in `battle_access.c`. The ring's
  panel copies the members' rows once, when it opens; this one refreshes them every frame
  from the members (HP, MP, level, status icons), so the box follows every hit.
- **While the ring is open** the copy goes on drawing and the ring's own panel draws
  nothing (`battle_party_panel_drawing`), so the two never overlap. The boxes stay
  through the ring's opening, its lists and its target selection (where the ring hides
  its panel); with `hud=1`, the ring's X view still shows all four. (A first cut hid the
  copy while the ring existed: the boxes blinked out for a tick as the ring opened,
  before its panel drew, and were gone through target selection.)
- **At the battle's end** (victory, loss or running) `battle_party_panel_close` frees the
  copy's sprites and ends its task with the rest of the battle's interface, so nothing is
  left on the results screen.
- Damage numbers and MISS still show where they did.
- **Their size.** At full size the four boxes covered the top third of the picture and much
  of the fight (Endymion, 2026-12-07: "they obscure so much of the gameplay"). With
  `--widescreen` they are drawn at half size by default (`SKIES_LIVE=hud_scale=0.5`; `1`
  gives the full-size boxes): `hud_panel_task` sets `skies_widescreen_pin_scale` around its
  draws, which shrinks every piece the box drawer pins left towards the first box's
  top-left corner (22, 114 in the 640x480 frame) before the pin moves it to the frame's
  left edge. All four then make a strip about 300 by 72 under the SP gauge's left end, and
  `hud=1`'s single box is the first of them; the middle of the picture stays clear.
  Without `--widescreen` the boxes keep their size (the 2D pieces are only rewritten in
  a wide frame). The ring's own box, when the ring is open, keeps its size.

Confirmed on the Mac (2026-12-07):

- **The deck battle** (the test battle below, `hud=1` and `hud=2`): the gauge and boxes stay
  through strikes and the Cutlass Fury S-move; Sacri, Burst and the S-move's name still
  replace the gauge while they show; the ring's own box alone while the ring is open.
- **The `s35-sail` random battle** without a cheat, through `--easy-until 13500` (the
  replay wins the deck battle at 12115 with `--easy-battles`; the random battle at 15311
  plays as the game does): HP drops show in the boxes as the blows land (Aika 1953 to
  1603 at 16905, Vyse down to 36), status icons appear, the box follows the leader when
  Fina takes over, and frame-by-frame captures across a camera cut show no flicker.
- **The end:** the deck battle with `--easy-battles` won at 12498; the boxes and gauge
  went with the battle, and the victory poses and results screens were clean.
- **Classic battles unchanged:** the `s35-sail` classic run captured every 50 frames
  from 15200 to 16600 on this build and on main differs only by GPU noise (up to 40
  pixels a frame, as two runs of one build do).
- **Not the HUD's:** the `s35-sail` live battle without a cheat stalls at frame 20513 with
  `hud` off as well: enemy 7, unable to reach Vyse, falls back to a classic attack, and
  phase 4 waits on it (`battle_slot_task_paired_interaction`, waits 0x201) from then on.

## The test battle

The deck encounter at frame 12114 of the card35 session,
Vyse, Aika, Fina and Enrique against Zivilyn Bane: replay `pad35.txt` cut at the battle
so the controller (or `autoplay`) takes over there. Keep only the lines up to frame 12100
and end with an all-released line (`12100 0000 0 0 0 0 0 0 0 0`). Pass the session's own
`--no-encounters`: without it the replay meets a random battle at frame 4364 that the
session never had, and the live battle takes the controller there.

```
SKIES_LIVE=log=1,autoplay=1,autoplay_ring=1 skies-eternal --disc <disc> --fast \
  --card-dir <a copy of card35> --cheat cheat35.txt --replay-pad pad35-cut.txt \
  --save-anywhere --no-encounters --live-battles --sparring-from 12114 \
  --autopilot ring.ap
```

`ring.ap` plays the ring with the autopilot's `cast` ([autopilot.md](autopilot.md)). On
the ring RIGHT is S-move and RIGHT RIGHT Magic; then A opens the list, A picks and, 40
frames later, A takes the target (a line one A short leaves the ring open on the target):

```
at 12330
queue 0 RIGHT RIGHT A A 40 A
queue 0 RIGHT A A 40 A
queue 0 RIGHT RIGHT A DOWN A 40 A
cast 8000
```

`--capture` writes the game's picture before the overlay is drawn, so its PNGs have no
debug panel or banners; take those from the window of a run with `--window
--pace-after-replay`.

## What the second pass found

Runs on the Mac (2026-11-16): the deck battle (`SKIES_LIVE=log=2,autoplay=1,round=8`,
17,500 frames) and the `s35-sail` random battle (`log=2,from=13500`) with the rules above.

| Question | Answer |
| --- | --- |
| Dropped swings against the fallback | No blow was landed by the mode in either battle: every landed blow came from its swing's own hit event (Enrique's motion 6, whose event comes 67 frames in, now waits for it). Dropped: 2 in the random battle and 13 in the deck run (130 blows landed), 12 of them swings cut by a whole blow before their hit frame (Fina's slow first swing most often) and 3 the deck enemy's swings never taken up. |
| Flinches | Light blows flinched only idle targets: in the random battle 11 flinches against 33 quiet blows (damage and number, no reaction), 9 staggers from whole blows; in the deck run 9 flinches and 18 staggers (the deck enemy's blows and the counters). Scenes played through untouched. |
| Chain timing and strike length | Vyse's chain: a swing starts 25 to 30 frames after the last (motion 5, 5, then 6). Party motion 5 hits 11 to 48 frames in (24 on average) and is free 20 to 110 steps after its start (41 on average, longer when the swing was held up by a blow); motion 6 hits at 34 to 62 and is free at 44 to 76. A party hit took 39 steps on average for its share. |
| Victory with no hang | Yes. The random battle ran to its end in 76.3 s of battle time and 9 bells: five enemies (two brought by Call Allies) knocked out and retired, the last one ran away, and the battle closed (frame 21201). The deck battle played 7 Bursts, each done in about 290 frames, and 11 bells in 17,500 frames, with no stall. |
| Bell spacing | Random battle: 11.5, 17.0, 24.0, 35.2, 41.4, 51.6, 63.5, 69.2, 76.2 s (gaps 5.5 to 12.1 s, 8.1 on average). Deck: 11.4, 18.9, 24.8, 35.9, 43.9, 51.6, 57.5, 65.9, 73.4, 81.9, 89.6 s (gaps 5.9 to 11.1 s, 7.8 on average). The round stays 8 s; a bell waits for scenes and the swings in the air. |

Stalls fixed on the way:
two reactions waiting on each other (the deck's second Burst never ended), a dropped
swing's effect holding its MLD files (the random battle stopped after a kill), a walk
after a reaction that took no swing, phase 5 waiting 240 frames a slot for an idle
character's ready byte (also in a hurt enemy's weak stance, 640 frames), and a finisher
replayed in a scene from the record its staggered tail left behind, whose game counter
held phase 5 for good.

## What the light hits test found

Runs on the Mac (2026-11-16): the deck battle (`SKIES_LIVE=log=1,autoplay=1,round=8`, the
test battle above) and the `s35-sail` random battle (four plants and Tsuraks, no
sparring, `from=13500`; the regress session's autopilot cut to `sail 1600 guard`, so that
it stops before the battle: in battle its Guard presses are D-pad left, which changes the
leader).

| Question | Answer |
| --- | --- |
| 1. Does a swing played outside an action fire its hit event? | Yes. Every party member's and the enemies' swings fired `battle_actor_apply_action_event`, and the event's own code landed the blow, showed the number and played the reaction: 80 of 90 blows in the deck run, 21 of 22 in the random battle. The rest the mode landed at the swing's end: swings that two characters aimed at each other at once (neither event fired), and swings asked for while their character was held by blows. |
| 2. Do the HP, number and reaction show; do swings overlap? | Yes: HP drops, the numbers and MISS show, and the four party members and an enemy swing at once (`a2-overlapping-swings.png`). |
| 3. How long is a light hit; does the chain read as one-two? | Vyse's first swing hits 23 frames in and ends at 52; the second (motion 6) hits 43 frames in and ends at 78, so a one-two is two blows 1.2 s apart, 2.2 s in all. Aika's and Fina's swings take 47 to 54 frames from the ask, the deck enemy's 23. |
| 4. Do allies and enemies walk into reach? | Yes. Allies walk to the lock and swing again and again; the enemies' plain attacks wound up, walked in and swung (none fell back to a classic attack). Bodies stay apart; swings at a target that has just fallen or moved away miss ("out of reach"). |
| 5. Do counters work? | Yes: "will counter", then the counter swing, whose hit event lands it (the deck enemy's counters on Aika and Fina, Vyse's after a timed guard: `a2-counter.png`). |
| 6. Knock-outs and victory? | Yes. Each enemy falls and is retired, an enemy brought by Call Allies too, an enemy ran away (its Run scene played), and "a side is gone ... phase 5 decides" led to the victory poses and the results screen (`a2-knock-out.png`, `a2-victory-pose.png`, `a2-victory-results.png`). No hang, no FATAL. |
| 7. Does the round still feel like 8 s? | On average: bells came 6 to 10 s of battle time apart, 7.7 to 8.0 s on average. A bell waits for the swings in the air (up to about 2 s), and the carry cap then shortens the next round, so the rounds alternate long and short. |

Fixed on the way:

- **The swing's end was misread.** `battle_slot_readiness_filter` returns -1 when the
  ready byte is set but the character is not in the motion's state, and the mode took
  any non-zero result for done; a swing asked for from a walk also finds the byte set
  by the walk's end. Swings were cut off five frames in and landed by the mode. The mode
  now reads the character's state: a swing plays once its character is in state 4 (the
  first swing) or 8 (the second), and is over when the ready byte comes back or the
  character leaves that state.
- **A chain from the second swing hung**, and chained past `light_can_start`: motion 6
  asked for again in state 8 never restarts (`battle_slot_state_change` changes nothing
  when the motion is the same), so the leader's autoplay chained motion 6 after motion 6,
  each timing out, and with a swing always in the air no bell or classic action came. A
  chain now follows only the first swing, and only when a swing may start.
- **A waiting classic action never played**: it waits for the air to clear, and the
  allies kept swinging. No swing starts now while one waits; the deck enemy's Burst and
  its counters then came.
- **A swing asked for in state 11 is not taken up**: state 11 is one of the filter's idle
  states, which a character holds after a motion and while it takes blows; asking clears
  the ready byte that state waits on. The mode asks once the character has left it.

Left open: a swing whose character is held by a flurry of blows for its whole timeout is
still landed by the mode (one Tsurak in the random battle, seven frames before its own
knock-out); whether it should land at all is a design question.

## What the prototype found

From sixteen runs of the deck battle and a random battle on the Mac (2026-11-16):

| Question | Answer |
| --- | --- |
| Does the live scheduler run the classic actions one at a time? | Yes. Every action, as an order of one, went through phases 3 to 5 and back to the scheduler: strikes, ally attacks, the enemy's attacks and Burst, Magic and S-moves. No FATAL or ASan line in any run. |
| 1. Do movement and strikes feel right with the disc's motions? | Movement does: the run motion plays, the model faces where it goes, the stick is camera-relative, the edge of the board stops it. A strike swings in place (the hit lands 12 frames in) but takes 109 or 186 steps (3.6 or 6.2 s) end to end: the swing is 75 steps, then the target's reaction and the damage numbers. That is far too slow for an action game; strikes need their own short motion or a cut of the swing. |
| 2. Can a strike run while others act? | No, not without an action context. Everything plays one at a time, so with three allies attacking once a round each (120 to 200 steps an attack) the leader strikes about once a round and stands waiting the rest of the time. |
| 3. Do the classic handlers run one at a time, outside the round? | Yes, with one exception: enemies brought in by Call Allies (below). |
| 4. Do enemy scripts answer at any moment? | Yes: the deck enemy chose Attack and Burst at any moment, and its command survived the bells. A random battle's enemies chose Sacrum and Call Allies. |
| 5. Is one tick in ten acceptable for the ring? | Not judged yet: the runs opened the ring with the autopilot. The battle crawls behind it as intended (139 frames on the ring cost 14 steps of battle time). |
| 6. Is 8 seconds the right round? | Too short while actions are this slow: bells rang every 9 to 13 s of battle time, and each round held three or four actions. |

The bell ran the upkeep each time: Spirit rose 8 a bell (16, 24, 32, then the 37 cap)
and enemy commands came through it. Timed guards worked with autoplay's guard (1 or 2
steps before the hit), each followed by Vyse's counter. The follow camera framed Vyse
and Zivilyn Bane and handed over to the game's cameras for Burst, Magic and S-moves.

Fixed on the way: strikes went to the front of the queue (allies and enemies never
acted), a strike's damage swung with its length (now the battle's mean), bells rang back
to back after a long action (now at most half a round carries), stick left and right were
mirrored, X was lost unless pressed on the one idle frame between actions (now latched),
a queued strike stopped the leader's readiness (no ring charge), and the ring's choice was
dropped behind a waiting strike.

Two small things fixed after the runs (not rerun yet): the wind-up banner sat on top of
the game's own action-name window (both top centre; it is now a fifth of the way down),
and `autoplay_ring` above 1 never opened the ring, because the leader holds one charge
until the ring spends it (it now counts rounds: the ring with a charge once every N).

**Open: a battle freezes after an enemy calls allies.** In the random battle the replay
met at frame 4364 (four plants, `--easy-battles` before the sparring frame), two Call
Allies brought in slots 8, 9 and 10. No character task carries those slots
(`battle_slot_position` finds none), and their motion's ready byte (`lbl_80309730 +
slot * 0x10 + 9`) stays 0. Phase 5 got past it only by `battle_slot_readiness_filter`'s
240-frame timeout, which does not run in phase 4: when Vyse's strike killed slot 9, his
`battle_slot_task_targeted_interaction` waited in state 15 for slot 9 to be ready, for
good. It is likely the same freeze as spell-tests.md's classic one ("froze after an enemy
called an ally"): a port bug in how a called enemy is set up, not the live mode.
