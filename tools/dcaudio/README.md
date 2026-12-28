# dcaudio: the Dreamcast soundtrack from the user's own discs

The GameCube music is the Dreamcast music converted to MusyX, and it lost quality on
the way. This tool renders the original from the user's Dreamcast discs so the port can
offer it as an option ([decision 0018](../../docs/decisions/0018-dreamcast-music.md)).
Nothing it reads or writes goes in git.

Players don't run it by hand: the launcher's Sound section finds their discs and runs it
with a progress bar ([docs/launcher.md](../../docs/launcher.md), "The Dreamcast
soundtrack's import"). It builds beside the game (`SKIES_WITH_DCAUDIO`, on by default), or
on its own:

```sh
cmake -S tools/dcaudio -B build/dcaudio -DCMAKE_BUILD_TYPE=Release && cmake --build build/dcaudio
build/dcaudio/dcaudio --disc "Skies of Arcadia (USA) (Disc 1).chd" --disc "... (Disc 2).chd" --out build/dcmusic
build/dcaudio/dcaudio --list disc1/disc.gdi                # the disc's files
```

A disc is a `.chd` or a `.gdi` (with its track files beside it); a later disc fills in
the files an earlier one lacks. `--only M0231` (repeatable) renders those banks or streams
and adds them to the folder's manifest; `--max-seconds` (360) is the longest render;
`--jobs` the songs rendered at once (a song a CPU, at most 12, 4 on Android);
`--format wav` writes WAV files instead of FLAC, for tools that read only WAV.
`--tempo m0372_0=734` (repeatable) renders that song at another tempo ("Tempo", below);
the launcher's import passes exactly that, so the opening's song keeps to its scene. By
hand, pass it too to get what the launcher makes.

It is C: `disc.c` reads the image (libchdr for a CHD) and its ISO 9660 file system,
`render.c` runs the driver on Highly Theoretical (Neill Corlett's AICA and ARM7 emulator),
`cut.c` cuts each render and finds its loop, `flac.c` encodes the files, and `dcaudio.c`
renders a song a thread and writes them. CMake fetches Highly Theoretical and libchdr at pinned commits. Highly
Theoretical is GPLv3, so dcaudio is too: it is a separate program, none of it is linked
into the port, and the build packs its source with both libraries as
`dcaudio-source.tar.gz`, which ships beside it. Until 2026-11-24 it was a Python script
(`dcaudio.py`, numpy) around a `render.c` program; `cut.c` is that script's procedure
step for step. On the Mac (2026-11-24, 18 cores) the native program wrote the same 105
songs, stems and streams as the script, every WAV and manifest entry identical, from
the `.chd` and the `.gdi` alike: all of them in 223 s (119 renders, 2.5 GB of WAVs, 3.2 GB
of memory at its peak with 12 songs at once), where the script took 317 s for the five
banks the program renders in 83 s.

`--textures NAMES --disc ... --out FILE` copies textures instead of rendering music
(`textures.c`): NAMES has a line for each texture, its name and a number of texels, and
every picture of that name with more texels goes into FILE as it is on the disc. A line
`file bchara/ma0050.std` copies that file whole. The game
decodes them and matches them to the GameCube's
([docs/restorations.md](../../docs/restorations.md)).

For the launcher it prints one line a step: `renders N` (songs and stems ahead),
`done K/N LABEL: ...` as each is written, `error MESSAGE` on a failure (then exit status
1), `finished ...` at the end.

## What is on the discs

| File | What it is |
| --- | --- |
| `/BONITO.DRV` | the ARM7 sound driver, "bonito ver.2.00" (Sega DigitalMedia, 2000-02-07). A 0x20-byte `SDRV` header, then the image that loads at AICA address 0 |
| `/ARESNEW.MLT` | the resident banks: instruments (`SMPB` 0, 922 KB; 1, 157 KB), sequences (`SMSB` 0 and 1), effects program (`SFPB` 0) and bank 7 |
| `/SOUND/M0xxx.MLT` | one song each: its instruments and sequence in bank 2, 3 or 4. Same names as the GameCube's `/sound/m0xxx.info` + `.samp` |
| `/SOUND/M5xxxxxx.MLT` | sound-effect sequences (36 per file), not music |
| `/SOUND/M02S.P16`, `M04S.P16` | the title and ending music as 16-bit PCM, 44.1 kHz, left and right in alternating 8 KB blocks. The GameCube's `m02`/`m04` are the same recordings as 22.05 kHz DSP-ADPCM |
| `/SOUND/*.P04` | 4-bit AICA ADPCM streams at 22,050 Hz (voices, field sounds, `M01S`, `M03S`), left and right in alternating 8 KB blocks; not converted yet |
| other `/SOUND/*.MLT` | sound-effect banks (`E6xNNN`, `STVNN`, `CRNNN`, `F3`/`F7`, `K8`, `B7`), each loading into its own bank slot |

`sfx_compare.py --disc ... --gc-sound <GameCube /sound>` compares these effect banks and
streams with the GameCube's, sample by sample (docs/audio.md "Sound effects").

An MLT is a 0x20-byte `SMLT` header (unit count at +8) and 0x20-byte unit entries:
tag, bank, AICA address, reserved size, file offset and file size, the offset being
0xFFFFFFFF when the file does not carry that unit. Every MLT lists the same 25 slots,
a fixed map of the 2 MB sound RAM.

## The driver's command interface

From disassembly of `BONITO.DRV`; addresses are AICA RAM offsets.

- At reset the driver writes `0xFF` to word `0xF8`. When it has initialised, which
  clears its bank tables, it writes `"EXEC"` there.
- Bank tables are 8-byte `{address, size}` entries: `0x14000 + 8 * bank` for `SMSB`,
  `0x14080` `SMPB`, `0x14100` `SOSB`, `0x14200` `SFPB`, `0x14280` `SFOB`.
- The host writes up to 32 commands of 16 bytes at `0x12200`, then sets byte
  `0x12400` to 1. The driver runs them in its main loop and clears the flag.
- Command `0x01` starts a sequence: byte 2 is the port (0 to 7), 3 the `SMSB` bank,
  4 the song index (below the count at `SMSB + 0xC`), 5 the priority. A port's status is
  at `0x12600 + 0x40 * port`: word 0 is 1 while its sequence plays and 0 once the
  sequence has ended, word 6 counts a looping sequence's passes (it goes up as the
  sequence jumps back to its loop), word 7 a read position in the sequence data, word 8
  a beat count.

## Tempo

A song's data in its `SMSB` unit (the unit's word at `0x10 + 4 * song` gives its offset)
starts with `SMSD` and two words, then the events. Every song on the discs opens with
the tempo: `0x84`, the beat's length in milliseconds as a big-endian halfword, and a delta
of 0 (`84 02 D2 00` is m0372_0's 722 ms, 83.1 a minute; m0231_0's is 428 ms, m0312_0's
1000). Patched before a render, the driver plays the whole song at the new tempo, word 8
ticking at exactly the new length; the samples, their pitch and the AICA's envelopes stay
the Dreamcast's, since only the sequencer's clock changes. Found by poking the halfword
and timing word 8: 0x02C8, 0x02D2 and 0x03D2 gave beats of 712.0, 722.0 and 978.0 ms.

