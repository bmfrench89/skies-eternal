/*
 * Stretched time (SKIES_STRETCH; docs/fps.md, "Stretched time"): shows that the game's steps and the picture run
 * apart. For a few seconds the game steps ever more slowly, stands still, and comes back to its
 * own speed, while pictures are drawn at a steady rate all along, each placed between the two
 * steps it lies between, under a camera that goes on moving round the scene. For the 2.0 video
 * (tools/video) and for trying slow motion; off unless asked for, and needs --fps.
 *
 * No step is divided or left out. A tick of the game is run as it always is; what changes is
 * how long its picture takes to come, and how many pictures lie on the way. The game waits
 * inside VIWaitForRetrace meanwhile (src/host/vi.c), as it does in photo mode, so while a tick
 * is held none of the game's code runs, and every picture is the kept tick drawn again.
 *
 * SKIES_STRETCH="at=<frame>,name=value,...":
 *   at       the presented frame from which it runs
 *   lead     seconds at full speed first (0.8)
 *   slowest  how many times longer than the game's the longest steps are (12), before it stands still
 *   ease     how much longer each step is than the one before it, going down, and shorter coming back (1.45)
 *   hold     seconds it stands still (2.2)
 *   tail     seconds at full speed after (0.9)
 *   turn     degrees the camera goes round the scene (60), from the lead's end to the tail's start
 *   rise     degrees it tilts over it, at the end (0)
 *   closer   units it comes closer, at the end (0)
 *   ahead, right, above  the point it goes round, in units from the game's eye (60, 0, 0)
 *   centre   how much of the way to the picture's middle that point comes, at the end (0)
 *   rate     pictures a second (120)
 *   hud      1 keeps the HUD (0)
 *   film     a folder: every picture is saved there as stretch_NNNNN.png, however long that takes,
 *            and time is counted in pictures. Without it the pictures come in real time.
 *   log      a file: a line for each picture: its number, its time, the game's step, how many
 *            steps and pictures there have been, and how many of each came in the last second.
 *   quit     1 ends the program after it (0)
 */

#include <SDL3/SDL.h>
#include <aurora/aurora.h>
#include <aurora/gfx.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

extern "C" {
#include "platform.h"
extern int skies_photo_show_everything;
void battle_status_window_task(void *);     /* src/game/battle/status_window.c: names and health over the fighters */
void window_effect_pulsing_icon_task(void *); /* src/engine/draw2d/status_window.c: MISS, as it pulses */
}

#define MODULE "skies::stretch"

