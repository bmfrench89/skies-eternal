/*
 * Widescreen (--widescreen, docs/widescreen.md). Off by default; with it off nothing
 * here runs but the frame's sizing (skies_widescreen_frame: 4:3, with black bars in a
 * wider or taller window) and every frame is the retail one.
 *
 * The game draws for a 640x480 screen shown at 4:3. With the option on, the window
 * opens at 16:9 and aurora sizes its frame buffer to the window (AURORA_VIEWPORT_STRETCH),
 * so the game's 640x480 viewport covers the whole wide frame. Three things then keep
 * the picture at its true shape, each scaled by the width factor k: the frame's aspect
 * over 4:3 (4/3 for 16:9), read from aurora's render size every frame, so a resized or
 * full-screen window keeps its shape too.
 *
 * - The 3D view is widened (more of the scene at the sides, the same vertical view).
 *   The game keeps the screen's edges in its frustum record (view_frustum's bounds,
 *   set to 0 and 639 by render_setup_for_screen_size); every projection it builds and its view culling
 *   (cull_test_bounding_sphere's sphere test, chunk_cpu.c) take the frustum's sides from them. So at
 *   the frame boundary the feature moves the left and right bounds out by k about the
 *   screen's centre and rebuilds the projection through the game's own setter
 *   (view_set_projection_centre). Screen positions the game works out for 3D points (name plates,
 *   cursors, damage numbers) stay in the 640x480 space and land where the 2D below
 *   draws them.
 *
 * - 2D keeps its shape, centred. The 2D projection (projection_2d, the only orthographic
 *   one the game loads, view_load_screen_projection) has its x row divided by k as it is loaded
 *   (GXSetProjection's adapter, cel_shade.cpp), so the 640x480 layout sits in the
 *   middle of the wide frame at 4:3.
 *
 * - What fills the screen fills the wide screen. A 2D primitive (each quad of a
 *   batch; a strip or fan whole, however long) that spans the whole 640 width is a
 *   fill, a fade, a backdrop, a screen-wide sheet (the Dark Rift's fog), or a copy of
 *   the frame drawn back (the copies take the whole wide frame, since aurora maps the
 *   640-wide copy rectangle over it): its x is stretched by k about the centre before
 *   it is drawn (gx_draw.c holds each primitive's vertices until it closes and calls
 *   skies_widescreen_stretch). The trace in docs/widescreen.md found no 2D scissors,
 *   so nothing else bounds them.
 *
 * - Nothing else drawn in 2D reaches the sides. The console's screen cut 2D at its
 *   edges, and the game parks panels there (menus slide in from x -240 or 650, the save
 *   screen keeps its file cards to the left); in the wide frame the sides would show
 *   them. Every other 2D primitive is drawn under the game's scissor cut to the
 *   centred 4:3 area (skies_widescreen_clip), as the console cut it. Display lists are
 *   not: a list may load its own projection (disc models do), so it is not known to be
 *   2D.
 *
 * - A backdrop built of tiles is stretched as one picture. The menus' parchment (the
 *   shop's backdrop task shop_backdrop_task, the battle results' battle_results_draw_parchment) is a grid of
 *   64-pixel tiles, none of which spans the screen, under border rows, corners, side
 *   borders and a compass. The drawers tell the feature as they draw them
 *   (skies_widescreen_backdrop): the paper layer (the tiles, and the results' compass,
 *   which takes the place of 16 of them) and the strips stretch, so the rows stay
 *   joined; the tall side borders are pinned to the wide frame's sides; the art drawn
 *   over them stays centred.
 *
 * Positions are read in the 640x480 space through the matrices the game loaded, so
 * the feature tracks the position matrices (GXLoadPosMtxImm and GXSetCurrentMtx's
 * adapters) and the 2D projection as given.
 *
 * - The in-game HUD, and the panels menus draw at a screen edge (the save and load
 *   screens, the shop, the battle results, the title's copyright line), are pinned to
 *   the wide frame's edges. Their drawers set a pin around their drawing
 *   (skies_widescreen_pin, src/game/include/widescreen_pin.h): a side, a span (a gauge
 *   across the top, a message box along the bottom), the nearest side, or a move given
 *   by the drawer (text and a cursor riding a span's box). Text keeps its drawer's pin
 *   until the text task draws it, and a status window's effects take the window's.
 *   Pinned art reaches no further out than a centred area of the --hud-aspect aspect
 *   (21:9 by default) and is cut to it. The field menu, the message window, the
 *   discovery card and dialogue portraits stay centred (docs/widescreen.md).
 */

#include "../savestate/save_state.h"
#include "platform.h"

#include "../../game/include/render_state.h"

#include <dolphin/gx.h>
#include <dolphin/gx/GXAurora.h>
#include <dolphin/gx/GXGet.h>

#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MODULE "skies::widescreen"

/* GXSetProjection's types and GXLoadPosMtxImm's ids (aurora's GXEnum.h; the SDK's). */
enum { PERSPECTIVE = 0, ORTHOGRAPHIC = 1, MATRICES = 10 };

/* The screen the game draws for (projection_state.width, height). */
#define SCREEN_WIDTH 640.0f
#define SCREEN_HEIGHT 480.0f
/* A primitive spans the screen when it reaches this close to both edges. */
#define FILL_MARGIN 4.0f
/* A backdrop's piece touches the side when it reaches this close to it. */
#define EDGE 16.0f
/* The tallest backdrop piece that is a strip (a border piece, a corner, a ruled line). */
#define STRIP 32.0f
/* The widest frame the feature widens for (32:9 is 2.67). */
#define WIDEST 3.0f

extern void view_set_projection_centre(ProjectionState *camera);
extern void skies_gx_end(void);

static int enabled;
static int policy_set;
static float factor = 1.0f;

/* Where a zoomed cutscene shot keeps its picture: about its centre, or with the bottom
 * (top) edge where the 4:3 picture has it (--cutscene-bars, below). */
enum { SHOT_CENTRE, SHOT_BOTTOM, SHOT_TOP };

/* The 3D screen as the game last set it (view_set_projection_centre, view_set_field_of_view),
 * before a listed cutscene shot's zoom, and what the zoom made of it (--cutscene-bars). */
static struct {
    int known;
    float distance, center_x, center_y;
    float zoom;    /* the zoom the screen has now (1: none) */
    float shift;   /* what it added to the centre's y */
    int anchor;    /* and kept this edge (SHOT_CENTRE: none) */
    float slide;   /* where the view is centred, in 4:3 half-widths right of the game's */
    float shift_x; /* what that added to the centre's x */
    float wanted_zoom; /* this frame's (shot_framing) */
    int wanted_anchor;
    float wanted_slide;
} screen = {0, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0, 0.0f, 0.0f, 1.0f, 0, 0.0f};
static void shot_framing(void);
static void widen_view(float k);

/* The 2D projection as the game gave it: whether one is loaded, and its x row. */
static int orthographic;
static float ortho_x[4];
/* Its y row (skies_widescreen_pin_scale turns a screen point into the 2D eye space). */
static float ortho_y[4];
static float adjusted[16];

/* The position matrices as the game loaded them (3x4, row-major), and the current one. */
static float positions[MATRICES][12];
static unsigned current;

/* The scissor the feature last left set: -1 not known (a new frame, or the game set
 * its own), 0 the game's, 1 the game's cut to the 4:3 centre, 2 cut to the HUD area. */
static int clipped = -1;

/* While a backdrop is drawn: 1 its tiles, 2 its overlays (skies_widescreen_backdrop). */
static int backdrop;

/* The sides a backdrop pinned a border to this frame: 1 left, 2 right. */
static int pinned;

/* While a menu box that slides off a side is drawn (skies_widescreen_offside). */
static int offside;

/* While a drawer of full-screen effect quads draws (skies_widescreen_picture). */
static int picture;

/* Whether the last primitive skies_widescreen_stretch rewrote was stretched (rather than
 * pinned or moved with a border), for --trace-2d-stretched. */
static int last_stretched;

/* The edge the HUD art being drawn is pinned to (skies_widescreen_pin): 0 none, -1
 * left, 1 right, 2 a span between span_left and span_right (skies_widescreen_pin_span),
 * 3 each primitive to the side its centre is on, if it reaches within NEAR_SIDE of that
 * side. */
static int pin_side;
static int pin_whole; /* what spans the screen is pinned too (skies_widescreen_pin_whole) */
static float span_left, span_right;
/* Pinned art drawn smaller (skies_widescreen_pin_scale): its size, 1 as drawn, and the
 * 2D point it shrinks towards. */
static float pin_scale = 1.0f, pin_scale_x, pin_scale_y;
#define NEAR_SIDE 160.0f

/* How far pinned HUD and menus reach (--hud-aspect): the width factor of the widest
 * area they pin to, centred in the frame (21:9 by default, 1.75). In a wider frame they
 * stop at that area's sides; the 3D view, fills and backdrops still reach the frame's. */
#define HUD_ASPECT_DEFAULT 1.75f
static float hud_limit = HUD_ASPECT_DEFAULT;
/* This frame's: the smaller of the width factor and hud_limit. */
static float hud = 1.0f;

/* Whether pinned art is cut to the HUD area (a frame wider than it). */
static int hud_limited(void) {
    return (factor - hud) * SCREEN_WIDTH >= 1.0f;
}

/*
 * skies_widescreen_configure (port).
 * In: none (the option takes no value). Out: 1.
 * Side effects: turns the feature on; main opens the window at 16:9.
 */
int skies_widescreen_configure(void) {
    if (enabled) {
        return 1;
    }
    enabled = 1;
    policy_set = 0;
    for (int i = 0; i < MATRICES; i++) {
        memset(positions[i], 0, sizeof(positions[i]));
        positions[i][0] = positions[i][5] = positions[i][10] = 1.0f;
    }
    skies_log(SKIES_LOG_INFO, MODULE, "on: the 3D view widens to the window, the HUD and menus' side panels are pinned to its edges");
    return 1;
}

/*
 * skies_widescreen_off (port; the launcher's options in the game).
 * Game: none; between two frames.
 * In: none.
 * Out: none.
 * Side effects: the 3D view gets the game's own sides and framing back, and the next frame is
 *   sized to 4:3 (skies_widescreen_frame).
 */
void skies_widescreen_off(void) {
    if (!enabled) {
        return;
    }
    enabled = 0;
    policy_set = 0;
    pin_side = SKIES_PIN_NONE;
    clipped = -1;
    pinned = 0;
    factor = 1.0f;
    screen.wanted_zoom = 1.0f;
    screen.wanted_anchor = SHOT_CENTRE;
    screen.wanted_slide = 0.0f;
    widen_view(1.0f);
    skies_log(SKIES_LOG_INFO, MODULE, "off");
}

int skies_widescreen_enabled(void) { return enabled; }

/*
 * skies_widescreen_factor (port).
 * Game: none (the port's widescreen view; the boot intro's flat logo quad reads it to
 *   meet the cards it takes over from).
 * In: none. Out: the width factor k, the frame's aspect over 4:3 (1 with the feature
 *   off): the 3D view is k times as wide as the game's, and 2D keeps its 4:3 shape in the
 *   middle of the frame.
 * Side effects: none.
 * Confirmed: boot intro captures at --widescreen 960x540, frames 1100-1110 (the flat logo
 *   as wide as the cards; docs/title-logo.md, 2026-12-07).
 */
float skies_widescreen_factor(void) { return enabled ? factor : 1.0f; }

/*
 * skies_widescreen_hud_aspect (port; main.c, --hud-aspect).
 * In: text: an aspect as w:h ("21:9") or a number ("2.33"), at least 4:3, or "full" (no
 *   limit: the frame's edges, however wide).
 * Out: 1, or 0 when the text is not one.
 * Side effects: pinned HUD and menus (skies_widescreen_pin) reach no further out than
 *   the sides of a centred area of that aspect; 4:3 keeps them centred.
 */