`--tempo LABEL=MS` does that for one song (and its stems), refusing a song that doesn't
open with a tempo event; its manifest entry says `"tempo_ms"`. A later tempo event in the
song is left as it is (m0372_0 has none: its beat stays at 722 ms through the render).
The notes then land a few milliseconds off the sample grid, differently each pass, so a
retimed loop's passes match too loosely for the envelope's loop search (m0372_0 at 734 ms:
0.485, under the 0.5 it needs, against 0.638 as written). For a song rendered with
`--tempo` the loop's length then comes from word 6 instead: the time between its first
two jumps back (97.003 s at 734 ms; the passes differ by 6 ms), and the loop starts one
length before the first jump, unless the read position says later. `--tempo m0372_0=722`
writes the same file as no option, byte for byte.

m0372_0 is the new game's opening scene (docs/audio.md, "The opening's song"). The
GameCube plays it at 82 a minute (MusyX's song header, no tempo changes), 1.3% slower
than the Dreamcast's 722 ms, and the Dreamcast arrangement differs slightly in places
(0.1 s longer at the loop's start, shorter elsewhere: its loop is 132.2 beats, the
GameCube's 133). At 734 ms (81.7 a minute, which takes up the difference) it stays within 0.07 s of the GameCube's through the
scene's 106 s, where the recording as written drifts 1.7 s ahead; at 732 ms, the
GameCube's own tempo, it still ends 0.27 s ahead.

The launcher's import (and the game's `--import-dreamcast-music`) passes `--tempo
m0372_0=734` since 1.4.2 (`OPENING_TEMPO` in `src/launcher/src/host/dreamcast.rs`). The
option stays out of dcaudio's defaults: without it dcaudio renders what the discs hold,
and the retime is the port's choice for one GameCube scene. A folder made before has
m0372_0 with no `"tempo_ms"`; the game logs a warning for it, and the launcher suggests
importing again. `dcaudio --disc ... --out <that folder> --only M0372 --tempo
m0372_0=734` re-renders that one song in place and leaves the rest of the folder and its
manifest as they were.

## What it writes

One file per song of each bank, `OUT/<bank>_<song>.flac`: `m0231_0.flac`, `m0460_8.flac`.
The bank is named as the GameCube names it and the song is the variant the game
requests (the `--sound-test NAME:VARIANT` numbering). The files are 16-bit stereo PCM at
44.1 kHz, the driver's own rate, in FLAC: lossless, so they decode to exactly the samples
rendered. `flac.c` is an encoder of its own, written from the format's specification:
blocks of 4096 frames, each channel pair coded as left and right, left and side, side
and right or mid and side, whichever is smallest, each channel by the better of the
fixed predictors and a linear predictor of up to order 12 (Levinson-Durbin on a
Tukey-windowed block, coefficients of 12 bits), and the residual Rice-coded in up to 256
partitions, much as the reference encoder's default level does. A seek table points at
every fifth block (about half a second), so the game jumps to a loop start without
decoding the song up to it, and STREAMINFO carries the MD5 of the samples, which
`flac -t` checks. Until 2026-11-24 the files were WAVs. On the Mac (2026-11-24) the 121
files came to 1.28 GB where the WAVs took 2.73 GB (46.7%), 0.3% smaller in all than
`flac -5` makes them (each file within 2.3% of it), in the same 216 s; `flac -d` and
ffmpeg decode every one to exactly the WAV's samples, and the game's Dreamcast output
(`--dump-audio`, M0231's stems and a looping battle song) is byte-identical from either
folder. `OUT/manifest.json` describes them:

```json
{"version": 1, "rate": 44100, "streams": {"m02s": {"frames": 4120576}},
 "songs": {"m0367_0": {"frames": 497152, "end_frames": 456960, "loops": false},
           "m0460_9": {"frames": 260190, "end_frames": 164608, "loops": false, "held": true},
           "m0460_1": {"frames": 1292571, "end_frames": 1292571, "loops": true,
                       "loop_start_frames": 553896}}}
```

- **Songs that end.** The sequence stops (status word 0 falls to 0): `end_frames` is
  that point, the game's restart point; the file goes on through the release tail to
  half a second after the last sound (`frames`).
- **Held phrases.** Some sequences play a phrase, then park their read position on a
  rest of about 40 s and start again. The Dreamcast battle transitions do this (m0460
  segments 4, 5 and 8 to 13); their GameCube versions end instead, and the game moves to
  the next segment only when one ends. The renderer stops once the position has stood
  still for 10 s: `end_frames` is where it parked, `held` is true, and the file keeps the
  tail.
- **Songs that loop.** The sequence never ends. The file is the intro and one pass of
  the loop: play it to `frames`, then go on from `loop_start_frames`. The passes repeat
  the notes exactly but not the waveform, because the AICA's LFOs run free (M0231's
  loop is 126.856 s to the sample, but two passes correlate only 0.6 to 0.9), so a
  player should cross-fade a few milliseconds at the jump. The length comes from the
  envelope's self-correlation, chosen among its peaks by how well the samples match a
  loop later (rhythm repeats every bar; the notes only every loop). The start comes from
  the driver: render.c logs the sequence's read position, and the loop starts where the
  position one loop later is the same, held for 10 s. The envelope alone put M0231's
  start 5 s and M0232's 25 s too early, in an intro that sounds like the loop, so every
  pass replayed part of the intro. When the envelope finds no loop (it must fit
  twice in `--max-seconds`, 360 by default), or the driver doesn't read the same after the
  loop's end as after its start, the loop is the driver's own: it ends at the pass count's
  first step and starts where the driver first read what it reads after that jump. One pass
  is enough for that. Nine songs need it (docs/audio.md, "The loops, checked"). With no jump
  in the render either, the file is the whole render and `loop_found` is false.
- **Boss segments.** The driver starts most segments of M0460 and M0462 over, so they come
  out as loops, but the game needs each to end: the player ends them after one pass
  (docs/audio.md, "Boss segments").

The world-map songs M0231, M0232 and M0233 come as stems. On the world map the game sets
the volume of their tracks 10 to 17 from the ship's position (docs/audio.md "How the
game plays music"), and their sequences start the layer channels at volume 0 or 1 (12 to
15, and in M0233 also 10 and 11): the setup block at the start of the sequence gives each channel's volume as a
4-byte event `B<channel> 07 <volume> <delta>`. So `m0231_0.flac` is the song with the
layer channels silenced, and `m0231_0_t12.flac` to `_t15.flac` (`m0233_0_t10.flac` to
`_t15.flac`) each layer alone, from a
copy of the bank with that channel's setup volume patched to 127 and every other channel
silenced. render.c's mute mask silences channels: the voice table at 0x10000 names the
MIDI channel that started each voice, and every 16 samples a silenced channel's voices
get full attenuation (TL 0xFF). The driver runs exactly as without it, so the stems are
sample-aligned and share the song's loop points, found on the song without its layers.
Its entry lists them, `"layers": {"12": "m0231_0_t12", ...}`, with `"layer_level": 127`.
With every channel silenced 60 dB of leakage remains, at voice starts.

## Not done yet

Each song's volume in the game, the `.P04` streams, and checking each loop point by ear.

Battle banks hold segments the game chains by battle mood (docs/audio.md "How the game
plays music"): `M0460_N` is the GameCube's `m0460` variant N, and `M0460` is variant 0.
The songs `M0367`, `M0371`, `M0377`, `M0380` end and the game restarts them (docs/audio.md
"Songs end; the game repeats them"); the battle transitions are held phrases (above). `M0282_1` and `M0367_1` have no GameCube dump to compare
with, and the GameCube's `m0383` and `m0384` have no Dreamcast bank.
