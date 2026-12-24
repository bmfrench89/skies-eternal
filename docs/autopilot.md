# The autopilot

For following a whole session by its goals rather than its frames (a regression run that
survives timing changes), see the pilot: [routes.md](routes.md). It shares the
autopilot's steering.

`--autopilot <file>` plays controller 1 from a script of waypoints and button presses
(`src/devtools/autopilot.c`). Use it to cover stretches of the game between hand-played
sessions. A session someone played gives the script: `tools/routes/waypoints.py` turns
its `--trace-pos` and `--record-pad` files into one.

Endymion plays with `tools/run/play.sh`. It runs the newest build across the checkout and
its worktrees with the play-session flags (`--fast --pace --save-anywhere`, the card and
the no-encounters cheat). It records each session to the next free `padN.txt` and
`posN.txt` in the play folder (`SKIES_PLAY`, default `~/projects/skies-play`).

```bash
build/macos-beta/skies-eternal ... --fast --card-dir <card> --record-pad pad.txt --trace-pos pos.txt
tools/routes/waypoints.py pos.txt --from 9224 --to 14000 --pad pad.txt > walk.ap
build/macos-beta/skies-eternal ... --fast --card-dir <same card> --autopilot walk.ap
```

Before the script's `at` frame, the controller (or `--replay-pad`) plays. Afterwards
the autopilot does, until its last step or until it gives up.

## Commands

One per line; `#` starts a comment.

