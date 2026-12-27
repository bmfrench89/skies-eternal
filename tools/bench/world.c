/*
 * world.c: what the world map (route 99) reads from the disc's program, written by meaning, and a compiler of the
 * stand-in script world_map.lua (compile=<in.lua> to=<out.sct>). Its files: files.py.
 */
#include "harness.h"
#include "field_script.h"
#include "fade_layer_current.h"
extern FadeLayerCurrent fade_layer_current;
extern void scene_light_set_colour(u32 mask, float r, float g, float b);
extern void scene_light_set_directional(u32 mask, float x, float y, float z, float r, float g, float b);

extern char map_cell_loader_format[], map_cell_grid_format[], world_cell_path_suffix[], route_label_entries[];
extern char resource_slot_load_model_format[];
extern float lbl_8034915C;
extern u8 bridge_ship_records[];
extern s8 script_byte_variables[];
extern float ship_initial_floor_samples[];
extern u16 worldmap_camera_view_steps[];
extern s32 worldmap_view_angle_offsets[];
extern unsigned char default_image[];

typedef struct Ship {
    float reach;
    u32 pass;
    s16 sound, variant;
    s32 id;
    u32 names[4];
} Ship;
_Static_assert(sizeof(Ship) == 0x20, "a ship record");

/* An order of the script's to an actor (actor_message_table: which routine an order has is on the disc): done. */
extern u32 actor_message_table[];
extern int actor_script_state_copy_create();
extern int script_cmd_nop(void); /* the order that does nothing */

void harness_world_data(void) {
    static char name[] = "Yafutoma";
    int i;
    for (i = 0; i < 0x2E; i++) {
        if (actor_message_table[2 * i] == 0) {
            actor_message_table[2 * i] = GUEST((void *)script_cmd_nop);
            actor_message_table[2 * i + 1] = 1;
        }
    }
    /* 2 (script_slot_object_post) takes an actor over: the copy of it that a script moves */
    actor_message_table[2 * 2] = GUEST((void *)actor_script_state_copy_create);
    strcpy(map_cell_loader_format, "%s%s.mld");
    strcpy(map_cell_grid_format, "fiel%d%da"); /* docs/game/world-map.md: fiel<row><column><version>.mld */
    strcpy(world_cell_path_suffix, "fielsky");
    lbl_8034915C = 1.0f; /* how many cells away is still near: the eight around */
    strcpy(resource_slot_load_model_format, "/harness/stsicon.mld"); /* the panels beside the picture: any model */
    for (i = 0; i < 17; i++) {
        Ship *ship = (Ship *)bridge_ship_records + i;
        ship->reach = i < 4 ? 3.0f : 4.0f; /* world-map.md: 3 a frame for classes 0 to 3, 4 for the rest */
        ship->pass = i >= 10 ? 0x3F : 0;
        ship->sound = -1;
        ship->variant = 5;
    }
    for (i = 0; i < 9; i++) {
        worldmap_camera_view_steps[i] = (u16)(i == 4 ? 0xFC02 : 0xFF07); /* the start: view 2; no other */
    }
    worldmap_view_angle_offsets[2 * 2] = -0x500;
    worldmap_view_angle_offsets[2 * 2 + 1] = 0x8000; /* from behind: forward is +z at heading 0 */
    /* material.c's default picture (128 x 128 CMPR) is a table that turns a colour's bytes into a colour:
     * strips_direct_normal_packed_uv_28 sends (blue, green) and (red, alpha) as coordinates, and
     * tev_setup_dual_sample_lit adds the two samples, the second with its channels moved (blue to red, green to
     * alpha, red to both others). So its blue is u, its green is v, and its red is nothing. */
    for (i = 0; i < 0x400; i++) {
        int tile = i >> 2, bx = (tile & 15) * 2 + (i & 1), by = (tile >> 4) * 2 + ((i >> 1) & 1);
        u32 high = (u32)((2 * by + 1) << 5 | bx), low = (u32)((2 * by) << 5 | bx);
        unsigned char *block = default_image + 8 * i;
        block[0] = (unsigned char)(high >> 8);
        block[1] = (unsigned char)high;
        block[2] = (unsigned char)(low >> 8);
        block[3] = (unsigned char)low;
        block[4] = 0x55;
        block[5] = 0xFF;
        block[6] = 0xAA;
        block[7] = 0x00;
    }
    route_label_entries[0] = 1;
    *(char **)(route_label_entries + 8) = name;
    *(s32 *)(route_label_entries + 16) = 4035;
    *(s32 *)(route_label_entries + 20) = 0xD80; /* the flag that says its name is known; the script sets it */
    *(float *)(route_label_entries + 24) = 110.0f;
}

