#ifndef SKIES_PLATFORM_H
#define SKIES_PLATFORM_H

/*
 * The host side of the GameCube runtime the game expects: logging, the interrupt
 * model, alarms and the VI frame boundary. Game code reaches these through the
 * SDK names and retail addresses it already calls; the host entry point
 * (src/app/main.c) uses the functions declared here.
 */

#include <stdarg.h>
#include <stddef.h>

typedef enum {
    SKIES_LOG_DEBUG,
    SKIES_LOG_INFO,
    SKIES_LOG_WARNING,
    SKIES_LOG_ERROR,
    SKIES_LOG_FATAL,
} SkiesLogLevel;

#if defined(__GNUC__) || defined(__clang__)
#define SKIES_PRINTF(fmt, args) __attribute__((format(printf, fmt, args)))
#define SKIES_NORETURN __attribute__((noreturn))
#else
#define SKIES_PRINTF(fmt, args)
#define SKIES_NORETURN __declspec(noreturn)
#endif

/* One line to stderr (and logcat on Android), in the same form as aurora's log. */
void skies_log(SkiesLogLevel level, const char *module, const char *format, ...) SKIES_PRINTF(3, 4);
void skies_vlog(SkiesLogLevel level, const char *module, const char *format, va_list args);

/* Queues one finished line (with its newline) for the console, so the game never waits
 * on a terminal; skies_console_flush waits a bounded time for the queue to drain. */
void skies_console_write(int to_stderr, const char *line);
void skies_console_flush(void);
/* The process is crashing: writes the lines still queued, waiting for nothing. */
void skies_console_crashed(void);

/* Windows: when the game has no console and its output isn't redirected (a double-click
 * starts the GUI program, docs/windows.md), sends stdout and stderr to skies-eternal.log
 * in the port's own folder (log.c). Android, which has nowhere else for them: always.
 * Called first thing in main. */
void skies_log_to_file_without_console(void);

/* Windows crash and stall reports (crash_report.c), and Android's crash reports
 * (crash_report_android.c: no minidump, no watchdog); nothing elsewhere. An unhandled
 * exception or abort() logs its stack, writes it to skies-eternal-crash.txt (which holds
 * no paths or names, to be posted) and leaves a minidump beside it;
 * skies_crash_log_handles points the process's standard handles at the log file;
 * skies_crash_watch_game starts a watchdog that logs the game thread's stack when no
 * frame ends (skies_crash_heartbeat, each VIWaitForRetrace) for 10 seconds. */
void skies_crash_reports_install(void);
void skies_crash_log_handles(const char *path);
/*
 * skies_divide_by_zero_install makes an integer division by zero (or MIN / -1) in the
 * game's code on x86-64 give the GameCube's result instead of faulting
 * (src/host/divide.c, decision 0043); skies_divide_by_zero_installed says whether it is
 * in place (arm64 needs nothing: it does not fault).
 */
void skies_divide_by_zero_install(void);
int skies_divide_by_zero_installed(void);
void skies_crash_watch_game(void);
void skies_crash_heartbeat(void);

/* Shows `message` in a dialog as well as the log, for a player without a console. */
void skies_show_error(const char *message);

/* The port's own folder, ending in a separator, or NULL (user_folder.c): a game launcher's
 * RECOMPLAUNCHER_DATA when it gives one, userdata/ beside a portable program, else SDL's pref path
 * for "Skies Eternal" (in the Flatpak, the same folder outside the sandbox), or on Android the app's folder on shared storage, where the player
 * puts the disc, the font and saves. Holds launcher.ini, scripts/ and the memory card. */
const char *skies_user_folder(void);
/* The folder a game launcher keeps the game's data in (RECOMPLAUNCHER_DATA, ending in a
 * separator), or NULL when no launcher named one (user_folder.c, docs/launchers.md). When
 * it is set, skies_user_folder is this folder. */
const char *skies_launcher_data_folder(void);
/* The one folder everything the port writes has to stay in: a game launcher's, or the portable
 * download's userdata/ beside the program (docs/portable.md), ending in a separator; NULL for an
 * ordinary start. When it is set, skies_user_folder is this folder. */
const char *skies_kept_folder(void);
/* Whether that is the portable download's. */
int skies_portable(void);
/* Why the portable download can't keep its things beside itself, for the player, or NULL. Makes
 * the folder. Asked before anything is written, so nothing goes in the computer's folders instead. */
const char *skies_portable_problem(void);
/* Where aurora keeps its caches: that folder's cache/ (which the launchers' backups leave
 * out), or NULL for aurora's own choice, the port's own folder. */
const char *skies_cache_folder(void);
/* Names the app to the desktop before SDL starts (user_folder.c): in the Flatpak, its app id. */
void skies_app_identity(void);

/* Whether the game runs on a handheld whose screen is the whole window (handheld.c):
 * Android, or a Steam Deck; SKIES_HANDHELD=1 or 0 decides it instead. A handheld starts
 * full screen and its launcher is widescreen, bigger and made for a finger. */
int skies_handheld(void);
/* Whether this is a Steam Deck (Steam's SteamDeck=1, or Valve's Jupiter or Galileo board). */
int skies_steam_deck(void);

/* Ends the session from inside the game: shuts aurora down and exits. */
SKIES_NORETURN void skies_exit(int status);
/* Runs handler as the session ends: use it instead of atexit, whose handlers skies_exit skips
 * on Android (log.c). */
void skies_at_exit(void (*handler)(void));

/* The game's soft reset (a game over): restarts the process with the arguments main
 * recorded, less those tied to the first session's frames (log.c). */
void skies_restart_configure(int argc, char *argv[]);
SKIES_NORETURN void skies_restart(void);
/* Starts the process again as it was first started, with the launcher open on `deck` (the
 * cutscene viewer, after a scene). */
SKIES_NORETURN void skies_restart_launcher(const char *deck);

/* The cutscene viewer (--scene <id>, src/features/scenes, docs/cutscene-viewer.md): the title's
 * hook, the frame boundary's, and whether one is playing, when no save may be written. */
int skies_scene_configure(const char *id, int launched);
int skies_scene_active(void);
void skies_scene_frame(void);

/*
 * Interrupts. Hardware completions (DVD, ARQ, alarms, audio DMA, retrace) are
 * queued and run on the game thread while interrupts are enabled, never in the
 * middle of a disabled section (decision 0003, plan section 5.3).
 */
typedef void (*SkiesInterruptHandler)(void *context);

/* Queues `handler(context)`. Safe from any thread. */
void skies_interrupt_post(SkiesInterruptHandler handler, void *context);

/* Queues `handler(context)` to run once the game's time base (OSGetTime, or the
 * virtual clock under --fast) reaches `due`. Safe from any thread.
 * skies_interrupt_unpost_at drops such entries before they run and returns how many
 * it dropped. */
void skies_interrupt_post_at(SkiesInterruptHandler handler, void *context, long long due);
int skies_interrupt_unpost_at(SkiesInterruptHandler handler, void *context);

/* Runs due alarms and queued handlers if interrupts are enabled. Game thread only. */
void skies_interrupt_poll(void);

/* Nonzero while a queued handler runs (inside skies_interrupt_poll's delivery): nothing
 * else can be delivered until it returns, as on the console, where a handler runs with
 * interrupts disabled. Game thread only. */
int skies_interrupt_delivering(void);

/* ARAM transfers, completed at once (src/host/audio.c). `aram` is an offset into
 * aurora's ARAM; a range outside it is logged and skipped. */
void skies_aram_write(unsigned int aram, const void *source, unsigned int length);
void skies_aram_read(void *destination, unsigned int aram, unsigned int length);

/* The host DSP (src/host/dsp.c): runs one MusyX command list, given its host
 * address, mixing its voices and sending the frame to the audio output. Game thread. */
void skies_dsp_run(const void *command_list);

/* Audio output (src/host/audio_output.c): the host DSP's frames of `frames` 16-bit
 * stereo samples at 32 kHz, interleaved left first. They play on the default device
 * unless --fast, --background or --mute (skies_audio_mute).
 * --dump-audio <file.wav> [--dump-seconds <n>] also writes them to a WAV file
 * (skies_audio_dump_configure; 0, logged, on a bad value): from the first frame, or
 * once skies_audio_dump_start is called when skies_audio_dump_hold was; after n
 * seconds the file is closed and skies_audio_dump_finished turns 1, and the VI layer
 * ends the run. */
void skies_audio_output(const short *samples, unsigned int frames);
void skies_audio_mute(int mute);
/* --music-volume and --effects-volume (src/features/music/volume.c, docs/audio.md "Volume"), in percent of the game's own;
 * 0, having logged why, outside 0 to 100. The music's is the Dreamcast soundtrack's too. */
int skies_volume_set(int music, int effects);
/* For the mixers: once a sound frame, then a voice's gain by its parameter block, and the music's, in 32768ths. */
void skies_volume_frame(void);
int skies_volume_voice(const void *parameter_block);
int skies_volume_music(void);
int skies_volume_turned_down(void); /* whether either is below 100% now */
int skies_audio_dump_configure(const char *path, const char *seconds);
void skies_audio_dump_hold(void);
void skies_audio_dump_start(void);
int skies_audio_dump_finished(void);
/* Notes the dump's sample at the retrace that shows `tick`'s picture, in <file>.ticks.txt
 * (audio_output.c): VI layer, once per presented tick. */
void skies_audio_dump_tick(unsigned int tick);
/* The SDL audio device the output plays on, 0 if none. */
unsigned int skies_audio_output_device(void);

/* The Dreamcast soundtrack (--dreamcast-music <dir>, src/features/music/dc_music.c,
 * decision 0018): songs with a recording in <dir> play from it instead of MusyX.
 * Configure once (0, logged, without a readable manifest), then with NULL and the same
 * folder to have the next songs come from MusyX or from it. The
 * audio output advances it by each AI buffer's `ai_frames` at 32 kHz; `play` says
 * whether that buffer was queued for the device, and `ratio` is its playback ratio.
 * The dump calls write <file>.dreamcast.wav beside a --dump-audio file. */
int skies_dc_music_configure(const char *dir);
/* --gamecube-intro-music: the opening scene's song (m0372) stays on MusyX. */
void skies_dc_music_gamecube_intro(int on);
void skies_dc_music_advance(unsigned int ai_frames, int play, float ratio);
void skies_dc_music_dump_start(const char *path);
void skies_dc_music_dump_close(void);

/* The sound test (--sound-test NAME[:VARIANT], src/devtools/sound_test.c): plays a
 * song through the game's own path once the title screen is up. Configure before the
 * game starts (0, logged, on a bad name); the VI layer polls once per presented frame. */
int skies_sound_test_configure(const char *argument);
void skies_sound_test_poll(unsigned int frame);

/* MEM1 on the host: more than the console's 24 MB, since host structs holding
 * pointers are larger (plan section 5.4). */
#define SKIES_MEM1_SIZE (64u * 1024 * 1024)

/* Guest addresses: 32-bit stand-ins for host pointers that the game keeps in 32-bit
 * slots (src/game/include/guest.h). MEM1 maps to SKIES_GUEST_MEM1 + its offset, the retail
 * data and functions to their retail addresses. 0 is NULL both ways. */
#define SKIES_GUEST_MEM1 0x90000000u
unsigned int skies_guest_address(const void *host);
void *skies_host_address(unsigned int guest);
/* The same without stopping: 0 for a host address that has no guest address. */
unsigned int skies_guest_address_lookup(const void *host);

/* For a write of `size` bytes (1, 2 or 4) at the retail data address `address`, in the
 * game's view: sets bytes[k] to the host byte that holds retail byte address + k, which
 * is the value's byte k counted from the most significant (src/formats/retail_data.c,
 * docs/cheats.md). Returns 0, with the reason in `why`, for an address the port cannot
 * place: outside the retail data, or a pointer or unmapped byte of a symbol laid out on
 * its own. Valid once the retail data is loaded. */
int skies_retail_write_target(unsigned int address, unsigned int size, unsigned char *bytes[], char *why,
                              size_t why_size);
