/*
 * HUD and menu edge pinning for --widescreen (port only; src/features/graphics/widescreen.c,
 * docs/widescreen.md "Edge pinning"). A HUD or menu drawer sets a pin as it starts drawing and
 * puts the earlier one back as it ends; with the feature off the calls do nothing and
 * return 0, so the default build draws as retail does.
 */
#ifndef SKIES_GAME_WIDESCREEN_PIN_H
#define SKIES_GAME_WIDESCREEN_PIN_H

#define SKIES_PIN_NONE 0
#define SKIES_PIN_LEFT (-1)
#define SKIES_PIN_RIGHT 1
#define SKIES_PIN_SPAN 2
#define SKIES_PIN_NEAREST 3
#define SKIES_PIN_STAY 4
#define SKIES_PIN_BY 5

int skies_widescreen_pin(int side);
/* Whether a pin is set. */
int skies_widescreen_pinned(void);
int skies_widescreen_pin_span(float left, float right);
int skies_widescreen_pin_by(float shift);
int skies_widescreen_pin_ride(float x);
void skies_widescreen_pin_whole(int on);
float skies_widescreen_pin_shift(float low, float high);
void skies_widescreen_pin_scale(float scale, float anchor_x, float anchor_y);
void skies_widescreen_pin_remember(const void *owner);
/* The width factor k: the frame's aspect over 4:3, 1 with the feature off. */
float skies_widescreen_factor(void);
int skies_widescreen_pin_recall(const void *owner);

#endif
