/*
 * The scene path (Skies Eternal 2.0: the development notes, decisions 0054 and 0059). On by
 * default, no console counterpart; SKIES_SCENE=0 draws as 1.x does.
 *
 * With it on, the engine's model draw functions stop drawing straight to the
 * graphics pipe. Each call game code makes (model_draw_with_staged_command,
 * model_draw_with_motions, model_draw_blended_motions, effect_draw_textured_strip, the
 * coloured 3D strips of primitives.c, a begin-to-end run of them as one, its one-call
 * coloured and textured strips and its sprite rectangles, the trees drawn with a motion by
 * motion_draw_tree_set2 and motion_draw_tree_with_shape, the object trees of
 * actor_draw_node_tree, and those of model_draw_posed_lit and model_draw_posed_plain)
 * becomes an item of the retained scene
 * (src/scene, Rust): what drew it (the task, the call site, the model), the view it was drawn
 * under, and a copy of the engine state the draw reads, in sections: its arguments and
 * vertices, the matrices, the lights, the fog and planes, the material and texture state,
 * and the draw context. The scene then hands the items back to be drawn: this file puts each
 * item's state back where the engine reads it, calls the same draw function with the scene
 * path held off, and puts back what it replaced.
 *
 * When an item is drawn (flush=):
 *   item   at once, inside the call it replaces: the picture and the game are today's by
 *          construction; measures the scene's size and what changes tick to tick
 *   gx     at the next graphics call anything else makes, at a task change, before the
 *          deferred lists are sorted, and at the frame's end: the draw order is today's,
 *          so the picture must be too; game code runs between the call and the draw
 *   task   at each task change, before the deferred lists and at the frame's end
 *   tick   only before the deferred lists and at the frame's end: the whole scene at once
 * The default is tick.
 *
 * For each piece of engine state, drawing an item counts a drift (the live value differed
 * from the item's copy, so the item had to carry it) and a leak (the draw changed it: a
 * later draw that does not carry it would read what this one left). After the draw, each
 * field of a drifted piece that had drifted gets its live value back; every other field
 * keeps what the draw left, as it would have without the scene.
 *
 * An item names its model by address, and game code writes to some models between draws: the
 * cloud floor is recoloured right after it is drawn (fld_cloud2_layer). Such code says so just
 * before it writes (skies_scene_edit_*, scene_hooks.h) and, while items wait, the bytes are
 * kept with the place in the tick. Before the items are drawn every write is undone, last
 * first, and each is done again as the items recorded before it have been drawn. Texture
 * coordinates need none of this: aurora reads those arrays when the frame drains, after the
 * last write, whenever they are drawn (src/sdk/gx_draw.c).
 *
 * With --fps, each item's draws are marked in the tick's stream as that item's, under the task
 * and the view it was recorded under (skies_frame_rate_item), and at the end of the tick the
 * scene says which item of the tick before each item is (skies_scene_pairs): the pictures
 * between two ticks then blend a thing's draws with its own, not with the likeliest others
 * (SKIES_FPS=items=0 leaves it to the likeliest).
 *
 * Draws no hook records go straight to the graphics pipe, so with task and tick one made
 * while items wait jumps ahead of them. The stats name them (who drew, in which task). Once
 * the tick's tasks and deferred lists are done (skies_scene_tasks_done), what the main loop
 * still draws (fades, the message window, text) lies over the scene, in its order: an item
 * recorded there is drawn at once whatever flush says.
 *
 * SKIES_SCENE=0 turns it off, SKIES_SCENE=1 is the default, and SKIES_SCENE="name=value,..."
 * changes these parts of it:
 *   flush=item|gx|task|tick   above (default tick)
 *   where=worldmap|field|all  which ticks record: the world map and the open-sky stages
 *                             (stage_is_open_sky, in the field), any field tick, or every
 *                             tick (the default)
 *   stats=<ticks>             logs the counts every this many recorded ticks, and at the end
 *                             of each stretch of recorded ticks (default 0: never)
 *   resend=0|1                the engine keeps what it last sent the GPU (the loaded matrix
 *                             and projection, the primitive preset, the texture, the applied
 *                             draw context and its fog) and sends only changes; an item drawn
 *                             later meets a GPU in another state than its copy says. The
 *                             scene always makes the engine forget the loaded matrix,
 *                             projection, preset and texture around an item whose state it
 *                             swapped; resend=1 also sends the fog, blend and depth test
 *                             before each item and after it (default 0)
 *   check=0|1                 hashes each model when it is recorded and again when it is
 *                             drawn, and logs those that changed in between: writes nobody
 *                             told the scene of (default 0; slow)
 *   margin=<percent>          with --fps, models this far outside the picture (percent of its
 *                             width and height, each side; default 10) are drawn too, so one
 *                             that comes into view moves between ticks from its first picture
 *   poses=0|1                 with --fps, draws each animated item once more, posed half way
 *                             between the last tick and this one, and takes the pictures
 *                             between the two through it (scene_pose.c; default 1)
 *   small=<percent>           with poses, leaves out the pose of an item no taller or wider on the
 *                             screen than this much of the picture's height, where the way a
 *                             limb goes shows in no pixel (default 5; 0 poses every one)
 *   turns=0|1                 with poses, checks each node a motion turns: counts and logs those whose
 *                             half-way rotation is not on the way from the last tick's to this one's
 *                             (scene_pose.c; default 0; slow)
 *   unseen=0|1|check          leaves out animated items that lie wholly out of sight, wherever their
 *                             motion has them (scene_reach.c; default 1). check draws them all the
 *                             same and logs where the ball they were judged by was too small
 *   pairs=<from>-<to>         with --fps, logs each item of those ticks (numbered as --capture
 *                             counts them) with the item of the tick before it is taken for
 *   without=<piece>           draws items without putting that piece of their state back
 *                             (the names in pieces[] below; may be given more than once), to
 *                             see what the piece is for
 */

/* dladdr (naming who draws outside the scene) needs it on glibc; before any system header. */
#if !defined(_WIN32) && !defined(_GNU_SOURCE)
#define _GNU_SOURCE
#endif

#include "../savestate/save_state.h"
#include "../../host/platform.h"
#include "../live_battle/slow_time.h"
#include "../../game/include/heap.h"
#include "../../game/include/render_state.h"
#include "../../game/include/render_drawer.h"
#include "../../game/include/render_light.h"
#include "../../game/include/draw_context.h"
#include "../../game/include/live_camera.h"
#include "../../game/include/main_mode.h"
#include "../../game/include/njobject.h"
#include "../../game/include/task.h"
#include "../../game/include/scene_hooks.h"
#include "../../game/include/look_hooks.h"

#if defined(SKIES_SCENE_RUST)
#include <stdbool.h>
#include <aurora/gfx.h>
#include <skies_scene.h>
#include "scene_pose.h"
#include "scene_reach.h"
#endif

#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#if !defined(_WIN32)
#include <dlfcn.h>
#endif

#define MODULE "skies::scene"

/* The engine's hooks test this (src/game/include/scene_hooks.h). */
int skies_scene_live;
float skies_scene_posing_step; /* then: the frames of its motion between the two */
void (*skies_scene_turned)(const void *node, const float *rotation); /* turns=1 */
int skies_scene_posing; /* an item is being drawn posed half way between two ticks (draw_pose) */

/* The draw functions the scene path takes calls of. */
extern void model_draw_with_staged_command(int kind, int handle);
extern void model_draw_with_motions(int kind, uint32_t handle, float amount, void *value0, void *value1);
extern void primitive_begin_coloured_strip_3d(int32_t enabled);
extern void primitive_draw_coloured_strip_3d(const void *vertices, int32_t count);
extern void primitive_end_coloured_strip_3d(void);
extern void effect_draw_textured_strip(void *resource, int index, void *entries, int32_t count, int32_t mode,
                                       int32_t flags);

extern void effect_draw_depth_textured_strip(void *resource, int index, void *entries, int32_t count, int32_t mode,
                                             int32_t flags);
extern void effect_draw_coloured_strip(void *entries, int32_t count, int32_t mode, int32_t flags);
extern void effect_draw_depth_coloured_strip(void *entries, int32_t count, int32_t mode, uint32_t flags);
extern void primitive_textured_strip_3d(const void *vertices, int32_t count, int32_t enabled);
extern void primitive_textured_strip_2d(const void *vertices, int32_t count, int32_t enabled);
extern void motion_draw_tree_set2(void *object_tree, void *motion, float value);
extern void motion_draw_tree_set3(void *object_tree, void *motion, float value);
extern void motion_draw_tree_with_shape(void *object_tree, void *motion, void *shape_motion, float value);
extern void model_draw_blended_motions(uint32_t kind, uint32_t handle, float value, void *values, void *pair);
extern void ninja_tree_draw_staged(int32_t x, int32_t y, int32_t z, int32_t selector, void *node);
extern void chunk_cpu_draw_tree_lit_bank1(void *object_tree);
extern void chunk_cpu_draw_tree_plain(void *object_tree);
extern void chunk_cpu_draw_tree_effect(void *object_tree);
extern void motion_set_callback_and_walk(void *object_tree, void *motion, void (*callback)(void), float value);
extern void motion_setup_linked_and_walk(void *object_tree, void *motion_link, void (*callback)(void), float value);
extern void render_matrix_push(void);
extern void render_matrix_copy_current_out(void *destination);
extern void render_matrix_pop(void);
extern void render_matrix_scale(void *matrix, float x, float y, float z);
extern void (*node_draw_hook)(void *node); /* what a motion's walk calls at each node (motion.c) */
extern void battle_motion_matrix_apply_for_handle(void *node); /* a battle's (slot_state.c) */
extern void primitive_coloured_strip_2d(const void *vertices, int32_t count, int32_t enabled);
extern void sprite_rect_begin(int32_t value);
extern void sprite_rect_draw(void *rect, float z);
extern int32_t sprite_rect_one_colour; /* the sprite rectangle's colours, and its blending switch */
extern uint32_t sprite_rect_second_colour;
extern uint32_t sprite_rect_colour;
extern void *sprite_rect_blend;

extern int model_chunk_skip_ninja_header(GuestPtr *handle);
extern void *model_chunk_skip_known_header(void *object);
extern void display_list_play_block(void *header);
extern void fn_8024DE18(void); /* GXInvalidateVtxCache */
extern int32_t deferred_list_recorded; /* a list was recorded since the arena's reset (deferred.c) */

/* The engine state they read (each declared where the engine defines its type). */
extern void *matrix_stack_top;
extern void *matrix_stack_base; /* the view */
extern int32_t loaded_position_matrix;
extern int32_t loaded_projection;
extern int32_t primitive_preset_current;
extern int32_t primitive_preset_enabled;
extern uint8_t fade_layer_current[]; /* the fade layer in force (fog_fade.c): its fog range and colour, 0x40 bytes */
extern uint32_t fog_off_color;        /* the colour fog_turn_off_twin gives GX */
extern int skies_cull_test_view_sphere(const void *center, float radius); /* chunk_cpu.c */
extern float model_projection[4][4]; /* the 3D projection matrix the planes make (view.c) */
extern float scene_diffuse_offset[];    /* the colour offset the draw context gives (chunk_cpu.c) */
extern void render_forget_loaded_state(void);
extern void fade_layer_apply_fog(void);
extern void fog_turn_off_twin(void);
extern int32_t stage_is_open_sky(void);
extern void render_set_depth_test(int32_t enabled, int32_t mode, int32_t update);
extern void render_set_blend_mode(int first, int second, int third, int fourth);
extern RenderState render_state_current;
extern DrawContext draw_context_stack[];
extern DrawContext draw_context_current;
extern int32_t draw_context_depth;
extern uint32_t chunk_draw_flags;
extern uint32_t forced_strip_keep_mask;
extern uint32_t forced_strip_set_mask;
extern int32_t field_fog_enabled;
extern float fog_near;
extern float fog_far;
extern float view_near;
extern float view_far;
extern void *skies_texture_list;
extern int model_lod_control_args[];
extern int32_t actor_draw_state_latched;
extern int32_t actor_draw_state;
extern int motion_angle_no_wrap;
extern int32_t model_draw_current_handle;
extern float deferred_model_script_vector[];
/* The simple light of each hardware drawer (chunk_gpu.c), which scene_light_give_record sets,
 * and the hardware light objects that simple_light1_set_direction and its twin write at once. */
typedef struct GXLightObj {
    uint32_t words[16];
} GXLightObj;
extern DrawerState simple_light1_drawer;
extern DrawerState simple_light2_drawer;
extern GXLightObj simple_light1_gx_light0, simple_light1_gx_light1;
extern GXLightObj simple_light2_gx_light0, simple_light2_gx_light1;
/* The scene's light records (scene_light.c), 0x28 bytes each. Record 2 is the ambient light
 * that chunk_draw_lighting_colours reads at the draw. */
extern uint8_t scene_lights[];
#define AMBIENT_RECORD 0x50
/* What callers set around a draw, that the draw reads and no graphics call shows. */
extern int32_t scene_render_flags;       /* the pass's flags (render_flags_set_word) */
extern int32_t scene_render_flags_extra; /* and the extra ones (render_flags_set_extra) */
extern int32_t deferred_depth_key_mode;  /* how a recorded list sorts */
extern uint8_t draw_alpha_threshold;     /* the cut-out threshold (deferred_set_alpha_threshold) */
extern int models_use_default_texture;
extern uint32_t material_blend_override;
extern int alpha_compare_0; /* the alpha test (material_set_draw_parameters), with alpha and without */
extern int alpha_compare_1;
extern int alpha_compare_op;
extern uint8_t alpha_ref_0;
extern uint8_t alpha_ref_1;
extern int alpha_compare_0_no_alpha;
extern int alpha_compare_1_no_alpha;
extern int alpha_compare_op_no_alpha;
extern uint8_t alpha_ref_0_no_alpha;
extern uint8_t alpha_ref_1_no_alpha;
extern void *z_compare_before_texture; /* where depth is compared (material_set_pointer) */
extern void *z_compare_before_texture_no_alpha;
extern LiveCamera live_camera;
extern int main_mode;
extern uint8_t party_route[]; /* +0x04: the route (0x63 is the world map) */

/* What the GPU holds of the fog, the depth mode and the blend: the adapters note each one
 * they send (src/host/platform.h), whether or not the scene path is on. */
typedef struct GxFog {
    int32_t type;
    float start, end, near_plane, far_plane;
    uint8_t colour[4];
} GxFog;
typedef struct GxZMode {
    int32_t compare, func, update;
} GxZMode;
typedef struct GxBlend {
    int32_t mode, source, destination, op;
} GxBlend;
typedef struct GxProjection {
    float matrix[16];
    int32_t type;
} GxProjection;
static GxFog gx_fog;
static float gx_dissolve; /* skies_scene_dissolve (real_clouds.cpp) */
static GxZMode gx_zmode;
static GxBlend gx_blend;
static GxProjection gx_projection;

/* The projection the GPU holds. The engine loads model_projection only through its
 * view_load_projection_* presets; a draw that runs under whatever is loaded (the route
 * objects' chunk models) reads this, not the engine's matrix. */
void skies_scene_note_projection(const float *matrix, int type) {
    memcpy(gx_projection.matrix, matrix, sizeof(gx_projection.matrix));
    gx_projection.type = type;
}

void skies_scene_note_fog(int type, float start, float end, float near_plane, float far_plane, const void *colour) {
    gx_fog.type = type;
    gx_fog.start = start;
    gx_fog.end = end;
    gx_fog.near_plane = near_plane;
    gx_fog.far_plane = far_plane;
    memcpy(gx_fog.colour, colour, 4);
}

void skies_scene_note_dissolve(float share) {
    gx_dissolve = share;
}

/* The projection and the fog the GPU holds, for a pass that draws in the scene's own place (fine_rocks.cpp): 0 when
 * the projection isn't a perspective one. Fog: its GXFogType, where it starts and ends, and its colour, 0 to 1. */
int skies_scene_view_now(float projection[16], float fog[6]) {
    memcpy(projection, gx_projection.matrix, sizeof(gx_projection.matrix));
    fog[0] = (float)gx_fog.type;
    fog[1] = gx_fog.start;
    fog[2] = gx_fog.end;
    for (int i = 0; i < 3; i++) {
        fog[3 + i] = (float)gx_fog.colour[i] / 255.0f;
    }
    return gx_projection.type == 0; /* GX_PERSPECTIVE */
}

void skies_scene_note_zmode(int compare, int func, int update) {
    gx_zmode.compare = compare;
    gx_zmode.func = func;
    gx_zmode.update = update;
}

void skies_scene_note_blend(int mode, int source, int destination, int op) {
    gx_blend.mode = mode;
    gx_blend.source = source;
    gx_blend.destination = destination;
    gx_blend.op = op;
}

/* Whether what is drawn now is added to the picture by its alpha (source alpha, one), as light is. */
int skies_scene_added_light(void) { return gx_blend.mode == 1 && gx_blend.source == 4 && gx_blend.destination == 1; }

#if defined(SKIES_SCENE_RUST)

enum { FLUSH_ITEM, FLUSH_GX, FLUSH_TASK, FLUSH_TICK };
enum { WHERE_WORLD_MAP, WHERE_FIELD, WHERE_ALL };
static const char *const flush_names[] = {"item", "gx", "task", "tick"};
static const char *const where_names[] = {"worldmap", "field", "all"};

static int enabled;
static int flush_mode = FLUSH_TICK;
static int where = WHERE_ALL;
static unsigned stats_every; /* stats= */
static int drawing;          /* inside the scene's own draw of an item */
static int tick_recording;   /* this tick records */
static int tasks_done;       /* the tick's tasks and deferred lists are done (skies_scene_tasks_done) */
static int at_once;          /* inside a span whose draws the scene leaves alone (skies_scene_at_once) */
static int in_turn;          /* inside a span whose draws the game reads back (skies_scene_in_turn) */
static void *current_task;   /* the task whose callback runs (skies_scene_task) */
static uint32_t current_view = 0xFFFFFFFFu;
/* The tick's views by the scene's index, for the replay (skies_frame_rate_item); one past the
 * end is drawn under the last one marked. */
enum { VIEWS_MAX = 256 };
static float views[VIEWS_MAX][12];
static unsigned tick_frame;  /* the open tick's number */
static float cull_margin = 0.1f; /* margin= */
float skies_scene_cull_margin; /* what cull_test_bounding_sphere adds to each side of the view this tick, a share of it */
static unsigned pairs_from, pairs_to; /* pairs=: the ticks whose pairs are logged */
static unsigned ticks_recorded;
static int resend;
static int last_tick_recorded;
static int tick_before_recorded; /* the tick before the open one was */
/* The tick's after-images of weapons and flames: a new one is left out of the pictures before the tick (pair_items). */
extern void battle_trail_copy_task(void *task);
enum { COPIES_MAX = 128 };
static uint32_t copy_items[COPIES_MAX];
static void *copy_tasks[COPIES_MAX];
static int copies;
/* The tick's pieces of weapon trails, each an item of its own, by its number in the trail: new ones grow out of the
 * place the trail began at in the tick before (pair_items). */
extern void battle_trail_ribbon_task(void *task);
enum { TRAIL_PIECES_MAX = 1024 };
static struct TrailPiece {
    uint64_t task;
    uint32_t item;
    unsigned int number;
} trail_pieces[TRAIL_PIECES_MAX];
static int trail_piece_count;
static int check_models;
static int true_poses = 1; /* poses= */
static float small_items = 0.05f; /* small= */
enum { UNSEEN_DRAWN, UNSEEN_LEFT_OUT, UNSEEN_CHECKED };
static int unseen_items = UNSEEN_LEFT_OUT; /* unseen= */
static uint32_t tick_items; /* items recorded in the open tick */

/* ---- the kinds of item ---- */

