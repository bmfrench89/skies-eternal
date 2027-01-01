#include "musyx_sequence_types.h"

/*
 * fn_80267A20: MusyX's seqSpeed, sets a sequence's playing speed.
 *
 * Game: none of the game's own code was seen to call it (sndSeqSpeed, fn_8026DC0C).
 * In: the sequence's public id (top bit: a cross-fade's second sequence); the speed.
 * Out: none.
 * Side effects: writes the speed of all 16 sections, or keeps it for the second sequence. Nothing
 *   for an id that is on neither list: retail has no test for that, and a 64-bit host would write
 *   21 TB past the table (fn_80267B04 has the case).
 *   porting rules: "Retail bugs the port must handle".
 * Confirmed: read from the code; tests/host/sequence_gone_tests.c.
 */
void fn_80267A20(u32 sequenceId, int speed_wide)
{ u16 speed = (u16)speed_wide; /* skies: narrowed on entry, as on PowerPC */
    u32 section;

    sequenceId = GetPrivateId(sequenceId);
    if (sequenceId == 0xFFFFFFFF) {
        return; /* skies: on neither list */
    }
    if ((sequenceId & 0x80000000) == 0) {
        for (section = 0; section < 16; ++section) {
            lbl_8031ED08[sequenceId].sections[section].speed = speed;
        }
    } else {
        sequenceId &= ~0x80000000;
        lbl_8031ED08[sequenceId].crossfade.flags |= 0x20;
        lbl_8031ED08[sequenceId].crossfade.secondSpeed = speed;
    }
}
