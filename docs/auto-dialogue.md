# Auto-advance dialogue

Choose **Gameplay → Auto-advance dialogue** in the launcher or in the game's Options.
It starts off. The text appears at its usual speed. Once the page is ready, a small
**Auto** bar counts down at the top of the screen. Press A to turn the page early.

Click the left stick or press F7 during dialogue to pause. **Auto paused** stays on
completed pages until you resume with the same shortcut. Resuming gives you the full
reading time. A shortcut assigned to a GameCube control keeps its existing job.
Opening the dialogue log or another overlay that takes the controller suspends the countdown.

With the [touch controls](controls.md#touch-controls) on the screen, the bar is a button at the
top middle with a pause or a play sign. It is there for as long as a message is up, and a tap
does what F7 does. A touch control the player moved there comes first.

| Setting | Time after a page finishes appearing |
| --- | --- |
| Slow | 1½ times Normal |
| Normal | One second plus one game tick per character, up to five seconds |
| Fast | Two thirds of Normal |
| 3 seconds | Three seconds for every page |

A Japanese or Chinese character counts as two. Times use the game's 30 ticks per second. Fast-forward speeds up the countdown too.
The command line takes `--auto-dialogue slow`, `normal`, `fast`, `fixed` or `off`.

## Which pages turn

The feature covers messages in the field dialogue window, including unnamed messages
and scenes that use that window. It leaves choices, script timers, empty pages and separate
screens such as discovery cards alone. A line the script marks no-skip types at its own speed,
and turns once it is up, where the console takes A too. A conversation can turn the
page leading into a question. You still have to pick the answer.

In `src/engine/text/message_window.c`, only the manual confirmation branch of state 4
can accept an automatic turn. The text nodes up to the cursor give the character count,
excluding control codes, speaker names and future pages. State 6 handles choices separately.
The timer lives in `src/features/dialogue/auto_advance.c`. A manual turn, a change of speed
or a restored save state gives the next wait a fresh timer.

Pad recordings mark each automatic turn with `# dialogue FRAME`. Replays follow those
frames even with the option off. No synthetic button reaches a menu or a choice. A save state
keeps how far a replay has got in them, as it does for the recording's other lines. A turn whose
page isn't waiting at its frame is logged and dropped. Dolphin gets each as a press of A
(`tools/oracle/oracle.py replay`).

## Checking a change

Run `auto_dialogue_tests` in the `units-only` build. With a disc, try a short and a long
page, a multi-page conversation ending in a choice, and a scripted scene. Check the
same pages with the option off, with A pressed early, with the log open and after a
save-state load. Compare `--trace-events` on a recording and its replay for page,
choice and close timing.