int skies_widescreen_hud_aspect(const char *text) {
    float w = 0.0f;
    float h = 1.0f;
    char extra;
    int read = 0;

    if (text != NULL && strcmp(text, "full") == 0) {
        hud_limit = INFINITY;
        skies_log(SKIES_LOG_INFO, MODULE, "pinned HUD and menus reach the frame's edges, however wide");
        return 1;
    }
    if (text != NULL && strchr(text, ':') != NULL) {
        read = sscanf(text, "%f:%f%c", &w, &h, &extra) == 2;
    } else if (text != NULL) {
        read = sscanf(text, "%f%c", &w, &extra) == 1;
    }
    if (!read || !(h > 0.0f) || !(w / h >= 4.0f / 3.0f - 1e-4f) || w / h > 100.0f) {
        skies_log(SKIES_LOG_ERROR, MODULE, "--hud-aspect: expected full or an aspect of at least 4:3, as w:h or a number: \"%s\"",
                  text != NULL ? text : "");
        return 0;
    }
    hud_limit = fmaxf((w / h) * (SCREEN_HEIGHT / SCREEN_WIDTH), 1.0f);
    skies_log(SKIES_LOG_INFO, MODULE, "pinned HUD and menus reach a centred %.3f:1 area at most", (double)(w / h));
    return 1;
}

/*
 * Moves the frustum's left and right bounds out by k about the screen's centre and,
 * when they change, rebuilds the 3D projection with the game's setter. Nothing until
 * render_setup_for_screen_size has set the screen up (width and the projection distance known).
 */
static void widen_view(float k) {
    const float width = projection_state.width;
    const float centre = width / 2.0f;
    const float left = centre - centre * k;
    const float right = centre + (width - 1.0f - centre) * k;
    ProjectionState game = projection_state;

    if (width <= 0.0f || projection_state.distance == 0.0f) {
        return;
    }
    if (view_frustum.bound_left == left && view_frustum.bound_right == right && screen.zoom == screen.wanted_zoom &&
        screen.anchor == screen.wanted_anchor && screen.slide == screen.wanted_slide) {
        return;
    }
    view_frustum.bound_left = left;
    view_frustum.bound_right = right;
    /* The setter takes the projection's distance and centre from its argument and
     * the sides from the bounds; given the game's own distance and centre it changes
     * only the sides, and a listed shot's zoom (skies_widescreen_framed). */
    if (screen.known) {
        game.distance = screen.distance;
        game.center_x = screen.center_x;
        game.center_y = screen.center_y;
    }
    view_set_projection_centre(&game);
}

/*
 * skies_widescreen_framed (port; called by view_set_projection_centre, src/engine/render/view.c,
 *   before it takes the camera's distance and centre).
 * In: camera: the distance and centre the game sets; framed: room for a changed copy.
 * Out: camera, or framed holding it with the distance times this frame's cutscene zoom,
 *   the centre's x moved to slide the view toward the side the set reaches further, and
 *   the centre's y moved to keep the shot's anchored edge where the game has it.
 * Side effects: remembers the game's distance and centre (widen_view and
 *   skies_widescreen_field_of_view set the screen again from them) and the zoom made.
 * Confirmed: Mac, the opening at 1280x720, 2026-12-21: the three listed me201a shots zoom
 *   from their cut's first frame, the bridge keeps its bottom edge; without --widescreen
 *   the opening replay matches main (docs/widescreen.md).
 */
const ProjectionState *skies_widescreen_framed(const ProjectionState *camera, ProjectionState *framed) {
    const float zoom = screen.wanted_zoom;
    const float slide = screen.wanted_slide;
    float shift = 0.0f;

    screen.known = 1;
    screen.distance = camera->distance;
    screen.center_x = camera->center_x;
    screen.center_y = camera->center_y;
    screen.zoom = 1.0f;
    screen.shift = 0.0f;
    screen.anchor = SHOT_CENTRE;
    screen.slide = 0.0f;
    screen.shift_x = 0.0f;
    if (!enabled || (zoom == 1.0f && slide == 0.0f)) {
        return camera;
    }
    /* A point at the anchored edge is (edge - centre) * zoom from the centre once zoomed;
     * the centre moves by what puts it back on the edge. */
    if (screen.wanted_anchor == SHOT_BOTTOM) {
        shift = (view_frustum.bound_bottom - camera->center_y) * (1.0f - zoom);
    } else if (screen.wanted_anchor == SHOT_TOP) {
        shift = (camera->center_y - view_frustum.bound_top) * (zoom - 1.0f);
    }
    /* view_set_projection_centre reads only these three. */
    framed->distance = camera->distance * zoom;
    /* A point `slide` 4:3 half-widths right of the view's axis lands that many zoomed
     * half-widths right of the centre; moving the centre left by as much puts it in the
     * middle of the frame (a lens shift: for these small slides, the picture a slight
     * turn of the camera would give). */
    screen.shift_x = -slide * (projection_state.width / 2.0f) * zoom;
    framed->center_x = camera->center_x + screen.shift_x;
    framed->center_y = camera->center_y + shift;
    screen.zoom = zoom;
    screen.shift = shift;
    screen.anchor = screen.wanted_anchor;
    screen.slide = slide;
    return framed;
}

/*
 * skies_widescreen_field_of_view (port; called by view_set_field_of_view, src/engine/render/view.c,
 *   once it has set the distance from the lens angle).
 * In: none. Reads projection_state.
 * Out: none.
 * Side effects: remembers the game's distance and centre (the centre less what a framed
 *   shot added); while a listed cutscene shot is zoomed or slid, sets the screen again
 *   through view_set_projection_centre, so it is framed too.
 */
void skies_widescreen_field_of_view(void) {
    ProjectionState game = projection_state;

    if (!enabled) {
        return;
    }
    game.center_x = projection_state.center_x - screen.shift_x;
    game.center_y = projection_state.center_y - screen.shift;
    screen.known = 1;
    screen.distance = game.distance;
    screen.center_x = game.center_x;
    screen.center_y = game.center_y;
    screen.zoom = 1.0f;
    if (screen.wanted_zoom != 1.0f || screen.wanted_slide != 0.0f || screen.shift != 0.0f || screen.shift_x != 0.0f) {
        view_set_projection_centre(&game);
    }
}

/*
 * skies_widescreen_frame (port; called by VIWaitForRetrace, src/host/vi.c).
 * In: none. Reads aurora's render size.
 * Out: none.
 * Side effects: on the first call, has aurora size the frame to the window with the
 *   feature on, or to the largest 4:3 area inside it with the feature off (black bars
 *   at the sides of a wider window, above and below a taller one); with the feature on,
 *   sets the width factor from the frame's aspect (at least 1: a frame narrower than
 *   4:3 is drawn as 4:3 stretched) and widens the 3D view to it (above).
 * Confirmed: the 4:3 bars on the Mac (2026-12-20): a 1280x720 window and full screen
 *   without widescreen show the picture at 4:3 with black bars, --capture is 4:3, and
 *   --widescreen still fills the window (width factor 1.333).
 */
void skies_widescreen_frame(void) {
    u32 width = 0;
    u32 height = 0;
    float k;

    if (!policy_set) {
        /* Aurora's GX state starts at AURORA_VIEWPORT_FIT, but its window sizes the
         * frame buffer to the window until a policy is set, so a 4:3 game in a wide
         * window (full screen on a 16:9 display) was stretched sideways (player
         * feedback, 2026-12-18). Setting FIT makes the frame 4:3 and aurora's present
         * centres it with black bars. */
        AuroraSetViewportPolicy(enabled ? AURORA_VIEWPORT_STRETCH : AURORA_VIEWPORT_FIT);
        policy_set = 1;
    }
    if (!enabled) {
        return;
    }
    pin_side = SKIES_PIN_NONE; /* a drawer that returned without restoring its pin */
    AuroraGetRenderSize(&width, &height);
    if (width == 0 || height == 0) {
        return;
    }
    k = ((float)width / (float)height) * (SCREEN_HEIGHT / SCREEN_WIDTH);
    if (k < 1.0f) {
        k = 1.0f;
    } else if (k > WIDEST) {
        k = WIDEST;
    }
    /* A frame within a pixel of 4:3 is 4:3. */
    if (fabsf(k - 1.0f) * SCREEN_WIDTH < 1.0f) {
        k = 1.0f;
    }
    clipped = -1; /* aurora starts each frame from the game's scissor */
    pinned = 0;
    if (k != factor) {
        skies_log(SKIES_LOG_INFO, MODULE, "frame %ux%u: width factor %.3f", width, height, (double)k);
        factor = k;
    }
    hud = fminf(factor, hud_limit);
    shot_framing();
    widen_view(factor);
}

/*
 * skies_widescreen_projection (port; called by GXSetProjection's adapter).
 * In: the projection as the game loads it (4x4, row-major) and its type.
 * Out: the projection to load: the game's, or for the 2D one with the feature on, a
 *   copy with its x row divided by the width factor (valid until the next call).
 * Side effects: remembers whether the 2D projection is loaded and its x row.
 */
const void *skies_widescreen_projection(const void *mtx, int type) {
    const float *m = mtx;

    if (!enabled) {
        return mtx;
    }
    orthographic = type == ORTHOGRAPHIC;
    if (!orthographic) {
        return mtx;
    }
    memcpy(ortho_x, m, sizeof(ortho_x));
    memcpy(ortho_y, m + 4, sizeof(ortho_y));
    if (factor == 1.0f) {
        return mtx;
    }
    memcpy(adjusted, m, sizeof(adjusted));
    for (int i = 0; i < 4; i++) {
        adjusted[i] = m[i] / factor;
    }
    return adjusted;
}

/* GXLoadPosMtxImm's and GXSetCurrentMtx's adapters (src/sdk/gx_draw.c). */
void skies_widescreen_position(const void *mtx, unsigned id) {
    if (enabled && id / 3 < MATRICES) {
        memcpy(positions[id / 3], mtx, sizeof(positions[0]));
    }
}

void skies_widescreen_current(unsigned id) {
    current = id;
}

/* The state a display list's recording started from (skies_widescreen_record). */
static struct {
    int orthographic;
    float ortho_x[4];
    float ortho_y[4];
    float positions[MATRICES][12];
    unsigned current;
} live;

/*
 * skies_widescreen_record (port; called by GXBeginDisplayList's and GXEndDisplayList's
 * adapters, src/sdk/gx_draw.c).
 * In: 1 as a recording starts, 0 as it ends.
 * Out: none.
 * Side effects: a list's projection and matrix loads are tracked as it records them, so
 *   a 2D primitive recorded after them is stretched through the matrices it will be
 *   drawn with (the battle's red backdrop, s35 frame ~53000, loads its own 2D matrix
 *   into slot 3 inside its list). The loads only take effect when the list is called,
 *   so at its end the projection and matrices go back to what they were at its start.
 */
void skies_widescreen_record(int begin) {
    if (!enabled) {
        return;
    }
    if (begin) {
        live.orthographic = orthographic;
        memcpy(live.ortho_x, ortho_x, sizeof(ortho_x));
        memcpy(live.ortho_y, ortho_y, sizeof(ortho_y));
        memcpy(live.positions, positions, sizeof(positions));
        live.current = current;
    } else {
        orthographic = live.orthographic;
        memcpy(ortho_x, live.ortho_x, sizeof(ortho_x));
        memcpy(ortho_y, live.ortho_y, sizeof(ortho_y));
        memcpy(positions, live.positions, sizeof(positions));
        current = live.current;
    }
}

/* Whether 2D primitives are to be looked at: the feature on, a wide frame, the 2D
 * projection loaded. */
int skies_widescreen_2d(void) {
    return enabled && factor != 1.0f && orthographic;
}

/* A texture's pack name for the 2D caller trace, cached by its data and size (hashing
 * a 512x512 texture for every quad would slow the run down a lot). */
static const char *trace_texture_name(const GXTexObj *texture) {
    static struct {
        const void *data;
        unsigned short width, height;
        unsigned format;
        char name[64];
    } cache[256];
    static unsigned next;
    unsigned long long hash;
    unsigned width, height, format;

    if (texture == NULL) {
        return "-";
    }
    const void *data = GXGetTexObjData(texture);
    const unsigned w = GXGetTexObjWidth(texture), h = GXGetTexObjHeight(texture);
    const unsigned f = (unsigned)GXGetTexObjFmt(texture);
    for (unsigned i = 0; i < 256; i++) {
        if (cache[i].data == data && cache[i].width == w && cache[i].height == h && cache[i].format == f) {
            return cache[i].name;
        }
    }
    const unsigned i = next++ % 256;
    cache[i].data = data;
    cache[i].width = (unsigned short)w;
    cache[i].height = (unsigned short)h;
    cache[i].format = f;
    if (skies_texture_key(texture, &hash, &width, &height, &format)) {
        snprintf(cache[i].name, sizeof(cache[i].name), "tex1_%ux%u_%016llx_%u", width, height, hash, format);
    } else {
        snprintf(cache[i].name, sizeof(cache[i].name), "%ux%u_fmt%u", w, h, f); /* paletted */
    }
    return cache[i].name;
}

