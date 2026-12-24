/*
 * storage_screen: the storage (memory card) screen a new game passes through.
 *
 * storage_screen_run_frame runs a frame: the state (1 to 7: card messages, the format prompt,
 * formatting and its result, release) and, beside it, the fade phase
 * (storage_phases, 0 to 5). storage_screen_setup sets the screen up and storage_screen_clear_record clears
 * its record storage_screen_state.
 */

#include "guest.h"
#include "render_state.h"
#include "pad_record.h"
#include "sprite.h"
#include "source_entry.h"

extern const char *skies_language_string(const char *us);

typedef unsigned char u8;

typedef unsigned short u16;
typedef signed int s32;
typedef float f32;
typedef unsigned int u32;
typedef signed short s16;
typedef signed char s8;

typedef struct FloatRecord {
  u16 field_00;
  u8 pad_02[2];
  f32 field_04;
  f32 field_08;
  f32 field_0c;
  s32 field_10;
  s32 field_14;
  f32 field_18;
  f32 field_1c;
  s32 field_20;
  s32 field_24;
  s32 field_28;
  s32 field_2c;
  s32 field_30;
  f32 field_34;
  f32 field_38;
  f32 field_3c;
  f32 field_40;
  f32 field_44;
  f32 field_48;
} FloatRecord;

typedef struct MenuState {
  s32 state_00, field_04, result_08, input_0C, field_10, field_14, active_18,
      phase_1C;
} MenuState;

typedef struct Inner {
  u8 pad_00[0x20];
  GuestPtr resource_20;
} Inner;

typedef struct Resource {
  u8 pad_00[4];
  GuestPtr inner_04;
} Resource;

typedef struct StorageFadePhase4WaitOutDescriptor {
    u8 pad0[0x1C];
    s32 state;
} StorageFadePhase4WaitOutDescriptor;

typedef struct StorageState7ReleaseAndApplyDescriptor {
    u8 pad_00[0x04];
    s32 field_04;
    s32 field_08;
} StorageState7ReleaseAndApplyDescriptor;

typedef struct StorageState7ReleaseAndApplyModelOwner {
    u8 pad_00[0x20];
    GuestPtr model_20;
} StorageState7ReleaseAndApplyModelOwner;

typedef struct StorageState7ReleaseAndApplyResource {
    u8 pad_00[0x04];
    GuestPtr owner_04;
} StorageState7ReleaseAndApplyResource;

typedef struct StorageState6FormatFailedDescriptor {
    s32 state_00;
    u8 pad_04[0x08];
    s32 input_state_0C;
    u8 pad_10[0x0C];
    s32 field_1C;
} StorageState6FormatFailedDescriptor;

typedef struct StorageState5FormatCompletedDescriptor {
    u8 pad_00[0x08];
    s32 field_08;
    u8 pad_0C[0x10];
    s32 field_1C;
} StorageState5FormatCompletedDescriptor;

typedef struct StorageState4FormattingDescriptor {
    s32 state_00;
    u8 pad_04[0x08];
    s32 field_0C;
    s32 field_10;
} StorageState4FormattingDescriptor;

typedef struct StorageState3FormatPromptDescriptor {
    s32 state_00;
    u8 pad_04[0x04];
    s32 field_08;
    s32 input_state_0C;
    s32 field_10;
    s32 field_14;
    u8 pad_18[0x04];
    s32 field_1C;
} StorageState3FormatPromptDescriptor;

typedef enum StorageState2CardErrorText {
    STORAGE_STATE2_CARD_ERROR_TEXT_INPUT_1 = 0x10,
    STORAGE_STATE2_CARD_ERROR_TEXT_DEFAULT = 0x11,
    STORAGE_STATE2_CARD_ERROR_TEXT_INVALID = 0x7FFFFFFF
} StorageState2CardErrorText;

typedef struct StorageState {
  s32 state_00;
  u8 pad_04[4];
  s32 mode_08;
  s32 input_state_0C;
  s32 field_10;
  u8 pad_14[8];
  s32 flag_1C;
} StorageState;

