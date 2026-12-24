/*
 * frame_callbacks: a registry of eight callback sets the renderer runs.
 *
 * A set is six callbacks (frame_callback_registry). frame_callbacks_clear_and_hook clears the registry and gives
 * the renderer frame_callbacks_run_1_and_4 to call (motion_set_node_callback); frame_callbacks_run_0_and_3, frame_callbacks_run_1_and_4 and
 * frame_callbacks_run_2_and_5 each run a pair of slots of every set with the caller's context.
 * frame_callbacks_add adds a set that has only its second callback and frame_callbacks_remove removes
 * it; the field's actor_draw_attachments is the one user.
 */

typedef void (*FrameCallbacksRemoveCallback)(void *value);

typedef struct SearchIndex {
    int index;
} SearchIndex;

typedef void (*FrameCallbacksRun2And5Callback)(void *context);

typedef struct CallbackSet {
    FrameCallbacksRun2And5Callback callbacks[6];
} CallbackSet;

extern const char frame_callbacks_remove_message[];
extern const char frame_callbacks_add_message[];
extern CallbackSet frame_callback_registry[];

extern void debug_print_compiled_out(const char *format, ...);
extern void motion_set_node_callback(void (*callback)(void *value));

void frame_callbacks_remove(FrameCallbacksRemoveCallback callback);
void frame_callbacks_add(FrameCallbacksRemoveCallback callback);
void frame_callbacks_run_2_and_5(void *context);
void frame_callbacks_run_1_and_4(void *context);
void frame_callbacks_run_0_and_3(void *context);
void frame_callbacks_clear_and_hook(void);

/* --- 0x801C83B4: remove a callback set by its second callback --- */

void frame_callbacks_remove(FrameCallbacksRemoveCallback callback) {
    SearchIndex search;

    if (callback == 0) {
        debug_print_compiled_out(frame_callbacks_remove_message);
    }

    for (search.index = 0; search.index < 8; search.index++) {
        if (frame_callback_registry[search.index].callbacks[1] == callback) {
            frame_callback_registry[search.index].callbacks[0] = 0;
            frame_callback_registry[search.index].callbacks[1] = 0;
            frame_callback_registry[search.index].callbacks[2] = 0;
            return;
        }
    }

    debug_print_compiled_out(frame_callbacks_remove_message);
}

/* --- 0x801C8450: add a callback set with only its second callback --- */

void frame_callbacks_add(FrameCallbacksRemoveCallback callback) {
    SearchIndex search;

    if (callback == 0) {
        debug_print_compiled_out(frame_callbacks_add_message);
    }

    for (search.index = 0; search.index < 8; search.index++) {
        if (frame_callback_registry[search.index].callbacks[1] == 0) {
            frame_callback_registry[search.index].callbacks[0] = 0;
            frame_callback_registry[search.index].callbacks[1] = callback;
            frame_callback_registry[search.index].callbacks[2] = 0;
            return;
        }
    }

    debug_print_compiled_out(frame_callbacks_add_message);
}

/* --- 0x801C84EC: run slots 2 and then 5 of every set --- */

static inline void CallEnterCallbacks(void *context)
{
    int i;

    for (i = 0; i < 8; i++) {
        if (frame_callback_registry[i].callbacks[2] != 0) {
            frame_callback_registry[i].callbacks[2](context);
        }
    }
}

/*
 * Calls callback slot 2 of every registry entry, then slot 5 of every entry
 * (eight 0x18-byte entries at frame_callback_registry).
 */
void frame_callbacks_run_2_and_5(void *context)
{
    int i;

    CallEnterCallbacks(context);

    for (i = 0; i < 8; i++) {
        if (frame_callback_registry[i].callbacks[5] != 0) {
            frame_callback_registry[i].callbacks[5](context);
        }
    }
}

/* --- 0x801C8590: run slots 1 and then 4 of every set --- */

static inline void CallStepCallbacks(void *context)
{
    int i;

    for (i = 0; i < 8; i++) {
        if (frame_callback_registry[i].callbacks[1] != 0) {
            frame_callback_registry[i].callbacks[1](context);
        }
    }
}

/*
 * Runs slots 1 and then 4 of every non-null entry in the eight-entry
 * callback registry frame_callback_registry, passing the caller's context. Installed
 * as the renderer callback by frame_callbacks_clear_and_hook (via motion_set_node_callback).
 */
void frame_callbacks_run_1_and_4(void *context)
{
    int i;

    CallStepCallbacks(context);

    for (i = 0; i < 8; i++) {
        if (frame_callback_registry[i].callbacks[4] != 0) {
            frame_callback_registry[i].callbacks[4](context);
        }
    }
}

/* --- 0x801C8634: run slots 0 and then 3 of every set --- */

static inline void CallLeaveCallbacks(void *context)
{
    int i;

    for (i = 0; i < 8; i++) {
        if (frame_callback_registry[i].callbacks[0] != 0) {
            frame_callback_registry[i].callbacks[0](context);
        }
    }
}

/*
 * Runs slots 0 and then 3 of every non-null entry in the eight-entry
 * callback registry frame_callback_registry, passing the caller's context. Called by
 * the object draw paths model_draw_with_staged_command, model_draw_blended_motions and model_draw_with_motions.
 */
void frame_callbacks_run_0_and_3(void *context)
{
    int i;

    CallLeaveCallbacks(context);

    for (i = 0; i < 8; i++) {
        if (frame_callback_registry[i].callbacks[3] != 0) {
            frame_callback_registry[i].callbacks[3](context);
        }
    }
}

/* --- 0x801C86D8: clear the registry and hook it into the renderer --- */

void frame_callbacks_clear_and_hook(void) {
    int index;

    for (index = 0; index < 8; index++) {
        frame_callback_registry[index].callbacks[0] = 0;
        frame_callback_registry[index].callbacks[3] = 0;
        frame_callback_registry[index].callbacks[1] = 0;
        frame_callback_registry[index].callbacks[4] = 0;
        frame_callback_registry[index].callbacks[2] = 0;
        frame_callback_registry[index].callbacks[5] = 0;
    }

    motion_set_node_callback(frame_callbacks_run_1_and_4);
}