/*
 * skies_widescreen_trace (port; called by gx_draw.c for each 2D primitive the stretch
 * looks at, while --trace-2d-callers is on).
 * In: as skies_widescreen_stretch, and the texture loaded into GX_TEXMAP0 (NULL for
 *   none; an untextured draw shows the last one loaded).
 * Out: none.
 * Side effects: hands the primitive's screen rectangle (640x480; rotated quads too) and
 *   texture name to the trace (src/devtools/trace_callers.c), when it reaches within
 *   96 pixels of a side, or always with SKIES_TRACE_2D_ALL=1.
 */
void skies_widescreen_trace(int count, const float *x, const float *y, const float *z, const unsigned char *ids,
                            const void *texture) {
    float low = 1e9f, high = -1e9f, top = 1e9f, bottom = -1e9f;

    if (count <= 0 || fabsf(ortho_x[0]) < 1e-9f) {
        return;
    }
    for (int v = 0; v < count; v++) {
        const float *m = positions[(ids != NULL ? ids[v] : current) / 3 % MATRICES];
        const float eye_x = m[0] * x[v] + m[1] * y[v] + m[2] * z[v] + m[3];
        const float eye_y = m[4] * x[v] + m[5] * y[v] + m[6] * z[v] + m[7];
        const float eye_z = m[8] * x[v] + m[9] * y[v] + m[10] * z[v] + m[11];
        const float sx = (ortho_x[0] * eye_x + ortho_x[1] * eye_y + ortho_x[2] * eye_z + ortho_x[3] + 1.0f) *
                         (SCREEN_WIDTH / 2.0f);

        low = fminf(low, sx);
        high = fmaxf(high, sx);
        top = fminf(top, eye_y);
        bottom = fmaxf(bottom, eye_y);
    }
    /* Edge pieces only, so the table stays small; every one for --trace-2d-stretched,
     * or with SKIES_TRACE_2D_ALL=1 (a menu's pieces away from the sides too). */
    static int all = -1;
    if (all < 0) {
        const char *env = getenv("SKIES_TRACE_2D_ALL");
        all = env != NULL && env[0] == '1';
    }
    if (all || skies_trace_2d_stretched_on() || low < 96.0f || high > SCREEN_WIDTH - 96.0f) {
        skies_trace_2d_callers_note(low, top, high, bottom, trace_texture_name(texture));
    }
}

/*
 * Moves a pinned primitive (skies_widescreen_pin) to its edge of the wide frame: each
 * vertex's screen x by (k - 1) * 320 to the left or right (for SKIES_PIN_NEAREST, the
 * side its centre, low..high, is on, if it reaches within NEAR_SIDE of it), or, for a
 * span, by an amount that runs from the left's to the right's across
 * span_left..span_right. The move is
 * made in eye space and taken back through the position matrix, so a turned piece
 * moves straight sideways too. Returns 2: x, y and z were rewritten.
 */
/* The side the current pin sends a piece spanning low..high to (SKIES_PIN_NEAREST
 * resolved; SKIES_PIN_NONE for a piece it leaves centred). */
static int pin_side_of(float low, float high) {
    if (pin_side == SKIES_PIN_NEAREST) {
        /* Art reaching into the screen's outer quarter on the side its centre is on;
         * the rest (a centred banner and its text) stays centred. */
        if ((low + high) / 2.0f < SCREEN_WIDTH / 2.0f && low < NEAR_SIDE) {
            return SKIES_PIN_LEFT;
        }
        if ((low + high) / 2.0f >= SCREEN_WIDTH / 2.0f && high > SCREEN_WIDTH - NEAR_SIDE) {
            return SKIES_PIN_RIGHT;
        }
        return SKIES_PIN_NONE;
    }
    return pin_side;
}

/* Pinned art drawn at pin_scale of its size (skies_widescreen_pin_scale): each vertex's 2D
 * eye-space x and y moved towards the screen point pin_scale_x, pin_scale_y (640x480,
 * y down; the 2D eye space is centred, y up, so the point goes through the projection),
 * the move taken back through the position matrix's inverse, as pin does. */
static void shrink(int count, float *x, float *y, float *z, const unsigned char *ids) {
    if (fabsf(ortho_x[0]) < 1e-9f || fabsf(ortho_y[1]) < 1e-9f) {
        return;
    }
    const float anchor_x = (pin_scale_x / (SCREEN_WIDTH / 2.0f) - 1.0f - ortho_x[3]) / ortho_x[0];
    const float anchor_y = (1.0f - pin_scale_y / 240.0f - ortho_y[3]) / ortho_y[1];

    for (int v = 0; v < count; v++) {
        const float *m = positions[(ids != NULL ? ids[v] : current) / 3 % MATRICES];
        const float eye_x = m[0] * x[v] + m[1] * y[v] + m[2] * z[v] + m[3];
        const float eye_y = m[4] * x[v] + m[5] * y[v] + m[6] * z[v] + m[7];
        const float dx = (pin_scale - 1.0f) * (eye_x - anchor_x);
        const float dy = (pin_scale - 1.0f) * (eye_y - anchor_y);
        /* The inverse's first two columns: cofactors over the determinant. */
        const float c00 = m[5] * m[10] - m[6] * m[9], c01 = m[2] * m[9] - m[1] * m[10];
        const float c10 = m[6] * m[8] - m[4] * m[10], c11 = m[0] * m[10] - m[2] * m[8];
        const float c20 = m[4] * m[9] - m[5] * m[8], c21 = m[1] * m[8] - m[0] * m[9];
        const float det = m[0] * c00 + m[1] * c10 + m[2] * c20;

        if (fabsf(det) < 1e-12f) {
            continue;
        }
        x[v] += (c00 * dx + c01 * dy) / det;
        y[v] += (c10 * dx + c11 * dy) / det;
        z[v] += (c20 * dx + c21 * dy) / det;
    }
}

static int pin(int count, float *x, float *y, float *z, const unsigned char *ids, float low, float high) {
    const float out = (SCREEN_WIDTH / 2.0f) * (hud - 1.0f);
    const int side = pin_side_of(low, high);

    if (side == SKIES_PIN_NONE) {
        return 0;
    }
    if (side == SKIES_PIN_STAY) {
        return 1; /* where it is, under the game's scissor */
    }
    if (pin_scale != 1.0f) {
        shrink(count, x, y, z, ids);
    }
    for (int v = 0; v < count; v++) {
        const float *m = positions[(ids != NULL ? ids[v] : current) / 3 % MATRICES];
        float moved = side == SKIES_PIN_BY ? span_left : side * out;

        if (side == SKIES_PIN_SPAN) {
            const float sx = (ortho_x[0] * (m[0] * x[v] + m[1] * y[v] + m[2] * z[v] + m[3]) +
                              ortho_x[1] * (m[4] * x[v] + m[5] * y[v] + m[6] * z[v] + m[7]) +
                              ortho_x[2] * (m[8] * x[v] + m[9] * y[v] + m[10] * z[v] + m[11]) + ortho_x[3] + 1.0f) *
                             (SCREEN_WIDTH / 2.0f);
            const float t = span_right > span_left ? (sx - span_left) / (span_right - span_left) : 0.5f;
            moved = (fminf(fmaxf(t, 0.0f), 1.0f) * 2.0f - 1.0f) * out;
        }
        /* The eye-space x move that gives it, then the local move: the first column of
         * the matrix's inverse (its cofactors over the determinant). */
        const float eye = moved / ((SCREEN_WIDTH / 2.0f) * ortho_x[0]);
        const float c0 = m[5] * m[10] - m[6] * m[9];
        const float c1 = m[6] * m[8] - m[4] * m[10];
        const float c2 = m[4] * m[9] - m[5] * m[8];
        const float det = m[0] * c0 + m[1] * c1 + m[2] * c2;

        if (fabsf(det) < 1e-12f) {
            continue;
        }
        x[v] += eye * c0 / det;
        y[v] += eye * c1 / det;
        z[v] += eye * c2 / det;
    }
    return 2;
}

/*
 * skies_widescreen_stretch (port; called by gx_draw.c for each primitive drawn under
 * the 2D projection: each quad, triangle or line of one, or a strip or fan whole, up to
 * SKIES_WIDESCREEN_VERTICES; a mesh that spans the screen is a screen-wide sheet, such
 * as the Dark Rift's fog, a 482-vertex strip).
 * In: count vertices' positions (x, y, z; z 0 for a 2D position) and their position
 *   matrix ids (NULL: the current matrix).
 * Out: 1 with x rewritten, when the vertices span the 640 width (a fill) or a backdrop's
 *   paper or strip is drawn (skies_widescreen_backdrop; a side border is moved instead): each one's
 *   screen x is moved out by k about the centre. Also 1, moved by (k - 1) * 320, for a
 *   sliding box's art (skies_widescreen_offside) hanging off a side whose border a
 *   backdrop pinned this frame and reaching less than 16 pixels in. 2, x, y and z
 *   rewritten, for a piece drawn under a pin (skies_widescreen_pin) that is neither a
 *   fill nor a backdrop's: moved to its edge of the wide frame, size kept, turned or
 *   not. 0, untouched, otherwise, or when the matrix turns x into y (a rotated quad is
 *   not a fill).
 * Side effects: remembers the sides a backdrop pinned a border to, until the frame ends
 *   (skies_widescreen_frame).
 */
int skies_widescreen_stretch(int count, float *x, float *y, float *z, const unsigned char *ids) {
    static float screen[SKIES_WIDESCREEN_VERTICES];
    float low = SCREEN_WIDTH;
    float high = 0.0f;
    float top = 1e9f;
    float bottom = -1e9f;
    int turned = 0;

    if (count <= 0 || count > SKIES_WIDESCREEN_VERTICES || fabsf(ortho_x[0]) < 1e-9f) {
        return 0;
    }
    for (int v = 0; v < count; v++) {
        const float *m = positions[(ids != NULL ? ids[v] : current) / 3 % MATRICES];
        const float eye_x = m[0] * x[v] + m[1] * y[v] + m[2] * z[v] + m[3];
        const float eye_y = m[4] * x[v] + m[5] * y[v] + m[6] * z[v] + m[7];
        const float eye_z = m[8] * x[v] + m[9] * y[v] + m[10] * z[v] + m[11];
        const float ndc = ortho_x[0] * eye_x + ortho_x[1] * eye_y + ortho_x[2] * eye_z + ortho_x[3];

        if (fabsf(m[0]) < 1e-6f || fabsf(m[4]) > 1e-4f * fabsf(m[0]) || fabsf(m[8]) > 1e-4f * fabsf(m[0])) {
            if (pin_side == 0 || backdrop != 0) {
                return 0;
            }
            turned = 1; /* a pinned piece may be turned (the command wheel's ring) */
        }
        screen[v] = (ndc + 1.0f) * (SCREEN_WIDTH / 2.0f);
        low = fminf(low, screen[v]);
        high = fmaxf(high, screen[v]);
        /* The 2D projection keeps the eye space's y scale (480 lines for 480). */
        top = fminf(top, eye_y);
        bottom = fmaxf(bottom, eye_y);
    }
    /* Under a pin whose window is nearly as wide as the screen, its shadow spans it and is no fill. */
    const int spans = low <= FILL_MARGIN && high >= SCREEN_WIDTH - FILL_MARGIN && !(pin_whole && pin_side != 0);
    /* In a backdrop (skies_widescreen_backdrop): its paper layer (mode 1: the tiles, and
     * the results' 256-pixel compass, which fills a 4x4 hole in them and would leave
     * gaps if it kept its width) and its strips (at most STRIP high: border rows,
     * corners, ruled lines) stretch, so each row stays joined; a taller piece at a side
     * (a side border) is pinned to that side of the wide frame, size kept; other art
     * stays with the centred layout. */
    const int tile = backdrop == 1;
    const int strip = backdrop != 0 && bottom - top <= STRIP;
    const int stretch = !turned && (spans || tile || strip);
    float shift = 0.0f;

    last_stretched = stretch;
    /* A sliding box parked off a side whose border the backdrop pinned
     * (skies_widescreen_offside) goes with the border to the frame's side, below, even
     * under a pin: pinned to a narrower HUD area (--hud-aspect) its 4:3 sliver would lie
     * on the paper between. */
    const int parked = offside && (((pinned & 1) && low < 0.0f && high <= EDGE) ||
                                   ((pinned & 2) && high > SCREEN_WIDTH && low >= SCREEN_WIDTH - EDGE));
    if (!stretch && pin_side != 0 && backdrop == 0 && !parked) {
        return pin(count, x, y, z, ids, low, high);
    }
    if (!stretch) {
        if (backdrop == 0) {
            /* A sliding box's art parked off a side the frame's backdrop pinned its
             * border to, reaching less than EDGE in (the save screen's titled box and
             * its shadow), lies on that border's dark torn edge at 4:3: it moves out
             * with the border, so it does not show on the paper the border uncovered. */
            if (!offside) {
                return 0;
            }
            if ((pinned & 1) && low < 0.0f && high <= EDGE) {
                shift = -(SCREEN_WIDTH / 2.0f) * (factor - 1.0f);
            } else if ((pinned & 2) && high > SCREEN_WIDTH && low >= SCREEN_WIDTH - EDGE) {
                shift = (SCREEN_WIDTH / 2.0f) * (factor - 1.0f);
            } else {
                return 0;
            }
        } else if (low <= EDGE) {
            shift = -(SCREEN_WIDTH / 2.0f) * (factor - 1.0f);
            pinned |= 1;
        } else if (high >= SCREEN_WIDTH - EDGE) {
            shift = (SCREEN_WIDTH / 2.0f) * (factor - 1.0f);
            pinned |= 2;
        } else {
            return 0;
        }
    }
    for (int v = 0; v < count; v++) {
        const float *m = positions[(ids != NULL ? ids[v] : current) / 3 % MATRICES];
        /* Stretched: each vertex moves out by its own distance from the centre; pinned:
         * every vertex by the distance its side moved. */
        const float moved = stretch ? (screen[v] - SCREEN_WIDTH / 2.0f) * (factor - 1.0f) : shift;
        /* screen x = (ortho_x . eye + 1) * 320 and eye x = m[0] * x + ...: x moves by the
         * screen distance over both slopes. */
        x[v] += moved / ((SCREEN_WIDTH / 2.0f) * ortho_x[0] * m[0]);
    }
    return 1;
}