namespace {

constexpr double StepSeconds = 2.0 * 1001.0 / 60000.0; /* a step of the game: two fields */
constexpr double StopSeconds = 0.8;                    /* easing into the held step and out of it */
constexpr float CutCosine = 0.94f;                     /* 20 degrees */
constexpr float CutFraction = 0.4f;                    /* of the way to the point it goes round */

struct Settings {
    unsigned int at = 0;
    double lead = 0.8, slowest = 12.0, ease = 1.45, hold = 2.2, tail = 0.9, rate = 120.0;
    float turn = 60.0f, rise = 0.0f, closer = 0.0f, ahead = 60.0f, right = 0.0f, above = 0.0f, centre = 0.0f;
    bool hud = false, quit = false;
    std::string film, log;
} set;

enum class Part { Lead, Slowing, Held, Leaving, Quickening, Tail };

bool read_settings;
bool armed;  /* the tick before the first: kept as the first is, so they pair in the world */
bool active;
Part part;
double stretch;            /* this step's length, in the game's */
double tail_left;
double now;                /* the time the next step starts, in seconds since the first */
double duration;           /* the camera's whole move, from the lead's end */
Uint64 started;            /* the host's clock at 0 */
unsigned long long next_picture; /* its number; it is due at next_picture / rate */
unsigned int steps, dropped, failed;
std::vector<double> step_times, picture_times; /* when the last second's came */
unsigned long long pictures;
FILE *log_file;
bool have_views;
float views[2][12];        /* the game's camera at the step before and at this one */
float pivot[3];
bool cut;                  /* the game's camera cut between them: no picture lies between */

float dot(const float *a, const float *b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }

void eye_of(const float *view, float *eye) {
    for (int i = 0; i < 3; i++) {
        eye[i] = -(view[i] * view[3] + view[4 + i] * view[7] + view[8 + i] * view[11]);
    }
}

/* Whether the game's camera cut between the two: it turned far, or went far, in one step. */
bool cut_between(const float *before, const float *after) {
    float from[3], to[3];
    eye_of(before, from);
    eye_of(after, to);
    const float d[3] = {to[0] - from[0], to[1] - from[1], to[2] - from[2]};
    return dot(before + 8, after + 8) < CutCosine || std::sqrt(dot(d, d)) > std::max(set.ahead * CutFraction, 1.0f);
}

/* Reads SKIES_STRETCH once. */
void read(void) {
    read_settings = true;
    const char *text = getenv("SKIES_STRETCH");
    if (text == nullptr || *text == '\0') {
        return;
    }
    std::string rest = text;
    while (!rest.empty()) {
        const size_t comma = rest.find(',');
        const std::string item = rest.substr(0, comma);
        rest = comma == std::string::npos ? "" : rest.substr(comma + 1);
        const size_t equals = item.find('=');
        const std::string name = item.substr(0, equals);
        const std::string value = equals == std::string::npos ? "" : item.substr(equals + 1);
        const double number = atof(value.c_str());
        if (name == "at") set.at = unsigned(number);
        else if (name == "lead") set.lead = number;
        else if (name == "slowest") set.slowest = std::max(number, 1.0);
        else if (name == "ease") set.ease = std::max(number, 1.01);
        else if (name == "hold") set.hold = number;
        else if (name == "tail") set.tail = number;
        else if (name == "rate") set.rate = std::max(number, 1.0);
        else if (name == "turn") set.turn = float(number);
        else if (name == "rise") set.rise = float(number);
        else if (name == "closer") set.closer = float(number);
        else if (name == "ahead") set.ahead = float(number);
        else if (name == "right") set.right = float(number);
        else if (name == "above") set.above = float(number);
        else if (name == "centre") set.centre = float(number);
        else if (name == "hud") set.hud = number != 0.0;
        else if (name == "quit") set.quit = number != 0.0;
        else if (name == "film") set.film = value;
        else if (name == "log") set.log = value;
        else skies_log(SKIES_LOG_ERROR, MODULE, "SKIES_STRETCH: no setting \"%s\"", item.c_str());
    }
    if (set.at < 2) {
        skies_log(SKIES_LOG_ERROR, MODULE, "SKIES_STRETCH needs at=<frame>");
        set.at = 0;
    }
}

/* How long the camera moves: every stretched step, the stops and the hold. */
double move_seconds(void) {
    double total = set.hold + 2.0 * StopSeconds;
    for (double s = set.ease; s < set.slowest; s *= set.ease) {
        total += 2.0 * s * StepSeconds;
    }
    return total;
}

/* The camera at time `t`, `at` of the way from the step before to this one: the game's own, gone
 * round the pivot. Returns how far its eye is from the game's. */
float camera_at(double t, float at, float *out) {
    float view[12];
    for (int i = 0; i < 12; i++) {
        view[i] = views[0][i] + (views[1][i] - views[0][i]) * at;
    }
    /* Between two steps the game's camera turns little: its rows are made square again. */
    float *rows[3] = {view, view + 4, view + 8};
    for (int r = 0; r < 3; r++) {
        for (int before = 0; before < r; before++) {
            const float along = dot(rows[r], rows[before]);
            for (int i = 0; i < 3; i++) rows[r][i] -= along * rows[before][i];
        }
        const float length = std::sqrt(dot(rows[r], rows[r]));
        for (int i = 0; i < 3; i++) rows[r][i] /= length > 0.0f ? length : 1.0f;
    }
    /* It stands between the two places it was seen from. The blended last column belongs to the rows
     * before they were made square: kept, it puts the eye aside, and what is near the camera jumps
     * on every picture between steps (the development notes, 2026-12-30). */
    float eyes[2][3];
    eye_of(views[0], eyes[0]);
    eye_of(views[1], eyes[1]);
    for (int i = 0; i < 3; i++) eyes[0][i] += (eyes[1][i] - eyes[0][i]) * at;
    for (int r = 0; r < 3; r++) rows[r][3] = -dot(rows[r], eyes[0]);
    float s = duration > 0.0 ? float(std::clamp((t - set.lead) / duration, 0.0, 1.0)) : 1.0f;
    s = s * s * (3.0f - 2.0f * s);
    const float degrees = 3.14159265f / 180.0f;
    const float cy = std::cos(set.turn * s * degrees), sy = std::sin(set.turn * s * degrees);
    const float cx = std::cos(set.rise * s * degrees), sx = std::sin(set.rise * s * degrees);
    /* The world turned under the camera about the pivot's upright, */
    float turned[12];
    float held[3]; /* where the pivot stands in the game's view: it stays there */
    for (int r = 0; r < 3; r++) {
        held[r] = dot(rows[r], pivot) + rows[r][3];
        turned[r * 4 + 0] = rows[r][0] * cy - rows[r][2] * sy;
        turned[r * 4 + 1] = rows[r][1];
        turned[r * 4 + 2] = rows[r][0] * sy + rows[r][2] * cy;
    }
    /* then tipped toward it about the picture's own level. */
    for (int i = 0; i < 3; i++) {
        out[i] = turned[i];
        out[4 + i] = cx * turned[4 + i] - sx * turned[8 + i];
        out[8 + i] = sx * turned[4 + i] + cx * turned[8 + i];
    }
    held[0] *= 1.0f - set.centre * s;
    held[2] += set.closer * s;
    for (int r = 0; r < 3; r++) {
        out[r * 4 + 3] = held[r] - dot(out + r * 4, pivot);
    }
    float from[3], to[3];
    eye_of(view, from);
    eye_of(out, to);
    const float d[3] = {to[0] - from[0], to[1] - from[1], to[2] - from[2]};
    return std::sqrt(dot(d, d));
}

/* How many of `times` came in the second up to `t` (in the first second, as many as a whole one
 * would have had at that rate). Forgets the older ones. */
double rate_of(std::vector<double> &times, double t) {
    while (!times.empty() && times.front() <= t - 1.0) {
        times.erase(times.begin());
    }
    return t >= 1.0 ? double(times.size()) : double(times.size()) / (t + 1.0 / set.rate);
}

/* Whether a task with this callback draws the HUD: photo mode's list, and what a battle draws over
 * its fighters where they stood in the game's picture. */
bool hud_task(void *callback) {
    return skies_photo_hud_task(callback) != 0 || callback == (void *)&battle_status_window_task ||
           callback == (void *)&window_effect_pulsing_icon_task;
}

/* Draws and shows the picture due at `t`. */
bool show(double t, float at) {
    if (!skies_frame_rate_replayable() || !aurora_begin_frame()) {
        return false;
    }
    float view[12];
    const float moved = camera_at(t, at, view);
    aurora_replay_set_camera(view);
    aurora_replay_set_lens(1.0f, moved);
    if (!set.hud) {
        void *task;
        void *callback;
        aurora_replay_hide_2d(true);
        for (int i = 0; skies_frame_rate_tick_task(i, &task, &callback); i++) {
            aurora_replay_hide_task(uint64_t(uintptr_t(task)), hud_task(callback));
        }
    }
    skies_frame_rate_picture_at(at);
    const bool shown = aurora_replay_draw_at(at, at);
    if (shown) {
        skies_soften_picture(); /* --soften */
        if (!set.film.empty()) {
            char name[32];
            snprintf(name, sizeof(name), "/stretch_%05llu.png", next_picture);
            skies_capture_to((set.film + name).c_str());
        }
    }
    aurora_end_frame_present(shown);
    return shown;
}

/* This step is over: how long the next one takes. */
void next_step(void) {
    switch (part) {
    case Part::Lead:
        if (now >= set.lead) {
            part = Part::Slowing;
            stretch = set.ease;
        }
        break;
    case Part::Slowing:
        stretch *= set.ease;
        if (stretch >= set.slowest) {
            part = Part::Held;
            skies_log(SKIES_LOG_INFO, MODULE, "frame %u: the held step comes next, at %.2f s", skies_vi_frames(), now);
        }
        break;
    case Part::Held: part = Part::Leaving; break;
    case Part::Leaving:
        part = Part::Quickening;
        stretch /= set.ease;
        break;
    case Part::Quickening:
        stretch /= set.ease;
        if (stretch <= 1.0) {
            part = Part::Tail;
            stretch = 1.0;
            tail_left = set.tail;
        }
        break;
    case Part::Tail: tail_left -= StepSeconds; break;
    }
}

double step_seconds(void) {
    return part == Part::Held      ? StopSeconds + set.hold
           : part == Part::Leaving ? StopSeconds
                                   : stretch * StepSeconds;
}

/* Where the picture `into` seconds after the step's start lies between the step before and it. The
 * held step slows to a stop at its own place, and the one after it starts from rest. */
float place_at(double into) {
    double at = into / step_seconds();
    if (part == Part::Held) {
        at = std::min(into / StopSeconds, 1.0);
        at = 1.0 - (1.0 - at) * (1.0 - at);
    } else if (part == Part::Leaving) {
        at *= at;
    }
    return float(std::clamp(at, 0.0, 1.0));
}

void finish(void) {
    active = armed = false;
    set.at = 0;
    skies_photo_show_everything = 0;
    aurora_replay_set_camera(nullptr);
    aurora_replay_set_lens(1.0f, 0.0f);
    aurora_replay_hide_2d(false);
    aurora_replay_camera_apart(false);
    skies_frame_rate_photo_tick(0);
    if (log_file != nullptr) {
        fclose(log_file);
        log_file = nullptr;
    }
    skies_log(SKIES_LOG_INFO, MODULE,
              "frame %u: done: %u steps of the game and %llu pictures in %.2f s (%u pictures skipped as late, %u failed)",
              skies_vi_frames(), steps, pictures, now, dropped, failed);
    if (set.quit) {
        skies_exit(0);
    }
}

} // namespace

