/*
 * The title menu's third line, "New Game+" (docs/new-game-plus.md). The game's own menu has
 * room for a third entry and no picture for one, so the line is its "New Game" and its hand
 * drawn again a row further down, with a "+" painted here to match the letters.
 */
#include "new_game_plus.h"

#include <dolphin/gx/GXEnum.h>
#include <dolphin/gx/GXStruct.h>
#include <dolphin/gx/GXTexture.h>
#include <math.h>
#include <stdlib.h>

#include "../../game/include/sprite.h"

extern u8 title_menu_sprite1[]; /* "New Game" */
extern u8 title_menu_sprite2[]; /* the hand beside it */
extern u8 title_menu_sprite3[]; /* the hand beside "Continue" */
extern f32 title_submit_sprite(void *list, f32 depth, f32 angle, f32 rgb, f32 alpha, u32 flags, u32 mode);
extern void skies_save_state_notice_for(const char *text, float seconds);
extern unsigned char *skies_rgba_texture(void *object, unsigned char *pixels, unsigned width, unsigned height);

int skies_sprite_new_game_plus;

enum { PLUS = 28, FINE = 4, SIDE = PLUS * FINE }; /* the picture: its size on the 640x480 screen, texels a pixel */

static GXTexObj plus_texture;
static unsigned char *plus_pixels;

/* The plus as measured against the letters on screen: as tall as their "e" and "w" and standing on
 * the same line, its middle this far from the picture's corner. */
#define HALF_LENGTH 8.0f
#define HALF_WIDTH 2.2f
#define MIDDLE 11.0f

/* The disc's "Continue" stands 37 pixels under "New Game" where its hand moves 40; the third line
 * keeps the letters' step, so the three are evenly spaced. */
#define ROW_TRIM 6.0f

/* How far (x, y) is outside a plus about the origin. */
static float outside_plus(float x, float y) {
    const float across = fmaxf(fabsf(x) - HALF_LENGTH, fabsf(y) - HALF_WIDTH);
    const float down = fmaxf(fabsf(x) - HALF_WIDTH, fabsf(y) - HALF_LENGTH);

    return fminf(across, down);
}

static void lay(float *colour, float r, float g, float b, float cover) {
    const float part = fminf(fmaxf(cover, 0.0f), 1.0f);
    const float alpha = part + colour[3] * (1.0f - part);

    if (alpha > 0.0f) {
        colour[0] = (r * part + colour[0] * colour[3] * (1.0f - part)) / alpha;
        colour[1] = (g * part + colour[1] * colour[3] * (1.0f - part)) / alpha;
        colour[2] = (b * part + colour[2] * colour[3] * (1.0f - part)) / alpha;
    }
    colour[3] = alpha;
}

/* The letters' look, back to front: a violet shadow, a blue side below and to the right, a
 * navy outline, and a face from white at the top to yellow at the foot. */
static unsigned char *paint_plus(void) {
    unsigned char *pixels = malloc(SIDE * SIDE * 4);
    int px, py, c, step;

    if (pixels == NULL) {
        return NULL;
    }
    for (py = 0; py < SIDE; py++) {
        for (px = 0; px < SIDE; px++) {
            const float x = ((float)px + 0.5f) / FINE - MIDDLE;
            const float y = ((float)py + 0.5f) / FINE - MIDDLE;
            const float face = fminf(fmaxf((y + 6.0f) / 11.0f, 0.0f), 1.0f);
            float side = 100.0f;
            float colour[4] = {0.0f, 0.0f, 0.0f, 0.0f};

            for (step = 0; step <= 6; step++) {
                side = fminf(side, outside_plus(x - 0.5f * (float)step, y - 0.5f * (float)step));
            }
            lay(colour, 148, 138, 206, (1.7f - outside_plus(x - 4.5f, y - 4.7f)) * FINE);
            lay(colour, 72, 160, 252, (1.7f - side) * FINE);
            lay(colour, 38, 36, 92, (1.7f - outside_plus(x, y)) * FINE);
            lay(colour, 255, 255 - 9 * face, 255 - 235 * face, -outside_plus(x, y) * FINE);
            for (c = 0; c < 3; c++) {
                pixels[(py * SIDE + px) * 4 + c] = (unsigned char)(colour[c] + 0.5f);
            }
            pixels[(py * SIDE + px) * 4 + 3] = (unsigned char)(colour[3] * 255.0f + 0.5f);
        }
    }
    return pixels;
}

void skies_new_game_plus_bind(void) { GXLoadTexObj(&plus_texture, GX_TEXMAP0); }

static float top_of(const SpriteGroup *group) {
    return group->origin_y_18 + ((const SpriteEntry *)HOST(group->entries_04))->y0_08;
}

/*
 * skies_new_game_plus_draw_line (port; --new-game-plus).
 * Game: none. Called by title_menu_draw_entries after the game's two lines and its hand.
 * In: the depth to draw at; the line's brightness and alpha; whether the hand is on it, and
 *   the hand's alpha.
 * Out: none.
 * Side effects: draws; with the hand on the line, a notice asks for feedback. The two groups
 *   move down for their own draw and are put back.
 * Confirmed: see docs/new-game-plus.md.
 */
void skies_new_game_plus_draw_line(float depth, float rgb, float alpha, int selected, float hand_alpha) {
    SpriteGroup *text = (SpriteGroup *)title_menu_sprite1;
    SpriteGroup *hand = (SpriteGroup *)title_menu_sprite2;
    const float rows = 2.0f * (top_of((const SpriteGroup *)title_menu_sprite3) - top_of(hand)) - ROW_TRIM;
    const SpriteEntry *letters = (const SpriteEntry *)HOST(text->entries_04) + (text->count_08 - 1);
    SpriteEntry *entry = (SpriteEntry *)HOST(hand->entries_04);
    const SpriteGroup hand_kept = *hand;
    const SpriteEntry entry_kept = *entry;
    const float text_y = text->origin_y_18;

    if (plus_pixels == NULL) {
        unsigned char *pixels = paint_plus();

        plus_pixels = pixels == NULL ? NULL : skies_rgba_texture(&plus_texture, pixels, SIDE, SIDE);
    }
    text->origin_y_18 += rows;
    depth = title_submit_sprite(text, depth, 0.0f, rgb, alpha, 0, 0);
    if (plus_pixels != NULL) {
        /* The hand's group with one entry, the size of the "+" and where it goes. */
        entry->x0_04 = text->origin_x_14 + letters->x1_0C + 2.25f - MIDDLE;
        entry->y0_08 = text->origin_y_18 + letters->y1_10 - 19.25f - MIDDLE;
        entry->x1_0C = entry->x0_04 + PLUS;
        entry->y1_10 = entry->y0_08 + PLUS;
        entry->color_14 = 0xFFFFFFFFu;
        hand->origin_x_14 = 0.0f;
        hand->origin_y_18 = 0.0f;
        hand->count_08 = 1;
        skies_sprite_new_game_plus = 1;
        depth = title_submit_sprite(hand, depth, 0.0f, rgb, alpha, 0, 0);
        skies_sprite_new_game_plus = 0;
        *entry = entry_kept;
        *hand = hand_kept;
    }
    text->origin_y_18 = text_y;
    if (selected) {
        /* For as long as the hand is here: asked again every tick, it goes soon after the last.
         * On the load screen, after the pick, it would lie over a save. */
        skies_save_state_notice_for("New Game+ is a beta: tell us on Discord how it plays", 0.25f);
        hand->origin_y_18 += rows;
        title_submit_sprite(hand, depth, 0.0f, 1.0f, hand_alpha, 0, 0);
        *hand = hand_kept;
    }
}