/* Whether the last primitive skies_widescreen_stretch rewrote was stretched (for
 * --trace-2d-stretched, gx_draw.c). */
int skies_widescreen_stretched(void) {
    return last_stretched;
}

/*
 * skies_widescreen_clip (port; called by gx_draw.c before each primitive and display
 * list it hands aurora, outside display-list recording; a list always gets 0).
 * In: mode: 1 for 2D that is not stretched or pinned (the scissor cut to the centred
 *   4:3 area), 2 for pinned 2D (skies_widescreen_pin: cut to the centred HUD area,
 *   --hud-aspect, when the frame is wider than it), 0 for everything else (the game's
 *   own scissor).
 * Out: none.
 * Side effects: with the feature on, sets aurora's scissor (GXSetScissorRender, in the
 *   frame's pixels) when it changes: the game's (GXGetScissor's) as aurora maps it, or
 *   that rectangle taken through the 2D projection and widened by the area's factor
 *   about the centre, which for the full screen is the centred 4:3 or HUD area.
 */
void skies_widescreen_clip(int mode) {
    u32 left;
    u32 top;
    u32 width;
    u32 height;
    u32 frame_width = 0;
    u32 frame_height = 0;

    if (mode == 2 && !hud_limited()) {
        mode = 0; /* the HUD area is the whole frame */
    }
    if (!enabled || mode == clipped) {
        return;
    }
    AuroraGetRenderSize(&frame_width, &frame_height);
    if (frame_width == 0 || frame_height == 0) {
        return;
    }
    GXGetScissor(&left, &top, &width, &height);
    {
        /* The 2D projection puts x at the centre plus its distance from the centre at
         * 1/k of the frame's width per 640; the game's own scissor, as aurora maps it,
         * at the frame's width per 640. Aurora skips a scissor write that repeats the
         * last one, so the game's is set back in the frame's pixels too. The HUD area
         * is the game's scissor widened by its factor about the centre. */
        const float sx = (float)frame_width / (SCREEN_WIDTH * (mode != 0 ? factor : 1.0f)) * (mode == 2 ? hud : 1.0f);
        const float sy = (float)frame_height / SCREEN_HEIGHT;
        const float origin = mode != 0 ? (float)frame_width / 2.0f - SCREEN_WIDTH / 2.0f * sx : 0.0f;
        const float x0 = fmaxf(floorf(origin + (float)left * sx), 0.0f);
        const float x1 = fminf(ceilf(origin + (float)(left + width) * sx), (float)frame_width);
        const float y0 = fmaxf(floorf((float)top * sy), 0.0f);
        const float y1 = fminf(ceilf((float)(top + height) * sy), (float)frame_height);

        GXSetScissorRender((u32)x0, (u32)y0, (u32)fmaxf(x1 - x0, 0.0f), (u32)fmaxf(y1 - y0, 0.0f));
    }
    clipped = mode;
}

/* GXSetScissor's adapter (gx_draw.c): the game set its own scissor. */
void skies_widescreen_scissor_set(void) {
    clipped = -1;
}

/*
 * skies_widescreen_backdrop (port; called by the menus' parchment drawers as they draw:
 * shop_backdrop_task, shop_panels.c; battle_results_draw_parchment, level_up_panels.c).
 * In: mode: 1 as its paper layer starts, 2 as its overlays start, 0 once it is done.
 *   Under 1 every 2D quad is stretched; under 2 one at most 32 high is; a taller
 *   one reaching within 16 pixels of a side is pinned to that side of the wide frame
 *   (moved by (k - 1) * 320, size kept); one that spans the screen is stretched as
 *   ever; the rest stay.
 * Out: none.
 * Side effects: with the feature on, closes the open primitive first, so the mode
 *   covers exactly the quads drawn under it; with it off, nothing.
 */
void skies_widescreen_backdrop(int mode) {
    if (!enabled) {
        return;
    }
    skies_gx_end();
    backdrop = mode;
}

/*
 * skies_widescreen_offside (port; called by a menu box that slides off a side of the
 * screen as it draws: save_display_draw_titled_box, save_menu_display.c).
 * In: on: 1 as the box starts drawing while it waits parked off a side, 0 as it starts
 *   drawing anywhere else (on the screen, sliding) and once it is done. The box decides:
 *   a box resting on the screen with an end hanging off a side (the No box, x -8) has
 *   pieces that pass the test below, and moved out they showed as a sliver at the wide
 *   frame's edge and left a notch in the box.
 * Out: none.
 * Side effects: with the feature on, closes the open primitive first, so the mode
 *   covers exactly the box's primitives; while on, those parked off a side whose border
 *   a backdrop pinned this frame, reaching less than 16 pixels in, move out with the
 *   border (skies_widescreen_stretch); with it off, nothing.
 * Confirmed: the s35 replay's save screen at 16:9 (frame 2100): the box parked off the
 *   left showed its shadow as two dark bars at the old 4:3 edge; with the box under
 *   this they are gone, as at 4:3, and the header's and slot's left ends are unmoved.
 *   The title Load and in-game Save screens' Yes/No (card mode and --save-files, 16:9
 *   and 21:9, 2026-11-23): with on only while parked, no sliver at the wide edge.
 */
void skies_widescreen_offside(int on) {
    if (!enabled) {
        return;
    }
    skies_gx_end();
    offside = on;
}

/*
 * skies_widescreen_pin (port; called around the HUD and menu drawers that sit at a
 * screen edge, docs/widescreen.md "Edge pinning: who draws what").
 * In: side: SKIES_PIN_LEFT (-1), SKIES_PIN_RIGHT (1), SKIES_PIN_NEAREST (3: each
 *   primitive to the side its centre is on, if it reaches into that side's outer
 *   quarter, 160 pixels; for a drawer with boxes on both sides and a centred banner),
 *   SKIES_PIN_STAY (4: drawn where it is, under the game's scissor; for a piece whose
 *   pinned end the drawer moved itself, skies_widescreen_pin_shift) or SKIES_PIN_NONE
 *   (0); also the value an earlier call returned, to put it back. (SKIES_PIN_SPAN and
 *   SKIES_PIN_BY are set through skies_widescreen_pin_span and skies_widescreen_pin_by.)
 * Out: the side that was set before, for the caller to restore.
 * Side effects: with the feature on, closes the open primitive when the side changes,
 *   so the pin covers exactly the drawer's primitives. While a side is set, every 2D
 *   primitive that is neither a fill nor a backdrop's moves (h - 1) * 320 pixels to
 *   that side, size kept, where h is the smaller of k and the --hud-aspect limit, and
 *   is drawn under the game's scissor (cut to the centred HUD area when the frame is
 *   wider than it) rather than cut to 4:3; art parked just off the screen moves with
 *   it and stays off the wide frame, so a panel that slides in moves as a whole. A box
 *   parked across the left edge under skies_widescreen_offside stays where it is. Text
 *   the drawer queues takes the pin with it (skies_widescreen_text_queued). With the
 *   feature off, nothing, and 0.
 */
int skies_widescreen_pin(int side) {
    const int previous = pin_side;

    if (!enabled) {
        return 0;
    }
    if (side != pin_side) {
        skies_gx_end();
        pin_side = side;
    }
    return previous;
}

/* skies_widescreen_pinned (port; the scene path): whether the art drawn now is pinned (skies_widescreen_pin) or
 * in a backdrop (skies_widescreen_backdrop): a mode a waiting 2D item does not carry, so it is drawn at once. */
int skies_widescreen_pinned(void) { return pin_side != 0 || backdrop != 0; }

/*
 * skies_widescreen_pin_scale (port; called around a pinned drawer whose art is wanted
 * smaller: the live battle's kept status boxes, hud_panel_task in battle_access.c).
 * In: scale, the size to draw at (1 as drawn, which ends it), and the screen point (the
 *   4:3 frame's 640x480 units, y down, before the pin's move) the art shrinks towards.
 * Out: none.
 * Side effects: with the feature on, closes the open primitive when the scale changes;
 *   while it is below 1, every primitive drawn under a pin (skies_widescreen_pin) is
 *   drawn that much smaller about the point before it moves to its edge. With the
 *   feature off, nothing: the art keeps its size.
 */
void skies_widescreen_pin_scale(float scale, float anchor_x, float anchor_y) {
    if (!enabled) {
        return;
    }
    if (scale != pin_scale || anchor_x != pin_scale_x || anchor_y != pin_scale_y) {
        skies_gx_end();
        pin_scale = scale;
        pin_scale_x = anchor_x;
        pin_scale_y = anchor_y;
    }
}

/*
 * skies_widescreen_pin_shift (port; for a drawer that joins pinned art to a point that
 * stays put, such as the battle target box's leader line to its actor: it moves the
 * pinned end itself and draws the piece under SKIES_PIN_STAY).
 * In: low, high: a piece's left and right in the 640-wide screen space.
 * Out: how far, in that space, the current pin moves such a piece to the right
 *   (negative: to the left); 0 when it would not move it, in a 4:3 frame or with the
 *   feature off.
 * Side effects: none.
 */
float skies_widescreen_pin_shift(float low, float high) {
    const float out = (SCREEN_WIDTH / 2.0f) * (hud - 1.0f);
    const int side = enabled ? pin_side_of(low, high) : SKIES_PIN_NONE;

    if (side == SKIES_PIN_LEFT || side == SKIES_PIN_RIGHT) {
        return side * out;
    }
    if (side == SKIES_PIN_BY) {
        return span_left;
    }
    if (side == SKIES_PIN_SPAN) {
        const float t = span_right > span_left ? ((low + high) / 2.0f - span_left) / (span_right - span_left) : 0.5f;
        return (fminf(fmaxf(t, 0.0f), 1.0f) * 2.0f - 1.0f) * out;
    }
    return 0.0f;
}