enum { KIND_MODEL, KIND_MOTIONS, KIND_STRIP, KIND_COLOURED, KIND_TEXTURED, KIND_TREE,
       KIND_BLENDED, KIND_NODES, KIND_CHUNKS, KIND_RECT, KIND_STAGED, KIND_COUNT };
static const char *const kind_names[KIND_COUNT] = {"model_draw_with_staged_command", "model_draw_with_motions",
                                                    "effect_draw_textured_strip", "primitive_coloured_strip_3d",
                                                    "primitive_textured_strip", "motion_draw_tree",
                                                    "model_draw_blended_motions", "ninja_tree_draw_staged",
                                                    "chunk_cpu_draw_tree", "sprite_rect_draw",
                                                    "scene_render_layered_pass"};

typedef struct ModelArgs {
    int32_t kind;
    uint32_t handle;
} ModelArgs;

typedef struct MotionArgs {
    int32_t kind;
    uint32_t handle;
    float amount;
    uint32_t pad;
    void *value0;
    void *value1;
} MotionArgs;

/* model_draw_blended_motions: its two records are on its caller's stack. */
typedef struct BlendedArgs {
    int32_t kind;
    uint32_t handle;
    float value;
    int32_t has_values, has_pair;
    uint32_t pad;
    uint32_t values[4]; /* two motions (guest addresses) and their frames */
    uint32_t pair[4];   /* two shape motions and their frames, as in values (SkiesNjMotionLink) */
} BlendedArgs;

/* An object tree whose models each turn to face the camera (camera_face_matrix_all), by the
 * live camera's angles as they were at the call: the camera's task may run after it. */
typedef struct NodesArgs {
    int32_t x, y, z;
    int32_t selector;
    uint32_t camera_x, camera_y, camera_roll;
    uint32_t pad;
    void *node;
} NodesArgs;

typedef struct ChunksArgs {
    void *tree;
    int32_t drawer; /* SKIES_SCENE_CHUNKS_* */
    uint32_t pad;
} ChunksArgs;

typedef struct StripArgs {
    void *resource;
    void *entries;
    int32_t index;
    int32_t count;
    int32_t mode;
    int32_t flags;
    uint8_t texture_set[8]; /* *resource: {entries, count}, which the draw selects */
    int32_t has_texture_set;
    int32_t form; /* SKIES_SCENE_STRIP_* */
} StripArgs;

/* A sprite rectangle, with the texture that was bound. */
typedef struct RectArgs {
    float rect[8]; /* left, top, right, bottom, then the texture's */
    float z;
    int32_t one_colour;
    uint32_t colour, second_colour;
    int32_t blend;
    uint32_t overlay; /* skies_scene_overlay, as TexturedArgs has it */
} RectArgs;

/* A run of coloured 3D strips, from its begin to its end, or one coloured strip on the screen. The item's record holds every
 * strip's vertices (COLOURED_VERTEX bytes each) and then each strip's count of them. */
typedef struct ColouredArgs {
    int32_t enabled;
    uint32_t strips;
    uint32_t vertices;
    int32_t space; /* 3, or 2 on the screen */
    uint32_t overlay; /* skies_scene_overlay, on the screen */
    uint32_t pad;
} ColouredArgs;
enum { COLOURED_VERTEX = 16 };

/* One textured strip, drawn with the texture that was bound; its vertices are the item's record. */
typedef struct TexturedArgs {
    int32_t space; /* 3 through the current matrix, 2 on the screen */
    int32_t count;
    int32_t enabled;
    uint32_t overlay; /* skies_scene_overlay (look_hooks.h) as its caller had it */
    int32_t picture; /* skies_widescreen_picture as its caller had it, on the screen */
} TexturedArgs;
enum { TEXTURED_VERTEX = 24, TEXTURED_MOST = 4096 };

typedef struct TreeArgs {
    void *tree;
    void *motion;
    void *shape;
    float value;
    int32_t drawer; /* SKIES_SCENE_TREE_* */
} TreeArgs;

/* A staged command. Its links are copied: battles keep them in a character's record, which the
 * motion's next step changes, or on the stack. */
typedef struct StagedArgs {
    SkiesSceneStaged staged; /* the two links null; the copies below stand in for them */
    int32_t has_link, has_shape_link;
    uint32_t link[4]; /* two motions (guest addresses) and their frames */
    uint32_t shape_link[4];
} StagedArgs;
enum { STAGED_MODELS = 0xF }; /* the commands that draw one chunk model, not a tree */

/* ---- the engine state an item carries, piece by piece ---- */

/* SkiesSceneSectionKind, for the build without the scene layer. */
enum {
    SECTION_ARGS = 0,
    SECTION_RECORD = 1,
    SECTION_MATRIX = 2,
    SECTION_LIGHTS = 3,
    SECTION_FOG = 4,
    SECTION_MATERIAL = 5,
    SECTION_CONTEXT = 6,
    SECTION_OTHER = 7,
    SECTION_KINDS = 8
};
static const char *const section_names[SECTION_KINDS] = {"args",     "record",   "matrix",  "lights",
                                                          "fog",      "material", "context", "other"};

typedef struct Piece {
    uint8_t section;
    const char *name;
    void *(*where)(void);
    uint32_t size;
    void (*send)(const void *value); /* a piece the GPU holds: sent through its adapter, not written */
} Piece;

static uint8_t no_texture_list[8];
static void *at_matrix(void) { return matrix_stack_top; }
static void *at_base(void) { return matrix_stack_base; }
static void *at_loaded_matrix(void) { return &loaded_position_matrix; }
static void *at_loaded_projection(void) { return &loaded_projection; }
static void *at_projection(void) { return &projection_state; }
static void *at_gx_fog(void) { return &gx_fog; }
static void *at_gx_dissolve(void) { return &gx_dissolve; }
static void *at_gx_zmode(void) { return &gx_zmode; }
static void *at_gx_blend(void) { return &gx_blend; }
static void *at_gx_projection(void) { return &gx_projection; }
typedef struct { uint8_t r, g, b, a; } Colour; /* GXColor, passed by value */
extern void fn_802517A8(int type, float start, float end, float near_plane, float far_plane, Colour colour);
extern void fn_80251B04(int compare, int func, int update);
extern void fn_80251A58(int mode, int source, int destination, int op);
extern void fn_802514C8(int first, int first_reference, int op, int second, int second_reference);
extern void fn_80251F8C(const void *matrix, int type);
static int sending; /* the state of an item goes in place or back: no 3D scene ends here (skies_scene_hold_passes) */
static void send_gx_projection(const void *value) {
    static GxProjection sent; /* the adapter keeps the pointer only for the call */
    memcpy(&sent, value, sizeof(sent));
    fn_80251F8C(sent.matrix, sent.type);
}
static void send_gx_fog(const void *value) {
    const GxFog *fog = (const GxFog *)value;
    Colour colour;
    memcpy(&colour, fog->colour, 4);
    fn_802517A8(fog->type, fog->start, fog->end, fog->near_plane, fog->far_plane, colour);
}
static void send_gx_dissolve(const void *value) {
    skies_scene_dissolve(*(const float *)value);
}
static void send_gx_zmode(const void *value) {
    const GxZMode *mode = (const GxZMode *)value;
    fn_80251B04(mode->compare, mode->func, mode->update);
}
static void send_gx_blend(const void *value) {
    const GxBlend *blend = (const GxBlend *)value;
    fn_80251A58(blend->mode, blend->source, blend->destination, blend->op);
}
static void *at_gx_texture(void) { return (void *)(uintptr_t)skies_gx_bound_texture(); }
static void *at_model_projection(void) { return model_projection; }
static void *at_diffuse_offset(void) { return scene_diffuse_offset; }
static void *at_fade_layer(void) { return fade_layer_current; }
static void *at_fog_off_colour(void) { return &fog_off_color; }
static void *at_preset(void) { return &primitive_preset_current; }
static void *at_preset_enabled(void) { return &primitive_preset_enabled; }
static void *at_frustum(void) { return &view_frustum; }
static void *at_bank1(void) { return &light_bank1; }
static void *at_bank2(void) { return &light_bank2; }
static void *at_simple1(void) { return &simple_light1_drawer; }
static void *at_simple2(void) { return &simple_light2_drawer; }
static void *at_simple1_object0(void) { return &simple_light1_gx_light0; }
static void *at_simple1_object1(void) { return &simple_light1_gx_light1; }
static void *at_simple2_object0(void) { return &simple_light2_gx_light0; }
static void *at_simple2_object1(void) { return &simple_light2_gx_light1; }
static void *at_scene_ambient(void) { return scene_lights + AMBIENT_RECORD; }
static void *at_fog_near(void) { return &fog_near; }
static void *at_fog_far(void) { return &fog_far; }
static void *at_fog_enabled(void) { return &field_fog_enabled; }
static void *at_view_near(void) { return &view_near; }
static void *at_view_far(void) { return &view_far; }
static void *at_texture_list(void) { return skies_texture_list != NULL ? skies_texture_list : no_texture_list; }
/* The render state, but for how a model's texture is sampled (its LOD controls, two gaps in the
 * record): only a draw sets those, for the texture it binds, and a draw that sets none (an
 * effect's strip) samples with what the model before it left. That model may be an item that
 * waits, so what an item would copy is not it. Drawn in their order the items hand it on
 * themselves (s35-sail, frame 12460: the sparks of a hit had a bias of -4 every other frame). */
enum {
    RENDER_DEPTH_BYTES = offsetof(RenderState, bias_clamp),
    RENDER_SCALE_AT = offsetof(RenderState, scale0C),
    RENDER_SCALE_BYTES = offsetof(RenderState, lod_bias) - RENDER_SCALE_AT,
    RENDER_REST_AT = offsetof(RenderState, filter),
    RENDER_REST_BYTES = sizeof(RenderState) - RENDER_REST_AT
};
static void *at_render_depth(void) { return &render_state_current; }
static void *at_render_scale(void) { return (uint8_t *)&render_state_current + RENDER_SCALE_AT; }
static void *at_render_state(void) { return (uint8_t *)&render_state_current + RENDER_REST_AT; }
static void *at_lod(void) { return model_lod_control_args; }
static void *at_latched(void) { return &actor_draw_state_latched; }
static void *at_draw_state(void) { return &actor_draw_state; }
static void *at_no_wrap(void) { return &motion_angle_no_wrap; }
static void *at_context_top(void) { return &draw_context_stack[draw_context_depth]; }
static void *at_context_applied(void) { return &draw_context_current; }
static void *at_chunk_flags(void) { return &chunk_draw_flags; }
static void *at_keep_mask(void) { return &forced_strip_keep_mask; }
static void *at_set_mask(void) { return &forced_strip_set_mask; }
static void *at_script_vector(void) { return deferred_model_script_vector; }
static void *at_current_handle(void) { return &model_draw_current_handle; }

static void *at_render_flags(void) { return &scene_render_flags; }
static void *at_render_flags_extra(void) { return &scene_render_flags_extra; }
static void *at_depth_key_mode(void) { return &deferred_depth_key_mode; }
static void *at_alpha_threshold(void) { return &draw_alpha_threshold; }
static void *at_default_texture(void) { return &models_use_default_texture; }
static void *at_blend_override(void) { return &material_blend_override; }
static void *at_compare_0(void) { return &alpha_compare_0; }
static void *at_compare_1(void) { return &alpha_compare_1; }
static void *at_compare_op(void) { return &alpha_compare_op; }
static void *at_ref_0(void) { return &alpha_ref_0; }
static void *at_ref_1(void) { return &alpha_ref_1; }
static void *at_compare_0_no_alpha(void) { return &alpha_compare_0_no_alpha; }
static void *at_compare_1_no_alpha(void) { return &alpha_compare_1_no_alpha; }
static void *at_compare_op_no_alpha(void) { return &alpha_compare_op_no_alpha; }
static void *at_ref_0_no_alpha(void) { return &alpha_ref_0_no_alpha; }
static void *at_ref_1_no_alpha(void) { return &alpha_ref_1_no_alpha; }
static void *at_sky_sheet(void) { return &skies_sky_sheet; }
static void *at_z_place(void) { return &z_compare_before_texture; }
static void *at_z_place_no_alpha(void) { return &z_compare_before_texture_no_alpha; }

static const Piece pieces[] = {
    {SECTION_MATRIX, "current matrix", at_matrix, 0x30, NULL},
    {SECTION_MATRIX, "view at the stack's base", at_base, 0x30, NULL},
    {SECTION_MATRIX, "matrix loaded flag", at_loaded_matrix, 4, NULL},
    {SECTION_MATRIX, "projection loaded flag", at_loaded_projection, 4, NULL},
    {SECTION_MATRIX, "projection", at_projection, sizeof(ProjectionState), NULL},
    {SECTION_MATRIX, "projection matrix", at_model_projection, 0x40, NULL},
    {SECTION_MATRIX, "GPU projection", at_gx_projection, sizeof(GxProjection), send_gx_projection},
    {SECTION_MATRIX, "frustum", at_frustum, sizeof(ClipState), NULL},
    {SECTION_LIGHTS, "light bank 1", at_bank1, sizeof(LightBank), NULL},
    {SECTION_LIGHTS, "light bank 2", at_bank2, sizeof(LightBank), NULL},
    {SECTION_LIGHTS, "simple light 1", at_simple1, offsetof(DrawerState, count), NULL},
    {SECTION_LIGHTS, "simple light 2", at_simple2, offsetof(DrawerState, count), NULL},
    {SECTION_LIGHTS, "simple light 1 object 0", at_simple1_object0, sizeof(GXLightObj), NULL},
    {SECTION_LIGHTS, "simple light 1 object 1", at_simple1_object1, sizeof(GXLightObj), NULL},
    {SECTION_LIGHTS, "simple light 2 object 0", at_simple2_object0, sizeof(GXLightObj), NULL},
    {SECTION_LIGHTS, "simple light 2 object 1", at_simple2_object1, sizeof(GXLightObj), NULL},
    {SECTION_LIGHTS, "scene ambient light", at_scene_ambient, 0x28, NULL},
    {SECTION_FOG, "fog near", at_fog_near, 4, NULL},
    {SECTION_FOG, "fog far", at_fog_far, 4, NULL},
    {SECTION_FOG, "field fog on", at_fog_enabled, 4, NULL},
    {SECTION_FOG, "view near", at_view_near, 4, NULL},
    {SECTION_FOG, "view far", at_view_far, 4, NULL},
    {SECTION_FOG, "fade layer", at_fade_layer, 0x40, NULL},
    {SECTION_FOG, "fog-off colour", at_fog_off_colour, 4, NULL},
    {SECTION_FOG, "GPU dissolve", at_gx_dissolve, 4, send_gx_dissolve},
    {SECTION_FOG, "GPU fog", at_gx_fog, sizeof(GxFog), send_gx_fog},
    {SECTION_MATERIAL, "texture list", at_texture_list, 8, NULL},
    {SECTION_MATERIAL, "render state (depth)", at_render_depth, RENDER_DEPTH_BYTES, NULL},
    {SECTION_MATERIAL, "render state (scale)", at_render_scale, RENDER_SCALE_BYTES, NULL},
    {SECTION_MATERIAL, "render state", at_render_state, RENDER_REST_BYTES, NULL},
    {SECTION_MATERIAL, "GPU depth mode", at_gx_zmode, sizeof(GxZMode), send_gx_zmode},
    {SECTION_MATERIAL, "GPU blend", at_gx_blend, sizeof(GxBlend), send_gx_blend},
    {SECTION_MATERIAL, "GPU texture", at_gx_texture, SKIES_GX_BOUND_TEXTURE_BYTES, skies_gx_bind_texture},
    {SECTION_MATERIAL, "primitive preset", at_preset, 4, NULL},
    {SECTION_MATERIAL, "primitive preset on", at_preset_enabled, 4, NULL},
    {SECTION_MATERIAL, "LOD controls", at_lod, 12, NULL},
    {SECTION_MATERIAL, "draw state latched", at_latched, 4, NULL},
    {SECTION_MATERIAL, "draw state", at_draw_state, 4, NULL},
    {SECTION_MATERIAL, "motion angle no-wrap", at_no_wrap, 4, NULL},
    {SECTION_MATERIAL, "alpha threshold", at_alpha_threshold, 1, NULL},
    {SECTION_MATERIAL, "default texture on", at_default_texture, 4, NULL},
    {SECTION_MATERIAL, "blend override", at_blend_override, 4, NULL},
    {SECTION_MATERIAL, "alpha compare 0", at_compare_0, 4, NULL},
    {SECTION_MATERIAL, "alpha compare 1", at_compare_1, 4, NULL},
    {SECTION_MATERIAL, "alpha compare op", at_compare_op, 4, NULL},
    {SECTION_MATERIAL, "alpha ref 0", at_ref_0, 1, NULL},
    {SECTION_MATERIAL, "alpha ref 1", at_ref_1, 1, NULL},
    {SECTION_MATERIAL, "alpha compare 0 (no alpha)", at_compare_0_no_alpha, 4, NULL},
    {SECTION_MATERIAL, "alpha compare 1 (no alpha)", at_compare_1_no_alpha, 4, NULL},
    {SECTION_MATERIAL, "alpha compare op (no alpha)", at_compare_op_no_alpha, 4, NULL},
    {SECTION_MATERIAL, "alpha ref 0 (no alpha)", at_ref_0_no_alpha, 1, NULL},
    {SECTION_MATERIAL, "alpha ref 1 (no alpha)", at_ref_1_no_alpha, 1, NULL},
    {SECTION_MATERIAL, "depth compare place", at_z_place, sizeof(void *), NULL},
    {SECTION_MATERIAL, "depth compare place (no alpha)", at_z_place_no_alpha, sizeof(void *), NULL},
    {SECTION_CONTEXT, "render flags", at_render_flags, 4, NULL},
    {SECTION_CONTEXT, "render flags extra", at_render_flags_extra, 4, NULL},
    {SECTION_CONTEXT, "depth key mode", at_depth_key_mode, 4, NULL},
    {SECTION_CONTEXT, "painted sky", at_sky_sheet, 4, NULL},
    {SECTION_CONTEXT, "context (stack top)", at_context_top, sizeof(DrawContext), NULL},
    {SECTION_CONTEXT, "context (applied)", at_context_applied, sizeof(DrawContext), NULL},
    {SECTION_CONTEXT, "chunk draw flags", at_chunk_flags, 4, NULL},
    {SECTION_CONTEXT, "forced strip keep mask", at_keep_mask, 4, NULL},
    {SECTION_CONTEXT, "forced strip set mask", at_set_mask, 4, NULL},
    {SECTION_CONTEXT, "deferred script vector", at_script_vector, 16, NULL},
    {SECTION_CONTEXT, "colour offset", at_diffuse_offset, 16, NULL},
    {SECTION_OTHER, "current model handle", at_current_handle, 4, NULL},
};
#define PIECES ((int)(sizeof(pieces) / sizeof(pieces[0])))

static int TEXTURE_LIST_PIECE = -1;

/* The 8 bytes of a selected texture list, which can have been on the stack of a caller that is gone: the engine leaves
 * it selected (render_texture_select_list) and only a draw with textures selects its own. Whatever is there then is
 * compared and never used, so AddressSanitizer builds are told to let the read pass, by hand since a memcpy or a
 * memcmp would report it. */
HEAP_UNSANITIZED static void read_texture_list(const void *list, uint8_t bytes[8]) {
    for (int i = 0; i < 8; i++) {
        bytes[i] = ((const uint8_t *)list)[i];
    }
}
static uint8_t piece_dropped[PIECES]; /* without=: not put back */
static unsigned section_size[SECTION_KINDS];
static unsigned piece_offset[PIECES];
static unsigned state_size;
static void *piece_home[PIECES]; /* where the engine keeps the piece; NULL for one that moves (home) */

