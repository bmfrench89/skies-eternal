/*
 * Photo mode (docs/photo-mode.md, decision 0053): L + R + Y on controller 1, or P on the
 * keyboard, freezes the game on one tick and lets the player fly a camera round it, change
 * the field of view, hide the HUD and text, and save the picture to <user folder>/Screenshots.
 * F12 saves the picture on screen at any time, outside photo mode too. A port feature with
 * no console counterpart.
 *
 * Nothing of the game runs while it is open. The tick after the button is drawn with the
 * game's view culling off (skies_photo_show_everything, read by cull_test_bounding_sphere),
 * so its GX stream holds the whole scene and not only what faced the game's camera, and
 * kept by aurora's frame replay (src/features/graphics/frame_rate.c, the fork's
 * aurora_replay_*), with or without --fps. At the end of that tick the port stays inside
 * VIWaitForRetrace (fn_8023E460, src/host/vi.c) and, every display frame, replays the kept
 * tick under the photo camera (aurora_replay_set_camera, aurora_replay_set_lens,
 * aurora_replay_hide_2d). Interrupts are still delivered (MusyX's sound frames run from the
 * audio DMA's, so the music plays on); retraces are not, so nothing the game counts by
 * them moves. Closing clears the camera, and the game takes its next tick from where it
 * stopped.
 *
 * The pad: the combo is read in PADRead (skies_photo_pad) as the game would read it, after
 * the dialogue log and before --record-pad writes it, and from the combo until every button
 * is let go after closing the game sees controller 1 released, so a recording made while
 * photo mode was used replays the same without it. While it holds, photo mode reads the
 * controller itself (aurora's PADRead) with the keyboard's pad bindings off, so its own keys
 * (W A S D and the rest) do not move the stick as well.
 *
 * SKIES_PHOTO, or --photo-script (tests, the replay suite's photo session and the prototype
 * runs, docs/photo-mode.md "Scripted shots"):
 *   at=<frame>[+<frame>...]  open photo mode at these presented frames
 *   shots=<shot>[|<shot>...] at each, save these pictures, then close; a shot is
 *                            yaw:pitch:back:up:zoom:hide (degrees about the game's eye, then
 *                            units back along the camera and up the world, the zoom, and the
 *                            hide level: 0 all, 1 no 2D); "0:0:0:0:1:0" is the game's own view.
 *                            Three more, ahead:right:above, turn it about that point from the
 *                            game's eye (in the game's view) instead of about the eye itself; a
 *                            tenth, the hour (0 to 24) on the world map, -1 for the tick's own
 *   glide=<frames>           instead of stopping at each shot, pass through them all in that many
 *                            pictures (glide_NNNNN.png, in film= or dir=), for a video
 *   layer=<name>:<callback>[+<callback>...]
 *                            the tasks with these callbacks (by function name; * the rest) are a
 *                            layer that a shot can lift: /<name>=<units up> after its numbers.
 *                            /time=<n> has a glide take n times as long over the way to that
 *                            shot, and /hour=<hour> is the tenth number
 *   dir=<folder>             where the shots go (default --capture-dir's folder), photo_<frame>_<k>.png
 *   hold=<seconds>           stay open this long after the shots (the long-hold check)
 *   audio=0                  deliver no interrupts while open (the music stops)
 *   press=<frame>[+<frame>...] open at these frames as the player does (the controls, not shots)
 *   drive=<step>[|<step>...] fly those openings with a scripted controller, a step being
 *                            frames:buttons(hex):stickX:stickY:cstickX:cstickY:L:R held that
 *                            many display frames at 1/60 s each; A saves to Screenshots as
 *                            the player's button does, L+R+Y closes
 *   film=<folder>            save every driven frame there (hold_NNNNN.png), for a video
 */

#include <aurora/aurora.h>
#include <aurora/gfx.h>
#include <aurora/imgui.h>
#include <dolphin/pad.h>

#include <SDL3/SDL_events.h>
#include <SDL3/SDL_filesystem.h>
#include <SDL3/SDL_keyboard.h>
#include <SDL3/SDL_mouse.h>
#include <SDL3/SDL_timer.h>
#include <SDL3/SDL_video.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <iterator>
#include <string>
#include <vector>

extern "C" {
#include "platform.h"

#include "../controls/controls.h"
#include "../controls/mouse.h"
/* The tasks the hide levels leave out, by their callbacks (each task's first word,
 * SkiesTask in src/game/include/task.h; only their addresses are used here). The HUD: */
void battle_gauge_hud_task(void *);      /* src/game/battle/party_hud.c: the party's gauges */
void battle_wheel_menu_task(void *);     /* src/game/battle/party_hud.c: the command wheel */
void battle_status_panel_task(void *);   /* src/game/battle/party_hud.c: the status panel */
void battle_portrait_task(void *);       /* src/game/battle/game_over.c: the portraits */
void altitude_panel_task_step(void *);   /* src/game/field/altitude_panel.c */
void camera_angle_panel_task(void *);    /* src/game/worldmap/camera_angle_panel.c */
void minimap_task(void *);               /* src/game/field/route_markers.c */
/* The player: Vyse on foot and the ship. */
void obj_player_act_task(void *);        /* src/game/field/player_change.c */
void player_ship_task(void *);           /* src/game/field/player_ship.c */
/* The sky, drawn round the game's eye: it rides with the photo camera. */
void fld_colorsky_dome(void *);          /* src/game/field/effect_lighting.c */
void fld_colorsky2_dome(void *);         /* src/game/field/effect_lighting.c */
void fld_moon2_task(void *);             /* src/game/field/script_handlers.c */
}

#define MODULE "skies::photo"

