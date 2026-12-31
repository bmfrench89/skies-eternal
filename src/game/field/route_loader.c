/*
 * route_loader: route ids, the route task loader and the route gates.
 */

#include "guest.h"
#include "field_actor.h"
#include "look_hooks.h"

typedef float f32;

typedef signed char s8;
typedef unsigned char u8;
typedef unsigned int u32;
typedef signed int s32;
typedef signed short s16;
typedef unsigned short u16;

typedef struct RoutePayload {
    u8 pad_00[0x1C];
    u32 value_1C;
    u32 value_20;
} RoutePayload;

typedef struct RouteRecord {
    u8 pad_00[0x08];
    u32 packed_08;
    unsigned int payload_0C /* guest address: RoutePayload * */;
} RouteRecord;

typedef struct Record { u32 field_0; u32 field_4; u32 field_8; } Record;

typedef struct GateRecordForObjectRecord GateRecordForObjectRecord;

typedef struct GateRecordForObjectController {
    char pad_00[0x04];
    u32 value_04;
} GateRecordForObjectController;

typedef struct RouteLoaderNextStateLookup {
    u8 pad_00[0x24];
    u32 id_24;
} RouteLoaderNextStateLookup;

typedef struct RouteLoaderNextStateController {
    u8 pad_00[0x10];
    GuestPtr lookup_10;
} RouteLoaderNextStateController;

typedef struct RouteLoaderNextStatePayload {
    s32 mode_00;
} RouteLoaderNextStatePayload;

typedef struct RouteLoaderNextStateRecord {
    u8 pad_00[0x08];
    u32 packed_08;
    GuestPtr payload_0C;
} RouteLoaderNextStateRecord;

typedef struct Payload {
    s32 mode;
} Payload;

typedef struct Request {
    s8 status;
    u8 first;
    u8 second;
    u8 pad3;
    s32 epoch;
} Request;

typedef struct Resource {
    u32 count;
} Resource;

typedef struct RouteLoaderMachineRecord {
    u32 kind;
    u32 id;
    u32 value;
    GuestPtr payload;
} RouteLoaderMachineRecord;

typedef struct Lookup {
    u8 pad0[0x24];
    u32 id;
} Lookup;

typedef struct Controller {
    u8 pad0[0x10];
    GuestPtr data;
} Controller;

typedef struct Route {
    u8 pad0[0x1c];
    float progress;
    u8 pad20[0x148];
    s16 state;
    u8 pad16a[0x5e];
    GuestPtr controller;
    u8 pad1cc[0x20];
    u8 flag;
    u8 first;
    u8 second;
    u8 pad1ef[0x4d];
    GuestPtr request;
    u8 pad240[0x10];
    float delta;
    u8 pad254[8];
    GuestPtr pending;
    GuestPtr resource;
    GuestPtr list;
    GuestPtr payload;
} Route;

typedef struct Task {
    u8 pad0[0x24];
    Route *route;
} Task;

typedef struct NameContext {
    s32 number;
    u32 pad4;
    s8 letter;
} NameContext;

typedef struct RouteLoaderTaskControllerData {
    u8 pad_00[0x24];
    u32 value_24;
} RouteLoaderTaskControllerData;

typedef struct RouteLoaderTaskController {
    u8 pad_00[0x10];
    unsigned int data_10 /* guest address: RouteLoaderTaskControllerData * */;
} RouteLoaderTaskController;

typedef struct RouteLoaderTaskRoute {
    u8 pad_00[0x168];
    short state_168;
    u8 pad_16A[0x1C8 - 0x16A];
    unsigned int controller_1C8 /* guest address: RouteLoaderTaskController * */;
    u8 pad_1CC[0x1EC - 0x1CC];
    u8 value_1EC;
    u8 value_1ED;
    signed char value_1EE;
    u8 pad_1EF[0x23C - 0x1EF];
    unsigned int value_23C /* guest address: void * */;
    u8 pad_240[0x25C - 0x240];
    unsigned int value_25C /* guest address: void * */;
    unsigned int value_260 /* guest address: void * */;
    unsigned int value_264 /* guest address: void ** */;
    unsigned int value_268 /* guest address: void * */;
} RouteLoaderTaskRoute;

typedef struct RouteLoaderTaskTask {
    u8 pad_00[0x19];
    u8 state_19;
    u8 pad_1A[0x24 - 0x1A];
    RouteLoaderTaskRoute *route_24;
} RouteLoaderTaskTask;

typedef struct RouteGateTaskContext {
    u8 bytes_00[0x28];
} RouteGateTaskContext;

typedef struct RouteGateTaskResource {
    u8 pad_00[4];
    u32 data_04;
} RouteGateTaskResource;

typedef struct RouteGateTaskController {
    u8 pad_00[4];
    u32 id_04;
    u8 pad_08[8];
    GuestPtr data_10;
} RouteGateTaskController;

typedef struct RouteGateTaskRecord {
    u8 pad_00[8];
    GuestPtr link_08;
    s32 busy_0C;
} RouteGateTaskRecord;

typedef struct RouteGateTaskRoute {
    u8 pad_000[0x1C];
    f32 progress_1C;
    u8 pad_020[0x54];
    s16 mode_74;
    u8 pad_076[0x8A];
    GuestPtr resource_100;
    u8 pad_104[0x7C];
    s32 timer_180;
    u8 pad_184[0x38];
    GuestPtr callback_1BC;
    u8 pad_1C0[8];
    GuestPtr controller_1C8;
    u8 pad_1CC[0x20];
    s8 enabled_1EC;
    s8 threshold_1ED;
    s8 target_1EE;
    u8 pad_1EF[0x4D];
    GuestPtr link_23C;
    u8 pad_240[0x10];
    f32 step_250;
} RouteGateTaskRoute;

typedef struct RouteGateTaskTask {
    u8 pad_00[0x19];
    u8 state_19;
    u8 pad_1A[6];
    f32 value_20;
    RouteGateTaskRoute *route_24;
} RouteGateTaskTask;

typedef void (*RouteGateTaskHandler)(RouteGateTaskRoute *route);

typedef s32 (*RouteGateTaskQuery)(RouteGateTaskRoute *route);

typedef struct RouteGateTaskCallbacks {
    RouteGateTaskHandler init_00;
    RouteGateTaskHandler arrive_04;
    RouteGateTaskHandler start_08;
    RouteGateTaskHandler finish_0C;
    RouteGateTaskHandler leave_10;
    RouteGateTaskQuery ready_14;
} RouteGateTaskCallbacks;

typedef struct {
    u8 pad[0x198];
    u32 field_198;
} WordPredicateRecord;

typedef struct {
    char pad[0x18c];
    f32 field_18c;
    f32 field_190;
    char pad_194[0x4];
    u32 field_198;
} FloatResetRecord;

typedef struct {
    char pad[0x4];
    u32 field_4;
} InnerRecord;

typedef struct {
    char pad[0xe8];
    unsigned int field_e8 /* guest address: InnerRecord * */;
    char pad_ec[0xa0];
    f32 field_18c;
    f32 field_190;
    char pad_194[0x4];
    u32 field_198;
} GateCallbackStartRecord;

typedef struct {
    char pad[0x8];
    u32 field_8;
} GateCallbackInitNested;

typedef struct {
    char pad[0x1c];
    unsigned int field_1c /* guest address: GateCallbackInitNested * */;
} GateCallbackInitParent;

typedef struct DoorTurnStepItem {
    char pad_00[0x54];
    f32 offset_54;
} DoorTurnStepItem;

typedef struct DoorTurnStepObject {
    char pad_00[0x48];
    s32 y_48;
    char pad_4C[0xC8];
    s32 target_114;
    char pad_118[0x4C];
    f32 rate_164;
    char pad_168[0x60];
    unsigned int item_1C8 /* guest address: DoorTurnStepItem * */;
    char pad_1CC[0x88];
    f32 goal_254;
} DoorTurnStepObject;

typedef struct {
    char pad[0x54];
    f32 field_54;
} RouteGateLeaveCallbackController;

typedef struct {
    char pad_00[0x48];
    s32 field_48;
    char pad_4c[0xc8];
    s32 field_114;
    char pad_118[0x4c];
    f32 field_164;
    char pad_168[0x60];
    unsigned int field_1c8 /* guest address: RouteGateLeaveCallbackController * */;
    char pad_1cc[0x88];
    f32 field_254;
} RouteGateLeaveCallbackRecord;

typedef struct {
    char pad[0x28];
    u32 field_28;
} DoorTurnBeginReturnInner;

typedef struct {
    char pad[0x10];
    unsigned int field_10 /* guest address: DoorTurnBeginReturnInner * */;
} DoorTurnBeginReturnParent;

typedef struct {
    char pad[0x114];
    s32 field_114;
    char pad_118[0x4c];
    f32 field_164;
    char pad_168[0x60];
    unsigned int field_1c8 /* guest address: DoorTurnBeginReturnParent * */;
    char pad_1cc[0x88];
    f32 field_254;
} DoorTurnBeginReturnRecord;

typedef struct RouteGateStartCallbackNested {
    char pad[0x2c];
    s32 field_2c;
} RouteGateStartCallbackNested;

typedef struct {
    char pad_00[0x48];
    s32 field_48;
    char pad_4c[0xc8];
    s32 field_114;
    char pad_118[0xb0];
    unsigned int field_1c8 /* guest address: RouteGateLeaveCallbackController * */;
} RouteGateStartCallbackRecord;

typedef struct DoorTurnBeginOpenRecord {
    char pad_00[0x28];
    u32 duration_28;
    s32 offset_2C;
} DoorTurnBeginOpenRecord;

typedef struct DoorTurnBeginOpenItem {
    char pad_00[0x10];
    unsigned int record_10 /* guest address: DoorTurnBeginOpenRecord * */;
} DoorTurnBeginOpenItem;