/* The host slot that holds the retail pointer at `address` (4-aligned, in the retail
 * data): a host pointer (*host_pointer = 1) where a symbol laid out on its own keeps
 * one, else a host-order u32 holding a guest or retail address (decision 0008). NULL,
 * with the reason in `why`, when nothing there is a pointer or a word. */
void *skies_retail_pointer_slot(unsigned int address, int *host_pointer, char *why, size_t why_size);

/* Fills the game's data from the DOL on the open disc (decision 0005). Returns 0,
 * having logged why, when the disc is not the one the port is built for. */
int skies_retail_data_load(void);
/* The disc's own DOL bytes for [address, address + size) in its data sections, as the
 * disc has them (before --tables changes anything), or NULL; valid once
 * skies_retail_data_load has checked the DOL. skies_retail_dol_offset is where they
 * start in the DOL file, or -1. */
const unsigned char *skies_retail_disc_bytes(unsigned int address, unsigned int size);
long skies_retail_dol_offset(unsigned int address, unsigned int size);
/* The disc's game id when it is not the US disc and its executable was rebuilt in the US
 * layout (decision 0047, "GEAP8P" for the European disc), else NULL; set by
 * skies_retail_data_load. skies_retail_disc_bytes and skies_retail_dol_offset then
 * describe that rebuilt copy. */
extern const char *skies_retail_region;

/* Decodes the console's ROM font from a dump (font_western.bin). Returns 0, having
 * logged why, when the file is missing or not a font. */
int skies_font_load(const char *path);
/* Loads the free stand-in for that font built into the port (Dolphin's, from Droid Sans:
 * assets/font), for a player who has no dump. Returns 0 only if the build's copy is broken. */
int skies_font_load_builtin(void);
/* Whether `path` reads as a font skies_font_load would take (for the launcher). */
int skies_font_check(const char *path);

/*
 * The --background run mode (src/host/log.c), for unattended runs: on macOS the
 * process gets no Dock icon and does not take focus when it starts, and startup
 * errors are logged without a dialog that would keep the process waiting. The window
 * still shows (aurora pauses a hidden one). Enable before aurora_initialize; apply
 * after it.
 */
void skies_background_enable(void);
void skies_background_apply(void);
int skies_background_mode(void);

/* The shader notice (shader_notice.cpp): "Compiling shaders... N left" in a corner
 * while aurora compiles pipelines for more than half a second, and a log line when
 * they are done. Draw before the frame is presented; off under --background. */
void skies_shader_notice_draw(void);

/*
 * The --fast run mode (src/host/os.c): the game runs on one virtual clock, in
 * timer ticks (bus clock / 4), instead of the host's. The VI layer advances it a
 * field at a time whenever the game waits for a retrace; nothing sleeps.
 */
void skies_fast_enable(void);
void skies_pace_enable(void); /* --pace: the virtual clock held to real time (src/host/vi.c) */
int skies_paced(void);        /* --pace is on */
void skies_pace_from(unsigned int frame); /* --pace-from: --pace from that frame on */
int skies_fast(void);
/* --retail-disc-polls: under --fast, a disc poll moves the clock only when it spins (src/sdk/dvd.c). */
void skies_retail_disc_polls_enable(void);
int skies_retail_disc_polls(void);
unsigned long long skies_fast_time(void);
void skies_fast_advance(unsigned long long ticks);

/* Under --fast: queues the AI DMA interrupts whose buffers ended by the virtual
 * clock's current time (src/host/audio.c). */
void skies_ai_advance(void);

/* Under --fast, for a poll the game spins on: moves the virtual clock on to `until`
 * (a pending completion's due time), or to the next field boundary if that comes
 * first or `until` is negative; retraces themselves run at the next VI call
 * (src/host/vi.c). */
void skies_fast_idle(long long until);

/* Under --fast: waits for aurora's DVD worker to queue every read due by `now`
 * (src/sdk/dvd.c). */
void skies_dvd_settle(long long now);
/* Reads where each file lies on the disc image at `disc`, for the drive's timing
 * (src/sdk/dvd.c). */
void skies_dvd_load_layout(const char *disc);
/* When the next disc read in flight ends, or -1 when none is (src/sdk/dvd.c). */
long long skies_dvd_next_due(void);

/* Opens the first frame; called once before the game's main. With `frames` above
 * zero, the session ends cleanly after that many frames (the --frames option). */
void skies_vi_start(unsigned int frames);
/* Frames presented so far (counted at the VI frame boundary). */
unsigned int skies_vi_frames(void);
void skies_vi_settle(int ticks); /* the next ticks wait for the shaders they draw with */

/* Scripted controller input for unattended runs (--press, src/sdk/pad.c):
 * comma-separated FRAME:BUTTONS[:HOLD] entries, BUTTONS joined with '+' from A, B, X,
 * Y, Z, L, R, START, UP, DOWN, LEFT, RIGHT; each holds the buttons on controller 1 from
 * that frame for HOLD frames (default 4). Returns 0 and logs on a malformed script. */
int skies_pad_script(const char *script);
int skies_pad_record(const char *path);
int skies_pad_replay(const char *path);
void skies_pad_pace_after_replay(void); /* --pace-after-replay: --pace once the replay hands over */
/* --autopilot (src/devtools/autopilot.c): walks waypoints and presses buttons on
 * controller 1. skies_autopilot_pad fills the pad and returns 1 while it is driving. */
int skies_autopilot_open(const char *path);
/* --route (src/devtools/pilot.c, docs/routes.md): follows a route of goals by reading the
 * game's state. skies_pilot_pad fills the pad and returns 1 while it is driving. */
int skies_pilot_open(const char *path, const char *log_path);
/* --explore-log: where the explorer (src/devtools/explore.c) writes its picks; NULL keeps explore-log.txt. */
void skies_explore_set_log(const char *path);
/* events.c, as the player starts a script entry: the route log takes its waiting digests. */
void skies_pilot_entry_starts(void);
/* --trace-events (src/devtools/events.c, docs/routes.md): the game's events, one a line.
 * skies_events_frame runs at each frame boundary whether or not the file is open, since
 * the pilot senses through it. */
int skies_trace_events_open(const char *path);
void skies_events_frame(void);
unsigned int skies_events_entries(unsigned int *number, unsigned int *frame);
unsigned int skies_events_answers(int *answer);
unsigned int skies_events_story_digest(void);
unsigned char *skies_events_window(void);
int skies_events_on_ship(void);
int skies_events_waits_press(void);
unsigned int skies_events_jumps(void);

/* Memory writes for unattended runs (--cheat <file>, src/features/cheats/cheats.c and
 * docs/cheats.md), so a route can set what Dolphin's write_memory or an Action Replay
 * code sets. skies_cheats_load parses the file (before the disc opens);
 * skies_cheats_resolve places each write on the host once the retail data is loaded;
 * skies_cheats_apply makes the writes due at presented frame `frame`, at the VI frame
 * boundary before the game's next frame runs. The first two return 0 having logged
 * why. */
int skies_cheats_load(const char *path);
int skies_cheats_resolve(void);
void skies_cheats_apply(unsigned int frame);
/* The cheats menu (cheat_menu.cpp): L + R + Start on controller 1. skies_cheat_menu_pad
 * takes controller 1 as the game would read it and returns 1 while the menu has it;
 * skies_cheat_menu_frame applies the random-battle toggles at the VI frame boundary;
 * skies_cheat_menu_draw draws the overlay before the frame is presented.
 * skies_cheat_menu_encounters sets both random-battle toggles (--no-encounters starts the menu
 * with them off); the get says whether either is on. */
void skies_cheat_menu_encounters(int on);
int skies_cheat_menu_encounters_get(void);
void skies_cheat_menu_encounters_from(unsigned int frame);
struct PADStatus;
int skies_cheat_menu_pad(const struct PADStatus *pad);
void skies_cheat_menu_frame(void);
void skies_cheat_menu_draw(void);
/* The game state the cheats menu's Items and Party pages change (game_edit.c, docs/cheats.md
 * "Items and party"). skies_edit_blocked names what stops a change now (a battle, a ship
 * battle, the game's menu, a shop, no game yet), or is NULL. Every change goes through the
 * game's own functions; the counts and levels returned are the game's after it. */
#define SKIES_EDIT_KINDS 8
const char *skies_edit_blocked(void);
const char *skies_edit_kind_name(int kind);
int skies_edit_kind_first(int kind);
int skies_edit_kind_count(int kind);
const char *skies_edit_item_name(int kind, int id);
int skies_edit_item_held(int id);
int skies_edit_item_in_use(int kind, int id);
int skies_edit_item_set(int kind, int id, int count);
int skies_edit_gold(void);
void skies_edit_gold_set(int gold);
int skies_edit_party_size(void);
int skies_edit_member_in_party(int member);
const char *skies_edit_member_name(int member);
int skies_edit_member_level(int member);
int skies_edit_member_join(int member);
int skies_edit_member_leave(int member);
int skies_edit_member_level_up(int member);
void skies_edit_party_heal(void);
/* Rates (rates.c, docs/cheats.md "Rates"): random battles on foot and on the world map, and
 * the experience, gold and magic experience a won battle gives, each kept in quarters (4 is
 * the console's) and set by --encounter-rate, --exp-rate, --gold-rate and --magic-exp-rate;
 * the cheats menu's second page changes them during play. skies_rates_configure returns 0,
 * having logged why, on a value that is not a rate. --hold-b-skips-battles stops the
 * encounter clock while B is held (skies_rates_pad sees controller 1 as the game reads it).
 * The game's hooks (skies_rates_encounter_steps and the rest) are declared where they are
 * called. */
enum { SKIES_RATE_ENCOUNTERS, SKIES_RATE_WORLD_MAP, SKIES_RATE_EXP, SKIES_RATE_GOLD, SKIES_RATE_MAGIC_EXP, SKIES_RATE_COUNT };
int skies_rates_configure(int kind, const char *text);
void skies_rates_hold_b_enable(int on);
void skies_rates_pad(unsigned int buttons);
int skies_rate_get(int kind);
void skies_rate_set(int kind, int quarters);
void skies_rate_step(int kind, int direction);
const char *skies_rate_name(int kind);
const char *skies_rate_label(int quarters);
/* --easy-battles (easy_battles.c): the party at full HP, enemies at 1 HP in battle. */
void skies_easy_battles_enable(int on);
void skies_invincible_enable(void);
void skies_invincible_from(unsigned int frame);
void skies_easy_until(unsigned int frame);
void skies_sparring_from(unsigned int frame);
void skies_sturdy_from(unsigned int frame);
void skies_easy_battles_battle_set_up(void);
void skies_easy_battles_ship_set_up(void);
void skies_easy_battles_frame(void);
int skies_easy_battles_holds(int slot); /* the battle code's knock-out hooks */
int skies_easy_battles_spare(int slot);
/* Live battles (--live-battles, src/features/live_battle, the development notes):
 * the prototype of the real-time battle mode. skies_live_battle_pad takes controller 1 as
 * the game would read it and returns 1 while the mode reads it itself (the game then sees
 * it released); skies_live_battle_draw draws its debug overlay before the frame is
 * presented. Its hooks in the battle code are declared where they are called. */
void skies_live_battle_enable(int on);
int skies_live_battle_pad(const struct PADStatus *pad);
void skies_live_battle_draw(void);
/* New Game+ (--new-game-plus, src/features/newgameplus/new_game_plus.h, docs/new-game-plus.md):
 * a third line on the title starts a new game with the party of a save from the story's end. */
void skies_new_game_plus_enable(int on);
/* --retail-card-pacing: the save menu's card steps one a frame (memory_card_scan_slot, memory_card_write_save). */
extern int skies_retail_card_pacing;

/* Lip sync (--lip-sync <dir>, src/features/dialogue/lip_sync.c, docs/lip-sync.md): while
 * a speaker's line types out, their face swaps to its open-mouth art from <dir> in time
 * with the text. Off by default (dir NULL). The game's message
 * window reports each step (skies_lip_sync_note) and the model texture bind asks for the art
 * (skies_lip_sync_bind); both are declared where they are called. */