static void *home(int i) { return piece_home[i] != NULL ? piece_home[i] : pieces[i].where(); }

/* Most pieces are one word, and every item compares them all. */
static int same(const void *a, const void *b, uint32_t size) {
    if (size == 4) {
        uint32_t x, y;
        memcpy(&x, a, 4);
        memcpy(&y, b, 4);
        return x == y;
    }
    return memcmp(a, b, size) == 0;
}

/* Counts since the last stats line. */
static unsigned long long piece_drift[PIECES], piece_leak[PIECES];
static unsigned long long kind_taken[KIND_COUNT], items_drawn, items_late, texture_list_null, matrices_copied, flushed_for_release;

static void layout_pieces(void) {
    unsigned offset[SECTION_KINDS] = {0};
    for (int i = 0; i < PIECES; i++) {
        if (pieces[i].where == at_texture_list) {
            TEXTURE_LIST_PIECE = i;
        }
        if (pieces[i].where != at_texture_list && pieces[i].where != at_matrix && pieces[i].where != at_base &&
            pieces[i].where != at_context_top && pieces[i].where != at_gx_texture) {
            piece_home[i] = pieces[i].where();
        }
        piece_offset[i] = offset[pieces[i].section];
        offset[pieces[i].section] += (pieces[i].size + 3u) & ~3u;
    }
    state_size = 0;
    for (int s = 0; s < SECTION_KINDS; s++) {
        section_size[s] = offset[s];
        state_size += offset[s];
    }
}

/* ---- the option ---- */

static void configure(void) {
    static int done;
    const char *setting;
    if (done) {
        return;
    }
    done = 1;
    setting = getenv("SKIES_SCENE");
    if (setting != NULL && strcmp(setting, "0") == 0) {
        return;
    }
    if (setting != NULL && *setting != '\0' && strcmp(setting, "1") != 0) {
        char copy[512];
        char *item;
        strncpy(copy, setting, sizeof(copy) - 1);
        copy[sizeof(copy) - 1] = '\0';
        for (item = strtok(copy, ","); item != NULL; item = strtok(NULL, ",")) {
            char *value = strchr(item, '=');
            int found = 0;
            if (value == NULL) {
                skies_log(SKIES_LOG_ERROR, MODULE, "SKIES_SCENE: %s has no value (name=value)", item);
                continue;
            }
            *value++ = '\0';
            if (strcmp(item, "flush") == 0) {
                for (int i = 0; i < 4; i++) {
                    if (strcmp(value, flush_names[i]) == 0) {
                        flush_mode = i;
                        found = 1;
                    }
                }
            } else if (strcmp(item, "where") == 0) {
                for (int i = 0; i < 3; i++) {
                    if (strcmp(value, where_names[i]) == 0) {
                        where = i;
                        found = 1;
                    }
                }
            } else if (strcmp(item, "resend") == 0) {
                resend = strcmp(value, "0") != 0;
                found = 1;
            } else if (strcmp(item, "check") == 0) {
                check_models = strcmp(value, "0") != 0;
                found = 1;
            } else if (strcmp(item, "poses") == 0) {
                true_poses = strcmp(value, "0") != 0;
                found = 1;
            } else if (strcmp(item, "turns") == 0) {
                skies_scene_turned = strcmp(value, "0") != 0 ? skies_pose_turned : NULL;
                found = 1;
            } else if (strcmp(item, "small") == 0) {
                small_items = (float)atof(value) / 100.0f;
                found = 1;
            } else if (strcmp(item, "unseen") == 0) {
                unseen_items = strcmp(value, "check") == 0 ? UNSEEN_CHECKED
                               : strcmp(value, "0") != 0   ? UNSEEN_LEFT_OUT
                                                           : UNSEEN_DRAWN;
                found = 1;
            } else if (strcmp(item, "without") == 0) {
                for (int i = 0; i < PIECES; i++) {
                    if (strcmp(value, pieces[i].name) == 0) {
                        piece_dropped[i] = 1;
                        found = 1;
                    }
                }
            } else if (strcmp(item, "margin") == 0) {
                char *end;
                float percent = strtof(value, &end);
                if (end != value && *end == '\0' && percent >= 0.0f && percent <= 100.0f) {
                    cull_margin = percent / 100.0f;
                    found = 1;
                }
            } else if (strcmp(item, "pairs") == 0) {
                found = sscanf(value, "%u-%u", &pairs_from, &pairs_to) == 2;
            } else if (strcmp(item, "stats") == 0) {
                stats_every = (unsigned)strtoul(value, NULL, 10);
                found = 1;
            }
            if (!found) {
                skies_log(SKIES_LOG_ERROR, MODULE, "SKIES_SCENE: unknown %s=%s", item, value);
            }
        }
    }
    layout_pieces();
    enabled = 1;
    skies_log(SKIES_LOG_INFO, MODULE,
              "scene path on: flush=%s, where=%s, resend=%d; an item carries %u bytes of engine state "
              "(matrix %u, lights %u, fog %u, material %u, context %u, other %u) besides its arguments",
              flush_names[flush_mode], where_names[where], resend, state_size, section_size[SECTION_MATRIX],
              section_size[SECTION_LIGHTS], section_size[SECTION_FOG], section_size[SECTION_MATERIAL],
              section_size[SECTION_CONTEXT], section_size[SECTION_OTHER]);
}

/* ---- recording ---- */

static int records_here(void) {
    switch (where) {
    case WHERE_ALL:
        return 1;
    case WHERE_FIELD:
        return main_mode == MAIN_MODE_FIELD;
    default:
        /* The world map and the open-sky stages (122a, 125a/b/d, 127a/b), as the sky
         * dome and the fog changer test them: s35-sail sails on 122a. */
        return main_mode == MAIN_MODE_FIELD && stage_is_open_sky() != 0;
    }
}

static void draw_item(const SkiesSceneItem *item, void *user);

/* ---- writes to models while items wait ---- */

/* One write: where, and the bytes that are not in place (the old ones until the writes are
 * undone, then the new ones until it is done again). */
typedef struct Edit {
    uint8_t *at;
    uint32_t size;
    uint32_t items;  /* items recorded before it: they are drawn without it */
    uint32_t offset; /* its bytes in edit_bytes */
} Edit;
static Edit *edits;
static uint32_t edit_count, edit_room, edits_done; /* edits_done: how many are in place while drawing */
static uint8_t *edit_bytes;
static size_t edit_bytes_used, edit_bytes_room;
static unsigned long long edits_kept, edits_kept_bytes;

static void swap_edit(const Edit *edit) {
    uint8_t *other = edit_bytes + edit->offset;
    for (uint32_t i = 0; i < edit->size; i++) {
        uint8_t byte = edit->at[i];
        edit->at[i] = other[i];
        other[i] = byte;
    }
}

/* Does the writes made before item `items` was recorded. */
static void redo_edits(uint32_t items) {
    while (edits_done < edit_count && edits[edits_done].items <= items) {
        swap_edit(&edits[edits_done++]);
    }
}

/* Takes back the writes that are in place, last first, so that items are drawn from the first one's models on again. */
static void undo_edits(void) {
    while (edits_done > 0) {
        swap_edit(&edits[--edits_done]);
    }
}

void skies_scene_edit(void *at, unsigned int size) {
    if (drawing || !tick_recording || size == 0 || skies_scene_pending() == 0) {
        return;
    }
    /* Written before with no item recorded since: the bytes kept then are the ones to keep. */
    for (uint32_t i = edit_count; i > 0 && edits[i - 1].items == tick_items; i--) {
        if (edits[i - 1].at == at && edits[i - 1].size == size) {
            return;
        }
    }
    if (edit_count == edit_room) {
        uint32_t room = edit_room != 0 ? edit_room * 2 : 256;
        Edit *grown = (Edit *)realloc(edits, room * sizeof(Edit));
        if (grown == NULL) {
            return;
        }
        edits = grown;
        edit_room = room;
    }
    if (edit_bytes_used + size > edit_bytes_room) {
        size_t room = (edit_bytes_used + size) * 2;
        uint8_t *grown = (uint8_t *)realloc(edit_bytes, room);
        if (grown == NULL) {
            return;
        }
        edit_bytes = grown;
        edit_bytes_room = room;
    }
    edits[edit_count++] = (Edit){(uint8_t *)at, size, tick_items, (uint32_t)edit_bytes_used};
    memcpy(edit_bytes + edit_bytes_used, at, size);
    edit_bytes_used += size;
    edits_kept++;
    edits_kept_bytes += size;
}

/* The bytes of a chunk model's vertex list, its end marker included: each chunk is a header
 * word (the kind, 0xFF the end; the size in words above it) and that many words. */
static uint32_t vertex_list_size(const uint32_t *list) {
    const uint32_t *at = list;
    while ((*at & 0xFF) != 0xFF) {
        at += (*at >> 16) + 1;
    }
    return (uint32_t)((const uint8_t *)(at + 1) - (const uint8_t *)list);
}

void skies_scene_edit_vertices(void *list) { skies_scene_edit(list, vertex_list_size((const uint32_t *)list)); }

static size_t strip_list_size(const int16_t *list);

void skies_scene_edit_strips(void *list) {
    if (skies_scene_pending() != 0) {
        skies_scene_edit(list, (unsigned int)strip_list_size((const int16_t *)list));
    }
}

/* The strips of every model of a tree: those the texture coordinate walks reach (texcoord.c),
 * which pass by a node with flag 8 and the children of one with 0x10. */
void skies_scene_edit_tree_strips(void *tree) {
    if (skies_scene_pending() == 0) {
        return;
    }
    for (NjObject *node = (NjObject *)tree; node != NULL; node = (NjObject *)HOST(node->next)) {
        if (node->model != 0 && (node->flags & 0x8) == 0) {
            const NjChunkModel *model = (const NjChunkModel *)HOST(node->model);
            if (model->plist != 0) {
                skies_scene_edit_strips(HOST(model->plist));
            }
        }
        if (node->child != 0 && (node->flags & 0x10) == 0) {
            skies_scene_edit_tree_strips(HOST(node->child));
        }
    }
}

void skies_scene_edit_positions(void *tree) {
    for (NjObject *node = (NjObject *)tree; node != NULL; node = (NjObject *)HOST(node->next)) {
        skies_scene_edit(node->pos, sizeof(node->pos));
        if (node->child != 0) {
            skies_scene_edit_positions(HOST(node->child));
        }
    }
}

/* ---- check=1: has a model changed between its record and its draw? ---- */

enum { PART_NODES, PART_VERTICES, PART_STRIPS, PART_TEXTURES, PART_COUNT };
static const char *const part_names[PART_COUNT] = {"nodes", "vertices", "strips", "texture list"};
typedef struct ModelHash {
    uint64_t part[PART_COUNT];
} ModelHash;
static ModelHash *item_hashes; /* by the item's place in its tick */
static uint32_t item_hash_room;
static unsigned long long models_checked, models_changed[PART_COUNT];

static uint64_t hash_bytes(uint64_t hash, const void *bytes, size_t size) {
    const uint8_t *at = (const uint8_t *)bytes;
    for (size_t i = 0; i < size; i++) {
        hash = (hash ^ at[i]) * 0x100000001B3ull;
    }
    return hash;
}

/* The bytes of a strip list, its end marker included (as chunk_scan.c steps over one). */
static size_t strip_list_size(const int16_t *list) {
    const int16_t *at = list;
    int16_t word;
    while ((word = *at++) != 0xFF) {
        const int op = word & 0xFF;
        if (op < 8) {
            continue;
        } else if (op < 0x10) {
            at++;
            if ((*at & 0x18) != 0) {
                at += 8;
            }
        } else if (op < 0x40) {
            at += *at + 1;
        } else {
            at += *(const uint16_t *)at + 1;
        }
    }
    return (size_t)((const uint8_t *)at - (const uint8_t *)list);
}

static void hash_chunk_model(const NjChunkModel *model, ModelHash *hash) {
    if (model->vlist != 0) {
        const uint32_t *list = (const uint32_t *)HOST(model->vlist);
        hash->part[PART_VERTICES] = hash_bytes(hash->part[PART_VERTICES], list, vertex_list_size(list));
    }
    if (model->plist != 0) {
        const int16_t *list = (const int16_t *)HOST(model->plist);
        hash->part[PART_STRIPS] = hash_bytes(hash->part[PART_STRIPS], list, strip_list_size(list));
    }
}

static void hash_tree(const NjObject *node, ModelHash *hash) {
    for (; node != NULL; node = (const NjObject *)HOST(node->next)) {
        uint32_t flags = node->flags & 0xFFF; /* above are the scans' own (chunk_scan.c) */
        hash->part[PART_NODES] = hash_bytes(hash->part[PART_NODES], &flags, 4);
        hash->part[PART_NODES] = hash_bytes(hash->part[PART_NODES], node->pos, 0x24);
        if (node->model != 0) {
            hash_chunk_model((const NjChunkModel *)HOST(node->model), hash);
        }
        if (node->child != 0) {
            hash_tree((const NjObject *)HOST(node->child), hash);
        }
    }
}

/* What an item draws a model from: the root of its tree, or one chunk model, or neither (a
 * strip). */
typedef struct Drawn {
    const NjObject *tree;
    const NjChunkModel *model;
} Drawn;

static Drawn drawn_from_handle(uint32_t handle) {
    Drawn drawn = {NULL, NULL};
    GuestPtr tree = handle;
    model_chunk_skip_ninja_header(&tree);
    if (tree != 0) {
        drawn.tree = (const NjObject *)HOST(tree);
    }
    return drawn;
}

static Drawn drawn_by(int kind, const void *args) {
    Drawn drawn = {NULL, NULL};
    switch (kind) {
    case KIND_MODEL:
        return drawn_from_handle(((const ModelArgs *)args)->handle);
    case KIND_MOTIONS:
        return drawn_from_handle(((const MotionArgs *)args)->handle);
    case KIND_BLENDED:
        return drawn_from_handle(((const BlendedArgs *)args)->handle);
    case KIND_TREE:
        drawn.tree = (const NjObject *)((const TreeArgs *)args)->tree;
        break;
    case KIND_NODES:
        drawn.tree = (const NjObject *)((const NodesArgs *)args)->node;
        break;
    case KIND_CHUNKS:
        drawn.tree = (const NjObject *)((const ChunksArgs *)args)->tree;
        break;
    case KIND_STAGED: {
        const SkiesSceneStaged *staged = &((const StagedArgs *)args)->staged;
        if ((staged->command & STAGED_MODELS) != 0) {
            drawn.model = (const NjChunkModel *)staged->chunk_model;
        } else {
            drawn.tree = (const NjObject *)staged->object_tree;
        }
        break;
    }
    default:
        break;
    }
    return drawn;
}

/* The model's hash, with the texture list in force ({entries, count}, 12 bytes an entry). */
static ModelHash hash_model(Drawn drawn, const void *texture_list) {
    ModelHash hash;
    for (int i = 0; i < PART_COUNT; i++) {
        hash.part[i] = 0xCBF29CE484222325ull;
    }
    if (drawn.tree != NULL) {
        hash_tree(drawn.tree, &hash);
    }
    if (drawn.model != NULL) {
        hash_chunk_model(drawn.model, &hash);
    }
    if (texture_list != NULL) {
        uint32_t words[2];
        memcpy(words, texture_list, sizeof(words));
        /* A draw may leave the engine's list pointing into a returned caller's stack: whatever lies
         * there is no list, so only names in the game's memory count. */
        if (words[1] < 0x1000 && words[0] - SKIES_GUEST_MEM1 < SKIES_MEM1_SIZE - 0x1000u * 12u) {
            hash.part[PART_TEXTURES] = hash_bytes(hash.part[PART_TEXTURES], HOST(words[0]), words[1] * 12u);
        }
    }
    return hash;
}

static void check_note(uint32_t index, Drawn drawn) {
    if (index >= item_hash_room) {
        uint32_t room = index + 256;
        ModelHash *grown = (ModelHash *)realloc(item_hashes, room * sizeof(ModelHash));
        if (grown == NULL) {
            check_models = 0;
            return;
        }
        item_hashes = grown;
        item_hash_room = room;
    }
    item_hashes[index] = hash_model(drawn, skies_texture_list);
}

static void check_item(const SkiesSceneItem *item, Drawn drawn) {
    /* Each task and part has its own count, so one busy task hides no other: its first four are
     * logged, then each time the count reaches a power of two. */
    static struct {
        uint64_t callback;
        int part;
        unsigned count;
    } seen[128];
    const ModelHash now = hash_model(drawn, skies_texture_list);
    models_checked++;
    for (int i = 0; i < PART_COUNT; i++) {
        if (now.part[i] != item_hashes[item->index].part[i]) {
            unsigned place = 0;
            unsigned count;
            models_changed[i]++;
            while (place + 1 < sizeof(seen) / sizeof(seen[0]) && seen[place].count != 0 &&
                   (seen[place].callback != item->desc->id.callback || seen[place].part != i)) {
                place++;
            }
            seen[place].callback = item->desc->id.callback;
            seen[place].part = i;
            count = ++seen[place].count;
            if (count <= 4 || (count & (count - 1)) == 0) {
                skies_log(SKIES_LOG_WARNING, MODULE,
                          "item %u: model %08x (%s, task callback %08x)'s %s changed between its record and its draw (%u so far)",
                          item->index,
                          skies_guest_address_lookup(drawn.tree != NULL ? (const void *)drawn.tree : drawn.model),
                          kind_names[item->desc->kind],
                          skies_guest_address_lookup((const void *)(uintptr_t)item->desc->id.callback), part_names[i],
                          count);
            }
        }
    }
}

/* The passes over the finished 3D scene (skies_cel_shade_passes) that came due while items
 * waited: each before the item of that number, or after the last. */
static struct {
    uint32_t before;
    unsigned int overlay; /* skies_scene_overlay as it was */
} held[16];
static unsigned held_count;

/* Whether an item is drawn within the call it recorded, its task and that task's child still running. */
int skies_scene_draws_now(void) { return flush_mode == FLUSH_ITEM; }

/*
 * skies_scene_hold_passes (port; GXSetProjection's adapter, cel_shade.cpp).
 * Game: none; the 2D projection is being loaded, where the clouds, the shafts, the ink and
 *   the other passes go over the 3D scene drawn so far.
 * In: none.
 * Out: 1 when they must not run now: items wait, so the 3D scene has yet to be drawn, or the
 *   scene is sending an item's state or putting the live one back.
 * Side effects: remembers the place among the items, where run_held runs them.
 * Confirmed: Mac, 2026-12-23, over the world map at flush=tick with --real-clouds --god-rays: five
 *   ticks (2499 to 2620) are the picture without the scene to the pixel. Without this there were no clouds: they
 *   went under the sky, which was drawn after them.
 */
int skies_scene_hold_passes(void) {
    if (sending) {
        return 1;
    }
    if (drawing || !tick_recording || skies_scene_pending() == 0) {
        return 0;
    }
    if (held_count < sizeof(held) / sizeof(held[0]) &&
        (held_count == 0 || held[held_count - 1].before != tick_items || held[held_count - 1].overlay != skies_scene_overlay)) {
        held[held_count].before = tick_items;
        held[held_count].overlay = skies_scene_overlay;
        held_count++;
    }
    return 1;
}

/* EFFECTS_KEPT in the flush before the sorted lists, while what is to be drawn after the real clouds is kept back; EFFECTS_WAIT from then
 * until those lists are played and it is drawn (skies_scene_draw_late). The passes over the finished scene wait as long. */
enum { EFFECTS_KEPT = 1, EFFECTS_WAIT };
static int effects_wait;

