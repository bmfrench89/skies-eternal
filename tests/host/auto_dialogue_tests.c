#include "auto_advance.h"

#include <stdio.h>
#include <stdlib.h>

#define CHECK(expression) do { if (!(expression)) { \
    fprintf(stderr, "auto dialogue line %d: %s\n", __LINE__, #expression); exit(1); \
} } while (0)

enum { PAGE = 0x208, CLOSE = 0x88 };
static int replay_turn;

int skies_pad_dialogue_confirm(int due) { return replay_turn || due; }

static void wait_ticks(unsigned int flags, unsigned int chars, int ticks) {
    for (int i = 0; i < ticks; ++i) {
        CHECK(!skies_auto_dialogue_wait(flags, chars));
    }
}

static void expect_turn(const char *speed, unsigned int chars, int ticks) {
    CHECK(skies_auto_dialogue_set(speed));
    CHECK(skies_auto_dialogue_enabled());
    CHECK(skies_auto_dialogue_progress() == 0);
    wait_ticks(PAGE, chars, ticks - 1);
    CHECK(skies_auto_dialogue_progress() > 0);
    CHECK(skies_auto_dialogue_wait(PAGE, chars));
    skies_auto_dialogue_reset();
    wait_ticks(CLOSE, chars, ticks - 1);
    CHECK(skies_auto_dialogue_wait(CLOSE, chars));
    skies_auto_dialogue_reset();
}

int main(void) {
    CHECK(!skies_auto_dialogue_enabled());
    wait_ticks(PAGE, 30, 300);
    expect_turn("slow", 30, 90);
    expect_turn("normal", 30, 60);
    expect_turn("fast", 30, 40);
    expect_turn("normal", 1, 31);
    expect_turn("normal", 1000, 150);
    expect_turn("fixed", 1, 90);
    expect_turn("fixed", 1000, 90);

    CHECK(skies_auto_dialogue_set("normal"));
    CHECK(!skies_auto_dialogue_set("invalid"));
    wait_ticks(PAGE, 30, 30);
    CHECK(skies_auto_dialogue_progress() == 0.5f);
    skies_auto_dialogue_input(1, 1); /* an overlay owns the shortcut and suspends the clock */
    wait_ticks(PAGE, 30, 300);
    CHECK(skies_auto_dialogue_progress() == 0);
    skies_auto_dialogue_input(0, 1); /* still held as the overlay closes */
    wait_ticks(PAGE, 30, 29);
    CHECK(skies_auto_dialogue_wait(PAGE, 30));

    skies_auto_dialogue_input(0, 0);
    skies_auto_dialogue_input(0, 1);
    skies_auto_dialogue_input(0, 1);
    wait_ticks(PAGE, 30, 300);
    CHECK(skies_auto_dialogue_progress() < 0);
    skies_auto_dialogue_input(0, 0);
    skies_auto_dialogue_input(0, 1);
    wait_ticks(PAGE, 30, 59);
    skies_auto_dialogue_reset(); /* manual turn or loaded state */
    wait_ticks(CLOSE, 30, 59);
    CHECK(skies_auto_dialogue_wait(CLOSE, 30));

    /* The touch screen's button: shown while a message is up, one tap is one change. */
    CHECK(skies_auto_dialogue_set("normal"));
    CHECK(!skies_auto_dialogue_reading());
    skies_auto_dialogue_input(0, 0);
    CHECK(skies_auto_dialogue_reading() && !skies_auto_dialogue_paused());
    skies_auto_dialogue_tap();
    skies_auto_dialogue_input(0, 0);
    skies_auto_dialogue_input(0, 0);
    CHECK(skies_auto_dialogue_paused());
    wait_ticks(PAGE, 30, 300);
    skies_auto_dialogue_tap(); /* while an overlay has the controller: dropped */
    skies_auto_dialogue_input(1, 0);
    CHECK(!skies_auto_dialogue_reading());
    skies_auto_dialogue_input(0, 0);
    CHECK(skies_auto_dialogue_paused());
    skies_auto_dialogue_tap();
    skies_auto_dialogue_input(0, 0);
    CHECK(!skies_auto_dialogue_paused());
    wait_ticks(PAGE, 30, 59);
    CHECK(skies_auto_dialogue_wait(PAGE, 30));

    CHECK(skies_auto_dialogue_set("fast"));
    wait_ticks(PAGE | 0x10, 30, 300); /* timed or selection */
    wait_ticks(PAGE | 0x40, 30, 300); /* script pause */
    wait_ticks(0x200, 30, 300); /* no continue marker */
    wait_ticks(8, 30, 300); /* missing end code */
    wait_ticks(PAGE, 0, 300);
    wait_ticks(CLOSE | 0x1000, 30, 39); /* no skip: the page is up, and A would turn it */
    CHECK(skies_auto_dialogue_wait(CLOSE | 0x1000, 30));
    skies_auto_dialogue_reset();
    wait_ticks(PAGE, 30, 39);
    CHECK(skies_auto_dialogue_set(NULL)); /* switch off with one tick left */
    wait_ticks(PAGE, 30, 300);
    CHECK(!skies_auto_dialogue_enabled());
    replay_turn = 1;
    CHECK(!skies_auto_dialogue_wait(PAGE | 0x10, 30));
    CHECK(skies_auto_dialogue_wait(PAGE, 30));
    puts("Auto-advance dialogue tests passed");
    return 0;
}
