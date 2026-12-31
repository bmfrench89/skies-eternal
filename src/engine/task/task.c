/*
 * task: the task scheduler. Nearly everything in a frame runs as a task: a callback with
 * a header (SkiesTask, task.h), an optional payload, a parent and a place in one list
 * (docs/game/tasks-and-actors.md). Here are the boot roots (one root task per layer,
 * each publishing itself for creators to parent under), the five creators, the pass that
 * runs every live task once, and the deferred queue for tasks with a negative priority.
 *
 * The functions are in retail address order (0x80226060 to 0x80226AE8) and still carry
 * their address names and the types each was recovered with; the header comments that
 * begin "Override for" say what the port changed from the decomp's source
 * (the development notes).
 */

#include "task.h"
#include "look_hooks.h"

typedef unsigned char u8;
typedef signed int s32;

/* The scheduler root: anchor, current task and the sentinel that heads the list. */
extern SkiesTaskRoot task_scheduler_root;
int skies_task_list_freed; /* task.h */
/* The root callback tables, null-terminated: the usual nine layers and the alternate three. */
extern void *task_root_callbacks[];
extern void *task_root_callbacks_alternate[];
/* The root task of each layer, published by its callback every pass. */
extern void *task_layer8;
extern void *task_layer7;
extern void *task_layer6;
extern void *task_layer5;
extern void *window_task_layer;
extern void *task_layer3;
extern void *task_layer2;
extern void *task_layer1;
extern void *task_layer0;
extern SkiesTask *task_layer5_task;
extern SkiesTask *task_layer4;
/* The deferred queue (tasks with a negative priority, in priority order) and its count. */
extern SkiesTask *task_deferred_queue[];
extern s32 task_deferred_count;
/* The index limit: a pass runs only tasks whose root index is at most this. */
extern s32 task_index_limit;
/* The port's: the last serial given to a task (SKIES_TASK_BORN, task.h). */
unsigned long long skies_task_serials;

extern void deferred_replay_sorted(s32 value);
extern void arena_free_list0_clone(void *task);
/* Port: --fps and --fps-lead mark which task's draws follow (src/features/graphics/frame_rate.c). */
extern void *skies_frame_rate_task(void *task);
/* Port: a live battle's slow time leaves the fight's tasks out of a tick (src/features/live_battle/slow_time.c). */
extern int skies_slow_time_skips(void *task);
extern void skies_frame_rate_born(const void *task);
extern void *arena_allocate_counted_flagged_list0(s32 count, s32 size);

void task_alternate_layer_callback(void *value);
void task_create_roots(void **callbacks);
void task_run_scheduler_pass(void);
void task_run_deferred_queue(void);

/* --- 0x80226060: release a task --- */

typedef struct TaskReleaseObject TaskReleaseObject;
typedef void (*TaskReleaseCallback)(TaskReleaseObject *object);

struct TaskReleaseObject {
    TaskReleaseCallback callback_00;
    u8 pad_04[0x10];
    u8 flags_18;
    u8 field_19;
};

int task_release(TaskReleaseObject *object)
{
    int released = 0;
    TaskReleaseCallback callback;

    if (object != 0) {
        if ((object->flags_18 & 8) != 0) {
            callback = object->callback_00;
            if (callback != 0) {
                object->field_19 = 0xFF;
                callback(object);
                released = 1;
                goto finish;
            }
        }

        if (object->callback_00 != 0) {
            object->flags_18 |= 0x40;
        }

finish:
        object->flags_18 |= 0x10;
        return released;
    }

    return (int)(__UINTPTR_TYPE__)object;
}

/* --- 0x802260E8: call a task's callback --- */

typedef void (*TaskCallCallbackCallback)(void *);

typedef struct TaskCallCallbackObject {
    TaskCallCallbackCallback callback;
} TaskCallCallbackObject;

void task_call_callback(TaskCallCallbackObject *object) {
    if (object != 0 && object->callback != 0) {
        object->callback(object);
    }
}

/* --- 0x80226120: reset the scheduler to its boot roots --- */

