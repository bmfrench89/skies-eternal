/*
 * The 2.0 scene path's hooks in the engine's draw functions (port; the development notes,
 * decisions 0054 and 0059). With SKIES_SCENE=0 skies_scene_live stays 0 and the hooks are one
 * load and a branch not taken. Otherwise src/features/graphics/scene.c turns it on
 * while the scene records, and a hooked draw function hands its call to the scene instead
 * of drawing (skies_scene_take_* returns 1); the scene draws it later by calling the same
 * function with skies_scene_live off.
 */

#ifndef SKIES_SCENE_HOOKS_H
#define SKIES_SCENE_HOOKS_H

extern int skies_scene_live;

/* What texture map 0 holds (src/sdk/gx_objects.c; the same lines are in src/host/platform.h, for the port's own sources). */
#define SKIES_GX_BOUND_TEXTURE_BYTES 160
const void *skies_gx_bound_texture(void);
void skies_gx_bind_texture(const void *value);

/* model_draw_with_staged_command (model_draw.c). */
int skies_scene_take_model(int kind, unsigned int handle, void *site);
/* model_draw_with_motions (actor_draw.c). */
int skies_scene_take_motions(int kind, unsigned int handle, float amount, void *value0, void *value1, void *site);
/* The effect strips (effect_geometry.c). The depth ones are drawn on the screen, at a mapped
 * depth, and are taken only while something waits. The coloured ones have no resource. */
enum {
    SKIES_SCENE_STRIP_TEXTURED,       /* effect_draw_textured_strip */
    SKIES_SCENE_STRIP_DEPTH_TEXTURED, /* effect_draw_depth_textured_strip */
    SKIES_SCENE_STRIP_COLOURED,       /* effect_draw_coloured_strip */
    SKIES_SCENE_STRIP_DEPTH_COLOURED  /* effect_draw_depth_coloured_strip */
};
int skies_scene_take_strip(int form, void *resource, int index, void *entries, int count, int mode, int flags,
                           void *site);

/* The coloured 3D strips (primitives.c). A run from its begin to its end is one item: the
 * begin still loads its state, the strips are kept (skies_scene_run_strip returns 1) and the
 * end hands them over. The one-shot form is a run of one strip. None is taken while a
 * display list is being recorded: the strip belongs in the list. */
int skies_scene_run_begin(int enabled, void *site);
int skies_scene_run_strip(const void *vertices, int count);
void skies_scene_run_end(void);
int skies_scene_take_coloured(const void *vertices, int count, int enabled, void *site);

/* The textured strips drawn in one call (primitives.c), with the texture that is bound. A 3D
 * one is always taken; a 2D one (space 2) only while something waits, since the HUD drawn
 * after the scene keeps its place by being drawn at once. */
int skies_scene_take_textured(int space, const void *vertices, int count, int enabled, void *site);
/* The coloured 2D strip drawn in one call, and the sprite rectangle with its colours
 * (primitives.c): like the textured 2D one, taken only while something waits. */
int skies_scene_take_coloured_2d(const void *vertices, int count, int enabled, void *site);
int skies_scene_take_rect(const void *rect, float z, void *site);
/* model_draw_blended_motions (actor_draw.c): a person going from one motion to another. */
int skies_scene_take_blended(int kind, unsigned int handle, float value, const void *values, const void *pair,
                             void *site);
/* The object tree actor_draw_node_tree draws model by model (actor_draw.c). */
int skies_scene_take_nodes(int x, int y, int z, int selector, void *node, void *site);
/* A tree drawn without a motion by game code's own call: model_draw_posed_lit and
 * model_draw_posed_plain (effect_quad.c), the pieces of the screen breaking into a battle
 * (effect_lighting.c), the title's scene (title_front.c). */
enum {
    SKIES_SCENE_CHUNKS_PLAIN, /* chunk_cpu_draw_tree_plain */
    SKIES_SCENE_CHUNKS_LIT,   /* chunk_cpu_draw_tree_lit_bank1 */
    SKIES_SCENE_CHUNKS_EFFECT /* chunk_cpu_draw_tree_effect */
};
int skies_scene_take_chunks(void *tree, int drawer, void *site);
/* A tree drawn with a motion by the game's own call (motion.c): the world map's sky fish, and a
 * battle's two-pass model. */
enum {
    SKIES_SCENE_TREE_SET2,   /* motion_draw_tree_set2 */
    SKIES_SCENE_TREE_SHAPED, /* motion_draw_tree_with_shape */
    SKIES_SCENE_TREE_SET3    /* motion_draw_tree_set3 */
};
int skies_scene_take_tree(void *tree, void *motion, void *shape, float value, int drawer, void *site);
/* A staged renderer command (draw_command.c), taken where its pass begins: the models the
 * battles draw (command_entries.c), and any other caller of the stagers that no hook above
 * takes. The links may be on the caller's stack, so the scene copies them. */
