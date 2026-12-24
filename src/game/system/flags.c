/*
 * flags: the game flag bitmap event_flag_bits.
 *
 * flags_clear_all clears the bitmap and the byte table script_byte_variables (a new game) and
 * flags_clear_not_kept_by_save the part a restored save must not keep. flag_425_clear to flag_40f_test
 * set, clear and test the two runs of flags 0x40F + id and 0x425 + id. The four
 * functions at 801CAE84 are hooks retail left empty.
 */

typedef unsigned char u8;
typedef unsigned int u32;
typedef signed char s8;
typedef signed int s32;

extern u8 script_byte_variables[];
extern u32 event_flag_bits[];

extern int ship_stats_selector_id_valid(int selector_id);
extern void ship_stats_selectors_apply_shared(void);

int flags_hook_return_one(void);
void field_teardown_hook_stub(void);
void shutdown_hook_stub(void);
void boot_hook_stub(void);
void flags_clear_not_kept_by_save(void);
void flags_clear_all(void);
void flag_425_clear(int selector_id);
void flag_425_set(int selector_id);
void flag_40f_set_with_partner(s32 id);
int flag_425_test(int selector_wide);
int flag_40f_test(int selector_wide);

/* --- 0x801CAE84: hook that returns 1 --- */

/*
 * Stub hook: returns 1. Callers pass a callback and 0, which are ignored.
 */
int flags_hook_return_one(void) {
    return 1;
}

/* --- 0x801CAE8C: an empty hook of the field teardown --- */

/*
 * Empty stub (called from the field teardown field_mode_teardown).
 */
/*
 * field_teardown_hook_stub: an empty hook of the field teardown.
 *
 * Game: called from the field teardown; does nothing in this build.
 * In: none.
 * Out: none.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void field_teardown_hook_stub(void) {
}

/* --- 0x801CAE90: an empty hook of the disc error screen and the shutdown --- */

/*
 * Empty stub (called from disc_error_show_until_recovered and game_shut_down).
 */
/*
 * shutdown_hook_stub: an empty hook of the disc error screen and the shutdown.
 *
 * Game: called from the disc error screen and the shutdown; does nothing in this build.
 * In: none.
 * Out: none.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void shutdown_hook_stub(void) {
}

/* --- 0x801CAE94: an empty hook of the boot --- */

/*
 * Empty stub (called from the asm game_boot).
 */
/*
 * boot_hook_stub: an empty hook of the boot.
 *
 * Game: called from the boot; does nothing in this build.
 * In: none.
 * Out: none.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void boot_hook_stub(void) {
}

/* --- 0x801CAE98: clear the flags a restored save must not keep --- */

/*
 * After a save-state restore (save_restore_game_from_image), clears words 0x3A..0x3F of
 * the flag bitmap event_flag_bits and bytes 0x80..0x11E of script_byte_variables.
 */
void flags_clear_not_kept_by_save(void) {
    int i;
    u32 zero = 0;

    event_flag_bits[0x3A] = zero;
    event_flag_bits[0x3B] = zero;
    event_flag_bits[0x3C] = zero;
    event_flag_bits[0x3D] = zero;
    event_flag_bits[0x3E] = zero;
    event_flag_bits[0x3F] = zero;

    /* The last byte, 0x11F, is not cleared. */
    for (i = 0x80; i < 0x11F; i++) {
        script_byte_variables[i] = 0;
    }
}

/* --- 0x801CAF30: clear every game flag --- */

/*
 * Clears the whole flag bitmap event_flag_bits (0x356 words) and the byte
 * table script_byte_variables (0x120 bytes).
 */
void flags_clear_all(void) {
    unsigned int i;

    for (i = 0; i < 0x356; i++) {
        event_flag_bits[i] = 0;
    }

    for (i = 0; i < 0x120; i++) {
        script_byte_variables[i] = 0;
    }
}

/* --- 0x801E49F8: clear flag 0x425 + id --- */

/* Clears flag 0x425 + index in the game flag bitmap when index is 0..0x15. */
void flag_425_clear(int selector_id) {
    if (ship_stats_selector_id_valid(selector_id) != 0) {
        unsigned int bit = selector_id + 0x425;
        event_flag_bits[bit >> 5] &= ~(1 << (bit & 0x1F));
    }
}

/* --- 0x801E4A54: set flag 0x425 + id --- */

/* Sets flag 0x425 + index in the game flag bitmap when index is 0..0x15. */
void flag_425_set(int selector_id) {
    if (ship_stats_selector_id_valid(selector_id) != 0) {
        unsigned int bit = selector_id + 0x425;
        event_flag_bits[bit >> 5] |= 1U << (bit & 0x1F);
    }
}

/* --- 0x801E4AB0: set flag 0x40F + id, and 0x425 + id when its partner's is clear --- */

static inline s32 partner_pending(s32 id)
{
    u32 flag;
    u32 bit;
    u32 mask;
    s32 pending = 0;

    if (ship_stats_selector_id_valid(id) != 0) {
        bit = (s8)(id ^ 1) + 0x425;
        mask = 1 << (bit & 0x1F);
        flag = event_flag_bits[bit >> 5] & mask;
        flag = flag != 0;
        if (!flag) {
            pending = 1;
        }
    }
    return pending;
}

void flag_40f_set_with_partner(s32 id)
{
    u32 bit;
    s32 pending;

    if (ship_stats_selector_id_valid(id) == 0) {
        return;
    }
    bit = id + 0x40F;
    event_flag_bits[bit >> 5] |= 1 << (bit & 0x1F);
    if (ship_stats_selector_id_valid(id) != 0) {
        pending = partner_pending(id);
        if (pending != 0 && ship_stats_selector_id_valid(id) != 0) {
            bit = id + 0x425;
            event_flag_bits[bit >> 5] |= 1 << (bit & 0x1F);
        }
    }
    ship_stats_selectors_apply_shared();
}

/* --- 0x801E4BBC: test flag 0x425 + id --- */

/*
 * Returns 1 when flag 0x425 + index is set in the game flag bitmap
 * (no range check).
 */
int flag_425_test(int selector_wide) { signed char selector = (signed char)selector_wide; /* skies: narrowed on entry, as on PowerPC */
    unsigned int* table = event_flag_bits;
    unsigned int bit = (int)selector + 0x425;
    unsigned int value = table[bit >> 5] & (1U << (bit & 0x1F));
    return (-value | value) >> 31;
}

/* --- 0x801E4BF4: test flag 0x40F + id --- */

/*
 * Returns 1 when flag 0x40F + index is set in the game flag bitmap
 * (no range check).
 */
int flag_40f_test(int selector_wide) { signed char selector = (signed char)selector_wide; /* skies: narrowed on entry, as on PowerPC */
    unsigned int* table = event_flag_bits;
    unsigned int bit = (int)selector + 0x40F;
    unsigned int value = table[bit >> 5] & (1U << (bit & 0x1F));
    return (-value | value) >> 31;
}