/*
 * Override for src/matching/fn_80226120.c (reset the scheduler to its boot roots):
 * the scheduler root task_scheduler_root is SkiesTaskRoot (task.h): the decomp's words at
 * retail +0x08/+0x0C/+0x23 are the sentinel task's callback, next link and depth
 * byte, which the host header keeps at other offsets.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header).
 *
 * Clears the sentinel, lifts the index limit, creates the root tasks of the
 * task_root_callbacks table (task_create_roots) and runs one scheduler pass (task_run_scheduler_pass).
 */

void task_reset_scheduler(void)
{
    SkiesTaskRoot *state = &task_scheduler_root;

    state->sentinel_10.callback = 0;
    state->sentinel_10.next = 0;
    state->sentinel_10.depth = 0;
    task_index_limit = 0x7FFFFFFF;
    task_create_roots(task_root_callbacks);
    task_run_scheduler_pass();
}

/* --- 0x80226170: reset the scheduler and add the layer task under task_layer4 --- */

/*
 * Override for src/matching/fn_80226170.c (reset the scheduler and add the layer
 * task under task_layer4): the task header is the host SkiesTask (task.h) and the
 * root task_scheduler_root is SkiesTaskRoot: retail word 4 (current) is current_08, and the
 * root's retail +0x08/+0x0C/+0x23 are the sentinel's callback, next link and depth.
 * The task is allocated at the host header size.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header).
 *
 * Clears the sentinel, lifts the index limit, creates the root tasks of the
 * task_root_callbacks_alternate table and runs one pass; then creates a payload-less child of
 * task_layer4 running task_alternate_layer_callback, linked right after it (and made current when the
 * parent was), and stores it in task_layer5_task.
 */

void task_reset_with_layer_task(void)
{
    SkiesTask *parent;
    SkiesTask *task;

    {
        SkiesTaskRoot *state = &task_scheduler_root;

        state->sentinel_10.callback = 0;
        state->sentinel_10.next = 0;
        state->sentinel_10.depth = 0;
        task_index_limit = 0x7FFFFFFF;
        task_create_roots(task_root_callbacks_alternate);
        task_run_scheduler_pass();
    }

    parent = task_layer4;
    task = arena_allocate_counted_flagged_list0(1, SKIES_TASK_HEADER);
    if (task != 0) {
        SkiesTaskRoot *state = &task_scheduler_root;
        u8 zero = 0;

        task->priority = 0.0f;
        SKIES_TASK_BORN(task);
        task->next = parent->next;
        parent->next = task;
        if (state->current_08 == parent) {
            state->current_08 = task;
        }
        task->callback = (void *)task_alternate_layer_callback;
        task->parent = parent;
        task->size = zero;
        task->index = parent->index;
        task->flags = zero;
        task->depth = parent->depth + 1;
    }

    task_layer5_task = task;
}

/* --- 0x80226240: layer-8 root callback --- */

/*
 * Layer-8 root task callback (entry 8 of task_root_callbacks):
 * publishes the running root task in task_layer8 each pass.
 * Hangs on a null task.
 */
void task_root_layer8(void *value) {
    if (value == 0) {
        for (;;) {
        }
    }
    task_layer8 = value;
}

/* --- 0x80226254: layer-7 root callback --- */

/*
 * Layer-7 root task callback (entry 7 of task_root_callbacks):
 * publishes the running root task in task_layer7 each pass.
 * Hangs on a null task.
 */
void task_root_layer7(void *value) {
    if (value == 0) {
        for (;;) {
        }
    }
    task_layer7 = value;
}

/* --- 0x80226268: layer-6 root callback: flush the deferred queue --- */

/*
 * Layer-6 root task callback (entry 6 of task_root_callbacks): publishes the
 * running root task in task_layer6 and flushes the deferred priority queue
 * (task_run_deferred_queue) at this point of each pass. Hangs on a null task.
 */
void task_root_layer6_flush_deferred(void *value) {
    if (value == 0) {
        for (;;) {
        }
    }
    task_layer6 = value;
    task_run_deferred_queue();
}

/* --- 0x80226298: layer-5 root callback --- */

/*
 * Layer-5 root task callback (entry 5 of task_root_callbacks):
 * publishes the running root task in task_layer5 and task_layer5_task each pass.
 * Hangs on a null task.
 */
void task_root_layer5(void *value) {
    if (value == 0) {
        for (;;) {
        }
    }
    task_layer5 = value;
    task_layer5_task = value;
}