typedef struct StorageScreenSetupInner {
    u8 pad_00[0x20];
    GuestPtr value_20;
} StorageScreenSetupInner;

typedef struct StorageScreenSetupState {
    s32 state_00;
    u8 pad_04[0x04];
    s32 mode_08;
    s32 input_state_0C;
    u8 field_10[0x04];
    s32 flag_14;
    s32 flag_18;
    s32 flag_1C;
} StorageScreenSetupState;

_Static_assert(sizeof(Inner) == 0x24, "the model record's texture list word is at +0x20");
_Static_assert(sizeof(Resource) == 8, "the model file's record word is at +0x4");
_Static_assert(sizeof(StorageState7ReleaseAndApplyModelOwner) == 0x24, "the model record's texture list word is at +0x20");
_Static_assert(sizeof(StorageState7ReleaseAndApplyResource) == 8, "the model file's record word is at +0x4");
_Static_assert(sizeof(StorageScreenSetupInner) == 0x24, "the model record's texture list word is at +0x20");

extern const char storage_screen_strings[];
extern char storage_screen_setup_path[];
extern void* storage_messages[];
extern void (*storage_states[])(MenuState *state);
extern void (*storage_phases[])(MenuState *state);
extern SourceEntry storage_rumble_sequence;
extern u8 event_flag_bits[];

extern MenuState storage_screen_state;
extern s32 screen_fading;
extern s32 card_write_in_progress;
extern Resource *boot_screen_model;
extern const s8 storage_slot_letters[3];

extern void *ship_handle_sequence_task_create(s32 handle, SourceEntry *source);
extern s32 memory_card_format_step(s32 index, s32* result);
extern void memory_card_reset_format_state(void);
extern s32 memory_card_poll_both_slots(void* out_changed);
extern void memory_card_reset_poll_state(void);
extern void menu_sound_play(s32 index_wide);
extern void fade_start_from_black(f32 value);
extern void fade_start_to_black(f32 value);
extern void fade_set_black_now(void);
extern void fade_request_step_flag(void);
extern void fade_restart_with_idle_dimmer(void);
extern void plain_sprite_set_placement(FloatRecord *, f32, f32, f32, f32, f32, f32, f32);
extern void sprite_draw_textured_quad(void *, FloatRecord *);
extern SpriteModel* model_load_with_textures(char* name);
extern void arena_free_list0_clone(void* resource);
extern void text_queue_at_position(s32 x, s32 y, void* text);
extern void *text_add_debug_line(int x, int y, const char *format, ...);
extern void text_style_set_depth(f32);
extern f32 text_style_get_depth(void);
extern void text_style_set_colour(s32);
extern s32 rumble_default_channel(void);
extern void task_run_scheduler_pass(void);
extern void texture_cache_release_list(void* model, s32 value);
extern void texture_cache_register_list(void* value);
extern void *memset(void *dest, int value, unsigned int count);

s32 storage_screen_run_frame(void);
void storage_screen_clear_record(void);
void storage_fade_phase5_done(void);
void storage_fade_phase4_wait_out(StorageFadePhase4WaitOutDescriptor* descriptor);
void storage_fade_phase3_start_out(StorageFadePhase4WaitOutDescriptor* descriptor);
void storage_fade_phase2_wait_in(StorageFadePhase4WaitOutDescriptor* descriptor);
void storage_fade_phase1_start_in(StorageFadePhase4WaitOutDescriptor* descriptor);
void storage_fade_phase0_idle(void);
void storage_state7_release_and_apply(StorageState7ReleaseAndApplyDescriptor* descriptor);
void storage_state6_format_failed(StorageState6FormatFailedDescriptor* descriptor);
void storage_state5_format_completed(StorageState5FormatCompletedDescriptor* descriptor);
void storage_state4_formatting(StorageState4FormattingDescriptor* descriptor);
void storage_state3_format_prompt(StorageState3FormatPromptDescriptor* descriptor);
void storage_state2_card_error(StorageState3FormatPromptDescriptor *descriptor);
void storage_state1_no_space_or_card(StorageState *state);
void storage_screen_setup(StorageScreenSetupState* state);
void storage_screen_send_script_payload(s32 mode, s32 payload);