/*
 * skies_widescreen_pin_span (port; called around a gauge that runs across the top of
 * the screen: its end caps pin to the sides and the bar between them stretches).
 * In: left, right: the bar's ends in the 640-wide screen space.
 * Out: the side that was set before (skies_widescreen_pin restores it).
 * Side effects: as skies_widescreen_pin, with each vertex moved by an amount that runs
 *   from the left pin's at `left` and before it to the right pin's at `right` and
 *   after it, so the orb and the left end move left, the cap and the right end move
 *   right, and a fill between keeps its share of the bar.
 */
int skies_widescreen_pin_span(float left, float right) {
    const int previous = skies_widescreen_pin(SKIES_PIN_SPAN);

    if (enabled && (left != span_left || right != span_right)) {
        skies_gx_end(); /* an open primitive keeps the ends it was begun under */
    }
    span_left = left;
    span_right = right;
    return previous;
}

/*
 * skies_widescreen_pin_by (port; for art that goes with one point of a span's box: the
 * save screen's help text and blinking cursor ride its message box, which spans the
 * bottom).
 * In: shift: how far to move each piece to the right in the 640-wide screen space
 *   (negative: to the left), as skies_widescreen_pin_shift gave it under the box's pin.
 * Out: the side that was set before (skies_widescreen_pin restores it).
 * Side effects: as skies_widescreen_pin, with every 2D primitive that is neither a fill
 *   nor a backdrop's moved by `shift`, size kept; text queued takes the move with it.
 */
int skies_widescreen_pin_by(float shift) {
    const int previous = skies_widescreen_pin(SKIES_PIN_BY);

    if (enabled && (shift != span_left || shift != span_right)) {
        skies_gx_end(); /* an open primitive keeps the move it was begun under */
    }
    span_left = shift;
    span_right = shift;
    return previous;
}

/*
 * skies_widescreen_pin_whole (port; for a window nearly as wide as the 4:3 screen, such as the shop's
 * stat comparison, whose shadow reaches from side to side).
 * In: on: from here, a piece drawn under a pin moves with it even when it spans the 640; 0 for the usual
 *   rule, where such a piece is a fill and stretches across the wide frame.
 * Out: none.
 * Side effects: ends an open primitive when it changes. Nothing with the feature off.
 */
void skies_widescreen_pin_whole(int on) {
    if (enabled && on != pin_whole) {
        skies_gx_end();
        pin_whole = on;
    }
}

/*
 * skies_widescreen_pin_ride (port; for text and a cursor on a box drawn under a span,
 * such as the save screen's and the shop's message boxes along the bottom).
 * In: x: where the piece sits, in the 640-wide screen space.
 * Out: the side that was set before (skies_widescreen_pin restores it).
 * Side effects: as skies_widescreen_pin_by, with the move the current pin gives a point
 *   at x: what is drawn next moves as the box does there, unstretched.
 */
int skies_widescreen_pin_ride(float x) {
    return skies_widescreen_pin_by(skies_widescreen_pin_shift(x, x));
}

/* Sets a pin as remembered: a side, or a span's ends, or a move (skies_widescreen_pin_by). */
static int pin_again(int side, float left, float right) {
    if (side == SKIES_PIN_SPAN) {
        return skies_widescreen_pin_span(left, right);
    }
    if (side == SKIES_PIN_BY) {
        return skies_widescreen_pin_by(left);
    }
    return skies_widescreen_pin(side);
}

/* The pins art was last drawn under, by its owner's host address (a status window):
 * the effects that play on a window run as tasks of their own, after it, and take
 * its pin (skies_widescreen_pin_remember, skies_widescreen_pin_recall). A small ring;
 * a window drawn again updates its entry. Host side only. */
#define OWNER_PINS 64
static struct {
    const void *owner;
    signed char side;
    float left, right;
} owner_pins[OWNER_PINS];
static int owner_pin_next;

/*
 * skies_widescreen_pin_remember (port; called by the status window's draw,
 * status_window_draw_layout).
 * In: owner, the art's owner (a host address, used only as a key).
 * Out: none.
 * Side effects: with the feature on, remembers the pin set now (a span's ends too)
 *   for the owner, replacing what was remembered for it; no pin is remembered as none.
 */
void skies_widescreen_pin_remember(const void *owner) {
    int slot = -1;

    if (!enabled || owner == NULL) {
        return;
    }
    for (int i = 0; i < OWNER_PINS; i++) {
        if (owner_pins[i].owner == owner) {
            slot = i;
            break;
        }
    }
    if (slot < 0) {
        if (pin_side == SKIES_PIN_NONE) {
            return;
        }
        slot = owner_pin_next;
        owner_pin_next = (owner_pin_next + 1) % OWNER_PINS;
    }
    owner_pins[slot].owner = owner;
    owner_pins[slot].side = (signed char)pin_side;
    owner_pins[slot].left = span_left;
    owner_pins[slot].right = span_right;
}

/*
 * skies_widescreen_pin_recall (port; called by the effects that play on a status
 * window: its digits, icon effects and their fading copies).
 * In: owner, as given to skies_widescreen_pin_remember.
 * Out: the pin set before (skies_widescreen_pin restores it); 0 with the feature off.
 * Side effects: sets the pin remembered for the owner, or none.
 */
int skies_widescreen_pin_recall(const void *owner) {
    if (!enabled) {
        return 0;
    }
    for (int i = 0; i < OWNER_PINS; i++) {
        if (owner != NULL && owner_pins[i].owner == owner) {
            return pin_again(owner_pins[i].side, owner_pins[i].left, owner_pins[i].right);
        }
    }
    return skies_widescreen_pin(SKIES_PIN_NONE);
}

/* The pins of queued text records, by the record's host address: text is queued by a
 * drawer and drawn later by the text task (text_draw_queued_records), so a pinned drawer's text
 * takes the pin with it. A host-side table, never the record itself (its layout is
 * retail's). Emptied after each pass of the text task, which frees every record. */
#define TEXT_PINS 1024
static struct {
    const void *record;
    signed char side;
    float left, right; /* a span's ends */
} text_pins[TEXT_PINS];
static int text_pin_count;

/*
 * skies_widescreen_text_queued (port; called by the text record allocators text_allocate_record
 * and text_allocate_record_for_string, engine/text/text.c).
 * In: the record just allocated.
 * Out: none.
 * Side effects: under a pin, remembers the record's pin (and a span's ends).
 */
void skies_widescreen_text_queued(const void *record) {
    if (!enabled || record == NULL || pin_side == SKIES_PIN_NONE || text_pin_count >= TEXT_PINS) {
        return;
    }
    text_pins[text_pin_count].record = record;
    text_pins[text_pin_count].side = (signed char)pin_side;
    text_pins[text_pin_count].left = span_left;
    text_pins[text_pin_count].right = span_right;
    text_pin_count++;
}

/*
 * skies_widescreen_text_draw (port; called by the text task, text_draw_queued_records, around each
 * record it draws).
 * In: the record about to be drawn, or NULL once the pass is done.
 * Out: none.
 * Side effects: pins the record's characters as its drawer was when it was queued (none
 *   if it was not); NULL unpins and forgets every record's pin.
 */
void skies_widescreen_text_draw(const void *record) {
    if (!enabled) {
        return;
    }
    if (record == NULL) {
        text_pin_count = 0;
        skies_widescreen_pin(SKIES_PIN_NONE);
        return;
    }
    for (int i = text_pin_count - 1; i >= 0; i--) {
        if (text_pins[i].record == record) {
            pin_again(text_pins[i].side, text_pins[i].left, text_pins[i].right);
            return;
        }
    }
    skies_widescreen_pin(SKIES_PIN_NONE);
}

/*
 * Wide art. The opening's emblem and the attract sequence's three story pans are
 * full-screen pictures the stretch would distort. A --textures pack may replace them
 * with wider images under the same names (the left and right texels added below, at the
 * pack's scale); the quad keeps its place with its u remapped so the original texels
 * keep theirs, and a quad is added at each side for the added texels, at the quad's
 * scale and in its edge's colours (the emblem's quad darkens its picture with vertex
 * colours, which growing the quad itself would spread). 4:3 shows what it did; a wider
 * frame shows the added sides instead of a stretch. Without such a pack nothing changes.
 * Measured from --trace-2d (the pans zoom between 737 and 704.6 units for 512 texels;
 * the emblem's quad is x -32 to 1093.3 for texels 4 to 1020, 1.099 units per texel).
 */
static const struct {
    const char *stem;
    unsigned width;
    unsigned height;
    unsigned format;
    float left;  /* texels added before the original's first column */
    float right; /* and after its last */
} wide_art[] = {
    /* The opening's (and a new game's) emblem on its blue field. */
    {"tex1_1024x1024_bf36e1e4d5750a6a_14", 1024, 1024, GX_TF_CMPR, 192.0f, 0.0f},
    /* The attract sequence's story pans: "In a world shrouded in mystery...", "...the
     * winds of change begin to blow.", "Adventurers take to the sky", "with dreams and
     * hopes", "in search of fame and fortune". */
    {"tex1_512x512_fd82b57eb648babe_14", 512, 512, GX_TF_CMPR, 152.0f, 152.0f},
    {"tex1_512x512_96f4bcc4d410ea6b_14", 512, 512, GX_TF_CMPR, 152.0f, 152.0f},
    {"tex1_512x512_b9647102dfb639b4_14", 512, 512, GX_TF_CMPR, 152.0f, 152.0f},
    {"tex1_512x512_49b794b1ee5e7071_14", 512, 512, GX_TF_CMPR, 152.0f, 152.0f},
    {"tex1_512x512_19aa4c5cad0a61de_14", 512, 512, GX_TF_CMPR, 152.0f, 152.0f},
};
#define WIDE_ART (sizeof(wide_art) / sizeof(wide_art[0]))
/* The narrowest quad that is a full-screen picture, in its local units. */
#define FULL_PICTURE 600.0f

/* Which of them the loaded pack has as wide images. */
static unsigned char art_present[WIDE_ART];
static int art_count;
/* Per wide art, whether its last check found the wide image loaded (1), still loading
 * (2), or has not been met yet (0): the log notes each change. */
static unsigned char art_state[WIDE_ART];

/*
 * skies_widescreen_art_scan (port; called by the texture pack's loader once a pack is
 * indexed, texture_pack.cpp).
 * In: none. Reads the sizes of the pack's images (skies_texture_pack_image).
 * Out: none.
 * Side effects: notes each wide-art name whose PNG is the original's height scaled, and
 *   the original's width plus the added texels at the same scale; logs each found, and
 *   starts loading it (skies_texture_pack_prefetch), so it is ready by the time the
 *   game first draws it. A PNG of the original's shape is an ordinary replacement and is
 *   left to aurora.
 * Confirmed: the six wide images of build/texture-pack/widescreen-art found and
 *   prefetched; the emblem drawn wide from its first frame, 1462 (2026-11-23).
 */
void skies_widescreen_art_scan(void) {
    art_count = 0;
    for (unsigned i = 0; i < WIDE_ART; i++) {
        unsigned width = 0;
        unsigned height = 0;
        const float wide = (float)wide_art[i].width + wide_art[i].left + wide_art[i].right;

        art_present[i] = 0;
        if (!skies_texture_pack_image(wide_art[i].stem, &width, &height)) {
            continue;
        }
        /* width / height == wide / original height, in whole pixels */
        if (fabsf((float)width * (float)wide_art[i].height - wide * (float)height) >= (float)wide_art[i].height) {
            continue;
        }
        art_present[i] = 1;
        art_state[i] = 0;
        art_count++;
        skies_log(SKIES_LOG_INFO, MODULE, "wide art: %s (%ux%u, %.0f texels added left, %.0f right)%s",
                  wide_art[i].stem, width, height, (double)wide_art[i].left, (double)wide_art[i].right,
                  skies_texture_pack_prefetch(wide_art[i].stem) ? "" : "; not prefetched");
    }
}

int skies_widescreen_art_loaded(void) { return art_count > 0; }