namespace {

enum State {
    kOff,       /* playing */
    kArmed,     /* asked for: the next tick is drawn whole and kept */
    kCapturing, /* that tick is being drawn */
    kHolding,   /* frozen, the camera flying */
    kDraining,  /* closed; the game gets the pad back once everything is let go */
};

constexpr uint16_t kCombo = PAD_TRIGGER_L | PAD_TRIGGER_R | PAD_BUTTON_Y;
constexpr int kStickDead = 12;
constexpr int kTriggerDead = 24;
constexpr int kTriesMax = 60; /* ticks to try for one that can be kept before giving up */
constexpr float kPi = 3.14159265f;
constexpr float kHoursASecond = 3.0f; /* how fast the time-of-day control turns */
constexpr int kHideLevels = 3; /* 0 everything, 1 no HUD or text, 2 no player either */
const char *const kHideSay[kHideLevels] = {"Showing everything", "HUD and text hidden", "HUD, text and player hidden"};
void *const kHudTasks[] = {
    (void *)&battle_gauge_hud_task,    (void *)&battle_wheel_menu_task,  (void *)&battle_status_panel_task,
    (void *)&battle_portrait_task,     (void *)&altitude_panel_task_step, (void *)&camera_angle_panel_task,
    (void *)&minimap_task,
};
void *const kPlayerTasks[] = {(void *)&obj_player_act_task, (void *)&player_ship_task};
void *const kSkyTasks[] = {(void *)&fld_colorsky_dome, (void *)&fld_colorsky2_dome, (void *)&fld_moon2_task};
/* The camera's speed, units a second: kSpeedNear at the game's eye, and kSpeedGrowth more for
 * each unit it has gone from it, so a room is crossed in seconds and the world map pulled back
 * from in a few more (the far plane the game draws to is 60000 in towns and rooms too, so it
 * can't set the scale). */
constexpr float kSpeedNear = 100.0f;
constexpr float kSpeedGrowth = 0.75f;
/* How far the camera may go from the game's eye. The world past it is what the game never
 * meant to be seen from: the cloud sea and the town skies (fld_cloud2_layer and the
 * scripted_scrolling_object_task objects) are drawn round the game's eye and end, so from
 * further out the picture is the bare background. Moving them with the camera was tried
 * (decision 0053, round three) and broke the cloud sea into tiles. */
constexpr float kReach = 1500.0f;

bool enabled = true;
State state = kOff;
bool combo_was_held;
unsigned int last_pad_frame = ~0u;
int tries;
bool want_screenshot;      /* F12 outside photo mode: the next picture shown */
std::string notice;        /* a line shown for a moment */
Uint64 notice_until;

/* The camera: the basis's rows are the camera's right, up and back in world space (the
 * game's views are world to view, looking down -z), the eye in world space, and a roll on
 * top. The game's view of the held tick is where it starts and what Reset goes back to. */
struct Camera {
    float right[3], up[3], back[3];
    float eye[3];
    float roll;
    float zoom;
};
Camera camera;
Camera start_camera;
bool have_view;
float game_far;      /* the far plane the held tick's view was drawn to */
int hide_level;
bool have_sky;       /* the held tick's time of day can be changed (skies_day_night_photo_open) */
float hour = -1.0f;  /* what it is changed to, 0 to 24; below 0 the tick's own */
bool help = true;

/* The hold's input from the keyboard and mouse (skies_photo_event). */
bool look_dragging;
float mouse_dx, mouse_dy;
float wheel;
bool key_shoot, key_hide, key_reset, key_help, key_close;

/* SKIES_PHOTO. */
struct Shot {
    float yaw, pitch, back, up, zoom;
    int hide;
    float ahead, right, above; /* the point it turns about, from the game's eye */
    float hour;                /* the time of day, below 0 the tick's own */
    float time = 1.0f;         /* how long a glide takes to come to it, against the others */
    std::vector<float> lifts;  /* how far up each of script_layers is */
};
struct Layer {
    std::string name;
    std::vector<std::string> callbacks;
};
std::vector<Layer> script_layers;
std::vector<float> lifts; /* the picture's, by layer */
std::vector<unsigned int> script_frames;
std::vector<Shot> script_shots;
std::string script_dir;
unsigned int script_glide; /* glide=: this many pictures along the shots, for a video */
float script_hold;
bool script_audio = true;
bool script_read;
bool scripted; /* the hold now is a scripted one */
/* press= and drive=: photo mode opened as the player opens it and flown by a scripted
 * controller, one step per display frame (the automated test of the controls). */
struct DriveStep {
    unsigned int frames;
    PADStatus pad;
};
std::vector<unsigned int> script_press;
std::vector<DriveStep> script_drive;
size_t drive_step;
unsigned int drive_frames; /* frames of the current step played */
unsigned int drive_idle;   /* frames held since the script ran out */
std::string script_film;   /* film=: every driven frame saved here, for a video */
unsigned int film_frame;
std::string script_text; /* --photo-script, else SKIES_PHOTO */

void say(const std::string &text, float seconds = 2.5f) {
    notice = text;
    notice_until = SDL_GetTicksNS() + Uint64(seconds * 1e9);
}

/* A shot's named settings, "/name=value" each, after its numbers. The layers are read first. */
void read_shot_settings(const std::string &text, Shot &shot) {
    shot.lifts.assign(script_layers.size(), 0.0f);
    for (size_t p = text.find('/'); p != std::string::npos;) {
        const size_t q = text.find('/', p + 1);
        const std::string setting = text.substr(p + 1, q == std::string::npos ? q : q - p - 1);
        const size_t equals = setting.find('=');
        const std::string name = setting.substr(0, equals);
        const float value = equals == std::string::npos ? 0.0f : float(atof(setting.c_str() + equals + 1));
        bool known = name == "time" || name == "hour";
        if (name == "time") {
            shot.time = value > 0.0f ? value : 0.001f;
        } else if (name == "hour") {
            shot.hour = value;
        }
        for (size_t i = 0; i < script_layers.size(); i++) {
            if (script_layers[i].name == name) {
                shot.lifts[i] = value;
                known = true;
            }
        }
        if (!known) {
            skies_log(SKIES_LOG_WARNING, MODULE, "SKIES_PHOTO: a shot's %s ignored", setting.c_str());
        }
        p = q;
    }
}

/* layer=<name>:<callback>[+<callback>...] */
void read_layer(const std::string &value) {
    Layer layer;
    const size_t colon = value.find(':');
    layer.name = value.substr(0, colon);
    for (size_t p = colon == std::string::npos ? value.size() + 1 : colon + 1; p <= value.size();) {
        const size_t q = value.find('+', p);
        layer.callbacks.push_back(value.substr(p, q == std::string::npos ? q : q - p));
        p = q == std::string::npos ? value.size() + 1 : q + 1;
    }
    script_layers.push_back(layer);
}

void read_script(void) {
    if (script_read) {
        return;
    }
    script_read = true;
    const char *env = getenv("SKIES_PHOTO");
    if (script_text.empty() && env != nullptr) {
        script_text = env;
    }
    if (script_text.empty()) {
        return;
    }
    script_dir = skies_capture_directory();
    std::string text = script_text;
    std::vector<std::string> shot_texts; /* each shot's, read again once every layer is known */
    size_t start = 0;
    while (start <= text.size()) {
        size_t end = text.find(',', start);
        std::string item = text.substr(start, end == std::string::npos ? std::string::npos : end - start);
        size_t equals = item.find('=');
        std::string name = item.substr(0, equals);
        std::string value = equals == std::string::npos ? std::string() : item.substr(equals + 1);
        if (name == "at") {
            for (size_t p = 0; p <= value.size();) {
                size_t q = value.find('+', p);
                script_frames.push_back(unsigned(strtoul(value.substr(p, q - p).c_str(), nullptr, 10)));
                p = q == std::string::npos ? value.size() + 1 : q + 1;
            }
        } else if (name == "shots") {
            for (size_t p = 0; p <= value.size();) {
                size_t q = value.find('|', p);
                Shot shot = {0, 0, 0, 0, 1, 0, 0, 0, 0, -1};
                sscanf(value.substr(p, q - p).c_str(), "%f:%f:%f:%f:%f:%d:%f:%f:%f:%f", &shot.yaw, &shot.pitch,
                       &shot.back, &shot.up, &shot.zoom, &shot.hide, &shot.ahead, &shot.right, &shot.above,
                       &shot.hour);
                script_shots.push_back(shot);
                shot_texts.push_back(value.substr(p, q == std::string::npos ? q : q - p));
                p = q == std::string::npos ? value.size() + 1 : q + 1;
            }
        } else if (name == "press") {
            for (size_t p = 0; p <= value.size();) {
                size_t q = value.find('+', p);
                script_press.push_back(unsigned(strtoul(value.substr(p, q - p).c_str(), nullptr, 10)));
                p = q == std::string::npos ? value.size() + 1 : q + 1;
            }
        } else if (name == "drive") {
            for (size_t p = 0; p <= value.size();) {
                size_t q = value.find('|', p);
                DriveStep step = {};
                unsigned int buttons = 0;
                int sx = 0, sy = 0, cx = 0, cy = 0, l = 0, r = 0;
                sscanf(value.substr(p, q - p).c_str(), "%u:%x:%d:%d:%d:%d:%d:%d", &step.frames, &buttons, &sx, &sy,
                       &cx, &cy, &l, &r);
                step.pad.button = uint16_t(buttons);
                step.pad.stickX = int8_t(sx);
                step.pad.stickY = int8_t(sy);
                step.pad.substickX = int8_t(cx);
                step.pad.substickY = int8_t(cy);
                step.pad.triggerLeft = uint8_t(l);
                step.pad.triggerRight = uint8_t(r);
                if (step.frames > 0) {
                    script_drive.push_back(step);
                }
                p = q == std::string::npos ? value.size() + 1 : q + 1;
            }
        } else if (name == "film") {
            script_film = value;
        } else if (name == "layer") {
            read_layer(value);
        } else if (name == "glide") {
            script_glide = unsigned(strtoul(value.c_str(), nullptr, 10));
        } else if (name == "dir") {
            script_dir = value;
        } else if (name == "hold") {
            script_hold = float(atof(value.c_str()));
        } else if (name == "audio") {
            script_audio = atoi(value.c_str()) != 0;
        } else if (!item.empty()) {
            skies_log(SKIES_LOG_WARNING, MODULE, "SKIES_PHOTO: ignored %s", item.c_str());
        }
        if (end == std::string::npos) {
            break;
        }
        start = end + 1;
    }
    for (size_t i = 0; i < shot_texts.size(); i++) {
        read_shot_settings(shot_texts[i], script_shots[i]);
    }
    if (script_shots.empty()) {
        script_shots.push_back({0, 0, 0, 0, 1, 0, 0, 0, 0, -1});
    }
    skies_log(SKIES_LOG_INFO, MODULE, "SKIES_PHOTO: %zu openings, %zu shots each, hold %.0f s%s",
              script_frames.size(), script_shots.size(), script_hold, script_audio ? "" : ", no interrupts");
}

/* Vector helpers. */
float dot(const float *a, const float *b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }

void normalize(float *v) {
    float length = std::sqrt(dot(v, v));
    if (length > 0.0f) {
        v[0] /= length;
        v[1] /= length;
        v[2] /= length;
    }
}

void cross(const float *a, const float *b, float *out) {
    out[0] = a[1] * b[2] - a[2] * b[1];
    out[1] = a[2] * b[0] - a[0] * b[2];
    out[2] = a[0] * b[1] - a[1] * b[0];
}

/* Turns v about the unit axis by angle radians (Rodrigues). */
void rotate(float *v, const float *axis, float angle) {
    float c = std::cos(angle), s = std::sin(angle);
    float k_cross_v[3];
    float k_dot_v = dot(axis, v);
    cross(axis, v, k_cross_v);
    for (int i = 0; i < 3; i++) {
        v[i] = v[i] * c + k_cross_v[i] * s + axis[i] * k_dot_v * (1.0f - c);
    }
}

/* Keeps the basis orthonormal after many small turns. */
void settle(Camera &c) {
    normalize(c.back);
    cross(c.up, c.back, c.right);
    normalize(c.right);
    cross(c.back, c.right, c.up);
    normalize(c.up);
}

const float kWorldUp[3] = {0.0f, 1.0f, 0.0f};

void yaw(Camera &c, float angle) {
    rotate(c.right, kWorldUp, angle);
    rotate(c.up, kWorldUp, angle);
    rotate(c.back, kWorldUp, angle);
}

void pitch(Camera &c, float angle) {
    float axis[3] = {c.right[0], c.right[1], c.right[2]};
    rotate(c.up, axis, angle);
    rotate(c.back, axis, angle);
}

/* The camera as a world-to-view matrix, 3x4 row major, the roll applied in view space. */
void view_matrix(const Camera &c, float *out) {
    float cr = std::cos(c.roll), sr = std::sin(c.roll);
    float right[3], up[3];
    for (int i = 0; i < 3; i++) {
        right[i] = cr * c.right[i] + sr * c.up[i];
        up[i] = -sr * c.right[i] + cr * c.up[i];
    }
    const float *rows[3] = {right, up, c.back};
    for (int r = 0; r < 3; r++) {
        out[r * 4 + 0] = rows[r][0];
        out[r * 4 + 1] = rows[r][1];
        out[r * 4 + 2] = rows[r][2];
        out[r * 4 + 3] = -dot(rows[r], c.eye);
    }
}

/* The camera of the game's view (3x4 row major, world to view). */
void camera_from_view(const float *view, Camera &c) {
    for (int i = 0; i < 3; i++) {
        c.right[i] = view[0 * 4 + i];
        c.up[i] = view[1 * 4 + i];
        c.back[i] = view[2 * 4 + i];
    }
    /* eye = -R^T t */
    for (int i = 0; i < 3; i++) {
        c.eye[i] = -(view[0 * 4 + i] * view[3] + view[1 * 4 + i] * view[7] + view[2 * 4 + i] * view[11]);
    }
    c.roll = 0.0f;
    c.zoom = 1.0f;
}

/* How far the camera has gone from the game's eye, for the far plane and the fog. */
float distance_from_start(void) {
    float d[3] = {camera.eye[0] - start_camera.eye[0], camera.eye[1] - start_camera.eye[1],
                  camera.eye[2] - start_camera.eye[2]};
    return std::sqrt(dot(d, d));
}

/* Keeps the camera within kReach of the game's eye. */
void leash(void) {
    const float distance = distance_from_start();
    if (distance > kReach) {
        for (int i = 0; i < 3; i++) {
            camera.eye[i] = start_camera.eye[i] + (camera.eye[i] - start_camera.eye[i]) * (kReach / distance);
        }
    }
}

void apply_camera(void) {
    if (!have_view) {
        aurora_replay_set_camera(nullptr);
        aurora_replay_set_lens(1.0f, 0.0f);
    } else {
        float view[12];
        view_matrix(camera, view);
        aurora_replay_set_camera(view);
        /* Everything the tick drew lies within its far plane of the game's eye, so within that
         * and the distance flown of the photo camera: the far plane moves out by as much, and
         * the fog with it, so the scene round the game's eye stays as the game fogged it. */
        aurora_replay_set_lens(camera.zoom, distance_from_start());
    }
    aurora_replay_hide_2d(hide_level >= 1);
}

bool listed(void *callback, void *const *list, size_t count) {
    for (size_t i = 0; i < count; i++) {
        if (list[i] == callback) {
            return true;
        }
    }
    return false;
}

/* The tick's tasks under the photo camera: the hide level's left out (the text and the port's
 * own 2D, drawn in no task, go by aurora_replay_hide_2d in apply_camera), and the sky dome
 * and the moon moved with the camera, so flying out of the dome never shows the empty
 * background. `riding` false puts the sky back where the game drew it. */
/* How far up a scripted shot has a task's layer: the first that names its callback. */
float lift_of(void *callback) {
    const char *name = lifts.empty() ? "" : skies_frame_rate_callback_name(callback);
    for (size_t i = 0; i < lifts.size() && i < script_layers.size(); i++) {
        for (const std::string &of : script_layers[i].callbacks) {
            if (of == "*" || of == name) {
                return lifts[i];
            }
        }
    }
    return 0.0f;
}

void apply_tasks(bool riding) {
    float d[3] = {camera.eye[0] - start_camera.eye[0], camera.eye[1] - start_camera.eye[1],
                  camera.eye[2] - start_camera.eye[2]};
    void *task;
    void *callback;
    for (int i = 0; skies_frame_rate_tick_task(i, &task, &callback); i++) {
        const uint64_t id = (uint64_t)(uintptr_t)task;
        const bool hidden = (hide_level >= 1 && listed(callback, kHudTasks, std::size(kHudTasks))) ||
                            (hide_level >= 2 && listed(callback, kPlayerTasks, std::size(kPlayerTasks)));
        aurora_replay_hide_task(id, hidden);
        const bool sky = listed(callback, kSkyTasks, std::size(kSkyTasks));
        const float lift = riding ? lift_of(callback) : 0.0f;
        if (sky || !lifts.empty()) {
            const float ride = sky ? 1.0f : 0.0f;
            const float moved[12] = {1, 0, 0, d[0] * ride, 0, 1, 0, d[1] * ride + lift, 0, 0, 1, d[2] * ride};
            aurora_replay_move_task(id, riding && (sky || lift != 0.0f) ? moved : nullptr);
        }
    }
}

void clear_camera(void) {
    aurora_replay_set_camera(nullptr);
    aurora_replay_set_lens(1.0f, 0.0f);
    aurora_replay_hide_2d(false);
    skies_day_night_photo_close();
    have_sky = false;
    hour = -1.0f;
    hide_level = 0;
    apply_tasks(false);
    lifts.clear();
}

std::string screenshot_folder(void) {
    const char *user = skies_user_folder();
    return user != nullptr ? std::string(user) + "Screenshots" : std::string("Screenshots");
}

std::string screenshot_path(void) {
    char name[64];
    time_t now = time(nullptr);
    struct tm local;
#if defined(_WIN32)
    localtime_s(&local, &now);
#else
    localtime_r(&now, &local);
#endif
    strftime(name, sizeof(name), "Skies %Y-%m-%d %H-%M-%S", &local);
    std::string folder = screenshot_folder();
    std::string base = folder + "/" + name;
    std::string path = base + ".png";
    for (int n = 2; n < 100; n++) {
        FILE *existing = fopen(path.c_str(), "rb");
        if (existing == nullptr) {
            break;
        }
        fclose(existing);
        path = base + " (" + std::to_string(n) + ").png";
    }
    return path;
}

/* Saves the frame being drawn (after the scene, before the overlays). */
void shoot(const std::string &path) {
    if (skies_capture_to(path.c_str())) {
        size_t slash = path.find_last_of("/\\");
        say("Saved " + (slash == std::string::npos ? path : path.substr(slash + 1)));
    } else {
        say("Could not save the picture");
    }
}

float axis(int value, int dead) {
    if (value > -dead && value < dead) {
        return 0.0f;
    }
    float v = (float(value) - (value > 0 ? dead : -dead)) / float(127 - dead);
    v = v > 1.0f ? 1.0f : v < -1.0f ? -1.0f : v;
    return v * std::fabs(v); /* finer near the centre */
}

float trigger(int value) {
    return value <= kTriggerDead ? 0.0f : float(value - kTriggerDead) / float(255 - kTriggerDead);
}

/* One display frame's input while holding: the controller (aurora's PADRead, keyboard
 * bindings off) with the touch controls' fingers on it, the keyboard's held keys and what
 * skies_photo_event gathered. Without the touch pad here a touch-only player could open photo
 * mode and never close it (Odin 3 Portal, 2026-12-20). */
void steer(float dt, uint16_t &previous) {
    PADStatus pads[PAD_MAX_CONTROLLERS];
    memset(pads, 0, sizeof(pads));
    if (script_drive.empty()) {
        PADRead(pads);
        /* The touch controls, so a player with only a touch screen can fly and close it. */
        skies_touch_pad(&pads[0]);
    } else if (drive_step < script_drive.size()) {
        pads[0] = script_drive[drive_step].pad;
        if (++drive_frames >= script_drive[drive_step].frames) {
            drive_frames = 0;
            if (++drive_step == script_drive.size()) {
                skies_log(SKIES_LOG_INFO, MODULE, "drive: played out; eye %.1f %.1f %.1f, zoom %.2f, roll %.1f, hide %d",
                          camera.eye[0], camera.eye[1], camera.eye[2], camera.zoom, camera.roll * 180.0f / kPi,
                          hide_level);
            }
        }
    } else if (++drive_idle == 120) {
        skies_log(SKIES_LOG_WARNING, MODULE, "drive: played out and still open after 120 frames; closing");
        state = kDraining;
        return;
    }
    const PADStatus &pad = pads[0];
    uint16_t buttons = pad.button;
    uint16_t pressed = buttons & ~previous;
    previous = buttons;
    int count = 0;
    const bool *keys = SDL_GetKeyboardState(&count);
    auto key = [&](SDL_Scancode code) { return keys != nullptr && int(code) < count && keys[code]; };

    if (((buttons & kCombo) == kCombo && (pressed & kCombo) != 0) || key_close) {
        key_close = false;
        state = kDraining;
        return;
    }
    if ((pressed & PAD_BUTTON_START) || key_help) {
        help = !help;
    }
    if ((pressed & PAD_BUTTON_X) || key_hide) {
        hide_level = (hide_level + 1) % kHideLevels;
        say(kHideSay[hide_level], 1.5f);
    }
    if (((pressed & PAD_BUTTON_Y) && (buttons & (PAD_TRIGGER_L | PAD_TRIGGER_R)) == 0) || key_reset) {
        camera = start_camera;
        say(hour >= 0.0f ? "Camera and time of day reset" : "Camera reset", 1.5f);
        hour = -1.0f;
    }
    bool take = (pressed & PAD_BUTTON_A) || key_shoot;
    key_shoot = key_hide = key_reset = key_help = false;

    /* The time of day: Z with the D-pad, which else rolls, or the bracket keys. */
    const bool turns_time = have_sky && (buttons & PAD_TRIGGER_Z) != 0;
    float later = have_sky ? (key(SDL_SCANCODE_RIGHTBRACKET) ? 1.0f : 0.0f) - (key(SDL_SCANCODE_LEFTBRACKET) ? 1.0f : 0.0f)
                           : 0.0f;
    if (turns_time) {
        later += ((buttons & PAD_BUTTON_RIGHT) ? 1.0f : 0.0f) - ((buttons & PAD_BUTTON_LEFT) ? 1.0f : 0.0f);
    }
    if (later != 0.0f) {
        const bool slow = (buttons & PAD_BUTTON_B) || key(SDL_SCANCODE_LCTRL) || key(SDL_SCANCODE_RCTRL);
        char text[40];
        if (hour < 0.0f) {
            hour = skies_day_night_photo_hour();
        }
        hour = std::fmod(hour + later * kHoursASecond * (slow ? 0.2f : 1.0f) * dt + 24.0f, 24.0f);
        const int minutes = int(hour * 60.0f);
        snprintf(text, sizeof(text), "Time of day %d:%02d", minutes / 60, minutes % 60);
        say(text, 1.5f);
    }

    if (have_view) {
        float speed = kSpeedNear + kSpeedGrowth * distance_from_start();
        if ((buttons & PAD_BUTTON_B) || key(SDL_SCANCODE_LCTRL) || key(SDL_SCANCODE_RCTRL)) {
            speed *= 0.2f;
        }
        if ((buttons & PAD_TRIGGER_Z) || key(SDL_SCANCODE_LSHIFT) || key(SDL_SCANCODE_RSHIFT)) {
            speed *= 5.0f;
        }
        float forward = axis(pad.stickY, kStickDead) + (key(SDL_SCANCODE_W) ? 1.0f : 0.0f) -
                        (key(SDL_SCANCODE_S) ? 1.0f : 0.0f);
        float strafe = axis(pad.stickX, kStickDead) + (key(SDL_SCANCODE_D) ? 1.0f : 0.0f) -
                       (key(SDL_SCANCODE_A) ? 1.0f : 0.0f);
        float rise = trigger(pad.triggerRight) - trigger(pad.triggerLeft) + (key(SDL_SCANCODE_E) ? 1.0f : 0.0f) -
                     (key(SDL_SCANCODE_Q) ? 1.0f : 0.0f);
        for (int i = 0; i < 3; i++) {
            camera.eye[i] += (-camera.back[i] * forward + camera.right[i] * strafe + kWorldUp[i] * rise) * speed * dt;
        }
        leash();

        /* Look: slower when zoomed in, so the picture moves at the same pace. */
        float turn = 1.0f / camera.zoom;
        float look_x = axis(pad.substickX, kStickDead) + (key(SDL_SCANCODE_RIGHT) ? 1.0f : 0.0f) -
                       (key(SDL_SCANCODE_LEFT) ? 1.0f : 0.0f);
        float look_y = axis(pad.substickY, kStickDead) + (key(SDL_SCANCODE_UP) ? 1.0f : 0.0f) -
                       (key(SDL_SCANCODE_DOWN) ? 1.0f : 0.0f);
        float yaw_angle = -look_x * 100.0f * dt - mouse_dx * 0.15f;
        float pitch_angle = look_y * 70.0f * dt - mouse_dy * 0.15f;
        mouse_dx = mouse_dy = 0.0f;
        yaw(camera, yaw_angle * turn * kPi / 180.0f);
        pitch(camera, pitch_angle * turn * kPi / 180.0f);
        settle(camera);

        /* Roll and the field of view. */
        const uint16_t rolls = turns_time ? 0 : buttons;
        float roll = ((rolls & PAD_BUTTON_RIGHT) || key(SDL_SCANCODE_C) ? 1.0f : 0.0f) -
                     ((rolls & PAD_BUTTON_LEFT) || key(SDL_SCANCODE_Z) ? 1.0f : 0.0f);
        camera.roll += roll * 45.0f * kPi / 180.0f * dt;
        float zoom = ((buttons & PAD_BUTTON_UP) ? 1.0f : 0.0f) - ((buttons & PAD_BUTTON_DOWN) ? 1.0f : 0.0f);
        camera.zoom *= std::exp(zoom * 0.9f * dt + wheel * 0.1f);
        camera.zoom = camera.zoom < 0.35f ? 0.35f : camera.zoom > 8.0f ? 8.0f : camera.zoom;
    }
    wheel = 0.0f;
    if (take) {
        want_screenshot = true;
    }
}

void draw_overlay(void) {
    ImGuiIO &io = ImGui::GetIO();
    const ImGuiWindowFlags flags = ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_NoNav |
                                   ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoSavedSettings |
                                   ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoCollapse |
                                   ImGuiWindowFlags_NoTitleBar;
    if (state == kHolding && help) {
        ImGui::SetNextWindowPos(ImVec2(io.DisplaySize.x * 0.5f, io.DisplaySize.y - 12.0f), ImGuiCond_Always,
                                ImVec2(0.5f, 1.0f));
        ImGui::SetNextWindowBgAlpha(0.6f);
        ImGui::Begin("Photo mode", nullptr, flags);
        ImGui::SetWindowFontScale(1.3f);
        if (have_view) {
            ImGui::TextUnformatted("Photo mode   Left stick move   Right stick look   L/R down/up   D-pad zoom and roll");
            ImGui::TextUnformatted("B slow   Z fast   X hide HUD   Y reset   A take picture   Start hide help   L+R+Y close");
        } else {
            ImGui::TextUnformatted("Photo mode (no 3D scene to fly round here)");
            ImGui::TextUnformatted("X hide HUD   A take picture   Start hide help   L+R+Y close");
        }
        if (have_sky) {
            ImGui::TextUnformatted("Z + D-pad left and right, or [ and ]: time of day");
        }
        ImGui::TextDisabled("Keyboard: WASD QE move, right mouse look, wheel zoom, Z/C roll, H hide, R reset, "
                            "Space take, Tab help, P close");
        ImGui::End();
    }
    if (!notice.empty() && SDL_GetTicksNS() < notice_until) {
        ImGui::SetNextWindowPos(ImVec2(io.DisplaySize.x * 0.5f, 16.0f), ImGuiCond_Always, ImVec2(0.5f, 0.0f));
        ImGui::SetNextWindowBgAlpha(0.6f);
        ImGui::Begin("Photo notice", nullptr, flags);
        ImGui::SetWindowFontScale(1.3f);
        ImGui::TextUnformatted(notice.c_str());
        ImGui::End();
    }
}

/* One display frame of the hold: the kept tick drawn under the photo camera, a picture saved
 * if one was asked for, the overlay. Returns whether the replay drew. */
bool present(const std::string *save_to) {
    if (!aurora_begin_frame()) {
        SDL_Delay(10);
        return true;
    }
    apply_camera();
    apply_tasks(true);
    if (have_sky) {
        skies_day_night_photo_set(hour);
    }
    skies_frame_rate_picture_at(1.0f);
    bool shown = aurora_replay_draw_at(1.0f, 1.0f);
    if (shown) {
        skies_soften_picture(); /* --soften: as the game's own pictures */
    }
    if (shown && save_to != nullptr) {
        shoot(*save_to);
    }
    if (save_to == nullptr) {
        skies_touch_draw();
        draw_overlay();
    }
    aurora_end_frame_present(shown);
    return shown;
}

/* Puts the camera, the hide level and the time of day where a shot says. */
void aim(const Shot &shot) {
    camera = start_camera;
    yaw(camera, shot.yaw * kPi / 180.0f);
    pitch(camera, shot.pitch * kPi / 180.0f);
    settle(camera);
    for (int i = 0; i < 3; i++) {
        /* The eye keeps its place from the point the shot turns about. */
        camera.eye[i] += start_camera.right[i] * shot.right + start_camera.up[i] * shot.above -
                         start_camera.back[i] * shot.ahead;
        camera.eye[i] -= camera.right[i] * shot.right + camera.up[i] * shot.above - camera.back[i] * shot.ahead;
        camera.eye[i] += camera.back[i] * shot.back + kWorldUp[i] * shot.up;
    }
    leash();
    camera.zoom = shot.zoom > 0.0f ? shot.zoom : 1.0f;
    hide_level = shot.hide;
    hour = shot.hour;
    lifts = shot.lifts;
}

float eased(float t) { return t * t * (3.0f - 2.0f * t); }

/* The shot `s` of the way (0 to 1) through the script's, by the time each takes, starting and
 * stopping gently; a layer comes to rest at every shot. A time of day passes midnight as an hour
 * above 24. */
Shot shot_between(float s) {
    float whole = 0.0f;
    for (size_t i = 1; i < script_shots.size(); i++) {
        whole += script_shots[i].time;
    }
    s = eased(s) * whole;
    size_t k = 0;
    while (k + 2 < script_shots.size() && s > script_shots[k + 1].time) {
        s -= script_shots[++k].time;
    }
    const Shot &a = script_shots[k];
    const Shot &b = script_shots[std::min(k + 1, script_shots.size() - 1)];
    const float t = std::min(s / b.time, 1.0f);
    const auto mix = [t](float x, float y) { return x + (y - x) * t; };
    Shot shot = a; /* the hide level is the last shot's passed */
    shot.yaw = mix(a.yaw, b.yaw);
    shot.pitch = mix(a.pitch, b.pitch);
    shot.back = mix(a.back, b.back);
    shot.up = mix(a.up, b.up);
    shot.zoom = mix(a.zoom, b.zoom);
    shot.ahead = mix(a.ahead, b.ahead);
    shot.right = mix(a.right, b.right);
    shot.above = mix(a.above, b.above);
    shot.hour = a.hour >= 0.0f && b.hour >= 0.0f ? mix(a.hour, b.hour) : a.hour;
    for (size_t i = 0; i < shot.lifts.size() && i < b.lifts.size(); i++) {
        shot.lifts[i] = a.lifts[i] + (b.lifts[i] - a.lifts[i]) * eased(t);
    }
    return shot;
}

/* glide=: the pictures of a camera passing through the script's shots. Flown once unsaved, a
 * picture in four, so the pipelines first met on the way are ready. */
void scripted_glide(unsigned int frame) {
    const std::string folder = script_film.empty() ? script_dir : script_film;
    const float last = float(script_glide > 1 ? script_glide - 1 : 1);
    SDL_CreateDirectory(folder.c_str());
    for (int saved = 0; saved < 2; saved++) {
        for (unsigned int n = 0; n < script_glide; n += saved ? 1 : 4) {
            char name[32];
            snprintf(name, sizeof(name), "/glide_%05u.png", n);
            const std::string path = folder + name;
            skies_crash_heartbeat();
            skies_vi_poll_events();
            if (script_audio) {
                skies_interrupt_poll();
            }
            aim(shot_between(float(n) / last));
            if (!present(saved ? &path : nullptr)) {
                skies_log(SKIES_LOG_ERROR, MODULE, "frame %u glide %u: the replay failed", frame, n);
                return;
            }
        }
    }
    skies_log(SKIES_LOG_INFO, MODULE, "frame %u: glided through %zu shots in %u pictures", frame, script_shots.size(),
              script_glide);
}

/* The scripted shots of SKIES_PHOTO, each drawn a few frames before it is saved, so
 * pipelines first met at the new angle are ready. */
void scripted_shots(unsigned int frame) {
    const int settle_frames = 10;
    std::string folder = script_dir;
    SDL_CreateDirectory(folder.c_str());
    for (size_t k = 0; k < script_shots.size(); k++) {
        const Shot &shot = script_shots[k];
        aim(shot);
        for (int f = 0; f < settle_frames; f++) {
            skies_crash_heartbeat();
            skies_vi_poll_events();
            if (script_audio) {
                skies_interrupt_poll();
            }
            std::string path = folder + "/photo_" + std::to_string(frame) + "_" + std::to_string(k) + ".png";
            if (!present(f == settle_frames - 1 ? &path : nullptr)) {
                skies_log(SKIES_LOG_ERROR, MODULE, "frame %u shot %zu: the replay failed", frame, k);
                return;
            }
        }
        skies_log(SKIES_LOG_INFO, MODULE,
                  "frame %u shot %zu: yaw %.0f pitch %.0f back %.0f up %.0f zoom %.2f hide %d hour %.1f; eye %.1f %.1f %.1f",
                  frame, k, shot.yaw, shot.pitch, shot.back, shot.up, camera.zoom, hide_level, hour,
                  camera.eye[0], camera.eye[1], camera.eye[2]);
    }
}

} // namespace