void harness_world_enter(void) {
    script_byte_variables[6] = 10;       /* the Delphinus's first class that may fly above the clouds */
    if (getenv("AFTERBATTLE") != NULL) { /* what a battle beside the island leaves (field_runtime.c) */
        extern s32 saved_pose_valid[2], saved_pose_values[6];
        extern f32 saved_pose_coords[6];
        saved_pose_valid[1] = 1;
        saved_pose_coords[3] = -5030.0f, saved_pose_coords[4] = 247.0f, saved_pose_coords[5] = 880.0f;
        saved_pose_values[4] = 32768;
        { /* its results want the disc: the other way to the same loading */
            extern s32 world_map_warp_pending;
            extern f32 world_map_warp_position[3];
            world_map_warp_pending = 1;
            world_map_warp_position[0] = -5030.0f, world_map_warp_position[2] = 880.0f;
        }
    }
}

/* Each frame: what fldColorsky does on the disc, by docs/game/world-map.md: fog in the sky's colour, 420 to 1280. */
void harness_world_frame(void) {
    fade_layer_current.start = 0.0f;
    fade_layer_current.end = 1.0f;
    fade_layer_current.height = -420.0f;
    fade_layer_current.width = -1280.0f;
    fade_layer_current.color = 0xFFBCD3F1;
    /* And fldLightch: an ambient tint, and the one light, from high up, travelling to the south and the west. */
    scene_light_set_colour(0x7FFFFFFF, 0.55f, 0.57f, 0.62f);
    scene_light_set_directional(0x7FFFFFFF, 0.45f, -0.70f, -0.55f, 0.66f, 0.62f, 0.55f);
}

/* --- a script of the harness's own, compiled as --field-scripts would */
#include "field_api_generated.h"
#define DECLARE(handler, lua, layout, types, special) extern void handler(void);
SKIES_FIELD_API(DECLARE)
#undef DECLARE
typedef struct ApiRow {
    void (*handler)(void);
    const char *lua, *layout, *types;
    int special;
} ApiRow;
static const ApiRow api_rows[] = {
#define ROW(handler, lua, layout, types, special) {handler, lua, layout, types, special},
    SKIES_FIELD_API(ROW)
#undef ROW
};
extern const void *skies_script_descriptor(unsigned op);
extern struct {
    s32 flags;
    u16 kind;
    u16 pad;
    int (*handler)();
} script_opcode_table[];

int harness_compile(const char *in, const char *out_path) {
    static FsTable table;
    static char source[65536];
    char error[700] = "";
    FsStrings strings = {0};
    FsMessages messages = {0};
    FsBuffer out = {0};
    FILE *f = fopen(in, "rb");
    size_t n = f != NULL ? fread(source, 1, sizeof(source) - 1, f) : 0;
    unsigned op, i;
    fclose(f);
    for (op = 0; op < FS_OPCODES; op++) {
        for (i = 0; i < sizeof(api_rows) / sizeof(api_rows[0]); i++) {
            if ((void *)api_rows[i].handler == *(void **)((u8 *)skies_script_descriptor(op) + 8)) {
                table.op[op].name = api_rows[i].lua;
                table.op[op].layout = api_rows[i].layout;
                table.op[op].types = api_rows[i].types;
                table.op[op].special = api_rows[i].special;
                break;
            }
        }
    }
    if (!fs_compile(&table, &strings, &messages, source, n, "me099k", &out, error, sizeof(error))) {
        fprintf(stderr, "%s: %s\n", in, error);
        return 2;
    }
    f = fopen(out_path, "wb");
    fwrite(out.data, 1, out.length, f);
    fclose(f);
    fprintf(stderr, "%s: %u bytes\n", out_path, (unsigned)out.length);
    return 0;
}

/* The altitude and camera panels are the disc's pictures; the harness has none (bench.py wraps this). */
void __wrap_sailing_panels_create_for_ship(int above) {
    (void)above;
}
