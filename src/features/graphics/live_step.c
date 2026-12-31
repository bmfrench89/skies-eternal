/*
 * The live step (SKIES_FPS=live=1 with --fps-lead; the development notes, "The next
 * tick, early"): between two ticks, the world map's ship and the camera behind it are shown
 * where the next tick would put them with the stick as it is now, rather than carried on
 * from the last two ticks.
 *
 * The game draws the ship, then moves it: when tick T has run, the ship already stands where
 * tick T+1 will draw it (its place 1; place 0 is where T drew it). Place 2, where T+2 will,
 * is worked out here by running the tick's own movement, field_ship_steering_step and the
 * flying camera, on the game's records with the pad as it is now, and putting every record
 * back. A picture a fraction f after the tick shows place 1 + f, so the ship is at the tick's
 * place 1 when the tick opens and at place 2, which is the next tick's place 1, when it ends.
 * The tick itself then runs from the records it left, as without the option: saves, replays
 * and the random stream are the same.
 *
 * On foot it is the same (player_ground_move_step and the two states beside it): he is drawn,
 * then the stick moves him. Place 2 runs his step and the floor test; the camera behind him goes
 * between the view this tick drew through and the next one's, both known.
 *
 * The leader of a live battle (--live-battles) the same way while the follow camera has the
 * view: the battle moves them and then draws them, so place 1 is where they were drawn, and
 * place 2 is asked of the battle, which makes the step without taking it
 * (skies_live_battle_ahead). The camera goes between the views of the last two ticks. What
 * hangs from the leader (a weapon, the shadow) is drawn by tasks of its own, which say so
 * when they take hold (skies_live_fighter_carries), and goes with them.
 *
 * What the prediction leaves out: the walls and solid volumes (their tests run the volumes'
 * own callbacks), so a ship that they moved this tick is carried on by the move it made;
 * the D-pad's change of view; scripts, which own the ship when they steer it (the tick is
 * then shown as --fps-lead shows it).
 *
 * Tunables of SKIES_FPS: live=0|1; liveahead=<0..1> how far ahead of the tick's own place the
 * ship goes, in ticks (default 1; at 0 the ship runs between the place drawn and the one the
 * tick left, with no prediction, and answers up to a tick later); livecheck=<ticks> logs every
 * this many ticks how far the prediction was from the place the next tick gave it;
 * livehand=<0..1> has a --replay-pad file with no samples between ticks give the next tick's
 * from there on (skies_pad_replay_hand); livelimbs=<0..1> carries the body's own motion (his
 * run, the propellers) that much further: 0 (the default) between the last two ticks, 1 past the
 * tick; livecamera=1 carries the camera on foot on by its last move, as far as he is ahead.
 */

#include "../savestate/save_state.h"
#include "../../host/platform.h"
#include "../../game/include/camera_state.h"
#include "../../game/include/field_actor.h"
#include "../../game/include/guest.h"
#include "../../game/include/live_camera.h"
#include "../../game/include/live_hooks.h"
#include "../../game/include/pad_record.h"
#include "../../game/include/task.h"
#include "../../game/include/vec3f.h"

#include <stdbool.h>

#include <aurora/gfx.h>

#include <math.h>
#include <stdint.h>
#include <string.h>

#define MODULE "skies::live"

int skies_live_step;

static float ahead = 1.0f;
static unsigned int check_every;

/* The game's records the movement writes (player_ship.c, field_camera.c, camera.c). */
extern Vec3f ship_barrier_normal;
extern float ship_barrier_distance;
extern unsigned char field_camera_state[];
extern LiveCamera live_camera;
extern unsigned char camera_current_request[]; /* 0x14 bytes: id, type, position, context, value */
extern unsigned char camera_active_request[];  /* 0x40 bytes; its roll is +0x28 */
extern unsigned char camera_request_position[];
extern unsigned char angle_undefined_flags[];
extern int worldmap_camera_view;
extern FieldActor *player_actor;
extern const Vec3f camera_up_vector;

/* What a step on foot writes besides the player's actor (player_change.c). */
extern float stick_history[];           /* 4 pairs */
extern int stick_history_cursor;
extern unsigned char floor_probe_accepted_samples[]; /* 3 points */
extern unsigned short floor_encounter_zone;

extern float player_stick_move_pitched(FieldActor *actor, Vec3f *previous);
extern int player_floor_test_dispatch(void *player);
extern void field_ship_steering_step(void *ship);
extern int angle_ease_toward(int target, int current, float step);
extern void worldmap_flying_camera(unsigned char *state);
extern void camera_state_update(void *state);
extern void rotation_turn_fixed_vector(void *out, const int *angles);
extern void render_matrix_set_identity(void *matrix);
extern void render_matrix_rotate_yxz(void *matrix, int x, int y, int z);
extern void render_matrix_rotate_zyx(void *matrix, int x, int y, int z);
extern SkiesTaskRoot task_scheduler_root;
extern void render_matrix_transform_direction(void *matrix, const void *in, void *out);

/* The flying camera's kind (field_camera_kind_updates), and where its state keeps the view it
 * asks for: the eye and the angles camera_submit_request is given. It looks at a point `over` the ship. */
enum { FLYING_CAMERA = 13, CAMERA_TRACKED = 0x0C, CAMERA_OVER = 0x30, CAMERA_EYE = 0x7C, CAMERA_ANGLES = 0x88 };
enum { ACTOR_POSE = 0x38, ACTOR_POSE_BEFORE = 0x104, POSE_BYTES = 0x24, FLOOR_RECORD_BYTES = 0x34 };
enum { STEERING_HEAD = 0x18, REQUEST_BYTES = 0x14, ACTIVE_BYTES = 0x40, ANGLE_FLAGS_BYTES = 12 };

/* A place and a turn: `turn`'s columns are the axes of the thing in the world. */
typedef struct {
    double at[3];
    float turn[3][3];
} Pose;