/* --photo-script <spec> (src/app/main.c): SKIES_PHOTO's script, which it takes the place of. */
extern "C" void skies_photo_script(const char *spec) { script_text = spec != nullptr ? spec : ""; }

/* The cheats menu's Tools page: photo mode, as if the combo were pressed; and the next
 * picture shown saved, as F12 does. */
extern "C" void skies_photo_open(void) {
    if (enabled && state == kOff) {
        state = kArmed;
        tries = 0;
        scripted = false;
        skies_log(SKIES_LOG_INFO, MODULE, "frame %u: photo mode asked for (cheats menu)", skies_vi_frames());
    }
}

extern "C" void skies_photo_screenshot(void) { want_screenshot = true; }

/* --no-photo-mode, or the launcher's row off: the button and the keys do nothing. */
extern "C" void skies_photo_enable(int on) { enabled = on != 0; }

/* Read by cull_test_bounding_sphere (src/engine/render/chunk_cpu.c): while set, no model is
 * culled, so the tick's stream holds the whole scene. Set only while photo mode's tick is
 * being drawn. */
extern "C" int skies_photo_show_everything;
int skies_photo_show_everything;

/*
 * skies_photo_pad (port; photo mode).
 * Game: called from PADRead (src/sdk/pad.c) with controller 1 as the game would read it,
 *   after the dialogue log and before --record-pad writes it.
 * In: the controller.
 * Out: 1 while photo mode has the controller (from the combo until it is let go after
 *   closing): the caller then hands the game a released controller. Never for a scripted
 *   opening, which leaves the game's input as it was.
 * Side effects: L + R + Y, newly held, asks for photo mode (the next tick is drawn whole);
 *   SKIES_PHOTO's frames ask for it as well.
 * Confirmed: not yet run.
 */
