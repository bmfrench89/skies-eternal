/*
 * What faces the camera, for photo mode (docs/photo-mode.md). A port feature with no console
 * counterpart; nothing here runs except while photo mode's one tick is drawn.
 *
 * The game turns its flat pictures (flames, smoke, sparks, glows) toward its camera as it draws
 * them, in some thirty places and by several routes: the camera's angles added to a rotation,
 * copied into an object's, or put through a matrix and read back from it, or the angles from a
 * point to the camera's eye. What all of them come to is a position matrix whose z axis points at
 * the camera. So a task that asks for the camera's angles or its eye is noted
 * (skies_facing_taken), and each position matrix that task then loads is looked at: one whose
 * z axis (or, for a task that took the yaw alone, whose x axis) lies as the camera's does is of a
 * picture that was turned, and says so in the tick's GX stream (aurora_replay_facing) with its
 * origin, which the picture is turned about. (A picture modelled lying flat is stood up on the way,
 * a quarter turn less in pitch, so its y axis is the one that lies along the camera's.) Without
 * the note a wall that happens to stand square to a level camera would turn too.
 *
 * An object can be turned on top of a rotation of its own that the camera's angles don't undo (the
 * opening's cloud bank), so that none of its axes lies along the camera's. A function that turns a
 * matrix itself hands it over (skies_facing_turned), and a matrix loaded with the same axes is of
 * that object: only its place and size have changed since. Some models' vertices are taken to view
 * space by the game itself, which then loads the identity (the cloud bank's cards again): the first
 * identity loaded after a matrix was turned is that object's, and stands where the matrix put it.
 */

#include "../../host/platform.h"
#include "../../game/include/facing_hooks.h"

#include <stdbool.h>

#include <aurora/gfx.h>

#include <math.h>
#include <stddef.h>

int skies_facing_on;

/* The tasks that took the camera's angles or eye this tick, and what they took. */
enum { TASKS_MAX = 512, TURNED = 4 };
static struct {
    const void *task;
    const void *callback; /* for the log */
    int what;
    int faces;       /* matrices marked */
    float origin[3]; /* the nearest of them, in the view's space */
    struct {
        int what; /* SKIES_FACING_CAMERA or _UPRIGHT; 0 for none */
        float across[3], toward[3], origin[3];
    } turned[TURNED]; /* the last matrices turned for it */
    int turns;
    int turns_seen; /* those a loaded matrix has been taken for */
} takers[TASKS_MAX];
static int takers_count;
int skies_facing_log; /* SKIES_FPS=facing=2 */

/* The z axes of a turned picture and of the camera are this close (the cosine, a quarter of a
 * degree): the angles are 65536ths of a turn, and some are read back from a matrix. */
#define FACES 0.99999f

/*
 * skies_facing_tick (port; photo mode).
 * Game: src/features/graphics/frame_rate.c as photo mode's tick opens and closes.
 * In: 1 as it opens, 0 as it closes.
 * Out: nothing.
 * Side effects: turns the hooks on or off and forgets the last tick's takers; as it closes, with
 *   SKIES_FPS=facing=2, logs them and where the nearest picture each turned is.
 * Confirmed: read from code.
 */
void skies_facing_tick(int open) {
    for (int i = 0; skies_facing_on && !open && skies_facing_log && i < takers_count; i++) {
        skies_log(SKIES_LOG_INFO, "skies::photo",
                  "task %p callback %p took %d of the camera and turned %d pictures toward it; the nearest is %.1f "
                  "ahead, %.1f right, %.1f above",
                  takers[i].task, takers[i].callback, takers[i].what, takers[i].faces, -takers[i].origin[2], takers[i].origin[0],
                  takers[i].origin[1]);
    }
    skies_facing_on = open;
    takers_count = 0;
}

/*
 * skies_facing_taken (port; photo mode).
 * Game: the functions that hand out the camera's angles (camera_face_matrix_all and its
 *   neighbours, camera_angles_copy_masked, the sprite drawers that read live_camera) or its eye
 *   (battle_camera_copy_eye).
 * In: what was taken (SKIES_FACING_*).
 * Out: nothing.
 * Side effects: notes it for the running task.
 * Confirmed: read from code.
 */
void skies_facing_taken(int what) {
    const void *task = skies_frame_rate_current_task();
    if (!skies_facing_on) {
        return;
    }
    for (int i = takers_count - 1; i >= 0; i--) {
        if (takers[i].task == task) {
            takers[i].what |= what;
            return;
        }
    }
    if (takers_count < TASKS_MAX) {
        takers[takers_count].task = task;
        takers[takers_count].callback = task != NULL ? *(void *const *)task : NULL; /* SkiesTask's first word */
        takers[takers_count].what = what;
        takers[takers_count].faces = 0;
        takers[takers_count].turns = 0;
        takers[takers_count].turns_seen = 0;
        takers_count++;
    }
}

/* How the camera sees one axis of a position matrix (3x4 row major, model to view): the axis'
 * direction in view space. 0 when the matrix flattens it. */
static int axis_of(const float *matrix, int column, float axis[3]) {
    float length = sqrtf(matrix[column] * matrix[column] + matrix[column + 4] * matrix[column + 4] +
                         matrix[column + 8] * matrix[column + 8]);
    if (!(length > 0.0f)) {
        return 0;
    }
    for (int row = 0; row < 3; row++) {
        axis[row] = matrix[column + row * 4] / length;
    }
    return 1;
}