/* --- 0x8022AE94: run one frame of the storage screen --- */

/*
 * Departure from the decomp: the model file keeps its retail layout, as the model relocation (model_load_relocate_mld)
 * leaves it, so the header's record word at +0x4 and the first record's texture
 * list word at +0x20 hold guest addresses (guest.h) and are read through HOST().
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008.
 *
 * Draws the background quad with the storage model's texture list (sprite_draw_textured_quad)
 * unless the state is 0 or 7, runs the state and fade-phase handlers, and returns 2
 * while running, else the result.
 */

/* One frame of the memory-card (storage) screen: background quad, state
 * handler (storage_states) and fade-phase handler (storage_phases). Returns 2
 * while running, else the result (0 = continue, 1 = back to boot screens). */
s32 storage_screen_run_frame(void) {
  MenuState *state = &storage_screen_state;
  f32 saved_depth;
  if (state->state_00 != 0 && state->state_00 != 7) { /* not first poll / exit */
    FloatRecord rectangle;
    plain_sprite_set_placement(&rectangle, -10000.0f, 0.0f, 0.0f, projection_state.width,
                projection_state.height, 0.0f, 0.0f);
    rectangle.field_24 = 0xFF000000;
    rectangle.field_28 = 0xFF808080;
    rectangle.field_2c = 0xFF808080;
    rectangle.field_30 = 0xFF000000;
    sprite_draw_textured_quad(HOST(((Inner *)HOST(boot_screen_model->inner_04))->resource_20), &rectangle);
  }
  text_style_set_colour(-1); /* text colour white */
  saved_depth = text_style_get_depth();
  text_style_set_depth(-100.0f);
  storage_states[state->state_00](state);
  text_style_set_depth(saved_depth);
  if (state->active_18 != 0) {
    storage_phases[state->phase_1C](state);
    if (state->phase_1C != 5) /* phase 5 = fade-out finished */
      return 2;
    else
      return state->result_08;
  } else
    return state->result_08;
}

/* --- 0x8022AFD0: clear the storage screen's record --- */

void storage_screen_clear_record(void) {
    memset(((u32 *)&storage_screen_state), 0, 0x20);
    ((u32 *)&storage_screen_state)[1] = (u32)-1;
}

/* --- 0x8022B010: fade phase 5: done --- */

/* Storage fade phase 5 (storage_phases[5]): terminal, nothing to do. */
void storage_fade_phase5_done(void) {
}

/* --- 0x8022B014: fade phase 4: wait for the fade out --- */

/* Storage fade phase 4: once no fade is running, enter phase 5 (done). */
void storage_fade_phase4_wait_out(StorageFadePhase4WaitOutDescriptor* descriptor) {
    if (screen_fading == 0) { /* fade in progress flag */
        descriptor->state = 5;
    }
}

/* --- 0x8022B02C: fade phase 3: start the fade out --- */

void storage_fade_phase3_start_out(StorageFadePhase4WaitOutDescriptor* descriptor) {
    fade_start_to_black(20.0f);
    descriptor->state = 4;
}

/* --- 0x8022B064: fade phase 2: wait for the fade in --- */

/* Storage fade phase 2: once the fade-in has finished, return to phase 0
 * (idle, input accepted). */
void storage_fade_phase2_wait_in(StorageFadePhase4WaitOutDescriptor* descriptor) {
    if (screen_fading == 0) { /* fade in progress flag */
        descriptor->state = 0;
    }
}

/* --- 0x8022B07C: fade phase 1: start the fade in --- */

void storage_fade_phase1_start_in(StorageFadePhase4WaitOutDescriptor* descriptor) {
    fade_start_from_black(15.0f);
    descriptor->state = 2;
}

/* --- 0x8022B0B4: fade phase 0: idle --- */

/* Storage fade phase 0 (storage_phases[0]): idle, nothing to do. */
void storage_fade_phase0_idle(void) {
}