/* Runs the held passes whose place has come: the items up to number `next` are drawn. */
static void run_held(uint32_t next) {
    unsigned done = 0;
    const int was_drawing = drawing, was_live = skies_scene_live;
    const unsigned int overlay = skies_scene_overlay;
    if (held_count == 0 || held[0].before > next || effects_wait) {
        return;
    }
    drawing = 1; /* the passes' own graphics calls are not the game's */
    skies_scene_live = 0;
    for (; done < held_count && held[done].before <= next; done++) {
        skies_scene_overlay = held[done].overlay;
        skies_cel_shade_passes();
    }
    skies_scene_overlay = overlay;
    drawing = was_drawing;
    skies_scene_live = was_live;
    held_count -= done;
    memmove(held, held + done, held_count * sizeof(held[0]));
}

/* Sets the --widescreen edge pin from inside a flush and returns the one before it: the graphics
 * call it makes (skies_gx_end) is the scene's own and starts no flush. */
static int pin_quietly(int side) {
    const int was_drawing = drawing;
    drawing = 1;
    side = skies_widescreen_pin(side);
    drawing = was_drawing;
    return side;
}

/* Draws the items that wait, each with the models as they were when it was recorded. A 2D item is
 * only recorded while no edge pin is set (takes_screen), so what waits is drawn with none, whoever's
 * pin is set by now: a landing place's name board, waiting as the altitude panel began, went to the
 * wide frame's left edge with the panel and left its words behind (2026-12-28). */
static void close_run(void);

/* The items that are drawn after the real clouds (draws_over_clouds): the scene's, and what is drawn on the screen. */
enum { LATE_MOST = 2048 };
static uint32_t late_things[LATE_MOST], late_screen[LATE_MOST];
static uint32_t late_thing_count, late_screen_count;
static int scene_began;   /* a flush that keeps them back has drawn something of the scene */
static int lists_follow;  /* the flush is the one before the sorted lists, which skies_scene_draw_late comes after */

enum { ALONG_LEAST = 800 }; /* strips of the same flush a tick before, for aurora to read along with this one */
enum { ALONG_PLACES = 8 };    /* the last one for all from there on */
static uint32_t strips_before[ALONG_PLACES]; /* as many as each was: a tick has several that lists follow */
static uint32_t lists_flushes;               /* this tick's so far */

static void flush(void) {
    close_run();
    if (skies_scene_pending() == 0) {
        return;
    }
    if (effects_wait) { /* the lists were not played after all */
        skies_scene_draw_late();
    }
    /* The tasks are done, and the looks would have aurora read all this before they draw: it may as well read along. Not in
     * a fight, where nearly every strip is one of those written to, nor with little to draw: that is no faster, and a
     * processor with less to do runs slower. */
    const uint32_t strips_began = skies_gx_primitives();
    const uint32_t place = lists_flushes < ALONG_PLACES ? lists_flushes : ALONG_PLACES - 1;
    lists_flushes += lists_follow != 0;
    int along = lists_follow && flush_mode == FLUSH_TICK && skies_frame_rate_pictures() != 0 && main_mode != 7 &&
                *(int32_t *)(party_route + 4) == 0x63 && (skies_real_clouds_enabled() || skies_fine_rocks_enabled()) &&
                strips_before[place] >= ALONG_LEAST;
    if (along) {
        for (uint32_t i = 0; i < edit_count; i++) {
            skies_gx_read_along_but(edits[i].at, edits[i].size);
        }
        along = skies_gx_read_along(1);
    }
    const int pin = pin_quietly(SKIES_PIN_NONE);
    for (uint32_t i = edit_count; i > 0; i--) {
        swap_edit(&edits[i - 1]);
    }
    edits_done = 0;
    /* An item's matrix goes in the stack's top place. That is the base when the tasks have popped
     * theirs, and the base must stay the view: --god-rays tells the light's copies apart by it. */
    const int at_the_base = matrix_stack_top == matrix_stack_base;
    if (at_the_base) {
        render_matrix_push();
    }
    effects_wait = lists_follow && flush_mode == FLUSH_TICK && skies_effects_wait() ? EFFECTS_KEPT : 0;
    scene_began = 0;
    skies_scene_draw_pending(draw_item, NULL);
    if (along) {
        skies_gx_read_along(0);
    }
    if (lists_follow) {
        strips_before[place] = skies_gx_primitives() - strips_began;
    }
    if (effects_wait) {
        effects_wait = late_thing_count != 0 || late_screen_count != 0 || held_count != 0 ? EFFECTS_WAIT : 0;
    }
    if (effects_wait && late_thing_count == 0 && main_mode != 7) { /* in a battle the lists may still hold some */
        effects_wait = 0;
        run_held(UINT32_MAX);
        undo_edits();
        skies_scene_draw_items(late_screen, late_screen_count, draw_item, NULL);
        late_screen_count = 0;
    }
    if (at_the_base) {
        render_matrix_pop();
    }
    run_held(UINT32_MAX);
    redo_edits(UINT32_MAX);
    if (!effects_wait) { /* or what waits is still to be drawn from the models as they were */
        edit_count = edits_done = 0;
        edit_bytes_used = 0;
    }
    pin_quietly(pin);
}

/*
 * skies_scene_draw_late (port; the scene path, from deferred_replay_sorted once the lists are played).
 * Game: none. In a battle under an open sky (and on map 247) the game draws glows and trails, which write no depth, before the sorted lists: hair,
 *   blades and gratings, which do. The real clouds shade and dim the latter, and paint over the former.
 * In: none. Out: none.
 * Side effects: when something waits, draws the clouds now, and after them the items kept back, the lists that write no depth, the passes
 *   over the finished scene, and last what is drawn on the screen.
 * Confirmed: in a storm, two fights on foot and map 247 (Mac, 2026-12-31, 8becb674 and 2ebe3593; Windows, c25f5049 and 0906b41d): flames, a
 *   potion's light, turn rings and the burning ship's fire are whole. With the looks off the 29 replays are those of ced0d2c5 (2ebe3593).
 */
void skies_scene_draw_late(void) {
    if (!effects_wait) {
        return;
    }
    const int was_live = skies_scene_live, pin = pin_quietly(SKIES_PIN_NONE);
    const int at_the_base = matrix_stack_top == matrix_stack_base;
    drawing = 1; /* the clouds' own graphics calls are not the game's */
    skies_scene_live = 0;
    skies_clouds_now();
    drawing = 0;
    skies_scene_live = was_live;
    if (at_the_base) {
        render_matrix_push();
    }
    undo_edits();
    skies_scene_draw_items(late_things, late_thing_count, draw_item, NULL);
    redo_edits(UINT32_MAX);
    skies_late_lists_draw();
    effects_wait = 0;
    run_held(UINT32_MAX);
    undo_edits();
    skies_scene_draw_items(late_screen, late_screen_count, draw_item, NULL);
    if (at_the_base) {
        render_matrix_pop();
    }
    redo_edits(UINT32_MAX);
    edit_count = edits_done = 0;
    edit_bytes_used = 0;
    late_thing_count = late_screen_count = 0;
    pin_quietly(pin);
}

/* A point through a 3x4 matrix, row major. */
static void through(const float *m, const float *in, float *out) {
    for (int r = 0; r < 3; r++) {
        out[r] = m[r * 4] * in[0] + m[r * 4 + 1] * in[1] + m[r * 4 + 2] * in[2] + m[r * 4 + 3];
    }
}

/* Four points of a strip, in its view's space, for pairing it with the tick before's: four of
 * its vertices (each `stride` bytes, starting with its coordinates), from the first to the last,
 * through its matrix. On the screen the matrix has no part. */
static void place_strip(SkiesSceneItemDesc *desc, const void *vertices, uint32_t count, uint32_t stride, int screen) {
    for (uint32_t i = 0; i < 4 && count != 0; i++) {
        float at[3];
        memcpy(at, (const uint8_t *)vertices + (size_t)(i * (count - 1) / 3) * stride, sizeof(at));
        if (screen) {
            memcpy(desc->at[i], at, sizeof(at));
        } else {
            through((const float *)matrix_stack_top, at, desc->at[i]);
        }
    }
    desc->placed = count != 0;
}

/* The bounding radius of the first node of a tree that has a model, 1 when none has. */
static float tree_radius(const NjObject *node) {
    for (int steps = 0; node != NULL && steps < 64; steps++) {
        if (node->model != 0) {
            const float radius = ((const NjChunkModel *)HOST(node->model))->radius;
            return radius > 0.0f ? radius : 1.0f;
        }
        node = node->child != 0 ? (const NjObject *)HOST(node->child)
                                : node->next != 0 ? (const NjObject *)HOST(node->next) : NULL;
    }
    return 1.0f;
}

/* The same of a model: its origin and a point along each of its axes, as far out as it
 * reaches. */
static void place_model(SkiesSceneItemDesc *desc, float radius) {
    for (int i = 0; i < 4; i++) {
        float at[3] = {0.0f, 0.0f, 0.0f};
        if (i > 0) {
            at[i - 1] = radius;
        }
        through((const float *)matrix_stack_top, at, desc->at[i]);
    }
    desc->placed = 1;
}

/* pairs=: the descriptions of the open tick's items and the tick before's. */
static struct {
    SkiesSceneItemDesc *items;
    uint32_t room, count;
} logged[2];

/* Grows *block to hold `need` elements of `size` bytes; 0 when there is no memory. */
static int grow(void **block, uint32_t *room, uint32_t need, size_t size);

static void note_logged(uint32_t index, const SkiesSceneItemDesc *desc) {
    if (grow((void **)&logged[0].items, &logged[0].room, index + 1, sizeof(*desc))) {
        logged[0].items[index] = *desc;
        logged[0].count = index + 1;
    }
}

/* The effect strips (effect_geometry.c): the size of a vertex, and whether they are drawn on the
 * screen, at a mapped depth. */
static uint32_t strip_stride(int form) {
    return form == SKIES_SCENE_STRIP_TEXTURED || form == SKIES_SCENE_STRIP_DEPTH_TEXTURED ? TEXTURED_VERTEX
                                                                                          : COLOURED_VERTEX;
}
static int strip_on_screen(int form) {
    return form == SKIES_SCENE_STRIP_DEPTH_TEXTURED || form == SKIES_SCENE_STRIP_DEPTH_COLOURED;
}

/* Records one call. `args` and `record` are the item's own sections; the engine state is
 * copied piece by piece. Returns 1 when the scene took the call (always, once recording). */
static int take(int kind, const void *args, uint32_t args_size, const void *record, uint32_t record_size,
                uint64_t model, void *site) {
    SkiesSceneItemDesc desc;
    SkiesSceneSection sections[SECTION_KINDS];
    uint8_t state[8192];
    uint32_t count = 0;

    if (state_size > sizeof(state)) {
        return 0; /* cannot happen with the pieces above; draws as today */
    }
    close_run();
    memset(&desc, 0, sizeof(desc));
    desc.kind = (uint32_t)kind;
    desc.view = current_view;
    if (current_task != NULL) {
        /* An effect's task runs its puffs and rings itself (effect_particles_run): each is a thing of
         * its own, and only its own serial tells it from the one beside it. */
        const SkiesTask *child = (const SkiesTask *)skies_frame_rate_current_child();
        const SkiesTask *task = child != NULL ? child : (const SkiesTask *)current_task;
        desc.id.task = task->serial != 0 ? task->serial : (uint64_t)(uintptr_t)task;
        desc.owner = (uint64_t)(uintptr_t)current_task;
    }
    desc.id.callback = current_task != NULL ? (uint64_t)(uintptr_t) * (void *const *)current_task : 0;
    /* Where the task numbers the pieces of one thing (a trail's segments), the number goes above the address. */
    desc.id.site = (uint64_t)(uintptr_t)site ^ ((uint64_t)skies_frame_rate_current_part() << 48);
    desc.id.model = model;
    switch (kind) {
    case KIND_STRIP:
        {
            const StripArgs *a = (const StripArgs *)args;
            const int screen = strip_on_screen(a->form);
            place_strip(&desc, record, (uint32_t)a->count, strip_stride(a->form), screen);
            if (screen) {
                desc.view = SKIES_SCENE_NO_VIEW;
            }
        }
        break;
    case KIND_COLOURED:
        place_strip(&desc, record, ((const ColouredArgs *)args)->vertices, COLOURED_VERTEX,
                    ((const ColouredArgs *)args)->space == 2);
        if (((const ColouredArgs *)args)->space == 2) {
            desc.view = SKIES_SCENE_NO_VIEW;
        }
        break;
    case KIND_TEXTURED: {
        const int screen = ((const TexturedArgs *)args)->space == 2;
        place_strip(&desc, record, record_size / TEXTURED_VERTEX, TEXTURED_VERTEX, screen);
        if (screen) {
            desc.view = SKIES_SCENE_NO_VIEW;
        }
        break;
    }
    case KIND_RECT: {
        const RectArgs *a = (const RectArgs *)args;
        const float corners[4][3] = {{a->rect[0], a->rect[1], a->z},
                                     {a->rect[2], a->rect[1], a->z},
                                     {a->rect[0], a->rect[3], a->z},
                                     {a->rect[2], a->rect[3], a->z}};
        place_strip(&desc, corners, 4, sizeof(corners[0]), 1);
        desc.view = SKIES_SCENE_NO_VIEW;
        break;
    }
    default: {
        const Drawn drawn = drawn_by(kind, args);
        place_model(&desc, drawn.model != NULL && drawn.model->radius > 0.0f ? drawn.model->radius
                                                                            : tree_radius(drawn.tree));
        break;
    }
    }

    if (skies_texture_list == NULL) {
        texture_list_null++;
    }
    {
        unsigned base[SECTION_KINDS];
        unsigned at = 0;
        for (int s = 0; s < SECTION_KINDS; s++) {
            base[s] = at;
            at += section_size[s];
        }
        for (int i = 0; i < PIECES; i++) {
            if (i == TEXTURE_LIST_PIECE) {
                read_texture_list(home(i), state + base[pieces[i].section] + piece_offset[i]);
                continue;
            }
            memcpy(state + base[pieces[i].section] + piece_offset[i], home(i), pieces[i].size);
        }
        sections[count++] = (SkiesSceneSection){SECTION_ARGS, args_size, args};
        if (record_size != 0) {
            sections[count++] = (SkiesSceneSection){SECTION_RECORD, record_size, record};
        }
        for (int s = SECTION_MATRIX; s < SECTION_KINDS; s++) {
            if (section_size[s] != 0) {
                sections[count++] = (SkiesSceneSection){(uint32_t)s, section_size[s], state + base[s]};
            }
        }
    }
    {
        const uint32_t index = skies_scene_record(&desc, sections, count);
        if (desc.id.callback == (uint64_t)(uintptr_t)battle_trail_copy_task && copies < COPIES_MAX) {
            copy_items[copies] = index;
            copy_tasks[copies++] = current_task;
        }
        if (desc.id.callback == (uint64_t)(uintptr_t)battle_trail_ribbon_task && trail_piece_count < TRAIL_PIECES_MAX &&
            (skies_frame_rate_current_part() & AURORA_REPLAY_PART_SLIDES) != 0) {
            trail_pieces[trail_piece_count++] = (struct TrailPiece){
                desc.id.task, index, skies_frame_rate_current_part() & ~AURORA_REPLAY_PART_SLIDES};
        }
        if (index == SKIES_SCENE_NO_ITEM) {
            return 0;
        }
        tick_items = index + 1;
        if (pairs_to != 0) {
            note_logged(index, &desc);
        }
        if (check_models) {
            const Drawn drawn = drawn_by(kind, args);
            if (drawn.tree != NULL || drawn.model != NULL) {
                check_note(index, drawn);
            }
        }
    }
    kind_taken[kind]++;
    if (flush_mode == FLUSH_ITEM || tasks_done || in_turn) {
        flush();
    }
    return 1;
}

int skies_scene_take_model(int kind, unsigned int handle, void *site) {
    ModelArgs args = {kind, handle};
    if (drawing || at_once || !tick_recording) {
        return 0;
    }
    return take(KIND_MODEL, &args, sizeof(args), NULL, 0, handle, site);
}

/* ---- the matrices a battle reads back from its draws ---- */

static void draw_nothing(void) {}

/* Walks a motion as its draw will, drawing nothing, so the hook at each node (a battle's
 * battle_motion_matrix_apply_for_handle) copies the matrices now: tasks read them later in the
 * tick, and the item may be drawn after they have. Its draw then calls no hook. */
static void copy_matrices(void *tree, void *motion, void *link, float value, int enlarged) {
    if (enlarged < 0 || (motion == NULL && link == NULL) || !skies_battle_wants_matrices(tree)) {
        return;
    }
    render_matrix_push();
    if (enlarged) {
        render_matrix_scale(NULL, 1.01f, 1.01f, 1.01f);
    }
    if (link != NULL) {
        motion_setup_linked_and_walk(tree, link, draw_nothing, value);
    } else {
        motion_set_callback_and_walk(tree, motion, draw_nothing, value);
    }
    render_matrix_pop();
    matrices_copied++;
}

/* The same of a model named by its handle, whose motions its draw function works out (none
 * seen in a battle that wants its matrices): it is drawn at once, after what waits. */
static int read_back(uint32_t handle) {
    if (!skies_battle_wants_matrices(drawn_from_handle(handle).tree)) {
        return 0;
    }
    flush();
    return 1;
}

int skies_scene_take_staged(const SkiesSceneStaged *staged, void *site) {
    StagedArgs args;
    const int model = (staged->command & STAGED_MODELS) != 0;
    if (drawing || at_once || !tick_recording || skies_gx_recording()) {
        return 0;
    }
    if (model ? staged->chunk_model == NULL : staged->object_tree == NULL) {
        return 0;
    }
    /* A shape motion's walk calls no hook (shape_walk_tree, shape_walk_tree_blended). */
    if (!model && staged->shape_motion == NULL && staged->link_shape_motion == NULL) {
        copy_matrices(staged->object_tree, staged->motion, staged->motion_link, staged->scalar,
                      skies_staged_last_draw(staged->render_flags));
    }
    memset(&args, 0, sizeof(args));
    args.staged = *staged;
    args.staged.motion_link = args.staged.link_shape_motion = NULL;
    if (staged->motion_link != NULL) {
        memcpy(args.link, staged->motion_link, sizeof(args.link));
        args.has_link = 1;
    }
    if (staged->link_shape_motion != NULL) {
        memcpy(args.shape_link, staged->link_shape_motion, sizeof(args.shape_link));
        args.has_shape_link = 1;
    }
    return take(KIND_STAGED, &args, sizeof(args), NULL, 0,
                (uint64_t)(uintptr_t)(model ? staged->chunk_model : staged->object_tree), site);
}

int skies_scene_take_motions(int kind, unsigned int handle, float amount, void *value0, void *value1, void *site) {
    MotionArgs args;
    if (drawing || at_once || !tick_recording) {
        return 0;
    }
    if (read_back(handle)) {
        return 0;
    }
    memset(&args, 0, sizeof(args));
    args.kind = kind;
    args.handle = handle;
    args.amount = amount;
    args.value0 = value0;
    args.value1 = value1;
    return take(KIND_MOTIONS, &args, sizeof(args), NULL, 0, handle, site);
}

static int takes_screen(void);
static void forget_loaded(void);
static void put(int i, const void *value);

int skies_scene_take_strip(int form, void *resource, int index, void *entries, int count, int mode, int flags,
                           void *site) {
    StripArgs args;
    if (drawing || at_once || !tick_recording || count <= 0 || count > 4096) {
        return 0;
    }
    if (strip_on_screen(form) && !takes_screen()) {
        return 0;
    }
    memset(&args, 0, sizeof(args));
    args.resource = resource;
    args.entries = entries;
    args.index = index;
    args.count = count;
    args.mode = mode;
    args.flags = flags;
    args.form = form;
    if (resource != NULL) {
        memcpy(args.texture_set, resource, sizeof(args.texture_set));
        args.has_texture_set = 1;
    }
    /* The vertices are the item's record: callers build them on their stack. */
    return take(KIND_STRIP, &args, sizeof(args), entries, (uint32_t)count * strip_stride(form),
                (uint64_t)(uintptr_t)resource, site);
}