/*
 * skies_widescreen_art (port; called by gx_draw.c for each 2D quad, or 4-vertex strip,
 * with direct positions and texture coordinates, while a pack has wide art).
 * In: texture: the GXTexObj bound to GX_TEXMAP0; count vertices' local x and u (s,
 *   normalized to the original texture's width).
 * Out: 0 when the texture is not wide art the pack has, the quad is narrower than the
 *   screen (a full-screen picture is at least 600 units wide; a small quad drawn while
 *   another map is in use is not one), u does not run along x (two u values, each at
 *   one x), or the wide image is not loaded yet (skies_texture_replacement_loaded):
 *   aurora loads a replacement on a worker thread and, until it is published, binds the
 *   original texture, whose unused white past its picture the remapped u would show (the
 *   emblem's light band from x 592 at 16:9, frames 1500-1800 of the opening route,
 *   2026-11-23). The quad is then drawn as it would be without the pack (in picture
 *   mode, cut at 4:3 with its edge columns repeated). Otherwise a mask of the sides that grow (1: the lower u's, 2: the higher
 *   u's), with, per vertex: low (whether it is at the lower u), kept (its u remapped onto
 *   the wide image, for the quad as drawn), and grown_x, grown_u (where the vertex moves
 *   to show its side's added texels, at the quad's units per texel, and its u there).
 * Side effects: hashes the texture's data when its size and format match one; logs when
 *   a wide art is first met still loading and when it first draws wide.
 * Confirmed: the emblem and the five story pans with the wide-art pack (2026-11-15); the
 *   emblem with its image still loading on a cold start, 4:3, 16:9 and 21:9 (2026-11-23,
 *   docs/widescreen.md).
 */
int skies_widescreen_art(const void *texture, int count, const float *x, const float *u, int *low_side,
                         float *kept, float *grown_x, float *grown_u) {
    const GXTexObj *obj = texture;
    unsigned long long hash = 0;
    unsigned width = 0;
    unsigned height = 0;
    unsigned format = 0;
    int match = -1;
    char stem[64];
    float low;
    float high;
    float x_low = 0.0f;
    float x_high = 0.0f;
    int seen_low = 0;
    int seen_high = 0;
    const float eps = 1e-5f;

    if (art_count == 0 || count < 2 || obj == NULL) {
        return 0;
    }
    /* Only a texture of a wide art's size and format is hashed. */
    for (unsigned i = 0; i < WIDE_ART; i++) {
        if (art_present[i] && GXGetTexObjWidth(obj) == wide_art[i].width &&
            GXGetTexObjHeight(obj) == wide_art[i].height && (unsigned)GXGetTexObjFmt(obj) == wide_art[i].format) {
            match = (int)i;
            break;
        }
    }
    if (match < 0) {
        return 0;
    }
    low = high = u[0];
    for (int v = 1; v < count; v++) {
        low = fminf(low, u[v]);
        high = fmaxf(high, u[v]);
    }
    if (high - low < eps) {
        return 0;
    }
    for (int v = 0; v < count; v++) {
        const int at_low = fabsf(u[v] - low) < eps;
        float *at = at_low ? &x_low : &x_high;
        int *seen = at_low ? &seen_low : &seen_high;

        if (!at_low && fabsf(u[v] - high) >= eps) {
            return 0;
        }
        if (*seen && fabsf(*at - x[v]) > 1e-3f) {
            return 0; /* u does not run along x */
        }
        *at = x[v];
        *seen = 1;
        low_side[v] = at_low;
    }
    if (!seen_low || !seen_high || fabsf(x_high - x_low) < FULL_PICTURE) {
        return 0;
    }
    if (!skies_texture_key(texture, &hash, &width, &height, &format)) {
        return 0;
    }
    snprintf(stem, sizeof(stem), "tex1_%ux%u_%016llx_%u", width, height, hash, format);
    match = -1;
    for (unsigned i = 0; i < WIDE_ART; i++) {
        if (art_present[i] && strcmp(stem, wide_art[i].stem) == 0) {
            match = (int)i;
            break;
        }
    }
    if (match < 0) {
        return 0;
    }
    {
        const int loaded = skies_texture_replacement_loaded(texture) != 0;

        if (art_state[match] != (loaded ? 1 : 2)) {
            skies_log(SKIES_LOG_INFO, MODULE, "wide art: %s %s at vi frame %u", wide_art[match].stem,
                      loaded ? "loaded, drawn wide" : "still loading, drawn as without the pack", skies_vi_frames());
            art_state[match] = loaded ? 1 : 2;
        }
        if (!loaded) {
            return 0;
        }
    }
    {
        const float left = wide_art[match].left / (float)width;
        const float right = wide_art[match].right / (float)width;
        const float total = 1.0f + left + right;
        const float per_u = (x_high - x_low) / (high - low);

        for (int v = 0; v < count; v++) {
            const float original = low_side[v] ? low - left : high + right;

            kept[v] = (u[v] + left) / total;
            grown_x[v] = x[v] + per_u * (low_side[v] ? -left : right);
            grown_u[v] = (original + left) / total;
        }
        return (left > 0.0f ? 1 : 0) | (right > 0.0f ? 2 : 0);
    }
}

/* The narrowest texture a full-screen effect quad is a picture with: the intro text and
 * the story pans are 512 wide and the emblem 1024; the effects that may stretch (the
 * intro's grey and the fades, 8x8; smoke, haze and flashes, 64 or 128) are smaller. */
#define PICTURE_TEXELS 256

/*
 * skies_widescreen_picture (port; called by effect_quad_draw_fullscreen,
 * src/game/field/effect_object.c, around its draw).
 * In: on: 1 as a textured full-screen effect quad is drawn, 0 once it is done.
 * Out: the mode before (0 with the feature off).
 * Side effects: with the feature on, closes the open primitive first, so the mode covers
 *   exactly the drawer's quad. The scene path draws a quad after its drawer has returned, so
 *   it keeps the mode with the quad (skies_widescreen_picture_mode) and sets it again as it
 *   draws it (draw_item_as, scene.c). While on, gx_draw.c's widen_art asks
 *   skies_widescreen_picture_sides for each quad, and one textured with a picture keeps
 *   its shape instead of being stretched. With the feature off, nothing.
 * Confirmed: the boot intro's text (frames 495-955), the attract's story pans and the
 *   opening's emblem at 16:9 and 21:9 against 4:3 and Dolphin (2026-11-23,
 *   docs/widescreen.md).
 */
int skies_widescreen_picture(int on) {
    const int previous = picture;

    if (!enabled) {
        return 0;
    }
    if (on != picture) {
        skies_gx_end();
        picture = on;
    }
    return previous;
}

/* skies_widescreen_picture_mode (port; the scene path): the mode as last set, whatever
 * projection is loaded. */
int skies_widescreen_picture_mode(void) { return picture; }

/* Whether a full-screen effect quad's picture is being drawn into a wide frame (picture
 * mode set, the feature on, a wide frame, the 2D projection loaded). */
int skies_widescreen_picture_on(void) {
    return picture && skies_widescreen_2d();
}

/*
 * skies_widescreen_picture_sides (port; called by gx_draw.c's widen_art for each 2D quad,
 * or 4-vertex strip, with direct positions and texture coordinates while
 * skies_widescreen_picture_on, after wide art: a pack's wide image of the texture wins).
 * In: as skies_widescreen_art: the GXTexObj bound to GX_TEXMAP0; count vertices' local x
 *   and u.
 * Out: 0 when the texture is narrower than PICTURE_TEXELS, the quad narrower than the
 *   screen (FULL_PICTURE), turned, or u does not run along x. Otherwise 3, both sides
 *   grow, with, per vertex: low (whether it is at the lower u); main_x, kept (the quad as
 *   drawn: a side that reaches past the 4:3 edge is cut at it, its u taken at the edge,
 *   so what 4:3 hides stays hidden: the emblem's texture runs on past the right edge into
 *   a light band); grown_x, grown_u (the vertex moved out past the wide frame's side by
 *   (k - 1) x 320 + 64 screen units, and the u of the texel column at its side's edge,
 *   half a texel in where that edge is the texture's, which the side's inner vertices
 *   take too: the side repeats that column).
 * Side effects: none.
 * Confirmed: the boot intro's text, the attract's five story pans and the opening's
 *   emblem at 16:9 and 21:9 against 4:3 and Dolphin; 4:3 pixel-identical over 95 attract
 *   frames (2026-11-23, docs/widescreen.md).
 */
int skies_widescreen_picture_sides(const void *texture, int count, const float *x, const float *u, int *low_side,
                                   float *main_x, float *kept, float *grown_x, float *grown_u) {
    const GXTexObj *obj = texture;
    const float *m = positions[current / 3 % MATRICES];
    const float eps = 1e-5f;
    float low;
    float high;
    float x_low = 0.0f;
    float x_high = 0.0f;
    int seen_low = 0;
    int seen_high = 0;

    if (!skies_widescreen_picture_on() || obj == NULL || count < 2 || GXGetTexObjWidth(obj) < PICTURE_TEXELS ||
        fabsf(m[0]) < 1e-6f || fabsf(m[1]) > 1e-4f * fabsf(m[0]) || fabsf(m[2]) > 1e-4f * fabsf(m[0]) ||
        fabsf(ortho_x[0]) < 1e-9f) {
        return 0;
    }
    low = high = u[0];
    for (int v = 1; v < count; v++) {
        low = fminf(low, u[v]);
        high = fmaxf(high, u[v]);
    }
    if (high - low < eps) {
        return 0;
    }
    for (int v = 0; v < count; v++) {
        const int at_low = fabsf(u[v] - low) < eps;
        float *at = at_low ? &x_low : &x_high;
        int *seen = at_low ? &seen_low : &seen_high;

        if (!at_low && fabsf(u[v] - high) >= eps) {
            return 0;
        }
        if (*seen && fabsf(*at - x[v]) > 1e-3f) {
            return 0; /* u does not run along x */
        }
        *at = x[v];
        *seen = 1;
        low_side[v] = at_low;
    }
    if (!seen_low || !seen_high || fabsf(x_high - x_low) < FULL_PICTURE) {
        return 0;
    }
    {
        /* Screen x = slope * local x + offset (unturned: m[1] and m[2] are 0). */
        const float slope = (SCREEN_WIDTH / 2.0f) * ortho_x[0] * m[0];
        const float offset = (SCREEN_WIDTH / 2.0f) * (ortho_x[0] * m[3] + ortho_x[3] + 1.0f);
        const float out = ((SCREEN_WIDTH / 2.0f) * (factor - 1.0f) + 64.0f) / fabsf(slope);
        const float half = 0.5f / (float)GXGetTexObjWidth(obj);

        for (int v = 0; v < count; v++) {
            const float side_x = low_side[v] ? x_low : x_high;
            const float other_x = low_side[v] ? x_high : x_low;
            const float side_u = low_side[v] ? low : high;
            const float other_u = low_side[v] ? high : low;
            const float side_screen = slope * side_x + offset;
            const int left = slope * (side_x - other_x) < 0.0f; /* this side is the screen's left */
            const float edge_screen = left ? 0.0f : SCREEN_WIDTH;
            const int cut = left ? side_screen < edge_screen : side_screen > edge_screen;
            float edge_x = side_x;
            float edge_u = low_side[v] ? low + half : high - half;

            if (cut) {
                /* Cut at the 4:3 edge, u taken there. */
                edge_x = (edge_screen - offset) / slope;
                edge_u = side_u + (other_u - side_u) * (edge_x - side_x) / (other_x - side_x);
            }
            main_x[v] = edge_x;
            kept[v] = cut ? edge_u : u[v];
            grown_x[v] = edge_x + (side_x < other_x ? -out : out);
            grown_u[v] = edge_u;
        }
    }
    return 3;
}

