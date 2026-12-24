# Input routes

Scripted controller-1 input for `--press` (`FRAME:BUTTONS[:HOLD],...`; `src/sdk/pad.c`),
to drive the game to a known point for validation runs and Dolphin comparisons. Pass a
file's contents: `--press "$(cat tools/routes/<route>.txt)"`. Frame numbers are the port's
presented frames (`skies_vi_frames`).

Buttons: A, B, X, Y, Z, L, R, START, the D-pad UP, DOWN, LEFT, RIGHT, and the main stick
SUP, SDOWN, SLEFT, SRIGHT (pushed to 72, Dolphin's 0.7; Dolphin's automation calls the
stick UP and the D-pad DUP). L and R also press their analog triggers fully. On the world
map the stick steers and SUP sails forward; R and L climb and descend.

| Route | Reaches |
| --- | --- |
| `load-save.txt` | The title screen's Continue (preselected once the card holds a save), slot A, the file the list opens on (with one save on the card, that save) and Yes: the loaded scene has control from ~2200. Use it with `--card-dir` on a checkpoint folder (docs/saves.md). Retail places the player where the scene's script puts him after a load: on Alfonso's ship, the save room. |
| `ending.cheat` (with `load-save.txt`) | From any save, the ending: the credits from ~2400, the closing verses ~10,500 to 11,700, "the End" ~11,900, then the title. |
| `first-ship-battle.txt`, `first-ship-battle.cheat` | From any save, the first ship battle (the Blackbeard): set up at 2402, the first turn's menu at ~3100. With `--invincible` and a late save the battle is won in one turn, the results at ~4500. The screen stays black after it, because a late save's story flags start no scene there: use `blackbeard-story` to go on. |
| `blackbeard-story.txt`, `blackbeard-story.cheat` | From a late save, the same battle by the story's own scenes, and on: the scene before it (~2520), the battle (set up at 4112), its results (~5870), the Blackbeard burning (~6120), the Little Jack's bridge, and the world map by Pirate Isle (7698), where the ship sails freely. Run with `--easy-battles`. The presses stop at 7650. |
| `gilder-introduction.txt`, `gilder-introduction.cheat` | From a late save, Gilder's introduction in his cabin, the scene `--cigar` changes (docs/restorations.md). |
| `dyne-cigar.cheat` (with `gilder-introduction.txt`) | From a late save, Dyne aboard his ship in the opening's scenes (`me002da10`), close at ~4500 to 4640: his cigar with `--cigar`. |
| `belleza-dancer.cheat` (with `gilder-introduction.txt`) | From a late save, Belleza dressed as the dancer in Nasrad (`me109ad06`), ~2700 to 4900: her trousers with `--dreamcast-dancer`. |
| `nasrad-tavern.cheat`, `nasrad-tavern.ap` (with `load-save.txt`) | From a late save, Nasrad's tavern and a talk with the man with a cigar (`a013be.mld`), close at ~3300. |
| `cigar-nasr-merchant.cheat`, `cigar-nasr-merchant.ap` (with `load-save.txt`) | From a late save, the Nasr merchant's shop (`me018a`) and a talk with him, close at ~3300. |
| `cigar-weapons-merchant.cheat`, `cigar-weapons-merchant.ap` (with `load-save.txt`) | From a late save, the bald weapons merchant (`me005a`): the cigar is in his mouth at ~3006 and in his fist while he talks, ~3300. `cigar-weapons-merchant-4a.*` is the same man in `me004a`, his cigar in his mouth at ~2918. |
| `ramirez-blood.txt`, `ramirez-blood.cheat` | From a late save, Ramirez before the last battle, the blood `--dreamcast-scenes` brings back (docs/restorations.md). |
| `merchant-greeting.cheat` (with `load-save.txt` and `--autopilot tools/routes/merchant-greeting.ap`) | From a late save, the Nasr merchant's shop and his greeting, which `--dreamcast-scenes` changes. |
| `sonar-raja.txt`, `sonar-raja.cheat` | From a late save, Deep Sky: the sonar lesson (~2900 to 4300) and the Raja's battle (4392). |
| `ship-plate.cheat` (with `load-save.txt`) | From a late save, the Monoceros's introduction over the world map, its name plate at ~2640. |
| `save-menu.txt`, `save-menu.cheat` | From any save, the save menu (2490): slot A, the list, the overwrite question, and a save over file #2 (~3650). The card folder is written. |
| `journal.txt` | From a late save, the field menu's second page: Change Crew, the wanted list, the options and the journal's list (~4680) and first page (~4830). Run with `--no-encounters`. |
| `load-save-files.txt` | `load-save.txt` for `--save-files`, which has no slot question: Continue (1520), the list (~1600) on the newest save's page with its cursor on that save, A (1700), Yes (1860). The scene has control from ~2100. |
| `load-save-2.txt` | As `load-save.txt`, but DOWN at 1800 picks the list's second file. |
| `hideout-shop.ap` (autopilot, after `load-save-2.txt`) | From the save in Pirate Isle's hideout (a card whose file #2 is "P. Isle Underground", Lv 3, 0:24): the walk to the shop door and A into it (~2990), held sticks to Erinn's counter, the talk, Buy a Sacri Crystal (202 to 182 gold, ~3900), then Sell one (182 to 192, ~4500). Its `--record-pad` replays in Dolphin with `oracle.py replay` and matches it frame for frame from the door (mean pixel difference 1.3 to 2.8, 2026-10-09). Run with `--retail-card-pacing` for the Dolphin comparison. |
| `opening-antonio-battle.txt` | `opening-antonio.txt`, then A every 20 frames from 28408 to 30948: the Antonio battle (seeded at 28429 in both), its results (~29230), Alfonso's escape and the return to the deck (~29900), Fina's scene (~30300) and the crystal vision (~30500 to ~30900). Without a cheat the party cannot win; `opening-antonio-battle.cheat` sets Antonio's HP to 20 at 28500 (run with `--cheat`; in Dolphin `oracle.py write '[80309DF4]+14' 00000014` at the same frame), and he falls to the first turn's attacks (~28960). Dolphin reaches the battle on this route only with Vyse's position written after the random battle; after the results its frames run about 20 behind the port's (an A press that lands just before or after the screen is ready). The scene after the vision crashed at ~31000 in fn_80099F28 (the field-lighting task read its actor at the task's retail +0x24); fixed, `opening-pirate-isle.txt` goes on from there. |
| `opening-antonio.txt` | `opening-second-battle.txt` to 19560, then Alfonso's ship to the boss: control in the red corridor (~19590), up the stairs (19904), round the machine to Alfonso on the walkway (20088; his speech to ~20990), the door he left by opened with A (21200), a random battle (seeded at 21386 in the port, 21383 in Dolphin; A every 20 frames until the field returns, ~23600), the locked door and Alfonso's taunt (23756 to ~24400), the corridor door to the outside balcony (24550 to 24702), the balcony's left corner, then A onto the ladder (24854) and down it (24898 to 25733), the door into the cargo hold (25778), and A every 30 frames through the Alfonso and Antonio scene. The Antonio battle starts at Dolphin's 28430; the route stops at 28388. Recorded in Dolphin; the port follows it to the ladder (positions agree at 24550 and 24700) and, at 21dc873, crashes as Vyse mounts the ladder (~24895, fn_80113AF0), so the rest is checked in Dolphin only. |
| `opening-antonio-save.txt` | `opening-antonio.txt` to the foot of the ladder (25764), then, with `--save-anywhere`, L+R+Z (25770) opens the save menu: slot A (25875), file #1 (26075), Yes (26275), "Saving completed" (~26300), and B twice back to the field (~26600). Writes `SA_LEGENDS.000` (Lv 2, 0:13, Valuan Battle Ship) to the `--card-dir` folder; ends at 26700. |
| `opening-pirate-isle.txt` | `opening-antonio-battle.txt` with A every 20 frames on to 33468: the crystal vision, Fina waking in the Little Jack's cabin (~31100 to 33400). Then control in the hold's corridor (~33430), the walk to the ladder (33481 to 33632), A onto it (33634), the climb to the deck and on to the bridge (UP from 33658 for 300 frames), Briggs (A from 33961), Dyne's sailing lesson and its choice ("No, not really": DOWN 34435 and 34450, A 34465), and the world map with the Little Jack under control (~34520). Run with `--cheat tools/routes/opening-antonio-battle.cheat`. Recorded in Dolphin from the matched state at 33500, where its frames run 20 behind the port's (Dolphin's presses are these plus 20); the port follows it frame for frame to the world map, and runs it under ASan to 35000. Pirate Isle, southeast on the world map, is not reached yet. |
| `opening-second-battle.txt` | New Game; the opening's first battle (~frame 8900) and its results; the field again; Vyse walks to the cabin door, faces it and opens it with A (15170), walks the corridor and opens the far door with A (15410) into Alfonso's room (dialogue from ~15560); the second battle (Guard, ~17100) and its results (~18900), then the field (~19500). A every 90 frames from 15600 to 30090. |
| `sirens.txt` | `opening-second-battle.txt`'s start to the field after the second battle (~19500), then Alfonso's ship under the red alert: up to the engine room's upper deck and a walk along it with the camera turned left and right, past four sirens (20040 to 20830). For `--fps` pictures of see-through things the depth sort reorders. |

`extract.py` turns a recorded session (its `--trace-events`, pad and position files) into
a route of goals for the pilot (`--route`): docs/routes.md.

`waypoints.py` turns a hand-played session (`--trace-pos` and `--record-pad`) into an
`--autopilot` script, and `navgraph.py` plans a walk across ground sessions have
already covered: docs/autopilot.md. `navmap.py` and `skymap.py` draw the autopilot's
`navmap` and `skymap` output as PNGs.

Battles draw from the OS tick unless the run uses `--fast`, so their course can vary
between runs without it.