/* The open run of coloured strips: its vertices, then (when it closes) its counts. Its
 * vertices are read at the draw, since callers build them on their stack or rewrite them,
 * and its engine state at the end, which nothing changes between the begin and the end. */
static struct {
    int open;
    int32_t enabled;
    void *site;
    uint8_t *vertices;
    uint32_t vertex_count, vertex_room;
    int32_t *counts;
    uint32_t count_count, count_room;
} run;

static int grow(void **block, uint32_t *room, uint32_t need, size_t size) {
    uint32_t wanted = *room != 0 ? *room : 256;
    void *grown;
    if (need <= *room) {
        return 1;
    }
    while (wanted < need) {
        wanted *= 2;
    }
    grown = realloc(*block, wanted * size);
    if (grown == NULL) {
        return 0;
    }
    *block = grown;
    *room = wanted;
    return 1;
}

int skies_scene_run_begin(int enabled_flag, void *site) {
    if (drawing || at_once || !tick_recording || skies_gx_recording()) {
        return 0;
    }
    close_run();
    run.open = 1;
    run.enabled = enabled_flag;
    run.site = site;
    run.vertex_count = run.count_count = 0;
    return 1;
}

int skies_scene_run_strip(const void *vertices, int count) {
    const uint32_t extra = count > 0 ? (uint32_t)count : 0;
    if (drawing || !run.open) {
        return 0;
    }
    if (extra == 0) {
        return 1;
    }
    /* Room for the counts too: they go behind the vertices when the run closes. */
    if (!grow((void **)&run.counts, &run.count_room, run.count_count + 1, sizeof(*run.counts)) ||
        !grow((void **)&run.vertices, &run.vertex_room,
              run.vertex_count + extra + (run.count_count + 1 + 3) / 4, COLOURED_VERTEX)) {
        close_run(); /* what it holds keeps its place; the rest of the run draws at once */
        return 0;
    }
    memcpy(run.vertices + (size_t)run.vertex_count * COLOURED_VERTEX, vertices, (size_t)extra * COLOURED_VERTEX);
    run.vertex_count += extra;
    run.counts[run.count_count++] = count;
    return 1;
}

static void close_run(void) {
    ColouredArgs args;
    if (!run.open) {
        return;
    }
    run.open = 0;
    if (run.count_count == 0) {
        return;
    }
    memset(&args, 0, sizeof(args));
    args.enabled = run.enabled;
    args.space = 3;
    args.strips = run.count_count;
    args.vertices = run.vertex_count;
    memcpy(run.vertices + (size_t)run.vertex_count * COLOURED_VERTEX, run.counts, run.count_count * sizeof(*run.counts));
    take(KIND_COLOURED, &args, sizeof(args), run.vertices,
         run.vertex_count * COLOURED_VERTEX + run.count_count * (uint32_t)sizeof(*run.counts), 0, run.site);
}

void skies_scene_run_end(void) {
    if (!drawing) {
        close_run();
    }
}

int skies_scene_take_coloured(const void *vertices, int count, int enabled_flag, void *site) {
    if (!skies_scene_run_begin(enabled_flag, site)) {
        return 0;
    }
    if (!skies_scene_run_strip(vertices, count)) {
        return 0;
    }
    close_run();
    return 1;
}

enum { HELD_MOST = 256 };
_Static_assert(sizeof(RenderState) <= HELD_MOST && sizeof(GxProjection) <= HELD_MOST &&
                   SKIES_GX_BOUND_TEXTURE_BYTES <= HELD_MOST,
               "HELD_MOST holds each piece flush_in_a_draw keeps");

/* What a draw has set by its last step: the pieces the GPU holds, and the render state the engine keeps of them. */
static int held_in_a_draw(int i) {
    return pieces[i].send != NULL || pieces[i].where == at_render_depth || pieces[i].where == at_render_scale ||
           pieces[i].where == at_render_state;
}

/*
 * flush_in_a_draw (port; the scene path).
 * Game: none. A draw that can't be an item (pinned HUD art) is caught at its last step: what waits
 *   must be drawn first, but the game has already set this draw's blend, depth test, fog and
 *   texture. An item puts back only what had changed since it was recorded (restore), so one that
 *   was recorded under this same blend and sets its own as it draws, as a model that glows does,
 *   left its own behind, and the HUD's art was drawn with it.
 * In: none. Out: none.
 * Side effects: closes the open run and draws every waiting item, then puts back what the GPU held before, and the render
 *   state the engine keeps of it.
 * Confirmed: the Draco battle's "Yamato Spirit" and "MoonStone Cannon" plates, pale before and dark
 *   after, the whole pictures those of SKIES_SCENE=0 (2026-12-31).
 */
static void flush_in_a_draw(void) {
    static uint8_t held[PIECES][HELD_MOST];
    int changed = 0;
    for (int i = 0; i < PIECES; i++) {
        if (held_in_a_draw(i)) {
            memcpy(held[i], home(i), pieces[i].size);
        }
    }
    flush();
    sending = 1;
    for (int i = 0; i < PIECES; i++) {
        if (held_in_a_draw(i) && !same(home(i), held[i], pieces[i].size)) {
            put(i, held[i]);
            changed = 1;
        }
    }
    if (changed) {
        forget_loaded();
    }
    sending = 0;
}

/* A 2D draw is recorded only while something waits: the HUD drawn after the scene keeps its
 * place by being drawn at once. Under --widescreen, HUD art is moved by a pin the item does not
 * carry: what waits is drawn first and the art at once. */
static int takes_screen(void) {
    if (skies_scene_pending() == 0 && !run.open) {
        return 0;
    }
    if (skies_widescreen_pinned()) {
        flush_in_a_draw();
        return 0;
    }
    return 1;
}

int skies_scene_take_coloured_2d(const void *vertices, int count, int enabled_flag, void *site) {
    ColouredArgs args;
    uint8_t record[64 * COLOURED_VERTEX + sizeof(int32_t)];
    if (drawing || at_once || !tick_recording || count <= 0 || skies_gx_recording() || !takes_screen()) {
        return 0;
    }
    if (count > 64) {
        flush_in_a_draw(); /* too long for the item (none seen): in its place all the same */
        return 0;
    }
    memset(&args, 0, sizeof(args));
    args.enabled = enabled_flag;
    args.strips = 1;
    args.vertices = (uint32_t)count;
    args.space = 2;
    args.overlay = skies_scene_overlay;
    memcpy(record, vertices, (size_t)count * COLOURED_VERTEX);
    memcpy(record + (size_t)count * COLOURED_VERTEX, &count, sizeof(int32_t));
    return take(KIND_COLOURED, &args, sizeof(args), record,
                (uint32_t)count * COLOURED_VERTEX + (uint32_t)sizeof(int32_t), 0, site);
}

int skies_scene_take_rect(const void *rect, float z, void *site) {
    RectArgs args;
    if (drawing || at_once || !tick_recording || skies_gx_recording() || !takes_screen()) {
        return 0;
    }
    memset(&args, 0, sizeof(args));
    memcpy(args.rect, rect, sizeof(args.rect));
    args.z = z;
    args.one_colour = sprite_rect_one_colour;
    args.colour = sprite_rect_colour;
    args.second_colour = sprite_rect_second_colour;
    memcpy(&args.blend, &sprite_rect_blend, sizeof(args.blend));
    args.overlay = skies_scene_overlay;
    return take(KIND_RECT, &args, sizeof(args), NULL, 0, 0, site);
}

int skies_scene_take_textured(int space, const void *vertices, int count, int enabled_flag, void *site) {
    TexturedArgs args;
    if (drawing || at_once || !tick_recording || count <= 0 || count > TEXTURED_MOST || skies_gx_recording()) {
        return 0;
    }
    if (space == 2 && !takes_screen()) {
        return 0;
    }
    memset(&args, 0, sizeof(args));
    args.space = space;
    args.count = count;
    args.enabled = enabled_flag;
    args.overlay = skies_scene_overlay;
    args.picture = space == 2 ? skies_widescreen_picture_mode() : 0;
    return take(KIND_TEXTURED, &args, sizeof(args), vertices, (uint32_t)count * TEXTURED_VERTEX, 0, site);
}

int skies_scene_take_tree(void *tree, void *motion, void *shape, float value, int drawer, void *site) {
    TreeArgs args;
    if (drawing || at_once || !tick_recording || skies_gx_recording()) {
        return 0;
    }
    memset(&args, 0, sizeof(args));
    args.tree = tree;
    args.motion = motion;
    args.shape = shape;
    args.value = value;
    args.drawer = drawer;
    copy_matrices(tree, motion, NULL, value, 0);
    return take(KIND_TREE, &args, sizeof(args), NULL, 0, (uint64_t)(uintptr_t)tree, site);
}

/* Records a model blended from one motion to another (model_draw_blended_motions). Both records are
 * SkiesNjMotionLinks on the caller's stack, so all 16 bytes are copied: the pair's declared type has
 * only its two shape motions, but shape_setup_linked_records reads their two frames after them.
 * Confirmed: a ship battle's crash at --fps 120, whose frames were stack words (2026-12-24). */
int skies_scene_take_blended(int kind, unsigned int handle, float value, const void *values, const void *pair,
                             void *site) {
    BlendedArgs args;
    if (drawing || at_once || !tick_recording || skies_gx_recording()) {
        return 0;
    }
    if (read_back(handle)) {
        return 0;
    }
    memset(&args, 0, sizeof(args));
    args.kind = kind;
    args.handle = handle;
    args.value = value;
    if (values != NULL) {
        memcpy(args.values, values, sizeof(args.values));
        args.has_values = 1;
    }
    if (pair != NULL) {
        memcpy(args.pair, pair, sizeof(args.pair));
        args.has_pair = 1;
    }
    return take(KIND_BLENDED, &args, sizeof(args), NULL, 0, handle, site);
}

int skies_scene_take_nodes(int x, int y, int z, int selector, void *node, void *site) {
    NodesArgs args;
    if (drawing || at_once || !tick_recording || skies_gx_recording()) {
        return 0;
    }
    memset(&args, 0, sizeof(args));
    args.x = x;
    args.y = y;
    args.z = z;
    args.selector = selector;
    args.camera_x = live_camera.rotation_x;
    args.camera_y = live_camera.rotation_y;
    args.camera_roll = live_camera.roll;
    args.node = node;
    return take(KIND_NODES, &args, sizeof(args), NULL, 0, (uint64_t)(uintptr_t)node, site);
}

int skies_scene_take_chunks(void *tree, int drawer, void *site) {
    ChunksArgs args;
    if (drawing || at_once || !tick_recording || skies_gx_recording()) {
        return 0;
    }
    memset(&args, 0, sizeof(args));
    args.tree = tree;
    args.drawer = drawer;
    return take(KIND_CHUNKS, &args, sizeof(args), NULL, 0, (uint64_t)(uintptr_t)tree, site);
}

/* ---- draws that no hook records ---- */

/* Who drew while items waited: the function that began the primitive or called the display
 * list, and the task's callback. */
static struct {
    void *site, *callback;
    unsigned long long draws;
    unsigned first_frame;
} others[64];
static unsigned others_seen, frame_now;
static unsigned long long others_dropped;

/* GXBegin's and GXCallDisplayList's adapters (src/sdk/gx_draw.c), outside a recording. */
void skies_scene_other_draw(void *site) {
    void *callback;
    if (drawing || !tick_recording || (skies_scene_pending() == 0 && !run.open)) {
        return;
    }
    callback = current_task != NULL ? *(void *const *)current_task : NULL;
    for (unsigned i = 0; i < others_seen; i++) {
        if (others[i].site == site && others[i].callback == callback) {
            others[i].draws++;
            return;
        }
    }
    if (others_seen == sizeof(others) / sizeof(others[0])) {
        others_dropped++;
        return;
    }
    others[others_seen].site = site;
    others[others_seen].callback = callback;
    others[others_seen].draws = 1;
    others[others_seen++].first_frame = frame_now;
}

static const char *symbol_name(void *address) {
#if !defined(_WIN32)
    Dl_info info;
    if (address != NULL && dladdr(address, &info) != 0 && info.dli_sname != NULL) {
        return info.dli_sname;
    }
#else
    (void)address;
#endif
    return "?";
}

static void log_others(void) {
    for (unsigned i = 0; i < others_seen; i++) {
        skies_log(SKIES_LOG_INFO, MODULE, "outside the scene while items waited: %s (%p) in task %s (%p): %llu draws, first at frame %u",
                  symbol_name(others[i].site), others[i].site, symbol_name(others[i].callback), others[i].callback,
                  others[i].draws, others[i].first_frame);
    }
    if (others_dropped != 0) {
        skies_log(SKIES_LOG_INFO, MODULE, "and %llu draws from others", others_dropped);
    }
    others_seen = 0;
    others_dropped = 0;
}

/* ---- drawing ---- */

static const SkiesSceneSection *section_of(const SkiesSceneItem *item, uint32_t kind) {
    for (uint32_t i = 0; i < item->section_count; i++) {
        if (item->sections[i].kind == kind) {
            return &item->sections[i];
        }
    }
    return NULL;
}

/* Makes the engine forget what it last loaded (the position matrix, the projection, the
 * primitive preset, the texture), so the next draw loads its own from the state in place.
 * Done whenever an item's state was swapped in or out: the flags copied with the item say
 * what was loaded when it was recorded, not what the GPU holds now. The light banks are
 * marked too (their `lit`), so the draw loads the hardware lights from the bank in place. */
static void forget_loaded(void) {
    render_forget_loaded_state();
    light_bank1.lit = 1; /* the banks' hardware lights are loaded again only when marked */
    light_bank2.lit = 1;
    render_state_current.current_48 = -1;
    render_state_current.palette_4C = -1;
}

/* resend=1: also sends what the engine sends only when it changes: the fog as the applied
 * draw context asks (as draw_context_reapply_full does, without its writes to the chunk
 * flags and colour offset, which the item carries), the blend and the depth test. */
static void send_state(void) {
    RenderState state = render_state_current;
    if (draw_context_current.fog == 1 && field_fog_enabled == 1) {
        fade_layer_apply_fog();
    } else {
        fog_turn_off_twin();
    }
    render_set_blend_mode(state.blend_type, state.source_factor, state.destination_factor, state.logic_op);
    render_set_depth_test(state.z_enable, state.z_function, state.z_update);
    forget_loaded();
}

/* Puts a piece's value in place: written where the engine reads it, or for a piece the GPU
 * holds, sent through its adapter (which notes it). */
static void put(int i, const void *value) {
    if (pieces[i].send != NULL) {
        pieces[i].send(value);
    } else {
        memcpy(home(i), value, pieces[i].size);
    }
}

/* The size of the field at `offset` of a piece: 4 bytes, or 2 where the render state holds
 * its halfwords (z_enable to z_update, filter to mode2A). */
static unsigned field_size(int i, unsigned offset) {
    if (pieces[i].where == at_render_depth ||
        (pieces[i].where == at_render_state && offset < offsetof(RenderState, unknown2C) - RENDER_REST_AT)) {
        return 2;
    }
    return pieces[i].size - offset < 4 ? pieces[i].size - offset : 4;
}

/* Puts a drifted piece's live value back after the draw, field by field: only what game code
 * had changed since the item was recorded (`live` against the item's `mine`). A field it had
 * not changed keeps what the draw left in it. A piece the GPU holds goes back whole, since one
 * call sends it. */
static void restore(int i, const uint8_t *live, const uint8_t *mine) {
    uint8_t *at = (uint8_t *)home(i);
    if (pieces[i].send != NULL) {
        put(i, live);
        return;
    }
    for (unsigned offset = 0; offset < pieces[i].size;) {
        unsigned size = field_size(i, offset);
        if (!same(live + offset, mine + offset, size)) {
            memcpy(at + offset, live + offset, size);
        }
        offset += size;
    }
}

/* The matrix an item is drawn through (the first of the matrix section's pieces). */
static const float *item_matrix(const SkiesSceneItem *item) {
    const SkiesSceneSection *section = section_of(item, SECTION_MATRIX);
    return section != NULL ? (const float *)section->bytes : NULL;
}

/* Each piece as the item has it, or for the matrix it is drawn through, `matrix` in its place; NULL for a
 * piece of a section the item does not carry. */
static void item_pieces(const SkiesSceneItem *item, const float *matrix, const uint8_t *mine[PIECES]) {
    const uint8_t *base[SECTION_KINDS] = {NULL};
    for (uint32_t i = 0; i < item->section_count; i++) {
        if (item->sections[i].kind < SECTION_KINDS) {
            base[item->sections[i].kind] = (const uint8_t *)item->sections[i].bytes;
        }
    }
    for (int i = 0; i < PIECES; i++) {
        const uint8_t *section = base[pieces[i].section];
        mine[i] = section == NULL ? NULL
                  : matrix != NULL && pieces[i].section == SECTION_MATRIX && piece_offset[i] == 0
                      ? (const uint8_t *)matrix
                      : section + piece_offset[i];
    }
}

/* How large the item being drawn is on the screen, measured from its nodes as they are drawn. */
static struct {
    float low[3], high[3]; /* the box round its nodes' places, in the view */
    float reach;           /* the furthest a node's model goes from the node there */
    int unknown;           /* a model whose vertices could not be read */
    int nodes;
} measured;
static float drawn_size; /* the last draw's (measured_size) */

/* How far a model goes from its node: its furthest vertex. The radius the model carries does not
 * say: of the models drawn in three sessions a third have 0, another third up to half too little,
 * and the glowing dome under the sky of s35-sail 0.0025 for 183. Kept by the model, and read again after a
 * second, since an address is used again and a shape motion moves vertices. -1: a list this cannot
 * read. */
float skies_scene_model_reach(const NjChunkModel *model) {
    static struct {
        const NjChunkModel *model;
        GuestPtr vlist;
        unsigned int tick;
        float reach;
        float radius; /* the model's own, to tell another at the same address */
    } kept[4096];
    const unsigned int slot = (unsigned int)(((uintptr_t)model >> 2) * 2654435761u >> 20) % 4096;
    const uint32_t *list;
    float furthest = 0.0f;
    if (kept[slot].model == model && kept[slot].vlist == model->vlist && kept[slot].radius == model->radius &&
        ticks_recorded - kept[slot].tick < 30) {
        return kept[slot].reach;
    }
    for (list = model->vlist != 0 ? (const uint32_t *)HOST(model->vlist) : NULL; list != NULL && (*list & 0xFF) != 0xFF;
         list += (*list >> 16) + 1) {
        const unsigned int type = *list & 0xFF, words = *list >> 16, count = words != 0 ? list[1] >> 16 : 0;
        const unsigned int step = count != 0 ? (words - 1) / count : 0;
        if (type < 0x20 || type > 0x3F || (count != 0 && step < 3)) {
            furthest = -1.0f;
            break;
        }
        for (unsigned int i = 0; i < count; i++) {
            const float *at = (const float *)(list + 2 + i * step);
            furthest = fmaxf(furthest, at[0] * at[0] + at[1] * at[1] + at[2] * at[2]);
        }
    }
    kept[slot].model = model;
    kept[slot].vlist = model->vlist;
    kept[slot].tick = ticks_recorded;
    kept[slot].radius = model->radius;
    kept[slot].reach = furthest > 0.0f ? sqrtf(furthest) : furthest;
    return kept[slot].reach;
}

/* The most a matrix (3 rows of 4) can lengthen anything, squared: exact when its axes stand square to one another,
 * more than enough when they do not. */
static float longest_axis(const float *m) {
    float most = 0.0f;
    for (int i = 0; i < 3; i++) {
        float row = 0.0f;
        for (int j = 0; j < 3; j++) {
            row += fabsf(m[i] * m[j] + m[4 + i] * m[4 + j] + m[8 + i] * m[8 + j]);
        }
        most = fmaxf(most, row);
    }
    return most;
}