/* --- 0x802262B0: layer-4 root callback --- */

/*
 * Layer-4 root task callback (entry 4 of task_root_callbacks):
 * publishes the running root task in window_task_layer and task_layer4 each pass.
 * Hangs on a null task.
 */
void task_root_layer4(void *value) {
    if (value == 0) {
        for (;;) {
        }
    }
    window_task_layer = value;
    task_layer4 = value;
}

/* --- 0x802262C8: layer-3 root callback --- */

/*
 * Layer-3 root task callback (entry 3 of task_root_callbacks):
 * publishes the running root task in task_layer3 each pass.
 * Hangs on a null task.
 */
void task_root_layer3(void *value) {
    if (value == 0) {
        for (;;) {
        }
    }
    task_layer3 = value;
}

/* --- 0x802262DC: layer-2 root callback --- */

/*
 * Layer-2 root task callback (entry 2 of task_root_callbacks):
 * publishes the running root task in task_layer2 each pass.
 * Hangs on a null task.
 */
void task_root_layer2(void *value) {
    if (value == 0) {
        for (;;) {
        }
    }
    task_layer2 = value;
}

/* --- 0x802262F0: layer-1 root callback --- */

/*
 * Layer-1 root task callback (entry 1 of task_root_callbacks):
 * publishes the running root task in task_layer1 each pass (also entry 1 of task_root_callbacks_alternate).
 * Hangs on a null task.
 */
void task_root_layer1(void *value) {
    if (value == 0) {
        for (;;) {
        }
    }
    task_layer1 = value;
}

/* --- 0x80226304: layer-0 root callback --- */

/*
 * Layer-0 root task callback (entry 0 of task_root_callbacks):
 * publishes the running root task in task_layer0 each pass (also entry 0 of task_root_callbacks_alternate).
 * Hangs on a null task.
 */
void task_root_layer0(void *value) {
    if (value == 0) {
        for (;;) {
        }
    }
    task_layer0 = value;
}

/* --- 0x80226318: callback of the alternate configuration's layer task --- */

/*
 * Callback of the child task that task_reset_with_layer_task (alternate configuration)
 * creates: publishes it as the layer 5/8 parents task_layer5_task, task_layer8
 * and task_layer5. Hangs on a null task.
 */
void task_alternate_layer_callback(void *value) {
    if (value == 0) {
        for (;;) {
        }
    }
    task_layer5_task = value;
    task_layer8 = value;
    task_layer5 = value;
}

/* --- 0x80226334: alternate root callback for layers 2 to 4 --- */

/*
 * Root callback, entry 2 of the alternate table task_root_callbacks_alternate: publishes the
 * task as task_layer4 and the layer 2-4 parents. Hangs on a null task.
 */
void task_alternate_root_layers_2_to_4(void* value) {
    if (value == 0) {
        for (;;) {
        }
    }

    task_layer4 = value;
    window_task_layer = value;
    task_layer3 = value;
    task_layer2 = value;
}

/* --- 0x80226354: is a task still linked? --- */

/*
 * Override for src/matching/fn_80226354.c (is a task still linked?): the scheduler
 * root task_scheduler_root is SkiesTaskRoot (task.h) and tasks link through the host
 * header's next_58, not a {value, next} pair at the sentinel's retail +0x08.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header).
 *
 * Returns target if it is still linked in the scheduler task list (walked from the
 * sentinel), else null. Side effect: resets the anchor to the sentinel.
 */

void *task_is_linked(void *target) {
    SkiesTask *node = &task_scheduler_root.sentinel_10;

    task_scheduler_root.anchor_00 = node;
    while ((node = node->next) != 0) {
        if ((void *)node == target) {
            return node;
        }
    }

    return 0;
}

/* --- 0x8022638C: create the root tasks of a callback table --- */

/*
 * Override for src/matching/fn_8022638C.c (create the root tasks of a callback
 * table): the task header is the host SkiesTask (task.h), allocated at its host size,
 * and the sentinel is task_scheduler_root.sentinel_10 (SkiesTaskRoot), not retail +0x08.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header).
 *
 * Creates one root task per entry of a null-terminated callback table, linked after
 * the sentinel in table order, with index 0, 1, 2, ..., priority 0.0f and no parent.
 * Stops quietly if an allocation fails.
 */

