# 0061: New Game+ hands over the party, not the story

Status: accepted for a prototype on 2.0's branch (2026-12-25). Endymion asked for the mode; the choices
below are Claude's, for him to change.

**Decision.**

1. **It starts from a save made in Soltis.** The game makes no save after its ending, so there is no
   cleared save to look for, and a save from the last stretch is the nearest thing to one.
2. **Characters, gear, items and gold carry over. The crew, the ship and the key items don't.** The
   story hands those out and tests for them; a new game that already has them could skip or break
   the scenes that do.
3. **The save is read, never restored.** The running game is a new game in every other way, so nothing
   of the old one is left behind in it.
4. **Enemies rise to the party's level by one ratio a battle,** from the story's flags and the party's
   levels, following how the party grew over the story, not how its enemies did. No per-enemy table:
   nothing of the disc's is copied, and mods' enemies scale as well.
5. **A tag in the save marks the game,** in bytes the console never uses, beside the port's other two.
   The option only shows the line on the title.

**Consequences.**

- Ship battles are the first playthrough's until ship gear or enemy ships get the same treatment.
- With the option off the title, the load and the save are the console's.