/* unseen=: the ball that holds the item being drawn, in the view (judge_item). */
static struct {
    float center[3], radius;
    int known, out; /* out: all of it is out of sight */
} ball;
static struct {
    unsigned long long hands, judged, not_told, out, outside, outside_items, wrong;
    float outside_most; /* a node's furthest past the ball, a part of its radius */
} unseen_counts;
static int left_out_this_tick;

/* unseen=check: whether a node, as it is drawn, lies in the ball with all of its model. */
static int left_ball;
static void check_ball(const NjObject *node, const float *m) {
    float reach = node->model != 0 ? skies_scene_model_reach((const NjChunkModel *)HOST(node->model)) : 0.0f;
    float away = 0.0f, past;
    for (int i = 0; i < 3; i++) {
        const float side = m[3 + i * 4] - ball.center[i];
        away += side * side;
    }
    past = sqrtf(away) + reach * sqrtf(longest_axis(m)) - ball.radius;
    if (past > 0.001f * ball.radius + 0.001f) {
        unseen_counts.outside++;
        unseen_counts.outside_most = fmaxf(unseen_counts.outside_most, past / fmaxf(ball.radius, 0.001f));
        left_ball = 1;
    }
}

static void measure_node(const NjObject *node, const float *m) {
    const float at[3] = {m[3], m[7], m[11]};
    for (int i = 0; i < 3; i++) {
        if (measured.nodes == 0 || at[i] < measured.low[i]) {
            measured.low[i] = at[i];
        }
        if (measured.nodes == 0 || at[i] > measured.high[i]) {
            measured.high[i] = at[i];
        }
    }
    measured.nodes++;
    if (node->model != 0) {
        const float far = skies_scene_model_reach((const NjChunkModel *)HOST(node->model));
        float scale = 0.0f; /* squared, the largest of the three axes' */
        for (int i = 0; i < 3; i++) {
            const float axis = m[i] * m[i] + m[4 + i] * m[4 + i] + m[8 + i] * m[8 + i];
            scale = axis > scale ? axis : scale;
        }
        measured.reach = fmaxf(measured.reach, far * sqrtf(scale));
        measured.unknown |= far < 0.0f;
    }
}

/* Whether all of the item was out of the view as the models are culled (the scene path's margin
 * included): a ball round every node's place, wide enough for the model that reaches furthest from
 * its node. Models without the cull flag are drawn all the same, but off the picture. */
static int out_of_sight(void) {
    float center[3], half = 0.0f;
    if (measured.nodes == 0 || measured.unknown || measured.reach <= 0.0f) {
        return 0;
    }
    for (int i = 0; i < 3; i++) {
        const float side = 0.5f * (measured.high[i] - measured.low[i]);
        center[i] = 0.5f * (measured.high[i] + measured.low[i]);
        half += side * side;
    }
    return skies_cull_test_view_sphere(center, sqrtf(half) + measured.reach);
}

/* The size as a part of the picture's height; SKIES_POSE_UNSEEN when it was out of sight;
 * 0 when it is not known: nothing was measured, the
 * projection has no perspective, or a part of it is beside or behind the eye. */
static float measured_size(void) {
    const float nearest = -(measured.high[2] + measured.reach);
    float extent = 0.0f;
    if (out_of_sight()) {
        return SKIES_POSE_UNSEEN;
    }
    if (measured.nodes == 0 || measured.unknown || measured.reach <= 0.0f || model_projection[3][2] == 0.0f || nearest <= 0.0f) {
        return 0.0f;
    }
    for (int i = 0; i < 3; i++) {
        extent = fmaxf(extent, measured.high[i] - measured.low[i]);
    }
    return (extent + 2.0f * measured.reach) * fabsf(model_projection[1][1]) / (2.0f * nearest);
}

/* The node hook while an item is drawn with poses=1 (true poses, scene_pose.c): how large the item
 * is in the tick, and the nodes a battle or an actor hangs things on, and where they are drawn,
 * in the pose and in the tick. */
static const SkiesSceneItem *hand_item;
static int noting_hands;
static void (*game_hook)(void *node); /* the game's, while note_node stands in for it (skies_scene_in_turn); or NULL */
static void note_node(void *node) {
    float matrix[12];
    if (game_hook != NULL && !skies_scene_posing) {
        game_hook(node);
    }
    const int hand = noting_hands && (in_turn ? skies_attachment_wants_matrix(node) : skies_battle_wants_matrix(node));
    if (skies_scene_posing && !hand) {
        return;
    }
    render_matrix_copy_current_out(matrix);
    if (!skies_scene_posing) {
        measure_node((const NjObject *)node, matrix);
        if (unseen_items == UNSEEN_CHECKED && ball.known) {
            check_ball((const NjObject *)node, matrix);
        }
    }
    if (hand) {
        skies_pose_hand(node, hand_item->index + 1, item_matrix(hand_item), matrix, skies_scene_posing);
    }
}

static int moment_of(int kind, const void *arguments, SkiesPoseMoment *moment);
extern int32_t motion_tree_scan_enabled; /* a tree's first draw notes what its models hold (motion.c) */

/*
 * judge_item (port; the scene path, unseen=).
 * Game: draws every character and moving thing wherever it is; only models with the cull flag are tested.
 * In: an item about to be drawn, its state in place (the projection and the view's sides are read there).
 * Out: ball: the ball that holds it in any pose of its motion, and whether that is out of sight, by the engine's own
 *   test with the scene path's margin. Not known for what no motion animates.
 * Side effects: none on the game.
 * Confirmed: unseen=check over the 29 replay sessions (2026-12-24): 2,879,061 judged, 1,433,331 out of sight, no node
 *   outside its ball. unseen=1 leaves the random stream as it was in shop, ja-battle and s35-sail.
 */
static void judge_item(const SkiesSceneItem *item, const void *arguments) {
    const float *const m = item_matrix(item);
    const NjObject *tree;
    SkiesPoseMoment moment;
    float reach;
    ball.known = ball.out = 0;
    if (m == NULL || model_projection[3][2] == 0.0f || !moment_of((int)item->desc->kind, arguments, &moment)) {
        return;
    }
    tree = drawn_by((int)item->desc->kind, arguments).tree;
    if (tree == NULL || (motion_tree_scan_enabled != 0 && (tree->flags & 0x10000) == 0)) {
        return;
    }
    unseen_counts.judged++;
    reach = skies_scene_tree_reach(tree, &moment, ticks_recorded);
    if (!(reach > 0.0f)) {
        unseen_counts.not_told++;
        return;
    }
    for (int i = 0; i < 3; i++) {
        ball.center[i] = m[3 + i * 4];
    }
    ball.radius = reach * sqrtf(longest_axis(m));
    ball.known = 1;
    ball.out = skies_cull_test_view_sphere(ball.center, ball.radius);
    unseen_counts.out += (unsigned long long)ball.out;
}

static void find_way_back(uint32_t view);

static unsigned int carried_by; /* the item that carries the one about to be drawn, neither of them posed (draw_pose) */

/* Draws an item once, with the arguments `arguments` (its own, or its pose's), through `matrix`
 * (NULL: its own). */
static void draw_item_as(const SkiesSceneItem *item, const void *arguments, const float *matrix) {
    static uint8_t saved[8192];
    static uint8_t list_copy[8] __attribute__((aligned(8)));
    static uint8_t strip_vertices[4096 * 24] __attribute__((aligned(16)));
    static uint8_t strip_texture_set[8] __attribute__((aligned(8)));
    const uint8_t *mine[PIECES];
    uint8_t drifted[PIECES]; /* the pieces put in place, in order (the texture list is not among them) */
    int drifts = 0, any_drifted = 0;
    void *live_list = skies_texture_list;
    void (*const hook)(void *) = node_draw_hook;

    /* The scene's own graphics calls (the item's marks, sending a piece, the draw) are not the game's. */
    drawing = 1;
    skies_scene_live = 0;
    find_way_back(item->desc->view);
    skies_frame_rate_item(item->index + 1, (void *)(uintptr_t)item->desc->owner,
                          item->desc->view < VIEWS_MAX ? views[item->desc->view] : NULL, item_matrix(item));
    if (carried_by != 0 && !skies_scene_posing) {
        skies_frame_rate_pose_with(carried_by);
    }
    /* What the hook copies was copied when the item was recorded, or is read after this very draw: the tick's, never a
     * pose's. */
    node_draw_hook = in_turn && !skies_scene_posing ? hook : NULL;
    game_hook = node_draw_hook;
    measured.nodes = 0;
    ball.known = ball.out = 0;
    noting_hands = 0;
    if (((true_poses && skies_frame_rate_pictures() > 1) || unseen_items == UNSEEN_CHECKED) && item_matrix(item) != NULL) {
        hand_item = item;
        noting_hands = true_poses && skies_frame_rate_pictures() > 1 &&
                       (in_turn || hook == battle_motion_matrix_apply_for_handle);
        measured.reach = 0.0f;
        measured.unknown = 0;
        node_draw_hook = note_node;
    }

    /* Put the item's engine state where the engine reads it, keeping the live values. */
    sending = 1;
    item_pieces(item, matrix, mine);
    for (int i = 0; i < PIECES; i++) {
        if (mine[i] == NULL) {
            continue;
        }
        if (i == TEXTURE_LIST_PIECE) {
            /* The list is often on the caller's stack, gone by now: draw from a copy of it.
             * A null list is carried as zeros, which no list holds (a count of 0). */
            static const uint8_t zeros[8];
            int other;
            if (memcmp(mine[i], zeros, 8) == 0) {
                skies_texture_list = NULL;
                other = live_list != NULL;
            } else {
                other = live_list == NULL;
                if (!other) {
                    uint8_t live[8];
                    read_texture_list(live_list, live);
                    other = memcmp(live, mine[i], 8) != 0;
                }
                memcpy(list_copy, mine[i], 8);
                skies_texture_list = list_copy;
            }
            if (other) {
                any_drifted = 1;
                piece_drift[i]++;
            }
            continue;
        }
        if (!same(home(i), mine[i], pieces[i].size)) {
            piece_drift[i]++;
            if (!piece_dropped[i]) {
                drifted[drifts++] = (uint8_t)i;
            }
        }
    }
    {
        /* Save every drifted piece's live value, then write the item's. */
        unsigned at = 0;
        int kept = 0;
        for (int d = 0; d < drifts; d++) {
            const int i = drifted[d];
            if (at + pieces[i].size > sizeof(saved)) {
                continue;
            }
            memcpy(saved + at, home(i), pieces[i].size);
            at += pieces[i].size;
            put(i, mine[i]);
            drifted[kept++] = (uint8_t)i;
        }
        drifts = kept;
    }
    any_drifted |= drifts != 0;
    if (resend) {
        send_state();
    } else if (any_drifted) {
        forget_loaded();
    }
    sending = 0;
    if (check_models && skies_scene_posing == 0) {
        const Drawn drawn = drawn_by((int)item->desc->kind, arguments);
        if (drawn.tree != NULL || drawn.model != NULL) {
            check_item(item, drawn);
        }
    }
    /* A pose is only drawn for what was in sight, hands are noted as their character is drawn, and what the game
     * reads back has to be drawn, seen or not. */
    left_ball = 0;
    if (unseen_items != UNSEEN_DRAWN && !skies_scene_posing && !noting_hands && !in_turn) {
        judge_item(item, arguments);
        left_out_this_tick |= ball.out && unseen_items == UNSEEN_LEFT_OUT;
    } else if (unseen_items != UNSEEN_DRAWN && !skies_scene_posing) {
        unseen_counts.hands++;
    }
    switch (ball.out && unseen_items == UNSEEN_LEFT_OUT ? (int)KIND_COUNT : (int)item->desc->kind) {
    case KIND_MODEL: {
        const ModelArgs *a = (const ModelArgs *)arguments;
        model_draw_with_staged_command(a->kind, (int)a->handle);
        break;
    }
    case KIND_MOTIONS: {
        const MotionArgs *a = (const MotionArgs *)arguments;
        model_draw_with_motions(a->kind, a->handle, a->amount, a->value0, a->value1);
        break;
    }
    case KIND_STRIP: {
        const StripArgs *a = (const StripArgs *)arguments;
        const SkiesSceneSection *vertices = section_of(item, SECTION_RECORD);
        if (vertices != NULL && vertices->size <= sizeof(strip_vertices)) {
            memcpy(strip_vertices, vertices->bytes, vertices->size);
            if (a->has_texture_set) {
                memcpy(strip_texture_set, a->texture_set, sizeof(strip_texture_set));
            }
            switch (a->form) {
            case SKIES_SCENE_STRIP_TEXTURED:
                effect_draw_textured_strip(a->has_texture_set ? strip_texture_set : NULL, a->index, strip_vertices,
                                           a->count, a->mode, a->flags);
                break;
            case SKIES_SCENE_STRIP_DEPTH_TEXTURED:
                effect_draw_depth_textured_strip(a->has_texture_set ? strip_texture_set : NULL, a->index,
                                                 strip_vertices, a->count, a->mode, a->flags);
                break;
            case SKIES_SCENE_STRIP_COLOURED:
                effect_draw_coloured_strip(strip_vertices, a->count, a->mode, a->flags);
                break;
            default:
                effect_draw_depth_coloured_strip(strip_vertices, a->count, a->mode, (uint32_t)a->flags);
                break;
            }
        }
        break;
    }
    case KIND_COLOURED: {
        const ColouredArgs *a = (const ColouredArgs *)arguments;
        const SkiesSceneSection *record = section_of(item, SECTION_RECORD);
        if (record != NULL && record->size == a->vertices * COLOURED_VERTEX + a->strips * sizeof(int32_t)) {
            const uint8_t *vertices = (const uint8_t *)record->bytes;
            const int32_t *counts = (const int32_t *)(vertices + (size_t)a->vertices * COLOURED_VERTEX);
            if (a->space == 2) {
                const unsigned int overlay = skies_scene_overlay;
                skies_scene_overlay = a->overlay;
                primitive_coloured_strip_2d(vertices, counts[0], a->enabled);
                skies_scene_overlay = overlay;
                break;
            }
            primitive_begin_coloured_strip_3d(a->enabled);
            for (uint32_t i = 0; i < a->strips; i++) {
                primitive_draw_coloured_strip_3d(vertices, counts[i]);
                vertices += (size_t)counts[i] * COLOURED_VERTEX;
            }
            primitive_end_coloured_strip_3d();
        }
        break;
    }
    case KIND_TEXTURED: {
        const TexturedArgs *a = (const TexturedArgs *)arguments;
        const SkiesSceneSection *vertices = section_of(item, SECTION_RECORD);
        if (vertices != NULL && vertices->size == (uint32_t)a->count * TEXTURED_VERTEX) {
            if (a->space == 2) {
                const unsigned int overlay = skies_scene_overlay;
                /* A full-screen picture keeps its shape under --widescreen: its drawer's mode
                 * (effect_quad_draw_fullscreen) is over by now, and without it the boot intro's
                 * text was stretched from the tick its clouds appeared (2.0.0, 2026-12-28). */
                const int picture = skies_widescreen_picture(a->picture);
                skies_scene_overlay = a->overlay;
                primitive_textured_strip_2d(vertices->bytes, a->count, a->enabled);
                skies_scene_overlay = overlay;
                skies_widescreen_picture(picture);
            } else {
                primitive_textured_strip_3d(vertices->bytes, a->count, a->enabled);
            }
        }
        break;
    }
    case KIND_TREE: {
        const TreeArgs *a = (const TreeArgs *)arguments;
        switch (a->drawer) {
        case SKIES_SCENE_TREE_SHAPED:
            motion_draw_tree_with_shape(a->tree, a->motion, a->shape, a->value);
            break;
        case SKIES_SCENE_TREE_SET3:
            motion_draw_tree_set3(a->tree, a->motion, a->value);
            break;
        default:
            motion_draw_tree_set2(a->tree, a->motion, a->value);
            break;
        }
        break;
    }
    case KIND_BLENDED: {
        const BlendedArgs *a = (const BlendedArgs *)arguments;
        uint32_t values[4], pair[4];
        memcpy(values, a->values, sizeof(values));
        memcpy(pair, a->pair, sizeof(pair));
        model_draw_blended_motions((uint32_t)a->kind, a->handle, a->value, a->has_values ? values : NULL,
                                   a->has_pair ? pair : NULL);
        break;
    }
    case KIND_NODES: {
        const NodesArgs *a = (const NodesArgs *)arguments;
        const LiveCamera camera = live_camera;
        live_camera.rotation_x = a->camera_x;
        live_camera.rotation_y = a->camera_y;
        live_camera.roll = a->camera_roll;
        ninja_tree_draw_staged(a->x, a->y, a->z, a->selector, a->node);
        live_camera.rotation_x = camera.rotation_x;
        live_camera.rotation_y = camera.rotation_y;
        live_camera.roll = camera.roll;
        break;
    }
    case KIND_STAGED: {
        const StagedArgs *a = (const StagedArgs *)arguments;
        SkiesSceneStaged staged = a->staged;
        uint32_t link[4], shape_link[4];
        if (a->has_link) {
            memcpy(link, a->link, sizeof(link));
            staged.motion_link = link;
        }
        if (a->has_shape_link) {
            memcpy(shape_link, a->shape_link, sizeof(shape_link));
            staged.link_shape_motion = shape_link;
        }
        skies_scene_draw_staged(&staged);
        break;
    }
    case KIND_CHUNKS: {
        const ChunksArgs *a = (const ChunksArgs *)arguments;
        switch (a->drawer) {
        case SKIES_SCENE_CHUNKS_LIT:
            chunk_cpu_draw_tree_lit_bank1(a->tree);
            break;
        case SKIES_SCENE_CHUNKS_EFFECT:
            chunk_cpu_draw_tree_effect(a->tree);
            break;
        default:
            chunk_cpu_draw_tree_plain(a->tree);
            break;
        }
        break;
    }
    case KIND_RECT: {
        /* The rectangle's colours are globals of its own, set by several calls before it: the
         * live ones go back after it. Its begin loads the screen's projection. */
        const RectArgs *a = (const RectArgs *)arguments;
        const int32_t one_colour = sprite_rect_one_colour;
        const uint32_t colour = sprite_rect_colour, second_colour = sprite_rect_second_colour;
        void *const blend = sprite_rect_blend;
        const unsigned int overlay = skies_scene_overlay;
        float rect[8];
        memcpy(rect, a->rect, sizeof(rect));
        sprite_rect_one_colour = a->one_colour;
        sprite_rect_colour = a->colour;
        sprite_rect_second_colour = a->second_colour;
        skies_scene_overlay = a->overlay;
        sprite_rect_begin(a->blend);
        sprite_rect_draw(rect, a->z);
        skies_scene_overlay = overlay;
        sprite_rect_one_colour = one_colour;
        sprite_rect_colour = colour;
        sprite_rect_second_colour = second_colour;
        sprite_rect_blend = blend;
        break;
    }
    default:
        break;
    }
    /* through the item's own projection, still in place */
    drawn_size = ball.out && unseen_items == UNSEEN_LEFT_OUT ? SKIES_POSE_UNSEEN : measured_size();
    if (left_ball) {
        unseen_counts.outside_items++;
        unseen_counts.wrong += (unsigned long long)(ball.out && !out_of_sight());
    }
    /* What the draw changed (leaks, for the counts), then the drifted pieces' live values back. */
    sending = 1;
    for (int i = 0; stats_every != 0 && i < PIECES; i++) {
        if (mine[i] != NULL && i != TEXTURE_LIST_PIECE && !same(home(i), mine[i], pieces[i].size)) {
            piece_leak[i]++;
        }
    }
    if (TEXTURE_LIST_PIECE >= 0 && mine[TEXTURE_LIST_PIECE] != NULL) {
        /* A draw that selects another list leaves it selected, as without the scene;
         * one that did not puts back the live list. */
        if (skies_texture_list == list_copy || skies_texture_list == NULL) {
            skies_texture_list = live_list;
        } else {
            piece_leak[TEXTURE_LIST_PIECE]++;
            if (skies_texture_list == strip_texture_set) {
                /* A strip selects its own set: leave the caller's, as without the scene. */
                skies_texture_list = ((const StripArgs *)arguments)->resource;
            }
        }
    }
    {
        unsigned at = 0;
        for (int d = 0; d < drifts; d++) {
            const int i = drifted[d];
            restore(i, saved + at, mine[i]);
            at += pieces[i].size;
        }
    }
    if (resend) {
        send_state();
    } else if (any_drifted) {
        forget_loaded();
    }
    sending = 0;
    skies_frame_rate_item_done();
    node_draw_hook = hook;
    drawing = 0;
    skies_scene_live = tick_recording;
}

