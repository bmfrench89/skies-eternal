# 0017: Save anywhere opens the game's own save menu

Status: accepted (2026-10-07)

Retail saves only at save points and from the world map's ship menu. The owner asked for
"save anywhere", and agents want checkpoints to start a run from instead of replaying
from boot.

**Decision:** an option, off by default, that asks for the save menu the way a save
point does, so the file is the game's own (decision 0016) and loads in Dolphin as well.

## Turning it on

`--save-anywhere` on the command line (src/app/main.c). The port has no settings file
yet; when it gets one, this becomes an entry there. Without the option the game behaves
as retail.

## The trigger

L + R + Z on controller 1, all three held: the poll (src/features/saves/save_anywhere.c,
called at the VI frame boundary after each presented frame) acts on the frame the last of
them goes down, reading the game's own pad record (`lbl_80311A60[0]` +0x00, held
buttons). The field and the world map open their menus with X, START and Y, and B + X
+ START resets the console, so the combination stays clear of them; the game still sees
the three buttons for that frame. A scripted run presses them as
any other buttons: `--press "25770:L+R+Z"`. A direct quick-save to a slot was not taken:
it would need the menu's file handling without the menu, and the menu's own path is the
one that matches retail.

Amended 2026-12-24: on the world map the combination was not clear. The pad code gives every
Z a START (`controller_read_pads`, `mirror_start_z`), and START opens the world map's Map /
To Bridge / Save panel, so L + R + Z opened the panel, and the poll at the end of that frame
found the player held and refused. `field_ship_route_update` now reads the combination itself
and starts the panel's task with Save already chosen (`ship_menu_open_to_map` 2, beside retail's 1,
with which Y goes straight to the Map), so the save is the panel's own from there. Setting the
request alone, as below, is not enough on route 99: the save task leaves the scheduler's limit to
the panel there, and the ship's gauge and compass were drawn over the save menu. Where the story
takes Save off the panel, L + R + Z opens the panel. Z alone, and START, open it as before. The
second screen's Save button (fork) asks the ship's next update for the same, and is dark where
the panel has no Save.

## The request

A save point's script command 0x8A (fn_801FED58 -> fn_800FF780 -> fn_80123E9C) and the
world map's ship menu (fn_800D8214 -> fn_80123E8C) both set `lbl_803473B4`, and the
scene's save task fn_80123CBC (created at every scene load by fn_80101264 ->
fn_80123EE4) does the rest: in state 1 it waits for the request, fades out, opens the
save menu fn_801A21F8 with the location to record, limits the scheduler to its layer,
waits for the menu's completion (`lbl_803473C4`), fades back and clears the request. The
port sets the request as those two do: on the world map (route 99) `lbl_803473B0 = 1`,
which records location 0x3C, and elsewhere `lbl_803473B0 = 0`, which records the scene's
location byte `lbl_80310A1C[0x2C]`. Dolphin takes the same two writes
(`oracle.py write 803473B4 00000001`) and opens the same menu.

## When it is allowed

Only when the game itself would open its field menu (fn_801920AC state 1) and nothing
else holds the screen:

- the field main mode (`lbl_803475CC` 6; 7 is a battle, 3 the title screen), its scene running
  (`lbl_80311AD4`[6] is 8; 9 to 11 take it to a battle);
- the scene's save task idle in state 1 with no request pending (`lbl_80346EC0` +0x19,
  `lbl_803473B4`);
- the player has free control: `lbl_803473EC` clear (the player task fn_80119FF4, and
  fn_800D1630 on the world map, clear it each frame the player can move and no event
  holds him, fn_8015E600) and is not in the look mode (`lbl_80347440`);
- no task has frozen the scheduler (`lbl_803477F4` is 0x7FFFFFFF; the field menu, the
  ship menu, the save task and the event layers limit it while they run);
- no event flag forbids menus (`lbl_80310B3C` +0x84 bit 31), no camera mode 0x0C
  (fn_8009763C), no fade (`lbl_80347508`), menus enabled (`lbl_803473E8`), no card
  operation (`lbl_803475D0`) and no reset (`lbl_803475D8`).

A refused press is logged once with the reason (`skies::save`).

## What the save records

What a save point's does: fn_801A456C copies the game's state, the route and its letter
(`lbl_80311AC0` +0x04/+0x08), and the poses in `lbl_8030A794`: +0x38..+0x4C, the player's
position and rotation, which fn_80119FF4 copies from the player each frame he is free,
and +0x54..+0x68, the ship's on the world map (fn_800D1A34). Saving anywhere records
where the player stands, as saving at a save point records the spot in front of it.

## Why a load restores it

fn_8019F44C checks the image's checksum and calls fn_801A4354, which copies the state,
party and event flags back, sets the route and letter, copies both poses to the
route-warp records (`lbl_8030A77C`, `lbl_8030A764`, `lbl_803474AC`) with
`lbl_803474B0[0..1]` set, restores the play time and requests the field (fn_801F7B04).
The field then skips its route-warp menu (fn_80101828 state 1 with `lbl_803475D4`) and
loads the scene. Party, items, gold, flags and play time are then the saved ones. On
Alfonso's ship a save made anywhere (port frame 25771), loaded and saved again at once
differs from the first only in the comment's file number, the pose (where the scene put
the player), the event-flag words +0xE8..+0xFF that fn_801CAE98 clears on every load,
the play time, the last save's date and the checksum.

Where the player stands is the scene's choice: its script places him by the saved pose
with command 0x9C (fn_801FED04 -> fn_800FF7A0), or at a spot of its own. Alfonso's ship
(route 101, letter b) puts him by its save point after any load: a save made on the lower
balcony loads in the red save room, in Dolphin as in the port, and so does Dolphin's own
save from the upper balcony. Moving the player to the saved pose after the scene has
placed him was tried and dropped: the camera and the room's lighting belong to the room
the scene put him in (the camera stayed inside the save room's wall, red), and starting
the scene at the pose (`lbl_80347488`, fn_80119850) is overridden by the scene's script.
So a checkpoint is exact in the game's state and in the scene, and its position is the
one retail gives that scene after a load.

Amended 2026-11-20: decision 0033 (`--load-where-saved`, off by default) puts the player
back on the saved spot. The attempt above failed not because the pose was wrong but
because it moved only the pose: the ground probe stayed on the save room's mesh, which
picks the light area, and the camera, colour, lights and ship map are set by script
entries along the path, not by the spot.