/* --- 0x8022B0B8: storage state 7: release the storage model and apply the result --- */

/*
 * Departure from the decomp: the model file keeps its retail layout, as the model
 * relocation (model_load_relocate_mld) leaves it, so the header's record word at +0x4 and the
 * first record's texture list word at +0x20 hold guest addresses (guest.h) and are
 * read through HOST().
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008.
 *
 * Releases the storage model's textures (texture_cache_release_list) and file (arena_free_list0_clone) when
 * loaded, retires the fade task, and applies the result override at +0x04.
 */

/* Storage state 7 (card fine on the first poll): release the storage
 * model, retire the fade task, and apply the result override (+0x04). */
void storage_state7_release_and_apply(StorageState7ReleaseAndApplyDescriptor* descriptor) {
    StorageState7ReleaseAndApplyResource* resource = (*(StorageState7ReleaseAndApplyResource* *)&boot_screen_model);

    if (resource != 0) {
        texture_cache_release_list(HOST(((StorageState7ReleaseAndApplyModelOwner *)HOST(resource->owner_04))->model_20), 1);
        arena_free_list0_clone((*(StorageState7ReleaseAndApplyResource* *)&boot_screen_model));
        (*(StorageState7ReleaseAndApplyResource* *)&boot_screen_model) = 0;
    }

    fade_request_step_flag();
    task_run_scheduler_pass();
    task_run_scheduler_pass();

    if (descriptor->field_04 != -1) { /* -1 = no override */
        descriptor->field_08 = descriptor->field_04;
    }
}

/* --- 0x8022B128: state 6: formatting failed --- */

/* Storage state 6: "Formatting failed"; on A, re-poll the cards and go to
 * state 1 (ok), 3 (format prompt) or 2 (error). */
void storage_state6_format_failed(StorageState6FormatFailedDescriptor* descriptor) {
    text_queue_at_position(0x18, 0xF8, storage_messages[0x18]); /* "Formatting failed..." */

    if (descriptor->field_1C == 0) { /* fade phase idle */
        if ((pad_record_table[0]->pressed & 0x100) != 0) { /* A pressed */
            memory_card_reset_poll_state();
            descriptor->input_state_0C = memory_card_poll_both_slots(&descriptor->pad_10);

            switch (descriptor->input_state_0C) {
                case 0:
                    descriptor->state_00 = 1;
                    break;
                case 2:
                case 3:
                    descriptor->state_00 = 3;
                    break;
                default:
                    descriptor->state_00 = 2;
                    break;
            }
        }
    }
}

/* --- 0x8022B1E4: state 5: formatting completed --- */

/* Storage state 5: "Formatting completed"; on A, fade out with result 0. */
void storage_state5_format_completed(StorageState5FormatCompletedDescriptor* descriptor) {
    text_queue_at_position(0x18, 0xF8, storage_messages[0x17]);

    if (descriptor->field_1C == 0) {
        if ((pad_record_table[0]->pressed & 0x100) != 0) { /* A pressed */
            descriptor->field_1C = 3; /* fade phase 3: fade out */
            descriptor->field_08 = 0;
        }
    }
}

/* --- 0x8022B258: state 4: formatting --- */

/* Storage state 4: show "Now formatting..." and step the format state
 * machine; success goes to state 5, failure to state 6. */
void storage_state4_formatting(StorageState4FormattingDescriptor* descriptor) {
    s32 status;

    text_queue_at_position(0x18, 0xF8, storage_messages[0x14 + descriptor->field_10]);
    text_queue_at_position(0x18, 0x128, storage_messages[0x16]);

    if (memory_card_format_step(descriptor->field_10, &status) != 0) {
        if (status == 0) {
            menu_sound_play(0x14);
            descriptor->state_00 = 5;
        } else {
            if (status == -3) { /* card removed: status 1 (absent) */
                descriptor->field_0C = 1;
            }
            menu_sound_play(3);
            descriptor->state_00 = 6;
        }

        card_write_in_progress = 0; /* allow reset again */
    }
}

