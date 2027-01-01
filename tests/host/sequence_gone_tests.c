/*
 * MusyX's seqContinue and seqSpeed asked for a sequence that has ended (src/musyx/fn_80267B04.c,
 * fn_80267A20.c): a player's crash after a battle (the development notes, "A table index that
 * wraps"). Without their test for it this program stops with a bad memory address.
 */

#include <stdio.h>

#include "../../src/musyx/fn_80267A20.c"
#include "../../src/musyx/fn_80267B04.c"

SequenceInstance lbl_8031ED08[8];
SequenceInstance *lbl_80347C74, *lbl_80347C78, *lbl_80347C7C;
Note *lbl_80347C6C;
void fn_8026CED0(u32 id) { (void)id; }

static int failed;
#define CHECK(what) ((what) ? (void)0 : (void)(failed = 1, printf("line %d: %s\n", __LINE__, #what)))

int main(void) {
    SequenceInstance *const paused = &lbl_8031ED08[2];

    /* On neither list, as an id and as a cross-fade's second. */
    fn_80267B04(0x25);
    fn_80267B04(0x25 | 0x80000000);
    fn_80267A20(0x25, 0x100);
    fn_80267A20(0x25 | 0x80000000, 0x100);
    CHECK(lbl_80347C7C == 0 && lbl_80347C78 == 0);

    /* A paused one still comes back. */
    paused->index = 2;
    paused->publicId = 0x25;
    paused->state = 2;
    lbl_80347C78 = paused;
    fn_80267B04(0x24);
    CHECK(paused->state == 2 && lbl_80347C78 == paused);
    fn_80267B04(0x25);
    CHECK(paused->state == 1 && lbl_80347C78 == 0 && lbl_80347C7C == paused);
    fn_80267A20(0x25, 0x180);
    CHECK(paused->sections[0].speed == 0x180 && paused->sections[15].speed == 0x180);
    paused->crossfade.flags = 8 | 1;
    fn_80267B04(0x25 | 0x80000000);
    CHECK(paused->crossfade.flags == 1);

    printf(failed ? "a sequence that has gone: failed\n" : "a sequence that has gone: all passed\n");
    return failed;
}
