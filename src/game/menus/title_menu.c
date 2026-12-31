/*
 * title_menu: the start-up sequence and the title screen's menu.
 *
 * Both are tasks made with task_set_task whose state is the task's first slot.
 * 0x801D8B2C to 0x801D8D18: the start-up sequence (task startup_task, state
 *   startup_state): startup_sequence_step steps it, startup_sequence_result reads its result.
 * 0x801D8D3C to 0x801D9508: the title menu (task title_menu_task, state title_menu_state):
 *   title_menu_step steps it, title_menu_setup sets it up, title_menu_input reads the pad and
 *   moves the selection over the enabled entries, title_menu_draw_entries advances the fades and
 *   draws the three entries. title_menu_choice gives the choice.
 */

#include "task.h"
#include "pad_record.h"

typedef unsigned char u8;
typedef unsigned int u32;
typedef signed int s32;
typedef float f32;
typedef unsigned short u16;
typedef signed char s8;
typedef short s16;

/* The start-up sequence's state: 12 bytes. */
typedef struct StartupState {
    u8 state;
    u8 pad_01[3];
    s32 value;      /* the result startup_sequence_result returns once the task reaches state 7 */
    u8 pad_08[4];
} StartupState;

typedef struct FadeValues {
    f32 x;
    f32 y;
    f32 z;
    f32 w;
} FadeValues;

typedef struct Fade {
    u32 flags;
    FadeValues source;
    FadeValues target;
    FadeValues input;
    FadeValues current;
    u32 duration;
    u32 elapsed;
    s32 delay;
} Fade;

typedef struct TitleControls {
    u8 flags_00;
    s8 selector;
    u8 ready_02;
    s8 field_03;
    s8 field_04;
    s8 state;
    s8 enabled[3];
    u8 mode_09;
    u8 mode_0A;
    u8 mode_0B;
    s32 field_0C;
    s16 selector_max;
    u16 selector_state;
} TitleControls;

/* The title menu's state: 0x248 bytes. */
typedef struct TitleMenu {
    TitleControls controls;
    Fade primary;
    Fade records_a[3];
    Fade records_b[3];
    u32 tick;
} TitleMenu;

extern u8 title_menu_sprite1[];
extern u8 title_menu_sprite2[];
extern u8 title_menu_sprite3[];
extern u8 title_menu_sprite4[];
extern f32 title_menu_brightness[3];
extern s32 card_menu_result;
extern s32 screen_fading;
extern void* task_layer4;
extern StartupState *startup_state;
extern SkiesTask *startup_task;
extern int title_menu_sound;
extern TitleMenu *title_menu_state;
extern SkiesTask *title_menu_task;
extern char startup_disc_directory;

extern void card_menu_open_to_load(void* owner, s32 value);
extern s32 memory_card_service_channel(void);
extern void fade_start_from_black(f32 value);
extern void fade_start_to_black(f32 value);
extern void fade_set_black_now(void);
extern int disc_change_directory(char* path);
extern void disc_change_to_saved_directory(void);
extern void stepped_values_advance_four(void*);
extern void stepped_values_start_four(void *record, u32 duration, s32 delay, f32 start_x, f32 start_y, f32 start_z, f32 start_w, f32 end_x, f32 end_y, f32 end_z, f32 end_w);
extern void stepped_values_start_one(void *record, u32 duration, s32 delay, f32 start, f32 end);
extern void *arena_allocate_tracked(s32 size);
extern int sound_effect_play(int,int,int);
extern SkiesTask *task_set_task(void *owner, void (*callback)(void));
extern void capture_release_texture(void);
extern void capture_find_or_setup_texture(s32 value);
extern f32 title_submit_sprite(void*, f32, f32, f32, f32, s32, s32);
extern void* memset(void* dest, s32 value, u32 size);
extern int skies_new_game_plus_offered(void); /* --new-game-plus (docs/new-game-plus.md) */
extern void skies_new_game_plus_draw_line(f32 depth, f32 rgb, f32 alpha, s32 selected, f32 hand_alpha);

