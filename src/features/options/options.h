#ifndef SKIES_OPTIONS_H
#define SKIES_OPTIONS_H

/*
 * The options the launcher offers, as the command line gives them (docs/launcher.md, "In the
 * game"): one table of what each flag does, for the start of the game (src/app/main.c) and for a
 * change made while it runs (options_screen.cpp).
 */

#ifdef __cplusplus
extern "C" {
#endif

/* The launcher puts this on the command line it makes, before the options it chose itself
 * (src/launcher/src/host/entry.rs). */
#define SKIES_OPTIONS_MARKER "--launcher-options"

/* Whether the command line has `--name`, and the value of `--name value` or `--name=value`. */
int skies_flag(int argc, char *const argv[], const char *name);
const char *skies_argument(int argc, char *const argv[], const char *name);
/* Whether presenting waits for the display's refresh with this command line. */
int skies_vsync_wanted(int argc, char *const argv[]);

/* The start: puts the options the command line gives to work, before the game's first frame. The
 * list must last as long as the program. Returns 0 when one has a value it can't take (logged).
 * The second call is for those that need aurora running (the texture packs). */
int skies_options_start(int argc, char *argv[]);
int skies_options_start_drawing(void);

/* Whether the launcher chose this command line's options, so they can be changed in the game. */
int skies_options_available(void);
/* The command line the game runs with now. */
void skies_options_now(int *argc, char ***argv);
/* The same options as a command line that says how they are at this moment, with what was changed
 * since in the cheats menu. It must last as long as the program, as the next two's must. */
void skies_options_played(int argc, char *argv[]);
/* Between two frames: the options that differ in this command line change to what it says, and it
 * is the game's from here on, a soft reset's too. */
void skies_options_change(int argc, char *argv[]);
/* The same for the few that show or sound at once, while the page is still open (full screen, mute). */
void skies_options_try(int argc, char *argv[]);
/* Between two frames, in a replay: an option as skies_pad_record_option was given it. */
void skies_options_replay(const char *option);

/* The page in the game (options_screen.cpp): asks for it (the cheats menu's Options line); opens it at
 * the top of the main loop (src/game/system/main.c), and gives a replay its options; and takes the
 * window's events while it is open (src/host/vi.c), returning 1 for one it took. */
union SDL_Event;
void skies_options_ask(void);
void skies_options_poll(void);
int skies_options_event(const union SDL_Event *event);

/* For the launcher's pages: whether a flag's option changes while the game runs; the others wait
 * for its next start. */
int skies_option_live(const char *name);

#ifdef __cplusplus
}
#endif

#endif
