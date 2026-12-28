# Save states

A save state keeps the whole game at one instant and puts it back: in the middle of an attack, a
line of dialogue or a fade. On by default (nothing happens until one is asked for);
`--no-save-states`, or the launcher's Gameplay section, turns it off. For 2.0; decision
[0056](decisions/0056-save-states.md) has the why and the development notes
the how.

| | Keyboard | Controller |
| --- | --- | --- |
| Save to the quick slot | F5 | |
| Load the quick slot | F8 | |
| The screen of slots | F6 | L + R + X |

The screen stops the game and shows the quick slot and slots 1 to 8, each with its picture, the
place and the time it was saved:

| | Keyboard | Controller | Mouse or finger |
| --- | --- | --- | --- |
| Choose a slot | Arrows | D-pad or stick | Click it |
| Load it | Enter | A | Click it again |
| Save to it (asks before it replaces one) | S | X | The line at the foot |
| Delete it (asks first) | Delete | Y | The line at the foot |
| Back to the game | Esc or F6 | B or L + R + X | The line at the foot |

F5, F6 and F8 step aside when the player puts a GameCube control on them.

## What to know

- **A state is for the version that saved it.** It holds the game's memory as this program lays it
  out, so an update can't read it: its slot goes dark and says which version it is from. The
  game's own saves carry over, so keep saving in the game too. The screen of slots says this under
  its title, and so does the first F5 after each start.
- **The memory card is not in a state**, as in an emulator: loading an old state leaves later saves
  in the game's list.
- A state saved in a live battle needs live battles on to load. Other settings may differ.
- The keys say why when nothing can be saved or loaded: while the game writes its memory card,
  resets, or photo mode is open. While a `--replay-pad` file plays they do nothing.
- The place is the one the scene is in. A battle has the place it began in, the world map the
  game's name for that part of the sky, a ship battle "Ship battle", and a scene that jumps between
  places "Cutscene".
- The files are `quick.state` and `slot1.state` to `slot8.state` in `<user folder>/States`, 8 to
  30 MB each. They hold the disc's data: don't share them, and keep them out of git.

## Tests

`SKIES_STATE_FOLDER=<folder>` keeps the slots there and lets the keys work during `--replay-pad`.
`SKIES_STATE` has the jobs, separated by commas, each done once when its frame has ended:

| Job | Does |
| --- | --- |
| `save=<frame>:<file>`, `load=<frame>:<file>` | Saves or loads a file. After a load the frame count is the saved one. |
| `f5=<frame>`, `f6=<frame>`, `f8=<frame>` | Presses the key. |
| `slots=<frame>:<moves>` | Opens the screen of slots and plays the moves: `l r u d a b x y` press, a dot waits half a second. It closes by itself when they are played out. |
| `notice=1`, `trace=1` | The jobs say "Saved" and "Loaded" too; each part of a state is logged. |
| `audit=<frame>` | Logs pointers from the game's memory into host memory that no part of a state holds (macOS). |

`--capture` adds `_load<n>` to its names after the n-th load. Its pictures are taken before the
port's overlays, so the notices and the screen of slots are only in the window.