/*
 * skies_stretch_frame_opens (port; SKIES_STRETCH).
 * Game: none; src/host/vi.c, as a tick's frame opens.
 * In: SKIES_STRETCH and the number of the frame.
 * Out: none.
 * Side effects: from the tick before the first, has ticks kept whole (as photo mode's is, with
 *   what the game's camera doesn't see) and paired by where things stand in the world.
 * Confirmed: Mac runs, 2026-12-23: the Antonio battle, held at frame 28955 for 2.3 s, 915 pictures
 *   in 7.62 s of real time and none late.
 */
extern "C" void skies_stretch_frame_opens(void) {
    if (!read_settings) {
        read();
    }
    if (set.at == 0) {
        return;
    }
    const unsigned int frame = skies_vi_frames() + 1;
    if (!armed && frame + 1 >= set.at) {
        if (skies_frame_rate_pictures() < 2) {
            skies_log(SKIES_LOG_ERROR, MODULE, "SKIES_STRETCH needs --fps 60 or more, and SKIES_FPS=govern=0");
            set.at = 0;
            return;
        }
        armed = true;
        have_views = false;
        aurora_replay_camera_apart(true);
    } else if (armed && !active) {
        active = true;
        part = Part::Lead;
        stretch = 1.0;
        now = 0.0;
        next_picture = pictures = 0;
        steps = dropped = failed = 0;
        step_times.clear();
        picture_times.clear();
        duration = move_seconds();
        if (!set.film.empty()) {
            SDL_CreateDirectory(set.film.c_str());
        }
        if (!set.log.empty() && (log_file = fopen(set.log.c_str(), "w")) != nullptr) {
            fprintf(log_file, "picture,seconds,place,steps,pictures,steps_a_second,pictures_a_second\n");
        }
        skies_log(SKIES_LOG_INFO, MODULE, "frame %u: stretched time starts; the camera moves for %.2f s", frame, duration);
    }
    if (armed) {
        skies_frame_rate_photo_tick(1);
        skies_photo_show_everything = 1;
    }
}