/* ---- true poses (scene_pose.c) ---- */

static const void *known(GuestPtr address) { return address != 0 ? HOST(address) : NULL; }

/* The length in frames of a motion, from past its file header where it has one; 0 not known. */
static float motion_length(const void *motion) {
    const uint32_t *header;
    uint32_t frames;
    if (motion == NULL) {
        return 0.0f;
    }
    header = (const uint32_t *)model_chunk_skip_known_header((void *)motion);
    frames = header != NULL ? header[1] : 0;
    return frames < 0x100000 ? (float)frames : 0.0f;
}

static void add_clock(SkiesPoseMoment *moment, float at, float length) {
    moment->clock[moment->clocks].at = at;
    moment->clock[moment->clocks++].length = length;
}

/* Two motions by their addresses and their frame numbers, as a motion link and
 * model_draw_blended_motions have them. */
static void add_link(SkiesPoseMoment *moment, int first, const uint32_t link[4]) {
    float frames[2];
    memcpy(frames, link + 2, sizeof(frames));
    for (int i = 0; i < 2; i++) {
        moment->motion[first + i] = known(link[i]);
        add_clock(moment, frames[i], motion_length(moment->motion[first + i]));
    }
}

static void put_link(uint32_t link[4], const SkiesPoseMoment *moment, int *clock) {
    const float frames[2] = {moment->clock[*clock].at, moment->clock[*clock + 1].at};
    memcpy(link + 2, frames, sizeof(frames));
    *clock += 2;
}

/* What an item's draw is posed by; 0 when nothing animates it. */
static int moment_of(int kind, const void *arguments, SkiesPoseMoment *moment) {
    memset(moment, 0, sizeof(*moment));
    switch (kind) {
    case KIND_MOTIONS: {
        const MotionArgs *a = (const MotionArgs *)arguments;
        moment->motion[0] = a->value0;
        moment->motion[1] = a->value1;
        add_clock(moment, a->amount, motion_length(a->value0));
        return a->value0 != NULL;
    }
    case KIND_TREE: {
        const TreeArgs *a = (const TreeArgs *)arguments;
        moment->motion[0] = a->motion;
        moment->motion[1] = a->shape;
        add_clock(moment, a->value, motion_length(a->motion));
        return a->motion != NULL;
    }
    case KIND_BLENDED: {
        const BlendedArgs *a = (const BlendedArgs *)arguments;
        if (!a->has_values) {
            return 0;
        }
        add_link(moment, 0, a->values);
        if (a->has_pair) {
            add_link(moment, 2, a->pair);
        }
        add_clock(moment, a->value, 0.0f);
        return 1;
    }
    case KIND_STAGED: {
        const StagedArgs *a = (const StagedArgs *)arguments;
        if ((a->staged.command & STAGED_MODELS) != 0) {
            return 0;
        }
        if (a->has_link) {
            add_link(moment, 0, a->link);
            if (a->has_shape_link) {
                add_link(moment, 2, a->shape_link);
            }
            add_clock(moment, a->staged.scalar, 0.0f);
            return 1;
        }
        moment->motion[0] = a->staged.motion;
        moment->motion[1] = a->staged.shape_motion;
        add_clock(moment, a->staged.scalar, motion_length(a->staged.motion));
        return a->staged.motion != NULL;
    }
    default:
        return 0;
    }
}

/* The item's arguments with another moment in them. */
static void put_moment(int kind, void *arguments, const SkiesPoseMoment *moment) {
    int clock = 0;
    switch (kind) {
    case KIND_MOTIONS:
        ((MotionArgs *)arguments)->amount = moment->clock[0].at;
        break;
    case KIND_TREE:
        ((TreeArgs *)arguments)->value = moment->clock[0].at;
        break;
    case KIND_BLENDED: {
        BlendedArgs *a = (BlendedArgs *)arguments;
        put_link(a->values, moment, &clock);
        if (a->has_pair) {
            put_link(a->pair, moment, &clock);
        }
        a->value = moment->clock[clock].at;
        break;
    }
    default: {
        StagedArgs *a = (StagedArgs *)arguments;
        if (a->has_link) {
            put_link(a->link, moment, &clock);
            if (a->has_shape_link) {
                put_link(a->shape_link, moment, &clock);
            }
        }
        a->staged.scalar = moment->clock[clock].at;
        break;
    }
    }
}

/* Whether an item of the kind is drawn through its matrix. A strip's points are in the view, or on the screen, already:
 * its matrix is what the item before it left, often one on a hand. The white of a spell (battle_texture_flash_task,
 * moves0145 tick 16957), taken for held by it, was put under the half-way camera and covered part of the picture. */
static int drawn_through_matrix(int kind) {
    return kind != KIND_STRIP && kind != KIND_COLOURED && kind != KIND_TEXTURED && kind != KIND_RECT;
}

/* Draws an item posed half way between the last tick and this one, for the pictures between the
 * two: one that a motion animates, or one that hangs on a hand of a character that was. The draws are kept, not made; what they left of the deferred lists' arena is
 * free again, since a list recorded meanwhile was called at once (skies_scene_pose_list). */
static void draw_pose(const SkiesSceneItem *item, const SkiesSceneSection *args) {
    union {
        MotionArgs motions;
        TreeArgs tree;
        BlendedArgs blended;
        StagedArgs staged;
    } half_args;
    SkiesPoseMoment now, half;
    float held[12]; /* where the hand it hangs on has it in the pose */
    unsigned int carrier = 0;
    int on_pose = 0;
    const int kind = (int)item->desc->kind;
    const int animated = moment_of(kind, args->bytes, &now) && args->size <= sizeof(half_args) &&
                         skies_pose_half(item->desc, (NjObject *)drawn_by(kind, args->bytes).tree, &now, small_items, &half);
    if (item_matrix(item) != NULL && drawn_through_matrix(kind)) {
        carrier = skies_pose_held(item->desc, item->index + 1, item_matrix(item), held, &on_pose);
        if (!on_pose) {
            carried_by = animated ? 0 : carrier;
            carrier = 0;
        }
    }
    if (!animated && carrier == 0) {
        return;
    }
    if (skies_frame_rate_pose(1)) {
        const int first_list = deferred_list_recorded;
        const void *arguments = args->bytes;
        if (animated) {
            memcpy(&half_args, args->bytes, args->size);
            put_moment(kind, &half_args, &half);
            arguments = &half_args;
        }
        if (carrier != 0) {
            skies_frame_rate_pose_with(carrier);
        }
        skies_scene_posing_step = animated ? half.step : 0.0f;
        skies_scene_posing = 1;
        draw_item_as(item, arguments, carrier != 0 ? held : NULL);
        skies_scene_posing = 0;
        deferred_list_recorded = first_list;
        skies_frame_rate_pose(0);
    }
    if (animated) {
        skies_pose_done();
    }
}

/*
 * skies_scene_pose_list (port; the scene path, poses=1).
 * Game: deferred_register_list, in place of filing a list, while an item is drawn posed half
 *   way between two ticks.
 * In: the list's file (display_list_play_block).
 * Out: none.
 * Side effects: calls the list, so its draws are kept with the pose's; what the GPU holds is
 *   put back after it, and the engine loads its own again.
 * Confirmed: ja-battle, ticks 8800 to 10449 (2026-12-24): all 3,538,837 draws of the ticks
 *   themselves are the same with poses on and off.
 */
void skies_scene_pose_list(void *file) {
    skies_frame_rate_pose_list(1);
    fn_8024DE18(); /* as deferred_replay_sorted does before each */
    display_list_play_block(file);
    skies_frame_rate_pose_list(0);
    forget_loaded();
}

/*
 * draws_over_clouds (port; the scene path, in a flush whose effects wait for the real clouds).
 * Game: a battle's fires, glows and trails are blended and write no depth; its stage and backdrop write it. Drawn in their turn they
 *   come before the clouds, which find open sky where they are and paint over them: a flame swing or a potion's light showed only
 *   before something solid (Windows and Mac, 2026-12-31, d08f1503).
 * In: an item of the scene and its arguments.
 * Out: 1 when it is to be drawn after the clouds: the game writes no depth for it, by its flags (0x4000, of a strip or a staged
 *   command that is drawn at once) or by the depth mode it is drawn under. Not one so large that it is a sky's own, nor one whose
 *   draw files it in the sorted lists, where deferred_register_list tells, nor a field's mist round the camera.
 * Side effects: none.
 * Confirmed: as skies_scene_draw_late. Map 247's fire is quads drawn at once and its mist the same quads round the camera; Bluheim's glow there,
 *   2,284 units off or more, is kept (Mac, 2026-12-31, 2ebe3593).
 */
static int draws_over_clouds(const SkiesSceneItem *item, const void *arguments) {
    const float largest = 1200.0f; /* MinBackdropRadius, real_clouds.cpp */
    const SkiesSceneItemDesc *desc = item->desc;
    const uint8_t *mine[PIECES];
    const GxZMode *depth = NULL;
    unsigned int word = 0x80000, extra = 0, flags = 0;
    float across = 0.0f;
    int as_set, mist;

    item_pieces(item, NULL, mine);
    for (int i = 0; i < PIECES; i++) {
        if (mine[i] == NULL) {
            continue;
        }
        if (pieces[i].where == at_gx_zmode) {
            depth = (const GxZMode *)mine[i];
        } else if (pieces[i].where == at_render_flags) {
            memcpy(&word, mine[i], sizeof(word));
        } else if (pieces[i].where == at_render_flags_extra) {
            memcpy(&extra, mine[i], sizeof(extra));
        }
    }
    as_set = depth != NULL && !depth->update;
    mist = main_mode != 7 && desc->placed && skies_mist_round_camera(desc->at);
    switch (desc->kind) {
    case KIND_STRIP: {
        const StripArgs *a = (const StripArgs *)arguments;
        return a->mode != 0 && (a->flags & 0x1000) == 0 && ((a->flags & 0xC000) == 0x4000 || as_set) && !mist;
    }
    case KIND_COLOURED:
    case KIND_TEXTURED:
        return as_set && !mist;
    case KIND_MODEL:
        flags = (unsigned int)((const ModelArgs *)arguments)->kind;
        break;
    case KIND_MOTIONS:
        flags = (unsigned int)((const MotionArgs *)arguments)->kind;
        break;
    case KIND_BLENDED:
        flags = (unsigned int)((const BlendedArgs *)arguments)->kind;
        break;
    case KIND_STAGED:
        flags = ((const StagedArgs *)arguments)->staged.render_flags;
        break;
    case KIND_TREE:
    case KIND_NODES:
    case KIND_CHUNKS:
        word = 0x80000; /* drawn without a staged command */
        extra = 0;
        break;
    default:
        return 0;
    }
    if (desc->placed) { /* its middle, and a point its radius off */
        for (int i = 0; i < 3; i++) {
            const float d = desc->at[1][i] - desc->at[0][i];
            across += d * d;
        }
        if (across >= largest * largest) {
            return 0;
        }
    }
    switch (skies_staged_depth(flags, word, extra)) {
    case SKIES_STAGED_NO_DEPTH:
        return 1;
    case SKIES_STAGED_AS_SET:
        return as_set;
    default:
        return 0;
    }
}

/* Whether a strip is of the set of 20 pictures that map 247's mist round the camera is drawn from. The puffs round Bluheim, of a set of 16,
 * cross skies_mist_round_camera's limit for a tick or two as they grow, and blinked. */
static int of_near_mist(const SkiesSceneItem *item, const void *arguments) {
    const StripArgs *a = (const StripArgs *)arguments;
    uint32_t pictures = 0;
    if (item->desc->kind == KIND_STRIP && a->has_texture_set) {
        memcpy(&pictures, a->texture_set + 4, sizeof(pictures));
    }
    return pictures == 20;
}

static int item_drawing; /* an item is being drawn */
void skies_gx_end(void); /* src/sdk/gx_draw.c */

static void draw_item(const SkiesSceneItem *item, void *user) {
    const SkiesSceneSection *args = section_of(item, SECTION_ARGS);
    (void)user;
    if (args == NULL) {
        return;
    }
    if ((item->desc->kind == KIND_STRIP || item->desc->kind == KIND_TEXTURED || item->desc->kind == KIND_COLOURED) &&
        item->desc->view != SKIES_SCENE_NO_VIEW && item->desc->placed && skies_mist_left_out() && skies_clouds_laid() &&
        of_near_mist(item, args->bytes) && skies_mist_round_camera(item->desc->at)) {
        return;
    }
    if (effects_wait == EFFECTS_KEPT) {
        const int screen = item->desc->view == SKIES_SCENE_NO_VIEW;
        if (screen && scene_began && late_screen_count < LATE_MOST) {
            late_screen[late_screen_count++] = item->index; /* it lies over the scene, and over what waits of it */
            return;
        }
        if (!screen && late_thing_count < LATE_MOST && !skies_effects_in_turn() && draws_over_clouds(item, args->bytes)) {
            late_things[late_thing_count++] = item->index;
            scene_began = 1; /* a sheet over the picture may write depth, and must not come before it */
            return;
        }
        scene_began |= !screen;
    }
    if (skies_scene_pending() != 0 || flush_mode != FLUSH_ITEM) {
        items_late++;
    }
    run_held(item->index);
    redo_edits(item->index);
    item_drawing = 1;
    if (true_poses && skies_frame_rate_pictures() > 1) {
        draw_pose(item, args);
        draw_item_as(item, args->bytes, NULL);
        carried_by = 0;
        skies_pose_size(drawn_size);
    } else {
        draw_item_as(item, args->bytes, NULL);
    }
    skies_gx_end(); /* a run of strips ends with its item */
    item_drawing = 0;
    items_drawn++;
}

/* ---- the hooks the port calls ---- */

/* Whether a strip may be joined to the one before it (src/sdk/gx_draw.c). */
int skies_scene_drawing_item(void) { return item_drawing && skies_frame_rate_pictures() > 1; }

/* skies_gx_end (src/sdk/gx_draw.c): every graphics call the game makes passes here first. */
void skies_scene_gx(void) {
    if (!drawing && tick_recording && flush_mode == FLUSH_GX) {
        flush();
    }
}

/* skies_frame_rate_task (src/features/graphics/frame_rate.c): around each task callback. */
void skies_scene_task(void *task) {
    if (!enabled || drawing) {
        return; /* drawing: the replay's marks round an item's display lists, not a callback */
    }
    if (task != current_task && tick_recording && (flush_mode == FLUSH_GX || flush_mode == FLUSH_TASK)) {
        flush();
    }
    current_task = task;
}

/* render_camera_look_through (src/engine/render/camera.c): the view it loaded. */
void skies_scene_view_mark(const float *view) {
    if (tick_recording) {
        current_view = skies_scene_view(view);
        if (current_view < VIEWS_MAX) {
            memcpy(views[current_view], view, sizeof(views[0]));
        }
    }
}

/* The camera of the last tick, against the one an item of this tick is drawn under (skies_scene_never_seen). */
static float view_before[12];
static unsigned view_before_tick; /* the tick it is of; 0 none */
static float back_a_tick[12]; /* from the view being drawn under to the last tick's */
static int knows_way_back;

/* Before an item is drawn: on the world map, where the camera's last step takes what stands still. */
static void find_way_back(uint32_t view) {
    static uint32_t of_view;
    static unsigned of_tick;
    const float *now, *before = view_before;
    if (skies_scene_cull_margin <= 0.0f || *(int32_t *)(party_route + 4) != 0x63 || view >= VIEWS_MAX ||
        view_before_tick == 0 || view_before_tick + 1 != tick_frame) {
        knows_way_back = 0;
        return;
    }
    if (knows_way_back && of_view == view && of_tick == tick_frame) {
        return;
    }
    now = views[view];
    for (int row = 0; row < 3; row++) {
        float along = 0.0f;
        for (int column = 0; column < 3; column++) { /* a view only turns and moves: its inverse turn is its transpose */
            back_a_tick[row * 4 + column] = before[row * 4 + 0] * now[column * 4 + 0] + before[row * 4 + 1] * now[column * 4 + 1] +
                                            before[row * 4 + 2] * now[column * 4 + 2];
            along += back_a_tick[row * 4 + column] * now[column * 4 + 3];
        }
        back_a_tick[row * 4 + 3] = before[row * 4 + 3] - along;
    }
    of_view = view;
    of_tick = tick_frame;
    knows_way_back = 1;
}

/* How far a ball lies outside the picture, as a share of its width or height; 0 or less when it reaches in. */
static float outside_by(float x, float y, float z, float radius) {
    const float depth = radius - z, scale = projection_state.scale_x, down = -projection_state.scale_y;
    const float width = view_frustum.right - view_frustum.left, height = view_frustum.bottom - view_frustum.top;
    float side, upright;
    if (depth <= 0.0f) {
        return 1.0f; /* behind the camera */
    }
    side = fmaxf(scale * (x - radius) / depth - view_frustum.right, view_frustum.left - scale * (x + radius) / depth);
    upright = fmaxf(down * (-y - radius) / depth - view_frustum.bottom, view_frustum.top - down * (-y + radius) / depth);
    return fmaxf(side / width, upright / height);
}

/*
 * skies_scene_never_seen (port; --fps with the scene path).
 * Game: the cull test (skies_cull_test_view_sphere, src/engine/render/chunk_cpu.c), for a ball that is out of sight by
 *   no more than the margin the scene path adds.
 * In: the ball's centre in the view being drawn under, its radius.
 * Out: 1 when no picture can show it: it was out of sight last tick, and at twice the camera's last step and a hundredth
 *   of the picture more it is out of sight in the next. 0 otherwise, and always off the world map.
 * Side effects: none.
 * Confirmed: Mac, 2026-12-25, a flight among busy ship traffic (1,741 ticks): the margin kept 50.8 models a tick, this 11.9.
 *   Two models came into view the tick after it left them out (tick 1988, the camera turning from rest); the 51 pictures
 *   compared, that tick's among them, were the same to the pixel (the development notes, "Just out of sight").
 */
int skies_scene_never_seen(const float *center, float radius) {
    const float *m = back_a_tick;
    float out, was;
    if (!knows_way_back) {
        return 0;
    }
    out = outside_by(center[0], center[1], center[2], radius);
    if (out <= 0.0f) {
        return 0;
    }
    was = outside_by(m[0] * center[0] + m[1] * center[1] + m[2] * center[2] + m[3],
                     m[4] * center[0] + m[5] * center[1] + m[6] * center[2] + m[7],
                     m[8] * center[0] + m[9] * center[1] + m[10] * center[2] + m[11], radius);
    return was > 0.0f && out > 2.0f * fabsf(out - was) + 0.01f;
}

void skies_scene_barrier(void) {
    if (tick_recording && !drawing) {
        flush();
    }
}