void skies_lip_sync_enable(const char *dir);
/* The dialogue log (--dialogue-log, src/features/dialogue/dialogue_log.cpp,
 * docs/dialogue-log.md): Back (Select, View) or Backspace opens a history of the dialog
 * box's lines over the game. Off by default. The dialog box reports each message
 * (skies_dialogue_log_begin and the rest, declared where they are called); PADRead calls
 * _pad (1 while the log has controller 1, which the game then sees released) and vi.c
 * calls _draw before each frame ends. */
void skies_dialogue_log_enable(int on);
/* Once the language is open and before the first frame: with Japanese, the log's font. */
void skies_dialogue_log_prepare(void);
/* The log belongs to the save: save_build_image_from_game calls _stamp, save_restore_game_from_image
 * _restore, and a New Game (title_front_state14_clear_for_new_game) _clear. */
int skies_dialogue_log_pad(const struct PADStatus *pad);
void skies_dialogue_log_draw(void);
/* The game's text (a name: an item's, a character's) as UTF-8 for an overlay, converted as the
 * log converts it, whatever the language and its encoding (the cheats menu's Items and Party
 * pages). */
void skies_game_text_utf8(const char *text, char *out, size_t size);

/* Photo mode (src/features/photo/photo_mode.cpp, docs/photo-mode.md, decision 0053): L + R + Y
 * or P freezes the game on a tick drawn whole, and a free camera flies round it; F12 saves the
 * picture on screen. On unless --no-photo-mode (skies_photo_enable). PADRead calls _pad (1 while
 * photo mode has controller 1, which the game then sees released); vi.c calls _event with each
 * window event, _frame_opens as a frame opens (1: the tick is photo mode's), _capturing,
 * _hold after that tick (it returns when photo mode closes), _screenshot_point where a picture's
 * scene is drawn and its overlays are not, and _draw before a frame is presented. */
union SDL_Event;
void skies_photo_enable(int on);
int skies_photo_pad(const struct PADStatus *pad);
void skies_photo_event(const union SDL_Event *event);
int skies_photo_frame_opens(void);
int skies_photo_capturing(void);
void skies_photo_hold(int kept);
void skies_photo_screenshot_point(void);
void skies_photo_draw(void);
/* Window events for photo mode's hold (vi.c): 0 while the window is minimized. */
int skies_vi_poll_events(void);
/* Saves the frame being drawn to `path`, compressed (src/devtools/capture.cpp); 0 when it
 * cannot be read. */
int skies_capture_to(const char *path);
/* The same of what ImGui drew in the frame just ended, between two frames: the launcher. */
int skies_capture_screen(const char *path);
void skies_capture_words(unsigned int frame);
/* The same to a function, for a save state's picture: RGB rows from the top, or NULL. */
typedef void (*skies_capture_taker)(const unsigned char *rgb, unsigned int width, unsigned int height);
int skies_capture_pixels(skies_capture_taker taker);
int skies_photo_hud_task(void *callback); /* whether a task with this callback draws the HUD */

/* Stretched time (SKIES_STRETCH, src/features/graphics/stretch.cpp): a tick's frame opens; whether its
 * pictures are the next one's to show; shows them (kept: whether the tick could be kept). */
void skies_stretch_frame_opens(void);
int skies_stretch_active(void);
void skies_stretch_show(int kept);
const char *skies_capture_directory(void);
/* --photo-script <spec>: photo mode's scripted openings and shots (docs/photo-mode.md). */
void skies_photo_script(const char *spec);
/* Whether the cheats menu is open (cheat_menu.cpp). */
int skies_cheat_menu_open(void);
/* Whether the player picked Quit game in it and the session can end now (cheat_menu.cpp). */
int skies_cheat_menu_quits(void);
/* Whether the menu has its Quit game line: always, but for a replay recorded without it (pad.c). */
int skies_pad_menu_has_quit(void);
/* And its Options line, for a game the launcher started; and what is changed there, noted by
 * --record-pad and handed back at its frame by --replay-pad (NULL when no more is due). */
int skies_pad_menu_has_options(void);
void skies_pad_record_option(const char *option);
const char *skies_pad_replay_option(void);

/* --check-converters <report> (src/devtools/convcheck.c): every disc converter over
 * every file of its format; returns 0 when the report cannot be written. */
int skies_check_converters(const char *path);
/* A whole disc file by its entry number, AKLZ-decoded as the loader would (convcheck.c);
 * the caller frees it. NULL when it cannot be read. */
unsigned char *skies_disc_read_whole(int entry, size_t *length);
/* An AKLZ file's unpacked bytes (convcheck.c, as loader_load_sync unpacks it); the caller
 * frees them. NULL when `data` is not AKLZ. */
/* --check-language-scripts <report> (field_hook.c, decision 0048): every field script through
 * the Japanese text splice, one line each; 0 when the report cannot be written. */
int skies_check_language_scripts(const char *path);
unsigned char *skies_aklz_unpack(const unsigned char *data, size_t length, size_t *out_length);

/* Enemy scripts in Lua (src/features/scripting, docs/enemy-scripts.md, decision 0023).
 * --scripts <dir> plays on-foot enemies through the Lua in <dir>/retail; --check-scripts
 * runs each disc program beside its Lua and stops at a difference. Configure before
 * skies_scripts_load, which runs after the retail data loads; it returns 0 (with the
 * reason logged) when the options cannot be met. */
void skies_scripts_configure(const char *dir);
/* Without --scripts (design step 6): the enemies and enemy ships play through the Lua in
 * the port's own folder (SDL's pref path + "scripts": ~/Library/Application Support/
 * Skies Eternal/scripts on the Mac), which skies_scripts_load converts from the disc first
 * when it is missing or from an older converter. If that fails, the disc's programs play.
 * The field scripts stay behind --scripts. --no-scripts skips this. */
void skies_scripts_configure_default(void);
void skies_scripts_check_enable(void);
int skies_scripts_load(void);
/* What draws the progress of that conversion (0 to 1), given before skies_scripts_load; it
 * returns 0 when the player closed the window. skies_scripts_load then stops and returns 0,
 * with nothing kept, and skies_scripts_left returns 1. */
void skies_scripts_show_progress(int (*draw)(float done));
int skies_scripts_left(void);
/* The enemy scripts' stats for an enemy record about to be put into host order (disc byte
 * order, 0x20C bytes), sitting `where` (SKIES_ENEMY_IN_*, enemy_program.h): written over it
 * with --scripts, compared with it under --check-scripts (enemy_hook.c). Nothing without
 * --scripts. */
void skies_enemy_record_loaded(unsigned char *record, int where);
/* The same for a block's formations (an .enp block), encounter routes (an .ect body) and
 * event battles (epevent.evp), before the block is put into host order. */
void skies_enemy_formations_loaded(unsigned char *block, unsigned int length);
void skies_enemy_rates_loaded(unsigned char *block, unsigned int length);
void skies_enemy_events_loaded(unsigned char *block, unsigned int length);
/* The battle file (a path the game opens, "../battle/ecinit078.dat") whose record loads
 * next, for patches on that file alone (patch.enemy's `here`). */
void skies_enemy_config_file(const char *path);
/* --extract-scripts <dir> converts every enemy program on the disc into <dir>/retail,
 * checking each against its program on every path; --verify-scripts <dir> checks the
 * files already there. Both return 1 when every record passed. */
int skies_extract_scripts(const char *dir);
int skies_verify_scripts(const char *dir);
/* The field scripts as Lua (field_hook.c, decision 0024), under <dir>/retail as `root`:
 * extraction writes events/, text/ and names/files.lua and checks each script compiles
 * back to the disc's; verifying checks the files already there; open readies the hook in
 * field_script_load (a root without field scripts is reported, and the disc's play).
 * Each returns 1 when every script passed (open: unless Lua cannot start). */
int skies_field_scripts_extract(const char *root);
int skies_field_scripts_verify(const char *root);
int skies_field_scripts_open(const char *root);
/* The battle effect files as Lua (src/features/effects, decision 0028), under <dir>/retail
 * as `root`: extraction writes effects/ and checks each file builds back to the bytes the
 * game reads of the disc's; verifying checks the files already there. Each returns 1 when
 * every file passed. */
int skies_effect_scripts_extract(const char *root);
int skies_effect_scripts_verify(const char *root);

/* The game's data tables in Lua (src/features/tables, docs/game-tables.md, decision
 * 0025). --extract-tables <dir> writes <dir>/retail/tables and names from the disc and
 * checks that they give back every byte; --verify-tables <dir> checks the files already
 * there. Both return 1 when every table passed. --tables <dir> (configure before
 * skies_retail_data_load) loads <dir>/retail/tables: skies_retail_data_load calls
 * skies_tables_apply_dol on its copy of the DOL (0 when a file cannot be loaded), and
 * growth_tables_load calls skies_tables_apply_file on its copy of a disc file. */
int skies_extract_tables(const char *dir);
int skies_verify_tables(const char *dir);
void skies_tables_configure(const char *dir);
int skies_tables_apply_dol(unsigned char *dol, unsigned int dol_size);
void skies_tables_apply_file(const char *name, unsigned char *data, unsigned int length);

/* Map object lists in Lua (src/features/mapobjects, docs/map-objects.md, decision 0026).
 * --extract-maps <dir> writes every model file's object list into <dir>/retail/maps,
 * each read back to the disc's bytes; --verify-maps <dir> checks the folder against the
 * disc. Both return 1 when every file passed. --map-objects <dir> plays the files there
 * in place of the disc's lists: configure before skies_map_objects_load, which reads the
 * folder and returns 0 (with the reason logged) when it cannot. The game's model loader
 * and field publish paths call the capture, publish and release hooks (map_hook.c). */
int skies_extract_maps(const char *dir);
int skies_verify_maps(const char *dir);
void skies_map_objects_configure(const char *dir);
int skies_map_objects_load(void);

/* Disc files from mods (src/features/modfiles, docs/modding/files.md, decision 0029): each
 * mod's files/ folder in the scripts folder's mods/ (load order), then --files <dir>, laid
 * out as the disc is, in place of the disc's files of the same paths (or added). Configure
 * before skies_mod_files_load, which runs after skies_scripts_load (so the converters read
 * the disc's own files) and returns 0 when --files names no folder or a file in it cannot
 * be used. skies_scripts_folder is the scripts folder, or NULL under --no-scripts. */
void skies_mod_files_configure(const char *dir);
int skies_mod_files_load(void);
const char *skies_scripts_folder(void);
/* Writes the mods the game ships (assets/mods) into <scripts_folder>/mods where that folder
 * has none of them or another version, each turned off (src/features/modfiles/bundled_mods.c).
 * Only the port's own scripts folder gets them (not a --scripts folder): as the game
 * configures it, and in the launcher before it lists the mods. */
void skies_bundled_mods_install(const char *scripts_folder);

/* --trace-rng <file> (src/devtools/trace.c): the RNG state at each presented frame. */
int skies_trace_rng_open(const char *path);
/* --trace-dvd <file> (src/devtools/trace.c): each disc read's request and completion. */
int skies_trace_dvd_open(const char *path);
void skies_trace_dvd(const char *what, unsigned int offset, unsigned int length);
void skies_trace_rng_frame(unsigned int frame);
/* --trace-gx <file> (src/devtools/trace.c): per presented frame, a hash of what the port
 * handed aurora and of what aurora handed the GPU. */
int skies_trace_gx_open(const char *path);
void skies_trace_gx_frame(unsigned int frame);
/* --trace-pos <file> (src/devtools/trace.c): the player actor's position and heading. */
int skies_trace_pos_open(const char *path);
/* --trace-action <file> (src/devtools/trace.c): the player actor's action state, motion,
 * motion frame and position whenever one changes. */
int skies_trace_action_open(const char *path);
void skies_trace_action_frame(unsigned int frame);
/* --trace-actors FIRST:LAST:<file> (src/devtools/trace.c): every actor's record. */
int skies_trace_actors_open(const char *spec);
void skies_trace_actors_frame(unsigned int frame);
int skies_trace_frame_time_open(const char *path); /* vi.c */
int skies_trace_seeds_open(const char *path);
/* The function trace build (src/devtools/coverage.c, docs/coverage.md): --trace-coverage,
 * --trace-fn and --knock-out. skies_coverage_write writes the records at exit, a soft reset
 * or a fatal error; skies_coverage_frame runs once per presented frame. */
