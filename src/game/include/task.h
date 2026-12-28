/*
 * The scheduler's task header on the host (docs/decisions: tasks keep one host layout,
 * actors keep retail's). Retail's header is 0x40 bytes of 32-bit words; on the host the
 * pointers are 8 bytes, so the header is 0x80 bytes and the fields the decomp declares
 * after `u8 pad[N]` (flags +0x18, state +0x19, priority +0x20, slot 0 at host +0x28)
 * stay where the decomp's own declarations put them. Retail +0x04 (next), +0x10 (size)
 * and +0x14 (index) move behind the slots. Only the scheduler and creators use them.
 */
#ifndef SKIES_OVERRIDE_TASK_H
#define SKIES_OVERRIDE_TASK_H

typedef struct SkiesTask SkiesTask;

struct SkiesTask {
    void *callback;            /* retail +0x00 */
    SkiesTask *parent;         /* retail +0x08 */
    void *link;                /* retail +0x0C */
    unsigned char flags;       /* retail +0x18 */
    unsigned char state;       /* retail +0x19 */
    unsigned char byte_1A;     /* retail +0x1A */
    unsigned char depth;       /* retail +0x1B */
    unsigned char kind[4];     /* retail +0x1C */
    float priority;            /* retail +0x20 */
    unsigned int unused_24;
    void *slots[6];            /* retail +0x24 + 4k */
    SkiesTask *next;           /* retail +0x04 */
    int size;                  /* retail +0x10 */
    int index;                 /* retail +0x14 */
    unsigned long long serial; /* the port's: which task this is, never given twice (SKIES_TASK_BORN) */
    unsigned char reserved_70[0x10];
};

/* Each creator gives the task it made a serial. The scheduler frees a task's block and gives
 * it to the next one, so an address names a different task a tick later; the 2.0 scene
 * (src/features/graphics/scene.c) pairs what a task drew with what it drew the tick before by
 * this. Nothing in the game reads it. */
extern unsigned long long skies_task_serials;
#define SKIES_TASK_BORN(task) ((task)->serial = ++skies_task_serials)

/* Set while the scheduler's list leads through freed headers: from where the game frees all of
 * arena list 0, the tasks' own (arena_free_all_list0 and its clone), to the next task_create_roots,
 * a frame later when a game is started from the title. Port code that walks the list between ticks
 * must look first (src/features/worldmap/day_night.c); the game doesn't walk it then. */
extern int skies_task_list_freed;

/* The scheduler root task_scheduler_root (config/data_layouts.json): anchor, current, sentinel. */
typedef struct SkiesTaskRoot {
    SkiesTask *anchor_00;         /* retail +0x00 */
    SkiesTask *current_08;        /* retail +0x04 */
    SkiesTask sentinel_10;        /* retail +0x08 */
} SkiesTaskRoot;

/* A task's slot 0 (retail +0x24, host +0x28): the payload pointer most tasks keep there.
   The decomp viewed it once per function as `u8 pad[0x24]; T *p` (tools/port/taskviews.py). */
#define TASK_SLOT0(task) (((SkiesTask *)(void *)(task))->slots[0])

#define SKIES_TASK_HEADER 0x80
#define SKIES_TASK_PAYLOAD(task) ((void *)((unsigned char *)(task) + SKIES_TASK_HEADER))
/* The map-cell task arrays (map_cell_loader_task): retail records are 0x2C0 = 0x40 + 0x270 + 0x10. */
#define SKIES_CELL_TASK_SIZE (SKIES_TASK_HEADER + 0x280)

_Static_assert(sizeof(SkiesTask) == SKIES_TASK_HEADER, "the host task header is 0x80 bytes");
_Static_assert(__builtin_offsetof(SkiesTask, flags) == 0x18, "flags stay at retail +0x18");
_Static_assert(__builtin_offsetof(SkiesTask, priority) == 0x20, "priority stays at retail +0x20");
_Static_assert(__builtin_offsetof(SkiesTask, slots) == 0x28, "slot 0 is where `u8 pad[0x24]; T *p` puts it");
_Static_assert(__builtin_offsetof(SkiesTask, next) == 0x58, "next follows the slots");
_Static_assert(sizeof(SkiesTaskRoot) == 0x90, "task_scheduler_root is 0x90 host bytes");

#endif
