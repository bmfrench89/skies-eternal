# 0053: Photo mode is a frozen replay with a free camera

Status: accepted (2026-12-18)

Endymion asked for photo mode after a Reddit post of "boundary breaking" shots, and a player
on Discord asked for a Source-style console with free look, FOV, map changes and the rest.
The design plan ("Photo mode and dev console: design plan", 2026-12-18) compared five scopes;
Endymion chose photo mode with a free camera, plus a Tools page in the cheats menu. Live free
look (the camera while the game runs) and a map warp are not part of it.

**Decision.**

1. **A frozen replay, not a paused game.** The game has no pause the port could borrow: tasks
   update and draw in the same callbacks. Photo mode keeps one tick with `--fps`'s frame
   replay (the aurora fork's `aurora_replay_*`, decision 0019) and redraws it every display
   frame under its own camera, while the port waits inside VIWaitForRetrace. The game's state
   never changes while it is open.
2. **That tick is drawn whole.** `cull_test_bounding_sphere` answers "visible" for every
   model during it, so turning the camera finds the scene there.
3. **A host feature that touches the game twice.** A flag read at the top of
   `cull_test_bounding_sphere`, and the view marks `render_camera_look_through` already makes
   for `--fps` (now made for photo mode's tick too). Both change nothing unless photo mode
   is opened.
4. **Pad recordings stay valid.** The game sees controller 1 released from the combo until
   it is let go after closing, and `--record-pad` writes what the game sees.
5. **The lens lives in aurora.** Zoom, the far plane and perspective fog are a replay
   override beside `aurora_replay_set_camera` (`aurora_replay_set_lens`): the far plane and
   the fog move out by the distance flown, added rather than scaled, because a tick draws its
   sky and its scene to different far planes. Leaving out the orthographic draws made in no
   task is another (`aurora_replay_hide_2d`); the HUD and the player are hidden by task
   (`aurora_replay_hide_task`), because a task's 2D also finishes shadows and tints the
   screen.
6. **No typed console.** The port is played on controllers, handhelds and phones; the tools a
   console would hold go in a Tools page of the cheats menu.

**Risks** (the prototype's questions):

- Holes when the camera turns: fields also leave parts out by reveal list, and rooms built
  for a fixed camera have no back walls.
- Sprites, particles and flares face the game's camera (turned on the CPU when drawn).
- The sky dome is drawn round the game's eye.
- Only the tick's last view is replaced.
- An unculled tick may draw random numbers a culled one would not, which would make a
  recording made with photo mode replay differently without it (checked with `--trace-rng`).
- A hold of minutes: audio streaming, disc timers, the stall watchdog (the hold calls
  `skies_crash_heartbeat`), `--fps`'s check of freed blocks.

**The prototype** (2026-12-18, the Mac, five scenes: Pirate Isle from the ship, the opening
cutscene, a battle, the Little Jack's cabin, Erinn's shop, the world map):

- The kept tick replays whole and holds for ten minutes with the game carrying on after it
  as it would have (docked on the same frame); the music keeps playing.
- The unculled tick draws no random number a culled one would not: the replay suite's shop
  session and the same session with photo mode opened write identical `--trace-rng` logs,
  captures and cards, and so do 6,700 frames of Pirate Isle with and without it.
- Rooms (the cabin, the shop) are closed boxes or end in black outside: a limit, not a bug.
- The sky dome follows the camera; a shot high above a cutscene shows its edge.
- Found and fixed: the camera's speed read the far plane at the hold (setup's default)
  instead of the view's; leaving out every orthographic draw also lost shadows' finishing
  pass and a full-screen tint; the fog stayed round the photo camera, so pulling back over
  the world map faded everything out.
- Round two (the same scenes after those fixes): shadows, tints and the HUD are right, and
  the world map pull-back shows the islands over the cloud sea. The far plane the view is
  drawn to is 60000 in every scene, so it can't scale the camera's speed: the speed grows
  with the distance flown instead. Pulling far back showed only the background where the
  sky dome and the cloud sea, drawn round the game's eye, end.
- Round three: the sky dome and the moon riding with the camera fixed the cabin. Pirate Isle
  and the cutscene draw their sky and cloud sea as scripted scrolling objects, which hold both
  and would have to be told apart one by one; moving the world map's cloud sea sideways with
  the camera broke it into tiles. So the cloud sea stays where the game drew it, and the
  camera is kept within 1500 units of the game's eye, the range every round looked right in.
  Hide level 2 can't take Vyse out of cutscenes and battles, where he is not the player task.
  The replay suite's photo session still matches the shop session's random numbers and
  captures; `--trace-gx`'s draws hash differs after the photo tick (aurora's state, not the
  pixels, which match).

Docs: [docs/photo-mode.md](../photo-mode.md).

**Time of day** (Endymion, 2026-12-22): the hour of a held tick on the world map is changed in the
replay, not by running the game again. Running the tick again at another hour would have to undo
everything a tick does (the random chain, actors, the camera), for each step of a slider the player
holds down. All an hour changes there comes from the lists `--day-night` rewrites, so their blend is
worked out by the feature and handed to aurora as colours and a direction. The cost is that the
sums of four handlers (the dome, the cloud layers, the light, the mist) are written twice, in the
game's code and in `day_night.c`; the check is a tick held at day and turned to night against the
same tick run at night. It holds, to 0.36 levels of 255 on average (docs/photo-mode.md).
