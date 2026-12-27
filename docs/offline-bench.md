# The offline bench

A way to run the port's own code on a machine that has no game disc, and to see what it draws. It
was made for the Twin Dragon Pagoda ([twin-dragon-pagoda.md](twin-dragon-pagoda.md)) in cloud
sessions, where there is no disc, no handheld and no graphics card. Fork only.

It links the finished Linux build, less its `main`, with a few files of its own (`tools/bench/`).
Those stand in for what the disc would give: the tables in the disc's program, written by meaning
from the code that reads them, and a handful of made-up files. The rooms, the island, the models,
the fights and the scripts are the mod's own. The loading, walking, fighting and drawing are the
port's real code.

## Setting up

On a bare Ubuntu 24.04, as root:

```sh
tools/bench/setup.sh                  # packages, a Python, the submodules, the Linux build
tools/bench/setup.sh blender android  # and what the full checks need
```

What is no package goes to `$SKIES_TOOLS`, by default a folder `skies-tools` beside the clone. The
first line takes about five minutes on four cores, the second about two more. The tools take 4.5 GB
and the clone with its builds about 3 GB. No key, account or disc is asked for.

`bench.py` wants a Python with numpy and Pillow; `$SKIES_TOOLS/python/bin/python3` has them.

## Running

```sh
python3 tools/bench/bench.py build                # after every build of the game, and after a mod's change
python3 tools/bench/bench.py room a               # the dock, 90 frames
python3 tools/bench/bench.py sky                  # the world map, north of the island over Yafutoma
python3 tools/bench/bench.py sky --at -5000 300 1100 180
python3 tools/bench/bench.py fight kiri --shots 40-600/40
python3 tools/bench/bench.py sheet out.png 3 480 build/bench/out/*.png
```

A run writes `OUT.png` and `OUT.log` (`-o OUT`, by default in `build/bench/out`), and takes 5 to 40
seconds. A fight writes a picture for each frame of `--shots`, as `OUT.0200.png`. Exit code 0 means that it ran to its last frame (`-n`). `--gdb` prints a backtrace when it
crashes. "Device lost: Device was destroyed" at the end of a log is only the program closing.

`KEY=VALUE` at the end goes to the program itself:

| Option | What it does |
| --- | --- |
| `flag=0xD25` | another flag for the fight; the row of the story battles picks by it |
| `pad=SCRIPT` | buttons and the stick by frame, as `--press` takes them |
| `autopilot=FILE` | the pilot's orders, for walking and flying ([autopilot.md](autopilot.md)) |
| `trace=1` | the room's script, command by command |
| `every=N` | a picture every N frames, in a room or on the world map |
| `where=N` | prints the player's place and the camera's every N frames (30 unless told) |
| `nofade=1`, `nocull=1` | no fade from black; both sides of every face |
| `free=1 eyex= eyey= eyez= atx= aty= atz=` | a camera of your own in a fight |
| `width=`, `height=` | the picture's size |
| `watch=FILE` | lists every byte of the disc's program that was read and that nothing had written |

### Orders in a fight

`--do` takes `slot:what:value:target`, several with commas, each begun when the one before is over.
Slots 0 to 3 are the party (two stand-ins), 4 and on the enemies.

| What | Value |
| --- | --- |
| `turn` | the enemy decides with its own script and does it; the value is which party slots sleep (bits) |
| `decide` | the same, but only prints what it chose |
| `move` | the move by its number, at the target |
| `attack`, `guard` | plain ones |
| `hp`, `power`, `dodge` | sets the number, then goes on to the next order |
| `show`, `moon` | shows or hides a model's part |

The default is one `4:turn:0:0`, the boss's own first turn.

## What it can and cannot tell

It can tell that a file loads, that a script runs, that a door leads where it should, that a move
plays to its end, and what the picture looks like.

It cannot tell:

- how fast anything is on a handheld (its pictures are drawn on the processor),
- what a sound is like (nothing is heard),
- how a thing looks beside the disc's own models, or in the disc's own light. The party, the ship,
  Yafutoma and the sky in its pictures are stand-ins made of boxes,
- whether a disc's file holds something that the made-up ones do not.

So a note that rests on it says "seen in the bench", never "seen on the device" or "with the disc".

## How it is kept free of the disc

Nothing in `tools/bench` was copied from a disc. `stand_ins.c` names, beside each value, the code
that it follows from. `tables.py` numbers the script commands by the comments in the sources and
gives the rest free numbers, so the bench runs the port's own Lua scripts and cannot run a script
file of a disc's. `files.py` makes every model, map cell and picture from nothing. What it makes
stays in `build/`, which git ignores.

When a run stops at something it has no stand-in for, `watch=FILE` says which symbol was read.
Write its meaning into `stand_ins.c` from the code that reads it; do not copy it from a dump.

## All the checks at once

`tools/bench/checks.py` runs every step of `tools/checks.sh` in three lanes. With `--builds` it
also makes the Linux program and the arm64 library and runs the model tools' tests in both
Blenders. It reads the steps from `checks.sh` itself and prints how many there were. The logs are in
`build/bench/checks`. Do not run a build of `linux-x64-release` beside it.