void task_create_roots(void** callbacks) {
    SkiesTask* cursor = &task_scheduler_root.sentinel_10;
    void* callback;
    s32 index = 0;
    u8 zero = 0;
    float value = 0.0f;

    skies_task_list_freed = 0; /* skies: both resets clear the sentinel first (task.h) */
    while ((callback = *callbacks++) != 0) {
        SkiesTask* task = arena_allocate_counted_flagged_list0(1, SKIES_TASK_HEADER);

        if (task == 0) {
            return;
        }

        task->priority = value;
        SKIES_TASK_BORN(task);
        task->next = cursor->next;
        cursor->next = task;
        cursor = task;
        task->callback = callback;
        task->index = index++;
        task->flags = zero;
        task->depth = zero;
    }
}

/* --- 0x8022642C: one task scheduler pass --- */

/*
 * Override for src/matching/fn_8022642C.c (one scheduler pass): the task header is
 * the host SkiesTask (task.h) and the root task_scheduler_root is SkiesTaskRoot: retail word
 * 0 (anchor) is anchor_00, word 4 (current) current_08, the sentinel sentinel_10. The
 * size word (retail +0x10), index (+0x14) and the six owned allocations (+0x24) are
 * size, index and slots.
 * Port rule: preserve retail ABI and data assumptions; "Recovered 2026-09-27
 * (batch 11)" (task_run_scheduler_pass's children of a killed task);
 * Decision 0008 and Decision 0009 (task header).
 *
 * Killing a task neither kills nor detaches its children, so retail's later visit to
 * a child reads parent_08->flags_18 from the freed parent (stale arena memory). Here a
 * task being freed detaches its children first: each keeps the 0x20 flag it would
 * have inherited from those stale flags, and its parent_08 is cleared.
 *
 * Live tasks within the index limit run now, or are queued by priority if negative;
 * killed tasks are unlinked and freed.
 */

typedef void (*TaskRunSchedulerPassCallback)(SkiesTask *);

/* Detaches the children of `dead` before it is freed, keeping the 0x20 flag a child
 * would inherit from the freed parent's last flags. */
static void detach_children(SkiesTask *dead)
{
    SkiesTask *task = &task_scheduler_root.sentinel_10;

    while ((task = task->next) != 0) {
        if (task->parent == dead) {
            if (dead->flags & 0x20) {
                task->flags |= 0x20;
            }
            task->parent = 0;
        }
    }
}

/*
 * task_run_scheduler_pass: runs one pass of the task scheduler (every live task, once).
 *
 * Game: the engine of every frame: the field, the menus, battles and the card screens are all
 *   tasks it calls (the save screen's card scan memory_card_scan_slot and the card menu's state 0
 *   save_menu_state0 run under it); mode transitions call it too (23 callers).
 * In: none. Walks the task list rooted at task_scheduler_root (host SkiesTask headers); the index
 *   limit task_index_limit (set by task_set_index_limit).
 * Out: nothing.
 * Side effects: a live task within the limit gets flag 0x08 and its callback is called, or, with
 *   a negative priority (+0x20), is queued in priority order in task_deferred_queue (count
 *   task_deferred_count); a child inherits its parent's flag 0x20; a task with 0x40 and 0x10 is kept
 *   one more pass; a killed task (0x40) has its six slots freed (when it has no extra
 *   payload), is unlinked and freed. On the host a killed task's children are detached first
 *   (see header). Port: under --fps or --fps-lead each callback is marked in the tick's GX
 *   stream as the task drawing (skies_frame_rate_task), which changes nothing the game does;
 *   while a live battle's ring is open the fight's tasks run on some passes only
 *   (skies_slow_time_skips; never without --live-battles).
 * Confirmed: every port run; it is the frame under the save screen's console hang (PR #91) and
 *   under the first save-menu crash in save_menu_state0 (PR #46) (the development notes "The game
 *   thread must never write to the console itself", "A run that dies without a log line left a
 *   crash report"). The children detach is read from code (porting rules "Recovered 2026-09-27
 *   (batch 11)").
 */