extern "C" int skies_photo_pad(const PADStatus *pad) {
    unsigned int frame = skies_vi_frames();
    bool held;
    if (!enabled) {
        return 0;
    }
    if (frame == last_pad_frame) {
        return state != kOff;
    }
    last_pad_frame = frame;
    read_script();
    held = (pad->button & kCombo) == kCombo;
    if (state == kOff) {
        bool asked = held && !combo_was_held && !skies_cheat_menu_open();
        for (unsigned int at : script_frames) {
            asked |= at == frame;
        }
        for (unsigned int at : script_press) {
            asked |= at == frame;
        }
        combo_was_held = held;
        if (asked) {
            state = kArmed;
            tries = 0;
            scripted = false;
            for (unsigned int at : script_frames) {
                scripted |= at == frame;
            }
            skies_log(SKIES_LOG_INFO, MODULE, "frame %u: photo mode asked for%s", frame, scripted ? " (script)" : "");
            return scripted ? 0 : 1;
        }
        return 0;
    }
    combo_was_held = held;
    if (scripted) {
        return 0; /* a script takes nothing from the game, so the run plays as it would without it */
    }
    if (state == kDraining) {
        const bool released = pad->button == 0 && pad->stickX > -kStickDead && pad->stickX < kStickDead &&
                              pad->stickY > -kStickDead && pad->stickY < kStickDead &&
                              pad->triggerLeft <= kTriggerDead && pad->triggerRight <= kTriggerDead;
        if (released) {
            state = kOff;
            return 0;
        }
    }
    return 1;
}

