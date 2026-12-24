# The cutscene viewer

An early version, out to hear what players want from it: five of the story's scenes, played on their own from the launcher's Cutscenes
section or with `--scene <id>`. A player asked for it.

The game has no movie files to play back. A cutscene is a field script (`field/me222a.sct`)
moving the characters live, so the viewer runs the game to where the scene is.

## How a scene starts

The title front end already starts scripts with no save loaded: its two attract scenes
(`title_leave_with_script_9724`) and a new game (states 14 and 15) name a stage and enter the
field. `skies_scene_title_state` (`src/features/scenes/scene_player.c`) does the same once the
boot screens have loaded the font and the audio memory:

1. clears the game as a new game does;
2. puts the scene's party in, and sets the one event flag it needs, if any;
3. asks for the scene's stage, and sets script variable 15 to the map the story comes from.

The script's `loop` entry tests that variable (map number * 10 + letter: 990 is 99a) and its
event flags, and plays the scene. Each condition in `scene_list.c` was read from the script with
`tools/scripting/fieldscript.py`.

## How it ends

- The script leaves the map or asks for a battle: the field's state machine leaves its running
  state (8), and the run ends before the next map or the battle shows.
- A scene told over several maps (`more`) goes on through that many changes of map first: the
  Rains of Destruction is me249a, then me250a.
- A scene that hands control back ends when the screen has faded to black
  (`SKIES_SCENE_ENDS_BLACK`).
- Holding Start for half a second leaves early.

Started from the launcher, the port then starts itself again as it was first started, with the
launcher on Cutscenes (`skies_restart_launcher`). Android can't start itself again, so a scene
would close the app: the launcher leaves the section out there (`deck_shown`).

## The player's game

Nothing of it is used. While a scene plays, `CARDWriteAsync` (`src/sdk/card.c`) refuses every
write. The launcher reads the saves' event flags (`skies_scene_flag_in_save`) only to know which
scenes to name.

## The scenes

| Id | Script | Variable 15 | Seen flag | Ends |
| --- | --- | --- | --- | --- |
| `opening` | me201a | 0 | 0x001 (and 0x40E set, or it asks about rumble first) | asks for the first battle |
| `pyrynn` | me109a | 990 | 0x09B | fades to black |
| `gilder` | me222a | 170 | 0x10D | leaves the map |
| `rains` | me249a, me250a | 990 | 0x226 | leaves me250a |
| `ramirez` | me131i | 1317 | 0x237 (and 0x40B set) | asks for the battle |

Tested on the Mac on 2026-12-23, each scene from its first frame to its end with A pressed for
the player: no FATAL, no stuck screen, no control or battle visible, and no save written. A
scene picked in the launcher played and came back to the list, and holding Start left one early.

`--start-scene` ([start-scene.md](start-scene.md)) is the other way into a scene: a development flag
that starts a new game in any scene's map and plays on from there. It sets none of the conditions
above and doesn't end by itself.

To add one: read its script's `loop` for the conditions, add the row, and watch it through.