void startup_task_make(void);
void startup_sequence_step(void);
s32 startup_sequence_result(void);
void title_menu_request_end(void);
void title_menu_make_task(void);
void title_menu_step(void);
s32 title_menu_choice(void);
void title_menu_setup(void);
int title_menu_input(void);
void title_menu_draw_entries(void);

/* --- 0x801D8B2C: make the start-up task --- */

void startup_task_make(void) {
    StartupState *result;

    startup_task = task_set_task(task_layer4, startup_sequence_step);
    startup_task->slots[0] = arena_allocate_tracked(sizeof(StartupState));
    ((StartupState *)startup_task->slots[0])->state = 0;
    result = startup_task->slots[0];
    startup_state = result;
    memset(result, 0, sizeof(StartupState));
}

/* --- 0x801D8B94: step the start-up sequence --- */

void startup_sequence_step(void) {
    SkiesTask *task;

    task = startup_task;
    switch (task->state) {
    case 0:
    case 0xFE:
        disc_change_directory(&startup_disc_directory);
        capture_find_or_setup_texture(0);
        startup_state->state = 0;
        fade_set_black_now();
        task->state = 3;
        break;
    case 1:
        fade_start_from_black(10.0f);
        task->state = 2;
        break;
    case 2:
        if (screen_fading != 1) {
            task->state = 3;
        }
        break;
    case 3:
        card_menu_open_to_load(task_layer4, 1);
        task->state = 4;
        break;
    case 4:
        if (card_menu_result != 0) {
            if (card_menu_result == 1) {
                ((StartupState *)task->slots[0])->value = 0;
            } else {
                ((StartupState *)task->slots[0])->value = 1;
            }
            task->state = 7;
        }
        break;
    case 5:
        fade_start_to_black(10.0f);
        task->state = 6;
        break;
    case 6:
        if (screen_fading != 1) {
            task->state = 7;
        }
        break;
    case 7:
        capture_release_texture();
        disc_change_to_saved_directory();
        task->state = 8;
        break;
    case 8:
    case 0xFF:
        task->flags |= 0x40;
        break;
    }
}

/* --- 0x801D8D18: the start-up sequence's result, or -1 --- */

s32 startup_sequence_result(void) {
    if (startup_task->state == 7) {
        return ((StartupState *)startup_task->slots[0])->value;
    }
    return -1;
}

/* --- 0x801D8D3C: ask the title menu to end --- */

void title_menu_request_end(void) {
    if (title_menu_task != 0) {
        title_menu_task->state = 10;
    }
}

/* --- 0x801D8D54: make the title menu task --- */

void title_menu_make_task(void) {
    TitleMenu *result;

    title_menu_task = task_set_task(task_layer4, title_menu_step);
    title_menu_task->slots[0] = arena_allocate_tracked(sizeof(TitleMenu));
    ((TitleMenu *)title_menu_task->slots[0])->controls.flags_00 = 0;
    result = title_menu_task->slots[0];
    title_menu_state = result;
    memset(result, 0, sizeof(TitleMenu));
}

/* --- 0x801D8DBC: step the title menu --- */

void title_menu_step(void) {
    SkiesTask *task = title_menu_task;
    u16 run_cleanup = 1;

    switch (task->state) {
    case 0:
    case 0xfe:
        title_menu_setup();
        task->state = 1;
        run_cleanup = 0;
        break;
    case 1:
    case 3:
    case 4:
        task->state = 5;
        /* fallthrough */
    case 5:
        if (title_menu_input() >= 0) {
            task->state = 8;
        }
        break;
    case 8:
    case 9:
        task->state = 10;
        break;
    case 10:
        task->state = 11;
        run_cleanup = 0;
        break;
    case 11:
    case 0xff:
        task->flags |= 0x40;
        title_menu_task = 0;
        run_cleanup = 0;
        break;
    default:
        run_cleanup = 0;
        break;
    }

    if (run_cleanup == 1) {
        title_menu_draw_entries();
    }
    title_menu_state->tick++;
}

/* --- 0x801D8EE8: the title menu's choice --- */

s32 title_menu_choice(void) {
    if (title_menu_task->state == 10) {
        return ((TitleMenu *)title_menu_task->slots[0])->controls.selector;
    }
    return ((TitleMenu *)title_menu_task->slots[0])->controls.state;
}