/* Window events (src/host/vi.c): P opens (unless the player bound it) or closes photo mode, F12 saves the picture; while
 * holding, the photo keys and the mouse. */
extern "C" void skies_photo_event(const SDL_Event *event) {
    if (!enabled) {
        return;
    }
    if (event->type == SDL_EVENT_KEY_DOWN && !event->key.repeat) {
        SDL_Scancode code = event->key.scancode;
        if (code == SDL_SCANCODE_F12) {
            want_screenshot = true;
            return;
        }
        if (state == kHolding) {
            switch (code) {
            case SDL_SCANCODE_P:
            case SDL_SCANCODE_ESCAPE:
            case SDL_SCANCODE_AC_BACK: /* Android's back gesture or button */
                key_close = true;
                break;
            case SDL_SCANCODE_SPACE:
            case SDL_SCANCODE_RETURN:
                key_shoot = true;
                break;
            case SDL_SCANCODE_H:
                key_hide = true;
                break;
            case SDL_SCANCODE_R:
                key_reset = true;
                break;
            case SDL_SCANCODE_TAB:
                key_help = true;
                break;
            default:
                break;
            }
        } else if (code == SDL_SCANCODE_P && state == kOff && !skies_controls_key_bound(SDL_SCANCODE_P)) {
            /* P opens photo mode unless the player's keys give it to the pad (controls.h). */
            state = kArmed;
            tries = 0;
            scripted = false;
            skies_log(SKIES_LOG_INFO, MODULE, "frame %u: photo mode asked for (P)", skies_vi_frames());
        }
        return;
    }
    if (state != kHolding) {
        return;
    }
    if (event->type == SDL_EVENT_MOUSE_BUTTON_DOWN && event->button.button == SDL_BUTTON_RIGHT) {
        look_dragging = true;
        SDL_SetWindowRelativeMouseMode(aurora_get_window(), true);
    } else if (event->type == SDL_EVENT_MOUSE_BUTTON_UP && event->button.button == SDL_BUTTON_RIGHT) {
        look_dragging = false;
        SDL_SetWindowRelativeMouseMode(aurora_get_window(), false);
    } else if (event->type == SDL_EVENT_MOUSE_MOTION && look_dragging) {
        mouse_dx += event->motion.xrel;
        mouse_dy += event->motion.yrel;
    } else if (event->type == SDL_EVENT_MOUSE_WHEEL) {
        wheel += event->wheel.y;
    }
}