/* What this tick left, between skies_live_ship_drawn and the next tick. `ship` is the player's
 * actor: his ship on the world map, or on foot (`on_foot`) himself. */
static FieldActor *ship;
static int on_foot;
static int walked;     /* on foot: the stick moved him this tick (else he stood) */
static int predicting; /* the step that runs is predict's own */
static uint64_t ship_task;
static int camera_ahead; /* livecamera: on foot too the camera goes on by its last move, as far as he does */
static float limbs; /* livelimbs: how much further his own motion goes than between the last two ticks */
/* The tick that last drew his shadow (follower_place_beside_ship); its address names the shadow's body. */
static unsigned int shadow_tick;
static unsigned int drawn_tick, stepped_tick;
static int had_previous;
static Pose previous;    /* where the tick before drew the ship */
static Pose ships[3];    /* places 0, 1 and 2 */
static Pose cameras[3];  /* the cameras those are seen from */
static int ready;        /* places 0 and 1 are known: the pictures of this tick are live */
static int predicted;    /* place 2 is, for `pad` */
static int free_move;    /* no wall or volume moved the ship this tick */
static double wrap[3];   /* what the world map's edge added to the ship's place this tick */
static struct {
    short stick_x, stick_y, substick_y;
    unsigned short trigger_left, trigger_right;
} pad;
static float eased; /* how much of `ahead` is in use: it comes in over a few ticks */

/* A live battle's leader. Places as the ship's: 0 the tick before's, 1 this tick's, 2 the next's. */
enum { CARRIED_MAX = 64 };
#define FIGHTER_FAR 10.0  /* a step is 1.6 units: further than this the leader was put elsewhere */
#define FIGHT_VIEW_FAR 30.0 /* and the camera cut */
static struct {
    int slot;
    unsigned int tick;
    const SkiesTask *task;
    uint64_t serial;
    Pose places[3];
    int before;  /* place 0 is known, and is one step from place 1 */
    int drawn;   /* the tick the pictures are made from drew them */
    int asked;   /* place 2 was worked out, with `have` a sample of the controller, `pad` */
    int have;
    SkiesPadNow pad;
    int free;    /* the stick has them: place 2 is where it takes them, or place 1 when they stand */
} fighter = {.slot = -1};
/* The tasks that draw what hangs from a character, by the serials the scheduler gave them. */
static struct {
    const SkiesTask *task, *owner;
    uint64_t serial, owner_serial;
} carried[CARRIED_MAX];
static int carried_count;
static Pose fight_views[2];  /* the camera of the tick before and of this one */
static unsigned int fight_view_tick;
static int fight_ready;      /* 1: this tick's pictures are a live battle's; 2: both views are one move */

static unsigned int check_ticks, check_count, check_other_views;
static double check_sum, check_most, check_view_most;
static int check_have;
static double check_place[3], check_eye[3];
static double check_eye_sum, check_eye_most;

static void turn_of_matrix(Pose *pose, float matrix[4][4]) {
    static const Vec3f axes[3] = {{1.0f, 0.0f, 0.0f}, {0.0f, 1.0f, 0.0f}, {0.0f, 0.0f, 1.0f}};
    for (int c = 0; c < 3; c++) {
        Vec3f axis;
        render_matrix_transform_direction(matrix, &axes[c], &axis);
        pose->turn[0][c] = axis.x;
        pose->turn[1][c] = axis.y;
        pose->turn[2][c] = axis.z;
    }
}

static void pose_of_angles(Pose *pose, const Vec3f *at, int x, int y, int z) {
    float matrix[4][4];
    pose->at[0] = at->x;
    pose->at[1] = at->y;
    pose->at[2] = at->z;
    render_matrix_set_identity(matrix);
    render_matrix_rotate_yxz(matrix, x, y, z);
    turn_of_matrix(pose, matrix);
}

/* A battle character's: its angles are turned in the other order (battle_character_draw_and_advance). */
static void pose_of_fighter(Pose *pose, const float *at, const int *angles) {
    float matrix[4][4];
    for (int i = 0; i < 3; i++) {
        pose->at[i] = at[i];
    }
    render_matrix_set_identity(matrix);
    render_matrix_rotate_zyx(matrix, angles[0], angles[1], angles[2]);
    turn_of_matrix(pose, matrix);
}

static double distance(const Pose *a, const Pose *b) {
    double sum = 0.0;
    for (int i = 0; i < 3; i++) {
        double d = a->at[i] - b->at[i];
        sum += d * d;
    }
    return sqrt(sum);
}

static void cross(const float *a, const float *b, float *out) {
    out[0] = a[1] * b[2] - a[2] * b[1];
    out[1] = a[2] * b[0] - a[0] * b[2];
    out[2] = a[0] * b[1] - a[1] * b[0];
}