/*
 * Cutscene shots (--cutscene-bars, docs/widescreen.md "Cutscene shots past the set").
 *
 * Some scenes were built only as far as the 4:3 camera saw: the opening's throne room
 * has no wall past the old edge on the side its cameras face away from, and the opening's
 * Valuan ship waits just past the old right edge until its cue. In a shot like that the
 * wide frame shows where the set stops, or what was staged out of sight.
 *
 * A listed shot says how far its set holds up on each side (`left` and `right`, in 4:3
 * half-widths: 1 is the 4:3 frame's edge). When the two together cover the wide frame,
 * the view slides toward the side with more set, as little as it must, and keeps the
 * game's scale: the 3D screen's centre moves (a lens shift, which for these small slides
 * gives the picture a slight turn of the camera would). Only when they do not is it zoomed
 * in, by just enough: the screen's distance is the game's times the zoom
 * (skies_widescreen_framed), so the picture stays wide and gives up a little at the top
 * and bottom; a zoomed shot can keep its bottom (or top) edge where 4:3 has it and give up
 * only the other. The zoom is the Skies recomp's technique
 * (ogdanimal/SkiesOfArcadiaLegends-Recomp, patches/game/cutscene.c, its issue #10), and
 * its shots are keyed the same way, so its keys carry over; the slide is the port's.
 *
 * A shot starts at any of the script's ten camera commands (script_command_parse tells
 * skies_widescreen_script_command) and lasts until the next one, until another script
 * loads, until the player has control again (player_control_locked clear) or until a
 * battle (main mode 7). It is known by its script's name and an FNV-1a hash of the
 * command's words, which are the same on every disc, in every language and wherever the
 * script puts the command. With "listed" (the default) the shots in `listed` below are
 * zoomed; with "all", every shot a script's camera takes while the player is held plays at
 * 4:3 with black bars at the sides instead (widescreen_bars.cpp paints them just before
 * the frame is copied for display, so captures and screenshots have them too); with
 * "none", nothing changes. Each new shot is logged with its key, which is how a shot a
 * player reports is found and added; SKIES_SHOT_TEST tries reaches without a rebuild.
 */

/* What --cutscene-bars asked for. */
enum { BARS_LISTED, BARS_ALL, BARS_NONE };
static int bars_mode = BARS_LISTED;

typedef struct ListedShot {
    const char *script;
    uint32_t key; /* FNV-1a over the camera command's words */
    /* How far the set holds up on each side, in 4:3 half-widths from the middle (the 4:3
     * frame is 1 each side; a frame of width factor k shows k each side). */
    float left, right;
    int anchor;
    const char *what;
} ListedShot;

/*
 * The recomp found the first three (its cutscene.c lists each as the widest display aspect
 * it may show, A; its 640-pixel picture is A = 1.212 wide on the analog 704-pixel line, so
 * its A is a reach of A / 1.212 each side here). Its keys are ours: the scripts are loaded
 * with their words in host order, so the hash sees the values the recomp's did (the three
 * me201a keys logged at frames 3003, 3361 and 4512 of the opening). Each side's reach was
 * measured on the Mac (2026-12-21) on wide captures with reach lines, by the set's last
 * piece on that side (not only black voids: a rail or deck ending in mid-air counts), with
 * a little margin; slide and zoom were compared at 16:9 and 21:9, and sliding kept the
 * shots' framing (zooming cut Gilder's head in cut 9 and the moon's top at 21:9). The
 * recomp's 1.10 for me202a zoomed the shot and still showed Aika as she vanished (reached by
 * a warp, 2026-12-21), so it has reaches of its own. Left off after a
 * look at the captures (Endymion, 2026-12-21): the recomp's look up at the Valuan bridge
 * (me201a 90763369: its deck plate's pointed ends show at about 1.13
 * on both sides, which reads as the ship's shape at 16:9, and the zoom it needs crops the
 * searchlights), and the throne room's cut 7 (me299a 46468716: a sliver of void at 1.73 on
 * the right, at 21:9 only).
 */
static const ListedShot listed[] = {
    /* The Valuan hull waits at 1.34 on the right until about frame 3160; open sky left. */
    {"me201a", 0xF62BE063u, 2.5f, 1.28f, SHOT_CENTRE,
     "the opening: Fina's ship heads for the horizon (the Valuan ship waits at the right)"},
    /* The hull's nose at 1.156 from 4513 to about 4630; sky on the left. */
    {"me201a", 0xE6946063u, 2.5f, 1.13f, SHOT_CENTRE,
     "the opening: Fina's ship by the moon (the Valuan ship waits just past the right)"},
    /* Vyse and Aika vanish on the ladder just past the 4:3 edge on the right; Fina stands
     * frozen from 1.92 on the left until about frame 5610, when she walks in. */
    {"me202a", 0xA5940371u, 1.88f, 1.0f, SHOT_TOP,
     "the Moon Stone night: Aika and Vyse go down the lookout's ladder past the right edge"},
    /* Cut 9 (a pose, then the eased path that runs nearly all of it): the upper gallery's red
     * rail ends in mid-air on the left at 1.134 (2242 to 2262), its gold rails at 1.17 and a
     * void from 1.48; the right holds past 2.5. It slides 0.23 at 16:9, 0.65 at 21:9. */
    {"me299a", 0xAA7A9BCFu, 1.10f, 2.5f, SHOT_CENTRE, "the opening: the throne room back down the hall (pose)"},
    {"me299a", 0xAD1C8D81u, 1.10f, 2.5f, SHOT_CENTRE, "the opening: the throne room back down the hall"},
    /* Shots the sweep of the game's cutscenes found (2026-12-21, docs/widescreen.md), measured on
     * played captures. The Valuan throne room: the hall ends on one side, most often the left,
     * fog-coloured or black past it. Enrique's two keys are one held view, so they share a
     * framing; Alfonso stands cut off at the right from about 1.8. */
    {"me230a", 0x94418D86u, 1.0f, 1.8f, SHOT_TOP, "the Valuan throne room: Enrique by the gallery"},
    {"me230a", 0x21392C00u, 1.0f, 1.8f, SHOT_TOP, "the Valuan throne room: Enrique by the gallery, on"},
    {"me230a", 0x16E6016Au, 1.26f, 2.5f, SHOT_CENTRE, "the Valuan throne room: Belleza"},
    {"me230a", 0x4C4F6113u, 1.12f, 2.5f, SHOT_CENTRE, "the Valuan throne room: along the gallery (pose)"},
    {"me230a", 0xCA2B8BA8u, 1.12f, 2.5f, SHOT_CENTRE, "the Valuan throne room: along the gallery"},
    {"me230a", 0x2DFEDF5Au, 1.06f, 2.5f, SHOT_CENTRE, "the Valuan throne room: the gallery"},
    {"me230a", 0x5ADA57F3u, 1.16f, 2.5f, SHOT_CENTRE, "the Valuan throne room: a turn by the gallery"},
    {"me230a", 0xEFA05458u, 1.21f, 2.5f, SHOT_CENTRE, "the Valuan throne room: the gallery again"},
    /* A symmetrical view of the throne: a zoom keeps it in the middle. The path that moves it
     * (dfbb029f, 113 words) is too long for a key and plays under this one, sent the same tick. */
    {"me230a", 0x412C1E92u, 1.07f, 1.07f, SHOT_CENTRE, "the Valuan throne room: toward the throne"},
    /* The hangar's wall ends at 1.13 on the right and its deck at 1.27, over open sky. */
    {"me101c", 0x30570369u, 2.5f, 1.1f, SHOT_CENTRE, "the opening: the hangar deck over the cloud sea"},
    /* The deck and its rail end in mid-air at 1.04 on the left. */
    {"me099i", 0xD312809Cu, 1.01f, 2.5f, SHOT_CENTRE, "the ship deck: Moegi by the deck house"},
    /* The army is a flat card of soldiers, grey past it; the crossfade in is a shot of its own. */
    {"me017i", 0x57F0E4B9u, 1.2f, 1.05f, SHOT_CENTRE, "Ramirez's flashback: Galcian before the army (crossfade)"},
    {"me017i", 0x879B1D50u, 1.2f, 1.05f, SHOT_CENTRE, "Ramirez's flashback: Galcian before the army"},
    /* The bridge stops at the window's frame, right and then (panned) left: one moving view. */
    {"me017e", 0xCB7101ABu, 1.16f, 1.16f, SHOT_CENTRE, "the Delphinus's bridge shutter"},
    {"me017e", 0xDDB701ADu, 1.16f, 1.16f, SHOT_CENTRE, "the Delphinus's bridge shutter, the pan"},
    /* Sets on flat cards: the fire, the sky or the cliffs end in a straight edge, black past it. */
    {"me250a", 0xDC316EFDu, 1.07f, 1.11f, SHOT_CENTRE, "Elder Prime's history: the burning island"},
    {"me250a", 0x1F16A063u, 1.155f, 1.125f, SHOT_CENTRE, "Elder Prime's history: the burning plain"},
    {"me249a", 0xE7766063u, 1.23f, 1.23f, SHOT_CENTRE, "the Rains of Destruction: the falling beam"},
    {"me249a", 0x825B6063u, 1.03f, 1.05f, SHOT_CENTRE, "the Rains of Destruction: the shield dome"},
    {"me249a", 0x013BA733u, 1.2f, 1.2f, SHOT_CENTRE, "the Moonstone cannon"},
    {"me249a", 0x20D77A55u, 1.22f, 1.62f, SHOT_CENTRE, "the Moonstone cannon, its beam"},
    /* The hall's right wall stops at the 4:3 edge itself (0.96 at mid-height, as 4:3 shows). */
    {"me250a", 0xDE9F7A00u, 2.5f, 1.0f, SHOT_CENTRE, "Elder Prime's history: the palace hall on fire"},
    {"me250a", 0xFAEEFE18u, 2.05f, 1.07f, SHOT_CENTRE, "Elder Prime's history: Valua's lower city"},
};

/* SKIES_SHOT_TEST: "script:key:reach[/right][:bottom|top]", up to four, comma-separated: one
 * reach for both sides, or the left's and the right's. */
static ListedShot tested[4];
static char tested_script[4][32];
static int tested_count = -1;

/* The script that loaded last (its name, without folder or extension) and the shot. */
static char shot_script[32];
static int shot_taken;                /* a script camera command has run since the script loaded */
static const ListedShot *shot_listed; /* the last one's entry, when it is listed */

extern s32 player_control_locked; /* src/game/field/player_change.c */
extern s32 main_mode;             /* src/game/system/boot.c; 7 is a battle (main_mode.h) */
static int bars_last_frame;        /* the answer for the frame before */

/*
 * skies_widescreen_cutscene_bars (port; main.c, --cutscene-bars).
 * In: text: "listed", "all" or "none".
 * Out: 1, or 0 when the text is none of them.
 * Side effects: sets which cutscene shots are framed: the listed ones zoomed, every one
 *   at 4:3 with side bars, or none.
 */
int skies_widescreen_cutscene_bars(const char *text) {
    static const char *const names[] = {"listed", "all", "none"};
    for (int i = 0; i < 3; i++) {
        if (text != NULL && strcmp(text, names[i]) == 0) {
            bars_mode = i;
            skies_log(SKIES_LOG_INFO, MODULE, "cutscene shots: %s", names[i]);
            return 1;
        }
    }
    skies_log(SKIES_LOG_ERROR, MODULE, "--cutscene-bars: expected listed, all or none: \"%s\"", text != NULL ? text : "");
    return 0;
}

static int hide_letterbox; /* --no-letterbox */

/* --no-letterbox: a cutscene's letterbox bars are left out under --widescreen. */
void skies_widescreen_hide_letterbox(int hide) {
    hide_letterbox = hide;
    if (hide) {
        skies_log(SKIES_LOG_INFO, MODULE, "cutscene letterbox: hidden");
    }
}

/*
 * skies_widescreen_letterbox_bar (port; --no-letterbox, called by fullscreen_quad_effect_task,
 *   src/game/field/particles.c, before it draws).
 * Game: the attract intro (the title screen left idle: Gilder in his chair) letterboxes its
 *   shots with two black bars drawn as full-screen quad effects (eff_Sprite2D), x -32..672
 *   after the effect's 1.1 widening and y 0..48 and 432..480; its glow and explosion
 *   flashes are drawn over them. Found by the Skies recomp (its "Cutscene bars" setting).
 * In: the quad's four corners (x, y and colour bytes, `stride` bytes apart, as the draw data
 *   holds them: colour bytes by significance, blue first) and whether it is textured.
 * Out: 1 when --no-letterbox is on under --widescreen and the quad is such a bar: untextured,
 *   dark, across the whole screen, and no taller than a tenth of it at its top or bottom
 *   edge. 0 otherwise (the quad is drawn).
 * Side effects: logs the first bar it leaves out.
 * Confirmed: Mac, attract intro at 1280x720 with --widescreen, 2026-12-20: frames 7700, 7900,
 *   8200 and 8600 have 144-row bars top and bottom in the 2560x1440 capture, none with
 *   --no-letterbox (scenery where they were); logs "a letterbox bar left out (x -32..672,
 *   y 432..480)" (docs/graphics-options.md).
 */