void task_run_scheduler_pass(void) {
    SkiesTaskRoot *head = &task_scheduler_root;
    SkiesTask *cursor = &task_scheduler_root.sentinel_10;

    task_deferred_count = 0;
    head->anchor_00 = cursor;

    while ((cursor = cursor->next) != 0) {
        SkiesTask *parent = cursor->parent;

        /* Flag 0x20 is inherited from the parent. */
        if (parent != 0 && (parent->flags & 0x20)) {
            cursor->flags |= 0x20;
        }

        /* 0x40 = kill request. */
        if (!(cursor->flags & 0x40)) {
            head->current_08 = cursor;
            /* Tasks above the task_set_index_limit index limit are kept but not run. */
            if (cursor->index <= task_index_limit && !skies_slow_time_skips(cursor)) {
                /*
                 * Priority below 0.0f: queue in task_deferred_queue (1024 slots, unchecked) until
                 * task_run_deferred_queue flushes it; after the flush (count -1) such tasks run inline.
                 */
                if (cursor->priority < 0.0f && task_deferred_count >= 0) {
                    s32 insert = 0;

                    while (insert < task_deferred_count &&
                           cursor->priority >= task_deferred_queue[insert]->priority) {
                        insert++;
                    }

                    {
                        s32 i;

                        for (i = task_deferred_count; i > insert; i--) {
                            task_deferred_queue[i] = task_deferred_queue[i - 1];
                        }
                    }

                    task_deferred_queue[insert] = cursor;
                    task_deferred_count++;
                } else {
                    void *outer;

                    cursor->flags |= 0x08;
                    outer = skies_frame_rate_task(cursor);
                    ((TaskRunSchedulerPassCallback)cursor->callback)(cursor);
                    skies_frame_rate_task(outer);
                }
            }
            task_scheduler_root.anchor_00 = cursor;
        } else if (cursor->flags & 0x10) {
            /*
             * 0x10 postpones the kill by one pass. The anchor is not advanced here, so
             * if the next task is killed its unlink also drops this one (retail leak).
             */
            cursor->flags = cursor->flags & ~0x10;
        } else {
            /* Tasks without extra payload own up to six allocations in the slots. */
            if (cursor->size == 0) {
                void **child = cursor->slots;
                s32 count = 6;

                do {
                    void *task = *child;

                    if (task != 0) {
                        arena_free_list0_clone(task);
                    }
                    count--;
                    child++;
                } while (count > 0);
            }

            {
                SkiesTaskRoot *saved_head = &task_scheduler_root;
                SkiesTask *prev = saved_head->anchor_00;

                prev->next = cursor->next;
                detach_children(cursor);
                arena_free_list0_clone(cursor);
                cursor = task_scheduler_root.anchor_00;
            }
        }
    }

    /* Flush the queue if no layer-6 root (task_root_layer6_flush_deferred) flushed it. */
    if (task_deferred_count > 0) {
        task_run_deferred_queue();
    }
}

/* --- 0x80226670: create a task at the list head --- */

/*
 * Override for src/matching/fn_80226670.c (create a payload-less task after the
 * scheduler anchor): the task header is the host SkiesTask (task.h), allocated at its
 * host size, and the anchor is task_scheduler_root.anchor_00 (SkiesTaskRoot).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header).
 *
 * Creates a child of parent linked after the scheduler anchor, which then points at
 * it. Inherits the parent's index; depth +0x1B = parent's + 1.
 */

/*
 * task_create_at_head: makes a payload-less task at the head of the scheduler's list.
 *
 * Game: one of the five task creators; nearly everything in a frame runs as a task
 *   (docs/game/tasks-and-actors.md).
 * In: parent; callback, the function the scheduler calls.
 * Out: the new task.
 * Side effects: allocates a host SkiesTask, links it after the anchor task_scheduler_root.anchor_00,
 *   copies the parent's index, depth = parent's + 1.
 * Confirmed: read from code; docs/game/tasks-and-actors.md; one of the five creators the task
 *   view solve starts from (PR #54).
 */
SkiesTask *task_create_at_head(SkiesTask *parent, void *callback) {
    SkiesTask *task = arena_allocate_counted_flagged_list0(1, SKIES_TASK_HEADER);

    if (task != 0) {
        task->priority = 0.0f;
        SKIES_TASK_BORN(task);
        {
            SkiesTask **head_slot = &task_scheduler_root.anchor_00;
            SkiesTask *head = *head_slot;
            u8 zero = 0;

            task->next = head->next;
            head->next = task;
            *head_slot = task;
            task->callback = callback;
            task->parent = parent;
            task->size = 0;
            task->index = parent->index;
            task->flags = zero;
            task->depth = parent->depth + 1;
        }
    }

    skies_frame_rate_born(task); /* skies: --fps names what it draws (draw_names.h) */
    return task;
}

