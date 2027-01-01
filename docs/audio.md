# Audio

The game's sound is MusyX, compiled from the decomp (decision 0006). Under it the port
replaces the console's audio hardware: the AI DMA clock and ARAM in
`src/host/audio.c`, the DSP in `src/host/dsp.c`, and the output in
`src/host/audio_output.c`.

## The host DSP

MusyX's microcode is the first GameCube AX microcode (the one Dolphin's AX HLE knows
by CRC 0x4E8A8B21). Each sound frame, salBuildCommandList (fn_8027CDF4) writes an AX
command list and salCtrlDsp (fn_8028541C) mails it. The host DSP runs the list as the
microcode would, after the semantics of Dolphin's HLE:

- per voice and 32-sample sub-frame: the voice's patches, then the ARAM accelerator
  (DSP-ADPCM with its frame headers and loop predictor/scale, PCM16, PCM8), sample-rate
  conversion (polyphase with the same 4-tap filter tables Dolphin uses, linear, or
  none), the volume envelope, and the mix into main, aux A and aux B at each bus's
  volume, ramped when the mixer control asks;
- per studio: the depop start values (SETUP), other studios' mixes (DL_AND_VOL_MIX),
  the aux buses handed to MusyX's effects and mixed back two frames later
  (MIX_AUXA/MIX_AUXB), and the studio's mix (UPLOAD_LRS);
- then the master studios' sum and the output (OUTPUT): 160 stereo samples, clamped to
  16 bits.

The list's addresses are the low 32 bits of host pointers. Everything a list names is
salMalloc'd in the port's MEM1 (64 MB), so the host DSP places each one there.

## Output

Each frame goes to SDL's default playback device at 32 kHz. The AI clock sets the
rate (one frame per 5 ms of host time, or of the virtual clock under `--fast`); the
device runs on its own clock, and the stream's playback ratio leans on the queue (at
most 0.2%) to keep about 60 ms queued. Nothing plays under `--background`, with `--mute`,
or under `--fast` unless `--pace` holds its clock to real time (the play sessions'
command, which was silent until 2026-10-09).

### Volume

`--music-volume` and `--effects-volume` (launcher: Sound; `src/features/music/volume.c`) turn the music and everything else
down, in percent, squared as MusyX takes a volume (50% is a quarter of the amplitude, 12 dB down). They are
gains on each voice as the host DSP mixes it, dry and into the aux buses, and on the Dreamcast
soundtrack's mix, so MusyX's faders, which the game moves for its own fades, and the save states know nothing of them. At 100% the
samples are the same to the bit. `--dump-audio` records what the volumes leave.

MusyX's own music and effects faders can't tell the two apart: the game plays every effect as a
sequence ("An effect is a sequence on both machines", below). So a voice is music when the bank its sequence lies in is an `m0` bank
(m02xx to m04xx), or when it plays a stream named `m0N` (the title's and the ending's); everything else, the
voices too, is the other. While either is turned down, MusyX's click removal (`DoDepopFade`, `src/musyx/vendor/src/hw_dspctrl.c`) also lets go of the last 159 units it otherwise keeps
for good: the reverb builds that offset up to about 1,000, and each effect drops it, which ticked where the effect itself was silent. Neither goes above 100%: the mix is clamped to 16 bits. Asked for in issue 7.

### The game thread hands out each frame