int skies_trace_coverage_open(const char *path);
int skies_fn_trace_configure(const char *trace, const char *log, const char *frames, const char *bytes,
                             const char *max, const char *knock);
void skies_coverage_write(void);
void skies_coverage_frame(unsigned int frame);
void skies_trace_seed(unsigned int value);
void skies_trace_pos_frame(unsigned int frame);
/* --trace-area <file> (src/devtools/trace.c): who a battle move with an area reaches. */
int skies_trace_area_open(const char *path);
int skies_trace_area_on(void);
void skies_trace_area_centre(int collector, int target, int width, int height, int centred_on, float x, float z);
void skies_trace_area_collected(const short *ids, int count);
void skies_trace_area_triangle(const void *a, const void *b, const void *c, const signed char *ids, int count);
void skies_trace_area_probe(int owner, int found, int probes, float x, float z);
void skies_trace_area_released(int slot, int actor_mode);
void skies_trace_area_hp(int slot, int before, int after);

/* The memory card (src/sdk/card.c, docs/saves.md): slot A is the GCI folder
 * <user folder>/USA/Card A, as Dolphin's GC folder holds it. --card-dir <dir> is passed
 * to aurora as the user folder (src/app/main.c); this makes <dir>/USA/Card A. Call
 * before aurora starts; returns 0 having logged why when the folder cannot be made. */
int skies_card_configure(const char *directory);

/* --disc-error <message>:<first>-<last> (src/devtools/disc_status.c): the drive reports the
 * game's disc-error message (0 to 4) between two presented frames. Returns 0 when the text is
 * not that. */
int skies_disc_error_configure(const char *text);

/* Save anywhere (--save-anywhere, src/features/saves/save_anywhere.c, decision 0017): L + R +
 * Z on controller 1 opens the game's save menu wherever the player has free control.
 * Enable before the game starts; the VI layer polls once per presented frame. */
void skies_save_anywhere_enable(int on);
/* The second screen's companion (--companion, src/features/companion/companion.c): a snapshot of
 * the party and the battle for a dual-screen handheld's bottom screen, taken once per presented
 * frame. Enable before the game starts. */
int skies_companion_configure(void);
/* The disc image's path, for the world map's region file (read on a thread of its own). */
void skies_companion_disc(const char *path);
int skies_companion_enabled(void);
void skies_companion_frame(void);
void skies_companion_drop_commands(void); /* photo mode closes: its buttons' presses meanwhile go unheard */
void skies_save_anywhere_poll(unsigned int frame);
/* The second screen's Save button: whether save anywhere is on, whether a save could be asked
 * for now, and asking (1 if the save menu was asked for). */
int skies_save_anywhere_enabled(void);
int skies_save_anywhere_ready(void);
int skies_save_anywhere_request(unsigned int frame);
/* Whether a cutscene, a dialogue or a menu holds the player (the second screen dims). */
int skies_save_anywhere_scene(void);
int skies_save_anywhere_take_request(void); /* that button, on the world map: asking takes it */
int skies_save_anywhere_combo(void); /* on, with the three buttons down: the world map's panel goes to Save */

/* Load where saved (--load-where-saved, src/features/saves/load_where_saved.c, decision
 * 0033): a loaded save puts the player on the spot he saved on instead of where the
 * scene's load places him. Enable before the game starts; the VI layer polls once per
 * presented frame; the save image and the player task call the rest (src/game). */
void skies_load_where_saved_enable(int on);
int skies_load_where_saved_enabled(void);
void skies_load_where_saved_poll(unsigned int frame);
/* A loaded scene with no way to load is entered from a neighbour (src/features/saves/unplaced_load.c). */
void skies_unplaced_load_poll(unsigned int frame);

/* Save files (--save-files, src/features/saves/save_files.c, decision 0032): the save and
 * Continue screens skip the memory card question and list 98 saves on fourteen pages
 * (L and R turn them), kept in slot A's folder as card mode keeps them. The
 * launcher sets it. --import-card <file> copies the Skies saves of a Dolphin card image
 * or .gci into that folder as the card starts (_import, called by CARDInit; returns the
 * number copied). The card menu calls the rest (src/game/menus). */
extern int skies_save_files;
void skies_save_files_enable(int on);
void skies_save_files_import_from(const char *path);
int skies_save_files_import(void);

/* Automatic saves (--auto-save, src/features/saves/auto_save.c, decision 0063): every few minutes, at
 * a moment nobody is steering, a save state in one of three slots of their own and a save in one of
 * three files of their own. The launcher sets it. */
void skies_auto_save_enable(int on);
int skies_auto_save_enabled(void);

/* Start in a scene (--start-scene, src/features/startscene/start_scene.c,
 * docs/start-scene.md): _configure takes "me002a" and returns 0 for a name that is not a
 * scene's. The title (src/game/menus/title_front.c) calls the other two. */
int skies_start_scene_configure(const char *name);
int skies_start_scene_pending(void);
char *skies_start_scene_take(void);

/* Quick moves (src/features/quickmove/quick_move.c, docs/quick-move.md): --quick-ladders,
 * --quick-doors, --quick-diving and --quick-moonfish, each off by default;
 * the game's hooks ask the getters and the helpers there. */
void skies_quick_ladders_enable(int on);
/* --quick-doors[=N]: a door runs N times as fast (2 to 4, 0 for off; returns 0 for another N). */
int skies_quick_doors_enable(unsigned int speed);
void skies_quick_diving_enable(int on);
void skies_quick_moonfish_enable(int on);
int skies_quick_ladders(void);
int skies_quick_doors(void);
int skies_quick_diving(void);
int skies_quick_moonfish(void);

/* --cigar (src/features/scripting/cigar.c, docs/restorations.md): Gilder's introduction
 * with the cigar Legends cut, and the cigars of his parrot, Dyne, a man in Nasrad and two merchants
 * (src/features/restorations/restored_models.c).
 * Off by default; a scene keeps what it was loaded with. */
void skies_cigar_enable(int on);
int skies_cigar(void);

/* --dreamcast-scenes (src/features/scripting/dreamcast_scenes.c, docs/restorations.md): the
 * blood on Ramirez's hand before the last battle and the Nasr merchant's greeting, which
 * Legends cut. Off by default; a scene keeps what it was loaded with. */
void skies_dreamcast_scenes_enable(int on);
int skies_dreamcast_scenes(void);

/* --dreamcast-dancer (src/features/restorations/restored_models.c, docs/restorations.md): the
 * dancer Belleza plays in see-through trousers, as on the Dreamcast. Off by default; a
 * model keeps what it was loaded with. */
void skies_dreamcast_dancer_enable(int on);

/* --dreamcast-victory-pose (src/features/restorations/smoking_pose.c, docs/restorations.md):
 * Gilder's smoking victory pose, from the folder --dreamcast-textures names, in about half the
 * battles won with someone hurt. Off by default; its files go on the disc
 * only as the game starts (_ready), so it must be on then to be turned on later.
 * --victory-pose <cigar|parrot> has it in every battle or in none; 0 for another word. */
void skies_smoking_pose_enable(int on, const char *textures_folder);
int skies_smoking_pose_ready(void); /* its files are on the disc, which happens only as the game starts */
int skies_smoking_pose_force(const char *pose);
/* A battle is being set up: tosses for its pose. */
void skies_smoking_pose_battle(void);
/* The disc path a file is to be read from: `path`, or this battle's own version of it. */
const char *skies_smoking_pose_path(const char *path);

/* --dreamcast-fog (src/features/restorations/dreamcast_fog.c, docs/restorations.md): the scene
 * fog Legends turns off, drawn as the Dreamcast draws it where GX can match it. Off by default.
 * skies_dreamcast_fog_ramp gives fade_layer_apply_fog the planes
 * of a GX_FOG_PERSP_LIN for a layer it would leave without fog, or 0. */
void skies_dreamcast_fog_enable(int on);
int skies_dreamcast_fog_ramp(float start, float end, float height, float width, float near_z, float far_z,
                             float *fog_start, float *fog_end);

/* The US English text's fixes (src/features/scripting/field_hook.c, docs/restorations.md):
 * Gilder's name on his "Before we set sail" line. On by default; --no-text-fixes turns
 * them off. */
void skies_text_fixes_enable(int on);
int skies_text_fixes(void);

/* --quick-doors: the player started script entry `number` (script_entry_select_number). */
void skies_quick_door_entry(unsigned int number);
/* --quick-doors: a script command that swings a door, fades or warps has started (the
 * callers pass the number: game code does not include this header). */
#define SKIES_QUICK_DOOR_SWING 0
#define SKIES_QUICK_DOOR_FADE 1
#define SKIES_QUICK_DOOR_WARP 2
void skies_quick_door_command(int command);
/* --quick-doors: once per presented frame (vi.c), ends a fast-forward when its door is done. */
void skies_quick_doors_frame(void);
/* --quick-doors: the game's speed a door asks for now, 1 when none (skies_fast_forward_frame
 * sets it, the sound at real time). */
unsigned int skies_quick_doors_speed(void);
/* Camera control (--camera-control[=inverted], src/features/camera/camera_control.c,
 * docs/camera-control.md): on foot the right stick's up and down tilts the follow camera
 * and the D-pad's up and down zooms it, and the D-pad no longer walks Vyse (_dpad, from
 * controller_update_directions). Off by default; the follow
 * camera's step (camera_follow_step) asks the getter and calls _apply, which returns 1
 * while the step should run its full resolve. */
void skies_camera_control_enable(int on, int invert_tilt);
int skies_camera_control(void);
int skies_camera_control_apply(float *distance, int *angle, int input_allowed);
int skies_camera_control_dpad(unsigned int held);
int skies_camera_control_tilt(int units, int angle); /* for mouse_camera.c */
/* The mouse camera (--mouse-camera[=inverted], --mouse-sensitivity <percent>,
 * src/features/camera/mouse_camera.c, docs/camera-control.md "The mouse"): on foot the mouse turns
 * and tilts the follow camera. Off by default. PADRead asks _read for the hand's turn since the
 * last read and gives it, or a replay's, to _turn; camera_follow_step takes it with _begin and _end. */
void skies_mouse_camera_set(int on, int invert);
int skies_mouse_sensitivity_set(int percent); /* 0, having logged why, outside 10 to 500 */
int skies_mouse_camera(void); /* on, or a replay has turned the camera */
/* --click-to-interact (docs/controls.md "A click"): clicks are the game's, the pointer stays on the screen, and
 * the right button held turns the camera as the mouse camera does. */
void skies_click_to_interact_set(int on);
int skies_click_to_interact(void);
int skies_mouse_camera_read(int players, int *yaw, int *pitch);
void skies_mouse_camera_turn(int yaw, int pitch, int from_replay);
int skies_mouse_camera_moved(void); /* since it was last asked */
int skies_mouse_camera_begin(const void *base, void *focus, void *eye, int wanted, int input_allowed, int request);
int skies_mouse_camera_placed(int walks);
float skies_mouse_camera_height(const void *base, const void *focus);
float skies_mouse_camera_over(const void *focus, const void *eye);
void skies_mouse_camera_end(const void *base, const void *focus, void *eye);
void skies_mouse_camera_fly(const void *ship, void *eye, int *wanted, float distance, float ground, int moves,
                            int input_allowed, int dpad, int *turn);
void skies_mouse_camera_ahead(int on);
int skies_mouse_camera_between(int hand, float *yaw, float *pitch);
int skies_pad_mouse_between(float past, float *yaw, float *pitch); /* pad.c: the replay's, or the hand's */
/* A left click for A while the mouse camera is on (src/features/controls/mouse_click.c,
 * docs/controls.md "A click"). PADRead calls it, before the recording is written, so a replay
 * presses the same. `players`: whether controller 1 is the player's own at this read. Returns the
 * buttons it added to the pad. */
