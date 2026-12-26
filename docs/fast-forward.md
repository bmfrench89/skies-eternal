# Fast-forward, battle speed and the spell skip

Two options that play the game faster than the console does without speeding up its
sound, and a third that skips a spell, or a ship battle's turn, by playing it fast unseen ([Skipping a
spell](#skipping-a-spell)). All are off by default; with none, nothing changes.

| Flag | Launcher (Gameplay) | What it does |
| --- | --- | --- |
| `--fast-forward <2\|3\|4>` | Fast-forward while held | While L1 (LB) on a controller or Tab on the keyboard is held, the game runs that many times as fast, anywhere: battles, cutscenes, walking, sailing, ship battles. Let go and it is back to the console's speed at once. |
| `--battle-speed <2\|3\|4>` | Battle speed | Battles and ship battles run that many times as fast. Clicking the right stick, or the `` ` `` key, turns it off and on during play. |
| `--skip-spells` | Skip spells with Start | Start during a spell, an item or an enemy's special (or a ship battle's turn) fades to black, plays the rest of it up to 32x unseen and unheard, and fades back in: the battle goes on exactly as if it had been watched. |

Holding the button during a battle with a battle speed set runs at the faster of the two.
A small `>> 3x` shows in the top-right corner while the game runs fast, and
"Battle speed off" or "Battle speed 3x" for two seconds after the toggle.

The hold is the main mode because a standing speed-up makes some players feel sick
(Endymion, 2026-11-26): it is there for the stretch you want to get through and gone when
you let go.

`src/features/fastforward/fast_forward.cpp` reads the buttons and sets the speed;
`skies_game_speed` (src/host/vi.c) and `skies_ai_speed` (src/host/audio.c) do the rest.

## How it works

The game's ticks are its own: each one runs the console's code, as at normal speed. Only
the time between ticks shrinks, except where the game waits on its sound (below), which
keeps real time and so takes fewer ticks.

- **The ticks.** The port's field clock, which stands in for the console's retrace
  (src/host/vi.c), runs `speed` times as fast, so the game's main loop, which waits for
  every other field, gets its ticks `speed` times as often. Under `--fast --pace` (play.sh's
  mode) the virtual clock is held to `speed` times real time instead. The virtual clock's
  fields per tick, and so everything the game reads from it, are unchanged.
- **The pictures.** A tick is still drawn, and its copies to textures still happen, but it
  is shown only when a picture is due at the rate pictures are shown without the option
  (30 a second, or `--fps`'s rate): the others are submitted and never presented, so the
  presents never wait for the display. With `--fps` or `--fps-lead`, ticks are shown as
  they are while the game runs fast (there is less than a picture's time between them).
- **The sound.** MusyX makes a sound frame every 5 ms of the AI clock (src/host/audio.c),
  not every tick. Without `--fast` that clock is the host's, which the option never
  touches. Under `--fast` it is the virtual clock, so while the game runs fast the AI's
  buffers end on the virtual clock divided by the speed: still 200 sound frames a second
  of real time. So:
  - **the music** keeps its tempo and pitch: its sequencer steps on sound frames;
  - **sound effects and voices** start on the tick that starts them, as always, so they
    come sooner in real time, but each plays at its own pitch and length: at 4x they
    overlap more, and a shout can still be sounding when the next attack lands;
  - **anything the game waits on the sound for** takes its real length, so that stretch
    is not sped up, and it ends some ticks sooner than at the console's speed. From then on
    the game is a few ticks ahead of where a normal-speed run would be: random draws come
    on other ticks and the battle goes another way, as it would with the player pressing a
    button a moment earlier. Nothing about it is wrong, but a session played at 1x and
    replayed with fast-forward forced on does not stay in step (below). The one met so
    far is a battle's voice stream: a "STREAM SET" battle command
    (battle_command_stream_set_task, src/game/battle/command_fades.c) starts a voice and
    holds the battle's script, polling sound_handle_is_playing each tick, until it ends. In
    the s35 deck boss's opening exchange that voice lasts one second: 30 ticks at 1x, 123
    at 4x, so those lines play at their own pace however fast the rest goes.

  Nothing is pitched up. `--quick-doors` ([quick-move.md](quick-move.md)) runs its doors
  this way too, at twice the console's speed, as if the button were held through the door.
- **A host that can't keep up.** Without `--fast`, the game simply runs as fast as the host
  can and the sound is unaffected. Under `--fast --pace` the sound's clock is the game's, so
  a host running the game slower than asked would starve the sound card: once the game falls
  100 ms behind real time, the speed steps down one (logged) until the button is let go or
  the battle ends.

## Replays

Under `--fast` a change of speed changes how many sound frames the game makes each tick,
and so the game's state where it waits on the sound.
`--record-pad` writes each change as a comment line, `# fast-forward FRAME SPEED`, and
`--replay-pad` plays those back while the replay runs, so a session someone fast-forwarded
through replays the same, paced or not. While a replay plays, the buttons do nothing; once
the host's controller takes over, they work again. Tools that read pad files skip `#` lines.

`SKIES_FAST_FORWARD=<speed>@<from>-<to>[,...]` sets the speed over those presented frames,
as if the button were held, for unattended tests.

## Buttons

L1/LB and the right stick's click are buttons none of the GameCube controller's are mapped
to on a standard controller, a PlayStation or Xbox pad, a Switch Pro Controller or a Steam
Deck. The port reads them only on a controller whose mapping leaves them free, so a
remapped one is never read twice; a GameCube controller (through an adapter, or the Switch
Online one) has no free button and gets no hold. Tab and `` ` `` are read unless the
player's own keyboard bindings use them. None of these collides with L + R + Z (save
anywhere) or L + R + Start (the cheats menu).

## Skipping a spell

`--skip-spells` (launcher: Gameplay, "Skip spells with Start"; off by default) lets Start
skip a spell, an item or an enemy's special move, as the console lets it skip an S-move,
and the rest of a ship battle's turn. The screen and the sound
fade out, the spell plays out fast behind the black, and both fade back in when its action
ends. `src/features/fastforward/spell_skip.cpp` holds it.

**Why not the S-move skip.** The console's S-move skip (`battle_field_transition_start`
and `battle_field_transition_task`, src/game/battle/command_entries.c) is armed only for
action 0x18 with a sub of 0x24 to 0x3B, the 24 S-moves. On Start it fades out, sets flag
0x40 of `battle_state.command_flags`, which stops every effect command whose `control` has
bit 0x2000 (`battle_command_task_abort_check`), jumps the caster's motion to its last frame
and puts the characters back where they stood; the hit commands (also 0x2000) wait out the
fade and fire after it, and once one has fired (flag 0x10) the skip is refused. The damage
is kept, but not the random chain: the stopped effects draw from `game_rand` every frame
they run, so the rolls after a skipped S-move are not those after a watched one. Spells
are never skipped on the console, and their scenes (`common.std`, `damage.std`) were not
written for it. So the port leaves the S-move skip as it is and skips a spell another way.

**How it skips.** It cuts nothing. What it skips is the acting slot's command
(`battle_access.h`) while the battle waits on its action (phase 4): a party member's Magic
or Item, or an enemy's Magic or move (command kind 12) other than its script's weapon
attack, guard and run (550 to 552). A mod's S-move (magic ids 62 and 63,
[new-moves.md](new-moves.md)) counts as a spell, for the console's skip does not know it.
Party weapon attacks, Guard, Focus and Run play as ever, and the disc's S-moves keep the
console's skip. While one plays, PADRead takes Start off controller 1 before the game sees it
(`skies_spell_skip_pad`), so the game reads what it would if the spell were watched (L + R +
Start, the cheats menu, is left alone). A press starts the skip: the ticks run up to 32
times as fast as the console's, with the console's sound frames per tick, until the first
of these:

- **a hit lands**: any slot's HP changes. The picture comes back as the damage shows, the
  way the console's S-move skip shows its hits; Start again skips the rest of the action
  the same way (to its next hit, or its end). In the spell tests every spell's one hit
  landed 79 to 144 frames before the action ended;
- **the action ends**: the phase leaves 4 or another slot acts;
- **a message window opens**, which may wait for A that nobody could see;
- 60 s of real time, a safety net.

A press while the last skip is still fading back in starts the next one from there.

**Ship battles.** In a ship battle Start resolves the rest of the turn: everyone's commands
for the turn play out as one stretch on the battle clock, and the skip runs while the clock
does (a ship battle's route, 500 and up, with its table made and `ship_battle_clock_rate`
not 0). `ship_battle_clock_step` stops the clock (rate 0) at the turn's end for the command
menu, and the picture comes back there, or at a message window (the story lines some ship
battles stop for, Drachma's advice in the first) or the end of the battle. No HP rule here:
the whole turn is skipped, cannons, magic, specials and the enemy's fire alike.

- **Without `--fast`** (the launcher's way): the game's speed (`skies_game_speed`), the
  AI's buffers on the host's clock (`skies_ai_host_speed`) and the output's playback
  (`skies_audio_output_speed`) all go to 32x. No host reaches that yet (Endymion's Mac
  manages about 10x on a ship battle's turn), so the skip runs as fast as the host can.
- **Under `--fast --pace`**: the virtual clock is held to 32 times real time
  (`skies_pace_speed`), which changes nothing the game reads, so a
  recording replays the same with the option on or off. A faster pace presents only the
  frames the display shows (`present_due` in `vi.c`, as for a faster game speed), so the
  skip isn't held to one present a tick.
- **Under `--fast` without `--pace`**: the game already runs as fast as the host can; only
  the picture is covered.

Unlike fast-forward, the sound's frames keep pace with the ticks, so a spell that waits on
a sound waits the same number of ticks as when watched. The black is an ImGui rectangle
over the whole window (150 ms to fade out, 300 ms back), with "Skipping" and dots that
count in its bottom right corner so a long skip never looks frozen, and the output's gain follows it
(`skies_audio_output_gain`, the Dreamcast music's stream included), so the sped-up sound is
never heard. At the end the output drops what it still holds (`skies_audio_output_flush`),
made while the skip ran, so the sound comes back with the battle's rather than a quarter
of a second behind it. While the skip runs, fast-forward leaves the game's speed alone and sets it
again afterwards. A battle speed or held fast-forward goes on as before around it.

For tests, `SKIES_SPELL_SKIP_AUTO=<n>` presses Start `n` presented frames into every spell,
`SKIES_SPELL_SKIP_SPEED=<n>` sets the skip's speed (32 if unset), and `SKIES_SPELL_SKIP_TRACE=1` logs the phase, acting slot, command and every slot's HP each
frame a spell plays.

### What the spell skip was tested on (Mac, 2026-12-13)

- **Skipped is watched.** Session 35's deck battle (frame 12114, every spell unlocked,
  `--sparring-from`), under `--fast`, watched and then with Start pressed 5 frames into
  every skippable action (`SKIES_SPELL_SKIP_AUTO=5`): the RNG trace, the HP drops and the
  card files byte-identical. 18 skips, each ending at its hit: party spells 23, 26, 20 and
  32 (124 to 176 frames each), and the enemy's special (slot 4, kind 12, value 22) six
  times (98 to 106 frames; its hit lands 7 frames before the action ends). Watched, every
  spell's one hit landed 79 to 144 frames before phase 4 ended.
- **Plain attacks.** An enemy's weapon attack is command kind 3 (value 0 or 1), never kind
  12, so it is never skipped.
- **Paced** (`--fast --pace-from 12000`): RNG identical; black for 0.59 to 1.15 s a skip,
  against 8.4 to 9.9 s to watch the spell; the skip ran at 145 to 169 ticks a second, about
  5x, the Mac's limit. 435 sound frames dropped, all while the output was faded or silent;
  it never ran dry.
- **Host clock** (no `--fast`): 11 automatic skips, black 0.74 to 1.23 s, no crash or
  stall; real Start presses (`--press`) started three, 0.22 to 0.54 s, and one between
  actions started nothing.
- **Ship battle**, route 524 under `--fast`: watched and skipped identical in RNG and card
  files; paced, Start at frame 31839 resolved the rest of turn 2, 970 frames in 8.1 s
  against about 32 s watched, ending with the turn (frame 32810).

### Faster, 2026-12-14 (Mac)

At 8x the ship turn's 8 s of black looked like a hang. A profile of the paced skip found it
at about 120 ticks a second: game code about 48% of the time, sound about 30% (a `getenv`
per voice in the mixer, now read once, was 2%), GPU and GX waits about 18%. The paced skip
still presented every tick, because `present_due` looked only at the game's speed. With
that fixed and the speed raised to 32x, the same ship turn took 3.0 s (323 ticks a second)
and the deck battle's spells 0.07 to 0.36 s. At 32x, watched and skipped were again
byte-identical in RNG trace and card files under `--fast`, for the deck battle and ship
battle 524.

## What it was tested on (Mac, 2026-11-26)

- **Off changes nothing.** The replay suite's `opening`, `s35-sail` and `shop` with the
  option built in and unused against main (87b4829): RNG traces and card files identical,
  captures identical but for GPU noise at s35-sail 18000.
- **Fast-forward moves the game where it waits on the sound.** `s35-sail` with
  `SKIES_FAST_FORWARD=4@15308-16808` (its random battle): the RNG trace was identical
  through the whole battle and parted at 16737, just before the return to the field, the
  4x run reaching the states one tick early. The s35 deck boss at `4@12114-14000` parted at
  12700, and pad35's later presses then landed elsewhere (a card file and the captures from
  16100 differ). Up to 12700 the frames were pixel-identical (captures 12130 to 12680).
  The cause, traced with the function trace build over frames 12560 to 12760: the voice
  stream above, started at 12618, ended at 12648 at 1x and 12741 at 4x, so the recording's
  A press at 12696 came while the 4x run's script still waited, and was ignored.
- **A fast-forwarded session replays exactly.** s35 under `--fast` to 17000 with
  `SKIES_FAST_FORWARD=4@12114-14000` and `--record-pad`: the recording held
  `# fast-forward 12114 4` and `# fast-forward 14000 1`. Replayed with no variable set, the
  RNG trace was byte-identical over all 17,000 frames, as were the captures at 12500, 14500
  and 16500 and the card files.
- **Speed, paced.** s35 with `--fast --pace-from 12000 --frames 13300`, windowed: frames
  12114 to 13300 took 10.2 s at 4x (3.9x of the 40.8 s at 1x), with no step-down, no
  drop and no dry output (`SKIES_AUDIO_TRACE`).
- **Speed, host clock.** No `--fast`, an empty card to the title: frames 300 to 1500 at 4x
  in 10.8 s; the whole 1,800 frames in 34.2 s against 64.0 s. The same with `--fps 120`
  (34.1 s) and `--fps-lead 120` (34.4 s). No drop or dry output in any. The title's
  stream played through without a gap, its envelope matching the 1x run's value for
  value, and the title showed the same intro in the same order (about 100 ticks later at
  4x, since its OSGetTime waits are wall time there and so cost more ticks).
- **The music's tempo and pitch.** `--sound-test` dumps under `--fast`, 20 s, at 1x and
  with `4@0-9000`: the m02 stream's six strongest spectral peaks identical (247.8 to
  886.3 Hz), log-spectrum correlation 0.997, the beat 1,255 ms in both; the m0231
  sequence's peaks the same (60, 118, 352, 525 Hz, best frequency ratio 1.00) and its
  envelope correlating at 1.0x (0.64) and at no other rate (0.09 at most at 0.25, 0.5, 2
  and 4x). In a battle the effects come closer together, as they should.