static int unit(float *v) {
    float length = sqrtf(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
    if (length < 1e-6f) {
        return 0;
    }
    v[0] /= length;
    v[1] /= length;
    v[2] /= length;
    return 1;
}

/* The camera at `eye` with the game's angles and roll, as camera_dispatch_and_update and
 * render_camera_look_through place it: columns right, up and back. 0 when it looks straight
 * up or down.
 * The game looks from the eye at a point one unit in front of it, in floats: some 8,000
 * units out, where the world map's edges are, that point falls on a grid 1/2048 wide, which
 * turns the view by up to a pixel sideways, another way every tick. The pictures between
 * ticks do without it; `rounded` keeps it, to compare with the view the tick drew. */
static int pose_of_camera(Pose *pose, const Vec3f *eye, const int *angles, int roll, int rounded) {
    Vec3f forward;
    float right[3], up[3], back[3];
    float world_up[3] = {camera_up_vector.x, camera_up_vector.y, camera_up_vector.z};
    float angle = 9.587378e-5f * (float)-(int)(unsigned short)roll;
    float c = cosf(angle), s = sinf(angle);
    rotation_turn_fixed_vector(&forward, angles);
    if (rounded) {
        const Vec3f target = {eye->x + forward.x, eye->y + forward.y, eye->z + forward.z};
        forward.x = target.x - eye->x;
        forward.y = target.y - eye->y;
        forward.z = target.z - eye->z;
    }
    back[0] = -forward.x;
    back[1] = -forward.y;
    back[2] = -forward.z;
    if (!unit(back)) {
        return 0;
    }
    cross(world_up, back, right);
    if (!unit(right)) {
        return 0;
    }
    cross(back, right, up);
    pose->at[0] = eye->x;
    pose->at[1] = eye->y;
    pose->at[2] = eye->z;
    for (int r = 0; r < 3; r++) {
        pose->turn[r][0] = c * right[r] - s * up[r];
        pose->turn[r][1] = s * right[r] + c * up[r];
        pose->turn[r][2] = back[r];
    }
    return 1;
}

static void to_quaternion(const float m[3][3], float *q) {
    float trace = m[0][0] + m[1][1] + m[2][2];
    if (trace > 0.0f) {
        float s = sqrtf(trace + 1.0f) * 2.0f;
        q[0] = 0.25f * s;
        q[1] = (m[2][1] - m[1][2]) / s;
        q[2] = (m[0][2] - m[2][0]) / s;
        q[3] = (m[1][0] - m[0][1]) / s;
    } else {
        int i = m[1][1] > m[0][0] ? 1 : 0;
        int j, k;
        float s;
        if (m[2][2] > m[i][i]) {
            i = 2;
        }
        j = (i + 1) % 3;
        k = (i + 2) % 3;
        s = sqrtf(m[i][i] - m[j][j] - m[k][k] + 1.0f) * 2.0f;
        q[0] = (m[k][j] - m[j][k]) / s;
        q[1 + i] = 0.25f * s;
        q[1 + j] = (m[j][i] + m[i][j]) / s;
        q[1 + k] = (m[k][i] + m[i][k]) / s;
    }
}

/* From a to b by t. A tick turns the ship and the camera by a few degrees, over which the
 * straight line between two rotations, made a rotation again, is even. */
static void blend_poses(const Pose *a, const Pose *b, double t, Pose *out) {
    float qa[4], qb[4], q[4];
    float dot = 0.0f, length = 0.0f;
    if (t <= 0.0) {
        *out = *a;
        return;
    }
    for (int i = 0; i < 3; i++) {
        out->at[i] = a->at[i] + (b->at[i] - a->at[i]) * t;
    }
    to_quaternion(a->turn, qa);
    to_quaternion(b->turn, qb);
    for (int i = 0; i < 4; i++) {
        dot += qa[i] * qb[i];
    }
    for (int i = 0; i < 4; i++) {
        q[i] = qa[i] * (1.0f - (float)t) + (dot < 0.0f ? -qb[i] : qb[i]) * (float)t;
        length += q[i] * q[i];
    }
    length = sqrtf(length);
    for (int i = 0; i < 4; i++) {
        q[i] /= length;
    }
    out->turn[0][0] = 1.0f - 2.0f * (q[2] * q[2] + q[3] * q[3]);
    out->turn[0][1] = 2.0f * (q[1] * q[2] - q[0] * q[3]);
    out->turn[0][2] = 2.0f * (q[1] * q[3] + q[0] * q[2]);
    out->turn[1][0] = 2.0f * (q[1] * q[2] + q[0] * q[3]);
    out->turn[1][1] = 1.0f - 2.0f * (q[1] * q[1] + q[3] * q[3]);
    out->turn[1][2] = 2.0f * (q[2] * q[3] - q[0] * q[1]);
    out->turn[2][0] = 2.0f * (q[1] * q[3] - q[0] * q[2]);
    out->turn[2][1] = 2.0f * (q[2] * q[3] + q[0] * q[1]);
    out->turn[2][2] = 1.0f - 2.0f * (q[1] * q[1] + q[2] * q[2]);
}

/* Model to world, 3x4 row major. */
static void model_matrix(const Pose *pose, float *out) {
    for (int r = 0; r < 3; r++) {
        for (int c = 0; c < 3; c++) {
            out[r * 4 + c] = pose->turn[r][c];
        }
        out[r * 4 + 3] = (float)pose->at[r];
    }
}

/* World to view, 3x4 row major. */
static void view_matrix(const Pose *pose, float *out) {
    for (int r = 0; r < 3; r++) {
        double along = 0.0;
        for (int c = 0; c < 3; c++) {
            out[r * 4 + c] = pose->turn[c][r];
            along += (double)pose->turn[c][r] * pose->at[c];
        }
        out[r * 4 + 3] = (float)-along;
    }
}

/* The camera a view (world to view, 3x4 row major) looks from. */
static void pose_of_view(Pose *pose, const float *view) {
    for (int r = 0; r < 3; r++) {
        pose->at[r] = 0.0;
        for (int c = 0; c < 3; c++) {
            pose->turn[r][c] = view[c * 4 + r];
            pose->at[r] -= (double)view[c * 4 + r] * view[c * 4 + 3];
        }
    }
}

static unsigned int tick_now(void) { return skies_vi_frames() + 1; }

/*
 * skies_live_tunable (port; SKIES_FPS, src/features/graphics/frame_rate.c).
 * Game: none.
 * In: a tunable's name and value.
 * Out: whether it is one of the live step's.
 * Side effects: sets it; live=1 also has aurora blend the camera apart from the scene
 *   (camera=1), which placing either needs.
 * Confirmed: read from code.
 */
int skies_live_tunable(const char *name, float value) {
    if (strcmp(name, "live") == 0) {
        skies_live_step = value != 0.0f;
        return aurora_replay_set_tunable("camera", skies_live_step ? 1.0f : 0.0f);
    }
    if (strcmp(name, "livehand") == 0) {
        skies_pad_replay_hand(value);
        return 1;
    }
    if (strcmp(name, "liveahead") == 0) {
        ahead = value < 0.0f ? 0.0f : value > 1.0f ? 1.0f : value;
        return 1;
    }
    if (strcmp(name, "livecamera") == 0) {
        camera_ahead = value != 0.0f;
        return 1;
    }
    if (strcmp(name, "livelimbs") == 0) {
        limbs = value < 0.0f ? 0.0f : value > 1.0f ? 1.0f : value;
        return 1;
    }
    if (strcmp(name, "livecheck") == 0) {
        check_every = (unsigned int)value;
        return 1;
    }
    return 0;
}

static void body_drawn(const FieldActor *actor, int foot) {
    unsigned int tick = tick_now();
    Pose now;
    pose_of_angles(&now, &actor->position, actor->angle_x_s32, actor->angle, actor->angle_z_s32);
    had_previous = actor == ship && drawn_tick + 1 == tick;
    if (had_previous) {
        previous = ships[0];
        for (int i = 0; i < 3; i++) {
            /* Across the world map's edge the two are not one move. */
            had_previous = had_previous && fabs(previous.at[i] - now.at[i]) < (foot ? 10.0 : 100.0);
        }
    }
    ships[0] = now;
    drawn_tick = tick;
    ship = (FieldActor *)actor;
    on_foot = foot;
    walked = 0;
    ship_task = (uint64_t)(uintptr_t)skies_frame_rate_current_task();
}

void skies_live_ship_drawn(const FieldActor *actor) { body_drawn(actor, 0); }

void skies_live_walker_drawn(const FieldActor *actor) { body_drawn(actor, 1); }

void skies_live_walker_stick(const FieldActor *actor) {
    if (!predicting && actor == ship && drawn_tick == tick_now()) {
        walked = 1;
    }
}

/* The shadow is a list drawn after the tasks: the list keeps the body it was recorded in
 * (skies_frame_rate_list_begin). */
void skies_live_walker_shadow(int drawing) {
    skies_frame_rate_body(drawing ? &shadow_tick : NULL);
    if (drawing) {
        shadow_tick = tick_now();
    }
}

/* The camera the next tick will look through, from what the camera task asked for: 0 when
 * something else than the field's camera has the view (on the world map, than the flying one). */
static int next_camera(Pose *out) {
    const unsigned char *state = field_camera_state;
    const int *request = (const int *)camera_current_request;
    if ((!on_foot && ((const SkiesCameraState *)state)->kind_00 != FLYING_CAMERA) || request[1] != 2 ||
        ((const GuestPtr *)camera_current_request)[2] != GUEST(state + CAMERA_EYE)) {
        return 0;
    }
    return pose_of_camera(out, (const Vec3f *)(state + CAMERA_EYE), (const int *)(state + CAMERA_ANGLES),
                          *(const int *)(camera_active_request + 0x28), 0);
}

/* The turn of a camera without roll that looks along `forward`: columns right, up and back. */
static int turn_toward(const float *forward, float out[3][3]) {
    const float world_up[3] = {camera_up_vector.x, camera_up_vector.y, camera_up_vector.z};
    float right[3], up[3], back[3] = {-forward[0], -forward[1], -forward[2]};
    if (!unit(back)) {
        return 0;
    }
    cross(world_up, back, right);
    if (!unit(right)) {
        return 0;
    }
    cross(back, right, up);
    for (int r = 0; r < 3; r++) {
        out[r][0] = right[r];
        out[r][1] = up[r];
        out[r][2] = back[r];
    }
    return 1;
}

/*
 * look_round: --mouse-camera's turn since the tick's own, for this picture: the eye goes round the ship by it
 * (mouse_camera.c's turn_about) and looks at the same point over the ship. The next tick's camera
 * (worldmap_flying_camera) starts from the same turn, so the picture is where that one will be.
 */
static void look_round(const Pose *body, float yaw, float pitch, Pose *camera) {
    const float *over = (const float *)(field_camera_state + CAMERA_OVER);
    float eye[3], forward[3], before[3][3], after[3][3], turned[3][3];
    float level, length, heading, height;
    for (int i = 0; i < 3; i++) {
        eye[i] = (float)(camera->at[i] - body->at[i]);
        forward[i] = over[i] - eye[i];
    }
    level = sqrtf(eye[0] * eye[0] + eye[2] * eye[2]);
    length = sqrtf(level * level + eye[1] * eye[1]);
    if (!turn_toward(forward, before)) {
        return;
    }
    heading = atan2f(eye[0], eye[2]) + yaw;
    height = atan2f(eye[1], level) - pitch;
    eye[0] = sinf(heading) * cosf(height) * length;
    eye[1] = sinf(height) * length;
    eye[2] = cosf(heading) * cosf(height) * length;
    for (int i = 0; i < 3; i++) {
        forward[i] = over[i] - eye[i];
    }
    if (!turn_toward(forward, after)) {
        return;
    }
    for (int r = 0; r < 3; r++) {
        for (int c = 0; c < 3; c++) {
            turned[r][c] = 0.0f;
            for (int k = 0; k < 3; k++) {
                /* after * before^-1 * the camera's own, which keeps its roll */
                for (int m = 0; m < 3; m++) {
                    turned[r][c] += after[r][k] * before[m][k] * camera->turn[m][c];
                }
            }
        }
    }
    memcpy(camera->turn, turned, sizeof(turned));
    for (int i = 0; i < 3; i++) {
        camera->at[i] = body->at[i] + eye[i];
    }
}

static void ship_pose(const FieldActor *actor, int z, Pose *out) {
    pose_of_angles(out, &actor->position, actor->angle_x_s32, actor->angle + actor->turn, z);
}

/* The ship's roll the next tick draws it with: actor_entry_table_update eases it toward the
 * steering's lean (its +0x14) before the draw. */
static int next_roll(const FieldActor *actor, int z) {
    return angle_ease_toward((int)((const float *)HOST(*(const GuestPtr *)((const char *)actor + 0x25C)))[5], z, 4.0f);
}

void skies_live_ship_stepped(FieldActor *actor, int freely) {
    if (actor != ship || drawn_tick != tick_now()) {
        return;
    }
    stepped_tick = drawn_tick;
    free_move = freely;
}

void skies_live_walker_stepped(FieldActor *actor, int freely) { skies_live_ship_stepped(actor, freely); }

/* Whether the last view the tick drew through, the one the replay moves its camera from, is the
 * ship's camera, placed at `eye` with `angles`. */
static int drew_through(const Vec3f *eye, const int *angles) {
    float view[12], wanted[12], far;
    double most = 0.0;
    Pose camera;
    if (!skies_frame_rate_last_view(view, &far) || !pose_of_camera(&camera, eye, angles, (int)live_camera.roll, 1)) {
        return 0;
    }
    view_matrix(&camera, wanted);
    for (int i = 0; i < 12; i++) {
        double d = fabs((double)view[i] - wanted[i]);
        most = d > most ? d : most;
    }
    if (most > 1.0) {
        check_other_views++;
        return 0;
    }
    check_view_most = most > check_view_most ? most : check_view_most;
    return 1;
}

/* Works out places 0 and 1 once the tick's tasks have run (the camera's after the ship's). */
static void tick_places(void) {
    Vec3f eye;
    int angles[3];
    ready = 0;
    predicted = 0;
    if (ship == NULL || drawn_tick != tick_now() || stepped_tick != drawn_tick || ship_task == 0 ||
        (const void *)player_actor != (const void *)ship ||
        /* The camera's task followed the ship to where this tick left it. */
        (!on_foot && memcmp(field_camera_state + CAMERA_TRACKED, &ship->position, sizeof(Vec3f)) != 0) || live_camera.mode != 2 ||
        live_camera.steps > 0 || live_camera.y_scale_3C != 0.0f || live_camera.x_scale != 0.0f) {
        return;
    }
    if (on_foot) {
        pose_of_angles(&ships[1], &ship->position, ship->angle_x_s32, ship->angle, ship->angle_z_s32);
    } else {
        ship_pose(ship, next_roll(ship, ship->angle_z_s32), &ships[1]);
    }
    if (!next_camera(&cameras[1])) {
        return;
    }
    eye = live_camera.position;
    angles[0] = (int)live_camera.rotation_x;
    angles[1] = live_camera.rotation_y_s32;
    angles[2] = (int)live_camera.rotation_z;
    if (!drew_through(&eye, angles) || !pose_of_camera(&cameras[0], &eye, angles, (int)live_camera.roll, 0)) {
        return;
    }
    /* Past the world map's edge the ship and its camera come back in at the other side: the
     * picture still shows the side the tick drew. */
    for (int i = 0; i < 3; i++) {
        double jump = ships[1].at[i] - ships[0].at[i];
        double size = i == 0 ? 16800.0 : 14400.0;
        wrap[i] = on_foot || i == 1 || fabs(jump) < 1000.0 ? 0.0 : jump > 0.0 ? size : -size;
        ships[1].at[i] -= wrap[i];
        cameras[1].at[i] -= wrap[i];
        if (fabs(ships[1].at[i] - ships[0].at[i]) > (on_foot ? 10.0 : 20.0) ||
            fabs(cameras[1].at[i] - cameras[0].at[i]) > (on_foot ? 20.0 : 60.0)) {
            return; /* put somewhere else, or another view */
        }
    }
    ready = 1;
}

/*
 * predict: the ship and its camera as the tick after next will draw them (place 2), with the
 * stick and triggers as `pad` holds them.
 *
 * Runs the tick's own movement on the game's records and puts back every record it writes:
 * the ship's actor, the head of its steering block, the barrier statics, the camera's state
 * and request, the angle flags. The volumes and floors are not asked (see above); the
 * barrier steering inside field_ship_steering_step asks the floors, which only reads.
 */
static void predict_ship(void) {
    static unsigned char kept_camera[sizeof(SkiesCameraState)];
    FieldActor kept_ship = *ship;
    PadRecord *stick = pad_record_table[5];
    PadRecord *triggers = pad_record_table[0];
    PadRecord kept_stick = *stick, kept_triggers = *triggers;
    unsigned char kept_steering[STEERING_HEAD], kept_request[REQUEST_BYTES], kept_active[ACTIVE_BYTES];
    unsigned char kept_position[sizeof(Vec3f)], kept_flags[ANGLE_FLAGS_BYTES];
    Vec3f kept_normal = ship_barrier_normal;
    float kept_distance = ship_barrier_distance;
    int kept_view = worldmap_camera_view;
    unsigned char *steering = HOST(*(const GuestPtr *)((const char *)ship + 0x25C));
    int roll = next_roll(ship, ship->angle_z_s32);

    memcpy(kept_camera, field_camera_state, sizeof(kept_camera));
    memcpy(kept_steering, steering, sizeof(kept_steering));
    memcpy(kept_request, camera_current_request, sizeof(kept_request));
    memcpy(kept_active, camera_active_request, sizeof(kept_active));
    memcpy(kept_position, camera_request_position, sizeof(kept_position));
    memcpy(kept_flags, angle_undefined_flags, sizeof(kept_flags));

    stick->stick_x = pad.stick_x;
    stick->stick_y = pad.stick_y;
    stick->pressed = 0; /* the D-pad's view is the tick's to change */
    triggers->substick_y = pad.substick_y;
    triggers->trigger_left = pad.trigger_left;
    triggers->trigger_right = pad.trigger_right;

    field_ship_steering_step(ship);
    if (!free_move) {
        /* A wall or a volume held or turned the ship: it goes on as it went. */
        ship->position.x = kept_ship.position.x + (float)(ships[1].at[0] - ships[0].at[0]);
        ship->position.y = kept_ship.position.y + (float)(ships[1].at[1] - ships[0].at[1]);
        ship->position.z = kept_ship.position.z + (float)(ships[1].at[2] - ships[0].at[2]);
    }
    ship_pose(ship, next_roll(ship, roll), &ships[2]);
    skies_mouse_camera_ahead(1);
    worldmap_flying_camera(field_camera_state);
    skies_mouse_camera_ahead(0);
    camera_state_update(field_camera_state);
    predicted = pose_of_camera(&cameras[2], (const Vec3f *)(field_camera_state + CAMERA_EYE),
                               (const int *)(field_camera_state + CAMERA_ANGLES),
                               *(const int *)(kept_active + 0x28), 0);
    for (int i = 0; i < 3; i++) {
        ships[2].at[i] -= wrap[i];
        cameras[2].at[i] -= wrap[i];
    }

    *ship = kept_ship;
    *stick = kept_stick;
    *triggers = kept_triggers;
    ship_barrier_normal = kept_normal;
    ship_barrier_distance = kept_distance;
    worldmap_camera_view = kept_view;
    memcpy(field_camera_state, kept_camera, sizeof(kept_camera));
    memcpy(steering, kept_steering, sizeof(kept_steering));
    memcpy(camera_current_request, kept_request, sizeof(kept_request));
    memcpy(camera_active_request, kept_active, sizeof(kept_active));
    memcpy(camera_request_position, kept_position, sizeof(kept_position));
    memcpy(angle_undefined_flags, kept_flags, sizeof(kept_flags));
}

/*
 * predict_walker: the same for the player on foot.
 *
 * Runs what a ground state runs between drawing him and testing the volumes
 * (player_ground_move_step): the pose remembered, the stick's step, the floor test, which
 * also slides him along an edge. The step turns by the camera the next tick looks through.
 * What it writes besides his actor (the stick's history, his floor record, the encounter zone
 * and the floor test's samples) is put back. A tick that a solid volume pushed him in is carried on
 * by the move it made; one that he stood in stands. The camera is carried on by its last move
 * (livecamera=1 and livecheck only: its own step probes the walls, which is not run here).
 */
static void predict_walker(void) {
    if (walked && free_move) {
        FieldActor kept = *ship;
        PadRecord *stick = pad_record_table[0];
        PadRecord kept_stick = *stick;
        unsigned char *floor = ship->collision != 0 ? HOST(ship->collision) : NULL;
        unsigned char kept_floor[FLOOR_RECORD_BYTES], kept_samples[3 * sizeof(Vec3f)], kept_flags[ANGLE_FLAGS_BYTES];
        float kept_history[8];
        const int kept_cursor = stick_history_cursor;
        const unsigned short kept_zone = floor_encounter_zone;
        const unsigned int kept_yaw = live_camera.rotation_y;
        Vec3f before = ship->target;

        if (floor == NULL) {
            return;
        }
        memcpy(kept_floor, floor, sizeof(kept_floor));
        memcpy(kept_samples, floor_probe_accepted_samples, sizeof(kept_samples));
        memcpy(kept_flags, angle_undefined_flags, sizeof(kept_flags));
        memcpy(kept_history, stick_history, sizeof(kept_history));

        stick->stick_x = pad.stick_x;
        stick->stick_y = pad.stick_y;
        live_camera.rotation_y = (unsigned int)((const int *)(field_camera_state + CAMERA_ANGLES))[1];
        memcpy((char *)ship + ACTOR_POSE_BEFORE, (const char *)ship + ACTOR_POSE, POSE_BYTES);
        predicting = 1;
        player_stick_move_pitched(ship, &before);
        player_floor_test_dispatch(ship);
        predicting = 0;
        pose_of_angles(&ships[2], &ship->position, ship->angle_x_s32, ship->angle, ship->angle_z_s32);

        *ship = kept;
        *stick = kept_stick;
        live_camera.rotation_y = kept_yaw;
        stick_history_cursor = kept_cursor;
        floor_encounter_zone = kept_zone;
        memcpy(floor, kept_floor, sizeof(kept_floor));
        memcpy(floor_probe_accepted_samples, kept_samples, sizeof(kept_samples));
        memcpy(angle_undefined_flags, kept_flags, sizeof(kept_flags));
        memcpy(stick_history, kept_history, sizeof(kept_history));
    } else {
        ships[2] = ships[1];
        for (int i = 0; walked && i < 3; i++) {
            ships[2].at[i] += ships[1].at[i] - ships[0].at[i];
        }
    }
    blend_poses(&cameras[0], &cameras[1], 2.0, &cameras[2]);
    predicted = 1;
}

static void predict(void) {
    if (on_foot) {
        predict_walker();
    } else {
        predict_ship();
    }
}

/* The stick and triggers now, or the tick's own when a recording, a script or a menu holds
 * the controller. 1 when they are not what place 2 was worked out with. */
static int read_pad(float past) {
    const PadRecord *stick = pad_record_table[5];
    const PadRecord *triggers = pad_record_table[0];
    SkiesPadNow now;
    __typeof__(pad) next;
    memset(&next, 0, sizeof(next));
    next.stick_x = stick->stick_x;
    next.stick_y = stick->stick_y;
    next.substick_y = triggers->substick_y;
    next.trigger_left = triggers->trigger_left;
    next.trigger_right = triggers->trigger_right;
    if (skies_pad_now(past, &now)) {
        next.stick_x = now.stick_x;
        next.stick_y = now.stick_y;
        next.substick_y = now.substick_y;
        next.trigger_left = now.trigger_left;
        next.trigger_right = now.trigger_right;
    }
    if (memcmp(&next, &pad, sizeof(pad)) == 0) {
        return 0;
    }
    pad = next;
    return 1;
}

/* ---- a live battle's leader ---- */

void skies_live_fighter_drawn(int slot, const float *at, const int *angles) {
    const unsigned int tick = tick_now();
    const SkiesTask *task = (const SkiesTask *)skies_frame_rate_current_task();
    Pose now;
    if (task == NULL || slot != skies_live_battle_followed() || (fighter.tick == tick && fighter.slot == slot)) {
        return;
    }
    pose_of_fighter(&now, at, angles);
    fighter.before = fighter.slot == slot && fighter.tick + 1 == tick && distance(&fighter.places[1], &now) < FIGHTER_FAR;
    if (check_every != 0 && fighter.before && fighter.asked && fighter.free) {
        const double off = distance(&fighter.places[2], &now);
        check_sum += off;
        check_most = off > check_most ? off : check_most;
        check_count++;
    }
    fighter.places[0] = fighter.places[1];
    fighter.places[1] = now;
    fighter.slot = slot;
    fighter.tick = tick;
    fighter.task = task;
    fighter.serial = task->serial;
    fighter.asked = 0;
}

void skies_live_fighter_carries(const void *character_task) {
    const SkiesTask *task = (const SkiesTask *)skies_frame_rate_current_task();
    const SkiesTask *owner = (const SkiesTask *)character_task;
    if (task == NULL || owner == NULL || task == owner) {
        return;
    }
    for (int i = 0; i < carried_count; i++) {
        if (carried[i].task == task) {
            carried[i].serial = task->serial;
            carried[i].owner = owner;
            carried[i].owner_serial = owner->serial;
            return;
        }
    }
    if (carried_count < CARRIED_MAX) {
        carried[carried_count].task = task;
        carried[carried_count].serial = task->serial;
        carried[carried_count].owner = owner;
        carried[carried_count++].owner_serial = owner->serial;
    }
}

/* Forgets the tasks that ended: a task's address is given to the next one, its serial is not. */
static void keep_carried(void) {
    int kept = 0;
    for (int i = 0; i < carried_count; i++) {
        const SkiesTask *task = task_scheduler_root.sentinel_10.next;
        while (task != NULL && task != carried[i].task) {
            task = task->next;
        }
        if (task != NULL && task->serial == carried[i].serial) {
            carried[kept++] = carried[i];
        }
    }
    carried_count = kept;
}

/* Once the tick's tasks have run: the two views, and whether the pictures are the battle's. */
static void fight_close(void) {
    float view[12], far;
    const unsigned int tick = tick_now();
    if (carried_count != 0) {
        keep_carried();
    }
    fight_ready = 0;
    fighter.drawn = fighter.tick == tick && fighter.slot == skies_live_battle_followed();
    if (skies_live_battle_followed() < 0 || !skies_frame_rate_last_view(view, &far)) {
        return;
    }
    fight_views[0] = fight_views[1];
    pose_of_view(&fight_views[1], view);
    fight_ready =
        fight_view_tick + 1 == tick && distance(&fight_views[0], &fight_views[1]) < FIGHT_VIEW_FAR ? 2 : 1;
    fight_view_tick = tick;
}

static void fight_ahead(float past) {
    SkiesPadNow now;
    const int have = skies_pad_now(past, &now);
    float at[3];
    int angles[3] = {0, 0, 0};
    if (fighter.asked && have == fighter.have && (!have || memcmp(&now, &fighter.pad, sizeof(now)) == 0)) {
        return;
    }
    fighter.asked = 1;
    fighter.have = have;
    if (have) {
        fighter.pad = now;
    }
    at[1] = (float)fighter.places[1].at[1];
    fighter.free = skies_live_battle_ahead(have ? &now : NULL, &at[0], &at[2], &angles[1]);
    fighter.places[2] = fighter.places[1];
    if (fighter.free == 2) {
        pose_of_fighter(&fighter.places[2], at, angles);
        if (distance(&fighter.places[1], &fighter.places[2]) > FIGHTER_FAR) {
            fighter.free = 0; /* the battle has them somewhere else than it drew them */
        }
    }
}

/* A picture `past` the tick: the camera between the last two ticks' views, the leader between the
 * place the tick drew and the next one's, and what hangs from them with them. */
static void fight_picture(float past) {
    float before[12], drawn[12], shown[12], view[12];
    Pose body, camera = fight_views[1];
    if (fight_ready == 2) {
        blend_poses(&fight_views[0], &fight_views[1], past, &camera);
    }
    view_matrix(&camera, view);
    aurora_replay_set_camera(view);
    if (!fighter.drawn) {
        return;
    }
    fight_ahead(past);
    if (!fighter.free) {
        return; /* they do something the stick has no part in: as the replay has them */
    }
    blend_poses(&fighter.places[1], &fighter.places[2], ahead * past, &body);
    if (fighter.before) {
        model_matrix(&fighter.places[0], before);
    }
    model_matrix(&fighter.places[1], drawn);
    model_matrix(&body, shown);
    aurora_replay_pose_task((uint64_t)(uintptr_t)fighter.task, fighter.before ? before : NULL, drawn, shown, past + limbs);
    for (int i = 0; i < carried_count; i++) {
        if (carried[i].owner == fighter.task && carried[i].owner_serial == fighter.serial) {
            aurora_replay_pose_task((uint64_t)(uintptr_t)carried[i].task, fighter.before ? before : NULL, drawn, shown,
                                    past + limbs);
        }
    }
}

static void check_tick(void) {
    if (check_every == 0) {
        return;
    }
    if (ready && check_have) {
        double off = 0.0;
        for (int i = 0; i < 3; i++) {
            double d = ships[1].at[i] - check_place[i];
            off += d * d;
        }
        off = sqrt(off);
        if (off < 1000.0) { /* not across the map's edge */
            check_sum += off;
            check_most = off > check_most ? off : check_most;
            check_count++;
            off = 0.0;
            for (int i = 0; i < 3; i++) {
                double d = cameras[1].at[i] - check_eye[i];
                off += d * d;
            }
            off = sqrt(off);
            check_eye_sum += off;
            check_eye_most = off > check_eye_most ? off : check_eye_most;
        }
    }
    check_have = 0;
    if (++check_ticks >= check_every) {
        skies_log(SKIES_LOG_INFO, MODULE,
                  "%u ticks: %u places predicted a tick before, %.4f units off on average, %.4f at most, their camera %.4f and %.4f; the tick's "
                  "own view is made again to within %.6f; %u ticks last drew through another view",
                  check_ticks, check_count, check_count != 0 ? check_sum / check_count : 0.0, check_most,
                  check_count != 0 ? check_eye_sum / check_count : 0.0, check_eye_most,
                  check_view_most, check_other_views);
        check_ticks = check_count = check_other_views = 0;
        check_sum = check_most = check_view_most = check_eye_sum = check_eye_most = 0.0;
    }
}

/*
 * skies_live_tick_close (port; SKIES_FPS=live=1).
 * Game: none; when the tick's stream is closed, before its pictures (frame_rate.c).
 * In: the ship as the tick drew it and left it, the camera's request.
 * Out: nothing.
 * Side effects: the two places the pictures start from, or none (the tick is then shown as
 *   --fps-lead shows it); how much of the lead is in use, which comes in over eight ticks so
 *   that the ship does not jump when the player takes it over.
 * Confirmed: read from code.
 */
void skies_live_tick_close(void) {
    if (!skies_live_step) {
        return;
    }
    fight_close();
    tick_places();
    if (ship != NULL && drawn_tick != tick_now()) {
        ship = NULL; /* not drawn this tick: its record may be gone */
    }
    if (!ready) {
        eased = 0.0f;
    } else if (on_foot && !walked) {
        eased = 1.0f; /* he stands: there is nothing to be ahead of */
    } else if (eased < 1.0f) {
        eased = eased + 0.125f > 1.0f ? 1.0f : eased + 0.125f;
    }
    check_tick();
}

/*
 * skies_live_picture (port; SKIES_FPS=live=1).
 * Game: none; before each picture made between ticks (skies_frame_rate_before_picture).
 * In: how far past the tick the picture is, in ticks (0 to 1).
 * Out: nothing.
 * Side effects: gives the picture its camera and the ship its place (aurora_replay_set_camera,
 *   aurora_replay_pose_task); no camera of its own when the tick is not live.
 * Confirmed: read from code.
 */
void skies_live_picture(float past) {
    float before[12], drawn[12], shown[12], view[12];
    double place;
    float motion;
    int from;
    float yaw, pitch;
    Pose body, camera;
    past = past < 0.0f ? 0.0f : past > 1.0f ? 1.0f : past;
    if (!skies_live_step) {
        return;
    }
    if (fight_ready) {
        fight_picture(past);
        return;
    }
    if (!ready) {
        aurora_replay_set_camera(NULL);
        return;
    }
    place = (double)(ahead * eased) + past;
    if (place > 1.0 && (read_pad(past) || !predicted)) {
        predict();
        if (predicted) {
            check_have = 1;
            for (int i = 0; i < 3; i++) {
                check_place[i] = ships[2].at[i] + wrap[i];
                check_eye[i] = cameras[2].at[i] + wrap[i];
            }
        }
    }
    if (place > 1.0 && !predicted) {
        place = 1.0;
    }
    from = place >= 1.0 ? 1 : 0;
    blend_poses(&ships[from], &ships[from + 1 > 2 ? 2 : from + 1], place - from, &body);
    if (on_foot && !camera_ahead) {
        /* The camera behind him goes from the view the tick drew through to the one the next will,
         * both known: it eases after him, so a guess at where it goes next showed as a step at every
         * tick while it swung round him, and its being a tick later than he is does not show. */
        blend_poses(&cameras[0], &cameras[1], past, &camera);
    } else {
        blend_poses(&cameras[from], &cameras[from + 1 > 2 ? 2 : from + 1], place - from, &camera);
    }
    if (!on_foot && skies_pad_mouse_between(past, &yaw, &pitch)) {
        const float radians = 3.14159265f / 32768.0f * eased;
        look_round(&body, yaw * radians, pitch * radians, &camera);
    }
    if (had_previous) {
        model_matrix(&previous, before);
    }
    model_matrix(&ships[0], drawn);
    model_matrix(&body, shown);
    view_matrix(&camera, view);
    /* His limbs, the propellers and the sails run between the last two ticks: a tick or two behind
     * the place, which nobody sees, where a pose carried on past the tick jolts at the next. */
    motion = past + (1.0f - eased) + limbs;
    aurora_replay_pose_task(ship_task, had_previous ? before : NULL, drawn, shown, motion);
    if (shadow_tick == drawn_tick) {
        /* It leans the way the light falls, however he turns: it moves with him and does not turn. */
        for (int i = 0; i < 9; i++) {
            float straight = i % 4 == 0 ? 1.0f : 0.0f;
            before[i / 3 * 4 + i % 3] = drawn[i / 3 * 4 + i % 3] = shown[i / 3 * 4 + i % 3] = straight;
        }
        aurora_replay_pose_task((uint64_t)(uintptr_t)&shadow_tick, had_previous ? before : NULL, drawn, shown, motion);
    }
    aurora_replay_set_camera(view);
}

/* Save states (src/features/savestate): after a load, the next tick follows none the pictures know. */
void skies_live_restart(void) {
    ship = NULL;
    drawn_tick = stepped_tick = shadow_tick = fight_view_tick = 0;
    had_previous = ready = predicted = fight_ready = carried_count = 0;
    eased = 0.0f;
    memset(&fighter, 0, sizeof(fighter));
    fighter.slot = -1;
}