int skies_widescreen_letterbox_bar(const f32 *x, const f32 *y, const u8 *rgb, int stride, int textured) {
    static int logged;
    f32 left = 1e9f, right = -1e9f, top = 1e9f, bottom = -1e9f;
    int brightest = 0;

    if (!hide_letterbox || !enabled || textured) {
        return 0;
    }
    for (int i = 0; i < 4; i++) {
        const f32 cx = *(const f32 *)((const u8 *)x + i * stride);
        const f32 cy = *(const f32 *)((const u8 *)y + i * stride);
        const u8 *colour = rgb + i * stride;
        left = cx < left ? cx : left;
        right = cx > right ? cx : right;
        top = cy < top ? cy : top;
        bottom = cy > bottom ? cy : bottom;
        for (int c = 0; c < 3; c++) {
            brightest = colour[c] > brightest ? colour[c] : brightest;
        }
    }
    if (left > 0.0f || right < 640.0f || bottom - top > 60.0f || (top > 1.0f && bottom < 479.0f) || brightest > 24) {
        return 0;
    }
    if (!logged) {
        logged = 1;
        skies_log(SKIES_LOG_INFO, MODULE, "--no-letterbox: a letterbox bar left out (x %.0f..%.0f, y %.0f..%.0f)",
                  left, right, top, bottom);
    }
    return 1;
}

/*
 * skies_widescreen_script (port; called by field_script_load, src/game/field/script_flow.c).
 * In: path: the script file the field loads.
 * Out: none.
 * Side effects: remembers its name; the shot before it is over.
 */
void skies_widescreen_script(const char *path) {
    const char *name = path;
    size_t length;

    if (path == NULL) {
        return;
    }
    for (const char *p = path; *p != '\0'; p++) {
        if (*p == '/' || *p == '\\') {
            name = p + 1;
        }
    }
    length = strcspn(name, ".");
    if (length >= sizeof(shot_script)) {
        length = sizeof(shot_script) - 1;
    }
    memcpy(shot_script, name, length);
    shot_script[length] = '\0';
    shot_taken = 0;
    shot_listed = NULL;
}

/* Reads SKIES_SHOT_TEST once (see `tested`). */
static void read_tested(void) {
    const char *text = getenv("SKIES_SHOT_TEST");
    tested_count = 0;
    while (text != NULL && *text != '\0' && tested_count < 4) {
        char entry[96];
        char where[16] = "";
        unsigned key = 0;
        char reaches[32] = "";
        float left = 0.0f, right = 0.0f;
        const size_t length = strcspn(text, ",");
        ListedShot *shot = &tested[tested_count];
        char *script = tested_script[tested_count];

        if (length < sizeof(entry)) {
            memcpy(entry, text, length);
            entry[length] = '\0';
            const int read = sscanf(entry, "%31[^:]:%x:%31[^:]:%15s", script, &key, reaches, where);
            const int sides = read >= 3 ? sscanf(reaches, "%f/%f", &left, &right) : 0;
            if (sides == 1) {
                right = left;
            }
            if (sides >= 1 && left >= 1.0f && right >= 1.0f) {
                shot->script = script;
                shot->key = key;
                shot->left = left;
                shot->right = right;
                shot->anchor = strcmp(where, "bottom") == 0 ? SHOT_BOTTOM : strcmp(where, "top") == 0 ? SHOT_TOP : SHOT_CENTRE;
                shot->what = "SKIES_SHOT_TEST";
                skies_log(SKIES_LOG_INFO, MODULE, "SKIES_SHOT_TEST: %s %08x reach %.3f left, %.3f right, %s", script, key,
                          (double)left, (double)right,
                          where[0] != '\0' ? where : "centre");
                tested_count++;
            } else {
                skies_log(SKIES_LOG_ERROR, MODULE, "SKIES_SHOT_TEST: expected script:key:reach[/right][:bottom|top]: \"%s\"", entry);
            }
        }
        text += length;
        text += *text == ',';
    }
}

/*
 * skies_widescreen_script_command (port; called by script_command_parse,
 *   src/game/field/script_tasks.c, after each command's decoder has parsed it).
 * Game: the script's ten camera commands (by opcode, as the recomp's cutscene.S lists
 *   them: 0x21 a path with explicit targets, 0x2D back to the saved pose, 0x2E and 0x2F
 *   turns, 0x32 a pose, 0x34 a position and aim, 0x79 a path from the view, 0x7D the end
 *   of the scripted camera, 0x8B the path build and 0x9F an eased path).
 * In: opcode; start: the command's first word (its opcode); end: where the decoder left
 *   the cursor.
 * Out: none.
 * Side effects: a camera command that parsed (moved the cursor past itself, by no more
 *   than 0x100 bytes) starts a shot: its key, FNV-1a over the command's words, and whether
 *   it is listed; logs it with the feature on. 0x7D goes on with the shot before it, since
 *   it stops the camera's path and leaves the view (me230a 2dfedf5a and ca2b8ba8 lost their
 *   framing for the last frame or two before the cut, Mac, 2026-12-21).
 * Confirmed: Mac, 2026-12-21: the opening's me201a keys are the recomp's (f62be063,
 *   90763369, e6946063 at frames 3003, 3361, 4512); docs/widescreen.md lists the rest.
 */
void skies_widescreen_script_command(unsigned int opcode, const void *start, const void *end) {
    static const u8 camera_commands[] = {0x21, 0x2D, 0x2E, 0x2F, 0x32, 0x34, 0x79, 0x7D, 0x8B, 0x9F};
    const u8 *from = start;
    const u8 *to = end;
    uint32_t key = 2166136261u;
    int camera = 0;

    for (size_t i = 0; i < sizeof(camera_commands); i++) {
        camera |= opcode == camera_commands[i];
    }
    if (!camera || to <= from || to - from > 0x100) {
        return;
    }
    /* The script's words as the game reads them (one u32 each), as the recomp hashed them. */
    for (const u8 *word = from; word + 4 <= to; word += 4) {
        uint32_t value;
        memcpy(&value, word, sizeof(value));
        key ^= value;
        key *= 16777619u;
    }
    if (tested_count < 0) {
        read_tested();
    }
    shot_taken = 1;
    if (opcode == 0x7D) {
        /* script_cmd_camera_end only stops the camera's path: the view stays where it is until
         * something else moves it, so the shot, and its framing, go on. */
        if (enabled) {
            skies_log(SKIES_LOG_INFO, MODULE, "shot %s %08x (command 7d, the path ends): the framing stays", shot_script,
                      (unsigned)key);
        }
        return;
    }
    shot_listed = NULL;
    for (int i = 0; i < tested_count && shot_listed == NULL; i++) {
        if (tested[i].key == key && strcmp(tested[i].script, shot_script) == 0) {
            shot_listed = &tested[i];
        }
    }
    for (size_t i = 0; i < sizeof(listed) / sizeof(listed[0]) && shot_listed == NULL; i++) {
        if (listed[i].key == key && strcmp(listed[i].script, shot_script) == 0) {
            shot_listed = &listed[i];
        }
    }
    if (enabled) {
        if (shot_listed != NULL) {
            skies_log(SKIES_LOG_INFO, MODULE, "shot %s %08x (command %02x, %d words): listed, reach %.3f left, %.3f right: %s",
                      shot_script, (unsigned)key, opcode, (int)((to - from) / 4), (double)shot_listed->left,
                      (double)shot_listed->right, shot_listed->what);
        } else {
            skies_log(SKIES_LOG_INFO, MODULE, "shot %s %08x (command %02x, %d words)", shot_script, (unsigned)key, opcode,
                      (int)((to - from) / 4));
        }
    }
}

/* With the player in control again, or in a battle (main_mode 7: a scripted battle keeps
 * the player held, so the shot would otherwise last through it), the shot is over. */
static void shot_end_check(void) {
    if (player_control_locked == 0 || main_mode == 7) {
        shot_taken = 0;
        shot_listed = NULL;
    }
}

/*
 * This frame's framing (skies_widescreen_frame): the listed shot's zoom, slide and anchor.
 * The frame shows `factor` 4:3 half-widths each side of its middle; the set holds up from
 * `left` on one side to `right` on the other. When the two together are wide enough, the
 * view slides as little as it can toward the side with more set and keeps the game's
 * scale; only when they are not is it zoomed, by just enough, and centred on what there is.
 */
static void shot_framing(void) {
    shot_end_check();
    screen.wanted_zoom = 1.0f;
    screen.wanted_anchor = SHOT_CENTRE;
    screen.wanted_slide = 0.0f;
    if (enabled && bars_mode == BARS_LISTED && shot_taken && shot_listed != NULL &&
        (factor > shot_listed->left || factor > shot_listed->right)) {
        const float left = shot_listed->left;
        const float right = shot_listed->right;
        const float zoom = fmaxf(1.0f, 2.0f * factor / (left + right));
        const float half = factor / zoom; /* half the frame, in 4:3 half-widths */
        /* The middle may go anywhere from half - left to right - half: as near 0 as it can. */
        screen.wanted_slide = fminf(fmaxf(0.0f, half - left), right - half);
        screen.wanted_zoom = zoom;
        screen.wanted_anchor = zoom > 1.0f ? shot_listed->anchor : SHOT_CENTRE;
    }
}

/*
 * skies_widescreen_bars_wanted (port; called by widescreen_bars.cpp as a frame ends).
 * In: none. Reads the shot, player_control_locked and main_mode.
 * Out: 1 when this frame is shown at 4:3 with side bars: the feature is on, the frame is
 *   wider than 4:3, the player is held, a script's camera has taken a shot and
 *   --cutscene-bars is "all".
 *   It answers for the frame before: a camera command runs a frame before its camera is
 *   first drawn, so the bars come and go on the frames the cut shows (checked on the Mac,
 *   2026-12-20: without the delay each cut's first frame had the wrong bars).
 * Side effects: ends the shot (shot_end_check). Keeps this frame's answer for the next.
 */
int skies_widescreen_bars_wanted(void) {
    int wanted;
    int shown;
    shot_end_check();
    wanted = enabled && factor > 1.0f && shot_taken && bars_mode == BARS_ALL;
    shown = bars_last_frame;
    bars_last_frame = wanted;
    return shown;
}

/* Save states (src/features/savestate): the 2D projection and matrices as the game loaded them, the
 * pins it left for windows and text, and the cutscene shot. The width itself is the window's. */
void skies_state_widescreen(SkiesState *state) {
    int listed_place = shot_listed >= listed && shot_listed < listed + sizeof(listed) / sizeof(listed[0])
                           ? (int)(shot_listed - listed) : -1;
    SKIES_STATE_VALUE(state, screen);
    SKIES_STATE_VALUE(state, orthographic);
    SKIES_STATE_VALUE(state, ortho_x);
    SKIES_STATE_VALUE(state, ortho_y);
    SKIES_STATE_VALUE(state, adjusted);
    SKIES_STATE_VALUE(state, positions);
    SKIES_STATE_VALUE(state, current);
    SKIES_STATE_VALUE(state, clipped);
    SKIES_STATE_VALUE(state, backdrop);
    SKIES_STATE_VALUE(state, pinned);
    SKIES_STATE_VALUE(state, offside);
    SKIES_STATE_VALUE(state, picture);
    SKIES_STATE_VALUE(state, last_stretched);
    SKIES_STATE_VALUE(state, pin_side);
    SKIES_STATE_VALUE(state, span_left);
    SKIES_STATE_VALUE(state, span_right);
    SKIES_STATE_VALUE(state, pin_scale);
    SKIES_STATE_VALUE(state, pin_scale_x);
    SKIES_STATE_VALUE(state, pin_scale_y);
    SKIES_STATE_VALUE(state, live);
    SKIES_STATE_VALUE(state, owner_pins);
    SKIES_STATE_VALUE(state, owner_pin_next);
    SKIES_STATE_VALUE(state, text_pins);
    SKIES_STATE_VALUE(state, text_pin_count);
    SKIES_STATE_VALUE(state, shot_script);
    SKIES_STATE_VALUE(state, shot_taken);
    SKIES_STATE_VALUE(state, bars_last_frame);
    skies_state_local(state, "shot_listed", &listed_place, sizeof(listed_place));
    if (skies_state_loading(state)) {
        shot_listed = listed_place >= 0 ? &listed[listed_place] : NULL;
    }
}