typedef struct SkiesSceneStaged {
    unsigned int command;
    unsigned int render_flags;
    float scalar;
    unsigned int pad;
    void *object_tree;
    void *chunk_model;
    void *motion;
    void *shape_motion;
    void *motion_link;
    void *link_shape_motion;
} SkiesSceneStaged;
int skies_scene_take_staged(const SkiesSceneStaged *staged, void *site);
/* Draws one: stages it and runs its pass (draw_command.c). */
void skies_scene_draw_staged(const SkiesSceneStaged *staged);
/* Whether the pass's last draw of a command with these flags is under the enlarged matrix
 * (1), under the current one (0), or there is no draw at all (-1) (draw_command.c). */
int skies_staged_last_draw(unsigned int render_flags);
/* What the pass makes of the depth of a command with these flags, under these two render flag words: written, or filed in the
 * sorted lists; drawn at once and not written; or left as the game has set it (draw_command.c). */
enum { SKIES_STAGED_DEPTH, SKIES_STAGED_NO_DEPTH, SKIES_STAGED_AS_SET };
int skies_staged_depth(unsigned int render_flags, unsigned int word, unsigned int extra);

/* Whether the game wants the matrix some node of the tree is drawn under: a battle hangs
 * weapons and effects on a character's hands with it (battle_motion_matrix_push,
 * slot_state.c). The scene walks such a tree's motion when it records the draw, since the
 * tasks that read the matrix run in the same tick. */
int skies_battle_wants_matrices(const void *tree);
int skies_battle_wants_matrix(const void *node); /* the same of one node; only while the battle's hook is installed */

/* The tick's tasks and its deferred lists are done (main): what is drawn from here to the end
 * of the frame (the fades, the message window, the text) lies over the scene, so each item is
 * drawn as soon as it is recorded. */
void skies_scene_tasks_done(void);

/* The deferred display lists are about to be sorted and replayed (deferred_replay_sorted), or
 * the frame is about to be copied into a texture (capture.c, screen_filter.c): every item still
 * waiting is drawn first, since its draw may record into those lists, and the copy shows it. */
void skies_scene_barrier(void);
/* The same before the sorted lists are played, which may leave what is drawn after the real clouds for the second, called after them. */
void skies_scene_barrier_before_lists(void);
void skies_scene_draw_late(void);

/* An item is being drawn posed half way between two ticks, for --fps (poses=1): its draws are
 * kept, not made, and a deferred list it recorded is called here instead of filed
 * (deferred_register_list, deferred.c). Only where it puts its vertices counts, so what decides
 * how a strip looks (texture, blend, TEV, lights: material.c, state.c, chunk_gpu.c) does nothing
 * meanwhile, and the engine's notes of what it last sent the GPU stay as they were. */
extern int skies_scene_posing;
void skies_gx_pose_end(void); /* src/sdk/gx_draw.c: what sets the GPU's state is left out of a pose, and ends a run of strips */
/* ... and how many frames of its motion lie between the two ticks: 0 not known. */
extern float skies_scene_posing_step;

/* SKIES_SCENE=turns=1: told each node's rotation (x, y, z, w) as a motion gives it, in poses and in the tick's own
 * draws (motion_resolve_node); NULL otherwise. */
extern void (*skies_scene_turned)(const void *node, const float *rotation);
void skies_scene_pose_list(void *file);

/* The draws between (1) and (0) use state the scene does not keep (the port's own logo textures),
 * so they are no items: the waiting items are drawn first and these draw at once. */
void skies_scene_at_once(int on);
/* The game reads back what the draws between (1) and (0) leave (the matrices of an actor's hands), so
 * each is an item that is drawn within its call, after the items that waited. */
void skies_scene_in_turn(int on);
/* Whether the actor being drawn holds something at this very node (actor_draw_attachments, script_targets.c). */
int skies_attachment_wants_matrix(const void *node);

/* A texture's record is about to be released (render_texture_release_record): the items that
 * wait may draw with it, so they are drawn first. */
void skies_scene_texture_released(void);

/* Game code is about to write to a model that a waiting item may still have to draw: the
 * scene keeps the bytes as they are and draws the item with them. Call it before the write,
 * under `if (skies_scene_live != 0)`. The first takes any bytes, the second a chunk model's
 * whole vertex list, the third its whole strip list (its materials, textures and strips), the
 * fourth the positions of an object tree's nodes. */
void skies_scene_edit(void *at, unsigned int size);
void skies_scene_edit_vertices(void *list);
void skies_scene_edit_strips(void *list);
void skies_scene_edit_tree_strips(void *tree);
void skies_scene_edit_positions(void *tree);

/* A model of the tree being drawn is about to draw its strips (the model drawers in
 * chunk_gpu.c, chunk_cpu.c and chunk_draw.c, past their visibility test): with --fps, its
 * draws pair with the same model's in the tick before (src/features/graphics/frame_rate.c).
 * Call it under `if (skies_scene_parts != 0)`, which holds only while the scene draws an item
 * of a tick that is kept. */
extern int skies_scene_parts;
void skies_scene_part(const void *model);
/* The same model when that test leaves it out: it takes its number all the same, so the models after it keep
 * theirs in a pose and a tick that do not leave out the same ones. */
void skies_scene_part_unseen(void);

#endif