typedef struct DoorTurnBeginOpenObject {
    char pad_00[0x164];
    f32 rate_164;
    char pad_168[0x60];
    unsigned int item_1C8 /* guest address: DoorTurnBeginOpenItem * */;
    char pad_1CC[0x88];
    f32 target_254;
} DoorTurnBeginOpenObject;

typedef struct ClearTarget {
    char pad0[0x110];
    int field_110;
    int field_114;
    int field_118;
} ClearTarget;

typedef struct {
    char pad_00[0x4];
    u32 field_04;
} RouteThresholdCompareOwnController;

typedef struct Values { int count; int values[1]; } Values;

typedef struct GateThresholdTaskController { u32 unknown; u32 id; u8 unknown08[8]; unsigned int values /* guest address: Values * */; } GateThresholdTaskController;

typedef struct Model { u32 unknown; unsigned int data /* guest address: void * */; } Model;

typedef struct GateThresholdTaskTask { u8 unknown[0x19]; u8 state; u8 unknown1A[6]; float time; FieldActor *route; } GateThresholdTaskTask;

typedef struct Context { u32 words[10]; } Context;

_Static_assert(__builtin_offsetof(RouteLoaderNextStateController, lookup_10) == 0x010, "record parameter list is retail +0x10");
_Static_assert(sizeof(RouteLoaderNextStateRecord) == 0x10, "a queue record is 0x10 bytes");
_Static_assert(sizeof(RouteLoaderMachineRecord) == 0x10, "a queue record is 0x10 bytes");
_Static_assert(__builtin_offsetof(Controller, data) == 0x010, "record parameter list is retail +0x10");
_Static_assert(__builtin_offsetof(Route, state) == 0x168, "actor +0x168 keeps its retail offset");
_Static_assert(__builtin_offsetof(Route, controller) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(Route, flag) == 0x1EC, "actor +0x1EC keeps its retail offset");
_Static_assert(__builtin_offsetof(Route, request) == 0x23C, "actor fade request slot is retail +0x23C");
_Static_assert(__builtin_offsetof(Route, delta) == 0x250, "actor +0x250 keeps its retail offset");
_Static_assert(__builtin_offsetof(Route, pending) == 0x25C, "actor allocation slot is retail +0x25C");
_Static_assert(__builtin_offsetof(Route, resource) == 0x260, "actor allocation slot is retail +0x260");
_Static_assert(__builtin_offsetof(Route, list) == 0x264, "actor allocation slot is retail +0x264");
_Static_assert(__builtin_offsetof(Route, payload) == 0x268, "actor allocation slot is retail +0x268");
_Static_assert(sizeof(Route) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(Task, route) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(sizeof(RouteGateTaskResource) == 8, "texture lists are 8 bytes");
_Static_assert(__builtin_offsetof(RouteGateTaskController, data_10) == 0x010, "record parameter list is retail +0x10");
_Static_assert(sizeof(RouteGateTaskRecord) == 0x10, "a queue record is 0x10 bytes");
_Static_assert(__builtin_offsetof(RouteGateTaskRoute, mode_74) == 0x074, "actor +0x74 keeps its retail offset");
_Static_assert(__builtin_offsetof(RouteGateTaskRoute, resource_100) == 0x100, "actor texture list slot is retail +0x100");
_Static_assert(__builtin_offsetof(RouteGateTaskRoute, timer_180) == 0x180, "actor +0x180 keeps its retail offset");
_Static_assert(__builtin_offsetof(RouteGateTaskRoute, callback_1BC) == 0x1BC, "actor descriptor slot is retail +0x1BC");
_Static_assert(__builtin_offsetof(RouteGateTaskRoute, controller_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(RouteGateTaskRoute, enabled_1EC) == 0x1EC, "actor +0x1EC keeps its retail offset");
_Static_assert(__builtin_offsetof(RouteGateTaskRoute, link_23C) == 0x23C, "actor request slot is retail +0x23C");
_Static_assert(__builtin_offsetof(RouteGateTaskRoute, step_250) == 0x250, "actor +0x250 keeps its retail offset");
_Static_assert(sizeof(RouteGateTaskRoute) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(RouteGateTaskTask, state_19) == 0x19, "task state is +0x19 (task.h)");
_Static_assert(__builtin_offsetof(RouteGateTaskTask, value_20) == 0x20, "task priority is +0x20 (task.h)");
_Static_assert(__builtin_offsetof(RouteGateTaskTask, route_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");

extern unsigned char housein1_gate_name[];
extern unsigned char housein2_gate_name[];
extern s8 route_file_suffix_letters[];
extern char route_file_name_format[];
extern NameContext party_route;
extern char *field_directory;
extern s32 main_frame_count;
extern f32 lbl_80349698;

extern GateRecordForObjectRecord *field_record_find_lowest(int kind, int id);
extern RouteLoaderMachineRecord *field_record_find_matching(int (*predicate)(const RouteLoaderMachineRecord *, const RouteLoaderMachineRecord *), void *key);
extern int field_record_remove(u32 kind, u32 id, u32 value);
extern int field_message_post(u32 field0, u32 field4, u32 field8, u32 fieldC);
extern void route_task_release(RouteLoaderTaskTask *task);
extern void *route_script_spawn_new(void *allocator, s32 selector, Resource *table);
extern void route_file_drop_node(int id, void *target);
extern int light_area_file_register(int id, void *value);
extern void object_param_block_set_defaults(s32 mode, RouteGateTaskRoute *route);
extern void menu_release_route_task(void *task);
extern f32 route_table_value_fraction_twin(FieldActor *route, int index);
extern void collision_callback_id_is_one(void);
extern int route_entry_condition_mode(FieldActor *);
extern int controller_table_has_index(FieldActor *route, int value);
extern s32 route_parameter_count_at_least(FieldActor *root, u32 threshold);
extern int route_has_controller(FieldActor *object);
extern f32 fade_value_add_clamped(f32 value, f32 delta);
extern void draw_context_copy_current(RouteGateTaskContext *context);
extern void draw_context_pop(s32 mode);
extern s32 draw_context_push(RouteGateTaskContext *context);
extern Resource *model_load_take_background(void *handle);
extern s32 model_load_background_status(void *handle);
extern s32 model_load_background_flag(void);
extern void model_load_cancel_background(void *handle);
extern void *model_load_start_background(void *owner, char *name);
extern void arena_free_list0(void *value);
extern void arena_free_list0_clone(void *value);
extern void *arena_allocate_list0(u32 size);
extern void route_object_draw_with_textures(RouteGateTaskRoute *route);
extern void collision_list_unlink(GuestPtr *callback);
extern void collision_sorted_node_insert(GuestPtr *callback);
extern s16 ground_links_wire(s32 pool, void *block);
/* skies: --map-objects (src/features/mapobjects/map_hook.c) */
extern void skies_map_objects_publish(void *file);
extern void skies_map_objects_release(void *file);
extern s16 collision_pool_release(u16 selector);
extern void texture_cache_release_archive(void *resource, s32 value);
extern int texture_cache_release_list(Model *,int);
extern int texture_cache_register_list(Model *);
extern int fn_8025CB24(char *destination, const char *format, ...);

int unit_value_step_to_end(f32 *value, f32 delta);
void gate_record_decode(RouteRecord *record, s8 *enabled, s8 *value, s8 *secondary_value);
int gate_records_same_group_other_id(const Record *first, const Record *second);
int gate_records_same(const Record *first, const Record *second);
GateRecordForObjectRecord *gate_record_for_object(FieldActor *object);
int gate_id_block(u32 gate_id);
int route_id_tens_digit(u32 route_id);
int gate_id_hundreds(u32 gate_id);
u16 route_loader_next_state(FieldActor *root);
void route_loader_machine(Task *task);
void route_loader_task(RouteLoaderTaskTask *task);
void route_gate_task(void *id, RouteGateTaskCallbacks *callbacks);
u32 route_gate_ready_callback(WordPredicateRecord *route);
void route_gate_leave_slot4(FloatResetRecord *route);
void gate_callback_finish(FieldActor *route);
void gate_callback_start(GateCallbackStartRecord *route);
void gate_callback_arrive(FieldActor *route);
void gate_callback_init(FieldActor *route);
void housein2_handler_task(void *task);
s32 door_turn_step(DoorTurnStepObject *object);
void route_gate_leave_callback(RouteGateLeaveCallbackRecord *route);
void door_turn_begin_return(DoorTurnBeginReturnRecord *route);
void route_gate_start_callback(RouteGateStartCallbackRecord *route);
void door_turn_begin_open(DoorTurnBeginOpenObject *object);
void route_gate_init_callback(ClearTarget *target);
void housein1_handler_task(void *task);
int route_threshold_compare(int mode, int value, int threshold);
int route_threshold_compare_own(FieldActor *route, int threshold);
int route_gate_id_valid(u32 value);
void gate_threshold_task(GateThresholdTaskTask *task);

/* --- 0x800DE228: step a value and report when it reaches its end --- */

/*
 * unit_value_step_to_end: step a value and report when it reaches its end.
 *
 * Game: adds the delta, clamped; reports 1 when the delta is zero or the value has reached the low
 *   end (falling) or the high end (rising).
 * In: the value, the delta.
 * Out: 1 at the end.
 * Side effects: writes the value.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
int unit_value_step_to_end(f32 *value, f32 delta) {
    int result = 1;
    f32 next;

    if (value != 0) {
        result = 0;
        next = fade_value_add_clamped(*value, delta);

        if (lbl_80349698 == delta) {
            result = 1;
            goto writeback;
        }
        if (delta < lbl_80349698) {
            if (next <= -1.0f) {
                next = -1.0f;
                result = 1;
                goto writeback;
            }
        }
        if (delta > *(f32 *)((char *)&lbl_80349698)) {
            f32 positive_limit;

            positive_limit = *(f32 *)((char *)&lbl_80349698);
            if (next >= positive_limit) {
                next = positive_limit;
                result = 1;
            }
        }
writeback:
        *value = next;
    }

    return result;
}

/* --- 0x800DE2E4: read a gate record's three settings --- */

/*
 * gate_record_decode: read a gate record's three settings.
 *
 * Game: by the record type (upper half of word 2): 0 enabled, 1 disabled, 4 enabled without the
 *   second value; the values are payload bytes +0x1C and +0x20.
 * In: record, three outputs.
 * Out: none.
 * Side effects: writes the outputs.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void gate_record_decode(RouteRecord *record, s8 *enabled, s8 *value,
                 s8 *secondary_value) {
    RoutePayload *payload;
    u32 type;

    if (record == 0) {
        return;
    }
    if (enabled == 0) {
        return;
    }
    if (value == 0) {
        return;
    }
    if (secondary_value == 0) {
        return;
    }

    payload = ((RoutePayload *)skies_host_address(record->payload_0C));
    type = record->packed_08 >> 16;
    if (payload == 0) {
        return;
    }

    switch (type) {
    case 0:
        *enabled = 1;
        *value = payload->value_1C;
        *secondary_value = payload->value_20;
        break;
    case 1:
        *enabled = 0;
        *value = payload->value_1C;
        *secondary_value = payload->value_20;
        break;
    case 4:
        *enabled = 1;
        *value = payload->value_1C;
        *secondary_value = -1;
        break;
    }
}

/* --- 0x800DE390: two records of one kind and type with different ids --- */

/*
 * gate_records_same_group_other_id: two records of one kind and type with different ids.
 *
 * Game: compares word 0 and the upper half of word 2, and requires word 1 to differ.
 * In: two records.
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
int gate_records_same_group_other_id(const Record *first, const Record *second)
{
    int result = 0;
    if (first != 0 && second != 0 &&
        first->field_0 == second->field_0 &&
        first->field_4 != second->field_4 &&
        (first->field_8 >> 16) == (second->field_8 >> 16)) {
        result = 1;
    }
    return result;
}

/* --- 0x800DE3E8: two records of one kind, id and type --- */

/*
 * gate_records_same: two records of one kind, id and type.
 *
 * Game: compares word 0, word 1 and the upper half of word 2.
 * In: two records.
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
int gate_records_same(const Record *first, const Record *second)
{
    int result = 0;
    if (first != 0 && second != 0 &&
        first->field_0 == second->field_0 &&
        first->field_4 == second->field_4 &&
        (first->field_8 >> 16) == (second->field_8 >> 16)) {
        result = 1;
    }
    return result;
}

/* --- 0x800DE440: find the gate record for an object's id --- */

/*
 * gate_record_for_object: find the gate record for an object's id.
 *
 * Game: for ids 20000 to 28598 takes the hundreds field within its block and looks up the kind 7
 *   record with it.
 * In: the object.
 * Out: the record or 0.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
GateRecordForObjectRecord *gate_record_for_object(FieldActor *object) {
    int id;
    GateRecordForObjectRecord *result;
    int in_range;
    u32 value;

    result = 0;
    id = 0;
    if (route_has_controller(object) != 0) {
        id = 0;
        value = ((GateRecordForObjectController *)skies_host_address(object->input))->value_04;
        if (value >= 0x4E20U && value < 0x6FB7U) {
            id = 1;
        }
    }
    if (id != 0) {
        id = -1;
        if (route_has_controller(object) != 0) {
            id = -1;
            in_range = 0;
            value = ((GateRecordForObjectController *)skies_host_address(object->input))->value_04;
            if (value >= 0x4E20U && value < 0x6FB7U) {
                in_range = 1;
            }
            if (in_range != 0) {
                if (value < 0x59D8U) {
                    value -= 0x4E20U;
                } else if (value < 0x6590U) {
                    value -= 0x59D8U;
                } else {
                    value -= 0x6590U;
                }
                id = (value % 10000U) / 100U;
            }
        }

        result = field_record_find_lowest(7, id);
    }
    return result;
}

/* --- 0x800DE554: which block a gate id is in --- */

/*
 * gate_id_block: which block a gate id is in.
 *
 * Game: 0 for 20000 to 22999, 1 for 23000 to 28598, else -1.
 * In: the id.
 * Out: the block.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
int gate_id_block(u32 gate_id) {
    int result = -1;
    int in_range = 0;

    if (gate_id >= 0x4E20 && gate_id < 0x6FB7) {
        in_range = 1;
    }

    if (in_range != 0) {
        result = gate_id >= 0x59D8;
    }

    return result;
}

/* --- 0x800DE598: returns the tens digit of a route id in [20000, 28599), else -1 --- */

/* Returns the tens digit of a route id in [20000, 28599), else -1. */
int route_id_tens_digit(u32 route_id) {
    int in_range;
    int result;

    result = -1;
    in_range = 0;

    if (route_id >= 0x4E20 && route_id < 0x6FB7) {
        in_range = 1;
    }

    if (in_range != 0) {
        result = (route_id % 100) / 10;
    }

    return result;
}

/* --- 0x800DE5EC: hundreds field of a gate id within its block --- */

/* Returns the hundreds field of a route id in [20000, 28599) after
 * subtracting its block base (20000, 23000 or 26000), else -1. */
/*
 * gate_id_hundreds: hundreds field of a gate id within its block.
 *
 * Game: subtracts the block base (20000, 23000 or 26000) and returns (id % 10000) / 100; -1
 *   outside 20000 to 28598.
 * In: the id.
 * Out: the field.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
int gate_id_hundreds(u32 gate_id) {
    int in_range;
    int result;

    result = -1;
    in_range = 0;

    if (gate_id >= 0x4E20 && gate_id < 0x6FB7) {
        in_range = 1;
    }

    if (in_range != 0) {
        u32 value;

        if (gate_id < 0x59D8) {
            value = gate_id - 0x4E20;
        } else if (gate_id < 0x6590) {
            value = gate_id - 0x59D8;
        } else {
            value = gate_id - 0x6590;
        }

        result = (value % 10000) / 100;
    }

    return result;
}

/* --- 0x800DE664: map the route's kind-7 record to the next loader state --- */

/*
 * Departure from the decomp: the field message queue field_message_queue keeps its retail 0x10-byte
 * records of four u32 words, so the posted object at +0x0C is a guest address
 * (guest.h), as script_command_post_object posts it, instead of a pointer that would make the
 * record 0x18 bytes on a 64-bit host. The route (the task's 0x270-byte actor
 * payload) keeps its retail layout, so its record (+0x1C8), +0x260/+0x264 and
 * attached object (+0x268) slots hold guest addresses too, as does the record's
 * parameter list (+0x10, model_data.h).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Returns 1 for a null route, otherwise starts from the route's +0x168 state. When
 * route_parameter_count_at_least(route, 9) holds it looks up the kind-7 record and, with an object,
 * switches on its status: 0 and 1 decode the values (gate_record_decode) and attach the
 * object (+0x268, state 1) for states 7 and 10; 2 attaches it while +0x260 is empty,
 * otherwise detaches it (state 2); the remaining statuses detach or decode as retail
 * does.
 */

static inline void route_loader_next_state_set_payload(FieldActor *root, RouteLoaderNextStatePayload *payload) {
    if (root != 0) {
        root->draw_268 = GUEST(payload);
        if (payload != 0) {
            payload->mode_00 = 1;
        }
    } else {
        if (root != 0) {
            root->draw_268 = 0;
        }
        if (payload != 0) {
            payload->mode_00 = 2;
        }
    }
}

static inline void route_loader_next_state_clear_payload(FieldActor *root, RouteLoaderNextStatePayload *payload) {
    if (root != 0) {
        root->draw_268 = 0;
    }
    if (payload != 0) {
        payload->mode_00 = 2;
    }
}

static inline void route_loader_next_state_update_values(FieldActor *root, RouteLoaderNextStateRecord *record) {
    if (root != 0) {
        if (record != 0) {
            gate_record_decode(record, &root->enabled_1EC_u8, &root->threshold_u8, &root->branch_u8);
        }
    }
}

/* Maps the route's kind-7 record (field_record_find_lowest) to the next state of the
 * route loader route_loader_machine, attaching or detaching the record payload at
 * +0x268 and decoding its values into +0x1EC..+0x1EE by record type. */
u16 route_loader_next_state(FieldActor *root) {
    u16 result = 1;
    RouteLoaderNextStateRecord *record;

    if (root != 0) {
        result = root->phase;
        record = 0;

        if (route_parameter_count_at_least(root, 9) != 0) {
            record = field_record_find_lowest(7, ((RouteLoaderNextStateLookup *)HOST(((RouteLoaderNextStateController *)HOST(root->input))->lookup_10))->id_24);
        }

        if (record != 0) {
            RouteLoaderNextStatePayload *payload = (RouteLoaderNextStatePayload *)HOST(record->payload_0C);
            u32 type = record->packed_08 >> 16;

            if (payload != 0) {
                switch (type) {
                case 0:
                    route_loader_next_state_update_values(root, record);
                    route_loader_next_state_set_payload(root, payload);
                    result = 7;
                    break;
                case 1:
                    route_loader_next_state_update_values(root, record);
                    route_loader_next_state_set_payload(root, payload);
                    result = 10;
                    break;
                case 2:
                    if (root->parent_payload_260 == 0) {
                        route_loader_next_state_set_payload(root, payload);
                        result = 2;
                    } else {
                        route_loader_next_state_clear_payload(root, payload);
                    }
                    break;
                case 3:
                    route_loader_next_state_clear_payload(root, payload);
                    if (root->parent_payload_260 == 0) {
                        result = 4;
                    }
                    break;
                case 4:
                    route_loader_next_state_clear_payload(root, payload);
                    route_loader_next_state_update_values(root, record);
                    break;
                case 5:
                    if (root->external_task_264 == 0) {
                        if (root->parent_payload_260 != 0) {
                            route_loader_next_state_set_payload(root, payload);
                            result = 6;
                        } else {
                            route_loader_next_state_clear_payload(root, payload);
                        }
                    } else {
                        route_loader_next_state_clear_payload(root, payload);
                    }
                    break;
                default:
                    route_loader_next_state_update_values(root, record);
                    break;
                }
            }
        }
    }

    return result;
}

/* --- 0x800DE9BC: route task loader state machine --- */

#define NULL ((void *)0)

#define LOOKUP(r) ((Lookup *)HOST(((Controller *)HOST((r)->controller))->data))

/*
 * Departure from the decomp: the
 * field message queue field_message_queue keeps its retail 0x10-byte records of four u32
 * words, so a kind-7 record's object at +0x0C is a guest address (guest.h), as
 * script_command_post_object posts it, and the fade request this unit posts as a kind-10 record's
 * +0x08 word, and later removes by that word through field_record_remove, is its guest
 * address instead of a host pointer truncated to u32 (route_gate_task reads it back).
 * The route (the task's 0x270-byte actor payload) keeps its retail layout, so its
 * record (+0x1C8), fade request (+0x23C), pending load task (+0x25C), loaded
 * resource (+0x260), entry list (+0x264) and attached object (+0x268) slots hold
 * guest addresses too, as does the record's parameter list (+0x10, model_data.h);
 * the task's slot 0 is at host +0x28 (task.h). The entry list keeps its host view
 * (host task pointers, as route_loader_task frees it), so it is allocated with host
 * pointer-sized entries instead of retail's 4 bytes.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * Returns without a task or route. It marks the kind-7/category-4 record's object
 * finished, then by state resolves resource conflicts, loads the route file, builds
 * the entry list and drives the fade request: it allocates the 8-byte request, posts
 * it as a kind-10 record (freeing it when the queue is full), polls its status
 * against the epoch, and removes and frees it when done.
 *
 * The port's addition (decision 0026, docs/map-objects.md): with --map-objects, the
 * route file it takes from the background load (a room a house loads, such as the
 * Lower City inn's a005ba) goes to skies_map_objects_publish before ground_links_wire
 * and the entry list walk its records, and skies_map_objects_release frees an edited
 * list's block with the file. Without the option nothing changes.
 */

/* Common 16-byte table record; search keys initialise only the first three words. */

static inline RouteLoaderMachineRecord *lookup(Route *r, u32 category,
                             int (*predicate)(const RouteLoaderMachineRecord *, const RouteLoaderMachineRecord *)) {
    RouteLoaderMachineRecord *found = NULL;
    RouteLoaderMachineRecord key;

    if (route_parameter_count_at_least(r, 9)) {
        u32 id = LOOKUP(r)->id;
        key.kind = 7;
        key.id = id;
        key.value = category << 16;
        found = field_record_find_matching(predicate, &key);
    }
    return found;
}

static inline RouteLoaderMachineRecord *search(int (*predicate)(const RouteLoaderMachineRecord *, const RouteLoaderMachineRecord *), u32 id,
                             u32 category) {
    RouteLoaderMachineRecord key;

    key.kind = 7;
    key.id = id;
    key.value = category << 16;
    return field_record_find_matching(predicate, &key);
}

static inline RouteLoaderMachineRecord *find_record(Route *r, u32 category) {
    RouteLoaderMachineRecord *found = NULL;

    if (route_parameter_count_at_least(r, 9)) {
        found = search(gate_records_same, LOOKUP(r)->id, category);
    }
    return found;
}

static inline void mark_record(Route *r, u32 category) {
    if (r) {
        RouteLoaderMachineRecord *rec = find_record(r, category);
        if (rec && rec->payload) {
            ((Payload *)HOST(rec->payload))->mode = 2;
        }
    }
}

static inline int conflict(Route *r) {
    int found = 0;

    if (lookup(r, 0, gate_records_same_group_other_id) || lookup(r, 2, gate_records_same_group_other_id) ||
        lookup(r, 3, gate_records_same_group_other_id)) {
        found = 1;
    }
    return found;
}

static inline void clear_payload(Route *r, Payload *payload) {
    if (r) {
        r->payload = 0;
    }
    if (payload) {
        payload->mode = 2;
    }
}

static inline void release_payload(Route *r) {
    if (r) {
        Payload *payload = (Payload *)HOST(r->payload);
        clear_payload(r, payload);
    }
}

static inline void destroy_list(void **list) {
    if (list) {
        int i;
        for (i = 0; list[i]; i++) {
            menu_release_route_task(list[i]);
        }
        arena_free_list0(list);
    }
}

static inline void release_list(Route *r) {
    if (r && r->list) {
        destroy_list((void **)HOST(r->list));
        r->list = 0;
    }
}

static inline s32 resource_id(Route *r) {
    u32 count = 0;

    if (route_parameter_count_at_least(r, 9)) {
        count = LOOKUP(r)->id + 1U;
    }
    return (s32)count;
}

static inline void release_resource(Route *r) {
    if (r) {
        s32 count;

        release_list(r);
        count = resource_id(r);
        if (count > 0) {
            collision_pool_release((u16)count);
        }
        if (r->resource) {
            route_file_drop_node(-1, HOST(r->resource));
            texture_cache_release_archive(HOST(r->resource), 0);
            arena_free_list0_clone(HOST(r->resource));
            skies_map_objects_release(HOST(r->resource)); /* skies: --map-objects, the edited records' block */
            r->resource = 0;
        }
    }
}

static inline int finish_pending(Route *r) {
    int complete = 1;

    if (r && r->pending) {
        complete = 0;
        if (model_load_background_status(HOST(r->pending))) {
            r->resource = GUEST(model_load_take_background(HOST(r->pending)));
            /* skies: --map-objects, before ground_links_wire and the route's spawns walk the records */
            skies_map_objects_publish(HOST(r->resource));
            r->pending = 0;
            complete = 1;
        }
    }
    return complete;
}

static inline s32 filename_suffix(u32 id) {
    if ((s32)id < 0 || id >= 27) {
        return 0;
    }
    return route_file_suffix_letters[id];
}

static inline char *format_name(char *buffer, u32 id, s32 number, s32 letter) {
    char *name = buffer;

    if (buffer != NULL) {
        s8 suffix = filename_suffix(id);
        if (!suffix) {
            name = NULL;
        } else {
            fn_8025CB24(buffer, route_file_name_format, field_directory, number, letter, suffix);
        }
    }
    return name;
}

static inline char *route_name(Route *r, char *buffer) {
    char *name = NULL;

    if (route_parameter_count_at_least(r, 9)) {
        if (buffer != NULL) {
            u32 id = LOOKUP(r)->id;
            s8 letter = party_route.letter;
            s32 number = party_route.number;
            name = format_name(buffer, id, number, letter);
        }
    }
    return name;
}

static inline int start_pending(Task *task) {
    Route *r;
    int success = 1;
    char filename[64];

    if (task) {
        r = task->route;
        if (r) {
            char *name = route_name(r, filename);
            if (name) {
                success = 0;
                if (!model_load_background_flag()) {
                    r->pending = GUEST(model_load_start_background(task, filename));
                    if (r->pending) {
                        success = 1;
                    }
                }
            }
        }
    }
    return success;
}

static inline void **build_resource_list(Task *task, Resource *resource) {
    u32 index;
    void **list = NULL;

    if (resource) {
        if (resource->count) {
            list = arena_allocate_list0((resource->count + 1U) * (u32)sizeof(void *));
        }
        if (list) {
            for (index = 0; index < resource->count; index++) {
                list[index] = route_script_spawn_new(task, index, resource);
                if (!list[index]) {
                    break;
                }
            }
            list[index] = NULL;
        }
    }
    return list;
}

static inline void create_list(Task *task, Route *r) {
    if (r && r->resource && !r->list) {
        r->list = GUEST(build_resource_list(task, (Resource *)HOST(r->resource)));
    }
}

static inline u16 refresh_state(Route *r) {
    u16 next = 1;

    if (r) {
        next = route_loader_next_state(r);
        switch (next) {
        case 10:
            release_payload(r);
            next = 1;
            break;
        }
    }
    return next;
}

static inline u16 refresh_active_state(Route *r) {
    u16 next = 9;

    if (r) {
        next = route_loader_next_state(r);
        switch (next) {
        case 7:
            release_payload(r);
            next = 9;
            break;
        case 2:
        case 4:
        case 6:
            release_payload(r);
            next = 9;
            break;
        case 1:
            next = 9;
            break;
        }
    }
    return next;
}

static inline void set_transition_delta(Route *r, float delta) {
    if (r) {
        r->delta = delta;
    }
}

static inline Request *create_request(Route *r) {
    Request *request = NULL;

    if (route_parameter_count_at_least(r, 9)) {
        request = arena_allocate_list0(8);
        if (request) {
            u32 id = LOOKUP(r)->id;
            request->first = r->second;
            request->second = r->first;
            request->epoch = main_frame_count;
            request->status = 0;
            if (!field_message_post(10, id, GUEST(request), 0)) {
                arena_free_list0(request);
                request = NULL;
            }
        }
    }
    return request;
}

static inline s32 remove_request(Route *r, Request *request) {
    s32 result = 0;

    if (request) {
        if (route_parameter_count_at_least(r, 9)) {
            result = field_record_remove(10, LOOKUP(r)->id, GUEST(request));
            if (result == 1) {
                arena_free_list0(request);
            }
        }
    }
    return result;
}

void route_loader_machine(Task *task) {
    Route *r;

    if (!task) {
        return;
    }
    r = task->route;
    if (!r) {
        return;
    }

    mark_record(r, 4);
    switch (r->state) {
    case 0:
        r->state = 1;
    case 1: {
        u16 next;
        if (conflict(r)) {
            release_resource(r);
        }
        next = refresh_state(r);
        r->state = (s16)next;
        break;
    }
    case 2:
    case 3:
    case 4:
    case 5:
        mark_record(r, 3);
        if (conflict(r)) {
            if (r->pending && !finish_pending(r)) {
                model_load_cancel_background(HOST(r->pending));
                r->pending = 0;
            }
            release_resource(r);
            release_payload(r);
            r->state = 1;
            break;
        }
        switch (r->state) {
        case 2:
        case 4:
            if (start_pending(task)) {
                r->state++;
            }
            break;
        case 3:
        case 5:
            if (finish_pending(r)) {
                s32 count = resource_id(r);
                if (count > 0 && r->resource) {
                    ground_links_wire((u16)count, HOST(r->resource));
                    light_area_file_register(count, HOST(r->resource));
                }
                release_payload(r);
                r->state = 1;
            }
            break;
        }
        break;
    case 6:
        create_list(task, r);
        release_payload(r);
        r->state = 1;
        break;
    case 7:
        create_list(task, r);
        set_transition_delta(r, -0.04f);
        r->flag = 1;
        r->state = 8;
        break;
    case 8:
        if (unit_value_step_to_end(&r->progress, r->delta)) {
            release_payload(r);
            r->state = 9;
        }
        break;
    case 9:
        r->state = (s16)refresh_active_state(r);
        break;
    case 10:
        set_transition_delta(r, 0.04f);
        if (!r->request) {
            r->request = GUEST(create_request(r));
        }
        r->state = 11;
        break;
    case 11:
        if (unit_value_step_to_end(&r->progress, r->delta)) {
            int complete = 1;
            Request *request = (Request *)HOST(r->request);
            if (request) {
                s8 status = request->status;
                if ((status == 0 && main_frame_count == request->epoch) ||
                    (status == 1 && main_frame_count != request->epoch)) {
                    complete = 0;
                }
            }
            if (complete) {
                s32 result;
                release_payload(r);
                release_list(r);
                result = remove_request(r, (Request *)HOST(r->request));
                if (result) {
                    r->request = 0;
                }
                r->state = 1;
            }
        }
        break;
    case 12:
        break;
    }
}

/* --- 0x800DF5C0: task wrapper of the route loader --- */

/*
 * route_loader_task: task wrapper of the route loader.
 *
 * Game: clears the loader's pointers, then runs route_loader_machine each frame; at the end
 *   releases the child tasks, the collision pool entries and the loaded file.
 * In: the task record (state byte +0x19; its object at +0x24).
 * Out: none.
 * Side effects: writes the task and its object; releases them at the end.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void route_loader_task(RouteLoaderTaskTask *task) {
    int count;
    void **cursor;
    RouteLoaderTaskRoute *route;
    void **list;
    int state;

    if (task == 0) {
        return;
    }
    route = task->route_24;
    if (route == 0) {
        return;
    }

    state = task->state_19;
    if (state == 2) {
        goto cleanup;
    }
    if (state < 2) {
        if (state == 0) {
            goto initialize;
        }
        if (state >= 0) {
            goto delegate;
        }
        goto done;
    } else {
        if (state == 0xFF) {
            goto cleanup;
        }
        if (state >= 0xFF) {
            return;
        }
        return;
    }

initialize:
    if (route != 0) {
        route->value_25C = 0;
        route->value_260 = 0;
        route->value_264 = 0;
        route->value_268 = 0;
        route->value_23C = 0;
        route->value_1EC = 0;
        route->value_1ED = 0;
        route->value_1EE = -1;
    }
    if (route != 0) {
        route->state_168 = 0;
    }
    task->state_19 = 1;
    goto done;

delegate:
    route_loader_machine(task);
    goto done;

cleanup:
    if (route != 0) {
        if (route != 0) {
            list = ((void **)skies_host_address(route->value_264));
            if (list != 0) {
                if (list != 0) {
                    cursor = list;
                    while (*cursor != 0) {
                        menu_release_route_task(*cursor);
                        cursor++;
                    }
                    arena_free_list0(list);
                }
                route->value_264 = 0;
            }
        }
        {
            count = 0;
            if (route_parameter_count_at_least(route, 9) != 0) {
                count = ((RouteLoaderTaskControllerData *)skies_host_address(((RouteLoaderTaskController *)skies_host_address(route->controller_1C8))->data_10))->value_24 + 1;
            }
            if (count > 0) {
                ((void (*)(int))collision_pool_release)((u16)count);
            }
        }
        if (route->value_260 != 0) {
            route_file_drop_node(-1, ((void *)skies_host_address(route->value_260)));
            texture_cache_release_archive(((void *)skies_host_address(route->value_260)), 0);
            arena_free_list0_clone(((void *)skies_host_address(route->value_260)));
            route->value_260 = 0;
        }
    }
    route_task_release(task);

done:
    ;
}

/* --- 0x800DF74C: route gate task, callback variant --- */

#define CONTROLLER(route) ((RouteGateTaskController *)HOST((route)->controller_1C8))

#define RESOURCE(route) ((RouteGateTaskResource *)HOST((route)->resource_100))

#define DESCRIPTOR(route) ((GuestPtr *)HOST((route)->callback_1BC))

/*
 * Departure from the decomp: the
 * field message queue field_message_queue keeps its retail 0x10-byte records of four u32
 * words, so the request a kind-10 record carries at +0x08 is a guest address
 * (guest.h), as route_loader_machine posts it, and its busy word stays at +0x0C; the decomp's
 * `s8 *` would move the busy word to +0x10 on a 64-bit host. The route (the task's
 * 0x270-byte actor payload) keeps its retail layout, so its texture list (+0x100),
 * descriptor (+0x1BC), record (+0x1C8) and attached request (+0x23C) slots hold
 * guest addresses too, as does the record's parameter list (+0x10, model_data.h); the
 * texture list's +0x04, which the decomp declares `void *` and only tests, is its u32
 * count (texture_cache_register_list). The descriptor is a collision volume list (collision_list_from_tree),
 * which keeps its retail layout (collision_list_update_world, collision_list_new_box): its first word is the
 * touch callback that collision_list_find_touching and collision_list_touch_notify call through HOST(), so it
 * receives collision_callback_id_is_one's retail function address (its guest address). The task's
 * slot 0 is at host +0x28 (task.h).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * Returns unless the task, its route and the six callbacks are present. It refreshes
 * the route's enabled/threshold/target values from the kind-7 record (gate_record_decode)
 * and steps the gate: bind the model, wait for arrival, open and close by the
 * threshold compare, and on a kind-10 record whose request is idle and not busy
 * attach the request to the route; the release states free the model and the task.
 *
 * It runs the doorways of kinds "housein1" and "housein2": state 4 is the player in the house, on its storey or above (port:
 * skies_player_indoors). Seen in Horteka, whose houses have no front (Mac, 2026-12-31).
 */

/* route_gate_task: route gate state machine driven by a six-entry callback table
 * (housein2_handler_task / housein1_handler_task pass their tables). GC/1.3
 * -use_lmw_stmw on. The id helpers reuse the accepted sibling bodies
 * (gate_id_hundreds hundreds, route_id_tens_digit digit, gate_id_block direction) behind the
 * route_has_controller guard, as in gate_threshold_task. */

static inline s32 route_gate_task_has_id(RouteGateTaskRoute *route)
{
    s32 result;
    u32 id;

    result = 0;
    if (route_has_controller(route) != 0) {
        result = 0;
        id = CONTROLLER(route)->id_04;
        if (id >= 0x4E20U && id < 0x6FB7U) {
            result = 1;
        }
    }
    return result;
}

static inline s32 id_hundreds(u32 id)
{
    s32 in_range;
    s32 result;
    result = -1;
    in_range = 0;
    if (id >= 0x4E20 && id < 0x6FB7) {
        in_range = 1;
    }
    if (in_range != 0) {
        if (id < 0x59D8) {
            id -= 0x4E20;
        } else if (id < 0x6590) {
            id -= 0x59D8;
        } else {
            id -= 0x6590;
        }
        result = (id % 10000) / 100;
    }
    return result;
}

static inline s32 route_hundreds(RouteGateTaskRoute *route)
{
    s32 result = -1;
    if (route_has_controller(route) != 0) {
        result = id_hundreds(CONTROLLER(route)->id_04);
    }
    return result;
}

static inline RouteGateTaskRecord *route_gate_task_record(RouteGateTaskRoute *route, s32 kind)
{
    RouteGateTaskRecord *record;

    record = 0;
    if (route_gate_task_has_id(route) != 0 && route_parameter_count_at_least(route, 9) != 0) {
        record = field_record_find_lowest(kind, route_hundreds(route));
    }
    return record;
}

static inline s32 id_direction(u32 id)
{
    s32 result = -1;
    s32 in_range = 0;
    if (id >= 0x4E20 && id < 0x6FB7) {
        in_range = 1;
    }
    if (in_range != 0) {
        result = id >= 0x59D8;
    }
    return result;
}

static inline s32 id_digit(u32 id)
{
    s32 in_range;
    s32 result;
    result = -1;
    in_range = 0;
    if (id >= 0x4E20 && id < 0x6FB7) {
        in_range = 1;
    }
    if (in_range != 0) {
        result = (id % 100) / 10;
    }
    return result;
}

static inline s32 route_digit(RouteGateTaskRoute *route)
{
    s32 result = -1;
    if (route_has_controller(route) != 0) {
        result = id_digit(CONTROLLER(route)->id_04);
    }
    return result;
}

static inline s32 route_direction(RouteGateTaskRoute *route)
{
    s32 result = -1;
    if (route_has_controller(route) != 0) {
        result = id_direction(CONTROLLER(route)->id_04);
    }
    return result;
}

static inline s32 route_gate_task_reached(RouteGateTaskRoute *route, s32 threshold)
{
    s32 digit;
    s32 direction;
    s32 result;

    digit = route_digit(route);
    direction = route_direction(route);
    result = 0;
    if (digit > 0) {
        if ((direction == 0 && digit >= threshold) || (direction == 1 && digit > threshold)) {
            result = 1;
        }
    }
    return result;
}

static inline s32 route_gate_task_on_target(RouteGateTaskRoute *route)
{
    s32 result;

    result = 0;
    if (route_parameter_count_at_least(route, 9) != 0 && route->target_1EE == ((RouteLoaderTaskControllerData *)HOST(CONTROLLER(route)->data_10))->value_24) {
        result = 1;
    }
    return result;
}

static inline void route_gate_task_set_step(RouteGateTaskRoute *route, f32 step)
{
    if (route != 0) {
        route->step_250 = step;
    }
}

static inline void route_gate_task_release(RouteGateTaskRoute *route, s8 *link)
{
    if (route != 0) {
        route->link_23C = 0;
    }
    if (link != 0) {
        *link = 2;
    }
}

static inline void route_gate_task_attach(RouteGateTaskRoute *route, s8 *link)
{
    if (route != 0) {
        route->link_23C = GUEST(link);
        if (link != 0) {
            *link = 1;
        }
    } else {
        route_gate_task_release(route, link);
    }
}

static inline void route_gate_task_try_attach(RouteGateTaskRoute *route, RouteGateTaskRecord *record)
{
    s8 *link;
    s32 busy;

    link = (s8 *)HOST(record->link_08);
    busy = record->busy_0C;
    if (link != 0) {
        switch (busy) {
        case 0:
            if (route->link_23C == 0 && *link == 0) {
                route_gate_task_attach(route, link);
            }
            break;
        }
    }
}

static inline void route_gate_task_draw(RouteGateTaskRoute *route)
{
    RouteGateTaskContext context;

    if (route != 0) {
        if (route->resource_100 == 0 || RESOURCE(route)->data_04 == 0) {
            draw_context_copy_current(&context);
            draw_context_push(&context);
            route_object_draw_with_textures(route);
            draw_context_pop(0);
        } else {
            route_object_draw_with_textures(route);
        }
    }
}

static inline void route_gate_task_cleanup(RouteGateTaskTask *task)
{
    RouteGateTaskResource *resource;

    if (task != 0 && task->route_24 != 0) {
        resource = RESOURCE(task->route_24);
        if (resource != 0 && resource->data_04 != 0) {
            texture_cache_release_list(resource, 0);
        }
        route_task_release(task);
    }
}

static inline RouteGateTaskRoute *route_gate_task_task_route(RouteGateTaskTask *task)
{
    RouteGateTaskRoute *route;

    route = task->route_24;
    return route;
}

void route_gate_task(void *id, RouteGateTaskCallbacks *callbacks)
{
    RouteGateTaskTask *task = id;
    RouteGateTaskRoute *route;
    RouteGateTaskRecord *record;
    s32 valid;
    s32 ready;

    if (task == 0) {
        return;
    }
    route = route_gate_task_task_route(task);
    if (route == 0) {
        return;
    }
    valid = 0;
    if (callbacks != 0 && callbacks->init_00 != 0 && callbacks->arrive_04 != 0 && callbacks->start_08 != 0 &&
        callbacks->finish_0C != 0 && callbacks->leave_10 != 0 && callbacks->ready_14 != 0) {
        valid = 1;
    }
    if (valid == 0) {
        return;
    }

    record = route_gate_task_record(route, 7);
    if (route != 0 && record != 0) {
        gate_record_decode(record, &route->enabled_1EC, &route->threshold_1ED, &route->target_1EE);
    }

    switch (task->state_19) {
    case 0:
        if (route->resource_100 != 0 && RESOURCE(route)->data_04 != 0) {
            texture_cache_register_list(RESOURCE(route));
        }
        if (route != 0) {
            object_param_block_set_defaults(0, route);
            route->mode_74 = 5;
            route->timer_180 = 0;
            route->link_23C = 0;
            if (route->callback_1BC != 0) {
                *DESCRIPTOR(route) = GUEST((void *)collision_callback_id_is_one);
            }
        }
        callbacks->init_00(route);
        task->state_19 = 1;
        task->value_20 = -10000.0f;
    case 1:
        if (route->enabled_1EC != 0) {
            s32 threshold = route->threshold_1ED;
            if (route_gate_task_reached(route, threshold) == 0) {
                task->state_19 = 6;
            } else {
                route_gate_task_set_step(route, -0.04f);
                if (route_gate_task_on_target(route) != 0) {
                    callbacks->arrive_04(route);
                    task->state_19 = 3;
                } else {
                    task->state_19 = 2;
                }
            }
            collision_list_unlink(DESCRIPTOR(route));
        }
        route_gate_task_draw(route);
        break;
    case 2:
        if (unit_value_step_to_end(&route->progress_1C, route->step_250) != 0) {
            task->state_19 = 4;
        }
        route_gate_task_draw(route);
        break;
    case 3:
        ready = callbacks->ready_14(route);
        if (ready != 0) {
            callbacks->start_08(route);
        }
        if (unit_value_step_to_end(&route->progress_1C, route->step_250) != 0 && ready != 0) {
            task->state_19 = 4;
        }
        route_gate_task_draw(route);
        break;
    case 4:
        if (route->enabled_1EC != 0) {
            s32 threshold = route->threshold_1ED;
            if (route_gate_task_reached(route, threshold) != 0) {
                skies_player_indoors = 1; /* port: for a house without a front too (--weather) */
                break;
            }
        }
        route_gate_task_set_step(route, 0.04f);
        callbacks->leave_10(route);
        if (route->enabled_1EC == 0) {
            if (route_gate_task_on_target(route) != 0) {
                task->state_19 = 8;
            } else {
                task->state_19 = 7;
            }
        } else {
            task->state_19 = 5;
        }
        break;
    case 5:
        if (unit_value_step_to_end(&route->progress_1C, route->step_250) != 0) {
            task->state_19 = 6;
        }
        route_gate_task_draw(route);
        break;
    case 6:
        if (route->enabled_1EC == 0) {
            route_gate_task_set_step(route, 0.04f);
            callbacks->leave_10(route);
            task->state_19 = 7;
        } else {
            s32 threshold = route->threshold_1ED;
            if (route_gate_task_reached(route, threshold) != 0) {
                route_gate_task_set_step(route, -0.04f);
                callbacks->leave_10(route);
                task->state_19 = 2;
            }
        }
        route_gate_task_draw(route);
        break;
    case 7:
        if (unit_value_step_to_end(&route->progress_1C, route->step_250) != 0) {
            collision_sorted_node_insert(DESCRIPTOR(route));
            task->state_19 = 1;
        }
        route_gate_task_draw(route);
        break;
    case 8:
        callbacks->start_08(route);
        route->timer_180 = 30;
        task->state_19 = 9;
    case 9:
        if (route->link_23C == 0) {
            record = route_gate_task_record(route, 10);
            if (route != 0 && record != 0) {
                route_gate_task_try_attach(route, record);
            }
        }
        route->timer_180 = route->timer_180 > 0 ? route->timer_180 - 1 : route->timer_180;
        if (unit_value_step_to_end(&route->progress_1C, route->step_250) != 0 && route->timer_180 <= 0) {
            task->state_19 = 10;
        }
        route_gate_task_draw(route);
        break;
    case 10:
        callbacks->finish_0C(route);
        task->state_19 = 11;
    case 11:
        if (callbacks->ready_14(route) != 0) {
            collision_sorted_node_insert(DESCRIPTOR(route));
            callbacks->leave_10(route);
            if (route != 0) {
                route_gate_task_release(route, (s8 *)HOST(route->link_23C));
            }
            task->state_19 = 1;
        }
        route_gate_task_draw(route);
        break;
    case 13:
    case 0xFF:
        route_gate_task_cleanup(task);
        break;
    case 0xFE:
        break;
    }
}

/* --- 0x800E043C: route gate callback slot 5 "ready" --- */

/* Route gate callback slot 5 "ready" (housein2_gate_name, route_gate_task):
 * returns 1 when the completion word +0x198 is set. */
u32 route_gate_ready_callback(WordPredicateRecord *route) {
    u32 value = route->field_198;
    return (-value | value) >> 31;
}

/* --- 0x800E0450: route gate callback slot 4 "leave": zeroes +0x18C/+0x190 and sets the completion word --- */

/* Route gate callback slot 4 "leave": zeroes +0x18C/+0x190 and sets the
 * completion word. */
void route_gate_leave_slot4(FloatResetRecord *route) {
    f32 value;
    if (route == 0) {
        return;
    }
    value = lbl_80349698;
    route->field_18c = value;
    route->field_190 = value;
    route->field_198 = 1;
}

/* --- 0x800E0470: gate callback 3: play the motion backwards --- */

/* Route gate callback slot 3 "finish": stores minus the rate (1.0f or the
 * controller table value / 100) at +0x190 and clears completion. */
/*
 * gate_callback_finish: gate callback 3: play the motion backwards.
 *
 * Game: sets the motion rate to minus 1 or minus parameter word 9 over 100 and clears the
 *   completion word.
 * In: the object.
 * Out: none.
 * Side effects: writes the object.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void gate_callback_finish(FieldActor *route) {
    f32 value;

    if (route == 0) {
        return;
    }

    value = 1.0f;

    if (route_parameter_count_at_least(route, 0xA) != 0) {
        value = route_table_value_fraction_twin(route, 9);
    }

    route->step_190 = -value;
    route->mode_198_u32 = 0;
}

/* --- 0x800E04E0: gate callback 2: jump to the motion's last frame --- */

/* Route gate callback slot 2 "start": +0x18C = (f32)(+0xE8)->+4 - 1 or 0,
 * +0x190 = 0, sets the completion word. */
/*
 * gate_callback_start: gate callback 2: jump to the motion's last frame.
 *
 * Game: sets the frame to the motion's length minus one, the rate to 0 and the completion word.
 * In: the object.
 * Out: none.
 * Side effects: writes the object.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void gate_callback_start(GateCallbackStartRecord *route) {
    f32 value;
    InnerRecord *inner;

    if (route == 0) {
        return;
    }

    inner = ((InnerRecord *)skies_host_address(route->field_e8));
    if (inner != 0) {
        value = (f32)inner->field_4 - 1.0f;
    } else {
        value = lbl_80349698;
    }

    route->field_18c = value;
    route->field_190 = lbl_80349698;
    route->field_198 = 1;
}

/* --- 0x800E0540: gate callback 1: play the motion forwards --- */

/* Route gate callback slot 1 "arrive": stores the rate (1.0f or the
 * controller table value / 100) at +0x190 and clears completion. */
/*
 * gate_callback_arrive: gate callback 1: play the motion forwards.
 *
 * Game: sets the motion rate to 1 or parameter word 9 over 100 and clears the completion word.
 * In: the object.
 * Out: none.
 * Side effects: writes the object.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void gate_callback_arrive(FieldActor *route) {
    f32 value;

    if (route == 0) {
        return;
    }

    value = 1.0f;

    if (route_parameter_count_at_least(route, 0xA) != 0) {
        value = route_table_value_fraction_twin(route, 9);
    }

    route->step_190 = value;
    route->mode_198_u32 = 0;
}

/* --- 0x800E05AC: gate callback 0: reset the motion --- */

/* Route gate callback slot 0 "init": zeroes +0x18C/+0x190/+0x198 and
 * copies the controller +0x1C record's word +8 into +0xEC when present. */
/*
 * gate_callback_init: gate callback 0: reset the motion.
 *
 * Game: zeroes frame, rate and completion and takes the motion from the controller's list.
 * In: the object.
 * Out: none.
 * Side effects: writes the object.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void gate_callback_init(FieldActor *route) {
    f32 value;

    if (route == 0) {
        return;
    }

    value = lbl_80349698;
    route->frame = value;
    route->step_190 = value;
    route->mode_198_u32 = 0;

    if (controller_table_has_index(route, 1) != 0) {
        route->secondary_EC = ((GateCallbackInitNested *)skies_host_address(((GateCallbackInitParent *)skies_host_address(route->input))->field_1c))->field_8;
    }
}

/* --- 0x800E060C: "housein2" handler --- */

/* "housein2" handler (lbl_802E2888): runs the route gate task route_gate_task
   with callback table housein2_gate_name {init, arrive, start, finish, leave, ready}. */
void housein2_handler_task(void *task) {
    route_gate_task(task, housein2_gate_name);
}

/* --- 0x800E0634: turn a door toward its goal angle --- */

static inline s32 door_turn_step_reached(f32 rate, int value_wide, s32 target)
{ s16 value = (s16)value_wide; /* skies: narrowed on entry, as on PowerPC */
    s32 done = 0;

    if (0.0f == rate || (rate < 0.0f && value <= (s16)target) || (rate > 0.0f && value >= (s16)target)) {
        done = 1;
    }
    return done;
}

static inline void door_turn_step_set(DoorTurnStepObject *object, s32 value)
{
    if (object != 0) {
        object->target_114 = value;
        object->y_48 = object->target_114;
        if (route_has_controller(object) != 0) {
            object->y_48 += (s32)(182.04445f * ((DoorTurnStepItem *)skies_host_address(object->item_1C8))->offset_54);
        }
    }
}

static inline s32 door_turn_step_turn(DoorTurnStepObject *object, f32 rate, s32 target)
{
    s32 done = 0;
    s16 target16 = (s16)target;
    s32 next;

    if (object == 0) {
        done = 1;
    } else if (door_turn_step_reached(rate, (s16)object->target_114, target16)) {
        done = 1;
    } else {
        next = object->target_114 + (s16)(s32)(182.04445f * rate);
        if (door_turn_step_reached(rate, (s16)next, target16)) {
            next = target;
            done = 1;
        }
        door_turn_step_set(object, next);
    }
    return done;
}

/*
 * door_turn_step: turn a door toward its goal angle.
 *
 * Game: adds the rate (degrees a frame) to the door's angle until it reaches the goal, and sets
 *   the yaw to it plus the placed offset.
 * In: the door.
 * Out: 1 when it has arrived.
 * Side effects: writes the object.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 door_turn_step(DoorTurnStepObject *object)
{
    f32 rate = object->rate_164;
    s32 target = (s32)(182.04445f * object->goal_254);

    return door_turn_step_turn(object, rate, target);
}

/* --- 0x800E07AC: route gate "leave" callback --- */

/* Route gate "leave" callback (housein1_gate_name slot 4): clears the yaw offset,
   resets the yaw +0x48 to the controller's base angle and zeroes the rate
   +0x164 and target +0x254. */
void route_gate_leave_callback(RouteGateLeaveCallbackRecord *route) {
    f32 value;

    if (route != 0) {
        if (route != 0) {
            route->field_114 = 0;
            route->field_48 = route->field_114;

            if (route_has_controller(route) != 0) {
                /* 182.04445 = 65536/360: degrees to 16-bit angle units. */
                value = 182.04445f * ((RouteGateLeaveCallbackController *)skies_host_address(route->field_1c8))->field_54;
                route->field_48 += (s32)value;
            }
        }

        value = lbl_80349698;
        route->field_164 = value;
        route->field_254 = value;
    }
}

/* --- 0x800E082C: start a door turning back to closed --- */

/*
 * door_turn_begin_return: start a door turning back to closed.
 *
 * Game: sets the goal to 0 and the rate from parameter word 10, signed toward zero.
 * In: the door.
 * Out: none.
 * Side effects: writes the object.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void door_turn_begin_return(DoorTurnBeginReturnRecord *route) {
    if (route != 0) {
        if (route_parameter_count_at_least(route, 0xB) != 0) {
            if ((&route->field_164 != 0) && (&route->field_254 != 0)) {
                route->field_254 = lbl_80349698;
                route->field_164 = (f32)((DoorTurnBeginReturnInner *)skies_host_address(((DoorTurnBeginReturnParent *)skies_host_address(route->field_1c8))->field_10))->field_28 / 30.0f;

                if ((short)route->field_114 > 0) {
                    route->field_164 = -route->field_164;
                }
            }
        }
    }
}

/* --- 0x800E08C8: route gate "start" callback --- */

/* Route gate "start" callback (housein1_gate_name slot 2): sets the yaw offset
   +0x114 from the kind-11 record's +0x2C (degrees) and the yaw +0x48 to
   offset plus the controller's base angle. */
void route_gate_start_callback(RouteGateStartCallbackRecord *route) {
    f32 value;

    if (route != 0) {
        value = lbl_80349698;

        /* The record's first word must be at least 11. */
        if (route_parameter_count_at_least(route, 0xB) != 0) {
            value = (f32)((struct RouteGateStartCallbackNested *)skies_host_address(((DoorTurnBeginReturnParent *)((RouteGateLeaveCallbackController *)skies_host_address(route->field_1c8)))->field_10))->field_2c;
        }

        if (route != 0) {
            /* 182.04445 = 65536/360: degrees to 16-bit angle units. */
            route->field_114 = (s32)(182.04445f * value);
            route->field_48 = route->field_114;

            if (route_has_controller(route) != 0) {
                route->field_48 += (s32)(182.04445f * ((RouteGateLeaveCallbackController *)skies_host_address(route->field_1c8))->field_54);
            }
        }
    }
}

/* --- 0x800E09A0: start a door turning open --- */

/*
 * door_turn_begin_open: start a door turning open.
 *
 * Game: sets the rate from parameter word 10 and the goal from word 11, the rate negative for a
 *   negative goal.
 * In: the door.
 * Out: none.
 * Side effects: writes the object.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void door_turn_begin_open(DoorTurnBeginOpenObject *object)
{
    f32 target;

    if (object != 0 && route_parameter_count_at_least(object, 0xB) != 0 && &object->rate_164 != 0 && &object->target_254 != 0) {
        object->rate_164 = (f32)((DoorTurnBeginOpenRecord *)skies_host_address(((DoorTurnBeginOpenItem *)skies_host_address(object->item_1C8))->record_10))->duration_28 / 30.0f;
        target = lbl_80349698;
        if (route_parameter_count_at_least(object, 0xB) != 0) {
            target = (f32)((DoorTurnBeginOpenRecord *)skies_host_address(((DoorTurnBeginOpenItem *)skies_host_address(object->item_1C8))->record_10))->offset_2C;
        }
        object->target_254 = target;
        if (object->target_254 < lbl_80349698) {
            object->rate_164 = -object->rate_164;
        }
    }
}

/* --- 0x800E0A8C: route gate "init" callback --- */

/* Route gate "init" callback (housein1_gate_name slot 0): zeroes the words at
   +0x110, +0x114 and +0x118. */
void route_gate_init_callback(ClearTarget *target) {
    if (target != 0) {
        target->field_110 = 0;
        target->field_114 = 0;
        target->field_118 = 0;
    }
}

/* --- 0x800E0AA8: "housein1" handler --- */

/* "housein1" handler (lbl_802E2888): runs the route gate task route_gate_task
   with callback table housein1_gate_name (route_gate_init_callback, door_turn_begin_open, route_gate_start_callback,
   door_turn_begin_return, route_gate_leave_callback, door_turn_step). */
void housein1_handler_task(void *task) {
    route_gate_task(task, housein1_gate_name);
}

/* --- 0x800E0AD0: route threshold compare --- */

/* Route threshold compare: 1 when value > 0 and value >= threshold (mode 0)
   or value > threshold (mode 1). mode is the id direction, value its tens
   digit (see route_threshold_compare_own). */
int route_threshold_compare(int mode, int value, int threshold) {
    int result = 0;

    if (value > 0) {
        if ((mode == 0 && value >= threshold) || (mode == 1 && value > threshold)) {
            result = 1;
        }
    }

    return result;
}

/* --- 0x800E0B08: applies the route_threshold_compare threshold compare to the route's own id (controller +0x04) --- */

/* Applies the route_threshold_compare threshold compare to the route's own id
   (controller +0x04): tens digit against threshold, strict above id 23000. */
int route_threshold_compare_own(FieldActor *route, int threshold) {
    int digit;
    int direction;
    int inRange;
    int result;
    u32 value;

    digit = -1;
    if (route_has_controller(route) != 0) {
        digit = -1;
        inRange = 0;
        value = ((RouteThresholdCompareOwnController *)skies_host_address(route->input))->field_04;
        /* Route-gate ids are 20000..28598. */
        if (value >= 0x4e20U && value < 0x6fb7U) {
            inRange = 1;
        }
        if (inRange != 0) {
            /* Tens digit of the id. */
            digit = (s32)((value % 100U) / 10U);
        }
    }

    direction = -1;
    if (route_has_controller(route) != 0) {
        direction = -1;
        inRange = 0;
        value = ((RouteThresholdCompareOwnController *)skies_host_address(route->input))->field_04;
        if (value >= 0x4e20U && value < 0x6fb7U) {
            inRange = 1;
        }
        if (inRange != 0) {
            /* 0x59D8 = 23000: the direction pivot. */
            direction = value >= 0x59d8U;
        }
    }

    result = 0;
    if (digit > 0) {
        if ((direction == 0 && digit >= threshold) || (direction == 1 && digit > threshold)) {
            result = 1;
        }
    }

    return result;
}

/* --- 0x800E0C38: returns 1 for a route-gate id, 20000 <= value < 28599 --- */

/* Returns 1 for a route-gate id, 20000 <= value < 28599. */
int route_gate_id_valid(u32 value) {
    int result = 0;

    if (value >= 0x4e20U && value < 0x6fb7U) {
        result = 1;
    }

    return result;
}

/* --- 0x800E0C58: task of a gate that shows by a story digit --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
static inline int id_in_range(u32 value) {
    int result = 0;
    if (value >= 0x4e20U && value < 0x6fb7U) {
        result = 1;
    }
    return result;
}
static inline int gate_threshold_task_id_direction(u32 gate_id) {
    int result = -1;
    int in_range = 0;
    if (gate_id >= 0x4E20 && gate_id < 0x6FB7) {
        in_range = 1;
    }
    if (in_range != 0) {
        result = gate_id >= 0x59D8;
    }
    return result;
}
static inline int gate_threshold_task_id_digit(u32 gate_id) {
    int in_range;
    int result;
    result = -1;
    in_range = 0;
    if (gate_id >= 0x4E20 && gate_id < 0x6FB7) {
        in_range = 1;
    }
    if (in_range != 0) {
        result = (gate_id % 100) / 10;
    }
    return result;
}
static inline int gate_threshold_task_id_hundreds(u32 gate_id) {
    int in_range;
    int result;
    result = -1;
    in_range = 0;
    if (gate_id >= 0x4E20 && gate_id < 0x6FB7) {
        in_range = 1;
    }
    if (in_range != 0) {
        if (gate_id < 0x59D8) {
            gate_id -= 0x4E20;
        } else if (gate_id < 0x6590) {
            gate_id -= 0x59D8;
        } else {
            gate_id -= 0x6590;
        }
        result = (gate_id % 10000) / 100;
    }
    return result;
}
static inline int route_has_id(FieldActor *route) {
    int result = 0;
    if (route_has_controller(route) != 0) {
        result = id_in_range(((GateThresholdTaskController *)skies_host_address(route->input))->id);
    }
    return result;
}
static inline int gate_threshold_task_route_hundreds(FieldActor *route) {
    int result = -1;
    if (route_has_controller(route) != 0) {
        result = gate_threshold_task_id_hundreds(((GateThresholdTaskController *)skies_host_address(route->input))->id);
    }
    return result;
}
static inline int gate_threshold_task_route_digit(FieldActor *route) {
    int result = -1;
    if (route_has_controller(route) != 0) {
        result = gate_threshold_task_id_digit(((GateThresholdTaskController *)skies_host_address(route->input))->id);
    }
    return result;
}
static inline int gate_threshold_task_route_direction(FieldActor *route) {
    int result = -1;
    if (route_has_controller(route) != 0) {
        result = gate_threshold_task_id_direction(((GateThresholdTaskController *)skies_host_address(route->input))->id);
    }
    return result;
}
static inline void *lookup_record(FieldActor *route) {
    void *result = 0;
    if (route_has_id(route) != 0) {
        result = field_record_find_lowest(7, gate_threshold_task_route_hundreds(route));
    }
    return result;
}
static inline int threshold_compare(int mode, int value, int threshold) {
    int result = 0;
    if (value > 0) {
        if ((mode == 0 && value >= threshold) || (mode == 1 && value > threshold)) {
            result = 1;
        }
    }
    return result;
}
static inline int threshold_met(FieldActor *route, int threshold) {
    return threshold_compare(gate_threshold_task_route_direction(route), gate_threshold_task_route_digit(route), threshold);
}
static inline void update_values(FieldActor *route, void *record) {
    if (route) { if (record) gate_record_decode(record,&route->enabled_1EC,&route->threshold,&route->branch); }
}
static inline void set_delta(FieldActor *route,float delta) { if (route) route->fade_in_rate_250=delta; }
static inline void render(FieldActor *route) {
    Context context;
    if (route) {
        if (!route->resource_100 || !((Model *)skies_host_address(route->resource_100))->data) {
            draw_context_copy_current(&context); draw_context_push(&context);
            route_object_draw_with_textures(route); ((int (*)(Context *))draw_context_pop)(0);
        } else route_object_draw_with_textures(route);
    }
}
static inline void destroy(GateThresholdTaskTask *task) {
    if (task && task->route) {
        Model *model=((Model *)skies_host_address(task->route->resource_100));
        if (model && model->data) texture_cache_release_list(model,0);
        route_task_release(task);
    }
}
static inline void refresh_values(FieldActor *route) {
    void *record=0;
    if (route_parameter_count_at_least(route,8)) record=lookup_record(route);
    update_values(route,record);
}
/*
 * gate_threshold_task: task of a gate that shows by a story digit.
 *
 * Game: reads its gate record each frame; while the record enables it and the tens digit of its id
 *   passes the record's threshold it fades in, otherwise fades out (unit_value_step_to_end), and
 *   is drawn meanwhile.
 * In: the task record (state byte +0x19; its object at +0x24).
 * Out: none.
 * Side effects: writes the task and its object; releases them at the end.
 *   While it is gone (state 4) and isn't a floor above (ids from 23000), the player is in the house: port, skies_player_indoors.
 * Confirmed: it runs the map objects of kind "house", the fronts of a town's houses: state 4 from a tick after the front has faded
 *   until the player leaves, in every tick inside of Lower Valua's houses and Maramba's inn and none outside (Mac, 2026-12-31)
 */
void gate_threshold_task(GateThresholdTaskTask *task) {
    FieldActor *route;
    if (!task) return;
    route=task->route;
    if (!route) return;
    refresh_values(route);
    switch ((int)task->state) {
    case 0:
        if (route->resource_100 && ((Model *)skies_host_address(route->resource_100))->data) texture_cache_register_list(((Model *)skies_host_address(route->resource_100)));
        object_param_block_set_defaults(0,route);
        route->mode_74=5;
        task->state=1;
    case 1:
        if (!route_entry_condition_mode(route)) break;
        task->state=2;
    case 2:
        if (route->enabled_1EC && threshold_met(route,route->threshold)) {
            set_delta(route,-0.04f);
            task->state=3;
            if (route->id_17A<0x59D8) {
                Values *values=((Values *)skies_host_address(((GateThresholdTaskController *)skies_host_address(route->input))->values));
                int delay=values->count>3?values->values[3]:0;
                task->time=delay>0?(float)-delay:-10000.0f;
            }
        }
        render(route);
        break;
    case 3:
        if (unit_value_step_to_end(&route->fade,route->fade_in_rate_250)) task->state=4;
        render(route);
        break;
    case 4:
        if (route->id_17A<0x59D8) skies_player_indoors = 1; /* port: a front, not a floor above the player's (--weather) */
        if (!route->enabled_1EC || !threshold_met(route,route->threshold)) {
            set_delta(route,0.04f);
            task->state=5;
        }
        break;
    case 5:
        if (unit_value_step_to_end(&route->fade,route->fade_in_rate_250)) {task->state=2;task->time=lbl_80349698;}
        render(route);
        break;
    case 7: case 255: destroy(task); break;
    case 254: break;
    }
}
#pragma STDC FP_CONTRACT OFF