int skies_mouse_click_pad(struct PADStatus *pad, int players);
/* Field of view (--field-of-view <percent>, camera_control.c): the 3D view widened by the
 * percent (50 to 200; 100 is the console's). _set returns 0, having logged why, outside that. */
int skies_field_of_view_set(int percent);
int skies_field_of_view_get(void);
/* Whether a --replay-pad file is still playing controller 1 (pad.c). */
int skies_pad_replaying(void);
/* Controller 1 as it stands between two ticks, for the live step (src/sdk/pad.c). `past`: how
 * far past the game's last read the picture is, in ticks (0 to 1), which a recording notes. */
typedef struct SkiesPadNow {
    short stick_x; /* the game's own scale: right and down are above 0, to 127 */
    short stick_y;
    short substick_y;
    unsigned short trigger_left;
    unsigned short trigger_right;
    short raw_x; /* the stick as the controller gave it: right and up are above 0 */
    short raw_y;
} SkiesPadNow;
int skies_pad_now(float past, SkiesPadNow *now);
void skies_pad_replay_hand(float past);
/* A live battle's leader for the live step (src/features/live_battle): the slot the player leads
 * while the follow camera has the view (-1 otherwise), and where the next step would put them with
 * the stick as `now` has it (NULL: as it was at this tick). Returns 0 when the stick does not have
 * them, 1 when they stand (nothing is written), 2 when they move. */
int skies_live_battle_followed(void);
int skies_live_battle_ahead(const SkiesPadNow *now, float *x, float *z, int *yaw);
/* Photo mode from the cheats menu's Tools page (photo_mode.cpp): open it, or save the next
 * picture shown. */
void skies_photo_open(void);
void skies_photo_screenshot(void);
/* --pace: fields of virtual time per field of real time (vi.c; the spell skip). */
void skies_pace_speed(unsigned int speed);
/* The audio output's playback speed, matching skies_pace_speed (audio_output.c). */
void skies_audio_output_speed(unsigned int speed);

/* Touch controls (src/features/controls/touch_controls.cpp, docs/controls.md "Touch controls"):
 * a GameCube pad drawn over the game for a touch screen. --touch-controls auto|on|off (auto on
 * Android, off elsewhere), --touch-size small|medium|large, --touch-opacity <percent>,
 * --touch-style gamecube|diamond; the _set
 * functions return 0 for a value they don't take. main.c calls _prepare while no frame holds
 * ImGui's font atlas; vi.c calls _event with each window event and _draw before a frame is
 * presented; PADRead calls _pad (1 while the pad is shown: controller 1 is then connected), and
 * fast-forward reads _fast_forward_held. */
int skies_touch_controls_set(const char *value);
int skies_touch_size_set(const char *value);
int skies_touch_opacity_set(int percent);
int skies_touch_style_set(const char *value);
void skies_touch_prepare(void);
void skies_touch_event(const union SDL_Event *event);
int skies_touch_pad(struct PADStatus *pad);
int skies_touch_pad_peek(struct PADStatus *pad); /* the same, leaving taps for the game's read */
int skies_touch_fast_forward_held(void);
int skies_touch_shown(void); /* whether the pad is on the screen now */
void skies_touch_draw(void);

/* Battle buttons (src/features/controls/battle_buttons.c, docs/controls.md "Battle
 * buttons"): --battle-buttons gives each command on a field battle's wheel its own button,
 * drawn on its gear. PADRead calls _pad; battle_command_menu_task asks _command;
 * battle_wheel_menu_task turns by _spin_frame and reports the wheel to _wheel; main.c calls
 * _prepare, and vi.c _event and _draw, as for the touch controls. */
void skies_battle_buttons_enable(int on);
int skies_battle_buttons(void);
void skies_battle_buttons_pad(const struct PADStatus *pad);
int skies_battle_buttons_command(int ready, unsigned int *held_word, unsigned int *pressed, unsigned int *repeat);
void skies_battle_buttons_spin(int steps);
int skies_battle_buttons_spin_frame(void);
void skies_battle_buttons_wheel(const float *x, const float *y, const signed char *ready, int selection, float shift);
void skies_battle_buttons_extras(int back, int colour);
/* The ship battle's: ship_command_list_cursor_step asks _ship_command and _ship_gear,
 * ship_command_wheel_draw reports to _ship_wheel, and the grid's round pickers ask _round and
 * report to _rounds. */
int skies_battle_buttons_ship_command(int ready, unsigned int *pressed, unsigned int *repeat);
int skies_battle_buttons_ship_gear(int command);
void skies_battle_buttons_ship_wheel(const float *x, const float *y, const signed char *there,
                                     const signed char *ready, int selection, float shift);
#define SKIES_ROUND_NONE -1    /* no round's button was pressed */
#define SKIES_ROUND_REFUSED -2 /* one was, and the command can't go there */
int skies_battle_buttons_round(unsigned int *pressed, int turn, unsigned int open);
void skies_battle_buttons_rounds(int member, int first, int last, int turn, unsigned int open);
void skies_battle_buttons_prepare(void);
void skies_battle_buttons_event(const union SDL_Event *event);
void skies_battle_buttons_draw(void);

/* The battle bar (src/features/controls/battle_bar.c, docs/controls.md "The battle bar"):
 * --battle-bar gives battles on foot a layout for the mouse and touch, --battle-bar-theme its look
 * (brass, chart, moonlit or plain; 0 for another name), --battle-bar-place where the commands are on
 * foot (auto, bottom or sides; likewise). vi.c calls _event (1 when a finger was
 * the bar's), PADRead calls _pad, battle_camera_apply_view_with_shake _camera, and the battle's
 * menus draw it in place of their own while _active (battle_bar_art.h). */
void skies_battle_bar_enable(int on);
int skies_battle_bar_theme_set(const char *name);
int skies_battle_bar_place_set(const char *name);
int skies_battle_bar(void);
int skies_battle_bar_active(void);
int skies_battle_bar_hides_pad(void);
int skies_battle_bar_event(const union SDL_Event *event);
void skies_battle_bar_pad(struct PADStatus *pad, int free);
int skies_battle_bar_camera(float *eye, float *look);

/* Fast-forward (src/features/fastforward/fast_forward.cpp, docs/fast-forward.md): the
 * game's ticks faster than the console's, the sound at real time. --fast-forward <n> while
 * L1/LB or Tab is held, --battle-speed <n> in battles; both off by default (1; _set returns 0
 * for a speed other than 1 to 4). vi.c calls _frame once per presented frame and _draw
 * before each frame ends. */
int skies_fast_forward_set(unsigned int speed);
int skies_battle_speed_set(unsigned int speed);
/* The second screen's fast-forward button: latched on or off; it runs at --fast-forward's
 * speed, or 2 without it. */
void skies_fast_forward_touch(int on);
int skies_fast_forward_touch_on(void);
unsigned int skies_fast_forward_touch_speed(void);
/* The speed --fast-forward holds to (2 to 4), or 0 when it is off. */
unsigned int skies_fast_forward_hold_speed(void);
void skies_fast_forward_frame(void);
void skies_fast_forward_draw(void);
/* The spell skip (src/features/fastforward/spell_skip.cpp, docs/fast-forward.md):
 * --skip-spells lets Start skip a party member's spell by running its ticks fast behind a
 * black screen, so the battle is left as watching it would. Off by default. PADRead calls
 * _pad (which takes Start off the pad while a spell plays), skies_fast_forward_frame calls
 * _frame (1 while the skip has the game's speed), and vi.c calls _draw before each frame
 * ends. */
void skies_spell_skip_enable(int on);
void skies_spell_skip_pad(struct PADStatus *pad);
int skies_spell_skip_frame(void);
void skies_spell_skip_draw(void);
/* Without --fast, the AI's buffers per buffer of real time (audio.c; the spell skip). */
void skies_ai_host_speed(unsigned int speed);
/* The whole output's gain, 0 to 1 (audio_output.c; the spell skip). */
void skies_audio_output_gain(float gain);
/* Drops the output's unplayed queue (audio_output.c; the spell skip). */
void skies_audio_output_flush(void);
/* The game's speed: fields per field of real time, 1 the console's (vi.c). */
void skies_game_speed(unsigned int speed);
unsigned int skies_game_speed_now(void);
/* A turn of a loop that presents by itself while the game waits (photo mode, hold.cpp): sleeps out the refresh. */
void skies_vi_pace_held(unsigned long long begun);
/* --pace: how far the game's clock is behind real time, in ms (0 when ahead or unpaced). */
unsigned int skies_pace_lag_ms(void);
/* --fast: the AI ends its buffers on the virtual clock divided by speed (audio.c). */
void skies_ai_speed(unsigned int speed);
/* Display sync (docs/display-sync.md): the game's fields made a share of the display's
 * refresh when the two are within half a percent. vi.c turns it on unless --no-display-sync
 * (skies_display_sync_set); display_clock.c times the refreshes; the AI's buffers on the
 * host's clock last period_ns (audio.c) and the output plays at rate (audio_output.c). */
void skies_display_sync_set(int on);
int skies_display_clock_start(void);
int skies_display_clock(double *period_ns, unsigned long long *vsync_ns);
unsigned int skies_display_clock_restarts(void);
int skies_display_clock_deadline(double *deadline_ns, double *present_ns);
void skies_display_clock_stats(char *text, size_t size);
void skies_ai_host_period(unsigned int period_ns);
void skies_audio_output_rate(float rate);
void skies_audio_output_state(float *queued_ms, float *ratio);
/* --fps: fast-forward is on; every tick is shown as it is (frame_rate.c). */
void skies_frame_rate_fast_forward(int on);
/* --record-pad notes a change of speed; --replay-pad's recorded speed while it plays
 * (returns 0 once the host's controller has taken over, or with no replay) (pad.c). */
void skies_pad_record_fast_forward(unsigned int speed);
int skies_pad_replay_fast_forward(unsigned int *speed);

/* The Eternal title logo (src/features/logo/title_logo.cpp, docs/title-logo.md): on by
 * default; --legacy-title-logo keeps the Legends logo. The sprite draw asks _ready
 * before it lays out the logo sprite, shrinks it by _scale about its centre, moves it
 * right by _shift of its drawn width (so "Eternal" sits over "Press Start"), and calls
 * _bind after it binds the atlas. --title-logo-scale <f> sets the scale (_set_scale
 * returns 0 for one out of range). */
void skies_title_logo_legacy(void);
int skies_title_logo_ready(void);
float skies_title_logo_scale(void);
float skies_title_logo_shift(void);
int skies_title_logo_set_scale(const char *text);
void skies_title_logo_bind(void);
int skies_title_logo_enabled(void);
/* The boot intro's logo (src/features/logo/intro_logo.cpp): the Eternal logo's cards in place
 * of the Legends glyph models, and its art on the flat logo and flash quads. */
void skies_intro_logo_legacy(void);
/* Starts decoding the intro logo's art on a thread of its own, so the logo's first frame
 * doesn't wait for it (call once the options are read; nothing under --legacy-title-logo). */
void skies_intro_logo_prepare(void);
unsigned char *skies_png_rgba(const unsigned char *png, unsigned long size, unsigned *width, unsigned *height);
/* Initialises a GXTexObj (obj) with a mip chain of RGBA rows (src/features/logo/title_logo.cpp). */
unsigned char *skies_rgba_texture(void *obj, unsigned char *pixels, unsigned width, unsigned height);
/* The two halves of skies_rgba_texture: the mip chain (no shared state, any thread) and the
 * GXTexObj that reads it. */
unsigned char *skies_rgba_mips(unsigned char *pixels, unsigned width, unsigned height, unsigned *levels);
void skies_rgba_texture_init(void *obj, unsigned char *chain, unsigned width, unsigned height, unsigned levels);

/* 2D draw trace (--trace-2d, src/devtools/trace_2d.cpp, docs/widescreen.md): one line
 * per distinct orthographic draw (screen rectangle, texture pack name). Off by default. */
void skies_trace_2d_open(const char *path);
/* --trace-2d-callers <file> (src/devtools/trace_callers.c): each 2D primitive's stack,
 * screen rectangle and texture, for finding the function that draws an edge piece. */