The timer that keeps the AI's 5 ms runs on a thread of its own, but each buffer's end is
an interrupt, delivered on the game thread where retail could take one (`deliver_ai`,
`src/host/audio.c`). A stretch of the game thread without a delivery holds the sound
frames back. One delivery then makes up to 8 of them (40 ms), one after another, and
drops the rest: a gap after a real stall, rather than a burst. Until 2026-12-18 the
limit was 4 (20 ms), and with `--fps` the end of a tick took longer than that on a
handheld. The port closed the tick's stream, ended its frame hidden and made the
in-between picture back to back, with no delivery between. On Alfonso's bridge at
`--fps 60` on an Odin 2 Portal that stretch was 22 ms a tick. About one sound frame in
five was dropped, 9% of them, and the sound crackled while the game kept time. The
retrace poll now delivers between the tick's end and its picture (`frame_rate_poll`,
`src/host/vi.c`), and the limit covers a tick that runs long (lessons-learned "Hand out
sound work across any long stretch").

### Paced sessions

Under `--fast --pace` the AI buffers are made on the virtual clock and played at real
time, so the sound only flows while the two clocks stay within the queue of each other:
a virtual clock more than about 190 ms ahead fills the queue's 250 ms and the rest is
dropped, and one behind by more than the queue starves the card. `--pace` sleeps at each
frame's end until real time catches up, and, since 2026-11-17, also inside a frame:
before a disc wait or a poll of the retrace count moves the virtual clock on, it sleeps
once the clock is two fields ahead (`pace_hold`, `src/host/vi.c`). Without that, a load
that waits on the disc inside one frame ran the clock 0.6 to 0.8 s ahead (a battle's
start; field scene loads less), and the music stopped for a third of a second and came
back further into the song. The virtual clock is
unchanged by where the host sleeps, so recordings replay the same. `SKIES_PACE_TRACE`
(below) logs any lead or lag big enough to be heard.

## Sound test and dumps

    skies-eternal --disc <image> --sound-test m0231 --dump-audio m0231.wav --dump-seconds 120 [--fast]

`--sound-test NAME[:VARIANT]` plays a song from the disc's `/sound` folder through the
game's own sound manager once the title screen has started its music
(src/devtools/sound_test.c): a MusyX bank (`mXXXX`, loaded into its track and queued
as background music, as scene scripts do; VARIANT picks a battle bank's segment) or a
stream (`mNN`, started as the title starts `m02`). It fades the title's stream out
first and holds the title screen, which otherwise leaves for the opening demo after
the title stream's 92 seconds.

`--dump-audio FILE` writes the output as a 16-bit stereo 32 kHz WAV: from the song's
start with `--sound-test`, else from the first sound frame. `--dump-seconds N` closes
the file after N seconds and ends the run. Under `--fast` a two-minute song dumps in a
few seconds.

Beside the dump, `FILE.ticks.txt` gives each presented tick's place in it: `<tick>
<sample>`, the dump's length at the retrace that starts showing the tick's picture
(`skies_audio_dump_tick`, to the 5 ms AI buffer). Under `--fast` the dump runs on the
virtual clock, so a tick lasts as many fields as the game waited, two for most and more
for a load or a disc wait; pictures captured from the run (`--capture`) go on the
dump's timeline by these samples, not at a fixed rate, or the sound drifts off them
(the development notes, "Put captured pictures on the audio dump's timeline").

`tools/audio/dump_songs.py --disc <image>` dumps every song bank and stream on the disc
this way (battle banks variant by variant), by default to
`~/projects/skies-dreamcast/compare/gc/`. Dumps come from the disc: never commit them.

The test stops the title's stream before the song starts and keeps it stopped. Until
2026-10-07 it did not under `--fast`: the test set the title's tick lbl_80347844 from
aurora's OSGetTick (the host clock) while the title screen reads the game's virtual
clock, so the title computed a meaningless elapsed time and restarted its stream
under the song whenever that came out between 1 and 92 s. Every GameCube dump before
then carries the title (FFT cross-correlation with `m02`, 10 s windows: 0.15 to 0.48;
after the fix 0.05 at most, as for an unrelated recording). Code on the host side that
writes a time the game reads must take it from `skies_os_get_tick`.

`tools/audio/song_maps.py --field <extracted disc>/field` lists the maps whose field
scripts name each song bank (the scripts are AKLZ-compressed and name songs as strings
such as `M0231`).

## How the game plays music

All of this is game code, so it applies to any replacement for the music (decision
0018), not just MusyX.

- **Requests.** fn_80218570(owner, kind, variant) and its list form
  fn_802182F4(owner, count, kind, variant, ...) queue the background music. `kind` is
  the loaded track (4 is the battle bank) and `variant` the song within the bank, so a
  bank's segments are songs `song_0C + variant` (src/engine/sound/fn_80218678.c). A request
  equal to the pending one is dropped. Otherwise the current sequence is faded out over
  500 ms (one entry) or stopped at once (a list), and the sound manager starts the
  first entry. When a sequence ends (sndSeqGetValid false) it starts the next entry. A
  single entry starts again from the top; a list goes back to its second entry, so a
  list's first entry (a battle's transition segment) plays once and the rest loop.
- **Songs end; the game repeats them.** The sequences themselves need not loop. Four
  that end are m0367, m0371, m0377 and m0380: the Dreamcast renders (one start of the
  sequence each) sound for 10.7, 63, 16 and 18 s and then fall to digital silence, and
  the GameCube sound-test dumps repeat the same piece back to back every 10.5, 65.5,
  12.3 and 16.9 s (envelope self-correlation 0.73 to 1.0 at those lags). The Dreamcast
  length is the period plus the release tail. So a replacement for MusyX must restart a
  finished song as the sound manager does, from each recording's real end.
- **MusyX calls.** The game's only sequence calls are sndSeqPlayEx, Stop, Pause,
  Continue, Volume (the whole sequence), GetValid and sndSeqSetMidiCtrl14
  (docs/inventory/SDK_COVERAGE.md). No mute, tempo or cross-fade. So the music changes
  only by starting and stopping whole segments, except for the world-map layers below.
- **Battle banks.** A battle loads `/sound/m04%02d` with the id fn_801010CC picks,
  0x3A to 0x3E: m0458 (ordinary battles; the opening's battles load it), m0459 (the
  warp-menu route), m0460 and m0462 (both set lbl_803474A8), m0461 (lbl_803473CC
  0xA7 to 0xB5). m0458 plays one song the whole battle: with Vyse or the enemy set to
  3 HP mid-battle (`--cheat`), the music handle changed only for the victory fanfare.
- **Battle mood.** fn_8007D42C (the decompiled source call it a "party recovery
  advisor") is the music task for the m0460/m0462 battles. Each frame it compares the
  party's HP (members 0 to 3, `+0x14` of `+0x18`) and the enemies' (members 4 to 11,
  against their configs' `+0x24`) and keeps a mood:
  - even (state 2): the normal loop;
  - danger (state 3): a member under 25% or the party under 40%; back to even once no
    member is under 25% and the party is at 75% or more;
  - winning (state 4): the enemies under 50% of their total.

  Each change queues a list: a transition segment once, then the mood's loop. With
  lbl_803472E8 clear (m0460's layout) the loops are segments 0 to 3 (even), 4 and 5
  (danger) and 6 and 7 (winning), with transitions 8 to 13. With it set (m0462's 15
  segments) they are 0 to 7 (even, and danger) and 8 to 11 (winning), with
  transitions 12 to 14. The game-over retry (fn_80009874) queues the same lists. The
  transitions are short stingers: rendered for two minutes, most of each is silence.
  Antonio's fight (m0460) goes through all three moods in a run ("Boss segments", below);
  m0462's layout is from the decomp (fn_8007D42C matches retail).
- **World-map layers.** fn_8009C518, the field ambience task, sets tracks 10 to 17 of
  the background music with sndSeqSetMidiCtrl14(handle, track, 7, level), from the
  player's distance to three points (fn_8009CDB8: tracks 12 to 14, and 17 with the third)
  or six (fn_8009CBBC: tracks 10 to 15) on the world map's
  16800 x 14400 wrap. The handle is fn_80218DC4's: the background music (lbl_803477E0)
  while the current track is 2, the m02xx field songs. The world map plays M0231 (the
  port loads it on reaching the world map, frame 34315 of opening-pirate-isle.txt), and
  its script me099 also names M0232 and M0233. It is the one place the game changes
  part of a playing sequence.

## Dreamcast music

    skies-eternal --disc <image> --dreamcast-music <dir> [--sound-test m0460:9 --dump-audio m0460_9.wav]

With `--dreamcast-music DIR` (decision 0018, `src/features/music/dc_music.c`), a song with a
recording in DIR plays from that recording instead of its MusyX sequence. The
recordings come from the user's own Dreamcast discs (`tools/dcaudio`): one 16-bit
stereo 44.1 kHz FLAC file per bank song, `DIR/<bank>_<segment>.flac` (`m0231_0.flac`,
`m0460_9.flac`; a folder from before 2026-11-24 has WAVs, `<bank>_<segment>.wav`, which
play as well), and `DIR/manifest.json` with each one's length, where its music ends
before the release tail (`end_frames`), whether it repeats by itself (`loops`, from
`loop_start_frames`), and whether its end was cut at a long rest (`held`). Without the
option, or for a song DIR doesn't have, the GameCube music plays as before.

The game keeps its own music logic. Its seven sequence calls (sndSeqPlayEx, GetValid,
Stop, Pause, Continue, Volume, SetMidiCtrl14) go through the player: the prelude
renames them in every unit outside MusyX's own (`tools/port/xform.py` defines
`SKIES_MUSYX_UNIT` for the `musyx` region). The player:

- finds a request's bank and segment in the sound manager's track table
  (lbl_80315120, the track whose group matches and whose first song is at or below
  the request, as fn_80218678 computes the variant), and returns a handle of its own
  (0x7E000000 and up; MusyX's ids count up from 0) for a song it has;
- plays a looping song's intro and loop, jumping back to `loop_start_frames` at the
  end with a 20 ms cross-fade: the Dreamcast's passes repeat the notes but not the
  waveform, as the AICA's LFOs run free, so a bare jump would click;
- reports the sequence finished (GetValid) once the recording reaches `end_frames`,
  so the sound manager starts the next piece of the list then, as it would when the
  MusyX sequence ends. The tail after that point plays on under the next piece;
- ramps the gain linearly to volume/127 over Volume's time, as MusyX's master fader
  does, then stops or pauses for those modes; stops a recording still in its music
  with a 10 ms fade, and lets one in its tail finish;
- plays a world-map song as stems (manifest `layers`): the song without its layer
  tracks and each layer alone at volume `layer_level` (127), read in lockstep and
  looped together. The world map sets tracks 10 to 17 with SetMidiCtrl14(controller
  7, 0 to 127) by the ship's position (fn_8009C518); the value sets that stem's gain
  to (value / 127)^2, ramped over 10 ms, under the song's own volume. A track without
  a stem gets nothing (M0231 and M0232 have layers on 12 to 15, M0233 on 10 to 15;
  16 and 17 change nothing on the GameCube either). Until 2026-10-11 the tool cut
  stems only for 12 to 15, so M0233's tracks 10 and 11 stayed silent in the Dreamcast
  music. The layers start silent, as their sequences start them at volume 0 or 1;
- hands a song to MusyX the first time the game changes one of its tracks in any
  other way, or changes a song that has no stems: the handle then follows a MusyX
  sequence of the same song started at that moment, and the song stays on MusyX for
  the session.

The player decodes the FLAC files with dr_flac (one header, public domain or MIT No
Attribution, fetched by `cmake/SkiesLink.cmake` and compiled into `dc_music.c` alone).
A stream reads on from where it is; a jump back to the loop start goes through the file's
seek table, and a silent stem skips ahead by decoding when it is raised again.

The recordings play on their own SDL stream bound to the output's device, at their
own rate: each AI buffer (5 ms) advances them by 220.5 frames, dropped with the MusyX
frame when the queue is full and following its playback ratio. So they keep the
game's time under `--fast` too. `--dump-audio FILE.wav` also writes them to
`FILE.dreamcast.wav` (44.1 kHz), beside the MusyX dump, which then holds the sound
effects and any music still on MusyX.

The layer gain law was measured, not assumed. A layer's amplitude against its level,
relative to level 127, is 0.27, 0.61 and 1.0 at 64, 96 and 127 on the GameCube (the
sound test raising M0231's tracks through sndSeqSetMidiCtrl14) and 0.27, 0.52 and
0.75 at 64, 96 and 112 from the Dreamcast driver (its CC7 patched in the sequence):
both follow (level/127)^2 above about 30. The GameCube call sends the level as a
14-bit value (CC7 0, CC39 the level) and still answers like a 7-bit volume, while 127
x 128 changes nothing. Balance: at 127 the Dreamcast layers sit 1.4 to 2.4 dB under
the rest of M0231 (track 14 13 dB), the GameCube's 7.9 to 12.4 dB. The stems keep the
Dreamcast's balance. Checked in the game: with the ship held on M0231's first point
(`--cheat` on lbl_80347450 +0x38/+0x40) the Dreamcast dump is the base at the song's
0.79 plus track 12 at 0.79 (least-squares over 4 s windows), then track 13 at the
second point, then neither away from both.

Open: per-song levels (the gain is the game's volume alone; the recordings are as
loud as the Dreamcast made them), and a Dreamcast transition's length (its phrase is
shorter than the GameCube segment).

### Boss segments

The boss banks m0460 and m0462 are lists of segments ("Battle mood", above), and the sound
manager goes on to the next only when one ends. On the GameCube all 29 sequences end
(every track's last region index in their `.info` song data is -1; a looping song's is
-2). The Dreamcast's driver starts most of them over instead, so dcaudio's manifest has
them as loops, and until 2026-12-23 the first segment of a list played for the whole
fight: a player's clip of Antonio's fight (Alfonso's ship) is m0460_0 from 6.65 s on, over
and over (sample correlation 0.80 to 0.87 in every 1 s window). `boss_segments` in
`dc_music.c` now ends each after one pass, whatever the manifest says, so a folder imported
before needs no new import.

The ends come from the driver: the frame at which port 0's status word 6 (the pass count)
first goes up. They agree with the GameCube sequences' lengths, whose tempo is a little
slower:

| Segments | Dreamcast | GameCube |
|---|---|---|
| m0460_0 | 19.87 s | 19.98 s |
| m0460_1 to 3, 6, 7 | 13.25 s | 13.32 to 13.36 s |
| m0462_0, 1, 3, 4, 13 | 6.20 s | 6.26 s |
| m0462_2, 5 to 11, 14 | 12.40 s | 12.52 to 12.59 s |
| m0462_12 | 26.33 s | 26.61 s |

Checked by running `dc_music.c` against `sound_manager_update`'s list logic outside the
game, with the recordings: the old code stays on m0460_0, the new one plays 9, 0, 1, 2, 3,
0, ...; 13, 6, 7, 6, ...; 12, 0 to 7, 0, ... and 14, 8 to 11, 8, ... (m0462).

And in the game (Mac, 2026-12-23, `opening-antonio-battle.txt` with cheats that heal the
party and move both sides' HP): Antonio's fight played 10, 0, 1, 2, 3, 0, 1, 2 while even,
13, 6, 7, 6, 7, 6 with Antonio at 200 of 565 HP, 9, 0, 1, 2, 3 with him healed, and 12, 4,
5, 4, 5 with Vyse at 10 HP. Full passes took 19.87 to 19.89 s for segment 0, 13.25 to
13.28 s for 1, 2, 3, 6 and 7 and 6.64 s for 4 and 5, and each matched its recording (0.98
or better). m0462's battle has not been run.

### The loops, checked

Every song of the imported soundtrack against the GameCube's sequences and the Dreamcast's
driver (2026-12-23): 105 songs, the 29 boss segments (above), five that end and 71 that
loop. All five that end (m0282_1, m0367_0, m0371_0, m0377_0, m0380_0) end on the GameCube
too, and all 71 that loop loop there too.

For each of the 71 the recording's jump was held against the driver: the loop's length
against the time between the pass count's first two steps, and the read position through
the 10 s after the loop's end against the 10 s after its start. 62 are right: a whole
number of passes (one, two or three) and the same positions 98 to 100% of the time.
m0311's loop is 100.0 s where the GameCube's is 161.0 s, m0282_0's 18.7 s against 22.6 s and
m0367_1's 103.7 s against 62.8 s: the driver says so too, so those are the Dreamcast's own
arrangements.

Nine were wrong, because `find_loop` needs two passes in the 360 s render, and passes that
sound alike:

| Song | Was | Driver's loop | GameCube's |
|---|---|---|---|
| m0243 | none | 95.2 s from 21.8 s | 96.5 s |
| m0254 | none | 184.5 s from 27.0 s | 185.2 s |
| m0255 | none | 240.0 s from 0.0 s | 240.9 s |
| m0310 | none | 183.5 s from 29.4 s | 183.3 s |
| m0314 | none | 95.4 s from 5.4 s | 97.3 s |
| m0325 | none | 76.5 s from 7.1 s | 76.9 s |
| m0381 | none | 64.0 s from 22.2 s | 65.1 s |
| m0465 | none | 99.6 s from 9.3 s | 100.0 s |
| m0315 | 85.3 s | 181.3 s from 21.3 s | 184.5 s |

"None" played the 360 s render and started again from the top, wherever in the song that
was. m0315 left out more than half its loop on every pass. dcaudio now takes the loop from
the driver when the envelope finds none or its loop doesn't read the same
(`loop_from_driver` in `cut.c`). `missed_loops` in `dc_music.c` gives the first eight
their loops in a folder imported before; m0315's old file stops at 106.7 s, so that song
needs a new import. A sound test of m0325 in the game (2026-12-23) jumps from 83.6 s back to
7.1 s; the other seven were not played in the game.

### The opening's song

Since 1.4.2 the launcher's import renders the scene's Dreamcast song at the GameCube's
tempo (`dcaudio --tempo m0372_0=734`, below), and that is how the scene plays with the
Dreamcast soundtrack. `--gamecube-intro-music` (the launcher's "GameCube music for the
opening", off from the start) keeps the GameCube's own song there instead, for a player
who prefers it or has a soundtrack imported before 1.4.2: it keeps one song on MusyX:
m0372, the new game's opening scene (Fina's flight,
Alfonso's bridge and the chase, frames 2564 to 5746 of `opening-second-battle.txt`, about
106 s). Its only field script is me201's (`tools/audio/song_maps.py`). The Dreamcast music
plays again from the next song, m0305 aboard Alfonso's ship (frame 6496). Players
reported the scene and the Dreamcast music drifting apart (itsendymion/skies-eternal
issue 1), and so did another port.

The drift is the recording's, not the player's. Measured on 2026-12-17 with two `--fast
--retail-disc-polls` runs of `opening-second-battle.txt` (one with `--dreamcast-music`),
whose `.ticks.txt` files are identical, so the scene runs the same in both: windowed
cross-correlation of chroma and onset strength (10 s windows, 3 s search) between the
GameCube dump and the `.dreamcast.wav` puts the Dreamcast's music ahead of the GameCube's
by 0.3 s 15 s into the scene, 0.6 s at 30 s, 1.0 s at 65 s, 1.2 s at 75 s and 1.65 s at
100 s; the sound-test dumps of the song alone give the same figures. m0372's Dreamcast
loop is 95.42 s, the GameCube's 97.35 s (envelope self-correlation of a sound-test dump):
the Dreamcast arrangement runs 2.0% faster in its loop, 1.6% on average across the scene.
Both clocks advance from the same AI buffers (`skies_dc_music_advance`), so nothing in the
port moves one against the other, under `--fast` or in real time.

Other songs are close: the Dreamcast's m0231 and m0305 loops are 0.53% shorter than the
GameCube's (126.86 s against 127.52 s, 80.00 s against 80.42 s). The title's
demonstration (left on the title screen; frames 7134 to 13708 of an idle boot) plays
m0312, m0248 and m0305 under its captions; there the Dreamcast's music is ahead by 0.33 s
from m0312's start (its recording starts sooner) and by 0.45 s, 0.24 s and 0.38 s at the
end of each. Those songs play elsewhere in the game too, so the option leaves them alone.

The tempo itself can be changed instead (2026-12-17). Each Dreamcast song opens with its
beat in milliseconds, m0372's 722 ms (83.1 a minute), and the GameCube's MusyX header
says 82 a minute with no tempo changes; m0231 (428 ms, 140) and m0312 (1000 ms, 60)
agree to 0.2% or better, so m0372 alone was slowed for the GameCube. `dcaudio --tempo
m0372_0=734` renders it at 734 ms (tools/dcaudio/README.md, "Tempo"), with the
Dreamcast's instruments and pitch: through the opening it stays within 0.07 s of the
GameCube music (0.03 s ahead to 0.07 s behind, sound test and scene alike), where the
recording as written ends 1.7 s ahead. 732 ms, the GameCube's own tempo, still ends
0.27 s ahead, because the Dreamcast arrangement differs a little in places: 0.1 s longer
at the loop's start (34 s), shorter elsewhere (its loop is 132.2 beats to the GameCube's
133).

The launcher's import passes that option since 1.4.2 (`OPENING_TEMPO`,
`src/launcher/src/host/dreamcast.rs`), and every other song stays as written. Checked on
the Mac (2026-12-17): a `--fast --retail-disc-polls` run of `opening-second-battle.txt`
with the re-rendered folder and the toggle off plays m0372_0 from the recording (frames
2564 to 5746, tick file identical to a GameCube-music run's), and the same windowed
cross-correlation puts it 0.05 s ahead at 30 s into the scene and 0.01 s behind at 100 s,
within 0.07 s throughout (the windows round 75 to 90 s correlate too weakly to read,
r under 0.2, as before). `--import-dreamcast-music` (the launcher's import without a
window) wrote a folder whose m0372_0 has `"tempo_ms": 734` and is byte-identical to
`dcaudio --only M0372 --tempo m0372_0=734`.

A folder imported before 1.4.2 has m0372_0 without `"tempo_ms"` and still drifts:
`skies_dc_music_configure` logs a warning naming the fixes (import again, re-render that
song with `dcaudio --only M0372 --tempo m0372_0=734`, or `--gamecube-intro-music`), and
the launcher shows a line under the soundtrack's row. Neither turns the toggle on by
itself.

## Sound effects

This is research only, done on 2026-10-09; nothing in the port changed.
`tools/dcaudio/sfx_compare.py` repeats every measurement here from the user's discs
(both versions, every effect bank and stream) in about 20 s.

### Where they live

| | Dreamcast | GameCube |
|---|---|---|
| Effect banks | `/SOUND/<NAME>.MLT`, 460 names shared with the GameCube | `/sound/<name>.info` + `.samp`, 511 banks |
| Resident effects | `/ARESNEW.MLT` `SMPB`/`SMSB` 1 | `s1000000` |
| Resident instruments | `/ARESNEW.MLT` `SMPB` 0 | `tone` |
| Voice and field streams | `/SOUND/<NAME>S.P04`, 280 | `<name>_L.dsp` + `_R.dsp`, 310 |

**Families.** The bank families keep their names on both machines:

- `e6aNNN` to `e6lNNN` (enemies)
- `stvNN`, `crNNN`, `fNNNNNNN` and `kNNNNNNN`
- `mNNNNNNN` (36 effect sequences each)
- `b7000000`

The GameCube adds `e6m001` to `e6u001`, `stv34` to `stv73`, `s1000000` and `tone`. Only
the Dreamcast has `KSE103A0` and `KSE103E0`.

**Bank slots.** On the Dreamcast each bank loads into a fixed slot of sound memory
(the MLT unit list; see `tools/dcaudio/README.md`). The digit in the name gives the
slot:

| Slot | Banks |
|---|---|
| 1 | the resident effects |
| 3 | `f3`, `cr`, `stv` |
| 5 | `m5` |
| 6 | `e6` |
| 7 | `b7`, `f7` |
| 8 | `k8` |

**An effect is a sequence on both machines.** No effect is a single sample: the game
starts sequence k of a loaded bank.

- On the Dreamcast that is the bank's `SMSB` sequence k.
- On the GameCube it is fn_80217FF4(priority, track, k). The track table entry (0 to
  10) holds the loaded bank. The call plays MusyX song `first + k` through
  sndSeqPlayEx, on one of six slots. The GameCube never calls a sndFX function
  (docs/inventory/SDK_COVERAGE.md).

The numbering survived the conversion. In 423 of the 460 banks both versions have the
same number of sequences. In the other 37 the GameCube drops only trailing ones (e6f007's
3, m5010000's 32 to 35), so nothing shifts. **A Dreamcast sound maps to a GameCube sound
by (bank name, sequence number).**

### Formats

**Dreamcast samples.** A `SMPB` split is 0x30 bytes:

- the AICA channel registers 0x00 to 0x0C (PCMS and SA, LSA, LEA). SA counts from
  the unit's start.
- envelope registers, then register 0x28 (Q, LPOFF) and FLV0 to FLV4 (the filter).
- the key range (+0x24), the base note (+0x26) and the fine tune in 1/128 semitone
  (+0x27).

A sample plays at its stored rate on its base note, and note 60 plays at 44.1 kHz. So
base 84 means 11,025 Hz, and base 78 with fine tune 100 means 16,311 Hz.

**GameCube samples.** A `.info` file starts with three u16 word offsets: pool, project
and sample directory (fn_80219B7C hands them to sndPushGroup). The per-sequence offsets
that fn_80217FF4 reads follow at +6. A sample directory entry is 0x20 bytes: id,
offset, base note, rate, sample count (format in the top byte), loop start, loop
length, and the offset of its DSP-ADPCM coefficients. Every GameCube sample is
DSP-ADPCM.

**Streams.**

- A Dreamcast `.P04` has no header. It is AICA ADPCM at 22,050 Hz, with left and right
  in alternating 8 KB blocks. Each side's decoder carries on across blocks, and the
  file is padded to a multiple of 16 KB.
- A GameCube `.dsp` pair is two standard DSPADPCM files at 22,050 Hz, cut where the
  sound ends. They run a median 0.39 s shorter; the Dreamcast's padding sits at -47 dBFS.
- 55 streams are mono on both machines, stored twice.

### What the conversion did

**Most effects are the Dreamcast samples, re-encoded.** Of 2,242 distinct GameCube
samples, 1,776 match a Dreamcast sample:

- they have the same length (±1) and rate, start at the same offset, and correlate
  above 0.9;
- all but one have the same loop;
- on the Dreamcast, 1,723 of them are 4-bit AICA ADPCM and 53 are 16-bit PCM (none
  are 8-bit).

A GameCube bank also carries its own copy of every sample it uses that the Dreamcast
kept in another bank. So one GameCube enemy bank often holds samples from several
Dreamcast `E6` banks and from `ARESNEW`.

The two decodes differ by a median SNR of 31 dB (24 to 42 from the 10th to the 90th
percentile). That difference is the GameCube encoder's noise alone:

- Each codec's quantisation noise follows from its step sizes: AICA levels sit step/4
  apart, DSP-ADPCM levels 2^scale apart.
- Over 1,700 pairs, the measured |GC − DC|² is 0.81 of the GameCube codec's predicted
  noise, but only 0.21 of both codecs' noise together.
- So the GameCube encoded the Dreamcast's *decoded* ADPCM, not a clean master.

The new noise is about a third of the noise the AICA ADPCM already carried (it carried
2.8 times as much), so the total noise rises by about 1.3 dB. The 53 Dreamcast PCM
samples had no codec noise before; on the GameCube their signal sits a median 39 dB
above the new noise.

**The `cr` banks were halved.** Their slot-3 samples are at 44.1, 41.6, 39.3 kHz and
other rates on the Dreamcast. The GameCube stores each one at half the rate and half
the length, so the duration is the same. That is 48 distinct samples, used 1,248 times:
`cr000`'s 31,488 samples at 44.1 kHz become 15,744 at 22,050 Hz.

- They lose everything between half their old rate and 16 kHz. They had little up
  there: a median -30 dB of their energy is above 11 kHz.
- Their slot-6 samples kept their rate.
- `tone` also caps two instruments at 48 kHz (74,167 and 52,444 Hz on the Dreamcast,
  8 entries).

**Voice and field streams were encoded again from the masters.** All 269 matching
streams are 22,050 Hz on both machines. They line up to the sample (a few are offset by
up to 63 samples), with a median SNR of 22 dB (18 to 28).

- Here the measured difference is 1.4 times *both* codecs' predicted noise together,
  so each version was encoded separately.
- The AICA ADPCM's noise is 2.9 times the GameCube's, so the GameCube voices are
  probably the cleaner of the two.
- Nine streams hold different takes or edits: 461, 661, b7020700, b7024802, b7025501,
  b7025529, b7025701, ko0004 and ko0046.
- `m01` and `m03` are music in a different layout.

**New and missing sounds.**

- 332 distinct GameCube samples (509 s) have no Dreamcast source at any rate. They come
  from:
  - the new banks;
  - 10 `b7000000` samples at 44.1 kHz;
  - `s1000000` (22 of 130) and `tone` (43 of 199);
  - the `m5` banks (109 uses) and `stv` banks (390 uses).
- 30 streams are GameCube-only: `b7021005`, `b7021007` and `b7026000` to `b7026801`
  (211 s).
- About 18 Dreamcast samples outside the `cr` banks have no GameCube copy. Some were
  edited rather than dropped: `k8120000`'s 36,002 samples at 9,822 Hz became 35,998.

### Playback

The following differences come from playback, not from the files, so swapping files
can't fix them:

- **The mix rate.** The GameCube mixes at 32 kHz, so nothing above 16 kHz survives.
  - 2,023 Dreamcast effect samples play above 32 kHz.
  - Their energy above 16 kHz is a median -30 dB, and 23% have more than -20 dB up
    there. That is the "air" of crashes, swishes and breaking glass.
  - The AICA mixes at 44.1 kHz with linear interpolation. MusyX's 4-tap polyphase
    filter is the better resampler, but its output stops at 16 kHz.
- **The voice filter.** Each AICA voice has a resonant low-pass filter with its own
  envelope.
  - In 1,238 of the 6,184 Dreamcast samples, the first split closes it.
  - Most of those only trim the top (lowest FLV around 0x1D3E). 65 splits sweep it
    below 0x1000.
  - The GameCube's AX voices have no filter, so these sounds come out brighter or lose
    their sweep.
- **Reverb.**
  - The Dreamcast runs a DSP program (`SFPB`) and an output mix (`SFOB`) from
    `ARESNEW`. 19 enemy banks (`E6F`, `E6G`, `E6H`, `E6J`, `E6K`, `E6L`) load their
    own program while they are in memory.
  - The GameCube sets one ReverbHI (time 3.5 s) on aux A and one chorus on aux B, once,
    when sound starts up (fn_80219D78). fn_80217FF4 re-applies the same settings with
    every request.

### Verdict

Swapping in the Dreamcast effects isn't worth it as a general option:

- For 1,776 of the 2,242 samples, the only gain is removing a re-encode that adds about
  1.3 dB to noise the original already has.
- For the voices, the GameCube copies are probably the better ones.
- What sounds different (no air above 16 kHz, no filter sweeps, one reverb for
  everything) happens in the mixer, not in the files.

**Decided 2026-10-09: the port keeps the GameCube effects.** Endymion chose not to
pursue any of the changes below; this section stays as a record of how the two
versions differ. If anyone revisits it, these were the two candidates:

1. **The `cr` banks' full-rate samples (48 distinct).** Swap them sample by sample:
   - give the sample directory entry the Dreamcast's PCM, its rate and its length,
     with the loop points scaled to match;
   - point the bank at the new data when `.info` and `.samp` load (fn_80219B7C,
     before sndPushGroup). The host DSP already plays PCM16.

   The same hook could swap any other sample, matched by (bank, sample id) through
   `sfx_compare.py --json`.
2. **The 53 PCM samples.** The same swap would make them clean again.

Both would still play at 32 kHz. The gains you can hear (sound above 16 kHz, and the
filter) need the host DSP to mix at a higher rate and to add an AICA-style voice
filter. Each of those is a port change of its own, and nothing here is reason enough
to start one.

Rendering whole effects on the emulated AICA, the way the music is rendered, doesn't
fit either: the game sets an effect's volume, pan and pitch for each instance while it
plays.

## Comparing with Dolphin

Dolphin writes what its DSP outputs when `Main.DSP.DumpAudio` is on (with
`Main.DSP.DumpAudioSilent` so that silence keeps its place), to
`<user dir>/Dump/Audio/*_dspdump.wav`:

    tools/oracle/oracle.py launch --disc <image> --user <dir> --no-debugger \
        -C Main.DSP.DumpAudio=True -C Main.DSP.DumpAudioSilent=True \
        -C Main.DSP.Volume=0 -C Main.Core.EmulationSpeed=0
    tools/oracle/oracle.py press tools/routes/<route>.txt --until <frame>
    tools/oracle/oracle.py stop --user <dir>

`tools/audio/compare.py PORT.wav DOLPHIN.wav` aligns the two and reports loudness,
peaks, sample correlation and octave-band levels per window. Dolphin's file says
32028 Hz (the console's AI rate) and the port's 32000 Hz; both hold the same samples,
160 per sound frame, and are compared sample for sample.

## Known differences from Dolphin

- The console's AI runs at about 32028 Hz; the port's AI clock gives 160 samples every
  5 ms, 32000 Hz, so music plays 0.09% slow in real time (1.5 cents). The samples are
  the same.
- Game events can land a sound frame or two (5-10 ms) apart from Dolphin's, as the
  game's frames and the AI interrupts interleave differently.
- Dolphin patches 23 words of its resampling filter tables for its GBA microcode; the
  port's tables leave them out. The title stream differs from Dolphin's by up to
  15 LSB through them.
- Under `--fast`, the port reaches the title screen at the same presented frame as
  Dolphin (about 4190) but 13 s later in emulated time: the intro presents its frames
  more slowly. That is the frame pacing, not the audio; the title stream itself starts
  three frames after it opens.

## Debug traces

Environment variables, for runs that need them:

- `SKIES_DSP_TRACE`: every 1000 command lists, how many voices they linked and ran
  and the largest decoded sample, envelope and mix volume; each new combination of a
  voice's sample-rate converter, filter table, format and mixer control; and the
  largest delay salCtrlDsp passed salBuildCommandList.
- `SKIES_AUDIO_TRACE`: the frames where the output turns audible or silent, where it ran
  dry or dropped a frame for a full queue, and where the AI's catch-up limit dropped sound
  frames (`deliver_ai`); at exit, how often it ran dry and dropped a frame.
- `SKIES_SOUND_TRACE`: the main mode and the background music's handle as they change.
- `SKIES_PACE_TRACE`: under `--fast --pace`, each time the virtual clock is more than
  100 ms ahead of real time (the game spun it on while it waited) or 50 ms behind (the
  host stalled), with the frame and where (`frame end`, or the mid-frame wait that
  found it). Either is a gap in what the sound card plays: see "Paced sessions" above.
- `SKIES_DVD_TRACE`: every file the game opens, with the frame and the game's time.
- `SKIES_SOUND_TEST_KEEP_TITLE`: the sound test leaves the title's stream playing.
