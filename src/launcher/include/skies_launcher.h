/*
 * The Rust launcher (src/launcher, decision 0055) as the game calls it. Each function is in
 * src/launcher/src/host/entry.rs. cmake/SkiesRust.cmake reads the names from the lines below:
 * keep each function's name on the line it starts on.
 */
#pragma once

#ifdef __cplusplus
extern "C" {
#endif

/* Whether this command line opens the launcher: no --disc, or --launcher or --play. */
int skies_launcher_wanted(int argc, char *argv[]);

/* Adds the launcher's typefaces to ImGui's atlas and settles how big it draws, for a window
 * of `width` by `height` whose system asks for `scale` (0 by 0: not known). */
void skies_launcher_add_fonts(unsigned width, unsigned height, float scale);

/* Runs the launcher in the open window. 1 with the game's command line, which lives as long as
 * the program; 0 when the player stays ashore; -1 when a line of --launcher-script could not be done. */
int skies_launcher_run(int argc, char *argv[], int *out_argc, char ***out_argv);

/* After skies_launcher_run: draws a frame that says the disc's scripts are being made ready, with
 * `done` of the work (0 to 1) behind it. Call it as often as you like: it draws at most 30 a second.
 * 0 when the player closed the window. */
int skies_launcher_progress(float done);

/* The options opened over the stopped game (src/launcher/src/host/in_game.rs), for
 * src/features/options/options_screen.cpp. Open takes the game's command line and the options that
 * have another value now than it says ("id=value" lines, by the launcher's ids) and gives back the
 * whole command line as they are now; 0 when the pages can't be shown. */
int skies_launcher_options_open(int argc, char **argv, const char *now, int *out_argc, char ***out_argv);
/* Each display frame, before it begins and inside it. Draw returns 1 when the player goes back. */
void skies_launcher_options_feed(void);
int skies_launcher_options_draw(void);
/* A key pressed meanwhile, for a control that waits for one. */
void skies_launcher_options_key(int scancode);
/* 1 with the new command line when the player changed something since the last call: it is saved. */
int skies_launcher_options_changed(char *program, int *out_argc, char ***out_argv);
/* A choice made without hands, "id=value". */
void skies_launcher_options_choose(const char *choice);
void skies_launcher_options_close(void);

/* One saved setting, before aurora starts. The text lives until the next call. */
const char *skies_launcher_saved_setting(const char *id);
void skies_launcher_save_setting(const char *id, const char *value);

/* The launcher's ImFont for text, or with 1 for a heading; null when it never loaded them. */
void *skies_launcher_font(int heading);

/* --import-dreamcast-music and --import-dreamcast-textures: make that folder from the discs the
 * command line names. 1 when it was made. */
int skies_import_dreamcast_music(const char *folder, int argc, char **argv);
int skies_import_dreamcast_textures(const char *folder, int argc, char **argv);

#ifdef __cplusplus
}
#endif
