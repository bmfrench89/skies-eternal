#include "musyx_sequence_types.h"

/*
 * fn_80267B04: MusyX's seqContinue, resumes a paused sequence.
 *
 * Game: the field's music, set aside for a battle or a shop, comes back through it
 *   (music_resume_set_aside, by sndSeqContinue, fn_8026DC54).
 * In: the sequence's public id; its top bit asks for the second sequence of a cross-fade.
 * Out: none.
 * Side effects: moves a paused instance to the active list, or takes back the pause asked of a
 *   cross-fade's second sequence. Nothing for an id that is on neither list.
 * Departure from the decomp: retail has no test for that last case (seqPause, seqStop, seqMute and
 *   seqVolume have one). GetPrivateId's -1 then becomes index 0x7FFFFFFF, whose 32-bit address
 *   wraps round to just before the table, and retail clears a bit there; a 64-bit host reads
 *   21 TB past the table and crashes. The sound manager sees the id finished on its next update
 *   and starts the music again, here as there.
 *   porting rules: "Retail bugs the port must handle"; the development notes, "A table index
 *   that wraps".
 * Confirmed: a player's crash report (2.3.0, Pixel 9a, 2027-01-01): music 0x25 after Bleigock,
 *   the fault at lbl_8031ED08 + 0x7FFFFFFF * 0x26A0 + 0x1602. tests/host/sequence_gone_tests.c.
 */
void fn_80267B04(u32 sequenceId)
{
    SequenceInstance *sequence;

    sequenceId = GetPrivateId(sequenceId);
    if (sequenceId == 0xFFFFFFFF) {
        return; /* skies: on neither list */
    }
    if ((sequenceId & 0x80000000) == 0) {
        sequence = &lbl_8031ED08[sequenceId];
        if (sequence->state == 2) {
            if (sequence->previous != 0) {
                sequence->previous->next = sequence->next;
            } else {
                lbl_80347C78 = sequence->next;
            }
            if (sequence->next != 0) {
                sequence->next->previous = sequence->previous;
            }
            if ((sequence->next = lbl_80347C7C) != 0) {
                lbl_80347C7C->previous = sequence;
            }
            sequence->previous = 0;
            lbl_80347C7C = sequence;
            sequence->state = 1;
        }
    } else {
        lbl_8031ED08[sequenceId & ~0x80000000].crossfade.flags &= ~8;
    }
}