/* --- 0x8022B318: state 3: the format prompt --- */

/* Storage state 3: format prompt with a Yes/No cursor (+0x14: 0 = Yes,
 * 1 = No). Yes starts formatting (state 4); No fades out with result 0. */
void storage_state3_format_prompt(StorageState3FormatPromptDescriptor* descriptor) {
    s32 input;
    s32 color;
    u32 flags;

    text_queue_at_position(0x18, 0xB0, storage_messages[0xB + descriptor->field_10]);
    text_queue_at_position(0x18, 0xF8, storage_messages[0xF]);
    text_queue_at_position(0x18, 0x140, storage_messages[0x13]);

    /* selected answer white, the other grey */
    color = 0xFF808080;
    if (descriptor->field_14 == 0) {
        color = -1;
    }
    text_style_set_colour(color);

    text_queue_at_position(0xE0, 0x188, storage_messages[0]);

    color = 0xFF808080;
    if (descriptor->field_14 == 1) {
        color = -1;
    }
    text_style_set_colour(color);

    text_queue_at_position(0x158, 0x188, storage_messages[1]);

    if (descriptor->field_1C == 0) {
        descriptor->input_state_0C = memory_card_poll_both_slots(&descriptor->field_10);
        input = descriptor->input_state_0C;

        if (input == 2) { /* card still needs formatting */
            flags = pad_record_table[0]->pressed;

            /* left while on No, or right while on Yes: move the cursor */
            if (((flags & 1) != 0 && descriptor->field_14 == 1) ||
                ((flags & 2) != 0 && descriptor->field_14 == 0)) {
                menu_sound_play(0);
                descriptor->field_14 = descriptor->field_14 == 0;
            } else if ((flags & 0x100) != 0) { /* A */
                menu_sound_play(2);
                if (descriptor->field_14 == 0) {
                    card_write_in_progress = 1; /* defers reset while formatting */
                    memory_card_reset_format_state();
                    descriptor->state_00 = 4;
                } else {
                    descriptor->field_1C = 3;
                    descriptor->field_08 = 0;
                }
            }
        } else if (input == 0) {
            descriptor->state_00 = 1;
        } else {
            descriptor->state_00 = 2;
        }
    }
}

/* --- 0x8022B4D8: state 2: a card error; re-poll the card each frame --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

void storage_state2_card_error(StorageState3FormatPromptDescriptor *descriptor) {
    s32 *state;
    s32 y;

    state = &descriptor->input_state_0C;
    *state = memory_card_poll_both_slots(&descriptor->field_10);

    if (*state == 0 || *state == 7) {
        descriptor->state_00 = 1;
        return;
    }

    if (*state == 2) {
        descriptor->state_00 = 3;
        descriptor->field_14 = 1;
        return;
    }

    if (descriptor->field_1C == 0) {
        if ((pad_record_table[0]->pressed & 0x100) != 0) {
            descriptor->field_1C = 3;
            descriptor->field_08 = 0;
            return;
        }
    }

    switch (descriptor->input_state_0C) {
    case 3:
        text_queue_at_position(0x18, 0xf8, storage_messages[3 + descriptor->field_10]);
        y = 0x140;
        break;
    case 4:
        text_queue_at_position(0x18, 0xf8, storage_messages[5 + descriptor->field_10]);
        y = 0x140;
        break;
    case 5:
        text_queue_at_position(0x18, 0xf8, storage_messages[7 + descriptor->field_10]);
        y = 0x140;
        break;
    case 6:
        text_queue_at_position(0x18, 0x98, storage_messages[9 + descriptor->field_10]);
        y = 0xe0;
        break;
    default:
        text_queue_at_position(0x18, 0xf8, storage_messages[2]);
        y = 0x128;
        break;
    }

    text_queue_at_position(0x18, y, storage_messages[0xe]);
    y += 0x48;

    if (descriptor->input_state_0C == 6) {
        text_queue_at_position(0x18, y, storage_messages[0xd]);
        y += 0x48;
    }

    text_queue_at_position(0x18, y,
                storage_messages[descriptor->input_state_0C == 1
                                 ? STORAGE_STATE2_CARD_ERROR_TEXT_INPUT_1
                                 : STORAGE_STATE2_CARD_ERROR_TEXT_DEFAULT]);
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x8022B6F4: state 1: no space, or a card detected --- */