/* skies: --new-game-plus gives the menu's third entry, which retail never enables, a line of
 * its own: open when Continue is, since it starts from a save. Nothing without the option. */
static void offer_new_game_plus(void) {
    f32 brightness;

    if (!skies_new_game_plus_offered()) {
        return;
    }
    title_menu_state->controls.enabled[2] = title_menu_state->controls.enabled[1];
    brightness = title_menu_state->controls.enabled[2] ? 1.0f : 0.7f;
    stepped_values_start_one(&title_menu_state->records_b[2], 1, 0, brightness, brightness);
    title_menu_brightness[2] = brightness;
}

/* --- 0x801D8F18: set the title menu up --- */

void title_menu_setup(void) {
    s32 i;

    title_menu_state->controls.flags_00 = 0;
    title_menu_state->controls.selector = 0;
    title_menu_state->controls.ready_02 = 0;
    title_menu_state->controls.field_03 = 0;
    title_menu_state->controls.field_04 = 0;
    title_menu_state->controls.state = -1;
    title_menu_state->controls.field_0C = -1;
    title_menu_state->tick = 0;
    stepped_values_start_four(&title_menu_state->primary, 10, 0, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 1.0f);

    for (i = 0; i < 3; i++) {
        stepped_values_start_four(&title_menu_state->records_a[i], 10, 0, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 1.0f);
        stepped_values_start_four(&title_menu_state->records_b[i], 1, 0, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 1.0f);
        title_menu_brightness[i] = 1.0f;
    }

    if (memory_card_service_channel() == 1) {
        title_menu_state->controls.field_03 = 1;
        stepped_values_start_one(&title_menu_state->records_b[1], 1, 0, 1.0f, 1.0f);
        title_menu_brightness[1] = 1.0f;
        if (title_menu_state->controls.enabled[1] == 0) {
            title_menu_state->controls.selector = 1;
        }
        title_menu_state->controls.enabled[1] = 1;
    } else {
        title_menu_state->controls.field_03 = 0;
        title_menu_state->controls.enabled[1] = 0;
        stepped_values_start_one(&title_menu_state->records_b[1], 1, 0, 0.7f, 0.7f);
        title_menu_brightness[1] = 0.7f;
    }

    if (title_menu_state->controls.field_03 == 1) {
        title_menu_state->controls.selector = 1;
    }
    title_menu_state->controls.field_04 = 0;
    title_menu_state->controls.enabled[0] = 1;
    if (title_menu_state->controls.field_03 == 1) {
        title_menu_state->controls.enabled[1] = 1;
    } else {
        title_menu_state->controls.enabled[1] = 0;
        stepped_values_start_one(&title_menu_state->records_b[1], 1, 0, 0.7f, 0.7f);
        title_menu_brightness[1] = 0.7f;
    }
    if (title_menu_state->controls.field_04 == 1) {
        title_menu_state->controls.enabled[2] = 1;
    } else {
        title_menu_state->controls.enabled[2] = 0;
        stepped_values_start_one(&title_menu_state->records_b[2], 1, 0, 0.7f, 0.7f);
        title_menu_brightness[2] = 0.7f;
    }
    offer_new_game_plus(); /* skies: --new-game-plus */
    title_menu_state->controls.selector_max = 2;
}

/* --- 0x801D91F4: title screen menu input --- */

