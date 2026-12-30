/* The host side of tools/scene/rocks_test.py: src/features/graphics/rocks.c without the game. */
#include "../../src/features/graphics/rocks.c"
#include <stdarg.h>
#include <stdio.h>

static uint8_t memory[1 << 20];
void *skies_host_address(unsigned int guest) { return guest == 0 ? NULL : memory + guest; }
unsigned int skies_guest_address(const void *host) { return (unsigned int)((const uint8_t *)host - memory); }
void skies_log(SkiesLogLevel level, const char *module, const char *format, ...) { (void)level, (void)module, (void)format; }
uint8_t *test_memory(void) { return memory; }

static const void *bound; /* the picture last bound, and how large */
static int bound_wide;
void fn_8024FDD0(void *object, void *image, int width, int height, int format, int wrap_s, int wrap_t, int mipmap) {
    (void)object, (void)height, (void)format, (void)wrap_s, (void)wrap_t, (void)mipmap;
    bound = image;
    bound_wide = width;
}
void fn_8025008C(void *object, int min_filter, int mag_filter, float min_lod, float max_lod, float lod_bias, int bias_clamp,
                 int edge_lod, int max_aniso) {
    (void)object, (void)min_filter, (void)mag_filter, (void)min_lod, (void)max_lod, (void)lod_bias, (void)bias_clamp, (void)edge_lod, (void)max_aniso;
}
void fn_802504A4(void *object, unsigned int map) { (void)object, (void)map; }
/* The finer picture that would be bound now for the test's, or NULL; its width in `wide`. */
const void *test_finer(int *wide) {
    bound = NULL;
    skies_rocks_bind(&((const TextureSlot *)(memory + 0x440))->image_04, NULL, 1, 1);
    *wide = bound_wide;
    return bound;
}

void *skies_texture_list;
unsigned int chunk_draw_flags = 0x100;
int skies_photo_show_everything;
float test_sight = 1e9f; /* what is right of this is out of sight */
int cull_test_bounding_sphere(NjChunkModel *model) { return model->center[0] > test_sight; }
/* What is painted in the test's picture, found again: middle, half length and half width as steps in u
 * and v, and the middle shade. Returns how many. */
int test_patches(float *to, int room) {
    static const int16_t chunk[2] = {0x08, 0};
    const Picture *const picture = picture_of(chunk);
    for (int i = 0; picture != NULL && i < picture->count && i < room; i++, to += 9) {
        memcpy(to, &picture->patch[i], 24);
        memcpy(to + 6, picture->patch[i].paint.shade[1], 12);
    }
    return picture != NULL ? picture->count : 0;
}
/* A 1-entry texture list at guest address 0x400, of an RGB5A3 picture at 0x80000; or none. */
void test_picture(int size) {
    TextureList *const list = (TextureList *)(memory + 0x400);
    TextureName *const name = (TextureName *)(memory + 0x410);
    TextureRecord *const record = (TextureRecord *)(memory + 0x420);
    TextureSlot *const slot = (TextureSlot *)(memory + 0x440);
    *list = (TextureList){0x410, 1};
    name->record_08 = 0x420;
    record->slot_0C = 0x440;
    slot->image_04 = (TextureImage){.format_00 = 5, .width_0C = (unsigned)size, .height_10 = (unsigned)size,
                                    .size_14 = (unsigned)(size * size * 2), .data_1C = 0x80000};
    skies_texture_list = size != 0 ? list : NULL;
}

static float matrix[12];
void *matrix_stack_base = matrix;
void *matrix_stack_top = matrix;
int test_sent(void) { return load.sent; }
int test_budget(void) { return BUDGET; }
/* As if the tick's other rocks had left only this much of what it may send. */
void test_leave(int corners) {
    note_tick();
    load.sent = BUDGET - corners;
    load.cells_sent = 0;
}
static unsigned int tick;
unsigned int skies_vi_frames(void) { return tick; }
/* The next tick, with the models this far away. */
void test_tick(float away) {
    static const float still[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0};
    memcpy(matrix, still, sizeof(matrix));
    matrix[11] = -away;
    tick++;
}

/* The GPU stones (fine_rocks.cpp), as handed over. */
static SkiesFineRock fine[16384];
static int fine_count, fine_ready;
static float fine_at[12];
float test_fine_at(int which) { return fine_at[which]; }
float test_fine_from(void) { return matrix[11]; } /* the view's */
int skies_fine_rocks_late;
int skies_fine_rocks_ready(void) { return fine_ready; }
void test_fine_ready(int ready) { fine_ready = ready; }
int skies_fine_rocks_draw(const void *key, const SkiesFineRock *rocks, int count, const SkiesFineSheet *sheet, const float *at) {
    (void)key, (void)sheet;
    memcpy(fine_at, at, sizeof(fine_at));
    fine_count = count;
    memcpy(fine, rocks, (size_t)count * sizeof(*rocks));
    return count > 0;
}
int test_fine_what(void) { return fine[0].what; }
/* The last model's: its stones' rows, sizes and shapes. Returns how many. */
int test_fine(float *to) {
    for (int i = 0; i < fine_count; i++, to += 14) {
        memcpy(to, fine[i].rows, sizeof(fine[i].rows));
        to[12] = fine[i].size;
        to[13] = (float)fine[i].shape;
    }
    return fine_count;
}
void skies_fine_rocks_ship(const float *place) { (void)place; }
void skies_fine_rocks_wake(float wide, float seconds) { (void)wide, (void)seconds; }
void skies_fine_rocks_forget(void) {}
void skies_fine_rocks_cells(SkiesFineRock *rocks, int count, SkiesFineSheet *sheet) { (void)rocks, (void)count, (void)sheet; }