/* --- 0x80226704: create a payload task after its parent --- */

/*
 * Override for src/matching/fn_80226704.c (create a payload task after its parent):
 * the task header is the host SkiesTask (task.h) and the current-task word is
 * task_scheduler_root.current_08 (SkiesTaskRoot). The task is allocated as the host header
 * plus twice the payload size: the payload starts at host +0x80 and some small payload
 * kinds have host views larger than their retail size. size_60 keeps the retail size.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header).
 *
 * Creates a child task with `size` payload bytes, linked right after parent; if
 * parent is the current task, the child becomes current.
 */

/*
 * task_create_payload_after_parent: makes a task with a payload, right after its parent.
 *
 * Game: how actors are spawned: effect_child_spawn, effect_actor_task_create, ship_smoke_emitter and route_actor_task_spawn each
 *   call it with a 0x270-byte actor payload (docs/game/tasks-and-actors.md).
 * In: parent; callback; size, the payload's retail size.
 * Out: the new task.
 * Side effects: allocates the host header plus twice the size (payload at host +0x80;
 *   size_60 keeps the retail size); links it after parent; makes it current if parent was.
 * Confirmed: read from code; docs/game/tasks-and-actors.md; a creator of the task view solve
 *   (PR #54).
 */
SkiesTask *task_create_payload_after_parent(SkiesTask *parent, void *callback, s32 size) {
    SkiesTask *task = arena_allocate_counted_flagged_list0(1, SKIES_TASK_HEADER + 2 * size);

    if (task != 0) {
        SkiesTaskRoot *head = &task_scheduler_root;
        u8 zero = 0;

        task->priority = 0.0f;
        SKIES_TASK_BORN(task);
        task->next = parent->next;
        parent->next = task;
        if (head->current_08 == parent) {
            head->current_08 = task;
        }
        task->callback = callback;
        task->parent = parent;
        task->size = size;
        task->index = parent->index;
        task->flags = zero;
        task->depth = parent->depth + 1;
    }

    skies_frame_rate_born(task); /* skies: --fps names what it draws (draw_names.h) */
    return task;
}

/* --- 0x802267AC: create a task after its parent --- */

/*
 * Override for src/matching/fn_802267AC.c (create a payload-less task after its
 * parent): the task header is the host SkiesTask (task.h), allocated at its host
 * size, and the current-task word is task_scheduler_root.current_08 (SkiesTaskRoot).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header).
 *
 * Creates a child task linked right after parent; if parent is the current task,
 * the child becomes current.
 */

/*
 * task_create_after_parent: makes a payload-less task right after its parent.
 *
 * Game: one of the five task creators (docs/game/tasks-and-actors.md).
 * In: parent; callback.
 * Out: the new task.
 * Side effects: allocates a host SkiesTask; links it after parent; makes it current if parent
 *   was.
 * Confirmed: read from code; docs/game/tasks-and-actors.md; a creator of the task view solve
 *   (PR #54).
 */
SkiesTask *task_create_after_parent(SkiesTask *parent, void *callback) {
    SkiesTask *task = arena_allocate_counted_flagged_list0(1, SKIES_TASK_HEADER);

    if (task != 0) {
        SkiesTaskRoot *head = &task_scheduler_root;
        u8 zero = 0;

        task->priority = 0.0f;
        SKIES_TASK_BORN(task);
        task->next = parent->next;
        parent->next = task;
        if (head->current_08 == parent) {
            head->current_08 = task;
        }
        task->callback = callback;
        task->parent = parent;
        task->size = 0;
        task->index = parent->index;
        task->flags = zero;
        task->depth = parent->depth + 1;
    }

    skies_frame_rate_born(task); /* skies: --fps names what it draws (draw_names.h) */
    return task;
}

/* --- 0x80226848: create a payload task after the current --- */