/* Whether this tick's pictures are skies_stretch_show's (src/host/vi.c). */
extern "C" int skies_stretch_active(void) { return armed; }

/*
 * skies_stretch_show (port; SKIES_STRETCH).
 * Game: none; src/host/vi.c, in VIWaitForRetrace, once a tick's frame has ended hidden (kept 1) or
 *   could not be kept (0).
 * In: the kept tick.
 * Out: none.
 * Side effects: shows the tick's pictures, holding the game for as long as the step is to take.
 *   A late picture is skipped, never made up, in real time; none is when filming. Writes the log.
 * Confirmed: Mac runs, 2026-12-23: the Antonio battle, held at frame 28955 for 2.3 s, 915 pictures
 *   in 7.62 s of real time and none late.
 */
extern "C" void skies_stretch_show(int kept) {
    float view[12];
    float far;
    if (armed && !active) {
        if (kept && skies_frame_rate_last_view(view, &far)) {
            memcpy(views[1], view, sizeof(view));
            have_views = true;
        }
        if (kept && skies_frame_rate_replayable() && aurora_begin_frame()) {
            skies_frame_rate_picture_at(1.0f);
            aurora_end_frame_present(aurora_replay_draw_at(1.0f, 1.0f)); /* the last tick shown as it is */
        }
        return;
    }
    if (kept && skies_frame_rate_last_view(view, &far)) {
        memcpy(views[0], have_views ? views[1] : view, sizeof(view));
        memcpy(views[1], view, sizeof(view));
        cut = cut_between(views[0], view);
        if (part == Part::Lead) { /* until the camera starts to go round it, the game's may cut */
            float eye[3];
            eye_of(view, eye);
            for (int i = 0; i < 3; i++) {
                pivot[i] = eye[i] - view[8 + i] * set.ahead + view[i] * set.right + (i == 1 ? set.above : 0.0f);
            }
        }
        have_views = true;
    }
    if (steps == 0) {
        started = SDL_GetTicksNS();
    }
    if (cut) {
        skies_log(SKIES_LOG_INFO, MODULE, "frame %u: the game's camera cut", skies_vi_frames());
    }
    steps++;
    step_times.push_back(set.film.empty() ? double(SDL_GetTicksNS() - started) / 1e9 : now);

    const double length = step_seconds();
    const double end = now + length;
    for (; double(next_picture) / set.rate < end; next_picture++) {
        double t = double(next_picture) / set.rate;
        skies_crash_heartbeat();
        skies_vi_poll_events();
        if (set.film.empty()) {
            skies_interrupt_poll(); /* the sound */
            const Uint64 due = started + Uint64(t * 1e9);
            const Uint64 clock = SDL_GetTicksNS();
            if (clock > due + Uint64(1e9 / set.rate)) {
                dropped++;
                continue;
            }
            if (due > clock) {
                SDL_DelayPrecise(due - clock);
            }
        }
        const float at = cut ? 1.0f : place_at(t - now);
        if (!kept || !have_views || !show(t, at)) {
            failed++;
            continue;
        }
        pictures++;
        if (set.film.empty()) {
            t = double(SDL_GetTicksNS() - started) / 1e9;
        }
        picture_times.push_back(t);
        if (log_file != nullptr) {
            fprintf(log_file, "%llu,%.4f,%.3f,%u,%llu,%.2f,%.2f\n", next_picture, t, double(at), steps, pictures,
                    rate_of(step_times, t), rate_of(picture_times, t));
        }
    }
    now = end;
    next_step();
    if (part == Part::Tail && tail_left <= 0.0) {
        finish();
    }
}
