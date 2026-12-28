# Start in a scene

    skies-eternal --disc <disc> --start-scene me002a

starts a new game in that scene of the field (`field/me002a.sct` with the map
`field/a002a.mld`), with no demo, title or menus and no wait at the logos. It is for trying
a map or a script out; the map editor's Play uses it
([modding/soa-editor.md](modding/soa-editor.md)). Off by default.

- **The name** is `me`, three digits (000 to 599) and a letter, with or without `.sct`. A
  scene whose script or map is on neither the disc nor a mod is named in the log, and the
  title comes up as usual.
- **The game is a new one:** no story flags, no items, and Vyse in the party with his
  starting equipment, which the game's own first scene gives him in its script. So a scene
  from later in the story runs as if the story had just begun: people can be missing or say
  something else, and a scene that needs another member or the ship can go wrong.
- **Vyse arrives at the scene's default entrance,** which can be far from what you are
  trying: in `me002d` that is the upper walkway, out of sight of the cave floor.
- It happens once a run. Leaving for the title afterwards brings up the title.
- **On a first start without the starter shader list, two single bright pictures show in the black before the
  fade-in.** In `me002a` (Mac, 2026-12-26) picture 206 has the scenery from a wrong camera spot and 221 the finished
  scene; the fade-in starts at 222. A build whose folder lacks `initial_pipeline_cache.db`, started with an empty
  cache, shows them (2.0 at b60cffbe), and its second start doesn't. With the list there (main at e2e893fc) neither
  start does. Likely the black cover's own shader isn't built yet and its draw is left out; not looked into further.

How it works: the title plays a demo by warping to a scene of the field
(`title_leave_with_script_9730`, `title_leave_with_script_9724`, `src/game/menus/title_front.c`).
With a scene chosen, the first of those sets up a new game as the title's New Game does and
warps there instead (`title_start_chosen_scene`). `src/features/startscene/start_scene.c`
reads the option.

Checked 2026-12-22 on the Mac: `me002d` is asked for at frame 151 and Vyse can be moved from
frame 328, with the minimap and the menu; `me201a` plays on into the opening; `me034a` can be
walked; a scene with no files goes on to the title. Without the option, 224 frames over the
first 9,000 of boot, demo and title are identical to a build from before it.