/*
 * Override for src/matching/fn_80226848.c (create a payload task after the current
 * task): the task header is the host SkiesTask (task.h) and the current-task word is
 * task_scheduler_root.current_08 (SkiesTaskRoot). The task is allocated as the host header
 * plus twice the payload size: the payload starts at host +0x80 and some small payload
 * kinds have host views larger than their retail size. size_60 keeps the retail size.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header).
 *
 * Creates a child task with `size` payload bytes, linked after the current task
 * rather than after parent, and makes it current so successive creations keep their
 * order.
 */

/*
 * task_create_payload_after_current: makes a task with a payload after the current task.
 *
 * Game: one of the five task creators (docs/game/tasks-and-actors.md); successive calls keep
 *   their order.
 * In: parent; callback; size, the payload's retail size.
 * Out: the new task.
 * Side effects: allocates the host header plus twice the size (payload at host +0x80;
 *   size_60 keeps the retail size); links it after the current task and makes it current.
 * Confirmed: read from code; docs/game/tasks-and-actors.md; a creator of the task view solve
 *   (PR #54).
 */
SkiesTask *task_create_payload_after_current(SkiesTask *parent, void *callback, s32 size) {
    SkiesTask *task = arena_allocate_counted_flagged_list0(1, SKIES_TASK_HEADER + 2 * size);

    if (task != 0) {
        float value = 0.0f;
        SkiesTaskRoot *head = &task_scheduler_root;
        u8 zero = 0;

        task->priority = value;
        SKIES_TASK_BORN(task);
        {
            SkiesTask *tail = head->current_08;
            task->next = tail->next;
            tail->next = task;
            head->current_08 = task;
        }
        task->callback = callback;
        task->parent = parent;
        task->size = size;
        task->index = parent->index;
        task->flags = zero;
        task->depth = parent->depth + 1;
    }

    skies_frame_rate_born(task); /* skies: --fps names what it draws (draw_names.h) */
    return task;
}

/* --- 0x802268E8: tasSetTask --- */

/*
 * Override for src/matching/fn_802268E8.c (create a payload-less task after the
 * current task): the task header is the host SkiesTask (task.h), allocated at its
 * host size, and the current-task word is task_scheduler_root.current_08 (SkiesTaskRoot).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header).
 *
 * Creates a child task linked after the current task and makes it current.
 */

/*
 * task_set_task: the game's tasSetTask: makes a payload-less task after the current task.
 *
 * Game: one of the five task creators; the menu screens' nodes are made with it (decision 0012).
 * In: parent; callback.
 * Out: the new task.
 * Side effects: allocates a host SkiesTask; links it after the current task and makes it
 *   current.
 * Confirmed: named from its error message (docs/game/tasks-and-actors.md); its returns were the
 *   starting point of the slot-offset survey and of the task
 *   view solve (PR #54).
 */
SkiesTask *task_set_task(SkiesTask *parent, void *callback) {
    SkiesTask *task = arena_allocate_counted_flagged_list0(1, SKIES_TASK_HEADER);

    if (task != 0) {
        float value = 0.0f;
        SkiesTaskRoot *head = &task_scheduler_root;
        u8 zero = 0;

        task->priority = value;
        SKIES_TASK_BORN(task);
        {
            SkiesTask *tail = head->current_08;
            task->next = tail->next;
            tail->next = task;
            head->current_08 = task;
        }
        task->callback = callback;
        task->parent = parent;
        task->size = zero;
        task->index = parent->index;
        task->flags = zero;
        task->depth = parent->depth + 1;
    }

    skies_frame_rate_born(task); /* skies: --fps names what it draws (draw_names.h) */
    return task;
}

/* --- 0x8022697C: set the index limit --- */

/*
 * Sets the scheduler index limit: task_run_scheduler_pass runs only tasks whose root
 * index is <= this value (0x7FFFFFFF runs all).
 */
void task_set_index_limit(int index_limit) {
    task_index_limit = index_limit;
}

/* --- 0x80226984: run the deferred queue --- */

typedef struct TaskRunDeferredQueueState {
    u8 pad_00[0x04];
    s32 field_04;
    u8 pad_08[0x0C];
} TaskRunDeferredQueueState;

