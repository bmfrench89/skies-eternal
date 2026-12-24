# Quick moves

Four options that cut the waiting out, each off by default: with none
of them the game plays exactly as the console does, so recorded sessions replay as they
were played. `src/features/quickmove/quick_move.c` holds them; the game calls them from
the places it would otherwise run at retail speed, each call marked `skies: --quick-...`.

| Flag | What it does |
| --- | --- |
| `--quick-ladders` | Climbs ladders and ropes twice as fast. Every rung ends where the console's does. |
| `--quick-doors[=<2\|3\|4>]` | Fast-forwards a door or an exit the player starts to twice the console's speed (or 3 or 4 times), the music at its own tempo and pitch. |
| `--quick-diving` | Walks twice as fast in the diving suit (Mt. Kazai's flooded halls). |
| `--quick-moonfish` | Feeds Maria's bird every Moonfish you carry in one round at Doc's, up to its next change or story scene. Every fish's gift still comes. |

How the game climbs, dives and goes through doors is in
[game/moving-around.md](game/moving-around.md).

## --quick-ladders

A ladder is climbed rung by rung: each rung's motion carries Vyse by its own animation,
and when the motion ends the ladder state takes the pose from its last sampled frame as
the next rung's start. Simply playing the motion faster would land that last sample on
another frame, so each rung would travel a little more or less than the console's and
the error would add up over a ladder, leaving Vyse off the rung where he gets off.

So the option never changes the motion's rate. After the draw has stepped the motion's
frame as retail does, `skies_quick_ladder_skip` steps it on by one more of retail's own
steps, unless that would pass the last frame retail samples before the motion ends. Every
frame Vyse is drawn at is one the console draws, and every rung ends on the console's
last frame, so each rung moves exactly retail's distance; only every other frame is
skipped. It applies while getting on (action state 5), climbing (7), the first rung after
getting on (9) and getting off (6, which first finishes the rung in hand), and to the rope
getting-on motion (10).

On a rope there are no rungs: the rope states move Vyse 0.1 at a time and test the rope's
end after each step. The option lets them take twice as many steps a frame (and plays the
climbing loop twice as fast), so he still stops exactly at the end.

## --quick-diving

The diving suit is player variant 50500, whose row in the variant table halves Vyse's
speed, his walk and run thresholds and his walking motions' rate. Once the game has set
the movement globals from that row (`player_change_execute`, `player_route_object_setup`),
`skies_quick_diving_variant` doubles all five together. The result is Vyse's own values
on dry land, so the suit walks as fast as he does anywhere else, his feet keep pace with
the floor, and the collision code sees no speed it does not already handle.

## --quick-moonfish

Doc's Moonfish feeding is a scene of its own, `field/me260a.sct`, reached from the world
map. Each round feeds the bird one fish: "Feed the bird a Moonfish?", the fish is taken and
the count (script byte 110) goes up by one, the bird grows (0.46 on its size, float 80)
with a line from Aika and Vyse, coughs up a hairball, Aika and Doc talk about it, and the
gift for that count comes (one of 23, by the exact count). After 6, 12, 18 and 24 fish the
bird changes form instead of growing, and after 2, 14, 19, 22 and 24 a story scene plays
(14 and 22 only once the story has set flags 0x13C and 0x250; until then Doc stops at 13
and 21). Then Doc asks whether to feed another. Two dozen fish is two dozen rounds.

With the option, one round feeds as many fish as the bird can take before the next thing
that must have a round of its own: a change of form, a story scene or one of Doc's stops,
whichever comes first, or the last fish you carry. From none fed, the rounds end at 2, 6,
12, 13 or 14, 18, 19, 21 or 22, and 24. "You gave 6 "Moonfish" to Maria's bird." says how
many the round fed. The bird grows once, to the size the separate
rounds would have left it (each fish adds its own 0.46, in order), or changes form when
the round ends on a change, and then every fish's gift comes, the round's last fish's
first and the others' after it in count order. Flags, counts, items and the size are the
ones the separate rounds would have left, so a save made with the option plays the same
without it.

The change is made to the scene as it loads (`skies_field_script_patched`, in
`src/features/scripting/field_hook.c`): its bytes, from the disc or from `--scripts`, are
decompiled to Lua, `src/features/scripting/moonfish.c` adds two functions and reroutes two
lines of `doc00_main01` to them, and the Lua is compiled back (decision 0024's compiler).
`qmf_feed` runs after the round's first fish and feeds more while the count needs no round
of its own, using the scene's own tests; `qmf_gifts` takes the place of the call to
`event_chk`, runs the gift switch `hama_iget` for each extra fish's count and then
`event_chk`. The line that tells of the fish given moves from before the feeding to after
`qmf_feed` (nothing happens on screen between the two), into `qmf_say`, which says "You
gave 2 "Moonfish" to Maria's bird." and so on up to 6, the most a round can feed, and the
disc's own line for one. Those five lines are added to the scene's text table, made from
the disc's line with "the " replaced by the count, so the box's codes and quotation marks
are the disc's; where the line has other words, it keeps them and only the count goes
unsaid. The extra fish are counted in script byte 250, a slot byte the game clears on
leaving an area and the scene never uses. Where the scene's lines are not as the USA disc
has them (another disc, or a mod that changed them), the log says so and the scene plays
without the change; what mods add to it still goes in. `field_script_tests` tests the change
on a made-up scene.

## --quick-doors

Going through a door costs time the player cannot use: Vyse walks in, the screen fades,
the next area loads and fades in, and he walks out (six to ten seconds at an exit), or
a cabin door swings open and he walks through (about a second and a half). Most of
it is the game's own timing, and the load's length comes from the disc's reads
(decision 0015), so none of it is cut. Instead the option plays those frames faster: the
same frames, in the same order, with every tick as the console has it, twice as many to
the second (`--quick-doors`; `--quick-doors=3` and `=4` for three and four times, which the
launcher's Gameplay > Quick doors offers as 2x, 3x and 4x), as
[fast-forward](fast-forward.md) does with its button held. The music and the sound keep
their own tempo and pitch.

It works through fast-forward's game speed: while a door runs, `skies_quick_doors_speed`
says the door's speed, and `skies_fast_forward_frame` runs the game at the faster of that
and the player's own fast-forward (`skies_game_speed`), with no `>> 2x` in the corner (a
held button's speed shows, if it is faster). So, as
under fast-forward, the sound keeps real time: the music does not speed up, a door's
creak and footsteps play at their own pitch, and anything the game waits on the sound for
takes its real length, so the game is a few ticks off where a run at the console's speed
would be after it. `--record-pad` notes each change (`# fast-forward FRAME 2`), and a
replay plays the recording's speeds and starts no door of its own, so a session replays the same
with it on or off. `SKIES_QUICK_FROM=<frame>`, which turns the quick options on only from
that presented frame, is the exception: with it set, a replay's doors from that frame on
run fast, to try the option on a recorded session. Under `--fast`
without `--pace` there is nothing to speed up (the game already runs as fast as the host
can), and the option does nothing.

Until 2026-12-16 the option held `--pace`'s clock to twice real time instead
(`skies_pace_speed`), so the sound, made per tick, came out twice as fast and pitched up,
as an emulator's fast-forward sounds; it worked only under `--fast --pace`.

What counts as a door is the script's to say. Pressing A at an object, walking into an
exit or reaching a route marker starts one of the area script's numbered entries
(`script_entry_select_number`), and only the player's actions start entries that way: a
scene starts its own by name, and none starts while another is running. When the area's
script is loaded, `skies_script_entry_kind` (src/formats/script_data.c) decodes every
instruction each numbered entry can reach, on every branch, and notes whether it can
swing a door (`post_type6_tag14`, which plays the door object's
`script_cmd_animate_volumes`), change the stage (`warp_request_stage`) or show a message
(`say`, `ask`, `print_text`, the message panels: every instruction that names message
text). An entry that can do neither of the first two is never sped up: a conversation, a
chest, a lever.

- An entry that swings a door or warps and can show **no** message fast-forwards from its
  start, Vyse's walk through the doorway included.
- One that **can** also show a message (a cabin door whose other branch says "Damn… The
  door's locked.", a "What will you do?" before leaving) is armed instead, and
  fast-forwards only from the moment it swings the door, starts a fade or warps (the
  script commands call `skies_quick_door_command`), and only if it has shown no message
  before then. The branch that only says "locked" plays at the console's speed, and so
  does a scene with lines that opens a door, and a choice before leaving.

The fast-forward ends at the first of:

- after a warp, the next area being ready (`field_mode_setup` done, `lbl_803473E8` back
  to 1) with no fade running, or the end of a fade that runs then, so whatever that area
  does once Vyse is there plays at the console's speed;
- with no warp, the door's entry having ended with the player in control again;
- a message showing, or the main mode changing (a battle);
- a door that has not taken the player's control within 30 frames, and 600 frames in all.

A door a cutscene opens is part of the cutscene's script, not an entry the player
started, so it plays at the console's speed.

## Doors at normal music speed (2026-12-16)

The opening route from 14000 to 26000 on the Mac, `--fast --pace`, `SKIES_QUICK_FROM=14000`,
`--dump-audio`, with the option off, at 2x and at 4x:

| Door | Frames | Off | 2x | 4x |
| --- | ---: | ---: | ---: | ---: |
| Cabin door M04101 | 23 | 751 ms | 356 ms | 179 ms |
| Cabin door M04100 | 23 | 751 ms | 355 ms | 180 ms |
| Door M04102 | 64 | 2,119 ms | 1,038 ms | 520 ms |
| Deck door M04104 | 170 | 5,689 ms | 2,823 ms | 1,413 ms |
| Exit M04105 | 161 | 5,506 ms | 2,731 ms | 1,367 ms |

- **The music** through the first cabin door lines up with the run at the console's speed,
  with no drift, at 2x and 4x; each door makes about as much sound as its real time
  (32 samples a millisecond), plus 35 to 50 ms from timing to the tick. The sound card
  (silenced) had no underrun and the host never fell behind, at 2x or 4x.
- **Changes of music:** at the exit the old area's sound fades over the same real time and
  the next area's starts about 1.2 s after arriving, at 1x, 2x and 4x alike. At the deck
  door the old area's sound is cut when the next area loads, at 1x too; at 4x it is a little
  louder when cut, as the load comes sooner, and at 2x it has nearly faded by then.
- **Nothing else:** with the option off, the random-number trace and the dumped sound are
  main's. With it on, the random-number trace is the same at 2x and 4x (nothing on this
  route waits on the sound in a door). A session recorded with it replays the same, and
  an ordinary replay starts no doors.
- **Without `--fast`** (the launcher's way), replaying the same recording with
  `SKIES_QUICK_FROM`: both cabin doors ran fast (385 ms each), and nothing crashed; the
  replay then drifted (without `--fast` the disc's timing is the host's), so no exit was
  reached in that mode.

## What it was tested on (2026-11-20)

Each option was run against the same route with it off, on the Mac, `--fast`:

- **Ladders** (`--trace-action`, the opening route): Alfonso's ship's ladder, from getting
  on (frame 24855) to standing on the deck below, 371 frames off and 217 on; the Little
  Jack's (from 33635, the option from 33400), 261 and 143. Every rung ended at the same
  height (8 units apart, 39.912 down to -48.088 on Alfonso's ship), and Vyse stepped off
  and stood at the same spots ((127.5, -48.088, 113.4) and (130.5, -48, 113.4); on the
  Little Jack (53, 56, 0) and (41, 64, 0)). Ropes were not on either route.
- **Diving** (session 36's pad to frame 8380, then the autopilot across the flooded hall,
  with `SKIES_QUICK_FROM=8300`): 2,514 frames of walking off, 1,289 on, along the same
  path (no point more than 10 units from the other run's), with no waypoint skipped.
- **Doors** (paced, `--pace-from`): on the opening route from 14000 to 26000, five fast-
  forwards (both cabin doors of Alfonso's ship, whose other branch says the door is
  locked, from their swing; a silent door; the door out to the deck; an exit), and on
  session 36 the Mt. Kazai exit at 37670. With the Mac busy with other runs (it ran the
  replay suite's opening at about 60 frames a second unpaced), each played in 52 to 57%
  of the game's time: a cabin door's 23 frames (768 ms) in 369 to 397 ms, the deck door's
  170 (5.7 s) in 2.8 s, the Mt. Kazai exit's 98 (3.3 s) in 1.9 s. The random-number trace
  of every frame and every capture were identical with the option on and off, on both
  routes.