void skies_trace_2d_callers_open(const char *path);
int skies_trace_2d_callers_on(void);
void skies_trace_2d_callers_begin(void);
void skies_trace_2d_callers_note(float x0, float y0, float x1, float y1, const char *texture);
/* --trace-2d-stretched <file> (same file): the same table, but only the textured 2D
 * primitives the widescreen stretch widens, for finding pictures it stretches. */
void skies_trace_2d_stretched_open(const char *path);
int skies_trace_2d_stretched_on(void);

/* Cel shading (--cel-shade, src/features/graphics/cel_shade.cpp, docs/cel-shading.md): ink
 * outlines over the 3D scene and light in bands. Off by default. mode is NULL for both,
 * "lines" or "bands" for one; returns 0 having logged why for another. Before aurora
 * starts. */
int skies_cel_shade_configure(const char *mode);
void skies_cel_shade_off(void);
void skies_cel_shade_before_copy(void);
int skies_cel_shade_perspective(void);
void skies_cel_shade_draw(void); /* a draw starts (GXBegin's and GXCallDisplayList's adapters) */
int skies_cel_shade_outlines(void); /* --cel-shade's outlines (or --valkyria's pencil) are on */
void skies_cel_shade_leave_model(int which, const void *model); /* a model the ink leaves alone */
void skies_cel_shade_model(const void *model); /* a lit model draws; null: done */

/* The renderer's options (src/features/graphics/render_options.cpp, docs/graphics-options.md):
 * --texture-filter, --anisotropy, --msaa, --resolution, --renderer and --show-fps, each off
 * by default. Each returns 0, having logged why, for a bad value; skies_render_options_apply puts
 * MSAA and the resolution to work, once aurora is up and the launcher has closed, and between two
 * frames after a change. */
int skies_texture_filtering_configure(const char *filter, const char *anisotropy);
int skies_msaa_configure(const char *samples);
int skies_resolution_configure(const char *scale);
void skies_show_fps_enable(int on);
void skies_render_options_apply(void);
void skies_fps_counter_draw(void); /* before aurora_end_frame, beside the shader notice */
/* The renderer (an AuroraBackend) for --renderer's name, written to a guard file that
 * skies_renderer_started removes once frames are shown; a guard left by the last start
 * gives BACKEND_AUTO and sets *fell_back. */
int skies_renderer_choose(const char *name, int *fell_back);
void skies_renderer_started(void);
const char *skies_renderer_name(int backend);

/* The GameCube's softening (--soften, src/features/graphics/soften.cpp,
 * docs/graphics-options.md): each line of the finished picture blended with the ones above
 * and below it, as the console's copy to the screen does. Off by default. */
void skies_soften_enable(int on);
void skies_soften_picture(void); /* a picture about to be shown, before its capture and overlays */

/* Painterly mode (--valkyria, src/features/graphics/painterly.cpp, docs/valkyria.md): the 3D
 * scene repainted as a coloured sketch on paper, after Valkyria Chronicles' look, at the
 * cel-shading pass's point. Off by default; a prototype. Configure (mode NULL or "sketch")
 * before aurora starts; returns 0, having logged why, for an unknown mode. */
int skies_painterly_configure(const char *mode);
void skies_painterly_off(void);
int skies_painterly_enabled(void);
/* The painterly pass's stages: the whole sketch, or, split round the world map's mist
 * strips, the scene's half (paint, hatching, pencil) and then the paper's (grain, border). */
enum { SKIES_PAINT_WHOLE = 0, SKIES_PAINT_SCENE = 1, SKIES_PAINT_FINISH = 2 };
void skies_painterly_scene(const float *projection, int stage); /* the perspective projection, 4x4 rows */

/* God rays (--god-rays, src/features/graphics/god_rays.cpp, docs/god-rays.md): light shafts
 * from a sun over the 3D scene, drawn at the cel-shading pass's point. Off by default; a
 * prototype. Configure (mode sun, storm or light; NULL for sun) before aurora starts;
 * returns 0, having logged why, for an unknown mode. */
int skies_god_rays_configure(const char *mode);
void skies_god_rays_off(void);
int skies_god_rays_enabled(void);
void skies_god_rays_scene(const float *projection);
void skies_god_rays_light_transformed(const void *matrix, const void *world, const void *view);
/* The way the seven lights of the world map's regions shine, summed (fld_lightch_task, once a tick):
 * on that route the sun takes its heading from it, not from light 0. */
void skies_world_sun(float x, float y, float z);

/* The scene's view and sun as the god rays follow them, for the real clouds. */
typedef struct SkiesSkyFrame {
    float view[12];      /* world to view, 3x4 rows (may carry a uniform scale) */
    int up_axis;         /* the world axis pointing up (0 x, 1 y, 2 z) ... */
    float up_sign;       /* ... and its sign */
    float sun_dir[3];    /* the virtual sun's direction, view space */
    float sun_colour[3]; /* light 0's colour, 0 to 1 */
    float sun_low;       /* how near the horizon the clock's sun is (1 on it, 0 high, at night and with no clock) */
    float disc_dir[3];   /* where the sun itself stands, view space: as sun_dir, but by the clock it sets,
                          * where sun_dir turns into the moon's */
    float disc;          /* and how much of it there is, 0 to 1 (0 at night) */
} SkiesSkyFrame;
int skies_sky_frame(SkiesSkyFrame *out);
/* The same sun at photo mode's hour (skies_day_night_photo_sun), for a world whose up is `up`: its
 * direction in the world, colour and sun_low, and disc_dir (in the world) with disc after it. Returns 0
 * when no hour is set. */
int skies_sky_photo_sun(const float up[3], float direction[3], float colour[3], float *low, float disc[4]);

/* Better rocks (--rocks, src/features/graphics/rocks.c, docs/rocks.md): solid, craggy stones in
 * the world map's rock fields. Words: detail, small, pebbles, strewn, round, chips, depth, rough.
 * 0: unknown word.
 * The game's side is src/game/include/rock_hooks.h. */
int skies_rocks_configure(const char *words);
void skies_rocks_off(void);
/* The stones the GPU draws from meshes of its own (src/features/graphics/fine_rocks.cpp). */
typedef struct SkiesFineRock {
    float rows[12]; /* the shape's space to the model's, 3x4 rows */
    float size;     /* its radius in the world, for the grain and the detail */
    float number;   /* 0 to 1, its own */
    float light;    /* how light its colour is, 1 as painted; under 2 */
    int what;       /* SKIES_ROCK_BROWN, _GREY or _ICE; a group is all ice or none */
    int shape;      /* which mesh, and SKIES_ROCK_NEAR */
} SkiesFineRock;
enum { SKIES_ROCK_BROWN, SKIES_ROCK_GREY, SKIES_ROCK_ICE };
enum { SKIES_ICE_SPIKE, SKIES_ICE_PEAK, SKIES_ICE_WIDE_TOP, SKIES_ICE_BROAD, SKIES_ICE_LUMP, SKIES_ICE_SHAPES }; /* an iceberg's `shape` */
enum { SKIES_ROCK_NEAR = 0x100 }; /* one of a sheet's that is there only round the ship */
/* Some of a sheet's stones that stand together, one after another in its list. */
typedef struct SkiesFineCell {
    float middle[3], reach; /* as the sheet's */
    float largest;
    int first, count;
} SkiesFineCell;
/* Where a sheet's stones stand, so that those out of sight cost nothing one by one. Each is as large every way as its size. */
typedef struct SkiesFineSheet {
    float middle[3], reach; /* in the model's space: every stone lies whole within `reach` of the middle */
    float largest;          /* the largest one's size */
    int always;             /* the first SKIES_ROCK_NEAR one's number: they come last */
    const SkiesFineCell *cells; /* all of its stones, none in two; those of the SKIES_ROCK_NEAR ones last */
    int cell_count;
} SkiesFineSheet;
/* Puts a sheet's stones in the order of its cells, and makes these. They stay for good, as the stones do. */
void skies_fine_rocks_cells(SkiesFineRock *rocks, int count, SkiesFineSheet *sheet);
int skies_fine_rocks_enabled(void);
int skies_fine_rocks_ready(void); /* its shaders and meshes are made */
/* `sheet` is NULL for a stone alone. 0: not taken. */
int skies_fine_rocks_drawn(void); /* stones drawn since it was last asked */
extern int skies_fine_rocks_late; /* not 0 while what is drawn comes after the clouds' pass */
int skies_fine_rocks_draw(const void *key, const SkiesFineRock *rocks, int count, const SkiesFineSheet *sheet, const float *matrix);
void skies_fine_rocks_frame_end(void);
void skies_fine_rocks_ship(const float *place); /* the ship's, each tick: it parts a sheet's stones */
void skies_fine_rocks_wake(float wide, float seconds);
void skies_fine_rocks_forget(void);
int skies_scene_view_now(float projection[16], float fog[6]); /* scene.c */

/* Real clouds (--real-clouds, src/features/graphics/real_clouds.cpp, docs/real-clouds.md):
 * raymarched volumetric clouds over the sky and the world map's cloud sea, drawn first at
 * the post pass. Off by default; a prototype. Configure before aurora starts; returns 0,
 * having logged why, for an unknown mode. */
int skies_real_clouds_configure(const char *mode);
void skies_real_clouds_off(void);
int skies_real_clouds_enabled(void);
int skies_real_clouds_ease(int way); /* 1: a coarser march, please; -1: a finer one again (frame_rate.c) */
/* A display list starts (1) or ends (0) being recorded. */
void skies_real_clouds_recording(int on);
int skies_real_clouds_wanted(void);     /* asked for: drawn once its shaders are built */
void skies_real_clouds_frame_begin(void);
void skies_real_clouds_scene(const float *projection);
void skies_real_clouds_projection(const float *projection, int perspective);
void skies_real_clouds_begin(unsigned vertices, int format); /* format -1: a display list */
void skies_real_clouds_sky_model(int drawing, const float *centre, float radius);
int skies_real_clouds_hides(int see_through); /* a painted cloud or see-through backdrop the weather leaves out */
int skies_real_clouds_backdrop(void); /* inside a backdrop model's draw */
/* What is drawn until the next call, `away` from the camera, is a share `shown` of itself (1: all, the ordinary state) and the rest
 * what lies behind it. 0, and nothing done, when the clouds don't fill the fog: then it is for the draw's own blending. */
int skies_real_clouds_veil(float shown, float away);
void skies_scene_dissolve(float share); /* the draws from here on leave out this share of their pixels */
void skies_real_clouds_frame_end(void);
void skies_real_clouds_blend_mode(int mode); /* GXSetBlendMode's adapter (src/sdk/gx_objects.c) */

/* Weather (--weather, src/features/worldmap/weather.cpp, docs/weather.md): storms with lightning in
 * the real clouds, which it turns on, and rain. Looks only. Off by default; a prototype. Configure
 * (mode NULL or drift, storm, rain, snow) before aurora starts; returns 0, having logged why, for an
 * unknown mode. */
int skies_weather_configure(const char *mode);
int skies_weather_storms_set(const char *name); /* --storms often, sometimes or rarely; 0, having logged why, for another */
void skies_weather_off(void);
int skies_weather_enabled(void);
int skies_weather_here(void); /* whether it is on and has a part in what is drawn now: none in a battle */
void skies_weather_scene(void);
int skies_weather_valua(void); /* whether its lasting storm stands over Valua */
float skies_weather_storm(void); /* how deep in a storm the camera is, 0 to 1 */
unsigned skies_weather_glow(void); /* how much of a scene's own warm glow is left, in 256ths */

/* The shaders of cel shading, bloom, god rays, real clouds and weather, built on a thread of their own before the look first
 * draws (src/features/graphics/look_pipelines.cpp). */
void skies_look_pipelines_prepare(void);
void skies_look_pipelines_stop(void);

/* Waits until the save state being written is in its file (src/features/savestate/save_state_slots.cpp). */
void skies_state_slots_finish(void);