/* src/host/vi.c, as the frame after the button opens: the tick about to run is photo mode's,
 * drawn whole and kept. Returns 1 when it is. */
extern "C" int skies_photo_frame_opens(void) {
    if (state != kArmed) {
        return 0;
    }
    state = kCapturing;
    skies_frame_rate_photo_tick(1);
    skies_photo_show_everything = 1;
    return 1;
}

extern "C" int skies_photo_capturing(void) { return state == kCapturing; }

/* Whether a task with this callback draws the HUD: hide level 1's (stretch.cpp). */
extern "C" int skies_photo_hud_task(void *callback) { return listed(callback, kHudTasks, std::size(kHudTasks)); }

/*
 * skies_photo_hold (port; photo mode).
 * Game: none; called by VIWaitForRetrace (fn_8023E460, src/host/vi.c) after photo mode's
 *   tick has ended its frame and the frame's hooks have run.
 * In: whether the tick was kept for replays (its stream closed, nothing drawn outside it,
 *   no block it read freed and changed).
 * Out: nothing.
 * Side effects: when kept, holds the game: every display frame reads the controller, the
 *   keyboard and the mouse, moves the photo camera and replays the tick under it, saving a
 *   picture when asked, until photo mode is closed; then clears the camera. When not kept,
 *   tries again with the next tick, and after kTriesMax ticks gives up with a notice. Either
 *   way turns the view culling back on; vi.c then ends the tick's keeping
 *   (skies_frame_rate_photo_tick(0)).
 * Confirmed: not yet run.
 */