/* The same before the sorted lists are played: what waits for the real clouds is left for skies_scene_draw_late, after them. */
void skies_scene_barrier_before_lists(void) {
    lists_follow = 1;
    skies_scene_barrier();
    lists_follow = 0;
}

/*
 * skies_scene_texture_released (port; the scene path).
 * Game: render_texture_release_record, before it lets a texture go: a screen closes its
 *   texture lists in the tick it still draws with them (the title does, on Start), and an
 *   item keeps its list's address, whose entries the release then clears.
 * In: none. Out: none.
 * Side effects: draws every waiting item, unless an item is being drawn or the game is
 *   recording a display list, which would take their commands.
 * Confirmed: the title's crash with flush=tick at frame 512 (2026-12-22).
 */
void skies_scene_texture_released(void) {
    if (tick_recording && !drawing && !skies_gx_recording() && skies_scene_pending() != 0) {
        flushed_for_release++;
        flush();
    }
}

/*
 * settle_alpha_test (port; the scene path, unseen=1).
 * Game: a plain coloured quad (pipeline presets 4 and 5: the fades) sets no alpha test and draws under the last
 *   model's. That is "greater than 0" or "always", which show the same colours for every alpha, or a cut-out's
 *   threshold (0x80, 0xC0), under which a faint fade is not drawn at all.
 * In: whether this tick left an item out: it may be the one that would have ended a threshold.
 * Out: none.
 * Side effects: in such a tick the GPU's test becomes "greater than 0", whatever it was. It isn't looked at: a call
 *   recorded into a display list takes effect only as the list is drawn.
 * Confirmed: see the development notes, "Out of sight".
 */
static void settle_alpha_test(void) {
    enum { GREATER = 4, AND = 0, ALWAYS = 7 };
    if (left_out_this_tick) {
        fn_802514C8(GREATER, 0, AND, ALWAYS, 0);
    }
    left_out_this_tick = 0;
}

/* main (src/game/system/main.c): the deferred lists have been drawn for the last time. */
void skies_scene_tasks_done(void) {
    skies_scene_barrier();
    settle_alpha_test();
    tasks_done = 1;
}

/*
 * skies_scene_in_turn (port; the scene path).
 * Game: actor_draw_attachments (src/game/field/script_targets.c), round the draw of an actor that holds something: a
 *   callback copies the matrices of its hands as they are drawn, and the call reads them straight after.
 * In: 1 before the draw, 0 after it.
 * Out: none.
 * Side effects: draws what waits, in the order of the calls. Between the two each draw is an item like any other, drawn
 *   within its call, in sight or not. With poses=1 the nodes the actor holds things at are noted (note_node), so what
 *   it holds goes with the hand in the pictures between two ticks. The callback runs in the tick's own draw alone.
 * Confirmed: ja-battle, ticks 7093 to 7110 (2026-12-25): Vyse with both swords drawn; every tick's own picture is the same as
 *   before the function, and he is whole in the pictures between two ticks
 */
void skies_scene_in_turn(int on) {
    skies_scene_barrier();
    in_turn = on;
}

void skies_scene_at_once(int on) {
    if (on) {
        skies_scene_barrier(); /* in the order of the calls */
    }
    at_once = on;
}

static void log_stats(void) {
    SkiesSceneStats s;
    if (ticks_recorded == 0) {
        return;
    }
    char line[2048];
    int n = 0;
    skies_scene_stats(&s);
    skies_log(SKIES_LOG_INFO, MODULE,
              "%u ticks recorded; last tick %u items (%u flushes, %u views), %llu bytes (args %llu, record %llu, "
              "matrix %llu, lights %llu, fog %llu, material %llu, context %llu, other %llu); most %u items, %llu "
              "bytes; average %.1f items, %.0f bytes; paired with the tick before %u, new %u, gone %u; changed "
              "since the tick before: args %u, record %u, matrix %u, lights %u, fog %u, material %u, context %u; "
              "refused %u",
              s.ticks, s.items, s.flushes, s.views, (unsigned long long)s.bytes,
              (unsigned long long)s.section_bytes[0], (unsigned long long)s.section_bytes[1],
              (unsigned long long)s.section_bytes[2], (unsigned long long)s.section_bytes[3],
              (unsigned long long)s.section_bytes[4], (unsigned long long)s.section_bytes[5],
              (unsigned long long)s.section_bytes[6], (unsigned long long)s.section_bytes[7], s.items_max,
              (unsigned long long)s.bytes_max, s.ticks ? (double)s.items_total / s.ticks : 0.0,
              s.ticks ? (double)s.bytes_total / s.ticks : 0.0, s.matched, s.new_items, s.gone, s.section_changed[0],
              s.section_changed[1], s.section_changed[2], s.section_changed[3], s.section_changed[4],
              s.section_changed[5], s.section_changed[6], s.refused);
    n += snprintf(line + n, sizeof(line) - (size_t)n, "items by kind:");
    for (int k = 0; k < KIND_COUNT; k++) {
        n += snprintf(line + n, sizeof(line) - (size_t)n, " %s %u (%llu taken)", kind_names[k], s.kind_items[k],
                      kind_taken[k]);
    }
    if (edits_kept != 0) {
        skies_log(SKIES_LOG_INFO, MODULE, "writes to models kept while items waited: %llu, %llu bytes", edits_kept,
                  edits_kept_bytes);
        edits_kept = edits_kept_bytes = 0;
    }
    if (check_models) {
        skies_log(SKIES_LOG_INFO, MODULE,
                  "models checked %llu; changed before their draw: nodes %llu, vertices %llu, strips %llu, texture "
                  "lists %llu",
                  models_checked, models_changed[PART_NODES], models_changed[PART_VERTICES],
                  models_changed[PART_STRIPS], models_changed[PART_TEXTURES]);
    }
    skies_log(SKIES_LOG_INFO, MODULE, "%s; drawn %llu, %llu of them after other work; null texture list %llu; walked for a battle's matrices %llu; drawn early for a texture's release %llu",
              line, items_drawn, items_late, texture_list_null, matrices_copied, flushed_for_release);
    n = snprintf(line, sizeof(line), "pieces drifted / leaked since the last line:");
    for (int i = 0; i < PIECES && n < (int)sizeof(line) - 80; i++) {
        if (piece_drift[i] != 0 || piece_leak[i] != 0) {
            n += snprintf(line + n, sizeof(line) - (size_t)n, " [%s] %s %llu/%llu", section_names[pieces[i].section],
                          pieces[i].name, piece_drift[i], piece_leak[i]);
        }
    }
    skies_log(SKIES_LOG_INFO, MODULE, "%s", line);
    memset(piece_drift, 0, sizeof(piece_drift));
    memset(piece_leak, 0, sizeof(piece_leak));
    memset(kind_taken, 0, sizeof(kind_taken));
    if (true_poses) {
        skies_pose_log();
    }
    if (unseen_items != UNSEEN_DRAWN) {
        skies_log(SKIES_LOG_INFO, MODULE,
                  "unseen: %llu animated items judged (%llu not judged: hands), %llu not told, %llu out of sight (%s); "
                  "%llu nodes of %llu items outside their ball, by %.4f of it at most, %llu of those items judged out of sight and in it",
                  unseen_counts.judged, unseen_counts.hands, unseen_counts.not_told, unseen_counts.out,
                  unseen_items == UNSEEN_CHECKED ? "drawn, checking" : "left out", unseen_counts.outside,
                  unseen_counts.outside_items, unseen_counts.outside_most, unseen_counts.wrong);
        memset(&unseen_counts, 0, sizeof(unseen_counts));
    }
    items_drawn = items_late = texture_list_null = matrices_copied = flushed_for_release = 0;
    log_others();
}

/* pump_events (src/host/vi.c): a frame opened, the tick about to run is `frame`. */
/* Logs where the game is whenever that changes (the first 400 times): main_mode and the
 * route (party_route: map number, route, area letter), to see which ticks record. */
static void log_where(unsigned int frame, int recording) {
    static int last_mode = -1, last_number = -1, last_route = -1, last_letter = -1, last_recording = -1;
    static unsigned lines;
    int number = *(int32_t *)(party_route + 0);
    int route = *(int32_t *)(party_route + 4);
    int letter = (int8_t)party_route[8];
    if (main_mode == last_mode && number == last_number && route == last_route && letter == last_letter &&
        recording == last_recording) {
        return;
    }
    last_mode = main_mode;
    last_number = number;
    last_route = route;
    last_letter = letter;
    last_recording = recording;
    if (lines++ < 400) {
        skies_log(SKIES_LOG_INFO, MODULE, "frame %u: main_mode %d, map %d, route %d (0x%x), area %d%s", frame, main_mode,
                  number, route, (unsigned)route, letter, recording ? ", recording" : "");
    }
}

static void log_stats(void);

/* A tick's number among those the scene can record: the ones a fight sat out don't count, so its
 * steps follow one another. */
static uint32_t scene_tick(unsigned int frame) { return frame - skies_slow_time_rested(); }

void skies_scene_frame_begin(unsigned int frame) {
    int was_recording;
    configure();
    if (!enabled) {
        return;
    }
    if (skies_slow_time_kind() == SLOW_REST) {
        /* The ring and the HUD alone, over the fight's last step (slow_time.c): drawn directly, so
         * the tick before the fight's next step is still its last one. */
        tick_recording = skies_scene_live = 0;
        skies_scene_cull_margin = 0.0f;
        return;
    }
    was_recording = tick_before_recorded = last_tick_recorded;
    copies = 0;
    trail_piece_count = 0;
    view_before_tick = 0;
    if (was_recording && current_view < VIEWS_MAX) {
        memcpy(view_before, views[current_view], sizeof(view_before));
        view_before_tick = tick_frame;
    }
    knows_way_back = 0;
    tick_recording = records_here();
    log_where(frame, tick_recording);
    if (was_recording && !tick_recording && stats_every != 0 && ticks_recorded % stats_every != 0) {
        skies_log(SKIES_LOG_INFO, MODULE, "a stretch of recorded ticks ended at frame %u", frame);
        log_stats();
    }
    last_tick_recorded = tick_recording;
    current_view = SKIES_SCENE_NO_VIEW;
    tick_items = 0;
    tasks_done = 0;
    lists_flushes = 0;
    frame_now = frame;
    tick_frame = frame;
    if (tick_recording) {
        if (pairs_to != 0) {
            SkiesSceneItemDesc *items = logged[1].items;
            const uint32_t room = logged[1].room;
            logged[1] = logged[0];
            logged[0].items = items;
            logged[0].room = room;
            logged[0].count = 0;
        }
        skies_scene_tick_begin(scene_tick(frame));
        skies_pose_tick_begin(scene_tick(frame));
    }
    skies_scene_live = tick_recording;
    skies_scene_cull_margin = tick_recording && skies_frame_rate_pictures() > 1 ? cull_margin : 0.0f;
}

/* pairs=: a line for each item: its kind, task, callback and model, its place in the view, and
 * the same of the one it is taken for. Items are numbered from 1, as the replay's debug lines
 * number them. */
static void log_pairs(const uint32_t *previous, uint32_t count) {
    if (tick_frame < pairs_from || tick_frame > pairs_to) {
        return;
    }
    for (uint32_t i = 0; i < count && i < logged[0].count; i++) {
        const SkiesSceneItemDesc *d = &logged[0].items[i];
        const uint32_t was = previous[i];
        const SkiesSceneItemDesc *p = was < logged[1].count ? &logged[1].items[was] : NULL;
        skies_log(SKIES_LOG_INFO, MODULE,
                  "tick %u item %u: %s task %llu %s model %llx at %.1f,%.1f,%.1f and %.1f,%.1f,%.1f from item %u (task "
                  "%llu, model %llx) at %.1f,%.1f,%.1f and %.1f,%.1f,%.1f",
                  tick_frame, i + 1, kind_names[d->kind], (unsigned long long)d->id.task,
                  symbol_name((void *)(uintptr_t)d->id.callback), (unsigned long long)d->id.model, d->at[0][0],
                  d->at[0][1], d->at[0][2], d->at[1][0], d->at[1][1], d->at[1][2], p != NULL ? was + 1 : 0,
                  p != NULL ? (unsigned long long)p->id.task : 0, p != NULL ? (unsigned long long)p->id.model : 0,
                  p != NULL ? p->at[0][0] : 0.0f, p != NULL ? p->at[0][1] : 0.0f, p != NULL ? p->at[0][2] : 0.0f,
                  p != NULL ? p->at[1][0] : 0.0f, p != NULL ? p->at[1][1] : 0.0f, p != NULL ? p->at[1][2] : 0.0f);
    }
}

/* --fps: tells the replay which item of the tick before each of this tick's is, so the
 * pictures between the two ticks blend each thing with itself. */
static void pair_items(void) {
    static uint32_t *previous;
    static uint32_t room;
    const uint32_t count = skies_scene_pairs(NULL, 0);
    if (!skies_frame_rate_marking() || !grow((void **)&previous, &room, count + 1, sizeof(*previous))) {
        return;
    }
    skies_scene_pairs(previous, room);
    log_pairs(previous, count);
    for (uint32_t i = 0; i < count; i++) {
        previous[i] = previous[i] == SKIES_SCENE_NO_ITEM ? 0 : previous[i] + 1; /* the replay's 0 is none */
    }
    /* A trail's pieces come in its order, the newest first: the run of new ones ahead of one that was there grows
     * from what that one was. */
    for (int i = trail_piece_count - 1; tick_before_recorded && i > 0; i--) {
        const struct TrailPiece *old = &trail_pieces[i];
        const struct TrailPiece *fresh = old - 1;
        if (old->item < count && fresh->item < count && fresh->task == old->task && fresh->number + 1 == old->number &&
            previous[old->item] != 0 && previous[fresh->item] == 0) {
            previous[fresh->item] = previous[old->item] | AURORA_REPLAY_ITEM_GROWS;
        }
    }
    skies_frame_rate_item_pairs(scene_tick(tick_frame), previous, count);
    for (int i = 0; tick_before_recorded && i < copies; i++) {
        if (copy_items[i] < count && previous[copy_items[i]] == 0) {
            skies_frame_rate_not_yet(copy_tasks[i]);
        }
    }
}

/* end_tick_frame (src/host/vi.c): the tick's work is done; everything still waiting is drawn. */
void skies_scene_frame_end(void) {
    if (!enabled || !tick_recording) {
        return;
    }
    flush();
    /* The pairs are for the pictures between ticks: at 30 nobody asks for them. */
    skies_scene_tick_end(skies_frame_rate_marking(), stats_every != 0);
    pair_items();
    skies_scene_live = 0;
    tick_recording = 0;
    ticks_recorded++;
    if (stats_every != 0 && ticks_recorded % stats_every == 0) {
        log_stats();
    }
}

/* Save states (src/features/savestate): what the GPU was last sent, as the game's calls noted it. After
 * a load nothing of the tick before it is known, and the open tick begins again (skies_vi_restart_tick). */
void skies_state_scene(SkiesState *state) {
    SKIES_STATE_VALUE(state, gx_fog);
    SKIES_STATE_VALUE(state, gx_zmode);
    SKIES_STATE_VALUE(state, gx_blend);
    SKIES_STATE_VALUE(state, gx_projection);
    if (skies_state_loading(state)) {
        skies_scene_reset();
        skies_pose_forget();
        tick_recording = last_tick_recorded = 0;
        edit_count = edits_done = 0;
        edit_bytes_used = 0;
        held_count = 0;
        late_thing_count = late_screen_count = 0;
        effects_wait = 0;
        current_task = NULL;
    }
}

#else /* no scene layer in this build */

void skies_state_scene(SkiesState *state) { (void)state; }

float skies_scene_cull_margin;
int skies_scene_never_seen(const float *center, float radius) {
    (void)center;
    (void)radius;
    return 0;
}

static void configure(void) {
    static int done;
    const char *setting = getenv("SKIES_SCENE");
    if (!done && setting != NULL && *setting != '\0' && strcmp(setting, "0") != 0) {
        skies_log(SKIES_LOG_ERROR, MODULE, "SKIES_SCENE is set, but this build has no scene layer (SKIES_SCENE_RUST off)");
    }
    done = 1;
}

void skies_scene_gx(void) {}
int skies_scene_drawing_item(void) { return 0; }
int skies_scene_hold_passes(void) { return 0; }
int skies_scene_draws_now(void) { return 0; }
void skies_scene_task(void *task) { (void)task; }
void skies_scene_view_mark(const float *view) { (void)view; }
void skies_scene_barrier(void) {}
void skies_scene_barrier_before_lists(void) {}
void skies_scene_draw_late(void) {}
void skies_scene_texture_released(void) {}
void skies_scene_tasks_done(void) {}
void skies_scene_at_once(int on) { (void)on; }

void skies_scene_in_turn(int on) { (void)on; }
void skies_scene_edit(void *at, unsigned int size) { (void)at, (void)size; }
void skies_scene_edit_vertices(void *list) { (void)list; }
void skies_scene_edit_positions(void *tree) { (void)tree; }
void skies_scene_frame_begin(unsigned int frame) {
    (void)frame;
    configure();
}
void skies_scene_frame_end(void) {}
int skies_scene_run_begin(int enabled_flag, void *site) {
    (void)enabled_flag, (void)site;
    return 0;
}
int skies_scene_run_strip(const void *vertices, int count) {
    (void)vertices, (void)count;
    return 0;
}
void skies_scene_run_end(void) {}
int skies_scene_take_coloured(const void *vertices, int count, int enabled_flag, void *site) {
    (void)vertices, (void)count, (void)enabled_flag, (void)site;
    return 0;
}
int skies_scene_take_textured(int space, const void *vertices, int count, int enabled_flag, void *site) {
    (void)space, (void)vertices, (void)count, (void)enabled_flag, (void)site;
    return 0;
}
int skies_scene_take_tree(void *tree, void *motion, void *shape, float value, int drawer, void *site) {
    (void)tree, (void)motion, (void)shape, (void)value, (void)drawer, (void)site;
    return 0;
}
int skies_scene_take_coloured_2d(const void *vertices, int count, int enabled_flag, void *site) {
    (void)vertices, (void)count, (void)enabled_flag, (void)site;
    return 0;
}
int skies_scene_take_rect(const void *rect, float z, void *site) {
    (void)rect, (void)z, (void)site;
    return 0;
}
int skies_scene_take_blended(int kind, unsigned int handle, float value, const void *values, const void *pair,
                             void *site) {
    (void)kind, (void)handle, (void)value, (void)values, (void)pair, (void)site;
    return 0;
}
int skies_scene_take_nodes(int x, int y, int z, int selector, void *node, void *site) {
    (void)x, (void)y, (void)z, (void)selector, (void)node, (void)site;
    return 0;
}
int skies_scene_take_chunks(void *tree, int drawer, void *site) {
    (void)tree, (void)drawer, (void)site;
    return 0;
}
int skies_scene_take_staged(const SkiesSceneStaged *staged, void *site) {
    (void)staged, (void)site;
    return 0;
}
void skies_scene_edit_strips(void *list) { (void)list; }
void skies_scene_edit_tree_strips(void *tree) { (void)tree; }
void skies_scene_other_draw(void *site) { (void)site; }
void skies_scene_pose_list(void *file) { (void)file; }
int skies_scene_take_model(int kind, unsigned int handle, void *site) {
    (void)kind, (void)handle, (void)site;
    return 0;
}
int skies_scene_take_motions(int kind, unsigned int handle, float amount, void *value0, void *value1, void *site) {
    (void)kind, (void)handle, (void)amount, (void)value0, (void)value1, (void)site;
    return 0;
}
int skies_scene_take_strip(int form, void *resource, int index, void *entries, int count, int mode, int flags,
                           void *site) {
    (void)form, (void)resource, (void)index, (void)entries, (void)count, (void)mode, (void)flags, (void)site;
    return 0;
}

#endif