/* Bloom (--bloom, src/features/graphics/bloom.cpp, docs/bloom.md): a glow round the 3D scene's
 * bright parts, drawn at the cel-shading pass's point. Off by default. Configure (mode
 * subtle or dreamy; null for subtle) before aurora starts; returns 0, having logged why,
 * for an unknown mode. */
int skies_bloom_configure(const char *mode);
void skies_bloom_off(void);
int skies_bloom_enabled(void);
void skies_bloom_scene(float m22, float m23);
void skies_bloom_note_blend(int mode, int source, int destination, int perspective);

/* The PlayStation look (--psx, src/features/graphics/psx.cpp, docs/psx.md): snapped
 * vertices, affine textures and nearest sampling (aurora::gfx::set_psx_mode), then the 3D
 * scene at 240 lines in dithered 15-bit colour, drawn last at the cel-shading pass's
 * point. Off by default. mode NULL for both halves, "steady" for the look without the
 * wobble, "geometry" or "screen" for one half; returns 0, having logged why, for another. Before aurora starts. */
int skies_psx_configure(const char *mode);
void skies_psx_off(void);
int skies_psx_enabled(void);
void skies_psx_scene(void);
void skies_psx_frame(void); /* GXCopyDisp's adapter: a frame ends */

/* Ship traffic on the world map (--ship-traffic, src/features/worldmap/ship_traffic.c,
 * the development notes): ships that sail lanes between ports. Off by default. amount is
 * light, normal (NULL) or busy; returns 0, having logged why, for another. The frame call runs at
 * the VI frame boundary and does nothing while the feature is off. */
int skies_ship_traffic_configure(const char *amount);
void skies_ship_traffic_off(void);
void skies_ship_traffic_frame(void);

/* The land past the world map's loaded cells, with --weather (src/features/worldmap/far_land.c): once a frame. */
void skies_far_land_frame(void);
int skies_far_land_running(void);
void skies_far_land_twisters(float at[10][2], int there[10]);

/* Day and night on the world map (--day-night, src/features/worldmap/day_night.c,
 * the development notes): the sky, fog, clouds and light follow a clock run from
 * play time. Off by default. minutes is the day's length (NULL for 24); SKIES_DAY_NIGHT
 * holds the tunables. Returns 0, having logged why, for a bad value. The frame call runs
 * at the VI frame boundary and does nothing while the feature is off. */
int skies_day_night_configure(const char *minutes);
void skies_day_night_off(void);
int skies_day_night_enabled(void);
void skies_day_night_frame(void);
/* How bright the night's stars are this frame (0 off the world map, by day, or with the
 * feature off); src/features/worldmap/stars.cpp draws them in the post pass. */
float skies_day_night_stars(void);
/* How much of the day's sun is up (1 by day, off the world map and with the feature off; 0
 * at night), which --real-clouds and --god-rays dim their sun by. */
float skies_day_night_daylight(void);
/* The clock's sun: how high it stands on its arc (0 on the horizon and at night, 1 at noon).
 * Returns 0 where there is no such sun (off the world map, the feature or its sun's path off). */
int skies_day_night_sun(float *height);
int skies_stars_draw(const float *projection);
void skies_stars_before_clouds(void); /* a cloud layer is next: photo mode keeps the depth of the solid scene */
void skies_stars_frame_end(void);
/* Whether the post pass looks for the stars' place in this frame: with the feature on, and in
 * photo mode's tick on the world map, whose hour may be turned to night. */
int skies_day_night_starry(void);
/* Photo mode's time of day on the world map (docs/photo-mode.md), with the feature on or off.
 * _open, as photo mode holds its tick: 1 when that tick has a sky to change. _set: the held tick's
 * replays drawn as at that hour of the 24 (sunrise 6, sunset 21), or as the tick was for one below
 * 0. _close puts everything back. _photo gives a replay the stars' level and the fog colour
 * (0x00RRGGBB) of that hour, or returns 0 when none is set; _photo_daylight how much of the
 * day's sun is up at it (below 0 when none is set). */
int skies_day_night_photo_open(void);
void skies_day_night_photo_set(float hour);
void skies_day_night_photo_close(void);
int skies_day_night_photo(float *stars, unsigned int *fog);
float skies_day_night_photo_daylight(void);
/* The sun at photo mode's hour: the way to the scene's light in the world (a unit vector), its
 * colour (0 to 1) and its height as skies_day_night_sun gives it. Returns 0 when none is set. */
int skies_day_night_photo_sun(float toward[3], float colour[3], float *height);
/* The hour the held tick was drawn at: the clock's with the feature on, else noon. */
float skies_day_night_photo_hour(void);

/* Widescreen (--widescreen, src/features/graphics/widescreen.c, docs/widescreen.md): the 3D
 * view widens to the window's aspect, 2D keeps its 4:3 shape in the middle, and 2D that
 * spans the screen stretches across it. Off by default;
 * the frame call runs at the VI frame boundary; the rest are the GX adapters' hooks. */
int skies_widescreen_configure(void);
void skies_widescreen_off(void); /* between two frames */
int skies_widescreen_enabled(void);
float skies_widescreen_factor(void);
void skies_widescreen_frame(void);
const void *skies_widescreen_projection(const void *mtx, int type);
void skies_widescreen_position(const void *mtx, unsigned id);
void skies_widescreen_current(unsigned id);
void skies_widescreen_record(int begin);
void skies_widescreen_trace(int count, const float *x, const float *y, const float *z, const unsigned char *ids,
                            const void *texture);
int skies_widescreen_2d(void);
/* The most vertices skies_widescreen_stretch takes at once (a strip or fan is taken whole). */
#define SKIES_WIDESCREEN_VERTICES 1024
int skies_widescreen_stretch(int count, float *x, float *y, float *z, const unsigned char *ids);
int skies_widescreen_stretched(void);
void skies_widescreen_clip(int mode);
int skies_widescreen_hud_aspect(const char *text);
void skies_widescreen_scissor_set(void);
void skies_widescreen_backdrop(int mode);
/* Cutscene shots (--cutscene-bars, docs/widescreen.md): listed shots whose set ends near
 * the old 4:3 edge are zoomed in until it is out of the wide frame; "all" shows every shot
 * at 4:3 with black side bars instead (widescreen_bars.cpp paints them). */
int skies_widescreen_cutscene_bars(const char *text);
/* --no-letterbox: the black bars some cutscenes draw over the picture's top and bottom are
 * left out (skies_widescreen_letterbox_bar, from fullscreen_quad_effect_task). */
void skies_widescreen_hide_letterbox(int hide);
void skies_widescreen_script(const char *path);
void skies_widescreen_script_command(unsigned int opcode, const void *start, const void *end);
int skies_widescreen_bars_wanted(void);
void skies_widescreen_bars(void);
/* HUD edge pinning (src/features/graphics/widescreen.c, skies_widescreen_pin). */
#include "../game/include/widescreen_pin.h" /* the pin sides, skies_widescreen_pin(_span) */
void skies_widescreen_text_queued(const void *record);
void skies_widescreen_text_draw(const void *record);
/* Wide art (docs/widescreen.md): a 2D quad whose texture a --textures pack replaces with
 * a wider image of the same name grows to show it, at the same scale, with or without
 * --widescreen. texture is the GXTexObj bound to GX_TEXMAP0 (skies_gx_texture). */
void skies_widescreen_art_scan(void);
int skies_widescreen_art_loaded(void);
int skies_widescreen_art(const void *texture, int count, const float *x, const float *u, int *low_side,
                         float *kept, float *grown_x, float *grown_u);
/* Full-screen pictures (docs/widescreen.md): while a drawer of full-screen effect quads
 * draws (skies_widescreen_picture), a quad textured with a picture keeps its 4:3 shape
 * and its edge texels run out to the wide frame's sides. */
int skies_widescreen_picture(int on); /* returns the mode before */
int skies_widescreen_picture_mode(void);
int skies_widescreen_picture_on(void);
int skies_widescreen_picture_sides(const void *texture, int count, const float *x, const float *u, int *low_side,
                                   float *main_x, float *kept, float *grown_x, float *grown_u);

/* Bump mapping (--bump-map, src/features/graphics/bump_map.cpp, docs/bump-mapping.md): relief
 * from texture detail on the 3D scene's opaque surfaces, lit per pixel. Off by default.
 * mode is NULL for the default, or a comma-separated list of subtle, strong and shiny;
 * returns 0 having logged why for another word. */
int skies_bump_map_configure(const char *mode);
void skies_bump_map_off(void);

/* High frame rate (--fps and --fps-lead, src/features/graphics/frame_rate.c,
 * docs/fps.md): each game tick is shown as several pictures, the GX
 * stream replayed with matrices blended between ticks (--fps) or carried on ahead of the
 * tick (--fps-lead, ahead set). Off by default. Configure after --cel-shade and --bloom,
 * or between two ticks; returns 0, having logged why, for a value that is not a rate. The
 * rest is called by src/host/vi.c, src/sdk/gx_sync.cpp and the GXCopyDisp adapter.
 * skies_frame_rate_lead is how far ahead of the tick --fps-lead shows it, in ticks (0 to 1;
 * -1 under --fps, whose pictures lead up to the tick). */
int skies_frame_rate_configure(const char *value, int fast, int ahead);
void skies_frame_rate_off(void);
/* --quick-controls (with --fps or --fps-lead): asked for, before configure; whether it is on, -1 when
 * it was not asked for; and turned on or off while playing (the cheats menu's Tools page). */
void skies_quick_controls_enable(int on);
int skies_quick_controls_get(void);
void skies_quick_controls_set(int on);
int skies_frame_rate_pictures(void);
void skies_frame_rate_fit_display(void);
/* Shrinks a window larger than its display's usable area to fit (src/host/vi.c). */
void skies_window_fit_display(void);
/* Gives a window that isn't full screen the shape --widescreen opens it with (wide), or the
 * console's 4:3. One already on that side of the two is left as the player made it. */
void skies_window_shape(int wide);
float skies_frame_rate_lead(void);
int skies_frame_rate_fixed(void);
void skies_frame_rate_note_free(const void *block, unsigned int size);
/* Memory that changed other than by a data cache call (a free, a disc or ARAM read, a texture
 * copy's signature): texture identities over it are made again (src/sdk/gx_objects.c). */
void skies_gx_memory_written(const void *data, size_t size);
/* Game memory handed to aurora, which its FIFO processor reads later; a drain; whether a
 * range was handed since the last drain; and heap_free's wait (src/sdk/gx_objects.c,
 * src/sdk/gx_sync.cpp). */
void skies_gx_hand(const void *data, size_t size);
int skies_gx_recording(void); /* whether the game is recording a display list (src/sdk/gx_draw.c) */

/* The write barrier (src/host/write_barrier.c): page protection over the memory aurora was
 * handed and has not read yet. */
int skies_barrier_probe_open(const char *path);
int skies_barrier_active(void);
void skies_barrier_set_wait_hook(void (*hook)(void));
void skies_barrier_note(const void *data, size_t size);
void skies_barrier_before_write(const void *data, size_t size);
void skies_barrier_probe_end_begin(void);
void skies_barrier_probe_end_done(unsigned int frame);
int skies_barrier_enable(void (*wait)(void), int (*read)(void), int (*reader)(void));
int skies_barrier_can_defer(void);
void skies_barrier_frame_end(int deferred);
void skies_barrier_lift(void);
void skies_barrier_write_done(const void *data);
void skies_barrier_stats(unsigned long long *frames, unsigned long long *waits, unsigned int *elsewhere);
void skies_gx_drained(void);
/* How many drains there have been; and a drain before memory aurora may still read is used again
 * (src/engine/text/text.c). */
unsigned int skies_gx_drains(void);
void skies_gx_drain_for_reuse(void);
int skies_gx_handed(const void *data, size_t size);
/* Whether a range was handed to aurora since skies_gx_hand_mark gave the mark, or could still be
 * read then (--fps's copies of freed blocks, src/features/graphics/frame_rate.c). */