/*
 * skies_facing_turned (port; photo mode).
 * Game: the functions that turn a matrix by the camera's angles (camera_face_matrix_all, _y and
 *   camera_rotate_matrix_with_angles).
 * In: what they took; the matrix once turned (3x4 row major), the current one as a rule.
 * Out: nothing.
 * Side effects: as skies_facing_taken, and keeps the matrix's axes for the running task's next
 *   draws.
 * Confirmed: read from code.
 */
void skies_facing_turned(int what, const void *matrix) {
    const void *task = skies_frame_rate_current_task();
    skies_facing_taken(what);
    for (int i = takers_count - 1; i >= 0 && matrix != NULL; i--) {
        if (takers[i].task == task) {
            const int at = takers[i].turns % TURNED;
            if (axis_of(matrix, 0, takers[i].turned[at].across) && axis_of(matrix, 2, takers[i].turned[at].toward)) {
                const float *rows = matrix;
                for (int row = 0; row < 3; row++) {
                    takers[i].turned[at].origin[row] = rows[row * 4 + 3];
                }
                takers[i].turned[at].what = what;
                takers[i].turns++;
            }
            return;
        }
    }
}

/* How the replay turns what was turned by this. */
static AuroraReplayFacing facing_of(int what) {
    return what == SKIES_FACING_UPRIGHT ? AURORA_REPLAY_FACING_UPRIGHT : AURORA_REPLAY_FACING_CAMERA;
}

static int is_identity(const float *matrix) {
    for (int i = 0; i < 12; i++) {
        if (matrix[i] != (i % 5 == 0 ? 1.0f : 0.0f)) {
            return 0;
        }
    }
    return 1;
}

/* Along the same line, either way. */
static int along(const float *a, const float *b) {
    return fabsf(a[0] * b[0] + a[1] * b[1] + a[2] * b[2]) > FACES;
}

/*
 * skies_facing_matrix (port; photo mode).
 * Game: GXLoadPosMtxImm's adapter (fn_80252100, src/sdk/gx_draw.c), before the matrix is loaded.
 *   The engine makes a matrix the current one as it loads it (view.c).
 * In: the matrix (model to view, 3x4 row major).
 * Out: nothing.
 * Side effects: marks in the tick's GX stream whether what is drawn through it faces the camera
 *   and about which point (aurora_replay_facing).
 * Confirmed: read from code; the turn itself against 20,000 random cameras (the change it gives
 *   is the matrix the game would have made under the other camera, to rounding).
 */
void skies_facing_matrix(const float *matrix) {
    const void *task = skies_frame_rate_current_task();
    AuroraReplayFacing facing = AURORA_REPLAY_FACING_NONE;
    float origin[3] = {matrix[3], matrix[7], matrix[11]};
    const float away = sqrtf(origin[0] * origin[0] + origin[1] * origin[1] + origin[2] * origin[2]);
    float across[3], up[3], toward[3];
    int taker = takers_count - 1;
    int what;
    while (taker >= 0 && takers[taker].task != task) {
        taker--;
    }
    what = taker >= 0 ? takers[taker].what : 0;
    /* A matrix with its origin at the eye is of vertices already in view space. */
    if (what != 0 && takers[taker].turns > takers[taker].turns_seen && is_identity(matrix)) {
        const int last = (takers[taker].turns - 1) % TURNED;
        facing = facing_of(takers[taker].turned[last].what);
        for (int i = 0; i < 3; i++) {
            origin[i] = takers[taker].turned[last].origin[i];
        }
        takers[taker].turns_seen = takers[taker].turns;
    } else if (what != 0 && away > 0.001f && axis_of(matrix, 0, across) && axis_of(matrix, 2, toward)) {
        if ((what & SKIES_FACING_EYE) != 0 &&
            fabsf(toward[0] * origin[0] + toward[1] * origin[1] + toward[2] * origin[2]) > FACES * away) {
            facing = AURORA_REPLAY_FACING_EYE;
        } else if ((what & SKIES_FACING_CAMERA) != 0 && fabsf(toward[2]) > FACES) {
            facing = AURORA_REPLAY_FACING_CAMERA;
        } else if ((what & SKIES_FACING_LYING) != 0 && axis_of(matrix, 1, up) && fabsf(up[2]) > FACES) {
            facing = AURORA_REPLAY_FACING_CAMERA;
        } else if ((what & SKIES_FACING_UPRIGHT) != 0 && fabsf(across[0]) > FACES) {
            facing = AURORA_REPLAY_FACING_UPRIGHT;
        }
        for (int i = 0; facing == AURORA_REPLAY_FACING_NONE && i < takers[taker].turns && i < TURNED; i++) {
            if (along(across, takers[taker].turned[i].across) && along(toward, takers[taker].turned[i].toward)) {
                facing = facing_of(takers[taker].turned[i].what);
            }
        }
        if (facing != AURORA_REPLAY_FACING_NONE) {
            takers[taker].turns_seen = takers[taker].turns;
        }
    }
    if (facing != AURORA_REPLAY_FACING_NONE &&
        (takers[taker].faces++ == 0 || origin[2] > takers[taker].origin[2])) {
        for (int i = 0; i < 3; i++) {
            takers[taker].origin[i] = origin[i];
        }
    }
    aurora_replay_facing(facing, facing != AURORA_REPLAY_FACING_NONE ? origin : NULL);
}