| Command | Does |
| --- | --- |
| `at FRAME` | Leaves the controller in charge until this presented frame. |
| `goto X Z [RADIUS]` | Walks until within RADIUS (default 8) of X, Z on the ground plane (the x and z that `--trace-pos` writes). |
| `face HEADING` | Turns the player to a heading (65536 to a turn, as `--trace-pos` writes it) with one-frame taps of the stick, so the player barely moves. |
| `press BUTTONS [N] [walk]` | Holds BUTTONS (`A`, `B+X`, `START`, ...) for N frames (default 4), then releases them for as long. With `walk`, it also pushes the stick the way the player faces while they're held. |
| `mash BUTTONS N` | Presses BUTTONS every 20 frames for N frames, for dialogue. |
| `hold BUTTONS\|- X Y N` | Holds BUTTONS (or none) and the main stick at X, Y (-127 to 127) for N frames. |
| `wait N` | Releases everything for N frames. |
| `roam N` | For N frames: with free control, walks, turning the stick an eighth every 90 frames and pressing nothing; without it (a scene, a message), presses A every 40 frames; in battle, presses A every 20, so the party attacks. A soak test for random encounters. |
| `walkto X Z [RADIUS [SPACING]]` | Walks to X, Z (default radius 8) by a path planned on the game's own collision, over ground no session walked (below). SPACING is the planning lattice's (default 2). If the player stops making progress for 90 frames it plans again from where it stands; after three such replans in a row it stops. |
| `navmap FILE [REACH [SPACING]]` | Writes every point the player can walk to within REACH (default 400) of where it stands as `x z y` lines. `tools/routes/navmap.py FILE out.png` draws them, shaded by height. |
| `navprobe X Z Y` | Logs what the floor query, the footprint test and the object volumes say at X, Z from height Y, mesh by mesh: for finding why a map stops short. |
| `sailto X Z [RADIUS [Y]]` | Flies the ship on the world map to X, Z (default radius 40): the stick turns it in place towards the target (stick right turns it counter-clockwise in world angles, about 1.8 degrees a frame), then flies forward. With Y it climbs (R) or descends (L) to that altitude: an island answers A only at its own height and facing it. |
| `skyto X Z [RADIUS [Y]]` | As `sailto`, by a path planned on the ship's own sky test, around islands and the barrier walls the ship's class can't pass (below). It plans at altitude Y, or the ship's own. If the ship gets no closer to a corner for 1800 frames it plans again; after three replans it stops. |
| `skymap FILE [REACH [SPACING [Y]]]` | Writes the ship's sky test over a square REACH (default 1500) to each side of the ship, SPACING (default 20) apart, at altitude Y (default the ship's), as `x z ok surface surface_y flags` lines. `tools/routes/skymap.py FILE out.png` draws it: open sky blue, barrier walls orange, anything else refused grey. |
| `turn KEY...` | In battle, waits for the next party member's command ring to take input, then presses each key (a button name, or `B+X`) for 4 frames, 24 frames apart; a number waits that many frames instead. One line a turn, so a script casts a chosen spell or S-move each turn. Logs the frame and party slot of each turn. |
| `queue SLOT KEY...` | Adds a turn, as `turn` takes its keys, to party slot SLOT's queue (0 to 3, the battle order). Not a step: `cast` plays it. |
| `cast N` | For N frames in battle, each time a member's command ring opens, plays the next turn of that member's queue, and Guard once it is empty. Guard goes by the ring's cursor (LEFT once it rests, A once it has moved, each pressed again if dropped), as `oracle.py replay --cast` does: a ring still swinging in drops presses. A queued turn whose keys were all dropped (the ring never left its input state) is played again. A member who loses a turn (knocked out, asleep) keeps its queued casts. |
| `cast N loop` | (fork) As `cast`, but each member's queue starts over once played through, and outside battle A is pressed every 40 frames while the player has no control (a message, or a choice, which takes its first option). One step plays a run of battles and the messages between them, such as the Sky Sanctum's arena rounds with a fixed pattern a member. |
| `revive SLOT KEY...` | (fork) For `cast`: when party slot SLOT's turn comes and another member is knocked out (the lowest slot if several, and not one that another revive turn of the same round chose), the turn plays KEY... instead (the keys that open the Item menu and pick the revive item, such as `LEFT LEFT A 30 DOWN DOWN DOWN A 40` for the third item: the first press only lights the first one), then moves the ally cursor to the fallen member and presses A. Otherwise the turn goes as before. Not a step. |
| `attack-until F` | For `cast`: before frame F, a member whose queue is empty attacks (A once the ring's cursor rests, then A on the target menu until it closes) instead of guarding. Not a step. `oracle.py replay --cast` reads the same line, so a full-phase boss fight (the party held with `--invincible-from`, the boss losing HP) plays alike in both games. |
| `sail N` | `roam` on the world map: with free control it also holds R, so the ship flies forward. |
| `roam N guard`, `sail N guard` | As `roam` and `sail`, but in battle each character chooses Guard (one step left on the command ring, then A). With `--invincible` the enemies then go through everything they do. |
| `tour WAIT N` | The map tour's step ([bot.md](bot.md)): waits up to WAIT frames for free control, then `roam`s N frames from it, as `sail` when the player is the ship. Before control it presses nothing at the title (a load that failed stays there instead of starting a new game) and A as `roam` does elsewhere. Logs `tour:` lines: control and where, each map entered, and its watchdogs (no control in WAIT frames, which ends the autopilot; 900 free frames within 10 units of one spot; 1,800 frames without control outside a battle). |

## How it steers

The stick moves the player relative to the camera, and the camera turns as the player
walks. In Pirate Isle's hideout, pushing the stick up moved the player anywhere from 0 to
270 degrees off, from scene to scene and from step to step. So the autopilot learns the
camera instead of reading it.

- The player's facing (the actor's +0x48) answers the stick within a frame, while the
  position lags behind it. Under a steady stick, the facing plus the stick's angle gives
  the camera's turn. The autopilot blends each new reading into its estimate.
- The stick's frame is mirrored against the ground's x and z. A stick angle that grows
  counter-clockwise moves the player clockwise, so the world direction is the turn minus
  the stick angle.