int title_menu_input(void) {
    s16 i;
    if (memory_card_service_channel() == 1) {
        title_menu_state->controls.field_03 = 1;
        stepped_values_start_one(&title_menu_state->records_b[1], 1, 0, 1.0f, 1.0f);
        title_menu_brightness[1] = 1.0f;
        if (title_menu_state->controls.enabled[1] == 0) {
            title_menu_state->controls.selector = 1;
        }
        title_menu_state->controls.enabled[1] = 1;
    } else {
        title_menu_state->controls.field_03 = 0;
        title_menu_state->controls.enabled[1] = 0;
        stepped_values_start_one(&title_menu_state->records_b[1], 1, 0, 0.7f, 0.7f);
        title_menu_brightness[1] = 0.7f;
    }

    offer_new_game_plus(); /* skies: --new-game-plus */
    title_menu_state->controls.state=-1;
    if(pad_record_table[0]->pressed&0x100) {
        title_menu_sound=sound_effect_play(1,1,2);
        switch(title_menu_state->controls.selector) {
        case 0:return title_menu_state->controls.selector;
        case 1:return title_menu_state->controls.selector;
        case 2:return title_menu_state->controls.selector;
        }
        title_menu_state->controls.state=-2;
    } else if(pad_record_table[0]->pressed&8) {
        title_menu_sound=sound_effect_play(1,1,0);
        if(title_menu_state->controls.selector>0) title_menu_state->controls.selector--;
        else title_menu_state->controls.selector=title_menu_state->controls.selector_max;
        if(title_menu_state->controls.enabled[title_menu_state->controls.selector]==0) {
            for(i=0;i<3;i++) {
                if(title_menu_state->controls.selector>0) title_menu_state->controls.selector--;
                else title_menu_state->controls.selector=title_menu_state->controls.selector_max;
                if(title_menu_state->controls.enabled[title_menu_state->controls.selector]==1)break;
            }
        }
        title_menu_state->controls.state=-2;
    } else if(pad_record_table[0]->pressed&4) {
        title_menu_sound=sound_effect_play(1,1,0);
        if(title_menu_state->controls.selector<title_menu_state->controls.selector_max) title_menu_state->controls.selector++;
        else title_menu_state->controls.selector=0;
        if(title_menu_state->controls.enabled[title_menu_state->controls.selector]==0) {
            for(i=0;i<3;i++) {
                if(title_menu_state->controls.selector<title_menu_state->controls.selector_max) title_menu_state->controls.selector++;
                else title_menu_state->controls.selector=0;
                if(title_menu_state->controls.enabled[title_menu_state->controls.selector]==1)break;
            }
        }
        title_menu_state->controls.state=-2;
    }
    if(title_menu_state->controls.enabled[title_menu_state->controls.selector]==0) title_menu_state->controls.selector=0;
    return title_menu_state->controls.state;
}

/* --- 0x801D9508: advance the fades and draw the entries --- */

void title_menu_draw_entries(void) {
    s32 offset;
    s32 i;
    f32 cursor;
    TitleMenu *state;

    stepped_values_advance_four((u8*)title_menu_state + 0x14);

    i = 0;
    offset = 0;
    while ((s16)i < 3) {
        stepped_values_advance_four((u8*)title_menu_state + offset + 0x64);
        stepped_values_advance_four((u8*)title_menu_state + offset + 0x154);
        offset += 0x50;
        i += 1;
    }

    state = title_menu_state;
    cursor = title_submit_sprite(
        title_menu_sprite1,
        -1.001f,
        0.0f,
        state->records_b[0].current.x,
        state->records_a[0].current.x,
        0,
        0);

    state = title_menu_state;
    cursor = title_submit_sprite(
        title_menu_sprite4,
        cursor,
        0.0f,
        state->records_b[1].current.x,
        state->records_a[1].current.x,
        0,
        0);

    state = title_menu_state;
    switch (state->controls.selector) {
    case 0:
        title_submit_sprite(
            title_menu_sprite2,
            cursor,
            0.0f,
            1.0f,
            state->primary.current.x,
            0,
            0);
        break;
    case 1:
        title_submit_sprite(
            title_menu_sprite3,
            cursor,
            0.0f,
            1.0f,
            state->primary.current.x,
            0,
            0);
        break;
    }
    if (skies_new_game_plus_offered()) { /* skies: --new-game-plus, the third line */
        skies_new_game_plus_draw_line(cursor, state->records_b[2].current.x, state->records_a[2].current.x,
                                      state->controls.selector == 2, state->primary.current.x);
    }
}

/* skies: the line the hand is on, and whether a line can be picked, for a click (menu_points.c). */
int title_menu_selected(void) {
    return title_menu_state->controls.selector;
}

int title_menu_enabled(int line) {
    return title_menu_state->controls.enabled[line] != 0;
}
