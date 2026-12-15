/*
 * Override for src/matching/fn_8027C028.c (MusyX salInitDspCtrl): keeps each voice's
 * ITD buffer as a host pointer. Retail steps the ITD buffer address as a u32 and
 * stores it back in the voice's itdBuffer, which truncates a host pointer;
 * salBuildCommandList clears that buffer through it. The parameter block, patch data
 * and ITD addresses written into the parameter blocks for the DSP keep their low 32
 * bits: only the DSP reads them, and the host DSP places such an address back in
 * MEM1, where salMalloc put the block (src/host/dsp.c).
 * Port rule: preserve retail ABI and data assumptions.
 *
 * Records the voice and studio counts, allocates the command list, surround buffer,
 * voice array (host DspVoice records), ITD buffers and each voice's parameter block
 * and patch data, partitions and clears every studio's mix buffers, activates studio
 * zero with the requested surround type, allocates and resets the HRTF history, and
 * returns 1, or 0 at the first failed allocation.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

#include "musyx_dspctrl_types.h"

/* A buffer's address as the DSP sees it: the low 32 bits of the host address. */
#define DSP_ADDRESS(pointer) ((u32)(__UINTPTR_TYPE__)(pointer))

extern void *lbl_80347D58;
extern void *lbl_80347D78;
extern void *lbl_80347D80;
extern s32 *lbl_80347D84;
extern s16 *lbl_80347D88;
extern DspVoice *lbl_80347D8C;
extern u8 lbl_80347DC4;
extern u8 lbl_80347DC5;

extern void *memset(void *destination, int value, unsigned int length);
extern void DCFlushRange(void *address, u32 length);
extern void DCFlushRangeNoSync(void *address, u32 length);
extern void DCInvalidateRange(void *address, u32 length);
extern void fn_80232EF0(void *address, u32 length);
extern u32 fn_802849D4(void);
extern void *fn_802855BC(u32 size);

extern void fn_8027C3DC(void);
extern void fn_8027C4F4(u8 studio, u32 is_master, s32 type);