typedef struct TaskRunDeferredQueueTask {
    void (*callback_00)(struct TaskRunDeferredQueueTask *task);
    u8 pad_04[0x10];
    u8 flags_18;
    u8 pad_19[0x07];
    float value_20;
} TaskRunDeferredQueueTask;

extern TaskRunDeferredQueueState party_route;

/*
 * task_run_deferred_queue: runs the deferred queue: the tasks task_run_scheduler_pass put aside (negative priority),
 *   in priority order, with the frame's sorted geometry drawn between them.
 *
 * Game: the late part of a frame's drawing; tasks that must draw after (or among) the
 *   transparent geometry go here.
 * In: none. The queue task_deferred_queue (count task_deferred_count, ascending priority +0x20, filled by
 *   task_queue_by_priority); the mode word party_route+0x04 (99 draws the sorted geometry first).
 * Out: nothing.
 * Side effects: each queued task gets flag 0x08 and its callback is called; the sorted
 *   geometry (deferred_replay_sorted(0)) is drawn once, before the first task past the priority
 *   thresholds lbl_8034C5C0/lbl_8034C5BC/lbl_8034C5C4 (or first, in mode 99), or after the
 *   last task if none passed them; the queue is then marked flushed (count -1). Port:
 *   under --fps or --fps-lead each callback is marked in the tick's GX stream as the task
 *   drawing (skies_frame_rate_task), which changes nothing the game does.
 * Confirmed: read from code (the deferred_replay_sorted placement); the marks on the Mac, 2026-11-15
 *   (SKIES_FPS=tasks= lists the hideout's tasks, and the replay suite is unchanged).
 */
void task_run_deferred_queue(void) {
    TaskRunDeferredQueueState *state = &party_route;
    TaskRunDeferredQueueTask *task;
    s32 index;
    s32 final_pending = 1;
    s32 state_was_99 = state->field_04 == 99;
    s32 saw_zero = 0;
    float zero_value;

    if (state->field_04 == 99) {
        deferred_replay_sorted(0);
    }

    zero_value = -255.0f;
    index = 0;
    while (index < task_deferred_count) {
        task = (TaskRunDeferredQueueTask *)task_deferred_queue[index];
        if (zero_value == task->value_20 && state->field_04 == 99) {
            saw_zero = 1;
        }

        if (state_was_99 != 0 && task->value_20 > -32.0f) {
            deferred_replay_sorted(0);
            skies_late_lists_draw(); /* port: what waits for the real clouds */
            state_was_99 = 0;
            saw_zero = 0;
            final_pending = 0;
        } else if (saw_zero != 0 && task->value_20 > -255.0f) {
            deferred_replay_sorted(0);
            saw_zero = 0;
            final_pending = 0;
        } else if (final_pending != 0 && task->value_20 > -256.0f) {
            deferred_replay_sorted(0);
            if (state_was_99 == 0) {
                skies_late_lists_draw(); /* port: as above, in a field */
            }
            final_pending = 0;
        }

        task->flags_18 |= 8;
        {
            void *outer = skies_frame_rate_task(task);

            task->callback_00(task);
            skies_frame_rate_task(outer);
        }
        index++;
    }

    if (final_pending != 0 || state_was_99 != 0 || saw_zero != 0) {
        deferred_replay_sorted(0);
    }
    if (state_was_99 != 0 || final_pending != 0) {
        skies_late_lists_draw(); /* port: as above */
    }
    task_deferred_count = -1;
}

/* --- 0x80226AE8: queue a task by priority --- */

/*
 * Override for src/matching/fn_80226AE8.c (queue a task by priority): the task header
 * is the host SkiesTask (task.h): the decomp's `u8 pad_08[0x18]` after two 8-byte
 * pointers put the priority at host +0x28, past its retail +0x20.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header).
 *
 * Inserts a task into the deferred queue task_deferred_queue in ascending order of priority
 * (after equal ones). No capacity or flushed-state (-1) check.
 */

void task_queue_by_priority(SkiesTask *task) {
    s32 index = 0;

    while (index < task_deferred_count && task->priority >= task_deferred_queue[index]->priority) {
        index++;
    }

    {
        s32 i;

        for (i = task_deferred_count; i > index; i--) {
            task_deferred_queue[i] = task_deferred_queue[i - 1];
        }
    }

    task_deferred_queue[index] = task;
    task_deferred_count++;
}