/* Storage state 1: "insufficient space" messages (status 7) or "card
 * detected"; re-polls every frame and fades out with result 0 on A. */
void storage_state1_no_space_or_card(StorageState *state) {
  const char *messages = storage_screen_strings; /* skies: language: its strings may have moved */
  if (state->input_state_0C == 7) { /* no room, existing save present */
    text_add_debug_line(24, 200, (char *)skies_language_string(messages + 0x5D4), storage_slot_letters[state->field_10]); /* 'A' or 'B' */
    ((void * (*)(s16, s16, const char *))text_queue_at_position)(24, 272, skies_language_string(messages + 0x624));
    ((void * (*)(s16, s16, const char *))text_queue_at_position)(24, 344, skies_language_string(messages + 0x678));
    ((void * (*)(s16, s16, const char *))text_queue_at_position)(24, 392, skies_language_string(messages + 0x6A8));
  } else {
    ((void * (*)(s16, s16, const char *))text_queue_at_position)(24, 320, ((const char * *)&storage_messages)[18]);
  }
  state->input_state_0C = memory_card_poll_both_slots(&state->field_10);
  if (state->input_state_0C != 0 && state->input_state_0C != 7) {
    state->state_00 = 2;
  } else if (state->flag_1C == 0 && (pad_record_table[0]->pressed & 0x100)) {
    state->flag_1C = 3;
    state->mode_08 = 0;
  }
}

/* --- 0x8022B808: storage screen setup: poll the card and load the storage model --- */

/*
 * Departure from the decomp: the model file keeps its retail layout, as the model
 * relocation (model_load_relocate_mld) leaves it, so the header's record word at +0x4 and the
 * first record's texture list word at +0x20 hold guest addresses (guest.h) and are
 * read through HOST().
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008.
 *
 * Polls the memory card; when there is input state, loads the storage model
 * (model_load_with_textures), registers its first record's texture list (texture_cache_register_list), sets up
 * the fade and picks state 2 or 3; otherwise state 7.
 */

void storage_screen_setup(StorageScreenSetupState* state) {
    memory_card_reset_poll_state();
    state->input_state_0C = memory_card_poll_both_slots(state->field_10);

    if (state->input_state_0C == 0) {
        state->mode_08 = 0;
        state->state_00 = 7;
    } else {
        state->mode_08 = 2;
        (*(SpriteModel* *)&boot_screen_model) = model_load_with_textures(storage_screen_setup_path);
        texture_cache_register_list(HOST(((StorageScreenSetupInner *)HOST((*(SpriteModel* *)&boot_screen_model)->records_04))->value_20));
        fade_restart_with_idle_dimmer();
        fade_set_black_now();
        state->flag_18 = 1;
        state->flag_1C = 1;

        if (state->input_state_0C == 2) {
            state->state_00 = 3;
            state->flag_14 = 1;
        } else {
            state->state_00 = 2;
        }
    }
}

/* --- 0x8022B8BC: send a payload to the field script when flag bit 0x10 of word 0x22 is set --- */

void storage_screen_send_script_payload(s32 mode, s32 payload) {
    s32 handle;

    if ((*(u32*)(event_flag_bits + 0x88) & 0x10) != 0) {
        handle = rumble_default_channel();

        switch (mode) {
            case 0:
                storage_rumble_sequence.duration_08_s32 = payload;
                ship_handle_sequence_task_create(handle, &storage_rumble_sequence);
                break;
            case 1:
                storage_rumble_sequence.duration_08_s32 = payload;
                ship_handle_sequence_task_create(handle, &storage_rumble_sequence);
                break;
            default:
                storage_rumble_sequence.duration_08_s32 = payload;
                ship_handle_sequence_task_create(handle, &storage_rumble_sequence);
                break;
        }
    }
}