u32 fn_8027C028(int voice_count_wide, int studio_count_wide, u32 default_studio_surround)
{
    /* skies: narrowed on entry, as on PowerPC */
    u8 voice_count = (u8)voice_count_wide;
    u8 studio_count = (u8)studio_count_wide;
    u32 voice_index;
    u32 changed_index;
    u8 *itd_address;

    lbl_80347DC5 = voice_count;
    lbl_80347DC4 = studio_count;
    lbl_80347D58 = (void *)(__UINTPTR_TYPE__)fn_802849D4();

    if ((lbl_80347D78 = fn_802855BC(0x800)) != 0) {
        if ((lbl_80347D84 = fn_802855BC(0x280)) != 0) {
            memset(lbl_80347D84, 0, 0x280);
            DCFlushRange(lbl_80347D84, 0x280);

            if ((lbl_80347D8C = fn_802855BC(lbl_80347DC5 * sizeof(DspVoice))) != 0) {
                if ((lbl_80347D88 = fn_802855BC(lbl_80347DC5 * 0x40)) != 0) {
                    DCInvalidateRange(lbl_80347D88, lbl_80347DC5 * 0x40);
                    itd_address = (u8 *)lbl_80347D88;

                    for (voice_index = 0; voice_index < lbl_80347DC5; ++voice_index) {
                        lbl_80347D8C[voice_index].state = 0;
                        lbl_80347D8C[voice_index].post_break = 0;
                        lbl_80347D8C[voice_index].startup_break = 0;
                        lbl_80347D8C[voice_index].last_update.pitch = 0xFF;
                        lbl_80347D8C[voice_index].last_update.volume = 0xFF;
                        lbl_80347D8C[voice_index].last_update.volume_aux_a = 0xFF;
                        lbl_80347D8C[voice_index].last_update.volume_aux_b = 0xFF;
                        lbl_80347D8C[voice_index].parameter_block = fn_802855BC(0xBC);
                        memset(lbl_80347D8C[voice_index].parameter_block, 0, 0xBC);
                        lbl_80347D8C[voice_index].patch_data = fn_802855BC(0x80);
                        lbl_80347D8C[voice_index].parameter_block->current_high =
                            DSP_ADDRESS(lbl_80347D8C[voice_index].parameter_block) >> 16;
                        lbl_80347D8C[voice_index].parameter_block->current_low =
                            (u16)DSP_ADDRESS(lbl_80347D8C[voice_index].parameter_block);
                        lbl_80347D8C[voice_index].parameter_block->update.data_high =
                            DSP_ADDRESS(lbl_80347D8C[voice_index].patch_data) >> 16;
                        lbl_80347D8C[voice_index].parameter_block->update.data_low =
                            (u16)DSP_ADDRESS(lbl_80347D8C[voice_index].patch_data);
                        lbl_80347D8C[voice_index].parameter_block->itd.buffer_high =
                            DSP_ADDRESS(itd_address) >> 16;
                        lbl_80347D8C[voice_index].parameter_block->itd.buffer_low = DSP_ADDRESS(itd_address);
                        lbl_80347D8C[voice_index].itd_buffer = itd_address;
                        itd_address += 0x40;
                        lbl_80347D8C[voice_index].virtual_sample_id = 0xFFFFFFFF;
                        fn_80232EF0(lbl_80347D8C[voice_index].parameter_block, 0xBC);

                        for (changed_index = 0; changed_index < 5; ++changed_index) {
                            lbl_80347D8C[voice_index].changed[changed_index] = 0;
                        }
                    }

                    for (voice_index = 0; voice_index < lbl_80347DC4; ++voice_index) {
                        lbl_8033A598[voice_index].state = 0;
                        if ((lbl_8033A598[voice_index].parameter_block = fn_802855BC(0x36)) == 0) {
                            return 0;
                        }
                        if ((lbl_8033A598[voice_index].main_buffer[0] = fn_802855BC(0x3C00)) == 0) {
                            return 0;
                        }

                        memset(lbl_8033A598[voice_index].main_buffer[0], 0, 0x3C00);
                        DCFlushRangeNoSync(lbl_8033A598[voice_index].main_buffer[0], 0x3C00);
                        lbl_8033A598[voice_index].main_buffer[1] =
                            lbl_8033A598[voice_index].main_buffer[0] + 0x1E0;
                        lbl_8033A598[voice_index].aux_a_buffer[0] =
                            lbl_8033A598[voice_index].main_buffer[1] + 0x1E0;
                        lbl_8033A598[voice_index].aux_a_buffer[1] =
                            lbl_8033A598[voice_index].aux_a_buffer[0] + 0x1E0;
                        lbl_8033A598[voice_index].aux_a_buffer[2] =
                            lbl_8033A598[voice_index].aux_a_buffer[1] + 0x1E0;
                        lbl_8033A598[voice_index].aux_b_buffer[0] =
                            lbl_8033A598[voice_index].aux_a_buffer[2] + 0x1E0;
                        lbl_8033A598[voice_index].aux_b_buffer[1] =
                            lbl_8033A598[voice_index].aux_b_buffer[0] + 0x1E0;
                        lbl_8033A598[voice_index].aux_b_buffer[2] =
                            lbl_8033A598[voice_index].aux_b_buffer[1] + 0x1E0;

                        memset(lbl_8033A598[voice_index].parameter_block, 0, 0x36);
                        lbl_8033A598[voice_index].host_depop_sum.left =
                            lbl_8033A598[voice_index].host_depop_sum.right =
                                lbl_8033A598[voice_index].host_depop_sum.surround = 0;
                        lbl_8033A598[voice_index].host_depop_sum.aux_a_left =
                            lbl_8033A598[voice_index].host_depop_sum.aux_a_right =
                                lbl_8033A598[voice_index].host_depop_sum.aux_a_surround = 0;
                        lbl_8033A598[voice_index].host_depop_sum.aux_b_left =
                            lbl_8033A598[voice_index].host_depop_sum.aux_b_right =
                                lbl_8033A598[voice_index].host_depop_sum.aux_b_surround = 0;
                        DCFlushRangeNoSync(lbl_8033A598[voice_index].parameter_block, 0x36);
                    }

                    fn_8027C4F4(0, 1, default_studio_surround != 0 ? 1 : 0);
                    if ((lbl_80347D80 = fn_802855BC(0x100)) == 0) {
                        return 0;
                    }

                    fn_8027C3DC();
                    return 1;
                }
            }
        }
    }

    return 0;
}