- If the game carried the player past a waypoint (a door's walk-in and walk-out look
  like the player's own steps in the trace), the autopilot skips ahead. It looks for a
  later `goto` of the same run that is already reached.
- If a `goto` gets no closer for 90 frames, the autopilot skips it. After three skips in
  a row it stops and logs where it stood.

## What waypoints.py writes

- **Walking.** It splits the session where the player stood still for more than 30
  frames. In each moving stretch it puts a `goto` at every corner the player turned
  (RDP line simplification, 3 units) and every 40 units along straight runs. The end of a
  stretch gets radius 2, because a ladder or a door often triggers only when the player
  walks right onto it.
- **Standing still.** Between stretches it replays the session's own input as `hold`
  lines: a ladder climbs on a held stick, and dialogue advances on A presses at the
  session's own pace.
- **Presses while walking.** A button pressed while walking becomes a `goto` to where it
  was pressed, then `press ... walk` at once. If the player was standing, a `face` to the
  session's heading comes before the press. The ladder in the hideout took A only while
  walking into it.
- **The game's own movement.** Movement made with the stick at rest is left out, so the
  autopilot doesn't try to walk a cutscene.

## Pirate Isle

The first test took Endymion's session from the hideout entrance (frame 9224) to Dyne's
office (14000), 256 lines. The autopilot ran it unattended and reached the end of the
same conversation at 14211, against 14000 by hand. Three waypoints were skipped: two at
the shop door's walk-out and one on a slope.

## Planning a walk across recorded ground

`tools/routes/navgraph.py` builds a graph from `--trace-pos` files, joining walks where
they pass within a few units at the same height, and prints the shortest walk between two
points as gotos. Give `--start-y`/`--goal-y` where an area has levels (Pirate Isle has
walkways at 0, 64, 128 and 192). It only knows ground a session walked, and the scene must
still be as it was: after Valua's attack on Pirate Isle, the autopilot following an older
session's gotos got stuck on the bridge past the windmill. `walkto` replaces it for new
ground.

## Walking new ground: walkto

`walkto` plans on the game's own collision (`src/devtools/navigate.c`; how the collision
works: [docs/game/field-collision.md](game/field-collision.md)). It asks the same floor
test the player's movement runs every frame about a lattice of points 2 units apart,
starting from where the player stands:

- a step between points must find floor under the player's centre within 3 units of the
  last, on the same mesh or one of its neighbours, as the game's own query does, so a
  bridge or a boardwalk stays itself over the ground below;
- a point must fit the whole footprint (8 units across) facing some way, and be clear
  of the solid object volumes (people, railings, crates);
- A* finds the path, preferring points where the footprint fits facing the way the path
  goes (the middle of a walkway). The path is cut to straights that clear 1.5 units on
  each side and end on the path's own level, then filled back in with a point every 2
  units;
- the autopilot steers at the first path point 5 units ahead of the nearest one, so it
  follows the path's middle without stopping at each point.

Doors and story triggers aren't in the plan: walk to the door, then `press`. A `navmap`
from the dock at Pirate Isle (2026-10-09) found 25,000 walkable points; `walkto` then
crossed the island from the dock to its far west, north and south corners and back to
the dock, four walks of 360 to 760 units, in 1,450 frames with no replan.

A plan runs on the game thread and holds up that frame: 0.3 to 1.2 seconds for the
Pirate Isle walks (the longest tried 13,000 points). The game carries on from where it
was, so only the wall-clock time is lost.

The trip home from Shrine Island (2026-10-09) took one line: `sailto 1680 -795 20 7.8`
then `sailto 1640 -797 32 7.8` (to face the island) and A twice, from the coordinates of
Endymion's save outside Pirate Isle.

## Flying new sky: skyto

The ship's route update tests each new position with `fn_80114950` and puts the ship
back where it was when the test refuses it (docs/game/world-map.md). `skyto` asks that
same test about points the ship isn't at (`src/devtools/skynav.c`): it moves the ship's
position and its volume to the point, runs the test, and puts both back.

- The plan is a lattice of points 20 units apart, starting at the ship, at one altitude.
  A point is open when the test passes there and 10 units to each side of it, and a step
  between neighbours must pass every 4 units, because the barrier walls are only a few
  units thick and a diagonal step could slip between two open points.
- Points are tested only when A* reaches them, so open sky costs little: crossing about
  3,000 units of sky tested 3,935 points in 0.48 s.
- The path is cut to the corners a straight flight can cut with 10 units to spare on
  each side, and the ship flies corner to corner as `sailto` does, turning at each
  within 25 units.

From the sky south of Pirate Isle (2026-10-09), `skyto 2101 2095` flew around a small
island, and `skyto 1680 -795 20 7.8` flew back past it to the approach to Pirate Isle's
dock in five corners, 3,066 units, in 1,080 frames. A target outside the walls that
enclose the start (`skyto 2251 2395`) finds no path; a straight `sailto` there stops
against the wall at (2157, 2138), so the plan and the game agree.

The world map wraps on map 0x63 (x across ±8,400, z across ±7,200); the planner doesn't
know it yet, so a flight across the edge goes the long way or finds no path.