unsigned int skies_gx_hand_mark(void);
int skies_gx_handed_from(const void *data, size_t size, unsigned int mark);
/* While gx_draw.c holds commands back from aurora (late array copies): whether a range was
 * handed since the hold began; the hold's start; a wait for the commands before it; and the
 * hold itself (src/sdk/gx_objects.c, src/sdk/gx_draw.c). */
int skies_gx_handed_since_hold(const void *data, size_t size);
void skies_gx_hold_began(void);
void skies_gx_published_drained(void);
int skies_gx_holding(void);
void skies_gx_hold_frame(void);
void skies_gx_free_drain(int active);
void skies_gx_drain_before_free(const void *block, size_t size);
/* heap_free is about to free a block: array copies taken from it are settled first
 * (src/sdk/gx_draw.c). */
void skies_gx_arrays_freeing(const void *block, size_t size);
/* SKIES_SHADOW=rewrites: handed ranges the game rewrites before the next drain are logged
 * (src/sdk/gx_objects.c). */
void skies_gx_check_rewrites(void);
void skies_gx_rewrites_freeing(const void *block, size_t size);
/* Aurora decodes what is drawn between (1) and (0) as it is written, instead of after it (src/sdk/gx_draw.c). */
int skies_gx_read_along(int on);
void skies_gx_read_along_but(const void *data, size_t size);
int skies_gx_reading_along(void);
unsigned int skies_gx_primitives(void);
int skies_frame_rate_replayable(void);
void skies_frame_rate_note_copy_disp(void);
int skies_frame_rate_copied(void);
/* Around draws whose parts jump from tick to tick, never slide: the pictures between show them as the tick has them. */
void skies_frame_rate_still(int on);
void skies_frame_rate_tick_begin(void);
/* Without pictures between ticks: as a tick's frame opens, has slow real clouds marched coarser. */
void skies_frame_rate_plain_tick(unsigned long long now);
int skies_frame_rate_tick_close(void);
void skies_frame_rate_hidden_frame(unsigned long long ns);
void skies_frame_rate_picture(int shown, unsigned long long ns);
void skies_frame_rate_presented(unsigned int frame, int picture);
/* Whether in-between pictures are blended by the display slot they fill (SKIES_FPS=slots; on by
 * default where Android took the rate request); and an in-between picture's lateness past its
 * slot, with the slots skipped before it, for the governor (src/host/vi.c). */
int skies_frame_rate_slots(void);
void skies_frame_rate_picture_slot(unsigned long long late_ns, int skipped);
void skies_frame_rate_tick_end(int replayed);
/* A tick's pictures are done, and their work took this long: on Android a heavy scene's busiest
 * threads go to the fast cores (src/host/fast_cores.c). Nothing elsewhere. */
void skies_fast_cores_tick(unsigned long long work_ns);
/* Photo mode's tick (src/features/photo/photo_mode.cpp): kept for replays with or without the
 * option; the tick's last view marked, with its far plane; the tick's tasks, one by one;
 * whether views, tasks and frees are being noted. */
void skies_frame_rate_photo_tick(int on);
int skies_frame_rate_last_view(float *view, float *far);
const char *skies_frame_rate_callback_name(void *callback);
/* Slow time (src/features/live_battle/slow_time.c): a kept tick shown again, further on, in the
 * frames of the ticks after it. */
void skies_frame_rate_rest(void);
void skies_frame_rate_rest_begin(void);
int skies_frame_rate_rest_draw(float at);
int skies_frame_rate_tick_task(int index, void **task, void **callback);
int skies_frame_rate_marking(void);
/* What the game turned toward its camera in photo mode's tick (src/features/graphics/facing.c;
 * the game's hooks are in facing_hooks.h): the tick opens (1) and closes (0), and each position
 * matrix as it is loaded. */
extern int skies_facing_on;
extern int skies_facing_log;
void skies_facing_tick(int open);
void skies_facing_matrix(const float *matrix);
/* Views and tasks (docs/fps.md, step 2): the game's camera, marked where it
 * is loaded (render_camera_look_through), and the task whose draws follow, marked around each task callback
 * (task_run_scheduler_pass, task_run_deferred_queue) and each display list a task recorded and something else calls
 * (the GX adapters). skies_frame_rate_task returns the task it replaces, to put back. */
void skies_frame_rate_view(const float *view);
void *skies_frame_rate_task(void *task);
/* The 2.0 scene path (src/features/graphics/scene.c, the development notes, decision 0054):
 * on unless SKIES_SCENE=0. A frame opens and ends (src/host/vi.c); every graphics call
 * the game makes (skies_gx_end, src/sdk/gx_draw.c); the task whose callback runs
 * (skies_frame_rate_task); the view the game looked through (render_camera_look_through). */
void skies_scene_frame_begin(unsigned int frame);
void skies_scene_frame_end(void);
void skies_scene_gx(void);
void skies_scene_other_draw(void *site); /* a primitive or a display list drawn (gx_draw.c) */
void skies_scene_task(void *task);
void skies_scene_view_mark(const float *view);
extern int skies_scene_live;
/* An item is being drawn posed half way between two ticks (src/game/include/scene_hooks.h): only its vertices count. */
extern int skies_scene_posing;
void skies_gx_pose_end(void); /* src/sdk/gx_draw.c */
/* What the GPU holds of the fog, the depth mode and the blend, as their adapters last sent
 * it (real_clouds.cpp, gx_objects.c): an item carries it, and the scene sends it again when
 * the GPU holds something else by the time the item is drawn. */
void skies_scene_note_fog(int type, float start, float end, float near_plane, float far_plane, const void *colour);
void skies_scene_note_zmode(int compare, int func, int update);
void skies_scene_note_blend(int mode, int source, int destination, int op);
void skies_scene_note_dissolve(float share);
void skies_scene_note_projection(const float *matrix, int type); /* GXSetProjection's adapter (cel_shade.cpp) */
/* The passes over the finished 3D scene (clouds, shafts, ink and the rest) run where the game
 * first loads the 2D projection. That adapter asks whether to hold them: 1 while items of the
 * scene wait (they run at that place among the items), or while the scene sends a projection of
 * its own. skies_cel_shade_passes runs them. */
int skies_scene_hold_passes(void);
int skies_scene_draws_now(void);
void skies_cel_shade_passes(void);
/* What texture map 0 holds, its palette included (src/sdk/gx_objects.c): bytes to keep and
 * give back. */
#define SKIES_GX_BOUND_TEXTURE_BYTES 160
const void *skies_gx_bound_texture(void);
void skies_gx_bind_texture(const void *value);
void skies_frame_rate_list_begin(const void *list);
void *skies_frame_rate_list_call(const void *list);
/* The scene path's items (skies_scene_*): the one whose draws follow, with the task and the
 * view it was recorded under and its matrix; the end of them; and which item of the tick before each of a
 * tick's items is. */
void skies_frame_rate_item(unsigned int item, void *task, const float *view, const float *matrix);
void skies_frame_rate_item_done(void);
int skies_frame_rate_pose(int on);
void skies_frame_rate_pose_with(unsigned int item);
void skies_frame_rate_pose_list(int on);
void skies_frame_rate_item_pairs(unsigned int tick, const unsigned int *previous, unsigned int count);
void skies_frame_rate_not_yet(void *task); /* a new thing the pictures before its tick leave out */
void skies_frame_rate_list_end(void *outer);
/* Names for what a task's translucent lists draw (src/features/graphics/draw_names.h): a task's life begins,
 * the child an effect runs itself, the piece about to be filed (0 none), and a list filed for the object drawn
 * (NULL: none). Nothing is done without the option. */
void skies_frame_rate_born(const void *task);
void *skies_frame_rate_child(void *child);
void skies_frame_rate_part(unsigned int part);
const void *skies_frame_rate_current_child(void);
unsigned int skies_frame_rate_current_part(void);
void skies_frame_rate_piece(unsigned int piece);
void skies_frame_rate_list_filed(const void *object);
/* The step clock: which picture of the tick src/host/vi.c is making (step from 0, of steps)
 * and where it shows the game (motion: 0 the tick before, 1 the tick, above 1 ahead of it).
 * Movement that runs between ticks reads it (none yet). skies_frame_rate_before_picture sets
 * it before each picture and supplies the picture's camera (SKIES_FPS=viewtest). */
typedef struct SkiesStepClock {
    int step;
    int steps;
    float motion;
} SkiesStepClock;
const SkiesStepClock *skies_frame_rate_step_clock(void);
/* For a picture drawn outside --fps's own loop (stretched time, photo mode): its motion alone. */
void skies_frame_rate_picture_at(float motion);
/* The live step (SKIES_FPS=live=1 with --fps-lead, src/features/graphics/live_step.c): the
 * ship and its camera shown where the next tick would put them with the stick as it is now. */
/* What is drawn from here on counts for the replay as the draws of a body named by an address
 * of the port's own, and with NULL as the running task's again (frame_rate.c). */
void skies_frame_rate_body(const void *body);
extern int skies_live_step;
int skies_live_tunable(const char *name, float value);
void skies_live_tick_close(void);
void skies_live_picture(float past);
void *skies_frame_rate_current_task(void); /* the task whose callback is running, NULL none */
void skies_frame_rate_before_picture(int step, int steps, float motion);

/* Texture packs (--textures, src/features/graphics/texture_pack.cpp, docs/texture-packs.md):
 * indexes a folder of Dolphin-named replacement images, in place of the one before (dir NULL:
 * none). Returns 0 having logged why when dir is not a folder. After aurora starts. */
int skies_texture_pack_load(const char *dir);
/* --dreamcast-textures <dir> (docs/restorations.md): the folder the import made, loaded over
 * and under the texture pack: its originals/ win over a pack's copies of the pictures Legends
 * changed, its full-size/, faces/ and clouds/ give way to them. `use` is NULL for all four,
 * or a comma list of those to load. Returns 0 when the folder has none of them, or `use`
 * names another. */
int skies_dreamcast_textures_load(const char *dir, const char *use);
/* --import-dreamcast-music <dir> (src/launcher/src/host/dreamcast.rs): makes that folder
 * from the Dreamcast discs the command line names, as the launcher's import does. Returns 1
 * when done. */
int skies_import_dreamcast_music(const char *dir, int argc, char **argv);
/* --import-dreamcast-textures <dir> (src/launcher/src/host/dreamcast.rs): makes that folder
 * from the discs the command line names. Returns 1 when done. */
int skies_import_dreamcast_textures(const char *dir, int argc, char **argv);
/* 1 (the default): the pack's PNGs get mip chains as they load; --no-texture-mips sets 0
 * before skies_texture_pack_load. */
extern int skies_texture_mips_enabled;
/* The key a pack names a texture by (aurora's: XXH64 of the GX data's base level, its size
 * and format; 0 for a paletted or empty texture), and the size of the pack's PNG of that
 * name (0 when the pack has none). */
int skies_texture_key(const void *texture, unsigned long long *hash, unsigned *width, unsigned *height,
                      unsigned *format);
int skies_texture_pack_image(const char *stem, unsigned *width, unsigned *height);
/* Whether a texture's replacement has its image loaded, so a bind now draws it (aurora
 * loads replacements on worker threads from the first bind; until one is published the
 * original is drawn), and a load started ahead of the first bind. */
int skies_texture_replacement_loaded(const void *texture);
int skies_texture_pack_prefetch(const char *stem);

/* The save file's image (src/formats/save_data.c, decision 0016): a 0x6000-byte card
 * file holds the 0x3200-byte image at +0x1440, which retail keeps big-endian. The CARD
 * adapters (src/sdk/card.c) convert a copy before a write and the buffer after a
 * read. Returns 0 when the buffer is not a save file (or, from retail, when its checksum
 * does not hold, which leaves it as read). */
int skies_save_file_to_retail(unsigned char *file, unsigned int length);
int skies_save_file_from_retail(unsigned char *file, unsigned int length);

/* Frame capture (capture.cpp): --capture <frame,...> and --capture-dir <dir>. */
int skies_capture_configure(const char *frames, const char *directory);
void skies_capture_frame(unsigned int frame);
void skies_capture_picture(unsigned int frame, int picture);
void skies_capture_finish(void);
void skies_capture_request(unsigned int frame);

#endif