extern "C" void skies_photo_hold(int kept) {
    unsigned int frame = skies_vi_frames();
    if (state != kCapturing) {
        return;
    }
    skies_photo_show_everything = 0;
    if (!kept || !skies_frame_rate_replayable()) {
        if (++tries >= kTriesMax) {
            skies_log(SKIES_LOG_WARNING, MODULE, "frame %u: no tick could be kept in %d tries; photo mode gives up",
                      frame, kTriesMax);
            say("Photo mode can't open here");
            state = scripted ? kOff : kDraining;
        } else {
            state = kArmed;
        }
        return;
    }

    float view[12];
    game_far = 0.0f;
    have_view = skies_frame_rate_last_view(view, &game_far) != 0;
    if (have_view) {
        camera_from_view(view, camera);
    } else {
        memset(&camera, 0, sizeof(camera));
        camera.zoom = 1.0f;
    }
    start_camera = camera;
    {
        skies_log(SKIES_LOG_INFO, MODULE, "frame %u: photo mode holds (after %d tries)%s; eye %.1f %.1f %.1f, far %.0f",
                  frame, tries, have_view ? "" : ", no 3D view: the camera stays", camera.eye[0], camera.eye[1],
                  camera.eye[2], game_far);
    }
    state = kHolding;
    skies_mouse_hold(0); /* the pointer is free until the right button asks for it */
    hide_level = 0;
    hour = -1.0f;
    have_sky = have_view && skies_day_night_photo_open() != 0;
    mouse_dx = mouse_dy = wheel = 0.0f;
    key_shoot = key_hide = key_reset = key_help = key_close = false;

    /* The keyboard's pad bindings would move the stick under W A S D and the arrows. */
    uint32_t binding_count = 0;
    bool keyboard_pad = PADGetKeyButtonBindings(0, &binding_count) != nullptr;
    if (keyboard_pad) {
        PADSetKeyboardActive(0, FALSE);
    }

    bool audio = !scripted || script_audio;
    if (scripted) {
        if (script_glide > 0) {
            scripted_glide(frame);
        } else {
            scripted_shots(frame);
        }
        Uint64 until = SDL_GetTicksNS() + Uint64(script_hold * 1e9);
        while (SDL_GetTicksNS() < until) {
            skies_crash_heartbeat();
            skies_vi_poll_events();
            if (audio) {
                skies_interrupt_poll();
            }
            if (!present(nullptr)) {
                skies_log(SKIES_LOG_ERROR, MODULE, "frame %u: the replay failed during the hold", frame);
                break;
            }
        }
        if (script_hold > 0.0f) {
            skies_log(SKIES_LOG_INFO, MODULE, "frame %u: held %.0f s", frame, script_hold);
        }
        state = kOff;
    } else {
        uint16_t previous = PAD_TRIGGER_L | PAD_TRIGGER_R | PAD_BUTTON_Y; /* the combo that opened it */
        Uint64 last = SDL_GetTicksNS();
        const bool driven = !script_drive.empty();
        drive_step = drive_frames = drive_idle = 0;
        if (driven) {
            previous = 0; /* the script's first step presses what it says */
        }
        say("Photo mode", 1.5f);
        while (state == kHolding) {
            Uint64 now;
            float dt;
            skies_crash_heartbeat();
            if (!skies_vi_poll_events()) {
                SDL_Delay(10); /* minimized */
                last = SDL_GetTicksNS();
                continue;
            }
            skies_interrupt_poll(); /* the sound frames: the music plays on */
            now = SDL_GetTicksNS();
            dt = float(now - last) / 1e9f;
            dt = dt > 0.1f ? 0.1f : dt;
            if (driven) {
                dt = 1.0f / 60.0f; /* a scripted flight goes the same way on any machine */
            }
            last = now;
            steer(dt, previous);
            if (state != kHolding) {
                break;
            }
            std::string path;
            bool take = want_screenshot;
            if (take) {
                want_screenshot = false;
                path = screenshot_path();
                SDL_CreateDirectory(screenshot_folder().c_str());
            } else if (driven && !script_film.empty()) {
                char name[32];
                snprintf(name, sizeof(name), "/hold_%05u.png", film_frame++);
                SDL_CreateDirectory(script_film.c_str());
                path = script_film + name;
                take = true;
            }
            if (!present(take ? &path : nullptr)) {
                skies_log(SKIES_LOG_ERROR, MODULE, "frame %u: the replay failed; photo mode closes", frame);
                say("Photo mode closed (the scene could not be drawn again)");
                state = kDraining;
            }
            skies_vi_pace_held(now); /* a present waits for the display only with V-Sync */
        }
    }

    if (look_dragging) {
        look_dragging = false;
        SDL_SetWindowRelativeMouseMode(aurora_get_window(), false);
    }
    if (keyboard_pad) {
        PADSetKeyboardActive(0, TRUE);
    }
    skies_mouse_forget_click(); /* made in photo mode, not in the game */
    clear_camera();
    want_screenshot = false;
    skies_log(SKIES_LOG_INFO, MODULE, "frame %u: photo mode closes", frame);
}

/*
 * skies_photo_screenshot_point (port; F12).
 * Game: none; called by src/host/vi.c where a picture about to be shown has its scene drawn
 *   and no overlay yet (the end of a tick's frame shown as it is, and each --fps picture).
 * In: none.
 * Out: nothing.
 * Side effects: when F12 was pressed, saves that picture to <user folder>/Screenshots.
 * Confirmed: not yet run.
 */
extern "C" void skies_photo_screenshot_point(void) {
    if (!want_screenshot || state == kHolding) {
        return;
    }
    want_screenshot = false;
    SDL_CreateDirectory(screenshot_folder().c_str());
    shoot(screenshot_path());
}

/* Before a frame outside the hold is presented (src/host/vi.c): the notice of the last
 * saved picture. */
extern "C" void skies_photo_draw(void) {
    if (state != kHolding && !notice.empty() && SDL_GetTicksNS() < notice_until) {
        draw_overlay();
    }
}
