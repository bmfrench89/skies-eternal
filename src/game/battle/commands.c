/*
 * commands: the battle slots' reset and the battle commands..
 */

#include "task.h"
#include "battle_resource.h"
#include "battle_object.h"
#include "guest.h"
#include "battle_stage.h"
#include "battle_globals.h"
#include "battle_camera.h"
#include "game_progress.h"
#include "inner_copy.h"

typedef unsigned char u8;
typedef unsigned int u32;
typedef signed short s16;
typedef signed char s8;
typedef signed int s32;

typedef struct BattleSlotsResetFromSnapshotCopy {
    u32 words[25];
} BattleSlotsResetFromSnapshotCopy;

typedef struct BattleSlotsResetFromSnapshotWorkspace {
    BattleSlotsResetFromSnapshotCopy copy;
    float vectors_64[12][3];
    u32 words_F4[12][3];
} BattleSlotsResetFromSnapshotWorkspace;

typedef struct {
    u8 pad0[0x6];
    s16 flags;
} BattleCommandTaskAbortCheckObj;

typedef struct {
    char pad0[0xC];
    GuestPtr valueC;
} BattleCommandReviveStopStartSource;

typedef struct { char pad0[0x4C]; void *value4C; } BattleCommandReviveStopStartTargetInner;

typedef struct { char pad0[0x24]; BattleCommandReviveStopStartTargetInner *inner24; } BattleCommandReviveStopStartTarget;

typedef struct {
    GuestPtr target0;
    char pad4[0x4];
    GuestPtr source8;
} BattleCommandReviveStopStartPayload;

typedef struct { char pad0[0x24]; BattleCommandReviveStopStartPayload *payload24; } BattleCommandReviveStopStartNode;

typedef struct {
    char pad0[0x78];
    GuestPtr target78;
    char pad7C[0x38];
    GuestPtr sourceB4;
} BattleCommandSysCamera2StartPayload;

typedef struct { char pad0[0x24]; BattleCommandSysCamera2StartPayload *payload24; } BattleCommandSysCamera2StartNode;

typedef struct {
    char pad0[0x4];
    GuestPtr target4;
    char pad8[0x18];
    GuestPtr source20;
} BattleCommandExtCharaStartPayload;

typedef struct { char pad0[0x24]; BattleCommandExtCharaStartPayload *payload24; } BattleCommandExtCharaStartNode;

typedef struct {
    char pad0[0x4];
    GuestPtr target4;
    char pad8[0x34];
    GuestPtr source3C;
} BattleCommandScreenEffStartPayload;

typedef struct { char pad0[0x24]; BattleCommandScreenEffStartPayload *payload24; } BattleCommandScreenEffStartNode;

typedef struct BattleCommandHighShdStartSource {
    char pad_00[0x0C];
    GuestPtr field_0C;
} BattleCommandHighShdStartSource;

typedef struct BattleCommandHighShdStartInner {
    char pad_00[0x4C];
    void *field_4C;
} BattleCommandHighShdStartInner;

typedef struct BattleCommandHighShdStartPayload {
    char pad_00[0x08];
    GuestPtr target_08;
    char pad_0C[0x2C];
    GuestPtr source_38;
} BattleCommandHighShdStartPayload;

typedef struct BattleCommandHighShdStartNode {
    char pad_00[0x24];
    BattleCommandHighShdStartPayload *payload_24;
} BattleCommandHighShdStartNode;

typedef struct {
    char pad0[0x8];
    int unk8;
} BattleCommandPutmodelMinusStartOwner;

typedef struct {
    char pad0[0xC];
    GuestPtr unkC;
} BattleCommandPutmodelMinusStartArg0;

typedef struct {
    char pad0[0x4C];
    void *unk4C;
} BattleCommandPutmodelMinusStartInner;

typedef struct {
    char pad0[0x24];
    BattleCommandPutmodelMinusStartInner *unk24;
} BattleCommandPutmodelMinusStartArg1;

typedef struct {
    char pad0[0x4C];
} BattleCommandPutmodelMinusStartCopy;

typedef struct {
    char pad0[0x4];
    GuestPtr unk4;
    char pad8[0x60];
    GuestPtr unk68;
} BattleCommandPutmodelMinusStartChild;

typedef struct {
    BattleCommandPutmodelMinusStartCopy copy;
    BattleCommandPutmodelMinusStartChild *unk4C;
} BattleCommandPutmodelMinusStartPayload;

typedef struct {
    char pad0[0x24];
    BattleCommandPutmodelMinusStartPayload *unk24;
} BattleCommandPutmodelMinusStartNode;

typedef struct {
    char pad0[0x10];
    GuestPtr unk10;
    GuestPtr unk14;
} BattleCommandDuplimotionStartChild;

typedef struct {
    BattleCommandPutmodelMinusStartCopy copy;
    BattleCommandDuplimotionStartChild *unk4C;
} BattleCommandDuplimotionStartPayload;

typedef struct {
    char pad0[0x24];
    BattleCommandDuplimotionStartPayload *unk24;
} BattleCommandDuplimotionStartNode;

typedef struct {
    char pad0[0x4];
    GuestPtr unk4;
    char pad8[0xE8];
    GuestPtr unkF0;
} BattleCommandStageLight2StartPayload;

typedef struct {
    char pad0[0x24];
    BattleCommandStageLight2StartPayload *unk24;
} BattleCommandStageLight2StartNode;

typedef struct {
    char pad0[0x4];
    GuestPtr unk4;
    char pad8[0x9C];
    GuestPtr unkA4;
} BattleCommandMagicHaichi2StartPayload;

typedef struct {
    char pad0[0x24];
    BattleCommandMagicHaichi2StartPayload *unk24;
} BattleCommandMagicHaichi2StartNode;

typedef struct {
    char pad0[0x30];
    BattleCommandPutmodelMinusStartArg1 *unk30;
    void *unk34;
} BattleCommandCrewWazaStartPayload;

typedef struct {
    char pad0[0x24];
    BattleCommandCrewWazaStartPayload *unk24;
} BattleCommandCrewWazaStartNode;

typedef struct {
    char pad0[0x4];
    GuestPtr unk4;
    char pad8[0x8];
    GuestPtr unk10;
} BattleCommandPartsSwitchStartPayload;

typedef struct {
    char pad0[0x24];
    BattleCommandPartsSwitchStartPayload *unk24;
} BattleCommandPartsSwitchStartNode;

typedef struct {
    char pad0[0x4];
    GuestPtr unk4;
    char pad8[0x44];
    void *unk4C;
} BattleCommandGattaiHaichiStartPayload;

typedef struct {
    char pad0[0x24];
    BattleCommandGattaiHaichiStartPayload *unk24;
} BattleCommandGattaiHaichiStartNode;

typedef struct {
    unsigned int words[0x13];
} BattleCommandUpsmokeDxStartCopy;

typedef struct {
    char pad0[0x8];
    GuestPtr unk8;
    char padC[0x4];
    GuestPtr unk10;
} BattleCommandUpsmokeDxStartChild;

typedef struct {
    BattleCommandUpsmokeDxStartCopy copy;
    BattleCommandUpsmokeDxStartChild *unk4C;
} BattleCommandUpsmokeDxStartPayload;

typedef struct {
    char pad0[0x24];
    BattleCommandUpsmokeDxStartPayload *unk24;
} BattleCommandUpsmokeDxStartNode;

typedef struct {
    char pad0[0x4];
    BattleCommandPutmodelMinusStartArg1 *unk4;
    char pad8[0x14];
    void *unk1C;
    void *unk20;
} BattleCommandCallCharaStartPayload;

typedef struct {
    char pad0[0x24];
    BattleCommandCallCharaStartPayload *unk24;
} BattleCommandCallCharaStartNode;

typedef struct {
    BattleCommandUpsmokeDxStartCopy copy;
    BattleCommandPutmodelMinusStartChild *unk4C;
} BattleCommandPutmodelSpStartPayload;

typedef struct {
    char pad0[0x24];
    BattleCommandPutmodelSpStartPayload *unk24;
} BattleCommandPutmodelSpStartNode;

typedef struct {
    char pad0[0x4];
    GuestPtr unk4;
    char pad8[0x4];
    GuestPtr unkC;
} BattleCommandCharaUvStartPayload;

typedef struct {
    char pad0[0x24];
    BattleCommandCharaUvStartPayload *unk24;
} BattleCommandCharaUvStartNode;

typedef struct {
    char pad0[0x4];
    GuestPtr unk4;
    char pad8[0x2C];
    GuestPtr unk34;
} BattleCommandMotionBindPlusStartChild;

typedef struct {
    BattleCommandUpsmokeDxStartCopy copy;
    BattleCommandMotionBindPlusStartChild *unk4C;
} BattleCommandMotionBindPlusStartPayload;

typedef struct {
    char pad0[0x24];
    BattleCommandMotionBindPlusStartPayload *unk24;
} BattleCommandMotionBindPlusStartNode;

typedef struct {
    char pad0[0x50];
    GuestPtr unk50;
    GuestPtr unk54;
} BattleCommandEnvtexfadeStartPayload;

typedef struct {
    char pad0[0x24];
    BattleCommandEnvtexfadeStartPayload *unk24;
} BattleCommandEnvtexfadeStartNode;

typedef struct {
    char pad0[0x4];
    GuestPtr unk4;
    char pad8[0xC];
    BattleCommandPutmodelMinusStartCopy copy;
    GuestPtr unk60;
} BattleCommandTexcopymodelStartPayload;

typedef struct {
    char pad0[0x24];
    BattleCommandTexcopymodelStartPayload *unk24;
} BattleCommandTexcopymodelStartNode;

typedef struct {
    BattleCommandPutmodelMinusStartCopy copy;
    char pad4C[0x8];
    GuestPtr unk54;
    char pad58[0x5C];
    GuestPtr unkB4;
} BattleCommandScreenBullerStartPayload;

typedef struct {
    char pad0[0x24];
    BattleCommandScreenBullerStartPayload *unk24;
} BattleCommandScreenBullerStartNode;

typedef struct {
    char pad0[0x18];
} BattleCommandMotionPause2StartOwner;

typedef struct {
    char pad0[0x4];
    GuestPtr unk4;
    char pad8[0x4C];
    BattleCommandMotionPause2StartOwner owner;
} BattleCommandMotionPause2StartPayload;

typedef struct {
    char pad0[0x24];
    BattleCommandMotionPause2StartPayload *unk24;
} BattleCommandMotionPause2StartNode;

typedef struct {
    BattleCommandPutmodelMinusStartCopy copy;
    BattleCommandMotionBindPlusStartChild *unk4C;
} BattleCommandMotionBindStartPayload;

typedef struct {
    char pad0[0x24];
    BattleCommandMotionBindStartPayload *unk24;
} BattleCommandMotionBindStartNode;

typedef struct {
    char pad0[0x4];
    GuestPtr unk4;
    char pad8[0x1C];
    GuestPtr unk24;
} BattleCommandCameraEffectStartPayload;

typedef struct {
    char pad0[0x24];
    BattleCommandCameraEffectStartPayload *unk24;
} BattleCommandCameraEffectStartNode;

typedef struct {
    char pad0[0x4];
    GuestPtr unk4;
    char pad8[0x30];
    GuestPtr unk38;
} BattleCommandPulPackStartPayload;

typedef struct {
    char pad0[0x24];
    BattleCommandPulPackStartPayload *unk24;
} BattleCommandPulPackStartNode;

typedef struct {
    char pad0[0x4];
    GuestPtr unk4;
    GuestPtr unk8;
} BattleCommandDragonmoveStartPayload;

typedef struct {
    char pad0[0x24];
    BattleCommandDragonmoveStartPayload *unk24;
} BattleCommandDragonmoveStartNode;

typedef struct {
    char pad0[0x4];
    GuestPtr unk4;
    char pad8[0x88];
    GuestPtr unk90;
} BattleCommandMagicHaichiStartPayload;

typedef struct {
    char pad0[0x24];
    BattleCommandMagicHaichiStartPayload *unk24;
} BattleCommandMagicHaichiStartNode;

typedef struct {
    char pad0[0x4];
    GuestPtr unk4;
    char pad8[0xC];
    GuestPtr unk14;
} BattleCommandTexscreenexStartInner_payload;

typedef struct {
    BattleCommandPutmodelMinusStartCopy copy;
    BattleCommandTexscreenexStartInner_payload *unk4C;
} BattleCommandTexscreenexStartPayload;

typedef struct {
    char pad0[0x24];
    BattleCommandTexscreenexStartPayload *unk24;
} BattleCommandTexscreenexStartNode;

typedef struct {
    char pad0[0x4];
    BattleCommandPutmodelMinusStartArg1 *unk4;
    char pad8[0xC];
    void *unk14;
} BattleCommandOffsetMoveStartPayload;

typedef struct {
    char pad0[0x24];
    BattleCommandOffsetMoveStartPayload *unk24;
} BattleCommandOffsetMoveStartNode;

typedef struct {
    char pad0[0x4];
    GuestPtr unk4;
    char pad8[0x18];
    GuestPtr unk20;
} BattleCommandRangeFadeStartPayload;

typedef struct {
    char pad0[0x24];
    BattleCommandRangeFadeStartPayload *unk24;
} BattleCommandRangeFadeStartNode;

typedef struct {
    char pad0[0x8];
    GuestPtr unk8;
    GuestPtr unkC;
} BattleCommandSeRequestStartPayload;

typedef struct {
    char pad0[0x24];
    BattleCommandSeRequestStartPayload *unk24;
} BattleCommandSeRequestStartNode;

typedef struct {
    char pad0[0x4C];
    BattleCommandSeRequestStartPayload *unk4C;
} BattleCommandZoomScreenStartPayload;

typedef struct {
    char pad0[0x24];
    BattleCommandZoomScreenStartPayload *unk24;
} BattleCommandZoomScreenStartNode;

typedef struct {
    char pad0[0x8];
    int unk8;
    void *unkC;
} BattleCommandParticleSprStartArg0_inner;

typedef struct {
    char bytes[0x4C];
} BattleCommandParticleSprStartSnapshot;

typedef struct {
    char pad0[0x4];
    GuestPtr unk4;
    char pad8[0x24];
    GuestPtr unk2C;
} BattleCommandParticleSprStartChild_payload;

typedef struct {
    BattleCommandParticleSprStartSnapshot snapshot;
    BattleCommandParticleSprStartChild_payload *unk4C;
} BattleCommandParticleSprStartPayload;

typedef struct {
    char pad0[0x24];
    BattleCommandParticleSprStartPayload *unk24;
} BattleCommandParticleSprStartNode;

typedef struct {
    char pad0[0x4];
    GuestPtr unk4;
    char pad8[0x3C];
    GuestPtr unk44;
} BattleCommandConeColisionStartPayload;

typedef struct {
    char pad0[0x24];
    BattleCommandConeColisionStartPayload *unk24;
} BattleCommandConeColisionStartNode;

typedef struct {
    BattleCommandParticleSprStartSnapshot snapshot;
    char pad4C[0x8];
    GuestPtr unk54;
    char pad58[0x34];
    GuestPtr unk8C;
} BattleCommandScreenshotStartPayload;

typedef struct {
    char pad0[0x24];
    BattleCommandScreenshotStartPayload *unk24;
} BattleCommandScreenshotStartNode;

typedef struct Config {
    u8 pad00[8];
    int model;
    u8 pad0C[8];
    s16 start, jitter, end, fade_in, fade_out, count, step;
    u8 pad22[0x12];
    float scale, limit, delta;
    s16 render;
    u8 pad42[0x104];
    s16 groups;
    float radius, height, radius_jitter, height_jitter, first, second;
} Config;

typedef struct {
    u8 pad00[0xC];
    GuestPtr config;
} Request;

typedef struct State {
    s16 frame, start, end;
    u8 pad06[2];
    float radius, height;
    s16 render;
    u8 pad12[2];
    float scale, limit, delta;
    s16 counter;
    u8 pad22[2];
    GuestPtr owner;
    u8 pad28[8];
    float interpolation, angle, velocity;
    s16 transform;
    u8 pad3E[2];
    GuestPtr config;
} State;

typedef struct {
    u8 bytes[0x4C];
} Snapshot;

typedef struct {
    Snapshot snapshot;
    State *state;
    u32 model;
    int marker;
} Payload;

typedef struct Task {
    u8 pad00[0x24];
    Payload *payload;
} Task;

typedef struct { char pad0[4]; GuestPtr unk4; GuestPtr unk8; } BattleCommandIconControllStartPayload;

typedef struct { char pad0[0x24]; BattleCommandIconControllStartPayload *unk24; } BattleCommandIconControllStartNode;

typedef struct {
    char pad0[0x4];
    GuestPtr target4;
    char pad8[0x1C];
    GuestPtr source24;
} BattleCommandModelBindStartPayload;

typedef struct { char pad0[0x24]; BattleCommandModelBindStartPayload *payload24; } BattleCommandModelBindStartNode;

typedef struct {
    char pad0[0x4];
    GuestPtr target4;
    char pad8[0x40];
    GuestPtr source48;
} BattleCommandCharaPressStartPayload;

typedef struct { char pad0[0x24]; BattleCommandCharaPressStartPayload *payload24; } BattleCommandCharaPressStartNode;

typedef struct {
    char pad0[0x4];
    GuestPtr target4;
    char pad8[0x8];
    GuestPtr source10;
    char pad14[0x24];
} BattleCommandPauseRangeStartPayload;

typedef struct { char pad0[0x24]; BattleCommandPauseRangeStartPayload *payload24; } BattleCommandPauseRangeStartNode;

typedef struct {
    char pad0[0x4];
    GuestPtr unk4;
    char pad8[0x34];
    GuestPtr unk3C;
} BattleCommandThunderStartChild;

typedef struct {
    BattleCommandPutmodelMinusStartCopy copy;
    BattleCommandThunderStartChild *unk4C;
} BattleCommandThunderStartPayload;

typedef struct { char pad0[0x24]; BattleCommandThunderStartPayload *unk24; } BattleCommandThunderStartNode;

typedef struct { char bytes[0x7C]; } BattleCommandTargetModelStartInnerCopy;

typedef struct {
    char pad0[0x8];
    GuestPtr unk8;
    char padC[0x4];
    BattleCommandTargetModelStartInnerCopy copy;
} BattleCommandTargetModelStartChildPayload;

typedef struct {
    BattleCommandParticleSprStartSnapshot snapshot;
    BattleCommandTargetModelStartChildPayload *unk4C;
} BattleCommandTargetModelStartPayload;

typedef struct { char pad0[0x24]; BattleCommandTargetModelStartPayload *unk24; } BattleCommandTargetModelStartNode;

typedef struct { char bytes[0x90]; } BattleCommandFadeModelStartInnerCopy;

typedef struct {
    char pad0[0x4];
    GuestPtr unk4;
    char pad8[0x14];
    BattleCommandFadeModelStartInnerCopy copy;
} BattleCommandFadeModelStartChildPayload;

typedef struct {
    BattleCommandParticleSprStartSnapshot snapshot;
    BattleCommandFadeModelStartChildPayload *unk4C;
} BattleCommandFadeModelStartPayload;

typedef struct { char pad0[0x24]; BattleCommandFadeModelStartPayload *unk24; } BattleCommandFadeModelStartNode;

typedef struct {
    char pad0[0x4];
    GuestPtr unk4;
    char pad8[0x10];
    GuestPtr unk18;
} BattleCommandCharashadowStartChild;

typedef struct {
    BattleCommandUpsmokeDxStartCopy copy;
    BattleCommandCharashadowStartChild *unk4C;
} BattleCommandCharashadowStartPayload;

typedef struct {
    char pad0[0x24];
    BattleCommandCharashadowStartPayload *unk24;
} BattleCommandCharashadowStartNode;

typedef struct { char bytes[0x1C]; } BattleCommandSetCommandStartCopy;

typedef struct {
    char pad0[0x8];
    GuestPtr unk8;
    char padC[0x4];
    BattleCommandSetCommandStartCopy copy;
} BattleCommandSetCommandStartPayload;

typedef struct { char pad0[0x24]; BattleCommandSetCommandStartPayload *unk24; } BattleCommandSetCommandStartNode;

typedef struct {
    char pad0[0x8];
    int unk8;
    char padC[0x8];
    short unk14;
    short unk16;
    char pad18[0x10];
    short unk28;
    short unk2A;
    char pad2C[0x20];
} BattleCommandUpsmokeStartResource;

typedef struct {
    char pad0[0x4];
    GuestPtr unk4;
    char pad8[0x18];
    BattleCommandUpsmokeStartResource copy;
} BattleCommandUpsmokeStartChild;

typedef struct {
    BattleCommandUpsmokeDxStartCopy copy;
    BattleCommandUpsmokeStartChild *unk4C;
} BattleCommandUpsmokeStartPayload;

typedef struct {
    char pad0[0x24];
    BattleCommandUpsmokeStartPayload *unk24;
} BattleCommandUpsmokeStartNode;

typedef struct {
    char pad0[0x4];
    GuestPtr unk4;
    char pad8[0x84];
    GuestPtr unk8C;
} BattleCommandUpsmokeExStartChild;

typedef struct {
    BattleCommandPutmodelMinusStartCopy copy;
    BattleCommandUpsmokeExStartChild *unk4C;
} BattleCommandUpsmokeExStartPayload;

typedef struct { char pad0[0x24]; BattleCommandUpsmokeExStartPayload *unk24; } BattleCommandUpsmokeExStartNode;

typedef struct {
    char pad0[0x8];
    int unk8;
    char padC[0x8];
    short unk14;
    short unk16;
    char pad18[0x10];
    short unk28;
    short unk2A;
    char pad2C[0x18];
} BattleCommandUpcircleStartResource;

typedef struct {
    char pad0[0x4];
    GuestPtr unk4;
    char pad8[0x8];
    BattleCommandUpcircleStartResource copy;
} BattleCommandUpcircleStartChild;

typedef struct {
    BattleCommandUpsmokeDxStartCopy copy;
    BattleCommandUpcircleStartChild *unk4C;
} BattleCommandUpcircleStartPayload;

typedef struct {
    char pad0[0x24];
    BattleCommandUpcircleStartPayload *unk24;
} BattleCommandUpcircleStartNode;

typedef struct {
    char pad0[0x8];
    int unk8;
    char padC[0x8];
    short unk14;
    short unk16;
    char pad18[0x12];
    short unk2A;
    short unk2C;
    char pad2E[0x2A];
} BattleCommandUpcircleexStartResource;

typedef struct {
    char pad0[0x4];
    GuestPtr unk4;
    char pad8[0x1C];
    BattleCommandUpcircleexStartResource copy;
} BattleCommandUpcircleexStartChild;

typedef struct {
    BattleCommandUpsmokeDxStartCopy copy;
    BattleCommandUpcircleexStartChild *unk4C;
} BattleCommandUpcircleexStartPayload;

typedef struct {
    char pad0[0x24];
    BattleCommandUpcircleexStartPayload *unk24;
} BattleCommandUpcircleexStartNode;

typedef struct {
    char pad0[0x8];
    int unk8;
    char padC[0x8];
    short unk14;
    short unk16;
    char pad18[0x12];
    short unk2A;
    short unk2C;
    char pad2E[0x12E];
} BattleCommandSmokeStartResource;

typedef struct {
    short unk0;
    short unk2;
    char pad4[0x4];
    GuestPtr unk8;
    char padC[0x1C];
    BattleCommandSmokeStartResource copy;
} BattleCommandSmokeStartChild;

typedef struct {
    BattleCommandUpsmokeDxStartCopy copy;
    BattleCommandSmokeStartChild *unk4C;
} BattleCommandSmokeStartPayload;

typedef struct {
    char pad0[0x24];
    BattleCommandSmokeStartPayload *unk24;
} BattleCommandSmokeStartNode;

typedef struct {
    char pad0[0x4];
    GuestPtr unk4;
    char pad8[0x20];
    InnerCopy copy;
} BattleCommandSparcModelStartChildPayload;

typedef struct {
    BattleCommandParticleSprStartSnapshot snapshot;
    BattleCommandSparcModelStartChildPayload *unk4C;
} BattleCommandSparcModelStartPayload;

typedef struct { char pad0[0x24]; BattleCommandSparcModelStartPayload *unk24; } BattleCommandSparcModelStartNode;

typedef struct {
    char pad0[0x14];
    short start;
    short end;
    char pad18[0x36];
    short divisor;
} BattleCommandPutcopymodelStartResource;

typedef struct {
    char pad0[0x4];
    GuestPtr unk4;
    char pad8[0x8];
    short index;
    short next;
    char pad14[0x4C];
    GuestPtr resource;
} BattleCommandPutcopymodelStartPayload;

typedef struct { char pad0[0x24]; BattleCommandPutcopymodelStartPayload *unk24; } BattleCommandPutcopymodelStartNode;

typedef struct {
    GuestPtr unk0;
    GuestPtr unk4;
} BattleCommandTexchangeStartChild;

typedef struct {
    BattleCommandPutmodelMinusStartCopy copy;
    BattleCommandTexchangeStartChild *unk4C;
} BattleCommandTexchangeStartPayload;

typedef struct { char pad0[0x24]; BattleCommandTexchangeStartPayload *unk24; } BattleCommandTexchangeStartNode;

typedef struct {
    char pad0[0x8];
    GuestPtr unk8;
    char padC[0x44];
    GuestPtr unk50;
} BattleCommandPolywallStartChild;

typedef struct {
    BattleCommandPutmodelMinusStartCopy copy;
    BattleCommandPolywallStartChild *unk4C;
} BattleCommandPolywallStartPayload;

typedef struct { char pad0[0x24]; BattleCommandPolywallStartPayload *unk24; } BattleCommandPolywallStartNode;

typedef struct { char pad0[8]; GuestPtr unk8; GuestPtr unkC; } BattleCommandCharaColorStartPayload;

typedef struct { char pad0[0x24]; BattleCommandCharaColorStartPayload *unk24; } BattleCommandCharaColorStartNode;

typedef struct {
    char pad0[0x8];
    GuestPtr unk8;
    char padC[0x28];
    GuestPtr unk34;
} BattleCommandTargetSprStartChild_payload;

typedef struct {
    BattleCommandParticleSprStartSnapshot snapshot;
    BattleCommandTargetSprStartChild_payload *unk4C;
} BattleCommandTargetSprStartPayload;

typedef struct {
    char pad0[0x24];
    BattleCommandTargetSprStartPayload *unk24;
} BattleCommandTargetSprStartNode;

typedef struct {
    char bytes[0x11C];
} BattleCommandFacechangeStartInner_copy;

typedef struct {
    char pad0[0x8];
    int unk8;
    char padC[0x110];
} BattleCommandFacechangeStartArg0_inner;

typedef struct {
    char pad0[0x4];
    GuestPtr unk4;
    BattleCommandFacechangeStartInner_copy copy;
} BattleCommandFacechangeStartChild_payload;

typedef struct {
    BattleCommandParticleSprStartSnapshot snapshot;
    BattleCommandFacechangeStartChild_payload *unk4C;
} BattleCommandFacechangeStartPayload;

typedef struct {
    char pad0[0x24];
    BattleCommandFacechangeStartPayload *unk24;
} BattleCommandFacechangeStartNode;

typedef struct {
    char pad0[0x4C];
    BattleCommandTexscreenexStartInner_payload *unk4C;
} BattleCommandCharaBreakStartPayload;

typedef struct {
    char pad0[0x24];
    BattleCommandCharaBreakStartPayload *unk24;
} BattleCommandCharaBreakStartNode;

typedef struct {
    char pad0[0x4];
    GuestPtr unk4;
    char pad8[0x14];
    GuestPtr unk1C;
} BattleCommandDraqmaHandStartChild_payload;

typedef struct {
    BattleCommandParticleSprStartSnapshot snapshot;
    BattleCommandDraqmaHandStartChild_payload *unk4C;
} BattleCommandDraqmaHandStartPayload;

typedef struct {
    char pad0[0x24];
    BattleCommandDraqmaHandStartPayload *unk24;
} BattleCommandDraqmaHandStartNode;

typedef struct {
    char bytes[0x174];
} BattleCommandHitWeaponStartInner_copy;

typedef struct {
    BattleCommandHitWeaponStartInner_copy copy;
} BattleCommandHitWeaponStartArg0_inner;

typedef struct {
    char pad0[0x8];
    GuestPtr unk8;
    char padC[0x20];
    BattleCommandHitWeaponStartInner_copy copy;
} BattleCommandHitWeaponStartChild_payload;

typedef struct {
    BattleCommandParticleSprStartSnapshot snapshot;
    BattleCommandHitWeaponStartChild_payload *unk4C;
} BattleCommandHitWeaponStartPayload;

typedef struct {
    char pad0[0x24];
    BattleCommandHitWeaponStartPayload *unk24;
} BattleCommandHitWeaponStartNode;

typedef struct {
    char bytes[0x1A0];
} BattleCommandMoveModelStartInner_copy;

typedef struct {
    char pad0[0x8];
    int unk8;
    char padC[0x194];
} BattleCommandMoveModelStartArg0_inner;

typedef struct {
    char pad0[0x4];
    GuestPtr unk4;
    char pad8[0x14];
    BattleCommandMoveModelStartInner_copy copy;
} BattleCommandMoveModelStartChild_payload;

typedef struct {
    BattleCommandParticleSprStartSnapshot snapshot;
    BattleCommandMoveModelStartChild_payload *unk4C;
} BattleCommandMoveModelStartPayload;

typedef struct {
    char pad0[0x24];
    BattleCommandMoveModelStartPayload *unk24;
} BattleCommandMoveModelStartNode;

typedef struct {
    char pad0[0x24];
    BattleCameraBody *unk24;
} BattleCommandSystemCameraStartNode;

typedef struct {
    char pad0[0x18];
    BattleCommandPutmodelMinusStartArg1 *unk18;
    char pad1C[0x4];
    void *unk20;
} BattleCommandRangehitStartPayload;

typedef struct {
    char pad0[0x24];
    BattleCommandRangehitStartPayload *unk24;
} BattleCommandRangehitStartNode;

typedef struct {
    char pad0[0x4];
    BattleCommandPutmodelMinusStartArg1 *unk4;
    void *unk8;
} BattleCommandCallEffectStartPayload;

typedef struct {
    char pad0[0x24];
    BattleCommandCallEffectStartPayload *unk24;
} BattleCommandCallEffectStartNode;

typedef struct {
    char pad0[0x24];
    BattleCommandParticleSprStartChild_payload *unk24;
} BattleCommandAllhitStartNode;

typedef struct {
    char bytes[0x38];
} BattleCommandColisionBoxStartCopy;

typedef struct {
    char pad0[0x4];
    GuestPtr unk4;
    char pad8[0x1C];
    BattleCommandColisionBoxStartCopy copy;
} BattleCommandColisionBoxStartPayload;

typedef struct {
    char pad0[0x24];
    BattleCommandColisionBoxStartPayload *unk24;
} BattleCommandColisionBoxStartNode;

typedef struct {
    char bytes[0x28];
} BattleCommandStageFadeStartCopy;

typedef struct {
    char pad0[0x4];
    BattleCommandStageFadeStartCopy copy;
} BattleCommandStageFadeStartPayload;

typedef struct {
    char pad0[0x24];
    BattleCommandStageFadeStartPayload *unk24;
} BattleCommandStageFadeStartNode;

typedef struct {
    char pad0[0x10];
    GuestPtr unk10;
    char pad14[0x38];
    void *unk4C;
} BattleCommandWeaponContStartInner;

typedef struct {
    char pad0[0x24];
    BattleCommandWeaponContStartInner *unk24;
} BattleCommandWeaponContStartArg1;

typedef struct {
    char pad0[0x4];
    GuestPtr unk4;
    char pad8[0xC];
    BattleCommandStageFadeStartCopy copy;
} BattleCommandWeaponContStartPayload;

typedef struct {
    char pad0[0x24];
    BattleCommandWeaponContStartPayload *unk24;
} BattleCommandWeaponContStartNode;

typedef struct {
    u32 words[6];
} BattleCommandMotionPauseStartCopy;

typedef struct {
    char pad0[0x4];
    GuestPtr unk4;
    char pad8[0x4C];
    BattleCommandMotionPauseStartCopy copy;
} BattleCommandMotionPauseStartPayload;

typedef struct {
    char pad0[0x24];
    BattleCommandMotionPauseStartPayload *unk24;
} BattleCommandMotionPauseStartNode;

typedef struct {
    char pad0[0x8];
    int unk8;
    char padC[0x4];
    u32 flags;
    char pad14[0x31];
    u8 unk45;
    char pad46[0xA];
} BattleCommandStartTrailEffectOwner;

typedef struct {
    char pad0[0x4C];
    u8 *unk4C;
} BattleCommandStartTrailEffectInner;

typedef struct {
    char pad0[0x24];
    BattleCommandStartTrailEffectInner *unk24;
} BattleCommandStartTrailEffectArg1;

typedef struct {
    char pad0[0x4];
    GuestPtr unk4;
    char pad8[0x18];
    BattleCommandStartTrailEffectOwner copy;
} BattleCommandStartTrailEffectChild;

typedef struct {
    BattleCommandParticleSprStartSnapshot snapshot;
    BattleCommandStartTrailEffectChild *unk4C;
} BattleCommandStartTrailEffectPayload;

typedef struct {
    char pad0[0x24];
    BattleCommandStartTrailEffectPayload *unk24;
} BattleCommandStartTrailEffectNode;

typedef struct {
    int words[0xC];
} BattleCommandStartModelTaskBlock;

typedef struct {
    BattleCommandStartModelTaskBlock block;
    char pad30[0x1C];
    u8 *unk4C;
} BattleCommandStartModelTaskResource;

typedef struct {
    char pad0[0x10];
    GuestPtr name10;
    char pad14[0x38];
    u8 *unk4C;
} BattleCommandStartModelTaskHeader;

typedef struct {
    char pad0[0x24];
    BattleCommandStartModelTaskHeader *unk24;
} BattleCommandStartModelTaskArg1;

typedef struct {
    char pad0[0x8];
    GuestPtr unk8;
    char padC[0xC];
    BattleCommandStartModelTaskBlock block18;
} BattleCommandStartModelTaskChild;

typedef struct {
    BattleCommandUpsmokeDxStartCopy copy;
    BattleCommandStartModelTaskChild *unk4C;
} BattleCommandStartModelTaskPayload;

typedef struct {
    char pad0[0x24];
    BattleCommandStartModelTaskPayload *unk24;
} BattleCommandStartModelTaskNode;

typedef struct {
    char pad0[0x70];
    GuestPtr unk70;
    char pad74[0x4C];
    GuestPtr unkC0;
} BattleCommandStartCameraPathEffectInnerPayload;

typedef struct {
    BattleCommandPutmodelMinusStartCopy copy;
    BattleCommandStartCameraPathEffectInnerPayload *unk4C;
} BattleCommandStartCameraPathEffectPayload;

typedef struct { char pad0[0x24]; BattleCommandStartCameraPathEffectPayload *unk24; } BattleCommandStartCameraPathEffectNode;

typedef struct { char bytes[0x1A8]; } BattleCommandStartEffectTaskInnerCopy;

typedef struct {
    char pad0[0x8];
    int unk8;
    char padC[0x19C];
} BattleCommandStartEffectTaskArg0Inner;

typedef struct {
    char pad0[0x4];
    GuestPtr unk4;
    char pad8[0x14];
    BattleCommandStartEffectTaskInnerCopy copy;
} BattleCommandStartEffectTaskChildPayload;

typedef struct {
    BattleCommandParticleSprStartSnapshot snapshot;
    BattleCommandStartEffectTaskChildPayload *unk4C;
} BattleCommandStartEffectTaskPayload;

typedef struct { char pad0[0x24]; BattleCommandStartEffectTaskPayload *unk24; } BattleCommandStartEffectTaskNode;

typedef struct {
    char pad0[0x4];
    GuestPtr unk4;
    char pad8[0xE4];
    GuestPtr unkEC;
} BattleCommandStageLightStartPayload;

typedef struct { char pad0[0x24]; BattleCommandStageLightStartPayload *unk24; } BattleCommandStageLightStartNode;

typedef struct {
    char pad0[0x4];
    GuestPtr target4;
    char pad8[0xA0];
    GuestPtr sourceA8;
} BattleCommandPointLightStartPayload;

typedef struct { char pad0[0x24]; BattleCommandPointLightStartPayload *payload24; } BattleCommandPointLightStartNode;

typedef struct Fn8003DAD0Node Fn8003DAD0Node;

typedef struct Fn8003DB34Node Fn8003DB34Node;

typedef struct BattleResourceIdFormatNameDigits {
    s8 digits[4];
} BattleResourceIdFormatNameDigits;

typedef struct BattleCommandParamsApplyToActorItem {
    s16 kind_00;
    s16 slot_02;
    s16 sub_04;
} BattleCommandParamsApplyToActorItem;

typedef struct BattleCommandParamsApplyToActorActor {
    u8 pad_00[6];
    s16 kind_06;
    s16 sub_08;
    u8 pad_0A[0x40];
    s16 alt_kind_4A;
    s16 alt_sub_4C;
    u8 pad_4E[8];
    s16 extra_kind_56;
    s16 extra_sub_58;
    u8 pad_5A[0x92];
    u32 flags_EC;
} BattleCommandParamsApplyToActorActor;

typedef struct BattleStvStartNextLoadPayload {
    u32 flags_00;
    u8 pad_04[0x68];
    char name_6C[0x40];
} BattleStvStartNextLoadPayload;

typedef struct BattleStvStartNextLoadTask {
    u8 pad_00[0x24];
    BattleStvStartNextLoadPayload *payload_24;
} BattleStvStartNextLoadTask;

typedef struct BattleStvLoadTaskCreateDefaultNode {
    u8 pad_00[0x24];
    char *payload_24;
} BattleStvLoadTaskCreateDefaultNode;

typedef struct BattleStvLoadTaskCreateIndexedPayload {
    u32 flags_00;
    u8 pad_04[0x68];
    char name_6c[0x10];
    char secondary_name_7c[0x30];
} BattleStvLoadTaskCreateIndexedPayload;

typedef struct BattleStvLoadTaskCreateIndexedNode {
    u8 pad_00[0x24];
    BattleStvLoadTaskCreateIndexedPayload *payload_24;
} BattleStvLoadTaskCreateIndexedNode;

typedef struct BattleStvLoadTaskPayload {
    u32 flags_00;
    u8 pad_04[4];
    GuestPtr operation_08;
    u8 pad_0C[0x20];
    char name_2c[0x40];
    char names_6c[2][0x10];
    s16 index_8c;
    u8 pad_8e[0x0E];
    GuestPtr resource_9c;
} BattleStvLoadTaskPayload;

typedef struct BattleStvLoadTaskTask {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A[0x0A];
    BattleStvLoadTaskPayload *payload_24;
} BattleStvLoadTaskTask;

typedef struct BattleMusicPickCategoryState {
    s16 mode;
    s16 value;
} BattleMusicPickCategoryState;

typedef struct BattleMusicPickCategoryObjectState {
    BattleMusicPickCategoryState *state;
} BattleMusicPickCategoryObjectState;

typedef struct BattleStreamWaitCachedPayload {
    s8 index_00;
    char pad_01[0x17];
} BattleStreamWaitCachedPayload;

typedef struct BattleStreamWaitCachedTask {
    char pad_00[0x18];
    unsigned char flags_18;
    char pad_19[0x0B];
    BattleStreamWaitCachedPayload *payload_24;
} BattleStreamWaitCachedTask;

typedef struct BattleStreamStopActorData {
    s8 selector_00;
    s8 variant_01;
    s16 first_02;
    s16 second_04;
    s16 value_06;
    s16 value_08;
    char pad_0A[6];
    s16 mode_10;
} BattleStreamStopActorData;

typedef struct BattleStreamStopActorPayload {
    char pad_00[0x4C];
    BattleStreamStopActorData *data_4C;
} BattleStreamStopActorPayload;

typedef struct BattleStreamStopActorNode {
    char pad_00[0x24];
    s8 *index_24;
} BattleStreamStopActorNode;

typedef struct BattleSoundFormatFileNameValue {
    char pad_00[0x0C];
    s8 mode_0C;
    char pad_0D[0x23];
    void *resource_30;
} BattleSoundFormatFileNameValue;

typedef struct BattleSoundFormatFileNamePayload {
    char pad_00[2];
    s16 state_02;
    char pad_04[0x294];
    GuestPtr field_298;
} BattleSoundFormatFileNamePayload;

typedef struct BattleSoundFormatFileNameInner {
    char pad_00[0x10];
    GuestPtr value_10;
    char pad_14[0x38];
    BattleSoundFormatFileNamePayload *payload_4C;
} BattleSoundFormatFileNameInner;

typedef struct BattleSoundFormatFileNameObject {
    char pad_00[0x24];
    BattleSoundFormatFileNameInner *inner_24;
} BattleSoundFormatFileNameObject;

typedef struct Value {
    char pad_00[0x0C];
    char value_0C;
} Value;

typedef struct Context {
    char pad_00[0x24];
    BattleObject *inner_24;
} Context;

typedef struct BattleSoundIdForActorActionValue {
    char pad_00[0x0C];
    s8 value_0C;
} BattleSoundIdForActorActionValue;

typedef struct BattleSoundIdForActorActionEntry {
    char pad_00[2];
    s16 state_02;
    char pad_04[2];
    s16 state_06;
} BattleSoundIdForActorActionEntry;

typedef struct BattleSoundIdForActorActionInner {
    char pad_00[0x10];
    GuestPtr value_10;
    char pad_14[0x38];
    BattleSoundIdForActorActionEntry *entry_4C;
} BattleSoundIdForActorActionInner;

typedef struct BattleActorRequestVoiceForModeState {
    char pad_00_50[0x50];
    u32 flags_50;
    char pad_54[0x9C];
    u32 flags_F0;
} BattleActorRequestVoiceForModeState;

typedef struct BattleActorRequestVoiceForModeInner {
    char pad_00[0x4C];
    BattleActorRequestVoiceForModeState *state_4C;
} BattleActorRequestVoiceForModeInner;

typedef struct BattleVoiceOpenStreamData {
    s8 selector_00;
    s8 variant_01;
    s16 first_02;
    s16 second_04;
} BattleVoiceOpenStreamData;

typedef struct BattleVoiceOpenStreamInner {
    char pad_00[0x4C];
    BattleVoiceOpenStreamData *data_4C;
} BattleVoiceOpenStreamInner;

typedef struct BattleVoiceIsReadyInner {
    s8 entry_state;
    char inner_01[0x05];
    signed short state_06;
} BattleVoiceIsReadyInner;

typedef struct BattleVoiceIsReadyPayload {
    char payload_00[0x4C];
    BattleVoiceIsReadyInner *inner;
} BattleVoiceIsReadyPayload;

typedef struct BattleActiveStateEventPublishState {
    s8 selector_00;
    char pad_01[3];
    u8 object_index_04;
    char pad_05[1];
    s16 mode_06;
    char pad_08[0x40];
    s8 selector_48;
    s16 state_4A;
    char pad_4C[0xA0];
    u32 flags_EC;
} BattleActiveStateEventPublishState;

typedef struct BattleActiveStateEventPublishMiddle {
    char pad_00[0x4C];
    BattleActiveStateEventPublishState *state_4C;
} BattleActiveStateEventPublishMiddle;

typedef struct BattleSoundIdForMemberActionObject {
    char pad_00[0x24];
    BattleObject *middle_24;
} BattleSoundIdForMemberActionObject;

typedef struct BattleSoundIdFromCommandTablePayload {
    char pad_00[0x24];
    s16 value_24;
    s16 value_26;
    s16 value_28;
} BattleSoundIdFromCommandTablePayload;

typedef struct BattleSoundIdFromCommandTableRecord {
    char pad_00[0x0C];
    GuestPtr payload;
} BattleSoundIdFromCommandTableRecord;

typedef struct BattleSoundIdFromCommandTableData {
    char pad_00[0x30];
    BattleSoundIdFromCommandTableRecord *records;
} BattleSoundIdFromCommandTableData;

typedef struct BattleSoundIdFromCommandTableObject {
    char pad_00[0x24];
    BattleObject *middle_24;
} BattleSoundIdFromCommandTableObject;

_Static_assert(sizeof(BattleCommandReviveStopStartPayload) == 0xC, "the payload keeps its retail layout and size");
_Static_assert(sizeof(BattleCommandSysCamera2StartPayload) == 0xB8, "the payload keeps its retail layout and size");
_Static_assert(sizeof(BattleCommandExtCharaStartPayload) == 0x24, "the payload keeps its retail layout and size");
_Static_assert(sizeof(BattleCommandScreenEffStartPayload) == 0x40, "the payload keeps its retail layout and size");
_Static_assert(sizeof(BattleCommandHighShdStartPayload) == 0x3C, "the payload keeps its retail layout and size");
_Static_assert(__builtin_offsetof(BattleCommandPutmodelMinusStartChild, unk4) == 0x4, "the child record keeps retail offsets (decision 0010)");
_Static_assert(__builtin_offsetof(BattleCommandPutmodelMinusStartChild, unk68) == 0x68, "the child record keeps retail offsets (decision 0010)");
_Static_assert(sizeof(BattleCommandPutmodelMinusStartChild) == 0x6C, "the child record keeps its retail size");
_Static_assert(__builtin_offsetof(BattleCommandPutmodelMinusStartPayload, unk4C) == 0x50, "the child is the payload's host pointer at +0x50 (battle_object.h)");
_Static_assert(__builtin_offsetof(BattleCommandDuplimotionStartChild, unk10) == 0x10, "the child record keeps retail offsets (decision 0010)");
_Static_assert(__builtin_offsetof(BattleCommandDuplimotionStartChild, unk14) == 0x14, "the child record keeps retail offsets (decision 0010)");
_Static_assert(sizeof(BattleCommandDuplimotionStartChild) == 0x18, "the child record keeps its retail size");
_Static_assert(__builtin_offsetof(BattleCommandDuplimotionStartPayload, unk4C) == 0x50, "the child is the payload's host pointer at +0x50 (battle_object.h)");
_Static_assert(sizeof(BattleCommandStageLight2StartPayload) == 0xF4, "the payload keeps its retail layout and size");
_Static_assert(sizeof(BattleCommandMagicHaichi2StartPayload) == 0xA8, "the payload keeps its retail layout and size");
_Static_assert(sizeof(BattleCommandCrewWazaStartPayload) == 0x40, "the payload's host view is 0x40 bytes");
_Static_assert(__builtin_offsetof(BattleCommandCrewWazaStartNode, unk24) == __builtin_offsetof(SkiesTask, slots),
               "the payload is slot 0 of the host task header");
_Static_assert(__builtin_offsetof(BattleCommandPutmodelMinusStartInner, unk4C) == 0x50, "the battle state is host +0x50");
_Static_assert(__builtin_offsetof(BattleCommandPutmodelMinusStartArg0, unkC) == 0x0C, "the params word is retail +0x0C of the resource entry");
_Static_assert(sizeof(BattleCommandPartsSwitchStartPayload) == 0x14, "the payload keeps its retail layout and size");
_Static_assert(__builtin_offsetof(BattleCommandGattaiHaichiStartPayload, unk4) == 0x04, "the actor task is the retail +0x04 word");
_Static_assert(__builtin_offsetof(BattleCommandGattaiHaichiStartPayload, unk4C) == 0x50, "the params are the payload's host pointer at +0x50 (battle_object.h)");
_Static_assert(__builtin_offsetof(BattleCommandUpsmokeDxStartChild, unk8) == 0x8, "the child record keeps retail offsets (decision 0010)");
_Static_assert(__builtin_offsetof(BattleCommandUpsmokeDxStartChild, unk10) == 0x10, "the child record keeps retail offsets (decision 0010)");
_Static_assert(sizeof(BattleCommandUpsmokeDxStartChild) == 0x14, "the child record keeps its retail size");
_Static_assert(__builtin_offsetof(BattleCommandUpsmokeDxStartPayload, unk4C) == 0x50, "the child is the payload's host pointer at +0x50 (battle_object.h)");
_Static_assert(sizeof(BattleCommandCallCharaStartPayload) == 0x38, "the payload is battle_command_call_chara_task's host view");
_Static_assert(__builtin_offsetof(BattleCommandCallCharaStartPayload, unk20) == 0x30, "the wait record is host +0x30");
_Static_assert(__builtin_offsetof(BattleCommandCallCharaStartNode, unk24) == __builtin_offsetof(SkiesTask, slots),
               "the payload is slot 0 of the host task header");
_Static_assert(__builtin_offsetof(BattleCommandPutmodelSpStartPayload, unk4C) == 0x50, "the child is the payload's host pointer at +0x50 (battle_object.h)");
_Static_assert(sizeof(BattleCommandCharaUvStartPayload) == 0x10, "the payload keeps its retail layout and size");
_Static_assert(__builtin_offsetof(BattleCommandMotionBindPlusStartChild, unk4) == 0x4, "the child record keeps retail offsets (decision 0010)");
_Static_assert(__builtin_offsetof(BattleCommandMotionBindPlusStartChild, unk34) == 0x34, "the child record keeps retail offsets (decision 0010)");
_Static_assert(sizeof(BattleCommandMotionBindPlusStartChild) == 0x38, "the child record keeps its retail size");
_Static_assert(__builtin_offsetof(BattleCommandMotionBindPlusStartPayload, unk4C) == 0x50, "the child is the payload's host pointer at +0x50 (battle_object.h)");
_Static_assert(sizeof(BattleCommandEnvtexfadeStartPayload) == 0x58, "the payload keeps its retail 0x58 bytes (battle_command_fade_model_task)");
_Static_assert(sizeof(BattleCommandTexcopymodelStartPayload) == 0x64, "the payload keeps its retail layout and size");
_Static_assert(sizeof(BattleCommandScreenBullerStartPayload) == 0xB8, "the payload keeps its retail layout and size");
_Static_assert(sizeof(BattleCommandMotionPause2StartPayload) == 0x6C, "the payload keeps its retail layout and size");
_Static_assert(__builtin_offsetof(BattleCommandMotionBindStartPayload, unk4C) == 0x50, "the child is the payload's host pointer at +0x50 (battle_object.h)");
_Static_assert(sizeof(BattleCommandCameraEffectStartPayload) == 0x28, "the payload keeps its retail layout and size");
_Static_assert(sizeof(BattleCommandPulPackStartPayload) == 0x3C, "the payload keeps its retail layout and size");
_Static_assert(sizeof(BattleCommandDragonmoveStartPayload) == 0xC, "the payload keeps its retail layout and size");
_Static_assert(sizeof(BattleCommandMagicHaichiStartPayload) == 0x94, "the payload keeps its retail layout and size");
_Static_assert(__builtin_offsetof(BattleCommandTexscreenexStartInner_payload, unk4) == 0x4, "the child record keeps retail offsets (decision 0010)");
_Static_assert(__builtin_offsetof(BattleCommandTexscreenexStartInner_payload, unk14) == 0x14, "the child record keeps retail offsets (decision 0010)");
_Static_assert(sizeof(BattleCommandTexscreenexStartInner_payload) == 0x18, "the child record keeps its retail size");
_Static_assert(__builtin_offsetof(BattleCommandTexscreenexStartPayload, unk4C) == 0x50, "the child is the payload's host pointer at +0x50 (battle_object.h)");
_Static_assert(sizeof(BattleCommandOffsetMoveStartPayload) == 0x28, "the payload's host view is 0x28 bytes");
_Static_assert(__builtin_offsetof(BattleCommandOffsetMoveStartPayload, unk4) == 0x08, "the actor is host +0x08");
_Static_assert(__builtin_offsetof(BattleCommandOffsetMoveStartPayload, unk14) == 0x20, "the params are host +0x20");
_Static_assert(__builtin_offsetof(BattleCommandOffsetMoveStartNode, unk24) == __builtin_offsetof(SkiesTask, slots),
               "the payload is slot 0 of the host task header");
_Static_assert(sizeof(BattleCommandRangeFadeStartPayload) == 0x24, "the payload keeps its retail layout and size");
_Static_assert(sizeof(BattleCommandSeRequestStartPayload) == 0x10, "the payload keeps its retail layout and size");
_Static_assert(__builtin_offsetof(BattleCommandSeRequestStartPayload, unk8) == 0x8, "the child record keeps retail offsets (decision 0010)");
_Static_assert(__builtin_offsetof(BattleCommandSeRequestStartPayload, unkC) == 0xC, "the child record keeps retail offsets (decision 0010)");
_Static_assert(sizeof(BattleCommandSeRequestStartPayload) == 0x10, "the child record keeps its retail size");
_Static_assert(__builtin_offsetof(BattleCommandZoomScreenStartPayload, unk4C) == 0x50, "the child is the payload's host pointer at +0x50 (battle_object.h)");
_Static_assert(__builtin_offsetof(BattleCommandParticleSprStartChild_payload, unk4) == 0x4, "the child record keeps retail offsets (decision 0010)");
_Static_assert(__builtin_offsetof(BattleCommandParticleSprStartChild_payload, unk2C) == 0x2C, "the child record keeps retail offsets (decision 0010)");
_Static_assert(sizeof(BattleCommandParticleSprStartChild_payload) == 0x30, "the child record keeps its retail size");
_Static_assert(__builtin_offsetof(BattleCommandParticleSprStartPayload, unk4C) == 0x50, "the child is the payload's host pointer at +0x50 (battle_object.h)");
_Static_assert(sizeof(BattleCommandConeColisionStartPayload) == 0x48, "the payload keeps its retail layout and size");
_Static_assert(sizeof(BattleCommandScreenshotStartPayload) == 0x90, "the payload keeps its retail layout and size");
_Static_assert(__builtin_offsetof(Config, start) == 0x14, "the config keeps retail offsets");
_Static_assert(__builtin_offsetof(Config, groups) == 0x146, "the config keeps retail offsets");
_Static_assert(__builtin_offsetof(Config, radius) == 0x148, "the config keeps retail offsets");
_Static_assert(__builtin_offsetof(State, owner) == 0x24, "the instance state keeps retail offsets");
_Static_assert(__builtin_offsetof(State, config) == 0x40, "the instance state keeps retail offsets");
_Static_assert(sizeof(State) == 0x44, "the instance state keeps its retail size");
_Static_assert(__builtin_offsetof(Payload, state) == 0x50, "the state is the payload's host pointer at +0x50 (battle_object.h)");
_Static_assert(__builtin_offsetof(Payload, model) == __builtin_offsetof(BattleObject, tail_58), "retail +0x50 is the tail at host +0x58");
_Static_assert(sizeof(Payload) == sizeof(BattleObject), "the payload has the host battle object shape");
_Static_assert(sizeof(BattleCommandIconControllStartPayload) == 0xC, "the payload keeps its retail layout and size");
_Static_assert(sizeof(BattleCommandModelBindStartPayload) == 0x28, "the payload keeps its retail layout and size");
_Static_assert(sizeof(BattleCommandCharaPressStartPayload) == 0x4C, "the payload keeps its retail layout and size");
_Static_assert(sizeof(BattleCommandPauseRangeStartPayload) == 0x38, "the payload keeps its retail layout and size");
_Static_assert(__builtin_offsetof(BattleCommandThunderStartChild, unk4) == 0x4, "the child record keeps retail offsets (decision 0010)");
_Static_assert(__builtin_offsetof(BattleCommandThunderStartChild, unk3C) == 0x3C, "the child record keeps retail offsets (decision 0010)");
_Static_assert(sizeof(BattleCommandThunderStartChild) == 0x40, "the child record keeps its retail size");
_Static_assert(__builtin_offsetof(BattleCommandThunderStartPayload, unk4C) == 0x50, "the child is the payload's host pointer at +0x50 (battle_object.h)");
_Static_assert(__builtin_offsetof(BattleCommandTargetModelStartChildPayload, unk8) == 0x8, "the child record keeps retail offsets (decision 0010)");
_Static_assert(sizeof(BattleCommandTargetModelStartChildPayload) == 0x8C, "the child record keeps its retail size");
_Static_assert(__builtin_offsetof(BattleCommandTargetModelStartPayload, unk4C) == 0x50, "the child is the payload's host pointer at +0x50 (battle_object.h)");
_Static_assert(__builtin_offsetof(BattleCommandFadeModelStartChildPayload, unk4) == 0x4, "the child record keeps retail offsets (decision 0010)");
_Static_assert(sizeof(BattleCommandFadeModelStartChildPayload) == 0xAC, "the child record keeps its retail size");
_Static_assert(__builtin_offsetof(BattleCommandFadeModelStartPayload, unk4C) == 0x50, "the child is the payload's host pointer at +0x50 (battle_object.h)");
_Static_assert(__builtin_offsetof(BattleCommandCharashadowStartChild, unk4) == 0x4, "the child record keeps retail offsets (decision 0010)");
_Static_assert(__builtin_offsetof(BattleCommandCharashadowStartChild, unk18) == 0x18, "the child record keeps retail offsets (decision 0010)");
_Static_assert(sizeof(BattleCommandCharashadowStartChild) == 0x1C, "the child record keeps its retail size");
_Static_assert(__builtin_offsetof(BattleCommandCharashadowStartPayload, unk4C) == 0x50, "the child is the payload's host pointer at +0x50 (battle_object.h)");
_Static_assert(sizeof(BattleCommandSetCommandStartPayload) == 0x2C, "the payload keeps its retail layout and size");
_Static_assert(__builtin_offsetof(BattleCommandUpsmokeStartChild, unk4) == 0x4, "the child record keeps retail offsets (decision 0010)");
_Static_assert(sizeof(BattleCommandUpsmokeStartChild) == 0x6C, "the child record keeps its retail size");
_Static_assert(__builtin_offsetof(BattleCommandUpsmokeStartPayload, unk4C) == 0x50, "the child is the payload's host pointer at +0x50 (battle_object.h)");
_Static_assert(__builtin_offsetof(BattleCommandUpsmokeExStartChild, unk4) == 0x4, "the child record keeps retail offsets (decision 0010)");
_Static_assert(__builtin_offsetof(BattleCommandUpsmokeExStartChild, unk8C) == 0x8C, "the child record keeps retail offsets (decision 0010)");
_Static_assert(sizeof(BattleCommandUpsmokeExStartChild) == 0x90, "the child record keeps its retail size");
_Static_assert(__builtin_offsetof(BattleCommandUpsmokeExStartPayload, unk4C) == 0x50, "the child is the payload's host pointer at +0x50 (battle_object.h)");
_Static_assert(__builtin_offsetof(BattleCommandUpcircleStartChild, unk4) == 0x4, "the child record keeps retail offsets (decision 0010)");
_Static_assert(sizeof(BattleCommandUpcircleStartChild) == 0x54, "the child record keeps its retail size");
_Static_assert(__builtin_offsetof(BattleCommandUpcircleStartPayload, unk4C) == 0x50, "the child is the payload's host pointer at +0x50 (battle_object.h)");
_Static_assert(__builtin_offsetof(BattleCommandUpcircleexStartChild, unk4) == 0x4, "the child record keeps retail offsets (decision 0010)");
_Static_assert(sizeof(BattleCommandUpcircleexStartChild) == 0x7C, "the child record keeps its retail size");
_Static_assert(__builtin_offsetof(BattleCommandUpcircleexStartPayload, unk4C) == 0x50, "the child is the payload's host pointer at +0x50 (battle_object.h)");
_Static_assert(__builtin_offsetof(BattleCommandSmokeStartChild, unk8) == 0x8, "the child record keeps retail offsets (decision 0010)");
_Static_assert(sizeof(BattleCommandSmokeStartChild) == 0x184, "the child record keeps its retail size");
_Static_assert(__builtin_offsetof(BattleCommandSmokeStartPayload, unk4C) == 0x50, "the child is the payload's host pointer at +0x50 (battle_object.h)");
_Static_assert(__builtin_offsetof(BattleCommandSparcModelStartChildPayload, unk4) == 0x4, "the child record keeps retail offsets (decision 0010)");
_Static_assert(sizeof(BattleCommandSparcModelStartChildPayload) == 0x18C, "the child record keeps its retail size");
_Static_assert(__builtin_offsetof(BattleCommandSparcModelStartPayload, unk4C) == 0x50, "the child is the payload's host pointer at +0x50 (battle_object.h)");
_Static_assert(sizeof(BattleCommandPutcopymodelStartPayload) == 0x64, "the payload keeps its retail layout and size");
_Static_assert(__builtin_offsetof(BattleCommandTexchangeStartChild, unk0) == 0x0, "the child record keeps retail offsets (decision 0010)");
_Static_assert(__builtin_offsetof(BattleCommandTexchangeStartChild, unk4) == 0x4, "the child record keeps retail offsets (decision 0010)");
_Static_assert(sizeof(BattleCommandTexchangeStartChild) == 0x8, "the child record keeps its retail size");
_Static_assert(__builtin_offsetof(BattleCommandTexchangeStartPayload, unk4C) == 0x50, "the child is the payload's host pointer at +0x50 (battle_object.h)");
_Static_assert(__builtin_offsetof(BattleCommandPolywallStartChild, unk8) == 0x8, "the child record keeps retail offsets (decision 0010)");
_Static_assert(__builtin_offsetof(BattleCommandPolywallStartChild, unk50) == 0x50, "the child record keeps retail offsets (decision 0010)");
_Static_assert(sizeof(BattleCommandPolywallStartChild) == 0x54, "the child record keeps its retail size");
_Static_assert(__builtin_offsetof(BattleCommandPolywallStartPayload, unk4C) == 0x50, "the child is the payload's host pointer at +0x50 (battle_object.h)");
_Static_assert(sizeof(BattleCommandCharaColorStartPayload) == 0x10, "the payload keeps its retail layout and size");
_Static_assert(__builtin_offsetof(BattleCommandTargetSprStartChild_payload, unk8) == 0x8, "the child record keeps retail offsets (decision 0010)");
_Static_assert(__builtin_offsetof(BattleCommandTargetSprStartChild_payload, unk34) == 0x34, "the child record keeps retail offsets (decision 0010)");
_Static_assert(sizeof(BattleCommandTargetSprStartChild_payload) == 0x38, "the child record keeps its retail size");
_Static_assert(__builtin_offsetof(BattleCommandTargetSprStartPayload, unk4C) == 0x50, "the child is the payload's host pointer at +0x50 (battle_object.h)");
_Static_assert(__builtin_offsetof(BattleCommandFacechangeStartChild_payload, unk4) == 0x4, "the child record keeps retail offsets (decision 0010)");
_Static_assert(sizeof(BattleCommandFacechangeStartChild_payload) == 0x124, "the child record keeps its retail size");
_Static_assert(__builtin_offsetof(BattleCommandFacechangeStartPayload, unk4C) == 0x50, "the child is the payload's host pointer at +0x50 (battle_object.h)");
_Static_assert(__builtin_offsetof(BattleCommandCharaBreakStartPayload, unk4C) == 0x50, "the child is the payload's host pointer at +0x50 (battle_object.h)");
_Static_assert(__builtin_offsetof(BattleCommandDraqmaHandStartChild_payload, unk4) == 0x4, "the child record keeps retail offsets (decision 0010)");
_Static_assert(__builtin_offsetof(BattleCommandDraqmaHandStartChild_payload, unk1C) == 0x1C, "the child record keeps retail offsets (decision 0010)");
_Static_assert(sizeof(BattleCommandDraqmaHandStartChild_payload) == 0x20, "the child record keeps its retail size");
_Static_assert(__builtin_offsetof(BattleCommandDraqmaHandStartPayload, unk4C) == 0x50, "the child is the payload's host pointer at +0x50 (battle_object.h)");
_Static_assert(__builtin_offsetof(BattleCommandHitWeaponStartChild_payload, unk8) == 0x8, "the child record keeps retail offsets (decision 0010)");
_Static_assert(sizeof(BattleCommandHitWeaponStartChild_payload) == 0x1A0, "the child record keeps its retail size");
_Static_assert(__builtin_offsetof(BattleCommandHitWeaponStartPayload, unk4C) == 0x50, "the child is the payload's host pointer at +0x50 (battle_object.h)");
_Static_assert(__builtin_offsetof(BattleCommandMoveModelStartChild_payload, unk4) == 0x4, "the child record keeps retail offsets (decision 0010)");
_Static_assert(sizeof(BattleCommandMoveModelStartChild_payload) == 0x1BC, "the child record keeps its retail size");
_Static_assert(__builtin_offsetof(BattleCommandMoveModelStartPayload, unk4C) == 0x50, "the child is the payload's host pointer at +0x50 (battle_object.h)");
_Static_assert(sizeof(BattleCommandRangehitStartPayload) == 0x30, "the payload's host view is 0x30 bytes");
_Static_assert(__builtin_offsetof(BattleCommandRangehitStartNode, unk24) == __builtin_offsetof(SkiesTask, slots),
               "the payload is slot 0 of the host task header");
_Static_assert(sizeof(BattleCommandCallEffectStartPayload) == 0x18, "the payload's host view is 0x18 bytes");
_Static_assert(__builtin_offsetof(BattleCommandCallEffectStartNode, unk24) == __builtin_offsetof(SkiesTask, slots),
               "the payload is slot 0 of the host task header");
_Static_assert(sizeof(BattleCommandParticleSprStartChild_payload) == 0x30, "the payload keeps its retail layout and size");
_Static_assert(sizeof(BattleCommandColisionBoxStartPayload) == 0x5C, "the payload keeps its retail layout and size");
_Static_assert(sizeof(BattleCommandStageFadeStartPayload) == 0x2C, "the payload keeps its retail layout and size");
_Static_assert(__builtin_offsetof(BattleCommandWeaponContStartInner, unk4C) == 0x50, "the state is the battle object's host pointer at +0x50 (battle_object.h)");
_Static_assert(__builtin_offsetof(BattleCommandWeaponContStartPayload, copy) == 0x14, "the payload keeps retail offsets");
_Static_assert(sizeof(BattleCommandWeaponContStartPayload) == 0x3C, "the payload keeps its retail size");
_Static_assert(sizeof(BattleCommandMotionPauseStartPayload) == 0x6C, "the payload keeps its retail layout and size");
_Static_assert(__builtin_offsetof(BattleCommandPutmodelMinusStartArg0, unkC) == 0x0C, "the match entry keeps retail layout: params at +0x0C");
_Static_assert(__builtin_offsetof(BattleCommandStartTrailEffectPayload, unk4C) == 0x50, "the child is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(BattleCommandStartTrailEffectInner, unk4C) == 0x50, "the state is the battle object's host pointer at +0x50");
_Static_assert(sizeof(BattleCommandStartTrailEffectChild) == 0x70, "the child record keeps its retail 0x70 bytes");
_Static_assert(__builtin_offsetof(BattleCommandStartTrailEffectChild, copy) == 0x20, "the params copy is at retail +0x20");
_Static_assert(__builtin_offsetof(BattleCommandStartModelTaskHeader, unk4C) == 0x50, "the state is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(BattleCommandStartModelTaskPayload, unk4C) == 0x50, "the child is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(BattleCommandStartModelTaskChild, block18) == 0x18, "the child keeps retail offsets");
_Static_assert(sizeof(BattleCommandStartModelTaskChild) <= 0x50, "the child fits its retail 0x50 bytes");
_Static_assert(__builtin_offsetof(BattleCommandPutmodelMinusStartInner, unk4C) == 0x50, "the state is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(BattleCommandStartCameraPathEffectPayload, unk4C) == 0x50, "the work record is the battle object's host pointer at +0x50");
_Static_assert(sizeof(BattleCommandStartCameraPathEffectInnerPayload) == 0xC4, "the work record keeps its retail 0xC4 bytes");
_Static_assert(__builtin_offsetof(BattleCommandStartEffectTaskPayload, unk4C) == 0x50, "the child is the battle object's host pointer at +0x50");
_Static_assert(sizeof(BattleCommandStartEffectTaskChildPayload) == 0x1C4, "the child keeps its retail 0x1C4 bytes");
_Static_assert(__builtin_offsetof(BattleCommandStartEffectTaskChildPayload, copy) == 0x1C, "the params copy is at retail +0x1C");
_Static_assert(sizeof(BattleCommandStageLightStartPayload) == 0xF0, "the payload keeps its retail layout and size");
_Static_assert(sizeof(BattleCommandPointLightStartPayload) == 0xAC, "the payload keeps its retail layout and size");
_Static_assert(__builtin_offsetof(BattleStvStartNextLoadTask, payload_24) == __builtin_offsetof(SkiesTask, slots),
               "the payload is slot 0 of the host task header");
_Static_assert(sizeof(BattleStvLoadTaskPayload) == 0xA0, "the payload view keeps retail offsets (0xAC allocated)");
_Static_assert(__builtin_offsetof(BattleStvLoadTaskPayload, names_6c) == 0x6C, "the names are retail +0x6C");
_Static_assert(__builtin_offsetof(BattleStvLoadTaskPayload, resource_9c) == 0x9C, "the buffer is retail +0x9C");
_Static_assert(__builtin_offsetof(BattleStvLoadTaskTask, payload_24) == __builtin_offsetof(SkiesTask, slots),
               "the payload is slot 0 of the host task header");
_Static_assert(__builtin_offsetof(BattleStreamWaitCachedTask, payload_24) == __builtin_offsetof(SkiesTask, slots),
               "the payload is slot 0 of the host task header");
_Static_assert(__builtin_offsetof(BattleStreamStopActorPayload, data_4C) == 0x50, "the battle state is host +0x50");
_Static_assert(sizeof(BattleSoundFormatFileNamePayload) == 0x29C, "the battle state keeps retail layout");
_Static_assert(__builtin_offsetof(BattleSoundFormatFileNameInner, payload_4C) == 0x50, "the state is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(BattleSoundFormatFileNameObject, inner_24) == 0x28, "slot 0 of the host task header (task.h)");
_Static_assert(__builtin_offsetof(Context, inner_24) == 0x28, "slot 0 of the host task header (task.h)");
_Static_assert(__builtin_offsetof(BattleSoundIdForActorActionInner, entry_4C) == 0x50, "the state is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(BattleVoiceOpenStreamInner, data_4C) == 0x50, "the battle state is host +0x50");
_Static_assert(__builtin_offsetof(BattleVoiceIsReadyPayload, inner) == 0x50, "the battle state is host +0x50");
_Static_assert(__builtin_offsetof(BattleSoundIdForMemberActionObject, middle_24) == 0x28, "slot 0 of the host task header (task.h)");
_Static_assert(sizeof(BattleSoundIdFromCommandTableRecord) == sizeof(BattleResourceEntry), "a resource entry keeps its retail 0x10 bytes");
_Static_assert(__builtin_offsetof(BattleSoundIdFromCommandTableObject, middle_24) == 0x28, "slot 0 of the host task header (task.h)");

extern char battle_task_null_message[];
extern char battle_task_misaligned_message[];
extern const char battle_resource_name_format[];
extern const char battle_resource_id_format[];
extern char battle_stv_strings[];
extern char battle_stv_bank_format[];
extern char battle_stv_default_bank_name[];
extern char battle_stv_indexed_bank_format[];
extern char battle_stv_path_format[];
extern char battle_stv_family_format[];
extern s16 battle_action_sound_ids[];
extern void *battle_piece_tasks[];
extern void *battle_character_tasks[];
extern BattleStageState battle_stage_state;
extern BattleGlobals battle_state;
extern BattleSlotsResetFromSnapshotWorkspace *battle_workspace_snapshot;
extern void *task_layer4;
extern BattleResourceIdFormatNameDigits lbl_803485D0;
extern const char lbl_80348618[];
extern const char lbl_80348620[];
extern const char lbl_80348628[];
extern const char lbl_80348630[];

extern s16 battle_action_id_range_group(s16 value);
extern int battle_match_list_predicate(void *value, int first, int second, int arg3, int arg4, int arg5, void *arg6);
extern int battle_match_table_find(BattleSoundIdFromCommandTableRecord *, int, int, s16, s16, s8, BattleSoundIdFromCommandTableRecord **);
extern int battle_ma_model_find_first(BattleSoundIdForMemberActionObject **out);
extern signed char battle_active_byte_value_normalised(u8 arg0);
extern void battle_attachment_model_task(void);
extern void battle_character_attachment_object(BattleCommandPutmodelMinusStartArg1 *arg0, int arg1, BattleCommandParticleSprStartSnapshot **snapshot);
extern int battle_route_key_classify(s16 selector, s16 value);
extern int battle_object_is_ma_model(void *value);
extern int battle_actor_state_allows_mode(SkiesTask *object);
extern int battle_actor_route_available(s16 first, s16 second, void *task);
extern int battle_name_classify_six_pairs(void *arg0);
extern SkiesTask *battle_character_find_by_id(int index);
extern BattleSoundIdForMemberActionObject *battle_character_find_by_id_or_first(s8 index);
extern int battle_character_model_name_format(char *out, s16 value, s16 mode);
extern int battle_model_reference_load_by_id(int arg0, BattleCommandPutmodelMinusStartCopy *copy);
extern void battle_sprite_ring_rotating_task(void);
extern void battle_homing_projectile_emitter_task(void);
extern void battle_projectile_spawner_task(void);
extern void battle_model_projectile_task(void);
extern void battle_particle_group_spawn_two_level(void);
extern void battle_command_set_command_task(void);
extern void battle_particle_burst_emitter_task(void);
extern void battle_animated_sprite_ring_task(void);
extern void battle_rising_sprite_ring_task(void);
extern void battle_drifting_animated_sprite_task(void);
extern void battle_attached_effect_model_task(void);
extern void battle_command_effect_model_task(void);
extern void battle_configured_effect_model_task(void);
extern void battle_scrolling_overlay_task(void);
extern void battle_parse_save_command_name(char *name, u32 *handle);
extern void battle_beam_effect_task(void);
extern void battle_texture_flash_task(void);
extern void battle_character_colour_flash_task(void);
extern void battle_command_task_four_timed_actions(void);
extern void battle_texture_animation_effect_task(void);
extern void battle_orbiting_effect_task(void);
extern void battle_command_weapon_cont_task(void);
extern void battle_weapon_effect_controller_task(void);
extern void battle_target_sweep_task(void);
extern void battle_command_motion_pause_task(void);
extern void battle_trail_ribbon_task(void);
extern void battle_four_point_quad_task(void);
extern void battle_command_chara_color_task(void);
extern void battle_effect_copy_texture_to_character(void);
extern void battle_command_draqma_hand_task(void);
extern void battle_expanding_ring_task(void);
extern void battle_camera_path_effect_task(void);
extern void battle_command_stage_light_task(void);
extern void battle_command_point_light_task(void);
extern void battle_command_chara_fade_task(void);
extern void battle_command_ranbu_haichi_task(void);
extern void battle_command_stage_color_task(void);
extern void battle_command_timed_actor_selection_task(void);
extern void battle_command_system_camera_task(void);
extern void battle_command_area_effect_task(void);
extern void battle_command_charashadow_task(void);
extern void battle_command_set_pause_ex_task(void);
extern void battle_command_set_pause_task(void);
extern void battle_command_chara_break_task(void);
extern void battle_command_offset_move_task(void);
extern void battle_command_range_fade_task(void);
extern void battle_command_se_request_task(void);
extern void battle_command_debug_frame_task(void);
extern void battle_command_zoom_screen_task(void);
extern void battle_command_particle_spr_task(void);
extern void battle_command_sweeping_hit_area_task(void);
extern void battle_command_screenshot_task(void);
extern void battle_command_rising_particles_task(Task *);
extern void battle_command_icon_controll_task(void);
extern void battle_command_hold_at_attachment_task(void);
extern void battle_command_chara_press_task(void);
extern void battle_command_pause_range_task(void);
extern void battle_command_park_members_task(void);
extern void battle_command_particle_burst_task(void);
extern void battle_command_call_chara_task(void);
extern void battle_attached_effect_task(void);
extern void battle_command_node_colour_animation_task(void);
extern void battle_effect_hold_member_task(void);
extern void battle_command_fade_model_task(void);
extern void battle_command_copy_texture_task(void);
extern void battle_command_screen_buller_task(void);
extern void battle_command_motion_pause2_task(void);
extern void battle_effect_hold_source_actor_task(void);
extern void battle_command_camera_effect_task(void);
extern void battle_command_tokushutaiki_task(void);
extern void battle_command_dragonmove_task(void);
extern void battle_command_stream_set_task(void);
extern void battle_command_magic_haichi_task(void);
extern void battle_command_revive_stop_task(void);
extern void battle_command_all_fade_out_task(void);
extern void battle_command_sys_camera2_task(void);
extern void battle_command_ext_chara_task(void);
extern void battle_command_screen_eff_task(void);
extern void battle_command_pul_pack_task(void);
extern void battle_command_set_pose_task(void);
extern void battle_attached_effect_tweaked_task(void);
extern void battle_command_copy_pose_and_texture_task(void);
extern void battle_command_stage_light2_task(void);
extern void battle_command_gather_ring_task(void);
extern void battle_command_freeze_node_channels_task(void);
extern void battle_vector_copy_words(u32 *src, u32 *dst);
extern void arena_allocate_filled(void *out, int size, int value);
extern BattleSlotsResetFromSnapshotCopy *battle_descriptor_registry_entry(int index);
extern void battle_vector_copy(float *src, float *dst);
extern void battle_command_crew_waza_task(void);
extern void battle_crew_active_selectors_ordered(s8 *output);
extern int battle_previous_route_mapped(void);
extern void battle_stage_set_flag_4000000(int enable);
extern void *file_request_take_result(void *operation);
extern int file_request_is_complete(void *operation);
extern void *file_request_queue_read(char *name);
extern void debug_print_compiled_out(char *format, ...);
extern unsigned int audio_stream_request_mode1_large(int type, int rate, int channels, int arg3, int arg4, int arg5, const char *path);
extern int audio_stream_always_ready(unsigned int resource);
extern void audio_stream_start_by_handle(unsigned int resource);
extern int sound_handle_is_playing(unsigned int resource);
extern void sound_handle_set_volume(void *object, int value);
extern void sound_request_stop_by_id(u32 handle);
extern void *sound_effect_play(int kind, int selector, int value);
extern void sound_track_load_and_wait(void *buffer, void *handle, u32 size);
extern void sound_bank_load_and_wait(char *path);
extern BattleCommandReviveStopStartNode *task_set_task(void *pool, void (*callback)(void));
extern s32 fn_8025CB24(char *destination, const char *format, ...);
extern int game_rand(void);
extern void fn_8025F0B0(char *dst, const char *src);
extern char *fn_8025F120(char *dst, const char *src);
extern void *memset(void *ptr, int value, unsigned int size);

void battle_slots_reset_from_snapshot(void);
int battle_command_task_abort_check(BattleCommandTaskAbortCheckObj *obj, u8 *state);
void battle_stage_fades_reset(void);
int battle_command_revive_stop_start(BattleCommandReviveStopStartSource *source, BattleCommandReviveStopStartTarget *target);
int battle_command_all_fade_out_start(BattleCommandReviveStopStartSource *source, BattleCommandReviveStopStartTarget *target);
int battle_command_sys_camera2_start(BattleCommandReviveStopStartSource *source, BattleCommandReviveStopStartTarget *target);
int battle_command_ext_chara_start(BattleCommandReviveStopStartSource *source, BattleCommandReviveStopStartTarget *target);
int battle_command_screen_eff_start(BattleCommandReviveStopStartSource *source, BattleCommandReviveStopStartTarget *target);
int battle_command_high_shd_start(BattleCommandHighShdStartSource *source, SkiesTask *target);
int battle_command_putmodel_minus_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1);
int battle_command_duplimotion_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1);
int battle_command_stage_light2_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1);
int battle_command_magic_haichi2_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1);
int battle_command_crew_waza_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1);
int battle_command_parts_switch_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1);
int battle_command_gattai_haichi_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1);
int battle_command_upsmoke_dx_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1);
int battle_command_call_chara_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1);
int battle_command_putmodel_sp_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1);
int battle_command_chara_uv_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1);
int battle_command_motion_bind_plus_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1);
int battle_command_envtexfade_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1);
int battle_command_texcopymodel_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1);
int battle_command_screen_buller_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1);
int battle_command_motion_pause2_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1);
int battle_command_motion_bind_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1);
int battle_command_camera_effect_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1);
int battle_command_pul_pack_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1);
int battle_command_tokushutaiki_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1);
int battle_command_dragonmove_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1);
int battle_command_stream_set_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1);
int battle_command_magic_haichi_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1);
int battle_command_texscreenex_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1);
int battle_command_offset_move_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1);
int battle_command_range_fade_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1);
int battle_command_se_request_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1);
int battle_command_debug_frame_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1);
int battle_command_zoom_screen_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1);
int battle_command_particle_spr_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1);
int battle_command_cone_colision_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1);
int battle_command_screenshot_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1);
int battle_command_upsmoke_sp_start(Request *request, Task *owner);
int battle_command_icon_controll_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1);
int battle_command_model_bind_start(BattleCommandReviveStopStartSource *source, BattleCommandReviveStopStartTarget *target);
int battle_command_chara_press_start(BattleCommandReviveStopStartSource *source, BattleCommandReviveStopStartTarget *target);
int battle_command_pause_range_start(BattleCommandReviveStopStartSource *source, BattleCommandReviveStopStartTarget *target);
int battle_command_thunder_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1);
int battle_command_target_model_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1);
int battle_command_fade_model_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1);
int battle_command_charashadow_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1);
int battle_command_putmodel_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1);
int battle_command_texscreen_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1);
int battle_command_set_command_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1);
int battle_command_upsmoke_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1);
int battle_command_upsmoke_ex_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1);
int battle_command_upcircle_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1);
int battle_command_upcircleex_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1);
int battle_command_smoke_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1);
int battle_command_sparc_model_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1);
int battle_command_putcopymodel_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1);
int battle_command_texchange_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1);
int battle_command_polywall_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1);
int battle_command_chara_color_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1);
int battle_command_flairewing_handler(void);
int battle_command_target_spr_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1);
int battle_command_facechange_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1);
int battle_command_chara_break_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1);
int battle_command_draqma_hand_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1);
int battle_command_hit_weapon_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1);
int battle_command_move_model_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1);
int battle_command_system_camera_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1);
int battle_command_rangehit_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1);
int battle_command_call_effect_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1);
int battle_command_allhit_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1);
int battle_command_colision_box_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1);
int battle_command_stage_fade_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1);
int battle_command_ranbu_haichi_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1);
int battle_command_chara_fade_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1);
int battle_command_stage_color_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1);
int battle_command_weapon_cont_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandWeaponContStartArg1 *arg1);
int battle_command_motion_pause_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1);
int battle_command_start_trail_effect(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandStartTrailEffectArg1 *arg1);
int battle_command_start_model_task(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandStartModelTaskArg1 *arg1);
int battle_command_start_camera_path_effect(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1);
int battle_command_start_effect_task(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1);
int battle_command_stage_light_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1);
int battle_command_set_pause_ex_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1);
int battle_command_set_pause_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1);
int battle_command_point_light_start(BattleCommandReviveStopStartSource *source, BattleCommandReviveStopStartTarget *target);
Fn8003DAD0Node *battle_task_node_create(void (*callback)(void));
Fn8003DB34Node *battle_task_node_create_counted(void (*callback)(void));
s32 battle_resource_id_format_name(s32 value, char *destination);
s32 battle_command_params_apply_to_actor(BattleCommandParamsApplyToActorItem *item, BattleCommandParamsApplyToActorActor *actor);
int battle_kind_sub_match(int a_wide, int b_wide, int c_wide, int d_wide);
void battle_stv_start_next_load(void);
void battle_stv_release_cached_bank(void);
void battle_stv_load_task_create_default(void);
void battle_stv_load_task_create_indexed(int first_wide, int second_wide);
void battle_stv_load_task_create_for_crew(void);
void battle_stv_load_task(BattleStvLoadTaskTask *task);
void battle_stv_random_family_name(char *name);
s16 battle_stv_family_base(void);
s16 battle_music_pick_category(void);
s16 battle_selector_mode_code(int value_wide);
void battle_stream_wait_cached(BattleStreamWaitCachedTask *task);
void battle_stream_stop_actor(SkiesTask *task);
int battle_sound_format_file_name(char *dst, int first_wide, int second_wide, BattleSoundFormatFileNameObject *object, int variant_wide);
int battle_sound_series1_for_level(Context *context);
int battle_sound_series2_for_level(Context *context);
int battle_sound_series3_for_level(Context *context);
int battle_sound_series4_for_level(Context *context);
s16 battle_sound_id_for_actor_action(SkiesTask *context);
s8 battle_actor_request_voice_for_mode(SkiesTask *object, int mode_wide, int value_wide, int first_wide, int second_wide);
int battle_voice_open_stream(int first_wide, int second_wide, int variant_wide, SkiesTask *object);
void battle_member_action_sound_publish(const s8 *value);
int battle_voice_is_ready(SkiesTask *object);
void battle_route_event_create_for_state(SkiesTask *object, int selector);
void battle_active_state_event_publish(SkiesTask *object);
int battle_sound_id_for_member_action(int value, int mode);
int battle_sound_id_from_command_table(BattleSoundIdFromCommandTableObject *object, int mode);
s16 battle_id_lookup_802de630(int index_wide);
void battle_stv_load_random_bank_sync(void);
int battle_effect_flags_to_render_mode(unsigned int flags);

/* --- 0x80037EB4: reset the 12 battle slots from the workspace snapshot --- */

/*
 * Departure from the decomp: the registry entries (battle_character_tasks) are battle actor tasks
 * whose slot 0 (the battle object) is at host +0x28, as the host header (task.h) has
 * it, where the decomp reads retail +0x24. The battle object's state pointer is at host
 * +0x50 (decision 0010), where the decomp reads raw +0x4C; the object's scalars below
 * it and the state keep their retail offsets. The battle flags word is retail +0x6C of
 * battle_state (src/game/include/battle_globals.h).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header); Decision 0010.
 *
 * Copies the 0x64-byte base record into battle_descriptor_registry_entry(0); for each live slot clears
 * state flag 0x80000000, resets +0x164/+0x208/+0x194 and, when flags 0x40000080 are
 * set, restores the object's position (+0x1C) and word triplet (+0x28) from the
 * workspace and clears those flags; then clears battle flag 0x80000.
 */

void battle_slots_reset_from_snapshot(void) {
    BattleSlotsResetFromSnapshotCopy *copy = battle_descriptor_registry_entry(0);
    short i;

    *copy = battle_workspace_snapshot->copy;
    for (i = 0; i < 12; i++) {
        u8 *entry = (u8 *)battle_character_tasks[i];

        if (entry != 0) {
            u8 *state = *(u8 **)((u8 *)((SkiesTask *)entry)->slots[0] + 0x50);

            *(u32 *)(state + 0xF0) &= ~0x80000000u;
            *(float *)(state + 0x164) = 0.0f;
            *(float *)(state + 0x208) = 0.0f;
            *(u32 *)(state + 0x194) = 0;
            if ((*(u32 *)(state + 0xF0) & 0x40000080) != 0) {
                u8 *inner = (u8 *)((SkiesTask *)entry)->slots[0];

                battle_vector_copy(&battle_workspace_snapshot->vectors_64[i][0],
                             (float *)(inner + 0x1C));
                battle_vector_copy_words(&battle_workspace_snapshot->words_F4[i][0],
                            (u32 *)(inner + 0x28));
                *(u32 *)(state + 0xF0) &= ~0x40000080u;
            }
        }
    }
    *(u32 *)(((u8 *)&battle_state) + 0x6C) &= ~0x00080000u;
}

/* --- 0x80037FD8: per-frame abort check for command tasks --- */

/*
 * Per-frame abort check for command tasks: a config flagged 0x2000 while
 * global flag 0x40 (+0x1CC) is set moves the task to exit phase 0xF9.
 */
int battle_command_task_abort_check(BattleCommandTaskAbortCheckObj *obj, u8 *state) {
    if (obj->flags & 0x2000) {
        if (battle_state.command_flags & 0x40) {
            int current = *state;
            /* 0xFA: already in the final removal phase. */
            if (current != 0xFA) {
                int ret = 1;
                *state = 0xF9;
                return ret;
            }
        }
    }

    return 0;
}

/* --- 0x8003801C: reset the stage state's transitions --- */

/*
 * battle_stage_fades_reset: reset the stage state's transitions.
 *
 * Game: zeroes the two rates and clears flags 0x20000000, 0x10000000, 0x80000000 and 0x40000000 of
 *   battle_stage_state, then disables the related mode.
 * In: none.
 * Out: none.
 * Side effects: writes battle_stage_state.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_stage_fades_reset(void) {
    float zero = 0.0f;

    battle_stage_state.channel0_fade_step = zero;
    battle_stage_state.flags &= ~0x20000000u;
    battle_stage_state.flags &= ~0x10000000u;
    battle_stage_state.flags &= ~0x80000000u;
    battle_stage_state.flags &= ~0x40000000u;
    battle_stage_state.fade_step = zero;
    battle_stage_set_flag_4000000(0);
}

/* --- 0x80038078: battle command 0x5A "REVIVE STOP": start the battle_command_revive_stop_task task --- */

/*
 * Departure from the decomp: the command's params are the resource entry's payload
 * (entry +0x0C), a guest address in the retail 0x10-byte entry (battle_resource.h).
 * The task's 0xC-byte payload keeps its retail layout and size, as its callback
 * battle_command_revive_stop_task reads it, so the pointers it holds are guest addresses.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When the params apply to the context actor (battle_command_params_apply_to_actor), creates a battle_command_revive_stop_task
 * task, counts it in the pending count at battle_state + 0x1C4, and gives it a
 * zeroed 0xC-byte payload holding the actor and the params. Returns 1 (also when
 * the params do not apply). The null and alignment checks only report through the
 * empty debug_print_compiled_out.
 */

int battle_command_revive_stop_start(BattleCommandReviveStopStartSource *source, BattleCommandReviveStopStartTarget *target) {
    void *source_value = HOST(source->valueC);

    if (battle_command_params_apply_to_actor(source_value, ((BattleCommandReviveStopStartTargetInner *)TASK_SLOT0(target))->value4C) != 0) {
        BattleCommandReviveStopStartNode *node = task_set_task(task_layer4, battle_command_revive_stop_task);
        if (node == 0) {
            debug_print_compiled_out(battle_task_null_message);
        }
        if (((u32)(__UINTPTR_TYPE__)node & 0x1F) != 0) {
            debug_print_compiled_out(battle_task_misaligned_message);
        }
        battle_state.pending_command_tasks++;
        arena_allocate_filled(&node->payload24, 0xC, 0);
        {
            BattleCommandReviveStopStartPayload *payload = node->payload24;
            payload->source8 = GUEST(source_value);
            payload->target0 = GUEST(target);
        }
    }
    return 1;
}

/* --- 0x80038140: battle command 0x59 "ALL FADE OUT": start the battle_command_all_fade_out_task task --- */

/*
 * Departure from the decomp: the command's params are the resource entry's
 * payload (entry +0x0C), a guest address in the retail 0x10-byte entry
 * (battle_resource.h). The task's 0xC-byte payload keeps its retail layout and
 * size, as its callback battle_command_all_fade_out_task reads it, so the pointers it holds are guest
 * addresses.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When the params apply to the context actor (battle_command_params_apply_to_actor), creates a battle_command_all_fade_out_task
 * task, counts it in the pending count at battle_state + 0x1C4, and gives it a
 * zeroed 0xC-byte payload holding the actor and the params. Returns 1 (also when
 * the params do not apply). The null and alignment checks only report through the
 * empty debug_print_compiled_out.
 */

int battle_command_all_fade_out_start(BattleCommandReviveStopStartSource *source, BattleCommandReviveStopStartTarget *target) {
    void *source_value = HOST(source->valueC);

    if (battle_command_params_apply_to_actor(source_value, ((BattleCommandReviveStopStartTargetInner *)TASK_SLOT0(target))->value4C) != 0) {
        BattleCommandReviveStopStartNode *node = task_set_task(task_layer4, battle_command_all_fade_out_task);
        if (node == 0) {
            debug_print_compiled_out(battle_task_null_message);
        }
        if (((u32)(__UINTPTR_TYPE__)node & 0x1F) != 0) {
            debug_print_compiled_out(battle_task_misaligned_message);
        }
        battle_state.pending_command_tasks++;
        arena_allocate_filled(&node->payload24, 0xC, 0);
        {
            BattleCommandReviveStopStartPayload *payload = node->payload24;
            payload->source8 = GUEST(source_value);
            payload->target0 = GUEST(target);
        }
    }
    return 1;
}

/* --- 0x80038208: battle command 0x58 "SYS CAMERA2": start the battle_command_sys_camera2_task task --- */

/*
 * Departure from the decomp: the command's params are the resource entry's payload
 * (entry +0x0C), a guest address in the retail 0x10-byte entry (battle_resource.h).
 * The task's 0xB8-byte payload keeps its retail layout and size, as its callback
 * battle_command_sys_camera2_task reads it, so the pointers it holds are guest addresses.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When the params apply to the context actor (battle_command_params_apply_to_actor), creates a battle_command_sys_camera2_task
 * task, counts it in the pending count at battle_state + 0x1C4, and gives it a
 * zeroed 0xB8-byte payload holding the actor and the params. Returns 1 (also when
 * the params do not apply). The null and alignment checks only report through the
 * empty debug_print_compiled_out.
 */

int battle_command_sys_camera2_start(BattleCommandReviveStopStartSource *source, BattleCommandReviveStopStartTarget *target) {
    void *source_value = HOST(source->valueC);

    if (battle_command_params_apply_to_actor(source_value, ((BattleCommandReviveStopStartTargetInner *)TASK_SLOT0(target))->value4C) != 0) {
        BattleCommandSysCamera2StartNode *node = task_set_task(task_layer4, battle_command_sys_camera2_task);
        if (node == 0) {
            debug_print_compiled_out(battle_task_null_message);
        }
        if (((u32)(__UINTPTR_TYPE__)node & 0x1F) != 0) {
            debug_print_compiled_out(battle_task_misaligned_message);
        }
        battle_state.pending_command_tasks++;
        arena_allocate_filled(&node->payload24, 0xB8, 0);
        {
            BattleCommandSysCamera2StartPayload *payload = node->payload24;
            payload->sourceB4 = GUEST(source_value);
            payload->target78 = GUEST(target);
        }
    }
    return 1;
}

/* --- 0x800382D0: battle command 0x57 "EXT CHARA": start the battle_command_ext_chara_task task --- */

/*
 * Departure from the decomp: the command's params are the resource entry's payload
 * (entry +0x0C), a guest address in the retail 0x10-byte entry (battle_resource.h).
 * The task's 0x24-byte payload keeps its retail layout and size, as its callback
 * battle_command_ext_chara_task reads it, so the pointers it holds are guest addresses.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When the params apply to the context actor (battle_command_params_apply_to_actor), creates a battle_command_ext_chara_task
 * task, counts it in the pending count at battle_state + 0x1C4, and gives it a
 * zeroed 0x24-byte payload holding the actor and the params. Returns 1 (also when
 * the params do not apply). The null and alignment checks only report through the
 * empty debug_print_compiled_out.
 */

int battle_command_ext_chara_start(BattleCommandReviveStopStartSource *source, BattleCommandReviveStopStartTarget *target) {
    void *source_value = HOST(source->valueC);

    if (battle_command_params_apply_to_actor(source_value, ((BattleCommandReviveStopStartTargetInner *)TASK_SLOT0(target))->value4C) != 0) {
        BattleCommandExtCharaStartNode *node = task_set_task(task_layer4, battle_command_ext_chara_task);
        if (node == 0) {
            debug_print_compiled_out(battle_task_null_message);
        }
        if (((u32)(__UINTPTR_TYPE__)node & 0x1F) != 0) {
            debug_print_compiled_out(battle_task_misaligned_message);
        }
        battle_state.pending_command_tasks++;
        arena_allocate_filled(&node->payload24, 0x24, 0);
        {
            BattleCommandExtCharaStartPayload *payload = node->payload24;
            payload->source20 = GUEST(source_value);
            payload->target4 = GUEST(target);
        }
    }
    return 1;
}

/* --- 0x80038398: battle command 0x56 "SCREEN EFF": start the battle_command_screen_eff_task task --- */

/*
 * Departure from the decomp: the command's params are the resource entry's payload
 * (entry +0x0C), a guest address in the retail 0x10-byte entry (battle_resource.h).
 * The task's 0x40-byte payload keeps its retail layout and size, as its callback
 * battle_command_screen_eff_task reads it, so the pointers it holds are guest addresses.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When the params apply to the context actor (battle_command_params_apply_to_actor), creates a battle_command_screen_eff_task
 * task, counts it in the pending count at battle_state + 0x1C4, and gives it a
 * zeroed 0x40-byte payload holding the actor and the params. Returns 1 (also when
 * the params do not apply). The null and alignment checks only report through the
 * empty debug_print_compiled_out.
 */

int battle_command_screen_eff_start(BattleCommandReviveStopStartSource *source, BattleCommandReviveStopStartTarget *target) {
    void *source_value = HOST(source->valueC);

    if (battle_command_params_apply_to_actor(source_value, ((BattleCommandReviveStopStartTargetInner *)TASK_SLOT0(target))->value4C) != 0) {
        BattleCommandScreenEffStartNode *node = task_set_task(task_layer4, battle_command_screen_eff_task);
        if (node == 0) {
            debug_print_compiled_out(battle_task_null_message);
        }
        if (((u32)(__UINTPTR_TYPE__)node & 0x1F) != 0) {
            debug_print_compiled_out(battle_task_misaligned_message);
        }
        battle_state.pending_command_tasks++;
        arena_allocate_filled(&node->payload24, 0x40, 0);
        {
            BattleCommandScreenEffStartPayload *payload = node->payload24;
            payload->source3C = GUEST(source_value);
            payload->target4 = GUEST(target);
        }
    }
    return 1;
}

/* --- 0x80038460: battle command 0x54 "HIGH SHD": start the battle_command_set_pose_task task --- */

/*
 * Departure from the decomp: the command's params are the resource entry's payload
 * (entry +0x0C), a guest address in the retail 0x10-byte entry (battle_resource.h).
 * The task's 0x3C-byte payload keeps its retail layout and size, as its callback
 * battle_command_set_pose_task reads it, so the pointers it holds are guest addresses.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When the params apply to the context actor (battle_command_params_apply_to_actor), creates a battle_command_set_pose_task
 * task, counts it in the pending count at battle_state + 0x1C4, and gives it a
 * zeroed 0x3C-byte payload holding the actor and the params. Returns 1, else 0. The
 * null and alignment checks only report through the empty debug_print_compiled_out.
 */

int battle_command_high_shd_start(BattleCommandHighShdStartSource *source, SkiesTask *target) {
    void *target_value = ((BattleCommandHighShdStartInner *)TASK_SLOT0(target))->field_4C;
    void *source_value = HOST(source->field_0C);

    if (battle_command_params_apply_to_actor(source_value, target_value) != 0) {
        BattleCommandHighShdStartNode *node = task_set_task(task_layer4, battle_command_set_pose_task);

        if (node == 0) {
            debug_print_compiled_out(battle_task_null_message);
        }
        if (((u32)(__UINTPTR_TYPE__)node & 0x1F) != 0) {
            debug_print_compiled_out(battle_task_misaligned_message);
        }
        battle_state.pending_command_tasks++;
        arena_allocate_filled(&node->payload_24, 0x3C, 0);
        {
            BattleCommandHighShdStartPayload *payload = node->payload_24;
            payload->source_38 = GUEST(source_value);
            payload->target_08 = GUEST(target);
        }
    } else {
        return 0;
    }
    return 1;
}

/* --- 0x80038534: battle command 0x53 "PUTMODEL-": start the battle_attached_effect_tweaked_task task --- */

/*
 * Departure from the decomp: the command's params are the resource entry's payload
 * (entry +0x0C), a guest address in the retail 0x10-byte entry (battle_resource.h),
 * and their +0x08 word is the model id battle_model_reference_load_by_id takes, not a pointer. The task's
 * payload is object-shaped (decision 0010): the model record in its first 0x4C
 * bytes and the child record as the host pointer at +0x50, allocated at
 * sizeof(BattleObject) instead of 0x58. The child record keeps its retail layout
 * and size, so the context actor task and the params it holds are guest addresses.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When the params apply to the context actor (battle_command_params_apply_to_actor), loads the model record
 * for the params' id (battle_model_reference_load_by_id), creates a battle_attached_effect_tweaked_task task, counts it in the
 * pending count at battle_state + 0x1C4, gives it a zeroed payload holding the
 * model record and a zeroed 0x70-byte child record holding the actor and the
 * params, and returns 1; else 0. The null and alignment checks only report through
 * the empty debug_print_compiled_out.
 */

int battle_command_putmodel_minus_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1) {
    void *unk4C = ((BattleCommandPutmodelMinusStartInner *)TASK_SLOT0(arg1))->unk4C;
    BattleCommandPutmodelMinusStartOwner *unkC = (BattleCommandPutmodelMinusStartOwner *)HOST(arg0->unkC);

    if (battle_command_params_apply_to_actor(unkC, unk4C) != 0) {
        BattleCommandPutmodelMinusStartCopy copy;
        BattleCommandPutmodelMinusStartNode *node;

        battle_model_reference_load_by_id(unkC->unk8, &copy);
        node = task_set_task(task_layer4, battle_attached_effect_tweaked_task);
        if (node == 0) {
            debug_print_compiled_out(battle_task_null_message);
        }

        if (((u32)(__UINTPTR_TYPE__)node & 0x1F) != 0) {
            debug_print_compiled_out(battle_task_misaligned_message);
        }

        battle_state.pending_command_tasks++;
        arena_allocate_filled(&node->unk24, sizeof(BattleObject), 0);
        {
            BattleCommandPutmodelMinusStartPayload *payload = node->unk24;
            payload->copy = copy;
            arena_allocate_filled(&payload->unk4C, 0x70, 0);
            {
                BattleCommandPutmodelMinusStartChild *child = payload->unk4C;
                child->unk68 = GUEST(unkC);
                child->unk4 = GUEST(arg1);
            }
        }
    } else {
        return 0;
    }

    return 1;
}

/* --- 0x80038654: battle command 0x52 "DUPLIMOTION": start the battle_command_copy_pose_and_texture_task task --- */

/*
 * Departure from the decomp: the command's params are the resource entry's payload
 * (entry +0x0C), a guest address in the retail 0x10-byte entry (battle_resource.h),
 * and their +0x08 word is the model id battle_model_reference_load_by_id takes, not a pointer. The task's
 * payload is object-shaped (decision 0010): the model record in its first 0x4C
 * bytes and the child record as the host pointer at +0x50, allocated at
 * sizeof(BattleObject) instead of 0x58. The child record keeps its retail layout
 * and size, so the context actor task and the params it holds are guest addresses.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When the params apply to the context actor (battle_command_params_apply_to_actor), loads the model record
 * for the params' id (battle_model_reference_load_by_id), creates a battle_command_copy_pose_and_texture_task task, counts it in the
 * pending count at battle_state + 0x1C4, gives it a zeroed payload holding the
 * model record and a zeroed 0x18-byte child record holding the actor and the
 * params, and returns 1; else 0. The null and alignment checks only report through
 * the empty debug_print_compiled_out.
 */

/*
 * Group-3 command 0x52 "DUPLIMOTION" (effect_commands_group3 +0x28 handler, dispatched by
 * battle_match_dispatch_group3_handler): when the params (entry +0xC) apply to the context actor,
 * starts a battle_command_copy_pose_and_texture_task task with a 0x58-byte payload and returns 1; else 0.
 */
int battle_command_duplimotion_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1) {
    void *unk4C = ((BattleCommandPutmodelMinusStartInner *)TASK_SLOT0(arg1))->unk4C;
    BattleCommandPutmodelMinusStartOwner *unkC = (BattleCommandPutmodelMinusStartOwner *)HOST(arg0->unkC);

    /* Target applicability of params vs actor (context +0x24 -> +0x4C). */
    if (battle_command_params_apply_to_actor(unkC, unk4C) != 0) {
        BattleCommandPutmodelMinusStartCopy copy;
        BattleCommandDuplimotionStartNode *node;

        /* 0x4C-byte record for the id at params +0x8. */
        battle_model_reference_load_by_id(unkC->unk8, &copy);
        node = task_set_task(task_layer4, battle_command_copy_pose_and_texture_task);
        /* debug_print_compiled_out is an empty diagnostic stub: failures fall through. */
        if (node == 0) {
            debug_print_compiled_out(battle_task_null_message);
        }

        if (((u32)(__UINTPTR_TYPE__)node & 0x1F) != 0) {
            debug_print_compiled_out(battle_task_misaligned_message);
        }

        /* Live command-task count; task callbacks decrement it on exit. */
        battle_state.pending_command_tasks++;
        arena_allocate_filled(&node->unk24, sizeof(BattleObject), 0);
        {
            BattleCommandDuplimotionStartPayload *payload = node->unk24;
            payload->copy = copy;
            arena_allocate_filled(&payload->unk4C, 0x18, 0);
            {
                BattleCommandDuplimotionStartChild *child = payload->unk4C;
                child->unk14 = GUEST(unkC);
                child->unk10 = GUEST(arg1);
            }
        }
    } else {
        return 0;
    }

    return 1;
}

/* --- 0x80038774: battle command 0x51 "STAGE LIGHT2": start the battle_command_stage_light2_task task --- */

/*
 * Departure from the decomp: the command's params are the resource entry's
 * payload (entry +0x0C), a guest address in the retail 0x10-byte entry
 * (battle_resource.h). The task's 0xF4-byte payload keeps its retail layout and
 * size, as its callback battle_command_stage_light2_task reads it, so the pointers it holds are guest
 * addresses.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When the params apply to the context actor (battle_command_params_apply_to_actor), creates a battle_command_stage_light2_task
 * task, counts it in the pending count at battle_state + 0x1C4, and gives it a
 * zeroed 0xF4-byte payload holding the actor and the params. Returns 1, else 0. The
 * null and alignment checks only report through the empty debug_print_compiled_out.
 */

/*
 * Group-3 command 0x51 "STAGE LIGHT2" (effect_commands_group3 +0x28 handler, dispatched by
 * battle_match_dispatch_group3_handler): when the params (entry +0xC) apply to the context actor,
 * starts a battle_command_stage_light2_task task with a 0xF4-byte payload and returns 1; else 0.
 */
int battle_command_stage_light2_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1) {
    void *unk4C = ((BattleCommandPutmodelMinusStartInner *)TASK_SLOT0(arg1))->unk4C;
    void *unkC = HOST(arg0->unkC);

    /* Target applicability of params vs actor (context +0x24 -> +0x4C). */
    if (battle_command_params_apply_to_actor(unkC, unk4C) != 0) {
        BattleCommandStageLight2StartNode *node = task_set_task(task_layer4, battle_command_stage_light2_task);
        /* debug_print_compiled_out is an empty diagnostic stub: failures fall through. */
        if (node == 0) {
            debug_print_compiled_out(battle_task_null_message);
        }

        if (((u32)(__UINTPTR_TYPE__)node & 0x1F) != 0) {
            debug_print_compiled_out(battle_task_misaligned_message);
        }

        /* Live command-task count; task callbacks decrement it on exit. */
        battle_state.pending_command_tasks++;
        arena_allocate_filled(&node->unk24, 0xF4, 0);
        {
            BattleCommandStageLight2StartPayload *payload = node->unk24;
            payload->unkF0 = GUEST(unkC);
            payload->unk4 = GUEST(arg1);
        }
    } else {
        return 0;
    }

    return 1;
}

/* --- 0x80038848: battle command 0x4F "MAGIC HAICHI2": start the battle_command_gather_ring_task task --- */

/*
 * Departure from the decomp: the command's params are the resource entry's
 * payload (entry +0x0C), a guest address in the retail 0x10-byte entry
 * (battle_resource.h). The task's 0xA8-byte payload keeps its retail layout and
 * size, as its callback battle_command_gather_ring_task reads it, so the pointers it holds are guest
 * addresses.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When the params apply to the context actor (battle_command_params_apply_to_actor), creates a battle_command_gather_ring_task
 * task, counts it in the pending count at battle_state + 0x1C4, and gives it a
 * zeroed 0xA8-byte payload holding the actor and the params. Returns 1, else 0. The
 * null and alignment checks only report through the empty debug_print_compiled_out.
 */

/*
 * Group-3 command 0x4F "MAGIC HAICHI2" (effect_commands_group3 +0x28 handler, dispatched by
 * battle_match_dispatch_group3_handler): when the params (entry +0xC) apply to the context actor,
 * starts a battle_command_gather_ring_task task with a 0xA8-byte payload and returns 1; else 0.
 */
int battle_command_magic_haichi2_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1) {
    void *unk4C = ((BattleCommandPutmodelMinusStartInner *)TASK_SLOT0(arg1))->unk4C;
    void *unkC = HOST(arg0->unkC);

    /* Target applicability of params vs actor (context +0x24 -> +0x4C). */
    if (battle_command_params_apply_to_actor(unkC, unk4C) != 0) {
        BattleCommandMagicHaichi2StartNode *node = task_set_task(task_layer4, battle_command_gather_ring_task);
        /* debug_print_compiled_out is an empty diagnostic stub: failures fall through. */
        if (node == 0) {
            debug_print_compiled_out(battle_task_null_message);
        }

        if (((u32)(__UINTPTR_TYPE__)node & 0x1F) != 0) {
            debug_print_compiled_out(battle_task_misaligned_message);
        }

        /* Live command-task count; task callbacks decrement it on exit. */
        battle_state.pending_command_tasks++;
        arena_allocate_filled(&node->unk24, 0xA8, 0);
        {
            BattleCommandMagicHaichi2StartPayload *payload = node->unk24;
            payload->unkA4 = GUEST(unkC);
            payload->unk4 = GUEST(arg1);
        }
    } else {
        return 0;
    }

    return 1;
}

/* --- 0x8003891C: battle command "CREW WAZA": start the battle_command_crew_waza_task task --- */

/*
 * Departure from the decomp: the 0x38-byte payload is private to this unit and its callback battle_command_crew_waza_task; its
 * pointers make the host view 0x40 bytes (actor +0x30, limit record +0x38), where the decomp allocates
 * 0x38. It is allocated at its host size; the actor and the params land at host
 * +0x30 and +0x38, where the callback's view reads them. The task's and the
 * context actor's slot 0 and the battle state at host +0x50 (decision 0010) are where
 * the decomp's views put them (task.h). The match entry is a retail 0x10-byte resource
 * entry (battle_resource.h), so its params word (+0x0C) is a guest address, read with
 * HOST() (a pointer would read host +0x10, in the next entry); the params' +0x08 word
 * is a model id.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0009; Decision 0010.
 *
 * When the command's params (entry +0x0C) apply to the context actor (battle_command_params_apply_to_actor),
 * creates a battle_command_crew_waza_task task, counts it in the pending count at battle_state + 0x1C4,
 * gives it a zeroed payload holding the params and the actor, and returns 1; else 0.
 * The null and alignment checks only report through the empty debug_print_compiled_out.
 */

/*
 * Group-3 command 0x4D "CREW WAZA" (effect_commands_group3 +0x28 handler, dispatched by
 * battle_match_dispatch_group3_handler): when the params (entry +0xC) apply to the context actor,
 * starts a battle_command_crew_waza_task task with a 0x38-byte payload and returns 1; else 0.
 */
int battle_command_crew_waza_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1) {
    void *unk4C = ((BattleCommandPutmodelMinusStartInner *)TASK_SLOT0(arg1))->unk4C;
    void *unkC = HOST(arg0->unkC);

    /* Target applicability of params vs actor (context +0x24 -> +0x4C). */
    if (battle_command_params_apply_to_actor(unkC, unk4C) != 0) {
        BattleCommandCrewWazaStartNode *node = task_set_task(task_layer4, battle_command_crew_waza_task);
        /* debug_print_compiled_out is an empty diagnostic stub: failures fall through. */
        if (node == 0) {
            debug_print_compiled_out(battle_task_null_message);
        }

        if (((u32)(__UINTPTR_TYPE__)node & 0x1F) != 0) {
            debug_print_compiled_out(battle_task_misaligned_message);
        }

        /* Live command-task count; task callbacks decrement it on exit. */
        battle_state.pending_command_tasks++;
        arena_allocate_filled(&node->unk24, sizeof(BattleCommandCrewWazaStartPayload), 0);
        {
            BattleCommandCrewWazaStartPayload *payload = node->unk24;
            payload->unk34 = unkC;
            payload->unk30 = arg1;
        }
    } else {
        return 0;
    }

    return 1;
}

/* --- 0x800389F0: battle command 0x4C "PARTS SWITCH": start the battle_command_freeze_node_channels_task task --- */

/*
 * Departure from the decomp: the command's params are the resource entry's
 * payload (entry +0x0C), a guest address in the retail 0x10-byte entry
 * (battle_resource.h). The task's 0x14-byte payload keeps its retail layout and
 * size, as its callback battle_command_freeze_node_channels_task reads it, so the pointers it holds are guest
 * addresses.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When the params apply to the context actor (battle_command_params_apply_to_actor), creates a battle_command_freeze_node_channels_task
 * task, counts it in the pending count at battle_state + 0x1C4, and gives it a
 * zeroed 0x14-byte payload holding the actor and the params. Returns 1, else 0. The
 * null and alignment checks only report through the empty debug_print_compiled_out.
 */

/*
 * Group-3 command 0x4C "PARTS SWITCH" (effect_commands_group3 +0x28 handler, dispatched by
 * battle_match_dispatch_group3_handler): when the params (entry +0xC) apply to the context actor,
 * starts a battle_command_freeze_node_channels_task task with a 0x14-byte payload and returns 1; else 0.
 */
int battle_command_parts_switch_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1) {
    void *unk4C = ((BattleCommandPutmodelMinusStartInner *)TASK_SLOT0(arg1))->unk4C;
    void *unkC = HOST(arg0->unkC);

    /* Target applicability of params vs actor (context +0x24 -> +0x4C). */
    if (battle_command_params_apply_to_actor(unkC, unk4C) != 0) {
        BattleCommandPartsSwitchStartNode *node = task_set_task(task_layer4, battle_command_freeze_node_channels_task);
        /* debug_print_compiled_out is an empty diagnostic stub: failures fall through. */
        if (node == 0) {
            debug_print_compiled_out(battle_task_null_message);
        }

        if (((u32)(__UINTPTR_TYPE__)node & 0x1F) != 0) {
            debug_print_compiled_out(battle_task_misaligned_message);
        }

        /* Live command-task count; task callbacks decrement it on exit. */
        battle_state.pending_command_tasks++;
        arena_allocate_filled(&node->unk24, 0x14, 0);
        {
            BattleCommandPartsSwitchStartPayload *payload = node->unk24;
            payload->unk10 = GUEST(unkC);
            payload->unk4 = GUEST(arg1);
        }
    } else {
        return 0;
    }

    return 1;
}

/* --- 0x80038AC4: battle command 0x4B "GATTAI HAICHI": start the battle_command_park_members_task task --- */

/*
 * Departure from the decomp: the command's params are the resource entry's
 * payload (entry +0x0C), a guest address in the retail 0x10-byte entry
 * (battle_resource.h). The task's payload is object-shaped (decision 0010), as
 * battle_command_park_members_task reads it: the context actor task in its first 0x4C bytes is a guest
 * address (+0x04) and the params are the host pointer at +0x50 (retail +0x4C),
 * where the decomp's view put them at +0x58; it is allocated at
 * sizeof(BattleObject) instead of 0x50.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When the params apply to the context actor (battle_command_params_apply_to_actor), creates a battle_command_park_members_task
 * task, counts it in the pending count at battle_state + 0x1C4, gives it a zeroed
 * payload holding the actor and the params, and returns 1; else 0. The null and
 * alignment checks only report through the empty debug_print_compiled_out.
 */

/*
 * Group-3 command 0x4B "GATTAI HAICHI" (effect_commands_group3 +0x28 handler, dispatched by
 * battle_match_dispatch_group3_handler): when the params (entry +0xC) apply to the context actor,
 * starts a battle_command_park_members_task task with a 0x50-byte payload and returns 1; else 0.
 */
int battle_command_gattai_haichi_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1) {
    void *unk4C = ((BattleCommandPutmodelMinusStartInner *)TASK_SLOT0(arg1))->unk4C;
    void *unkC = HOST(arg0->unkC);

    /* Target applicability of params vs actor (context +0x24 -> +0x4C). */
    if (battle_command_params_apply_to_actor(unkC, unk4C) != 0) {
        BattleCommandGattaiHaichiStartNode *node = task_set_task(task_layer4, battle_command_park_members_task);
        /* debug_print_compiled_out is an empty diagnostic stub: failures fall through. */
        if (node == 0) {
            debug_print_compiled_out(battle_task_null_message);
        }

        if (((u32)(__UINTPTR_TYPE__)node & 0x1F) != 0) {
            debug_print_compiled_out(battle_task_misaligned_message);
        }

        /* Live command-task count; task callbacks decrement it on exit. */
        battle_state.pending_command_tasks++;
        arena_allocate_filled(&node->unk24, sizeof(BattleObject), 0);
        {
            BattleCommandGattaiHaichiStartPayload *payload = node->unk24;
            payload->unk4C = unkC;
            payload->unk4 = GUEST(arg1);
        }
    } else {
        return 0;
    }

    return 1;
}

/* --- 0x80038B98: battle command 0x4A "UPSMOKE DX": start the battle_command_particle_burst_task task --- */

/*
 * Departure from the decomp: the command's params are the resource entry's payload
 * (entry +0x0C), a guest address in the retail 0x10-byte entry (battle_resource.h),
 * and their +0x08 word is the model id battle_model_reference_load_by_id takes, not a pointer. The task's
 * payload is object-shaped (decision 0010): the model record in its first 0x4C
 * bytes and the child record as the host pointer at +0x50, allocated at
 * sizeof(BattleObject) instead of 0x58. The child record keeps its retail layout
 * and size, so the context actor task and the params it holds are guest addresses.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When the params apply to the context actor (battle_command_params_apply_to_actor), loads the model record
 * for the params' id (battle_model_reference_load_by_id), creates a battle_command_particle_burst_task task, counts it in the
 * pending count at battle_state + 0x1C4, gives it a zeroed payload holding the
 * model record and a zeroed 0x14-byte child record holding the actor and the
 * params, and returns 1; else 0. The null and alignment checks only report through
 * the empty debug_print_compiled_out.
 */

/*
 * Group-3 command 0x4A "UPSMOKE DX" (effect_commands_group3 +0x28 handler, dispatched by
 * battle_match_dispatch_group3_handler): when the params (entry +0xC) apply to the context actor,
 * starts a battle_command_particle_burst_task task with a 0x58-byte payload and returns 1; else 0.
 */
int battle_command_upsmoke_dx_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1) {
    BattleCommandPutmodelMinusStartOwner *resource = (BattleCommandPutmodelMinusStartOwner *)HOST(arg0->unkC);
    void *unk4C = ((BattleCommandPutmodelMinusStartInner *)TASK_SLOT0(arg1))->unk4C;

    /* Target applicability of params vs actor (context +0x24 -> +0x4C). */
    if (battle_command_params_apply_to_actor(resource, unk4C) != 0) {
        BattleCommandUpsmokeDxStartCopy copy;
        BattleCommandUpsmokeDxStartNode *node;

        /* 0x4C-byte record for the id at params +0x8. */
        battle_model_reference_load_by_id(resource->unk8, &copy);
        node = task_set_task(task_layer4, battle_command_particle_burst_task);
        /* debug_print_compiled_out is an empty diagnostic stub: failures fall through. */
        if (node == 0) {
            debug_print_compiled_out(battle_task_null_message);
        }

        if (((u32)(__UINTPTR_TYPE__)node & 0x1F) != 0) {
            debug_print_compiled_out(battle_task_misaligned_message);
        }

        /* Live command-task count; task callbacks decrement it on exit. */
        battle_state.pending_command_tasks++;
        arena_allocate_filled(&node->unk24, sizeof(BattleObject), 0);
        {
            BattleCommandUpsmokeDxStartPayload *payload = node->unk24;
            BattleCommandUpsmokeDxStartChild *child;

            payload->copy = copy;
            arena_allocate_filled(&payload->unk4C, 0x14, 0);
            child = payload->unk4C;
            child->unk10 = GUEST(resource);
            child->unk8 = GUEST(arg1);
        }
    } else {
        return 0;
    }

    return 1;
}

/* --- 0x80038CB8: battle command 0x49 "CALL CHARA": start the summon task --- */

/*
 * Departure from the decomp: the 0x24-byte payload is private to this unit and its callback
 * battle_command_call_chara_task, whose host view holds three pointers (the owner at +0x08, the read
 * operation at +0x28 and the wait record at +0x30) and is 0x38 bytes; the decomp's view
 * here put the wait record at host +0x28 and the allocation was too small. The payload
 * is allocated at the callback's host size and the wait record stored where the
 * callback reads it. The task's and the context actor's slot 0 and the battle state at
 * host +0x50 (decision 0010) are where the decomp's views put them (task.h).
 * The match entry is a retail 0x10-byte resource entry (battle_resource.h), so its
 * params word (+0x0C) is a guest address, read with HOST() (a pointer would read host
 * +0x10, in the next entry); the params' +0x08 word is a model id.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0009; Decision 0010.
 *
 * When the command's params (entry +0x0C) apply to the context actor (battle_command_params_apply_to_actor),
 * creates a battle_command_call_chara_task task, counts it in the pending count at battle_state + 0x1C4,
 * gives it a zeroed payload holding the params and the actor, and returns 1; else 0.
 * The null and alignment checks only report through the empty debug_print_compiled_out.
 */

/* battle_command_call_chara_task's host view of the payload: owner +0x08, operation +0x28, wait +0x30. */

/*
 * Group-3 command 0x49 "CALL CHARA" (effect_commands_group3 +0x28 handler, dispatched by
 * battle_match_dispatch_group3_handler): when the params (entry +0xC) apply to the context actor,
 * starts a battle_command_call_chara_task task with a 0x24-byte payload and returns 1; else 0.
 */
int battle_command_call_chara_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1) {
    void *unk4C = ((BattleCommandPutmodelMinusStartInner *)TASK_SLOT0(arg1))->unk4C;
    void *unkC = HOST(arg0->unkC);

    /* Target applicability of params vs actor (context +0x24 -> +0x4C). */
    if (battle_command_params_apply_to_actor(unkC, unk4C) != 0) {
        BattleCommandCallCharaStartNode *node = task_set_task(task_layer4, battle_command_call_chara_task);
        /* debug_print_compiled_out is an empty diagnostic stub: failures fall through. */
        if (node == 0) {
            debug_print_compiled_out(battle_task_null_message);
        }

        if (((u32)(__UINTPTR_TYPE__)node & 0x1F) != 0) {
            debug_print_compiled_out(battle_task_misaligned_message);
        }

        /* Live command-task count; task callbacks decrement it on exit. */
        battle_state.pending_command_tasks++;
        arena_allocate_filled(&node->unk24, sizeof(BattleCommandCallCharaStartPayload), 0);
        {
            BattleCommandCallCharaStartPayload *payload = node->unk24;
            payload->unk20 = unkC;
            payload->unk4 = arg1;
        }
    } else {
        return 0;
    }

    return 1;
}

/* --- 0x80038D8C: battle command 0x48 "PUTMODEL SP": start the battle_attached_effect_task task --- */

/*
 * Departure from the decomp: the command's params are the resource entry's payload
 * (entry +0x0C), a guest address in the retail 0x10-byte entry (battle_resource.h),
 * and their +0x08 word is the model id battle_model_reference_load_by_id takes, not a pointer. The task's
 * payload is object-shaped (decision 0010): the model record in its first 0x4C
 * bytes and the child record as the host pointer at +0x50, allocated at
 * sizeof(BattleObject) instead of 0x58. The child record keeps its retail layout
 * and size, so the context actor task and the params it holds are guest addresses.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When the params apply to the context actor (battle_command_params_apply_to_actor), loads the model record
 * for the params' id (battle_model_reference_load_by_id), creates a battle_attached_effect_task task, counts it in the
 * pending count at battle_state + 0x1C4, gives it a zeroed payload holding the
 * model record and a zeroed 0x6C-byte child record holding the actor and the
 * params, and returns 1; else 0. The null and alignment checks only report through
 * the empty debug_print_compiled_out.
 */

/*
 * Group-3 command 0x48 "PUTMODEL SP" (effect_commands_group3 +0x28 handler, dispatched by
 * battle_match_dispatch_group3_handler): when the params (entry +0xC) apply to the context actor,
 * starts a battle_attached_effect_task task with a 0x58-byte payload and returns 1; else 0.
 */
int battle_command_putmodel_sp_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1) {
    BattleCommandPutmodelMinusStartOwner *resource = (BattleCommandPutmodelMinusStartOwner *)HOST(arg0->unkC);
    void *unk4C = ((BattleCommandPutmodelMinusStartInner *)TASK_SLOT0(arg1))->unk4C;

    /* Target applicability of params vs actor (context +0x24 -> +0x4C). */
    if (battle_command_params_apply_to_actor(resource, unk4C) != 0) {
        BattleCommandUpsmokeDxStartCopy copy;
        BattleCommandPutmodelSpStartNode *node;

        /* 0x4C-byte record for the id at params +0x8. */
        battle_model_reference_load_by_id(resource->unk8, &copy);
        node = task_set_task(task_layer4, battle_attached_effect_task);
        /* debug_print_compiled_out is an empty diagnostic stub: failures fall through. */
        if (node == 0) {
            debug_print_compiled_out(battle_task_null_message);
        }

        if (((u32)(__UINTPTR_TYPE__)node & 0x1F) != 0) {
            debug_print_compiled_out(battle_task_misaligned_message);
        }

        /* Live command-task count; task callbacks decrement it on exit. */
        battle_state.pending_command_tasks++;
        arena_allocate_filled(&node->unk24, sizeof(BattleObject), 0);
        {
            BattleCommandPutmodelSpStartPayload *payload = node->unk24;
            BattleCommandPutmodelMinusStartChild *child;

            payload->copy = copy;
            arena_allocate_filled(&payload->unk4C, 0x6C, 0);
            child = payload->unk4C;
            child->unk68 = GUEST(resource);
            child->unk4 = GUEST(arg1);
        }
    } else {
        return 0;
    }

    return 1;
}

/* --- 0x80038EAC: battle command 0x47 "CHARA UV": start the battle_command_node_colour_animation_task task --- */

/*
 * Departure from the decomp: the command's params are the resource entry's payload
 * (entry +0x0C), a guest address in the retail 0x10-byte entry (battle_resource.h).
 * The task's 0x10-byte payload keeps its retail layout and size, as its callback
 * battle_command_node_colour_animation_task reads it, so the pointers it holds are guest addresses.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When the params apply to the context actor (battle_command_params_apply_to_actor), creates a battle_command_node_colour_animation_task
 * task, counts it in the pending count at battle_state + 0x1C4, and gives it a
 * zeroed 0x10-byte payload holding the actor and the params. Returns 1, else 0. The
 * null and alignment checks only report through the empty debug_print_compiled_out.
 */

/*
 * Group-3 command 0x47 "CHARA UV" (effect_commands_group3 +0x28 handler, dispatched by
 * battle_match_dispatch_group3_handler): when the params (entry +0xC) apply to the context actor,
 * starts a battle_command_node_colour_animation_task task with a 0x10-byte payload and returns 1; else 0.
 */
int battle_command_chara_uv_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1) {
    void *unk4C = ((BattleCommandPutmodelMinusStartInner *)TASK_SLOT0(arg1))->unk4C;
    void *unkC = HOST(arg0->unkC);

    /* Target applicability of params vs actor (context +0x24 -> +0x4C). */
    if (battle_command_params_apply_to_actor(unkC, unk4C) != 0) {
        BattleCommandCharaUvStartNode *node = task_set_task(task_layer4, battle_command_node_colour_animation_task);
        /* debug_print_compiled_out is an empty diagnostic stub: failures fall through. */
        if (node == 0) {
            debug_print_compiled_out(battle_task_null_message);
        }

        if (((u32)(__UINTPTR_TYPE__)node & 0x1F) != 0) {
            debug_print_compiled_out(battle_task_misaligned_message);
        }

        /* Live command-task count; task callbacks decrement it on exit. */
        battle_state.pending_command_tasks++;
        arena_allocate_filled(&node->unk24, 0x10, 0);
        {
            BattleCommandCharaUvStartPayload *payload = node->unk24;
            payload->unkC = GUEST(unkC);
            payload->unk4 = GUEST(arg1);
        }
    } else {
        return 0;
    }

    return 1;
}

/* --- 0x80038F80: battle command 0x45 "MOTION BIND+": start the battle_effect_hold_member_task task --- */

/*
 * Departure from the decomp: the command's params are the resource entry's
 * payload (entry +0x0C), a guest address in the retail 0x10-byte entry
 * (battle_resource.h), and their +0x08 word is the model id battle_model_reference_load_by_id takes, not
 * a pointer. The task's payload is object-shaped (decision 0010): the model record
 * in its first 0x4C bytes and the child record as the host pointer at +0x50,
 * allocated at sizeof(BattleObject) instead of 0x58. The child record keeps its
 * retail layout and size, so the context actor task and the params it holds are
 * guest addresses.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When the params apply to the context actor (battle_command_params_apply_to_actor), loads the model record
 * for the params' id (battle_model_reference_load_by_id), creates a battle_effect_hold_member_task task, counts it in the
 * pending count at battle_state + 0x1C4, gives it a zeroed payload holding the
 * model record and a zeroed 0x3C-byte child record holding the actor and the
 * params, and returns 1; else 0. The null and alignment checks only report through
 * the empty debug_print_compiled_out.
 */

/*
 * Group-3 command 0x45 "MOTION BIND+" (effect_commands_group3 +0x28 handler, dispatched by
 * battle_match_dispatch_group3_handler): when the params (entry +0xC) apply to the context actor,
 * starts a battle_effect_hold_member_task task with a 0x58-byte payload and returns 1; else 0.
 */
int battle_command_motion_bind_plus_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1) {
    BattleCommandPutmodelMinusStartOwner *resource = (BattleCommandPutmodelMinusStartOwner *)HOST(arg0->unkC);
    void *unk4C = ((BattleCommandPutmodelMinusStartInner *)TASK_SLOT0(arg1))->unk4C;

    /* Target applicability of params vs actor (context +0x24 -> +0x4C). */
    if (battle_command_params_apply_to_actor(resource, unk4C) != 0) {
        BattleCommandUpsmokeDxStartCopy copy;
        BattleCommandMotionBindPlusStartNode *node;

        /* 0x4C-byte record for the id at params +0x8. */
        battle_model_reference_load_by_id(resource->unk8, &copy);
        node = task_set_task(task_layer4, battle_effect_hold_member_task);
        /* debug_print_compiled_out is an empty diagnostic stub: failures fall through. */
        if (node == 0) {
            debug_print_compiled_out(battle_task_null_message);
        }

        if (((u32)(__UINTPTR_TYPE__)node & 0x1F) != 0) {
            debug_print_compiled_out(battle_task_misaligned_message);
        }

        /* Live command-task count; task callbacks decrement it on exit. */
        battle_state.pending_command_tasks++;
        arena_allocate_filled(&node->unk24, sizeof(BattleObject), 0);
        {
            BattleCommandMotionBindPlusStartPayload *payload = node->unk24;
            BattleCommandMotionBindPlusStartChild *child;

            payload->copy = copy;
            arena_allocate_filled(&payload->unk4C, 0x3C, 0);
            child = payload->unk4C;
            child->unk34 = GUEST(resource);
            child->unk4 = GUEST(arg1);
        }
    } else {
        return 0;
    }

    return 1;
}

/* --- 0x800390A0: battle command 0x44 "ENVTEXFADE": start the battle_command_fade_model_task task --- */

/*
 * Departure from the decomp: the command's params are the resource entry's payload
 * (entry +0x0C), a guest address in the retail 0x10-byte entry (battle_resource.h).
 * The task's payload keeps its retail 0x58-byte layout, as its callback battle_command_fade_model_task
 * reads it: its +0x4C word is scalar (the frame and alpha), and +0x50 (the context
 * actor task) and +0x54 (the params) are guest addresses, where the decomp's view put
 * two host pointers at +0x50/+0x58, past the allocation.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When the params apply to the context actor (battle_command_params_apply_to_actor), creates a battle_command_fade_model_task
 * task, counts it in the pending count at battle_state + 0x1C4, gives it a zeroed
 * payload holding the actor and the params, and returns 1; else 0. The null and
 * alignment checks only report through the empty debug_print_compiled_out.
 */

/*
 * Group-3 command 0x44 "ENVTEXFADE" (effect_commands_group3 +0x28 handler, dispatched by
 * battle_match_dispatch_group3_handler): when the params (entry +0xC) apply to the context actor,
 * starts a battle_command_fade_model_task task with a 0x58-byte payload and returns 1; else 0.
 */
int battle_command_envtexfade_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1) {
    void *unk4C = ((BattleCommandPutmodelMinusStartInner *)TASK_SLOT0(arg1))->unk4C;
    void *unkC = HOST(arg0->unkC);

    /* Target applicability of params vs actor (context +0x24 -> +0x4C). */
    if (battle_command_params_apply_to_actor(unkC, unk4C) != 0) {
        BattleCommandEnvtexfadeStartNode *node = task_set_task(task_layer4, battle_command_fade_model_task);
        /* debug_print_compiled_out is an empty diagnostic stub: failures fall through. */
        if (node == 0) {
            debug_print_compiled_out(battle_task_null_message);
        }

        if (((u32)(__UINTPTR_TYPE__)node & 0x1F) != 0) {
            debug_print_compiled_out(battle_task_misaligned_message);
        }

        /* Live command-task count; task callbacks decrement it on exit. */
        battle_state.pending_command_tasks++;
        arena_allocate_filled(&node->unk24, 0x58, 0);
        {
            BattleCommandEnvtexfadeStartPayload *payload = node->unk24;
            payload->unk54 = GUEST(unkC);
            payload->unk50 = GUEST(arg1);
        }
    } else {
        return 0;
    }

    return 1;
}

/* --- 0x80039174: battle command 0x43 "TEXCOPYMODEL": start the battle_command_copy_texture_task task --- */

/*
 * Departure from the decomp: the command's params are the resource entry's
 * payload (entry +0x0C), a guest address in the retail 0x10-byte entry
 * (battle_resource.h). The task's 0x64-byte payload keeps its retail layout and
 * size, as its callback battle_command_copy_texture_task reads it, so the pointers it holds are guest
 * addresses.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When the params apply to the context actor (battle_command_params_apply_to_actor), loads the model record
 * for the params' id (battle_model_reference_load_by_id), creates a battle_command_copy_texture_task task, counts it in the
 * pending count at battle_state + 0x1C4, and gives it a zeroed 0x64-byte payload
 * holding the model record, the actor and the params. Returns 1, else 0. The null
 * and alignment checks only report through the empty debug_print_compiled_out.
 */

/*
 * Group-3 command 0x43 "TEXCOPYMODEL" (effect_commands_group3 +0x28 handler, dispatched by
 * battle_match_dispatch_group3_handler): when the params (entry +0xC) apply to the context actor,
 * starts a battle_command_copy_texture_task task with a 0x64-byte payload and returns 1; else 0.
 */
int battle_command_texcopymodel_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1) {
    void *unk4C = ((BattleCommandPutmodelMinusStartInner *)TASK_SLOT0(arg1))->unk4C;
    BattleCommandPutmodelMinusStartOwner *unkC = (BattleCommandPutmodelMinusStartOwner *)HOST(arg0->unkC);

    /* Target applicability of params vs actor (context +0x24 -> +0x4C). */
    if (battle_command_params_apply_to_actor(unkC, unk4C) != 0) {
        BattleCommandPutmodelMinusStartCopy copy;
        BattleCommandTexcopymodelStartNode *node;

        /* 0x4C-byte record for the id at params +0x8. */
        battle_model_reference_load_by_id(unkC->unk8, &copy);
        node = task_set_task(task_layer4, battle_command_copy_texture_task);
        /* debug_print_compiled_out is an empty diagnostic stub: failures fall through. */
        if (node == 0) {
            debug_print_compiled_out(battle_task_null_message);
        }

        if (((u32)(__UINTPTR_TYPE__)node & 0x1F) != 0) {
            debug_print_compiled_out(battle_task_misaligned_message);
        }

        /* Live command-task count; task callbacks decrement it on exit. */
        battle_state.pending_command_tasks++;
        arena_allocate_filled(&node->unk24, 0x64, 0);
        {
            BattleCommandTexcopymodelStartPayload *payload = node->unk24;
            payload->copy = copy;
            payload->unk60 = GUEST(unkC);
            payload->unk4 = GUEST(arg1);
        }
    } else {
        return 0;
    }

    return 1;
}

/* --- 0x80039280: battle command 0x42 "SCREEN BULLER": start the battle_command_screen_buller_task task --- */

/*
 * Departure from the decomp: the command's params are the resource entry's
 * payload (entry +0x0C), a guest address in the retail 0x10-byte entry
 * (battle_resource.h). The task's 0xB8-byte payload keeps its retail layout and
 * size, as its callback battle_command_screen_buller_task reads it, so the pointers it holds are guest
 * addresses.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When the params apply to the context actor (battle_command_params_apply_to_actor), loads the model record
 * for the params' id (battle_model_reference_load_by_id) when the id is nonzero, creates a battle_command_screen_buller_task
 * task, counts it in the pending count at battle_state + 0x1C4, and gives it a
 * zeroed 0xB8-byte payload holding the model record (or a zero first word), the
 * actor and the params. Returns 1, else 0. The null and alignment checks only
 * report through the empty debug_print_compiled_out.
 */

/*
 * Group-3 command 0x42 "SCREEN BULLER" (effect_commands_group3 +0x28 handler, dispatched by
 * battle_match_dispatch_group3_handler): when the params (entry +0xC) apply to the context actor,
 * starts a battle_command_screen_buller_task task with a 0xB8-byte payload and returns 1; else 0.
 */
int battle_command_screen_buller_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1) {
    void *unk4C = ((BattleCommandPutmodelMinusStartInner *)TASK_SLOT0(arg1))->unk4C;
    BattleCommandPutmodelMinusStartOwner *unkC = (BattleCommandPutmodelMinusStartOwner *)HOST(arg0->unkC);

    /* Target applicability of params vs actor (context +0x24 -> +0x4C). */
    if (battle_command_params_apply_to_actor(unkC, unk4C) != 0) {
        BattleCommandPutmodelMinusStartCopy copy;
        BattleCommandScreenBullerStartNode *node;

        if (unkC->unk8 != 0) {
            /* 0x4C-byte record for the id at params +0x8. */
            battle_model_reference_load_by_id(unkC->unk8, &copy);
        }

        node = task_set_task(task_layer4, battle_command_screen_buller_task);
        /* debug_print_compiled_out is an empty diagnostic stub: failures fall through. */
        if (node == 0) {
            debug_print_compiled_out(battle_task_null_message);
        }

        if (((u32)(__UINTPTR_TYPE__)node & 0x1F) != 0) {
            debug_print_compiled_out(battle_task_misaligned_message);
        }

        /* Live command-task count; task callbacks decrement it on exit. */
        battle_state.pending_command_tasks++;
        arena_allocate_filled(&node->unk24, 0xB8, 0);
        {
            BattleCommandScreenBullerStartPayload *payload = node->unk24;
            if (unkC->unk8 != 0) {
                payload->copy = copy;
            } else {
                *(u32 *)&payload->copy = 0;
            }
            payload->unkB4 = GUEST(unkC);
            payload->unk54 = GUEST(arg1);
        }
    } else {
        return 0;
    }

    return 1;
}

/* --- 0x800393AC: battle command 0x40 "MOTION PAUSE2": start the battle_command_motion_pause2_task task --- */

/*
 * Departure from the decomp: the command's params are the resource entry's
 * payload (entry +0x0C), a guest address in the retail 0x10-byte entry
 * (battle_resource.h). The task's 0x6C-byte payload keeps its retail layout and
 * size, as its callback battle_command_motion_pause2_task reads it, so the pointers it holds are guest
 * addresses.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When the params apply to the context actor (battle_command_params_apply_to_actor), loads the model record
 * for the params' id (battle_model_reference_load_by_id), creates a battle_command_motion_pause2_task task, counts it in the
 * pending count at battle_state + 0x1C4, and gives it a zeroed 0x6C-byte payload
 * holding the actor, the model record (at +0x08) and a copy of the params' first
 * 0x18 bytes (at +0x54). Returns 1, else 0. The null and alignment checks only
 * report through the empty debug_print_compiled_out.
 */

/*
 * Group-3 command 0x40 "MOTION PAUSE2" (effect_commands_group3 +0x28 handler, dispatched by
 * battle_match_dispatch_group3_handler): when the params (entry +0xC) apply to the context actor,
 * starts a battle_command_motion_pause2_task task with a 0x6C-byte payload and returns 1; else 0.
 */
int battle_command_motion_pause2_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1) {
    void *unk4C = ((BattleCommandPutmodelMinusStartInner *)TASK_SLOT0(arg1))->unk4C;
    BattleCommandMotionPause2StartOwner *unkC = (BattleCommandMotionPause2StartOwner *)HOST(arg0->unkC);

    /* Target applicability of params vs actor (context +0x24 -> +0x4C). */
    if (battle_command_params_apply_to_actor(unkC, unk4C) != 0) {
        BattleCommandPutmodelMinusStartCopy copy;
        BattleCommandMotionPause2StartNode *node;

        /* 0x4C-byte record for the id at params +0x8. */
        battle_model_reference_load_by_id(((int *)unkC)[2], &copy);
        node = task_set_task(task_layer4, battle_command_motion_pause2_task);
        /* debug_print_compiled_out is an empty diagnostic stub: failures fall through. */
        if (node == 0) {
            debug_print_compiled_out(battle_task_null_message);
        }

        if (((u32)(__UINTPTR_TYPE__)node & 0x1F) != 0) {
            debug_print_compiled_out(battle_task_misaligned_message);
        }

        /* Live command-task count; task callbacks decrement it on exit. */
        battle_state.pending_command_tasks++;
        arena_allocate_filled(&node->unk24, 0x6C, 0);
        {
            BattleCommandMotionPause2StartPayload *payload = node->unk24;
            *(BattleCommandPutmodelMinusStartCopy *)&payload->pad8[0] = copy;
            payload->owner = *unkC;
            payload->unk4 = GUEST(arg1);
        }
    } else {
        return 0;
    }

    return 1;
}

/* --- 0x800394E4: battle command 0x3F "MOTION BIND": start the battle_effect_hold_source_actor_task task --- */

/*
 * Departure from the decomp: the command's params are the resource entry's payload
 * (entry +0x0C), a guest address in the retail 0x10-byte entry (battle_resource.h),
 * and their +0x08 word is the model id battle_model_reference_load_by_id takes, not a pointer. The task's
 * payload is object-shaped (decision 0010): the model record in its first 0x4C
 * bytes and the child record as the host pointer at +0x50, allocated at
 * sizeof(BattleObject) instead of 0x58. The child record keeps its retail layout
 * and size, so the context actor task and the params it holds are guest addresses.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When the params apply to the context actor (battle_command_params_apply_to_actor), loads the model record
 * for the params' id (battle_model_reference_load_by_id), creates a battle_effect_hold_source_actor_task task, counts it in the
 * pending count at battle_state + 0x1C4, gives it a zeroed payload holding the
 * model record and a zeroed 0x3C-byte child record holding the actor and the
 * params, and returns 1; else 0. The null and alignment checks only report through
 * the empty debug_print_compiled_out.
 */

/*
 * Group-3 command 0x3F "MOTION BIND" (effect_commands_group3 +0x28 handler, dispatched by
 * battle_match_dispatch_group3_handler): when the params (entry +0xC) apply to the context actor,
 * starts a battle_effect_hold_source_actor_task task with a 0x58-byte payload and returns 1; else 0.
 */
int battle_command_motion_bind_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1) {
    void *unk4C = ((BattleCommandPutmodelMinusStartInner *)TASK_SLOT0(arg1))->unk4C;
    BattleCommandPutmodelMinusStartOwner *unkC = (BattleCommandPutmodelMinusStartOwner *)HOST(arg0->unkC);

    /* Target applicability of params vs actor (context +0x24 -> +0x4C). */
    if (battle_command_params_apply_to_actor(unkC, unk4C) != 0) {
        BattleCommandPutmodelMinusStartCopy copy;
        BattleCommandMotionBindStartNode *node;

        /* 0x4C-byte record for the id at params +0x8. */
        battle_model_reference_load_by_id(unkC->unk8, &copy);
        node = task_set_task(task_layer4, battle_effect_hold_source_actor_task);
        /* debug_print_compiled_out is an empty diagnostic stub: failures fall through. */
        if (node == 0) {
            debug_print_compiled_out(battle_task_null_message);
        }

        if (((u32)(__UINTPTR_TYPE__)node & 0x1F) != 0) {
            debug_print_compiled_out(battle_task_misaligned_message);
        }

        /* Live command-task count; task callbacks decrement it on exit. */
        battle_state.pending_command_tasks++;
        arena_allocate_filled(&node->unk24, sizeof(BattleObject), 0);
        {
            BattleCommandMotionBindStartPayload *payload = node->unk24;
            payload->copy = copy;
            arena_allocate_filled(&payload->unk4C, 0x3C, 0);
            {
                BattleCommandMotionBindPlusStartChild *inner = payload->unk4C;
                inner->unk34 = GUEST(unkC);
                inner->unk4 = GUEST(arg1);
            }
        }
    } else {
        return 0;
    }

    return 1;
}

/* --- 0x80039604: battle command 0x3E "CAMERA EFFECT": start the battle_command_camera_effect_task task --- */

/*
 * Departure from the decomp: the command's params are the resource entry's
 * payload (entry +0x0C), a guest address in the retail 0x10-byte entry
 * (battle_resource.h). The task's 0x28-byte payload keeps its retail layout and
 * size, as its callback battle_command_camera_effect_task reads it, so the pointers it holds are guest
 * addresses.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When the params apply to the context actor (battle_command_params_apply_to_actor), creates a battle_command_camera_effect_task
 * task, counts it in the pending count at battle_state + 0x1C4, and gives it a
 * zeroed 0x28-byte payload holding the actor and the params. Returns 1, else 0. The
 * null and alignment checks only report through the empty debug_print_compiled_out.
 */

/*
 * Group-3 command 0x3E "CAMERA EFFECT" (effect_commands_group3 +0x28 handler, dispatched by
 * battle_match_dispatch_group3_handler): when the params (entry +0xC) apply to the context actor,
 * starts a battle_command_camera_effect_task task with a 0x28-byte payload and returns 1; else 0.
 */
int battle_command_camera_effect_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1) {
    void *unk4C = ((BattleCommandPutmodelMinusStartInner *)TASK_SLOT0(arg1))->unk4C;
    void *unkC = HOST(arg0->unkC);

    /* Target applicability of params vs actor (context +0x24 -> +0x4C). */
    if (battle_command_params_apply_to_actor(unkC, unk4C) != 0) {
        BattleCommandCameraEffectStartNode *node = task_set_task(task_layer4, battle_command_camera_effect_task);
        /* debug_print_compiled_out is an empty diagnostic stub: failures fall through. */
        if (node == 0) {
            debug_print_compiled_out(battle_task_null_message);
        }

        if (((u32)(__UINTPTR_TYPE__)node & 0x1F) != 0) {
            debug_print_compiled_out(battle_task_misaligned_message);
        }

        /* Live command-task count; task callbacks decrement it on exit. */
        battle_state.pending_command_tasks++;
        arena_allocate_filled(&node->unk24, 0x28, 0);
        {
            BattleCommandCameraEffectStartPayload *payload = node->unk24;
            payload->unk24 = GUEST(unkC);
            payload->unk4 = GUEST(arg1);
        }
    } else {
        return 0;
    }

    return 1;
}

/* --- 0x800396D8: battle command 0x55 "PUL PACK": start the battle_command_pul_pack_task task --- */

/*
 * Departure from the decomp: the command's params are the resource entry's payload
 * (entry +0x0C), a guest address in the retail 0x10-byte entry (battle_resource.h).
 * The task's 0x3C-byte payload keeps its retail layout and size, as its callback
 * battle_command_pul_pack_task reads it, so the pointers it holds are guest addresses.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When the params apply to the context actor (battle_command_params_apply_to_actor), creates a battle_command_pul_pack_task
 * task, counts it in the pending count at battle_state + 0x1C4, and gives it a
 * zeroed 0x3C-byte payload holding the actor and the params. Returns 1, else 0. The
 * null and alignment checks only report through the empty debug_print_compiled_out.
 */

/*
 * Group-3 command 0x55 "PUL PACK" (effect_commands_group3 +0x28 handler, dispatched by
 * battle_match_dispatch_group3_handler): when the params (entry +0xC) apply to the context actor,
 * starts a battle_command_pul_pack_task task with a 0x3C-byte payload and returns 1; else 0.
 */
int battle_command_pul_pack_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1) {
    void *unk4C = ((BattleCommandPutmodelMinusStartInner *)TASK_SLOT0(arg1))->unk4C;
    void *unkC = HOST(arg0->unkC);

    /* Target applicability of params vs actor (context +0x24 -> +0x4C). */
    if (battle_command_params_apply_to_actor(unkC, unk4C) != 0) {
        BattleCommandPulPackStartNode *node = task_set_task(task_layer4, battle_command_pul_pack_task);
        /* debug_print_compiled_out is an empty diagnostic stub: failures fall through. */
        if (node == 0) {
            debug_print_compiled_out(battle_task_null_message);
        }

        if (((u32)(__UINTPTR_TYPE__)node & 0x1F) != 0) {
            debug_print_compiled_out(battle_task_misaligned_message);
        }

        /* Live command-task count; task callbacks decrement it on exit. */
        battle_state.pending_command_tasks++;
        arena_allocate_filled(&node->unk24, 0x3C, 0);
        {
            BattleCommandPulPackStartPayload *payload = node->unk24;
            payload->unk38 = GUEST(unkC);
            payload->unk4 = GUEST(arg1);
        }
    } else {
        return 0;
    }

    return 1;
}

/* --- 0x800397AC: battle command 0x3D "TOKUSHUTAIKI": start the battle_command_tokushutaiki_task task --- */

/*
 * Departure from the decomp: the command's params are the resource entry's
 * payload (entry +0x0C), a guest address in the retail 0x10-byte entry
 * (battle_resource.h). The task's 0x10-byte payload keeps its retail layout and
 * size, as its callback battle_command_tokushutaiki_task reads it, so the pointers it holds are guest
 * addresses.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When the params apply to the context actor (battle_command_params_apply_to_actor), creates a battle_command_tokushutaiki_task
 * task, counts it in the pending count at battle_state + 0x1C4, and gives it a
 * zeroed 0x10-byte payload holding the actor and the params. Returns 1, else 0. The
 * null and alignment checks only report through the empty debug_print_compiled_out.
 */

/*
 * Group-3 command 0x3D "TOKUSHUTAIKI" (effect_commands_group3 +0x28 handler, dispatched by
 * battle_match_dispatch_group3_handler): when the params (entry +0xC) apply to the context actor,
 * starts a battle_command_tokushutaiki_task task with a 0x10-byte payload and returns 1; else 0.
 */
int battle_command_tokushutaiki_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1) {
    void *unk4C = ((BattleCommandPutmodelMinusStartInner *)TASK_SLOT0(arg1))->unk4C;
    void *unkC = HOST(arg0->unkC);

    /* Target applicability of params vs actor (context +0x24 -> +0x4C). */
    if (battle_command_params_apply_to_actor(unkC, unk4C) != 0) {
        BattleCommandCharaUvStartNode *node = task_set_task(task_layer4, battle_command_tokushutaiki_task);
        /* debug_print_compiled_out is an empty diagnostic stub: failures fall through. */
        if (node == 0) {
            debug_print_compiled_out(battle_task_null_message);
        }

        if (((u32)(__UINTPTR_TYPE__)node & 0x1F) != 0) {
            debug_print_compiled_out(battle_task_misaligned_message);
        }

        /* Live command-task count; task callbacks decrement it on exit. */
        battle_state.pending_command_tasks++;
        arena_allocate_filled(&node->unk24, 0x10, 0);
        {
            BattleCommandCharaUvStartPayload *payload = node->unk24;
            payload->unkC = GUEST(unkC);
            payload->unk4 = GUEST(arg1);
        }
    } else {
        return 0;
    }

    return 1;
}

/* --- 0x80039880: battle command 0x3C "DRAGONMOVE": start the battle_command_dragonmove_task task --- */

/*
 * Departure from the decomp: the command's params are the resource entry's payload
 * (entry +0x0C), a guest address in the retail 0x10-byte entry (battle_resource.h).
 * The task's 0xC-byte payload keeps its retail layout and size, as its callback
 * battle_command_dragonmove_task reads it, so the pointers it holds are guest addresses.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When the params apply to the context actor (battle_command_params_apply_to_actor), creates a battle_command_dragonmove_task
 * task, counts it in the pending count at battle_state + 0x1C4, and gives it a
 * zeroed 0xC-byte payload holding the actor and the params. Returns 1, else 0. The
 * null and alignment checks only report through the empty debug_print_compiled_out.
 */

/*
 * Group-3 command 0x3C "DRAGONMOVE" (effect_commands_group3 +0x28 handler, dispatched by
 * battle_match_dispatch_group3_handler): when the params (entry +0xC) apply to the context actor,
 * starts a battle_command_dragonmove_task task with a 0xC-byte payload and returns 1; else 0.
 */
int battle_command_dragonmove_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1) {
    void *unk4C = ((BattleCommandPutmodelMinusStartInner *)TASK_SLOT0(arg1))->unk4C;
    void *unkC = HOST(arg0->unkC);

    /* Target applicability of params vs actor (context +0x24 -> +0x4C). */
    if (battle_command_params_apply_to_actor(unkC, unk4C) != 0) {
        BattleCommandDragonmoveStartNode *node = task_set_task(task_layer4, battle_command_dragonmove_task);
        /* debug_print_compiled_out is an empty diagnostic stub: failures fall through. */
        if (node == 0) {
            debug_print_compiled_out(battle_task_null_message);
        }

        if (((u32)(__UINTPTR_TYPE__)node & 0x1F) != 0) {
            debug_print_compiled_out(battle_task_misaligned_message);
        }

        /* Live command-task count; task callbacks decrement it on exit. */
        battle_state.pending_command_tasks++;
        arena_allocate_filled(&node->unk24, 0xC, 0);
        {
            BattleCommandDragonmoveStartPayload *payload = node->unk24;
            payload->unk8 = GUEST(unkC);
            payload->unk4 = GUEST(arg1);
        }
    } else {
        return 0;
    }

    return 1;
}

/* --- 0x80039954: battle command 0x3B "STREAM SET": start the battle_command_stream_set_task task --- */

/*
 * Departure from the decomp: the command's params are the resource entry's payload
 * (entry +0x0C), a guest address in the retail 0x10-byte entry (battle_resource.h).
 * The task's 0xC-byte payload keeps its retail layout and size, as its callback
 * battle_command_stream_set_task reads it, so the pointers it holds are guest addresses.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When the params apply to the context actor (battle_command_params_apply_to_actor), creates a battle_command_stream_set_task
 * task, counts it in the pending count at battle_state + 0x1C4, and gives it a
 * zeroed 0xC-byte payload holding the actor and the params. Returns 1, else 0. The
 * null and alignment checks only report through the empty debug_print_compiled_out.
 */

/*
 * Group-3 command 0x3B "STREAM SET" (effect_commands_group3 +0x28 handler, dispatched by
 * battle_match_dispatch_group3_handler): when the params (entry +0xC) apply to the context actor,
 * starts a battle_command_stream_set_task task with a 0xC-byte payload and returns 1; else 0.
 */
int battle_command_stream_set_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1) {
    void *unk4C = ((BattleCommandPutmodelMinusStartInner *)TASK_SLOT0(arg1))->unk4C;
    void *unkC = HOST(arg0->unkC);

    /* Target applicability of params vs actor (context +0x24 -> +0x4C). */
    if (battle_command_params_apply_to_actor(unkC, unk4C) != 0) {
        BattleCommandDragonmoveStartNode *node = task_set_task(task_layer4, battle_command_stream_set_task);
        /* debug_print_compiled_out is an empty diagnostic stub: failures fall through. */
        if (node == 0) {
            debug_print_compiled_out(battle_task_null_message);
        }

        if (((u32)(__UINTPTR_TYPE__)node & 0x1F) != 0) {
            debug_print_compiled_out(battle_task_misaligned_message);
        }

        /* Live command-task count; task callbacks decrement it on exit. */
        battle_state.pending_command_tasks++;
        arena_allocate_filled(&node->unk24, 0xC, 0);
        {
            BattleCommandDragonmoveStartPayload *payload = node->unk24;
            payload->unk8 = GUEST(unkC);
            payload->unk4 = GUEST(arg1);
        }
    } else {
        return 0;
    }

    return 1;
}

/* --- 0x80039A28: battle command 0x3A "MAGIC HAICHI": start the battle_command_magic_haichi_task task --- */

/*
 * Departure from the decomp: the command's params are the resource entry's
 * payload (entry +0x0C), a guest address in the retail 0x10-byte entry
 * (battle_resource.h). The task's 0x94-byte payload keeps its retail layout and
 * size, as its callback battle_command_magic_haichi_task reads it, so the pointers it holds are guest
 * addresses.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When the params apply to the context actor (battle_command_params_apply_to_actor), creates a battle_command_magic_haichi_task
 * task, counts it in the pending count at battle_state + 0x1C4, and gives it a
 * zeroed 0x94-byte payload holding the actor and the params. Returns 1, else 0. The
 * null and alignment checks only report through the empty debug_print_compiled_out.
 */

/*
 * Group-3 command 0x3A "MAGIC HAICHI" (effect_commands_group3 +0x28 handler, dispatched by
 * battle_match_dispatch_group3_handler): when the params (entry +0xC) apply to the context actor,
 * starts a battle_command_magic_haichi_task task with a 0x94-byte payload and returns 1; else 0.
 */
int battle_command_magic_haichi_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1) {
    void *unk4C = ((BattleCommandPutmodelMinusStartInner *)TASK_SLOT0(arg1))->unk4C;
    void *unkC = HOST(arg0->unkC);

    /* Target applicability of params vs actor (context +0x24 -> +0x4C). */
    if (battle_command_params_apply_to_actor(unkC, unk4C) != 0) {
        BattleCommandMagicHaichiStartNode *node = task_set_task(task_layer4, battle_command_magic_haichi_task);
        /* debug_print_compiled_out is an empty diagnostic stub: failures fall through. */
        if (node == 0) {
            debug_print_compiled_out(battle_task_null_message);
        }

        if (((u32)(__UINTPTR_TYPE__)node & 0x1F) != 0) {
            debug_print_compiled_out(battle_task_misaligned_message);
        }

        /* Live command-task count; task callbacks decrement it on exit. */
        battle_state.pending_command_tasks++;
        arena_allocate_filled(&node->unk24, 0x94, 0);
        {
            BattleCommandMagicHaichiStartPayload *payload = node->unk24;
            payload->unk90 = GUEST(unkC);
            payload->unk4 = GUEST(arg1);
        }
    } else {
        return 0;
    }

    return 1;
}

/* --- 0x80039AFC: battle command 0x39 "TEXSCREENEX": start the battle_scrolling_overlay_task task --- */

/*
 * Departure from the decomp: the command's params are the resource entry's payload
 * (entry +0x0C), a guest address in the retail 0x10-byte entry (battle_resource.h),
 * and their +0x08 word is the model id battle_model_reference_load_by_id takes, not a pointer. The task's
 * payload is object-shaped (decision 0010): the model record in its first 0x4C
 * bytes and the child record as the host pointer at +0x50, allocated at
 * sizeof(BattleObject) instead of 0x58. The child record keeps its retail layout
 * and size, so the context actor task and the params it holds are guest addresses.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When the params apply to the context actor (battle_command_params_apply_to_actor), loads the model record
 * for the params' id (battle_model_reference_load_by_id), creates a battle_scrolling_overlay_task task, counts it in the
 * pending count at battle_state + 0x1C4, gives it a zeroed payload holding the
 * model record and a zeroed 0x18-byte child record holding the actor and the
 * params, and returns 1; else 0. The null and alignment checks only report through
 * the empty debug_print_compiled_out.
 */

/*
 * Group-3 command 0x39 "TEXSCREENEX" (effect_commands_group3 +0x28 handler, dispatched by
 * battle_match_dispatch_group3_handler): when the params (entry +0xC) apply to the context actor,
 * starts a battle_scrolling_overlay_task task with a 0x58-byte payload and returns 1; else 0.
 */
int battle_command_texscreenex_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1) {
    void *unk4C = ((BattleCommandPutmodelMinusStartInner *)TASK_SLOT0(arg1))->unk4C;
    BattleCommandPutmodelMinusStartOwner *unkC = (BattleCommandPutmodelMinusStartOwner *)HOST(arg0->unkC);

    /* Target applicability of params vs actor (context +0x24 -> +0x4C). */
    if (battle_command_params_apply_to_actor(unkC, unk4C) != 0) {
        BattleCommandPutmodelMinusStartCopy copy;
        BattleCommandTexscreenexStartNode *node;

        if ((int)unkC->unk8 != 0) {
            /* 0x4C-byte record for the id at params +0x8. */
            battle_model_reference_load_by_id(unkC->unk8, &copy);
        } else {
            memset(&copy, 0, sizeof(copy));
        }

        node = task_set_task(task_layer4, battle_scrolling_overlay_task);
        /* debug_print_compiled_out is an empty diagnostic stub: failures fall through. */
        if (node == 0) {
            debug_print_compiled_out(battle_task_null_message);
        }

        if (((u32)(__UINTPTR_TYPE__)node & 0x1F) != 0) {
            debug_print_compiled_out(battle_task_misaligned_message);
        }

        /* Live command-task count; task callbacks decrement it on exit. */
        battle_state.pending_command_tasks++;
        arena_allocate_filled(&node->unk24, sizeof(BattleObject), 0);
        {
            BattleCommandTexscreenexStartPayload *payload = node->unk24;
            payload->copy = copy;
            arena_allocate_filled(&payload->unk4C, 0x18, 0);
            {
                BattleCommandTexscreenexStartInner_payload *inner = payload->unk4C;
                inner->unk14 = GUEST(unkC);
                inner->unk4 = GUEST(arg1);
            }
        }
    } else {
        return 0;
    }

    return 1;
}

/* --- 0x80039C38: battle command 0x38 "OFFSET MOVE": start the displacement task --- */

/*
 * Departure from the decomp: the 0x18-byte payload is private to this unit and its callback
 * battle_command_offset_move_task. Its two pointers (the actor at retail +0x04, the params at +0x14) make
 * the host view 0x28 bytes: frame +0x00, actor +0x08, saved position +0x10, params
 * +0x20, which battle_command_offset_move_task reads. It is allocated at that size instead of 0x18. The
 * task's and the context actor's slot 0 and the battle state at host +0x50 (decision
 * 0010) are where the decomp's views put them (task.h).
 * The match entry is a retail 0x10-byte resource entry (battle_resource.h), so its
 * params word (+0x0C) is a guest address, read with HOST() (a pointer would read host
 * +0x10, in the next entry); the params' +0x08 word is a model id.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0009; Decision 0010.
 *
 * When the command's params (entry +0x0C) apply to the context actor (battle_command_params_apply_to_actor),
 * creates a battle_command_offset_move_task task, counts it in the pending count at battle_state + 0x1C4,
 * gives it a zeroed payload holding the params and the actor, and returns 1; else 0.
 * The null and alignment checks only report through the empty debug_print_compiled_out.
 */

/* The host view battle_command_offset_move_task reads: frame +0x00, actor +0x08, position +0x10, params +0x20. */

/*
 * Group-3 command 0x38 "OFFSET MOVE" (effect_commands_group3 +0x28 handler, dispatched by
 * battle_match_dispatch_group3_handler): when the params (entry +0xC) apply to the context actor,
 * starts a battle_command_offset_move_task task with a 0x18-byte payload and returns 1; else 0.
 */
int battle_command_offset_move_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1) {
    void *unk4C = ((BattleCommandPutmodelMinusStartInner *)TASK_SLOT0(arg1))->unk4C;
    void *unkC = HOST(arg0->unkC);

    /* Target applicability of params vs actor (context +0x24 -> +0x4C). */
    if (battle_command_params_apply_to_actor(unkC, unk4C) != 0) {
        BattleCommandOffsetMoveStartNode *node = task_set_task(task_layer4, battle_command_offset_move_task);
        /* debug_print_compiled_out is an empty diagnostic stub: failures fall through. */
        if (node == 0) {
            debug_print_compiled_out(battle_task_null_message);
        }

        if (((u32)(__UINTPTR_TYPE__)node & 0x1F) != 0) {
            debug_print_compiled_out(battle_task_misaligned_message);
        }

        /* Live command-task count; task callbacks decrement it on exit. */
        battle_state.pending_command_tasks++;
        arena_allocate_filled(&node->unk24, sizeof(BattleCommandOffsetMoveStartPayload), 0);
        {
            BattleCommandOffsetMoveStartPayload *payload = node->unk24;
            payload->unk14 = unkC;
            payload->unk4 = arg1;
        }
    } else {
        return 0;
    }

    return 1;
}

/* --- 0x80039D0C: battle command 0x37 "RANGE FADE": start the battle_command_range_fade_task task --- */

/*
 * Departure from the decomp: the command's params are the resource entry's payload
 * (entry +0x0C), a guest address in the retail 0x10-byte entry (battle_resource.h).
 * The task's 0x24-byte payload keeps its retail layout and size, as its callback
 * battle_command_range_fade_task reads it, so the pointers it holds are guest addresses.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When the params apply to the context actor (battle_command_params_apply_to_actor), creates a battle_command_range_fade_task
 * task, counts it in the pending count at battle_state + 0x1C4, and gives it a
 * zeroed 0x24-byte payload holding the actor and the params. Returns 1, else 0. The
 * null and alignment checks only report through the empty debug_print_compiled_out.
 */

/*
 * Group-3 command 0x37 "RANGE FADE" (effect_commands_group3 +0x28 handler, dispatched by
 * battle_match_dispatch_group3_handler): when the params (entry +0xC) apply to the context actor,
 * starts a battle_command_range_fade_task task with a 0x24-byte payload and returns 1; else 0.
 */
int battle_command_range_fade_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1) {
    void *unk4C = ((BattleCommandPutmodelMinusStartInner *)TASK_SLOT0(arg1))->unk4C;
    void *unkC = HOST(arg0->unkC);

    /* Target applicability of params vs actor (context +0x24 -> +0x4C). */
    if (battle_command_params_apply_to_actor(unkC, unk4C) != 0) {
        BattleCommandRangeFadeStartNode *node = task_set_task(task_layer4, battle_command_range_fade_task);
        /* debug_print_compiled_out is an empty diagnostic stub: failures fall through. */
        if (node == 0) {
            debug_print_compiled_out(battle_task_null_message);
        }

        if (((u32)(__UINTPTR_TYPE__)node & 0x1F) != 0) {
            debug_print_compiled_out(battle_task_misaligned_message);
        }

        /* Live command-task count; task callbacks decrement it on exit. */
        battle_state.pending_command_tasks++;
        arena_allocate_filled(&node->unk24, 0x24, 0);
        {
            BattleCommandRangeFadeStartPayload *payload = node->unk24;
            payload->unk20 = GUEST(unkC);
            payload->unk4 = GUEST(arg1);
        }
    } else {
        return 0;
    }

    return 1;
}

/* --- 0x80039DE0: battle command 0x36 "SE REQUEST": start the battle_command_se_request_task task --- */

/*
 * Departure from the decomp: the command's params are the resource entry's payload
 * (entry +0x0C), a guest address in the retail 0x10-byte entry (battle_resource.h).
 * The task's 0x10-byte payload keeps its retail layout and size, as its callback
 * battle_command_se_request_task reads it, so the pointers it holds are guest addresses.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When the params apply to the context actor (battle_command_params_apply_to_actor), creates a battle_command_se_request_task
 * task, counts it in the pending count at battle_state + 0x1C4, and gives it a
 * zeroed 0x10-byte payload holding the actor and the params. Returns 1, else 0. The
 * null and alignment checks only report through the empty debug_print_compiled_out.
 */

/*
 * Group-3 command 0x36 "SE REQUEST" (effect_commands_group3 +0x28 handler, dispatched by
 * battle_match_dispatch_group3_handler): when the params (entry +0xC) apply to the context actor,
 * starts a battle_command_se_request_task task with a 0x10-byte payload and returns 1; else 0.
 */
int battle_command_se_request_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1) {
    void *unk4C = ((BattleCommandPutmodelMinusStartInner *)TASK_SLOT0(arg1))->unk4C;
    void *unkC = HOST(arg0->unkC);

    /* Target applicability of params vs actor (context +0x24 -> +0x4C). */
    if (battle_command_params_apply_to_actor(unkC, unk4C) != 0) {
        BattleCommandSeRequestStartNode *node = task_set_task(task_layer4, battle_command_se_request_task);
        /* debug_print_compiled_out is an empty diagnostic stub: failures fall through. */
        if (node == 0) {
            debug_print_compiled_out(battle_task_null_message);
        }

        if (((u32)(__UINTPTR_TYPE__)node & 0x1F) != 0) {
            debug_print_compiled_out(battle_task_misaligned_message);
        }

        /* Live command-task count; task callbacks decrement it on exit. */
        battle_state.pending_command_tasks++;
        arena_allocate_filled(&node->unk24, 0x10, 0);
        {
            BattleCommandSeRequestStartPayload *payload = node->unk24;
            payload->unkC = GUEST(unkC);
            payload->unk8 = GUEST(arg1);
        }
    } else {
        return 0;
    }

    return 1;
}

/* --- 0x80039EB4: battle command 0x35 "DEBUG FRAME": start the battle_command_debug_frame_task task --- */

/*
 * Departure from the decomp: the command's params are the resource entry's payload
 * (entry +0x0C), a guest address in the retail 0x10-byte entry (battle_resource.h).
 * The task's 0xC-byte payload keeps its retail layout and size, as its callback
 * battle_command_debug_frame_task reads it, so the pointers it holds are guest addresses.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When the params apply to the context actor (battle_command_params_apply_to_actor), creates a battle_command_debug_frame_task
 * task, counts it in the pending count at battle_state + 0x1C4, and gives it a
 * zeroed 0xC-byte payload holding the actor and the params. Returns 1, else 0. The
 * null and alignment checks only report through the empty debug_print_compiled_out.
 */

/*
 * Group-3 command 0x35 "DEBUG FRAME" (effect_commands_group3 +0x28 handler, dispatched by
 * battle_match_dispatch_group3_handler): when the params (entry +0xC) apply to the context actor,
 * starts a battle_command_debug_frame_task task with a 0xC-byte payload and returns 1; else 0.
 */
int battle_command_debug_frame_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1) {
    void *unk4C = ((BattleCommandPutmodelMinusStartInner *)TASK_SLOT0(arg1))->unk4C;
    void *unkC = HOST(arg0->unkC);

    /* Target applicability of params vs actor (context +0x24 -> +0x4C). */
    if (battle_command_params_apply_to_actor(unkC, unk4C) != 0) {
        BattleCommandDragonmoveStartNode *node = task_set_task(task_layer4, battle_command_debug_frame_task);
        /* debug_print_compiled_out is an empty diagnostic stub: failures fall through. */
        if (node == 0) {
            debug_print_compiled_out(battle_task_null_message);
        }

        if (((u32)(__UINTPTR_TYPE__)node & 0x1F) != 0) {
            debug_print_compiled_out(battle_task_misaligned_message);
        }

        /* Live command-task count; task callbacks decrement it on exit. */
        battle_state.pending_command_tasks++;
        arena_allocate_filled(&node->unk24, 0xC, 0);
        {
            BattleCommandDragonmoveStartPayload *payload = node->unk24;
            payload->unk8 = GUEST(unkC);
            payload->unk4 = GUEST(arg1);
        }
    } else {
        return 0;
    }

    return 1;
}

/* --- 0x80039F88: battle command 0x34 "ZOOM SCREEN": start the battle_command_zoom_screen_task task --- */

/*
 * Departure from the decomp: the command's params are the resource entry's payload
 * (entry +0x0C), a guest address in the retail 0x10-byte entry (battle_resource.h).
 * The task's payload is object-shaped (decision 0010): its child record is the host
 * pointer at +0x50, allocated at sizeof(BattleObject) instead of 0x58. The child
 * record keeps its retail layout and size, so the context actor task and the params
 * it holds are guest addresses.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When the params apply to the context actor (battle_command_params_apply_to_actor), creates a battle_command_zoom_screen_task
 * task, counts it in the pending count at battle_state + 0x1C4, gives it a zeroed
 * payload and a zeroed 0x10-byte child record holding the actor and the params, and
 * returns 1; else 0. The null and alignment checks only report through the empty
 * debug_print_compiled_out.
 */

/*
 * Group-3 command 0x34 "ZOOM SCREEN" (effect_commands_group3 +0x28 handler, dispatched by
 * battle_match_dispatch_group3_handler): when the params (entry +0xC) apply to the context actor,
 * starts a battle_command_zoom_screen_task task with a 0x58-byte payload and returns 1; else 0.
 */
int battle_command_zoom_screen_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1) {
    void *unk4C = ((BattleCommandPutmodelMinusStartInner *)TASK_SLOT0(arg1))->unk4C;
    void *unkC = HOST(arg0->unkC);

    /* Target applicability of params vs actor (context +0x24 -> +0x4C). */
    if (battle_command_params_apply_to_actor(unkC, unk4C) != 0) {
        BattleCommandZoomScreenStartNode *node = task_set_task(task_layer4, battle_command_zoom_screen_task);
        /* debug_print_compiled_out is an empty diagnostic stub: failures fall through. */
        if (node == 0) {
            debug_print_compiled_out(battle_task_null_message);
        }

        if (((u32)(__UINTPTR_TYPE__)node & 0x1F) != 0) {
            debug_print_compiled_out(battle_task_misaligned_message);
        }

        /* Live command-task count; task callbacks decrement it on exit. */
        battle_state.pending_command_tasks++;
        arena_allocate_filled(&node->unk24, sizeof(BattleObject), 0);
        {
            BattleCommandZoomScreenStartPayload *payload = node->unk24;
            arena_allocate_filled(&payload->unk4C, 0x10, 0);
            {
                BattleCommandSeRequestStartPayload *child = payload->unk4C;
                child->unkC = GUEST(unkC);
                child->unk8 = GUEST(arg1);
            }
        }
    } else {
        return 0;
    }

    return 1;
}

/* --- 0x8003A070: battle command 0x33 "PARTICLE SPR": start the battle_command_particle_spr_task task --- */

/*
 * Departure from the decomp: the command's params are the resource entry's
 * payload (entry +0x0C), a guest address in the retail 0x10-byte entry
 * (battle_resource.h), and their +0x08 word is the model id battle_model_reference_load_by_id takes, not
 * a pointer. The task's payload is object-shaped (decision 0010): the model record
 * in its first 0x4C bytes and the child record as the host pointer at +0x50,
 * allocated at sizeof(BattleObject) instead of 0x58. The child record keeps its
 * retail layout and size, so the context actor task and the params it holds are
 * guest addresses.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When the params apply to the context actor (battle_command_params_apply_to_actor), loads the model record
 * for the params' id (battle_model_reference_load_by_id), creates a battle_command_particle_spr_task task, counts it in the
 * pending count at battle_state + 0x1C4, gives it a zeroed payload holding the
 * model record and a zeroed 0x30-byte child record holding the actor and the
 * params, and returns 1; else 0. The null and alignment checks only report through
 * the empty debug_print_compiled_out.
 */

/*
 * Group-3 command 0x33 "PARTICLE SPR" (effect_commands_group3 +0x28 handler, dispatched by
 * battle_match_dispatch_group3_handler): when the params (entry +0xC) apply to the context actor,
 * starts a battle_command_particle_spr_task task with a 0x58-byte payload and returns 1; else 0.
 */
int battle_command_particle_spr_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1) {
    BattleCommandParticleSprStartArg0_inner *unkC = (BattleCommandParticleSprStartArg0_inner *)HOST(arg0->unkC);
    void *unk4C = ((BattleCommandPutmodelMinusStartInner *)TASK_SLOT0(arg1))->unk4C;

    /* Target applicability of params vs actor (context +0x24 -> +0x4C). */
    if (battle_command_params_apply_to_actor(unkC, unk4C) != 0) {
        BattleCommandParticleSprStartSnapshot snapshot;
        BattleCommandParticleSprStartNode *node;
        BattleCommandParticleSprStartPayload *payload;
        BattleCommandParticleSprStartChild_payload *child;

        /* 0x4C-byte record for the id at params +0x8. */
        battle_model_reference_load_by_id(unkC->unk8, &snapshot);

        node = task_set_task(task_layer4, battle_command_particle_spr_task);
        /* debug_print_compiled_out is an empty diagnostic stub: failures fall through. */
        if (node == 0) {
            debug_print_compiled_out(battle_task_null_message);
        }

        if (((u32)(__UINTPTR_TYPE__)node & 0x1F) != 0) {
            debug_print_compiled_out(battle_task_misaligned_message);
        }

        /* Live command-task count; task callbacks decrement it on exit. */
        battle_state.pending_command_tasks++;
        arena_allocate_filled(&node->unk24, sizeof(BattleObject), 0);
        payload = node->unk24;
        payload->snapshot = snapshot;
        arena_allocate_filled(&payload->unk4C, 0x30, 0);
        child = payload->unk4C;
        child->unk2C = GUEST(unkC);
        child->unk4 = GUEST(arg1);
    } else {
        return 0;
    }

    return 1;
}

/* --- 0x8003A190: battle command 0x31 "CONE COLISION": start the battle_command_sweeping_hit_area_task task --- */

/*
 * Departure from the decomp: the command's params are the resource entry's
 * payload (entry +0x0C), a guest address in the retail 0x10-byte entry
 * (battle_resource.h). The task's 0x48-byte payload keeps its retail layout and
 * size, as its callback battle_command_sweeping_hit_area_task reads it, so the pointers it holds are guest
 * addresses.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When the params apply to the context actor (battle_command_params_apply_to_actor), creates a battle_command_sweeping_hit_area_task
 * task, counts it in the pending count at battle_state + 0x1C4, and gives it a
 * zeroed 0x48-byte payload holding the actor and the params. Returns 1, else 0. The
 * null and alignment checks only report through the empty debug_print_compiled_out.
 */

/*
 * Group-3 command 0x31 "CONE COLISION" (effect_commands_group3 +0x28 handler, dispatched by
 * battle_match_dispatch_group3_handler): when the params (entry +0xC) apply to the context actor,
 * starts a battle_command_sweeping_hit_area_task task with a 0x48-byte payload and returns 1; else 0.
 */
int battle_command_cone_colision_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1) {
    void *unk4C = ((BattleCommandPutmodelMinusStartInner *)TASK_SLOT0(arg1))->unk4C;
    void *unkC = HOST(arg0->unkC);

    /* Target applicability of params vs actor (context +0x24 -> +0x4C). */
    if (battle_command_params_apply_to_actor(unkC, unk4C) != 0) {
        BattleCommandConeColisionStartNode *node = task_set_task(task_layer4, battle_command_sweeping_hit_area_task);
        /* debug_print_compiled_out is an empty diagnostic stub: failures fall through. */
        if (node == 0) {
            debug_print_compiled_out(battle_task_null_message);
        }

        if (((u32)(__UINTPTR_TYPE__)node & 0x1F) != 0) {
            debug_print_compiled_out(battle_task_misaligned_message);
        }

        /* Live command-task count; task callbacks decrement it on exit. */
        battle_state.pending_command_tasks++;
        arena_allocate_filled(&node->unk24, 0x48, 0);
        {
            BattleCommandConeColisionStartPayload *payload = node->unk24;
            payload->unk44 = GUEST(unkC);
            payload->unk4 = GUEST(arg1);
        }
    } else {
        return 0;
    }

    return 1;
}

/* --- 0x8003A264: battle command 0x30 "SCREENSHOT": start the battle_command_screenshot_task task --- */

/*
 * Departure from the decomp: the command's params are the resource entry's payload
 * (entry +0x0C), a guest address in the retail 0x10-byte entry (battle_resource.h).
 * The task's 0x90-byte payload keeps its retail layout and size, as its callback
 * battle_command_screenshot_task reads it, so the pointers it holds are guest addresses.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When the params apply to the context actor (battle_command_params_apply_to_actor), loads the model record
 * for the params' id (battle_model_reference_load_by_id), creates a battle_command_screenshot_task task, counts it in the
 * pending count at battle_state + 0x1C4, and gives it a zeroed 0x90-byte payload
 * holding the model record, the actor and the params. Returns 1, else 0. The null
 * and alignment checks only report through the empty debug_print_compiled_out.
 */

/*
 * Group-3 command 0x30 "SCREENSHOT" (effect_commands_group3 +0x28 handler, dispatched by
 * battle_match_dispatch_group3_handler): when the params (entry +0xC) apply to the context actor,
 * starts a battle_command_screenshot_task task with a 0x90-byte payload and returns 1; else 0.
 */
int battle_command_screenshot_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1) {
    BattleCommandParticleSprStartArg0_inner *unkC = (BattleCommandParticleSprStartArg0_inner *)HOST(arg0->unkC);
    void *unk4C = ((BattleCommandPutmodelMinusStartInner *)TASK_SLOT0(arg1))->unk4C;

    /* Target applicability of params vs actor (context +0x24 -> +0x4C). */
    if (battle_command_params_apply_to_actor(unkC, unk4C) != 0) {
        BattleCommandParticleSprStartSnapshot snapshot;
        BattleCommandScreenshotStartNode *node;
        BattleCommandScreenshotStartPayload *payload;

        /* 0x4C-byte record for the id at params +0x8. */
        battle_model_reference_load_by_id(unkC->unk8, &snapshot);

        node = task_set_task(task_layer4, battle_command_screenshot_task);
        /* debug_print_compiled_out is an empty diagnostic stub: failures fall through. */
        if (node == 0) {
            debug_print_compiled_out(battle_task_null_message);
        }

        if (((u32)(__UINTPTR_TYPE__)node & 0x1F) != 0) {
            debug_print_compiled_out(battle_task_misaligned_message);
        }

        /* Live command-task count; task callbacks decrement it on exit. */
        battle_state.pending_command_tasks++;
        arena_allocate_filled(&node->unk24, 0x90, 0);
        payload = node->unk24;
        payload->snapshot = snapshot;
        payload->unk8C = GUEST(unkC);
        payload->unk54 = GUEST(arg1);
    } else {
        return 0;
    }

    return 1;
}

/* --- 0x8003A370: battle command 0x2F "UPSMOKE SP": start jittered effect instances per group --- */

/*
 * Departure from the decomp: the request's config is the resource
 * entry's payload (entry +0x0C), a guest address in the retail 0x10-byte entry
 * (battle_resource.h), and its +0x08 word is the model id battle_model_reference_load_by_id takes, not a
 * pointer (as a pointer it moved every later config field by four bytes). The task
 * payloads are object-shaped (decision 0010): the model snapshot in their first
 * 0x4C bytes, the instance state as the host pointer at +0x50 and the retail tail
 * at +0x58, allocated at sizeof(BattleObject) instead of 0x58. The 0x44-byte
 * instance state keeps its retail layout and size, so the owner task and the config
 * it holds are guest addresses.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When the config applies to the owner (battle_command_params_apply_to_actor), loads the model snapshot for
 * the config's id (battle_model_reference_load_by_id) and, for each of the config's groups, draws a start
 * offset, radius, height, interpolation, scale and angle jitter (game_rand) and a
 * render mode (random when the config's is 8), then creates the config's count of
 * battle_command_rising_particles_task tasks, counting each in the pending count at battle_state + 0x1C4 and
 * giving it a payload holding the snapshot and a 0x44-byte instance state with its
 * staggered start and end frames, radius, height, interpolated value, angle, render
 * mode and scaled values. Returns 1, else 0. The null and alignment checks only
 * report through the empty debug_print_compiled_out.
 */

int battle_command_upsmoke_sp_start(Request *request, Task *owner)
{
    Config *config = (Config *)HOST(request->config);
    if (battle_command_params_apply_to_actor(config, owner->payload->state) != 0) {
        Snapshot snapshot;
        s16 group, index, offset;
        float radius, height, interpolation, scale, angle;
        u8 render;
        battle_model_reference_load_by_id(config->model, &snapshot);
        for (group = 0; group < config->groups; group++) {
            if (config->jitter != 0)
                offset = game_rand() % config->jitter;
            else
                offset = 0;
            radius = config->radius_jitter * ((1.0f / 32768.0f) * game_rand());
            height = config->height_jitter * ((1.0f / 32768.0f) * game_rand());
            interpolation = (1.0f / 32768.0f) * game_rand();
            scale = (1.0f / 32768.0f) * game_rand();
            angle = (1.0f / 32768.0f) * game_rand();
            if (scale < 0.8f)
                scale = 0.8f;
            if (config->render == 8)
                render = game_rand() % 4;
            else
                render = config->render;
            angle = 360.0f * angle;
            for (index = 0; index < config->count; index++) {
                Task *task = task_set_task(task_layer4, battle_command_rising_particles_task);
                Payload *payload;
                State *state;
                if (task == 0)
                    debug_print_compiled_out(battle_task_null_message);
                if ((u32)(__UINTPTR_TYPE__)task & 0x1F)
                    debug_print_compiled_out(battle_task_misaligned_message);
                battle_state.pending_command_tasks++;
                arena_allocate_filled(&task->payload, sizeof(BattleObject), 0);
                payload = task->payload;
                payload->snapshot = snapshot;
                arena_allocate_filled(&payload->state, 0x44, 0);
                state = payload->state;
                state->config = GUEST(config);
                state->owner = GUEST(owner);
                state->start = offset + config->step * index + config->start;
                state->end = offset + config->step * index + config->end;
                state->radius = config->radius + radius;
                state->height = config->height + height;
                state->interpolation = config->first - config->second;
                if (state->interpolation < 0.0f)
                    state->interpolation *= -1.0f;
                state->interpolation *= interpolation;
                if (config->first < config->second)
                    state->interpolation += config->first;
                else
                    state->interpolation += config->second;
                state->angle = angle;
                state->render = render;
                state->scale = config->scale * scale;
                state->limit = config->limit * scale;
                state->delta = config->delta * scale;
            }
        }
    } else
        return 0;
    return 1;
}

/* --- 0x8003A75C: battle command 0x2E "ICON CONTROLL": start the battle_command_icon_controll_task task --- */

/*
 * Departure from the decomp: the command's params are the resource entry's
 * payload (entry +0x0C), a guest address in the retail 0x10-byte entry
 * (battle_resource.h). The task's 0xC-byte payload keeps its retail layout and
 * size, as its callback battle_command_icon_controll_task reads it, so the pointers it holds are guest
 * addresses.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When the params apply to the context actor (battle_command_params_apply_to_actor), creates a battle_command_icon_controll_task
 * task, counts it in the pending count at battle_state + 0x1C4, and gives it a
 * zeroed 0xC-byte payload holding the actor and the params. Returns 1, else 0. The
 * null and alignment checks only report through the empty debug_print_compiled_out.
 */

/*
 * Group-3 command 0x2E "ICON CONTROLL" (effect_commands_group3 +0x28 handler, dispatched by
 * battle_match_dispatch_group3_handler): when the params (entry +0xC) apply to the context actor,
 * starts a battle_command_icon_controll_task task with a 0xC-byte payload and returns 1; else 0.
 */
int battle_command_icon_controll_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1) {
    void *unk4C = ((BattleCommandPutmodelMinusStartInner *)TASK_SLOT0(arg1))->unk4C;
    void *unkC = HOST(arg0->unkC);

    /* Target applicability of params vs actor (context +0x24 -> +0x4C). */
    if (battle_command_params_apply_to_actor(unkC, unk4C) != 0) {
        BattleCommandIconControllStartNode *node = task_set_task(task_layer4, battle_command_icon_controll_task);
        /* debug_print_compiled_out is an empty diagnostic stub: failures fall through. */
        if (node == 0) {
            debug_print_compiled_out(battle_task_null_message);
        }
        if (((u32)(__UINTPTR_TYPE__)node & 0x1F) != 0) {
            debug_print_compiled_out(battle_task_misaligned_message);
        }
        /* Live command-task count; task callbacks decrement it on exit. */
        battle_state.pending_command_tasks++;
        arena_allocate_filled(&node->unk24, 0xC, 0);
        {
            BattleCommandIconControllStartPayload *payload = node->unk24;
            payload->unk8 = GUEST(unkC);
            payload->unk4 = GUEST(arg1);
        }
    } else {
        return 0;
    }
    return 1;
}

/* --- 0x8003A830: battle command 0x2D "MODEL BIND": start the battle_command_hold_at_attachment_task task --- */

/*
 * Departure from the decomp: the command's params are the resource entry's payload
 * (entry +0x0C), a guest address in the retail 0x10-byte entry (battle_resource.h).
 * The task's 0x2C-byte payload keeps its retail layout and size, as its callback
 * battle_command_hold_at_attachment_task reads it, so the pointers it holds are guest addresses.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When the params apply to the context actor (battle_command_params_apply_to_actor), creates a battle_command_hold_at_attachment_task
 * task, counts it in the pending count at battle_state + 0x1C4, and gives it a
 * zeroed 0x2C-byte payload holding the actor and the params. Returns 1, else 0. The
 * null and alignment checks only report through the empty debug_print_compiled_out.
 */

int battle_command_model_bind_start(BattleCommandReviveStopStartSource *source, BattleCommandReviveStopStartTarget *target) {
    void *source_value = HOST(source->valueC);

    if (battle_command_params_apply_to_actor(source_value, ((BattleCommandReviveStopStartTargetInner *)TASK_SLOT0(target))->value4C) != 0) {
        BattleCommandModelBindStartNode *node = task_set_task(task_layer4, battle_command_hold_at_attachment_task);
        if (node == 0) {
            debug_print_compiled_out(battle_task_null_message);
        }
        if (((u32)(__UINTPTR_TYPE__)node & 0x1F) != 0) {
            debug_print_compiled_out(battle_task_misaligned_message);
        }
        battle_state.pending_command_tasks++;
        arena_allocate_filled(&node->payload24, 0x2C, 0);
        {
            BattleCommandModelBindStartPayload *payload = node->payload24;
            payload->source24 = GUEST(source_value);
            payload->target4 = GUEST(target);
        }
    } else {
        return 0;
    }
    return 1;
}

/* --- 0x8003A904: battle command 0x2C "CHARA PRESS": start the battle_command_chara_press_task task --- */

/*
 * Departure from the decomp: the command's params are the resource entry's payload
 * (entry +0x0C), a guest address in the retail 0x10-byte entry (battle_resource.h).
 * The task's 0x4C-byte payload keeps its retail layout and size, as its callback
 * battle_command_chara_press_task reads it, so the pointers it holds are guest addresses.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When the params apply to the context actor (battle_command_params_apply_to_actor), creates a battle_command_chara_press_task
 * task, counts it in the pending count at battle_state + 0x1C4, and gives it a
 * zeroed 0x4C-byte payload holding the actor and the params. Returns 1, else 0. The
 * null and alignment checks only report through the empty debug_print_compiled_out.
 */

int battle_command_chara_press_start(BattleCommandReviveStopStartSource *source, BattleCommandReviveStopStartTarget *target) {
    void *source_value = HOST(source->valueC);

    if (battle_command_params_apply_to_actor(source_value, ((BattleCommandReviveStopStartTargetInner *)TASK_SLOT0(target))->value4C) != 0) {
        BattleCommandCharaPressStartNode *node = task_set_task(task_layer4, battle_command_chara_press_task);
        if (node == 0) {
            debug_print_compiled_out(battle_task_null_message);
        }
        if (((u32)(__UINTPTR_TYPE__)node & 0x1F) != 0) {
            debug_print_compiled_out(battle_task_misaligned_message);
        }
        battle_state.pending_command_tasks++;
        arena_allocate_filled(&node->payload24, 0x4C, 0);
        {
            BattleCommandCharaPressStartPayload *payload = node->payload24;
            payload->source48 = GUEST(source_value);
            payload->target4 = GUEST(target);
        }
    } else {
        return 0;
    }
    return 1;
}

/* --- 0x8003A9D8: battle command 0x2B "PAUSE RANGE": start the battle_command_pause_range_task task --- */

/*
 * Departure from the decomp: the command's params are the resource entry's payload
 * (entry +0x0C), a guest address in the retail 0x10-byte entry (battle_resource.h).
 * The task's 0x38-byte payload keeps its retail layout and size, as its callback
 * battle_command_pause_range_task reads it, so the pointers it holds are guest addresses.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When the params apply to the context actor (battle_command_params_apply_to_actor), creates a battle_command_pause_range_task
 * task, counts it in the pending count at battle_state + 0x1C4, and gives it a
 * zeroed 0x38-byte payload holding the actor and the params. Returns 1, else 0. The
 * null and alignment checks only report through the empty debug_print_compiled_out.
 */

int battle_command_pause_range_start(BattleCommandReviveStopStartSource *source, BattleCommandReviveStopStartTarget *target) {
    void *source_value = HOST(source->valueC);

    if (battle_command_params_apply_to_actor(source_value, ((BattleCommandReviveStopStartTargetInner *)TASK_SLOT0(target))->value4C) != 0) {
        BattleCommandPauseRangeStartNode *node = task_set_task(task_layer4, battle_command_pause_range_task);
        if (node == 0) {
            debug_print_compiled_out(battle_task_null_message);
        }
        if (((u32)(__UINTPTR_TYPE__)node & 0x1F) != 0) {
            debug_print_compiled_out(battle_task_misaligned_message);
        }
        battle_state.pending_command_tasks++;
        arena_allocate_filled(&node->payload24, 0x38, 0);
        {
            BattleCommandPauseRangeStartPayload *payload = node->payload24;
            payload->source10 = GUEST(source_value);
            payload->target4 = GUEST(target);
        }
    } else {
        return 0;
    }
    return 1;
}

/* --- 0x8003AAAC: battle command 0x1C "THUNDER": start the battle_beam_effect_task task --- */

/*
 * Departure from the decomp: the command's params are the resource entry's payload (entry
 * +0x0C), a guest address in the retail 0x10-byte entry (battle_resource.h), and
 * their +0x08 word is the model id battle_model_reference_load_by_id takes, not a pointer. The task's
 * payload is object-shaped (decision 0010): the model record in its first 0x4C
 * bytes and the child record as the host pointer at +0x50, allocated at
 * sizeof(BattleObject) instead of 0x58. The child record keeps its retail layout
 * and size, so the context actor task and the params it holds are guest addresses.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When the params apply to the context actor (battle_command_params_apply_to_actor), loads the model record
 * for the params' id (battle_model_reference_load_by_id), creates a battle_beam_effect_task task, counts it in the
 * pending count at battle_state + 0x1C4, gives it a zeroed payload holding the
 * model record and a zeroed 0x40-byte child record holding the actor and the
 * params, and returns 1; else 0. The null and alignment checks only report through
 * the empty debug_print_compiled_out.
 */

int battle_command_thunder_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1) {
    void *unk4C = ((BattleCommandPutmodelMinusStartInner *)TASK_SLOT0(arg1))->unk4C;
    BattleCommandPutmodelMinusStartOwner *unkC = (BattleCommandPutmodelMinusStartOwner *)HOST(arg0->unkC);

    if (battle_command_params_apply_to_actor(unkC, unk4C) != 0) {
        BattleCommandPutmodelMinusStartCopy copy;
        BattleCommandThunderStartNode *node;

        battle_model_reference_load_by_id(unkC->unk8, &copy);
        node = task_set_task(task_layer4, battle_beam_effect_task);
        if (node == 0) {
            debug_print_compiled_out(battle_task_null_message);
        }

        if (((u32)(__UINTPTR_TYPE__)node & 0x1F) != 0) {
            debug_print_compiled_out(battle_task_misaligned_message);
        }

        battle_state.pending_command_tasks++;
        arena_allocate_filled(&node->unk24, sizeof(BattleObject), 0);
        {
            BattleCommandThunderStartPayload *payload = node->unk24;
            payload->copy = copy;
            arena_allocate_filled(&payload->unk4C, 0x40, 0);
            {
                BattleCommandThunderStartChild *child = payload->unk4C;
                child->unk3C = GUEST(unkC);
                child->unk4 = GUEST(arg1);
            }
        }
    } else {
        return 0;
    }

    return 1;
}

/* --- 0x8003ABCC: battle command 0x13 "TARGET MODEL": start the battle_projectile_spawner_task task --- */

/*
 * Departure from the decomp: the command's params are the resource entry's
 * payload (entry +0x0C), a guest address in the retail 0x10-byte entry
 * (battle_resource.h). The task's payload is object-shaped (decision 0010): the
 * model record in its first 0x4C bytes and the child record as the host pointer at
 * +0x50, allocated at sizeof(BattleObject) instead of 0x58. The child record keeps
 * its retail layout and size, so the context actor task it holds is a guest address
 * and the params copy stays at its retail offset.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When the params apply to the context actor (battle_command_params_apply_to_actor), loads the model record
 * for the params' id (+0x08, battle_model_reference_load_by_id), creates a battle_projectile_spawner_task task, counts it in
 * the pending count at battle_state + 0x1C4, gives it a zeroed payload holding the
 * model record and a zeroed 0x8C-byte child record holding the actor and a copy of
 * the params' first 0x7C bytes (at +0x10), and returns 1; else 0. The null and
 * alignment checks only report through the empty debug_print_compiled_out.
 */

int battle_command_target_model_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1) {
    InnerCopy *unkC = (InnerCopy *)HOST(arg0->unkC);
    void *unk4C = ((BattleCommandPutmodelMinusStartInner *)TASK_SLOT0(arg1))->unk4C;

    if (battle_command_params_apply_to_actor(unkC, unk4C) != 0) {
        BattleCommandParticleSprStartSnapshot snapshot;
        BattleCommandTargetModelStartNode *node;
        BattleCommandTargetModelStartPayload *payload;
        BattleCommandTargetModelStartChildPayload *child;

        battle_model_reference_load_by_id(unkC->unk_08, &snapshot);
        node = task_set_task(task_layer4, battle_projectile_spawner_task);
        if (node == 0) {
            debug_print_compiled_out(battle_task_null_message);
        }

        if (((u32)(__UINTPTR_TYPE__)node & 0x1F) != 0) {
            debug_print_compiled_out(battle_task_misaligned_message);
        }

        battle_state.pending_command_tasks++;
        arena_allocate_filled(&node->unk24, sizeof(BattleObject), 0);
        payload = node->unk24;
        payload->snapshot = snapshot;
        arena_allocate_filled(&payload->unk4C, 0x8C, 0);
        child = payload->unk4C;
        child->copy = *(BattleCommandTargetModelStartInnerCopy *)unkC;
        child->unk8 = GUEST(arg1);
    } else {
        return 0;
    }

    return 1;
}

/* --- 0x8003AD14: battle command 0x12 "FADE MODEL": start the battle_model_projectile_task task --- */

/*
 * Departure from the decomp: the command's params are the resource entry's payload
 * (entry +0x0C), a guest address in the retail 0x10-byte entry (battle_resource.h).
 * The task's payload is object-shaped (decision 0010): the model record in its
 * first 0x4C bytes and the child record as the host pointer at +0x50, allocated at
 * sizeof(BattleObject) instead of 0x58. The child record keeps its retail layout
 * and size, so the context actor task it holds is a guest address and the params
 * copy stays at its retail offset.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When the params apply to the context actor (battle_command_params_apply_to_actor), loads the model record
 * for the params' id (+0x08, battle_model_reference_load_by_id), creates a battle_model_projectile_task task, counts it in
 * the pending count at battle_state + 0x1C4, gives it a zeroed payload holding the
 * model record and a zeroed 0xAC-byte child record holding the actor and a copy of
 * the params' first 0x90 bytes (at +0x1C), and returns 1; else 0. The null and
 * alignment checks only report through the empty debug_print_compiled_out.
 */

int battle_command_fade_model_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1) {
    InnerCopy *unkC = (InnerCopy *)HOST(arg0->unkC);
    void *unk4C = ((BattleCommandPutmodelMinusStartInner *)TASK_SLOT0(arg1))->unk4C;

    if (battle_command_params_apply_to_actor(unkC, unk4C) != 0) {
        BattleCommandParticleSprStartSnapshot snapshot;
        BattleCommandFadeModelStartNode *node;
        BattleCommandFadeModelStartPayload *payload;
        BattleCommandFadeModelStartChildPayload *child;

        battle_model_reference_load_by_id(unkC->unk_08, &snapshot);
        node = task_set_task(task_layer4, battle_model_projectile_task);
        if (node == 0) {
            debug_print_compiled_out(battle_task_null_message);
        }

        if (((u32)(__UINTPTR_TYPE__)node & 0x1F) != 0) {
            debug_print_compiled_out(battle_task_misaligned_message);
        }

        battle_state.pending_command_tasks++;
        arena_allocate_filled(&node->unk24, sizeof(BattleObject), 0);
        payload = node->unk24;
        payload->snapshot = snapshot;
        arena_allocate_filled(&payload->unk4C, 0xAC, 0);
        child = payload->unk4C;
        child->copy = *(BattleCommandFadeModelStartInnerCopy *)unkC;
        child->unk4 = GUEST(arg1);
    } else {
        return 0;
    }

    return 1;
}

/* --- 0x8003AE54: battle command 0x28 "CHARASHADOW": start the battle_command_charashadow_task task --- */

/*
 * Departure from the decomp: the command's params are the resource entry's payload
 * (entry +0x0C), a guest address in the retail 0x10-byte entry (battle_resource.h),
 * and their +0x08 word is the model id battle_model_reference_load_by_id takes, not a pointer. The task's
 * payload is object-shaped (decision 0010): the model record in its first 0x4C
 * bytes and the child record as the host pointer at +0x50, allocated at
 * sizeof(BattleObject) instead of 0x58. The child record keeps its retail layout
 * and size, so the context actor task and the params it holds are guest addresses.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When the params apply to the context actor (battle_command_params_apply_to_actor), loads the model record
 * for the params' id (battle_model_reference_load_by_id), creates a battle_command_charashadow_task task, counts it in the
 * pending count at battle_state + 0x1C4, gives it a zeroed payload holding the
 * model record and a zeroed 0x1C-byte child record holding the actor and the
 * params, and returns 1; else 0. The null and alignment checks only report through
 * the empty debug_print_compiled_out.
 */

int battle_command_charashadow_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1) {
    BattleCommandPutmodelMinusStartOwner *resource = (BattleCommandPutmodelMinusStartOwner *)HOST(arg0->unkC);
    void *unk4C = ((BattleCommandPutmodelMinusStartInner *)TASK_SLOT0(arg1))->unk4C;

    if (battle_command_params_apply_to_actor(resource, unk4C) != 0) {
        BattleCommandUpsmokeDxStartCopy copy;
        BattleCommandCharashadowStartNode *node;

        battle_model_reference_load_by_id(resource->unk8, &copy);
        node = task_set_task(task_layer4, battle_command_charashadow_task);
        if (node == 0) {
            debug_print_compiled_out(battle_task_null_message);
        }

        if (((u32)(__UINTPTR_TYPE__)node & 0x1F) != 0) {
            debug_print_compiled_out(battle_task_misaligned_message);
        }

        battle_state.pending_command_tasks++;
        battle_state.pending_command_tasks--;
        arena_allocate_filled(&node->unk24, sizeof(BattleObject), 0);
        {
            BattleCommandCharashadowStartPayload *payload = node->unk24;
            BattleCommandCharashadowStartChild *child;

            payload->copy = copy;
            arena_allocate_filled(&payload->unk4C, 0x1C, 0);
            child = payload->unk4C;
            child->unk18 = GUEST(resource);
            child->unk4 = GUEST(arg1);
        }
    } else {
        return 0;
    }

    return 1;
}

/* --- 0x8003AF7C: battle command 0x03 "PUTMODEL": start the battle_configured_effect_model_task task --- */

/*
 * Departure from the decomp: the command's params are the resource entry's payload
 * (entry +0x0C), a guest address in the retail 0x10-byte entry (battle_resource.h),
 * and their +0x08 word is the model id battle_model_reference_load_by_id takes, not a pointer. The task's
 * payload is object-shaped (decision 0010): the model record in its first 0x4C
 * bytes and the child record as the host pointer at +0x50, allocated at
 * sizeof(BattleObject) instead of 0x58. The child record keeps its retail layout
 * and size, so the context actor task and the params it holds are guest addresses.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When the params apply to the context actor (battle_command_params_apply_to_actor), loads the model record
 * for the params' id (battle_model_reference_load_by_id), creates a battle_configured_effect_model_task task, counts it in the
 * pending count at battle_state + 0x1C4, gives it a zeroed payload holding the
 * model record and a zeroed 0x6C-byte child record holding the actor and the
 * params, and returns 1; else 0. The null and alignment checks only report through
 * the empty debug_print_compiled_out.
 */

int battle_command_putmodel_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1) {
    BattleCommandPutmodelMinusStartOwner *resource = (BattleCommandPutmodelMinusStartOwner *)HOST(arg0->unkC);
    void *unk4C = ((BattleCommandPutmodelMinusStartInner *)TASK_SLOT0(arg1))->unk4C;

    if (battle_command_params_apply_to_actor(resource, unk4C) != 0) {
        BattleCommandUpsmokeDxStartCopy copy;
        BattleCommandPutmodelSpStartNode *node;

        battle_model_reference_load_by_id(resource->unk8, &copy);
        node = task_set_task(task_layer4, battle_configured_effect_model_task);
        if (node == 0) {
            debug_print_compiled_out(battle_task_null_message);
        }

        if (((u32)(__UINTPTR_TYPE__)node & 0x1F) != 0) {
            debug_print_compiled_out(battle_task_misaligned_message);
        }

        battle_state.pending_command_tasks++;
        arena_allocate_filled(&node->unk24, sizeof(BattleObject), 0);
        {
            BattleCommandPutmodelSpStartPayload *payload = node->unk24;
            BattleCommandPutmodelMinusStartChild *child;

            payload->copy = copy;
            arena_allocate_filled(&payload->unk4C, 0x6C, 0);
            child = payload->unk4C;
            child->unk68 = GUEST(resource);
            child->unk4 = GUEST(arg1);
        }
    } else {
        return 0;
    }

    return 1;
}

/* --- 0x8003B09C: battle command 0x1B "TEXSCREEN": start the battle_texture_flash_task task --- */

/*
 * Departure from the decomp: the command's params are the resource entry's payload
 * (entry +0x0C), a guest address in the retail 0x10-byte entry (battle_resource.h),
 * and their +0x08 word is the model id battle_model_reference_load_by_id takes, not a pointer. The task's
 * payload is object-shaped (decision 0010): the model record in its first 0x4C
 * bytes and the child record as the host pointer at +0x50, allocated at
 * sizeof(BattleObject) instead of 0x58. The child record keeps its retail layout
 * and size, so the context actor task and the params it holds are guest addresses.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When the params apply to the context actor (battle_command_params_apply_to_actor), loads the model record
 * for the params' id (battle_model_reference_load_by_id), creates a battle_texture_flash_task task, counts it in the
 * pending count at battle_state + 0x1C4, gives it a zeroed payload holding the
 * model record and a zeroed 0x1C-byte child record holding the actor and the
 * params, and returns 1; else 0. The null and alignment checks only report through
 * the empty debug_print_compiled_out.
 */

int battle_command_texscreen_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1) {
    void *unk4C = ((BattleCommandPutmodelMinusStartInner *)TASK_SLOT0(arg1))->unk4C;
    BattleCommandPutmodelMinusStartOwner *unkC = (BattleCommandPutmodelMinusStartOwner *)HOST(arg0->unkC);

    if (battle_command_params_apply_to_actor(unkC, unk4C) != 0) {
        BattleCommandPutmodelMinusStartCopy copy;
        BattleCommandTexscreenexStartNode *node;

        if ((int)unkC->unk8 != 0) {
            battle_model_reference_load_by_id(unkC->unk8, &copy);
        } else {
            memset(&copy, 0, sizeof(copy));
        }

        node = task_set_task(task_layer4, battle_texture_flash_task);
        if (node == 0) {
            debug_print_compiled_out(battle_task_null_message);
        }

        if (((u32)(__UINTPTR_TYPE__)node & 0x1F) != 0) {
            debug_print_compiled_out(battle_task_misaligned_message);
        }

        battle_state.pending_command_tasks++;
        arena_allocate_filled(&node->unk24, sizeof(BattleObject), 0);
        {
            BattleCommandTexscreenexStartPayload *payload = node->unk24;
            payload->copy = copy;
            arena_allocate_filled(&payload->unk4C, 0x1C, 0);
            {
                BattleCommandTexscreenexStartInner_payload *inner = payload->unk4C;
                inner->unk14 = GUEST(unkC);
                inner->unk4 = GUEST(arg1);
            }
        }
    } else {
        return 0;
    }

    return 1;
}

/* --- 0x8003B1D8: battle command 0x04 "SET COMMAND": start the battle_command_set_command_task task --- */

/*
 * Departure from the decomp: the command's params are the resource entry's payload
 * (entry +0x0C), a guest address in the retail 0x10-byte entry (battle_resource.h).
 * The task's 0x2C-byte payload keeps its retail layout and size, as its callback
 * battle_command_set_command_task reads it, so the pointers it holds are guest addresses.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When the params apply to the context actor (battle_command_params_apply_to_actor), creates a battle_command_set_command_task
 * task, counts it in the pending count at battle_state + 0x1C4, and gives it a
 * zeroed 0x2C-byte payload holding the actor and values copied from the params.
 * Returns 1, else 0. The null and alignment checks only report through the empty
 * debug_print_compiled_out.
 */

int battle_command_set_command_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1) {
    void *unk4C = ((BattleCommandPutmodelMinusStartInner *)TASK_SLOT0(arg1))->unk4C;
    BattleCommandSetCommandStartCopy *unkC = (BattleCommandSetCommandStartCopy *)HOST(arg0->unkC);

    if (battle_command_params_apply_to_actor(unkC, unk4C) != 0) {
        BattleCommandSetCommandStartNode *node = task_set_task(task_layer4, battle_command_set_command_task);
        if (node == 0) {
            debug_print_compiled_out(battle_task_null_message);
        }
        if (((u32)(__UINTPTR_TYPE__)node & 0x1F) != 0) {
            debug_print_compiled_out(battle_task_misaligned_message);
        }
        battle_state.pending_command_tasks++;
        arena_allocate_filled(&node->unk24, 0x2C, 0);
        {
            BattleCommandSetCommandStartPayload *payload = node->unk24;
            payload->copy = *unkC;
            payload->unk8 = GUEST(arg1);
        }
    } else {
        return 0;
    }
    return 1;
}

/* --- 0x8003B2E0: battle command 0x00 "UPSMOKE": start the battle_drifting_animated_sprite_task task --- */

/*
 * Departure from the decomp: the command's params are the resource entry's payload (entry
 * +0x0C), a guest address in the retail 0x10-byte entry (battle_resource.h), and
 * their +0x08 word is the model id battle_model_reference_load_by_id takes, not a pointer (as a pointer
 * it also moved every later params field). The task payloads are object-shaped
 * (decision 0010): the model record in their first 0x4C bytes and the child record
 * as the host pointer at +0x50, allocated at sizeof(BattleObject) instead of 0x58.
 * The child records keep their retail layout and size, so the context actor task
 * they hold is a guest address and the params copy stays at its retail offset.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When the params apply to the context actor (battle_command_params_apply_to_actor), loads the model record
 * for the params' id (+0x08, battle_model_reference_load_by_id) and, for each of the params' count
 * (+0x28) instances, creates a battle_drifting_animated_sprite_task task, counts it in the pending count at
 * battle_state + 0x1C4 and gives it a zeroed payload holding the model record and a
 * zeroed 0x6C-byte child record holding the actor and a copy of the params' first
 * 0x4C bytes (at +0x20), with the halfwords at +0x14/+0x16 advanced by the instance
 * index times the params' step (+0x2A); returns 1, else 0. The null and alignment
 * checks only report through the empty debug_print_compiled_out.
 */

int battle_command_upsmoke_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1) {
    short index;
    BattleCommandUpsmokeStartResource *resource = (BattleCommandUpsmokeStartResource *)HOST(arg0->unkC);
    void *unk4C = ((BattleCommandPutmodelMinusStartInner *)TASK_SLOT0(arg1))->unk4C;

    if (battle_command_params_apply_to_actor(resource, unk4C) != 0) {
        BattleCommandUpsmokeDxStartCopy copy;
        battle_model_reference_load_by_id(resource->unk8, &copy);
        for (index = 0; index < resource->unk28; index++) {
            BattleCommandUpsmokeStartNode *node;

            node = task_set_task(task_layer4, battle_drifting_animated_sprite_task);
            if (node == 0) {
                debug_print_compiled_out(battle_task_null_message);
            }

            if (((u32)(__UINTPTR_TYPE__)node & 0x1F) != 0) {
                debug_print_compiled_out(battle_task_misaligned_message);
            }

            battle_state.pending_command_tasks++;
            arena_allocate_filled(&node->unk24, sizeof(BattleObject), 0);
            {
                BattleCommandUpsmokeStartPayload *payload = node->unk24;
                BattleCommandUpsmokeStartChild *child;

                payload->copy = copy;
                arena_allocate_filled(&payload->unk4C, 0x6C, 0);
                child = payload->unk4C;
                child->copy = *resource;
                child->copy.unk14 += index * resource->unk2A;
                child->copy.unk16 += index * resource->unk2A;
                child->unk4 = GUEST(arg1);
            }
        }
    } else {
        return 0;
    }

    return 1;
}

/* --- 0x8003B464: battle command 0x08 "UPSMOKE EX": start the battle_particle_group_spawn_two_level task --- */

/*
 * Departure from the decomp: the command's params are the resource entry's payload
 * (entry +0x0C), a guest address in the retail 0x10-byte entry (battle_resource.h),
 * and their +0x08 word is the model id battle_model_reference_load_by_id takes, not a pointer. The task's
 * payload is object-shaped (decision 0010): the model record in its first 0x4C
 * bytes and the child record as the host pointer at +0x50, allocated at
 * sizeof(BattleObject) instead of 0x58. The child record keeps its retail layout
 * and size, so the context actor task and the params it holds are guest addresses.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When the params apply to the context actor (battle_command_params_apply_to_actor), loads the model record
 * for the params' id (battle_model_reference_load_by_id), creates a battle_particle_group_spawn_two_level task, counts it in the
 * pending count at battle_state + 0x1C4, gives it a zeroed payload holding the
 * model record and a zeroed 0x90-byte child record holding the actor and the
 * params, and returns 1; else 0. The null and alignment checks only report through
 * the empty debug_print_compiled_out.
 */

int battle_command_upsmoke_ex_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1) {
    void *unk4C = ((BattleCommandPutmodelMinusStartInner *)TASK_SLOT0(arg1))->unk4C;
    BattleCommandPutmodelMinusStartOwner *unkC = (BattleCommandPutmodelMinusStartOwner *)HOST(arg0->unkC);

    if (battle_command_params_apply_to_actor(unkC, unk4C) != 0) {
        BattleCommandPutmodelMinusStartCopy copy;
        BattleCommandUpsmokeExStartNode *node;

        battle_model_reference_load_by_id(unkC->unk8, &copy);
        node = task_set_task(task_layer4, battle_particle_group_spawn_two_level);
        if (node == 0) {
            debug_print_compiled_out(battle_task_null_message);
        }

        if (((u32)(__UINTPTR_TYPE__)node & 0x1F) != 0) {
            debug_print_compiled_out(battle_task_misaligned_message);
        }

        battle_state.pending_command_tasks++;
        arena_allocate_filled(&node->unk24, sizeof(BattleObject), 0);
        {
            BattleCommandUpsmokeExStartPayload *payload = node->unk24;
            payload->copy = copy;
            arena_allocate_filled(&payload->unk4C, 0x90, 0);
            {
                BattleCommandUpsmokeExStartChild *child = payload->unk4C;
                child->unk8C = GUEST(unkC);
                child->unk4 = GUEST(arg1);
            }
        }
    } else {
        return 0;
    }

    return 1;
}

/* --- 0x8003B584: battle command 0x01 "UPCIRCLE": start the battle_rising_sprite_ring_task task --- */

/*
 * Departure from the decomp: the command's params are the resource entry's payload
 * (entry +0x0C), a guest address in the retail 0x10-byte entry (battle_resource.h),
 * and their +0x08 word is the model id battle_model_reference_load_by_id takes, not a pointer (as a
 * pointer it also moved every later params field). The task payloads are
 * object-shaped (decision 0010): the model record in their first 0x4C bytes and the
 * child record as the host pointer at +0x50, allocated at sizeof(BattleObject)
 * instead of 0x58. The child records keep their retail layout and size, so the
 * context actor task they hold is a guest address and the params copy stays at its
 * retail offset.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When the params apply to the context actor (battle_command_params_apply_to_actor), loads the model record
 * for the params' id (+0x08, battle_model_reference_load_by_id) and, for each of the params' count
 * (+0x28) instances, creates a battle_rising_sprite_ring_task task, counts it in the pending count at
 * battle_state + 0x1C4 and gives it a zeroed payload holding the model record and a
 * zeroed 0x54-byte child record holding the actor and a copy of the params' first
 * 0x44 bytes (at +0x10), with the halfwords at +0x14/+0x16 advanced by the instance
 * index times the params' step (+0x2A); returns 1, else 0. The null and alignment
 * checks only report through the empty debug_print_compiled_out.
 */

int battle_command_upcircle_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1) {
    short index;
    BattleCommandUpcircleStartResource *resource = (BattleCommandUpcircleStartResource *)HOST(arg0->unkC);
    void *unk4C = ((BattleCommandPutmodelMinusStartInner *)TASK_SLOT0(arg1))->unk4C;

    if (battle_command_params_apply_to_actor(resource, unk4C) != 0) {
        BattleCommandUpsmokeDxStartCopy copy;
        battle_model_reference_load_by_id(resource->unk8, &copy);
        for (index = 0; index < resource->unk28; index++) {
            BattleCommandUpcircleStartNode *node;

            node = task_set_task(task_layer4, battle_rising_sprite_ring_task);
            if (node == 0) {
                debug_print_compiled_out(battle_task_null_message);
            }

            if (((u32)(__UINTPTR_TYPE__)node & 0x1F) != 0) {
                debug_print_compiled_out(battle_task_misaligned_message);
            }

            battle_state.pending_command_tasks++;
            arena_allocate_filled(&node->unk24, sizeof(BattleObject), 0);
            {
                BattleCommandUpcircleStartPayload *payload = node->unk24;
                BattleCommandUpcircleStartChild *child;

                payload->copy = copy;
                arena_allocate_filled(&payload->unk4C, 0x54, 0);
                child = payload->unk4C;
                child->copy = *resource;
                child->copy.unk14 += index * resource->unk2A;
                child->copy.unk16 += index * resource->unk2A;
                child->unk4 = GUEST(arg1);
            }
        }
    } else {
        return 0;
    }

    return 1;
}

/* --- 0x8003B708: battle command 0x11 "UPCIRCLEEX": start the battle_animated_sprite_ring_task task --- */

/*
 * Departure from the decomp: the command's params are the resource entry's payload
 * (entry +0x0C), a guest address in the retail 0x10-byte entry (battle_resource.h),
 * and their +0x08 word is the model id battle_model_reference_load_by_id takes, not a pointer (as a
 * pointer it also moved every later params field). The task payloads are
 * object-shaped (decision 0010): the model record in their first 0x4C bytes and the
 * child record as the host pointer at +0x50, allocated at sizeof(BattleObject)
 * instead of 0x58. The child records keep their retail layout and size, so the
 * context actor task they hold is a guest address and the params copy stays at its
 * retail offset.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When the params apply to the context actor (battle_command_params_apply_to_actor), loads the model record
 * for the params' id (+0x08, battle_model_reference_load_by_id) and, for each of the params' count
 * (+0x2A) instances, creates a battle_animated_sprite_ring_task task, counts it in the pending count at
 * battle_state + 0x1C4 and gives it a zeroed payload holding the model record and a
 * zeroed 0x7C-byte child record holding the actor and a copy of the params' first
 * 0x58 bytes (at +0x24), with the halfwords at +0x14/+0x16 advanced by the instance
 * index times the params' step (+0x2C); returns 1, else 0. The null and alignment
 * checks only report through the empty debug_print_compiled_out.
 */

int battle_command_upcircleex_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1) {
    short index;
    BattleCommandUpcircleexStartResource *resource = (BattleCommandUpcircleexStartResource *)HOST(arg0->unkC);
    void *unk4C = ((BattleCommandPutmodelMinusStartInner *)TASK_SLOT0(arg1))->unk4C;

    if (battle_command_params_apply_to_actor(resource, unk4C) != 0) {
        BattleCommandUpsmokeDxStartCopy copy;
        battle_model_reference_load_by_id(resource->unk8, &copy);
        for (index = 0; index < resource->unk2A; index++) {
            BattleCommandUpcircleexStartNode *node;

            node = task_set_task(task_layer4, battle_animated_sprite_ring_task);
            if (node == 0) {
                debug_print_compiled_out(battle_task_null_message);
            }

            if (((u32)(__UINTPTR_TYPE__)node & 0x1F) != 0) {
                debug_print_compiled_out(battle_task_misaligned_message);
            }

            battle_state.pending_command_tasks++;
            arena_allocate_filled(&node->unk24, sizeof(BattleObject), 0);
            {
                BattleCommandUpcircleexStartPayload *payload = node->unk24;
                BattleCommandUpcircleexStartChild *child;

                payload->copy = copy;
                arena_allocate_filled(&payload->unk4C, 0x7C, 0);
                child = payload->unk4C;
                child->copy = *resource;
                child->copy.unk14 += index * resource->unk2C;
                child->copy.unk16 += index * resource->unk2C;
                child->unk4 = GUEST(arg1);
            }
        }
    } else {
        return 0;
    }

    return 1;
}

/* --- 0x8003B884: battle command 0x1A "SMOKE": start the battle_sprite_ring_rotating_task task --- */

/*
 * Departure from the decomp: the command's params are the resource entry's payload (entry
 * +0x0C), a guest address in the retail 0x10-byte entry (battle_resource.h), and
 * their +0x08 word is the model id battle_model_reference_load_by_id takes, not a pointer (as a pointer
 * it also moved every later params field). The task payloads are object-shaped
 * (decision 0010): the model record in their first 0x4C bytes and the child record
 * as the host pointer at +0x50, allocated at sizeof(BattleObject) instead of 0x58.
 * The child records keep their retail layout and size, so the context actor task
 * they hold is a guest address and the params copy stays at its retail offset.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When the params apply to the context actor (battle_command_params_apply_to_actor), loads the model record
 * for the params' id (+0x08, battle_model_reference_load_by_id) and, for each of the params' count
 * (+0x2A) instances, creates a battle_sprite_ring_rotating_task task, counts it in the pending count at
 * battle_state + 0x1C4 and gives it a zeroed payload holding the model record and a
 * zeroed 0x184-byte child record holding the actor and a copy of the params' first
 * 0x15C bytes (at +0x28), its halfwords +0x00/+0x02 being the params' +0x14/+0x16
 * advanced by the instance index times the params' step (+0x2C); returns 1, else 0.
 * The null and alignment checks only report through the empty debug_print_compiled_out.
 */

int battle_command_smoke_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1) {
    short index;
    BattleCommandSmokeStartResource *resource = (BattleCommandSmokeStartResource *)HOST(arg0->unkC);
    void *unk4C = ((BattleCommandPutmodelMinusStartInner *)TASK_SLOT0(arg1))->unk4C;

    if (battle_command_params_apply_to_actor(resource, unk4C) != 0) {
        BattleCommandUpsmokeDxStartCopy copy;
        battle_model_reference_load_by_id(resource->unk8, &copy);
        for (index = 0; index < resource->unk2A; index++) {
            BattleCommandSmokeStartNode *node;

            node = task_set_task(task_layer4, battle_sprite_ring_rotating_task);
            if (node == 0) {
                debug_print_compiled_out(battle_task_null_message);
            }

            if (((u32)(__UINTPTR_TYPE__)node & 0x1F) != 0) {
                debug_print_compiled_out(battle_task_misaligned_message);
            }

            battle_state.pending_command_tasks++;
            arena_allocate_filled(&node->unk24, sizeof(BattleObject), 0);
            {
                BattleCommandSmokeStartPayload *payload = node->unk24;
                BattleCommandSmokeStartChild *child;

                payload->copy = copy;
                arena_allocate_filled(&payload->unk4C, 0x184, 0);
                child = payload->unk4C;
                child->copy = *resource;
                child->unk8 = GUEST(arg1);
                child->unk0 = resource->unk14 + index * resource->unk2C;
                child->unk2 = resource->unk16 + index * resource->unk2C;
            }
        }
    } else {
        return 0;
    }

    return 1;
}

/* --- 0x8003BA08: battle command 0x46 "SPARC MODEL": start the battle_particle_burst_emitter_task task --- */

/*
 * Departure from the decomp: the command's params are the resource entry's payload
 * (entry +0x0C), a guest address in the retail 0x10-byte entry (battle_resource.h).
 * The task's payload is object-shaped (decision 0010): the model record in its
 * first 0x4C bytes and the child record as the host pointer at +0x50, allocated at
 * sizeof(BattleObject) instead of 0x58. The child record keeps its retail layout
 * and size, so the context actor task it holds is a guest address and the params
 * copy stays at its retail offset.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When the params apply to the context actor (battle_command_params_apply_to_actor), loads the model record
 * for the params' id (+0x08, battle_model_reference_load_by_id), creates a battle_particle_burst_emitter_task task, counts it in
 * the pending count at battle_state + 0x1C4, gives it a zeroed payload holding the
 * model record and a zeroed 0x18C-byte child record holding the actor and a copy of
 * the params' first 0x164 bytes (at +0x28), and returns 1; else 0. The null and
 * alignment checks only report through the empty debug_print_compiled_out.
 */

int battle_command_sparc_model_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1) {
    InnerCopy *unkC = (InnerCopy *)HOST(arg0->unkC);
    void *unk4C = ((BattleCommandPutmodelMinusStartInner *)TASK_SLOT0(arg1))->unk4C;

    if (battle_command_params_apply_to_actor(unkC, unk4C) != 0) {
        BattleCommandParticleSprStartSnapshot snapshot;
        BattleCommandSparcModelStartNode *node;
        BattleCommandSparcModelStartPayload *payload;
        BattleCommandSparcModelStartChildPayload *child;

        battle_model_reference_load_by_id(unkC->unk_08, &snapshot);
        node = task_set_task(task_layer4, battle_particle_burst_emitter_task);
        if (node == 0) {
            debug_print_compiled_out(battle_task_null_message);
        }

        if (((u32)(__UINTPTR_TYPE__)node & 0x1F) != 0) {
            debug_print_compiled_out(battle_task_misaligned_message);
        }

        battle_state.pending_command_tasks++;
        arena_allocate_filled(&node->unk24, sizeof(BattleObject), 0);
        payload = node->unk24;
        payload->snapshot = snapshot;
        arena_allocate_filled(&payload->unk4C, 0x18C, 0);
        child = payload->unk4C;
        child->copy = *(InnerCopy *)unkC;
        child->unk4 = GUEST(arg1);
    } else {
        return 0;
    }

    return 1;
}

/* --- 0x8003BB50: battle command 0x19 "PUTCOPYMODEL": start the battle_character_colour_flash_task task --- */

/*
 * Departure from the decomp: the command's params are the resource entry's
 * payload (entry +0x0C), a guest address in the retail 0x10-byte entry
 * (battle_resource.h). The task's 0x64-byte payload keeps its retail layout and
 * size, as its callback battle_character_colour_flash_task reads it, so the pointers it holds are guest
 * addresses.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When the params apply to the context actor (battle_command_params_apply_to_actor), then for each index
 * from the params' start (+0x14) up to their end (+0x16) that is a multiple of
 * their divisor (+0x4E), creates a battle_character_colour_flash_task task, counts it in the pending count
 * at battle_state + 0x1C4 and gives it a zeroed 0x64-byte payload holding the
 * actor, the params, the index and the next index. Returns 1, else 0. The null and
 * alignment checks only report through the empty debug_print_compiled_out.
 */

int battle_command_putcopymodel_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1) {
    short index;
    void *unk4C = ((BattleCommandPutmodelMinusStartInner *)TASK_SLOT0(arg1))->unk4C;
    BattleCommandPutcopymodelStartResource *unkC = (BattleCommandPutcopymodelStartResource *)HOST(arg0->unkC);

    if (battle_command_params_apply_to_actor(unkC, unk4C) != 0) {
        for (index = unkC->start; index < unkC->end; index++) {
            if ((index % unkC->divisor) == 0) {
                BattleCommandPutcopymodelStartNode *node = task_set_task(task_layer4, battle_character_colour_flash_task);
                BattleCommandPutcopymodelStartPayload *payload;

                if (node == 0) {
                    debug_print_compiled_out(battle_task_null_message);
                }
                if (((u32)(__UINTPTR_TYPE__)node & 0x1F) != 0) {
                    debug_print_compiled_out(battle_task_misaligned_message);
                }
                battle_state.pending_command_tasks++;
                arena_allocate_filled(&node->unk24, 0x64, 0);
                payload = node->unk24;
                payload->resource = GUEST(unkC);
                payload->unk4 = GUEST(arg1);
                payload->index = index;
                payload->next = payload->index + 1;
            }
        }
    } else {
        return 0;
    }
    return 1;
}

/* --- 0x8003BC58: battle command 0x18 "TEXCHANGE": start the battle_effect_copy_texture_to_character task --- */

/*
 * Departure from the decomp: the command's params are the resource entry's payload
 * (entry +0x0C), a guest address in the retail 0x10-byte entry (battle_resource.h),
 * and their +0x08 word is the model id battle_model_reference_load_by_id takes, not a pointer. The task's
 * payload is object-shaped (decision 0010): the model record in its first 0x4C
 * bytes and the child record as the host pointer at +0x50, allocated at
 * sizeof(BattleObject) instead of 0x58. The child record keeps its retail layout
 * and size, so the context actor task and the params it holds are guest addresses.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When the params apply to the context actor (battle_command_params_apply_to_actor), loads the model record
 * for the params' id (battle_model_reference_load_by_id), creates a battle_effect_copy_texture_to_character task, counts it in the
 * pending count at battle_state + 0x1C4, gives it a zeroed payload holding the
 * model record and a zeroed 0x8-byte child record holding the actor and the params,
 * and returns 1; else 0. The null and alignment checks only report through the
 * empty debug_print_compiled_out.
 */

int battle_command_texchange_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1) {
    void *unk4C = ((BattleCommandPutmodelMinusStartInner *)TASK_SLOT0(arg1))->unk4C;
    BattleCommandPutmodelMinusStartOwner *unkC = (BattleCommandPutmodelMinusStartOwner *)HOST(arg0->unkC);

    if (battle_command_params_apply_to_actor(unkC, unk4C) != 0) {
        BattleCommandPutmodelMinusStartCopy copy;
        BattleCommandTexchangeStartNode *node;

        battle_model_reference_load_by_id(unkC->unk8, &copy);
        node = task_set_task(task_layer4, battle_effect_copy_texture_to_character);
        if (node == 0) {
            debug_print_compiled_out(battle_task_null_message);
        }

        if (((u32)(__UINTPTR_TYPE__)node & 0x1F) != 0) {
            debug_print_compiled_out(battle_task_misaligned_message);
        }

        battle_state.pending_command_tasks++;
        arena_allocate_filled(&node->unk24, sizeof(BattleObject), 0);
        {
            BattleCommandTexchangeStartPayload *payload = node->unk24;
            payload->copy = copy;
            arena_allocate_filled(&payload->unk4C, 0x8, 0);
            {
                BattleCommandTexchangeStartChild *child = payload->unk4C;
                child->unk4 = GUEST(unkC);
                child->unk0 = GUEST(arg1);
            }
        }
    } else {
        return 0;
    }

    return 1;
}

/* --- 0x8003BD78: battle command 0x17 "POLYWALL": start the battle_four_point_quad_task task --- */

/*
 * Departure from the decomp: the command's params are the resource entry's payload
 * (entry +0x0C), a guest address in the retail 0x10-byte entry (battle_resource.h),
 * and their +0x08 word is the model id battle_model_reference_load_by_id takes, not a pointer. The task's
 * payload is object-shaped (decision 0010): the model record in its first 0x4C
 * bytes and the child record as the host pointer at +0x50, allocated at
 * sizeof(BattleObject) instead of 0x58. The child record keeps its retail layout
 * and size, so the context actor task and the params it holds are guest addresses.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When the params apply to the context actor (battle_command_params_apply_to_actor), loads the model record
 * for the params' id (battle_model_reference_load_by_id), creates a battle_four_point_quad_task task, counts it in the
 * pending count at battle_state + 0x1C4, gives it a zeroed payload holding the
 * model record and a zeroed 0x54-byte child record holding the actor and the
 * params, and returns 1; else 0. The null and alignment checks only report through
 * the empty debug_print_compiled_out.
 */

int battle_command_polywall_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1) {
    void *unk4C = ((BattleCommandPutmodelMinusStartInner *)TASK_SLOT0(arg1))->unk4C;
    BattleCommandPutmodelMinusStartOwner *unkC = (BattleCommandPutmodelMinusStartOwner *)HOST(arg0->unkC);

    if (battle_command_params_apply_to_actor(unkC, unk4C) != 0) {
        BattleCommandPutmodelMinusStartCopy copy;
        BattleCommandPolywallStartNode *node;

        battle_model_reference_load_by_id(unkC->unk8, &copy);
        node = task_set_task(task_layer4, battle_four_point_quad_task);
        if (node == 0) {
            debug_print_compiled_out(battle_task_null_message);
        }

        if (((u32)(__UINTPTR_TYPE__)node & 0x1F) != 0) {
            debug_print_compiled_out(battle_task_misaligned_message);
        }

        battle_state.pending_command_tasks++;
        arena_allocate_filled(&node->unk24, sizeof(BattleObject), 0);
        {
            BattleCommandPolywallStartPayload *payload = node->unk24;
            payload->copy = copy;
            arena_allocate_filled(&payload->unk4C, 0x54, 0);
            {
                BattleCommandPolywallStartChild *child = payload->unk4C;
                child->unk50 = GUEST(unkC);
                child->unk8 = GUEST(arg1);
            }
        }
    } else {
        return 0;
    }

    return 1;
}

/* --- 0x8003BE98: battle command 0x16 "CHARA COLOR": start the battle_command_chara_color_task task --- */

/*
 * Departure from the decomp: the command's params are the resource entry's payload
 * (entry +0x0C), a guest address in the retail 0x10-byte entry (battle_resource.h).
 * The task's 0x10-byte payload keeps its retail layout and size, as its callback
 * battle_command_chara_color_task reads it, so the pointers it holds are guest addresses.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When the params apply to the context actor (battle_command_params_apply_to_actor), creates a battle_command_chara_color_task
 * task, counts it in the pending count at battle_state + 0x1C4, and gives it a
 * zeroed 0x10-byte payload holding the actor and the params. Returns 1, else 0. The
 * null and alignment checks only report through the empty debug_print_compiled_out.
 */

/*
 * Group-3 command 0x16 "CHARA COLOR" (effect_commands_group3 +0x28 handler, dispatched by
 * battle_match_dispatch_group3_handler): when the params (entry +0xC) apply to the context actor,
 * starts a battle_command_chara_color_task task with a 0x10-byte payload and returns 1; else 0.
 */
int battle_command_chara_color_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1) {
    void *unk4C = ((BattleCommandPutmodelMinusStartInner *)TASK_SLOT0(arg1))->unk4C;
    void *unkC = HOST(arg0->unkC);

    /* Target applicability of params vs actor (context +0x24 -> +0x4C). */
    if (battle_command_params_apply_to_actor(unkC, unk4C) != 0) {
        BattleCommandCharaColorStartNode *node = task_set_task(task_layer4, battle_command_chara_color_task);
        /* debug_print_compiled_out is an empty diagnostic stub: failures fall through. */
        if (node == 0) {
            debug_print_compiled_out(battle_task_null_message);
        }
        if (((u32)(__UINTPTR_TYPE__)node & 0x1F) != 0) {
            debug_print_compiled_out(battle_task_misaligned_message);
        }
        /* Live command-task count; task callbacks decrement it on exit. */
        battle_state.pending_command_tasks++;
        arena_allocate_filled(&node->unk24, 0x10, 0);
        {
            BattleCommandCharaColorStartPayload *payload = node->unk24;
            payload->unkC = GUEST(unkC);
            payload->unk8 = GUEST(arg1);
        }
    } else {
        return 0;
    }
    return 1;
}

/* --- 0x8003BF6C: group-3 command 0x15 "FLAIREWING" handler --- */

/* Group-3 command 0x15 "FLAIREWING" handler: does nothing, reports handled. */
int battle_command_flairewing_handler(void) {
    return 1;
}

/* --- 0x8003BF74: battle command 0x14 "TARGET SPR": start the battle_homing_projectile_emitter_task task --- */

/*
 * Departure from the decomp: the command's params are the resource entry's payload
 * (entry +0x0C), a guest address in the retail 0x10-byte entry (battle_resource.h),
 * and their +0x08 word is the model id battle_model_reference_load_by_id takes, not a pointer. The task's
 * payload is object-shaped (decision 0010): the model record in its first 0x4C
 * bytes and the child record as the host pointer at +0x50, allocated at
 * sizeof(BattleObject) instead of 0x58. The child record keeps its retail layout
 * and size, so the context actor task and the params it holds are guest addresses.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When the params apply to the context actor (battle_command_params_apply_to_actor), loads the model record
 * for the params' id (battle_model_reference_load_by_id), creates a battle_homing_projectile_emitter_task task, counts it in the
 * pending count at battle_state + 0x1C4, gives it a zeroed payload holding the
 * model record and a zeroed 0x38-byte child record holding the actor and the
 * params, and returns 1; else 0. The null and alignment checks only report through
 * the empty debug_print_compiled_out.
 */

/*
 * Group-3 command 0x14 "TARGET SPR" (effect_commands_group3 +0x28 handler, dispatched by
 * battle_match_dispatch_group3_handler): when the params (entry +0xC) apply to the context actor,
 * starts a battle_homing_projectile_emitter_task task with a 0x58-byte payload and returns 1; else 0.
 */
int battle_command_target_spr_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1) {
    BattleCommandParticleSprStartArg0_inner *unkC = (BattleCommandParticleSprStartArg0_inner *)HOST(arg0->unkC);
    void *unk4C = ((BattleCommandPutmodelMinusStartInner *)TASK_SLOT0(arg1))->unk4C;

    /* Target applicability of params vs actor (context +0x24 -> +0x4C). */
    if (battle_command_params_apply_to_actor(unkC, unk4C) != 0) {
        BattleCommandParticleSprStartSnapshot snapshot;
        BattleCommandTargetSprStartNode *node;
        BattleCommandTargetSprStartPayload *payload;
        BattleCommandTargetSprStartChild_payload *child;

        /* 0x4C-byte record for the id at params +0x8. */
        battle_model_reference_load_by_id(unkC->unk8, &snapshot);

        node = task_set_task(task_layer4, battle_homing_projectile_emitter_task);
        /* debug_print_compiled_out is an empty diagnostic stub: failures fall through. */
        if (node == 0) {
            debug_print_compiled_out(battle_task_null_message);
        }

        if (((u32)(__UINTPTR_TYPE__)node & 0x1F) != 0) {
            debug_print_compiled_out(battle_task_misaligned_message);
        }

        /* Live command-task count; task callbacks decrement it on exit. */
        battle_state.pending_command_tasks++;
        arena_allocate_filled(&node->unk24, sizeof(BattleObject), 0);
        payload = node->unk24;
        payload->snapshot = snapshot;
        arena_allocate_filled(&payload->unk4C, 0x38, 0);
        child = payload->unk4C;
        child->unk34 = GUEST(unkC);
        child->unk8 = GUEST(arg1);
    } else {
        return 0;
    }

    return 1;
}

/* --- 0x8003C094: battle command 0x0E "FACECHANGE": start the battle_texture_animation_effect_task task --- */

/*
 * Departure from the decomp: the command's params are the resource entry's payload
 * (entry +0x0C), a guest address in the retail 0x10-byte entry (battle_resource.h).
 * The task's payload is object-shaped (decision 0010): the model record in its
 * first 0x4C bytes and the child record as the host pointer at +0x50, allocated at
 * sizeof(BattleObject) instead of 0x58. The child record keeps its retail layout
 * and size, so the context actor task it holds is a guest address and the params
 * copy stays at its retail offset.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When the params apply to the context actor (battle_command_params_apply_to_actor), loads the model record
 * for the params' id (+0x08, battle_model_reference_load_by_id) when it is nonzero, creates a battle_texture_animation_effect_task
 * task, counts it in the pending count at battle_state + 0x1C4, gives it a zeroed
 * payload holding that model record (if loaded) and a zeroed 0x124-byte child
 * record holding the actor and a copy of the params' first 0x11C bytes (at +0x08),
 * and returns 1; else 0. The null and alignment checks only report through the
 * empty debug_print_compiled_out.
 */

/*
 * Group-3 command 0x0E "FACECHANGE" (effect_commands_group3 +0x28 handler, dispatched by
 * battle_match_dispatch_group3_handler): when the params (entry +0xC) apply to the context actor,
 * starts a battle_texture_animation_effect_task task with a 0x58-byte payload and returns 1; else 0.
 */
int battle_command_facechange_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1) {
    BattleCommandFacechangeStartArg0_inner *unkC = (BattleCommandFacechangeStartArg0_inner *)HOST(arg0->unkC);
    void *unk4C = ((BattleCommandPutmodelMinusStartInner *)TASK_SLOT0(arg1))->unk4C;

    /* Target applicability of params vs actor (context +0x24 -> +0x4C). */
    if (battle_command_params_apply_to_actor(unkC, unk4C) != 0) {
        BattleCommandParticleSprStartSnapshot snapshot;
        BattleCommandFacechangeStartNode *node;
        BattleCommandFacechangeStartPayload *payload;
        BattleCommandFacechangeStartChild_payload *child;

        if (unkC->unk8 != 0) {
            /* 0x4C-byte record for the id at params +0x8. */
            battle_model_reference_load_by_id(unkC->unk8, &snapshot);
        }

        node = task_set_task(task_layer4, battle_texture_animation_effect_task);
        /* debug_print_compiled_out is an empty diagnostic stub: failures fall through. */
        if (node == 0) {
            debug_print_compiled_out(battle_task_null_message);
        }

        if (((u32)(__UINTPTR_TYPE__)node & 0x1F) != 0) {
            debug_print_compiled_out(battle_task_misaligned_message);
        }

        /* Live command-task count; task callbacks decrement it on exit. */
        battle_state.pending_command_tasks++;
        arena_allocate_filled(&node->unk24, sizeof(BattleObject), 0);
        payload = node->unk24;

        if (unkC->unk8 != 0) {
            payload->snapshot = snapshot;
        }

        arena_allocate_filled(&payload->unk4C, 0x124, 0);
        child = payload->unk4C;
        child->copy = *(BattleCommandFacechangeStartInner_copy *)unkC;
        child->unk4 = GUEST(arg1);
    } else {
        return 0;
    }

    return 1;
}

/* --- 0x8003C1F0: battle command 0x26 "CHARA BREAK": start the battle_command_chara_break_task task --- */

/*
 * Departure from the decomp: the command's params are the resource entry's payload
 * (entry +0x0C), a guest address in the retail 0x10-byte entry (battle_resource.h).
 * The task's payload is object-shaped (decision 0010): its child record is the host
 * pointer at +0x50, allocated at sizeof(BattleObject) instead of 0x58. The child
 * record keeps its retail layout and size, so the context actor task and the params
 * it holds are guest addresses.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When the params apply to the context actor (battle_command_params_apply_to_actor), creates a battle_command_chara_break_task
 * task, counts it in the pending count at battle_state + 0x1C4, gives it a zeroed
 * payload and a zeroed 0x18-byte child record holding the actor and the params, and
 * returns 1; else 0. The null and alignment checks only report through the empty
 * debug_print_compiled_out.
 */

/*
 * Group-3 command 0x26 "CHARA BREAK" (effect_commands_group3 +0x28 handler, dispatched by
 * battle_match_dispatch_group3_handler): when the params (entry +0xC) apply to the context actor,
 * starts a battle_command_chara_break_task task with a 0x58-byte payload and returns 1; else 0.
 */
int battle_command_chara_break_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1) {
    void *unkC = HOST(arg0->unkC);
    void *unk4C = ((BattleCommandPutmodelMinusStartInner *)TASK_SLOT0(arg1))->unk4C;

    /* Target applicability of params vs actor (context +0x24 -> +0x4C). */
    if (battle_command_params_apply_to_actor(unkC, unk4C) != 0) {
        BattleCommandCharaBreakStartNode *node = task_set_task(task_layer4, battle_command_chara_break_task);
        /* debug_print_compiled_out is an empty diagnostic stub: failures fall through. */
        if (node == 0) {
            debug_print_compiled_out(battle_task_null_message);
        }

        if (((u32)(__UINTPTR_TYPE__)node & 0x1F) != 0) {
            debug_print_compiled_out(battle_task_misaligned_message);
        }

        /* Live command-task count; task callbacks decrement it on exit. */
        battle_state.pending_command_tasks++;
        arena_allocate_filled(&node->unk24, sizeof(BattleObject), 0);
        {
            BattleCommandCharaBreakStartPayload *payload = node->unk24;
            arena_allocate_filled(&payload->unk4C, 0x18, 0);
            {
                BattleCommandTexscreenexStartInner_payload *child = payload->unk4C;
                child->unk14 = GUEST(unkC);
                child->unk4 = GUEST(arg1);
            }
        }
    } else {
        return 0;
    }

    return 1;
}

/* --- 0x8003C2D8: battle command 0x25 "DRAQMA HAND": start the battle_command_draqma_hand_task task --- */

/*
 * Departure from the decomp: the command's params are the resource entry's payload
 * (entry +0x0C), a guest address in the retail 0x10-byte entry (battle_resource.h).
 * The task's payload is object-shaped (decision 0010): the model record in its
 * first 0x4C bytes and the child record as the host pointer at +0x50, allocated at
 * sizeof(BattleObject) instead of 0x58. The child record keeps its retail layout
 * and size, so the context actor task and the params it holds are guest addresses.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When the params apply to the context actor (battle_command_params_apply_to_actor), takes the payload of
 * the actor's first child task (battle_character_attachment_object selector 1; left unset when there is
 * none), creates a battle_command_draqma_hand_task task, counts it in the pending count at battle_state
 * + 0x1C4, gives it a zeroed payload holding a copy of that payload's 0x4C-byte
 * model record and a zeroed 0x20-byte child record holding the actor and the
 * params, and returns 1; else 0. The null and alignment checks only report through
 * the empty debug_print_compiled_out.
 */

/*
 * Group-3 command 0x25 "DRAQMA HAND" (effect_commands_group3 +0x28 handler, dispatched by
 * battle_match_dispatch_group3_handler): when the params (entry +0xC) apply to the context actor,
 * starts a battle_command_draqma_hand_task task with a 0x58-byte payload and returns 1; else 0.
 */
int battle_command_draqma_hand_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1) {
    void *unkC = HOST(arg0->unkC);
    void *unk4C = ((BattleCommandPutmodelMinusStartInner *)TASK_SLOT0(arg1))->unk4C;

    /* Target applicability of params vs actor (context +0x24 -> +0x4C). */
    if (battle_command_params_apply_to_actor(unkC, unk4C) != 0) {
        BattleCommandParticleSprStartSnapshot *snapshot;
        BattleCommandDraqmaHandStartNode *node;
        BattleCommandDraqmaHandStartPayload *payload;
        BattleCommandDraqmaHandStartChild_payload *child;

        /* Selector 1 record pointer; left unset when the entry is absent. */
        battle_character_attachment_object(arg1, 1, &snapshot);
        node = task_set_task(task_layer4, battle_command_draqma_hand_task);
        /* debug_print_compiled_out is an empty diagnostic stub: failures fall through. */
        if (node == 0) {
            debug_print_compiled_out(battle_task_null_message);
        }

        if (((u32)(__UINTPTR_TYPE__)node & 0x1F) != 0) {
            debug_print_compiled_out(battle_task_misaligned_message);
        }

        /* Live command-task count; task callbacks decrement it on exit. */
        battle_state.pending_command_tasks++;
        arena_allocate_filled(&node->unk24, sizeof(BattleObject), 0);
        payload = node->unk24;
        payload->snapshot = *snapshot;
        arena_allocate_filled(&payload->unk4C, 0x20, 0);
        child = payload->unk4C;
        child->unk1C = GUEST(unkC);
        child->unk4 = GUEST(arg1);
    } else {
        return 0;
    }

    return 1;
}

/* --- 0x8003C400: battle command 0x0D "HIT WEAPON": start the battle_orbiting_effect_task task --- */

/*
 * Departure from the decomp: the command's params are the resource entry's payload
 * (entry +0x0C), a guest address in the retail 0x10-byte entry (battle_resource.h).
 * The task's payload is object-shaped (decision 0010): the model record in its
 * first 0x4C bytes and the child record as the host pointer at +0x50, allocated at
 * sizeof(BattleObject) instead of 0x58. The child record keeps its retail layout
 * and size, so the context actor task it holds is a guest address and the params
 * copy stays at its retail offset.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When the params apply to the context actor (battle_command_params_apply_to_actor), takes the payload of
 * the actor's first child task (battle_character_attachment_object selector 1; left unset when there is
 * none), creates a battle_orbiting_effect_task task, counts it in the pending count at battle_state
 * + 0x1C4, gives it a zeroed payload holding a copy of that payload's 0x4C-byte
 * model record and a zeroed 0x1A0-byte child record holding the actor and a copy of
 * the params' first 0x174 bytes (at +0x2C), and returns 1; else 0. The null and
 * alignment checks only report through the empty debug_print_compiled_out.
 */

/*
 * Script command "HIT WEAPON" (effect_commands_group3 entry 14, id 0x0D, +0x28 handler): when
 * battle_command_params_apply_to_actor accepts the command resource for the context, spawn a
 * battle_orbiting_effect_task task (attached effect) with a zeroed payload.
 * Returns 1 on spawn, 0 on rejection.
 */
int battle_command_hit_weapon_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1) {
    BattleCommandHitWeaponStartArg0_inner *unkC = (BattleCommandHitWeaponStartArg0_inner *)HOST(arg0->unkC);
    void *unk4C = ((BattleCommandPutmodelMinusStartInner *)TASK_SLOT0(arg1))->unk4C;

    /* Only spawn when the resource applies to the context state record. */
    if (battle_command_params_apply_to_actor(unkC, unk4C) != 0) {
        BattleCommandParticleSprStartSnapshot *snapshot;
        BattleCommandHitWeaponStartNode *node;
        BattleCommandHitWeaponStartPayload *payload;
        BattleCommandHitWeaponStartChild_payload *child;

        /* Return value ignored: snapshot stays uninitialised if entry 1 is missing. */
        battle_character_attachment_object(arg1, 1, &snapshot);
        node = task_set_task(task_layer4, battle_orbiting_effect_task);
        if (node == 0) {
            /* "Error: tasSetTask" -- logged only; execution continues. */
            debug_print_compiled_out(battle_task_null_message);
        }

        if (((u32)(__UINTPTR_TYPE__)node & 0x1F) != 0) {
            /* "Error: tasSetTask align" (task not 32-byte aligned). */
            debug_print_compiled_out(battle_task_misaligned_message);
        }

        /* Pending-task count; the task decrements it when it finishes. */
        battle_state.pending_command_tasks++;
        arena_allocate_filled(&node->unk24, sizeof(BattleObject), 0);
        payload = node->unk24;
        payload->snapshot = *snapshot;
        arena_allocate_filled(&payload->unk4C, 0x1A0, 0);
        child = payload->unk4C;
        /* First 0x174 bytes of the resource. */
        child->copy = unkC->copy;
        child->unk8 = GUEST(arg1);
    } else {
        return 0;
    }

    return 1;
}

/* --- 0x8003C550: battle command 0x0C "MOVE MODEL": start the battle_attached_effect_model_task task --- */

/*
 * Departure from the decomp: the command's params are the resource entry's payload
 * (entry +0x0C), a guest address in the retail 0x10-byte entry (battle_resource.h).
 * The task's payload is object-shaped (decision 0010): the model record in its
 * first 0x4C bytes and the child record as the host pointer at +0x50, allocated at
 * sizeof(BattleObject) instead of 0x58. The child record keeps its retail layout
 * and size, so the context actor task it holds is a guest address and the params
 * copy stays at its retail offset.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When the params apply to the context actor (battle_command_params_apply_to_actor), loads the model record
 * for the params' id (+0x08, battle_model_reference_load_by_id), creates a battle_attached_effect_model_task task, counts it in
 * the pending count at battle_state + 0x1C4, gives it a zeroed payload holding the
 * model record and a zeroed 0x1C0-byte child record holding the actor and a copy of
 * the params' first 0x1A0 bytes (at +0x1C), and returns 1; else 0. The null and
 * alignment checks only report through the empty debug_print_compiled_out.
 */

/*
 * Script command "MOVE MODEL" (effect_commands_group3 entry 13, id 0x0C, +0x28 handler): when
 * battle_command_params_apply_to_actor accepts the command resource for the context, spawn a
 * battle_attached_effect_model_task task (renderable effect) with a zeroed payload.
 * Returns 1 on spawn, 0 on rejection.
 */
int battle_command_move_model_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1) {
    BattleCommandMoveModelStartArg0_inner *unkC = (BattleCommandMoveModelStartArg0_inner *)HOST(arg0->unkC);
    void *unk4C = ((BattleCommandPutmodelMinusStartInner *)TASK_SLOT0(arg1))->unk4C;

    /* Only spawn when the resource applies to the context state record. */
    if (battle_command_params_apply_to_actor(unkC, unk4C) != 0) {
        BattleCommandParticleSprStartSnapshot snapshot;
        BattleCommandMoveModelStartNode *node;
        BattleCommandMoveModelStartPayload *payload;
        BattleCommandMoveModelStartChild_payload *child;

        /* Load the 0x4C-byte snapshot for the resource id at +0x08. */
        battle_model_reference_load_by_id(unkC->unk8, &snapshot);
        node = task_set_task(task_layer4, battle_attached_effect_model_task);
        if (node == 0) {
            /* "Error: tasSetTask" -- logged only; execution continues. */
            debug_print_compiled_out(battle_task_null_message);
        }

        if (((u32)(__UINTPTR_TYPE__)node & 0x1F) != 0) {
            /* "Error: tasSetTask align" (task not 32-byte aligned). */
            debug_print_compiled_out(battle_task_misaligned_message);
        }

        /* Pending-task count; the task decrements it when it finishes. */
        battle_state.pending_command_tasks++;
        arena_allocate_filled(&node->unk24, sizeof(BattleObject), 0);
        payload = node->unk24;
        payload->snapshot = snapshot;
        arena_allocate_filled(&payload->unk4C, 0x1C0, 0);
        child = payload->unk4C;
        child->copy = *(BattleCommandMoveModelStartInner_copy *)unkC;
        child->unk4 = GUEST(arg1);
    } else {
        return 0;
    }

    return 1;
}

/* --- 0x8003C690: battle command 0x2A "SYSTEM CAMERA": start the battle_command_system_camera_task task --- */

/*
 * Departure from the decomp: the command's params are the resource entry's
 * payload (entry +0x0C), a guest address in the retail 0x10-byte entry
 * (battle_resource.h). The task's 0x17C-byte payload keeps its retail layout and
 * size, as its callback battle_command_system_camera_task reads it, so the pointers it holds are guest
 * addresses.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When the params apply to the context actor (battle_command_params_apply_to_actor), creates a battle_command_system_camera_task
 * task, counts it in the pending count at battle_state + 0x1C4, and gives it a
 * zeroed 0x17C-byte payload holding the actor and the params. Returns 1, else 0.
 * The null and alignment checks only report through the empty debug_print_compiled_out.
 */

/*
 * Script command "SYSTEM CAMERA" (effect_commands_group3 entry 42, id 0x2A, +0x28 handler): when
 * battle_command_params_apply_to_actor accepts the command resource for the context, spawn a
 * battle_command_system_camera_task task (camera/actor action) with a zeroed payload.
 * Returns 1 on spawn, 0 on rejection.
 */
int battle_command_system_camera_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1) {
    void *unk4C = ((BattleCommandPutmodelMinusStartInner *)TASK_SLOT0(arg1))->unk4C;
    void *unkC = HOST(arg0->unkC);

    /* Only spawn when the resource applies to the context state record. */
    if (battle_command_params_apply_to_actor(unkC, unk4C) != 0) {
        BattleCommandSystemCameraStartNode *node = task_set_task(task_layer4, battle_command_system_camera_task);
        if (node == 0) {
            /* "Error: tasSetTask" -- logged only; execution continues. */
            debug_print_compiled_out(battle_task_null_message);
        }

        if (((u32)(__UINTPTR_TYPE__)node & 0x1F) != 0) {
            /* "Error: tasSetTask align" (task not 32-byte aligned). */
            debug_print_compiled_out(battle_task_misaligned_message);
        }

        /* Pending-task count; the task decrements it when it finishes. */
        battle_state.pending_command_tasks++;
        arena_allocate_filled(&node->unk24, 0x17C, 0);
        {
            BattleCameraBody *payload = node->unk24;
            /* The task's command record ("action") and owner object. */
            payload->action = GUEST(unkC);
            payload->owner = GUEST(arg1);
        }
    } else {
        return 0;
    }

    return 1;
}

/* --- 0x8003C764: battle command "RANGEHIT": start the battle_command_area_effect_task task --- */

/*
 * Departure from the decomp: the 0x24-byte payload is private to this unit and its callback battle_command_area_effect_task; its
 * pointers make the host view 0x30 bytes (actor +0x18, params +0x28), where the decomp allocates
 * 0x24. It is allocated at its host size; the actor and the params land at host
 * +0x18 and +0x28, where the callback's view reads them. The task's and the
 * context actor's slot 0 and the battle state at host +0x50 (decision 0010) are where
 * the decomp's views put them (task.h).
 * The match entry is a retail 0x10-byte resource entry (battle_resource.h), so its
 * params word (+0x0C) is a guest address, read with HOST() (a pointer would read host
 * +0x10, in the next entry); the params' +0x08 word is a model id.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0009; Decision 0010.
 *
 * When the command's params (entry +0x0C) apply to the context actor (battle_command_params_apply_to_actor),
 * creates a battle_command_area_effect_task task, counts it in the pending count at battle_state + 0x1C4,
 * gives it a zeroed payload holding the params and the actor, and returns 1; else 0.
 * The null and alignment checks only report through the empty debug_print_compiled_out.
 */

/*
 * Script command "RANGEHIT" (effect_commands_group3 entry 41, id 0x29, +0x28 handler): when
 * battle_command_params_apply_to_actor accepts the command resource for the context, spawn a
 * battle_command_area_effect_task task (registry gather) with a zeroed payload.
 * Returns 1 on spawn, 0 on rejection.
 */
int battle_command_rangehit_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1) {
    void *unk4C = ((BattleCommandPutmodelMinusStartInner *)TASK_SLOT0(arg1))->unk4C;
    void *unkC = HOST(arg0->unkC);

    /* Only spawn when the resource applies to the context state record. */
    if (battle_command_params_apply_to_actor(unkC, unk4C) != 0) {
        BattleCommandRangehitStartNode *node = task_set_task(task_layer4, battle_command_area_effect_task);
        if (node == 0) {
            /* "Error: tasSetTask" -- logged only; execution continues. */
            debug_print_compiled_out(battle_task_null_message);
        }

        if (((u32)(__UINTPTR_TYPE__)node & 0x1F) != 0) {
            /* "Error: tasSetTask align" (task not 32-byte aligned). */
            debug_print_compiled_out(battle_task_misaligned_message);
        }

        /* Pending-task count; the task decrements it when it finishes. */
        battle_state.pending_command_tasks++;
        arena_allocate_filled(&node->unk24, sizeof(BattleCommandRangehitStartPayload), 0);
        {
            BattleCommandRangehitStartPayload *payload = node->unk24;
            payload->unk20 = unkC;
            payload->unk18 = arg1;
        }
    } else {
        return 0;
    }

    return 1;
}

/* --- 0x8003C838: battle command "CALL EFFECT": start the battle_command_timed_actor_selection_task task --- */

/*
 * Departure from the decomp: the 0xC-byte payload is private to this unit and its callback battle_command_timed_actor_selection_task; its
 * pointers make the host view 0x18 bytes (timer +0x00, actor +0x08, params +0x10), where the decomp allocates
 * 0xC. It is allocated at its host size; the actor and the params land at host
 * +0x08 and +0x10, where the callback's view reads them. The task's and the
 * context actor's slot 0 and the battle state at host +0x50 (decision 0010) are where
 * the decomp's views put them (task.h).
 * The match entry is a retail 0x10-byte resource entry (battle_resource.h), so its
 * params word (+0x0C) is a guest address, read with HOST() (a pointer would read host
 * +0x10, in the next entry); the params' +0x08 word is a model id.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0009; Decision 0010.
 *
 * When the command's params (entry +0x0C) apply to the context actor (battle_command_params_apply_to_actor),
 * creates a battle_command_timed_actor_selection_task task, counts it in the pending count at battle_state + 0x1C4,
 * gives it a zeroed payload holding the params and the actor, and returns 1; else 0.
 * The null and alignment checks only report through the empty debug_print_compiled_out.
 */

/*
 * Script command "CALL EFFECT" (effect_commands_group3 entry 36, id 0x24, +0x28 handler): when
 * battle_command_params_apply_to_actor accepts the command resource for the context, spawn a
 * battle_command_timed_actor_selection_task task (actor selection) with a zeroed payload.
 * Returns 1 on spawn, 0 on rejection.
 */
int battle_command_call_effect_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1) {
    void *unk4C = ((BattleCommandPutmodelMinusStartInner *)TASK_SLOT0(arg1))->unk4C;
    void *unkC = HOST(arg0->unkC);

    /* Only spawn when the resource applies to the context state record. */
    if (battle_command_params_apply_to_actor(unkC, unk4C) != 0) {
        BattleCommandCallEffectStartNode *node = task_set_task(task_layer4, battle_command_timed_actor_selection_task);
        if (node == 0) {
            /* "Error: tasSetTask" -- logged only; execution continues. */
            debug_print_compiled_out(battle_task_null_message);
        }

        if (((u32)(__UINTPTR_TYPE__)node & 0x1F) != 0) {
            /* "Error: tasSetTask align" (task not 32-byte aligned). */
            debug_print_compiled_out(battle_task_misaligned_message);
        }

        /* Pending-task count; the task decrements it when it finishes. */
        battle_state.pending_command_tasks++;
        arena_allocate_filled(&node->unk24, sizeof(BattleCommandCallEffectStartPayload), 0);
        {
            BattleCommandCallEffectStartPayload *payload = node->unk24;
            payload->unk8 = unkC;
            payload->unk4 = arg1;
        }
    } else {
        return 0;
    }

    return 1;
}

/* --- 0x8003C90C: battle command 0x23 "ALLHIT": start the battle_expanding_ring_task task --- */

/*
 * Departure from the decomp: the command's params are the resource entry's payload (entry
 * +0x0C), a guest address in the retail 0x10-byte entry (battle_resource.h). The
 * task's 0x30-byte payload keeps its retail layout and size, as its callback
 * battle_expanding_ring_task reads it, so the pointers it holds are guest addresses.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When the params apply to the context actor (battle_command_params_apply_to_actor), creates a battle_expanding_ring_task
 * task, counts it in the pending count at battle_state + 0x1C4, and gives it a
 * zeroed 0x30-byte payload holding the actor and the params. Returns 1, else 0. The
 * null and alignment checks only report through the empty debug_print_compiled_out.
 */

/*
 * Script command "ALLHIT" (effect_commands_group3 entry 35, id 0x23, +0x28 handler): when
 * battle_command_params_apply_to_actor accepts the command resource for the context, spawn a
 * battle_expanding_ring_task task (expanding-ring contact) with a zeroed payload.
 * Returns 1 on spawn, 0 on rejection.
 */
int battle_command_allhit_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1) {
    void *unk4C = ((BattleCommandPutmodelMinusStartInner *)TASK_SLOT0(arg1))->unk4C;
    void *unkC = HOST(arg0->unkC);

    /* Only spawn when the resource applies to the context state record. */
    if (battle_command_params_apply_to_actor(unkC, unk4C) != 0) {
        BattleCommandAllhitStartNode *node = task_set_task(task_layer4, battle_expanding_ring_task);
        if (node == 0) {
            /* "Error: tasSetTask" -- logged only; execution continues. */
            debug_print_compiled_out(battle_task_null_message);
        }

        if (((u32)(__UINTPTR_TYPE__)node & 0x1F) != 0) {
            /* "Error: tasSetTask align" (task not 32-byte aligned). */
            debug_print_compiled_out(battle_task_misaligned_message);
        }

        /* Pending-task count; the task decrements it when it finishes. */
        battle_state.pending_command_tasks++;
        arena_allocate_filled(&node->unk24, 0x30, 0);
        {
            BattleCommandParticleSprStartChild_payload *payload = node->unk24;
            payload->unk2C = GUEST(unkC);
            payload->unk4 = GUEST(arg1);
        }
    } else {
        return 0;
    }

    return 1;
}

/* --- 0x8003C9E0: battle command 0x0B "COLISION BOX": start the battle_target_sweep_task task --- */

/*
 * Departure from the decomp: the command's params are the resource entry's
 * payload (entry +0x0C), a guest address in the retail 0x10-byte entry
 * (battle_resource.h). The task's 0x5C-byte payload keeps its retail layout and
 * size, as its callback battle_target_sweep_task reads it, so the pointers it holds are guest
 * addresses.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When the params apply to the context actor (battle_command_params_apply_to_actor), creates a battle_target_sweep_task
 * task, counts it in the pending count at battle_state + 0x1C4, and gives it a
 * zeroed 0x5C-byte payload holding the actor and values copied from the params.
 * Returns 1, else 0. The null and alignment checks only report through the empty
 * debug_print_compiled_out.
 */

int battle_command_colision_box_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1) {
    void *unk4C = ((BattleCommandPutmodelMinusStartInner *)TASK_SLOT0(arg1))->unk4C;
    BattleCommandColisionBoxStartCopy *unkC = (BattleCommandColisionBoxStartCopy *)HOST(arg0->unkC);

    if (battle_command_params_apply_to_actor(unkC, unk4C) != 0) {
        BattleCommandColisionBoxStartNode *node = task_set_task(task_layer4, battle_target_sweep_task);
        if (node == 0) {
            debug_print_compiled_out(battle_task_null_message);
        }

        if (((u32)(__UINTPTR_TYPE__)node & 0x1F) != 0) {
            debug_print_compiled_out(battle_task_misaligned_message);
        }

        battle_state.pending_command_tasks++;
        arena_allocate_filled(&node->unk24, 0x5C, 0);
        {
            BattleCommandColisionBoxStartPayload *payload = node->unk24;
            payload->copy = *unkC;
            payload->unk4 = GUEST(arg1);
        }
    } else {
        return 0;
    }

    return 1;
}

/* --- 0x8003CB20: battle command 0x0F "STAGE FADE": start the battle_command_task_four_timed_actions task --- */

/*
 * Departure from the decomp: the command's params are the resource entry's payload
 * (entry +0x0C), a guest address in the retail 0x10-byte entry (battle_resource.h).
 * The task's 0x2C-byte payload keeps its retail layout and size, as its callback
 * battle_command_task_four_timed_actions reads it, so the pointers it holds are guest addresses.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When the params apply to the context actor (battle_command_params_apply_to_actor), creates a battle_command_task_four_timed_actions
 * task, counts it in the pending count at battle_state + 0x1C4, and gives it a
 * zeroed 0x2C-byte payload holding values copied from the params. Returns 1, else
 * 0. The null and alignment checks only report through the empty debug_print_compiled_out.
 */

int battle_command_stage_fade_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1) {
    void *unk4C = ((BattleCommandPutmodelMinusStartInner *)TASK_SLOT0(arg1))->unk4C;
    BattleCommandStageFadeStartCopy *unkC = (BattleCommandStageFadeStartCopy *)HOST(arg0->unkC);

    if (battle_command_params_apply_to_actor(unkC, unk4C) != 0) {
        BattleCommandStageFadeStartNode *node = task_set_task(task_layer4, battle_command_task_four_timed_actions);
        if (node == 0) {
            debug_print_compiled_out(battle_task_null_message);
        }

        if (((u32)(__UINTPTR_TYPE__)node & 0x1F) != 0) {
            debug_print_compiled_out(battle_task_misaligned_message);
        }

        battle_state.pending_command_tasks++;
        arena_allocate_filled(&node->unk24, 0x2C, 0);
        {
            BattleCommandStageFadeStartPayload *payload = node->unk24;
            payload->copy = *unkC;
        }
    } else {
        return 0;
    }

    return 1;
}

/* --- 0x8003CC30: battle command 0x21 "RANBU HAICHI": start the battle_command_ranbu_haichi_task task --- */

/*
 * Departure from the decomp: the command's params are the resource entry's
 * payload (entry +0x0C), a guest address in the retail 0x10-byte entry
 * (battle_resource.h). The task's 0x34-byte payload keeps its retail layout and
 * size, as its callback battle_command_ranbu_haichi_task reads it, so the pointers it holds are guest
 * addresses.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When the params apply to the context actor (battle_command_params_apply_to_actor), creates a battle_command_ranbu_haichi_task
 * task, counts it in the pending count at battle_state + 0x1C4, and gives it a
 * zeroed 0x34-byte payload holding the actor and the params. Returns 1, else 0. The
 * null and alignment checks only report through the empty debug_print_compiled_out.
 */

int battle_command_ranbu_haichi_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1) {
    void *unk4C = ((BattleCommandPutmodelMinusStartInner *)TASK_SLOT0(arg1))->unk4C;
    void *unkC = HOST(arg0->unkC);

    if (battle_command_params_apply_to_actor(unkC, unk4C) != 0) {
        BattleCommandAllhitStartNode *node = task_set_task(task_layer4, battle_command_ranbu_haichi_task);
        if (node == 0) {
            debug_print_compiled_out(battle_task_null_message);
        }

        if (((u32)(__UINTPTR_TYPE__)node & 0x1F) != 0) {
            debug_print_compiled_out(battle_task_misaligned_message);
        }

        battle_state.pending_command_tasks++;
        arena_allocate_filled(&node->unk24, 0x34, 0);
        {
            BattleCommandParticleSprStartChild_payload *payload = node->unk24;
            payload->unk2C = GUEST(unkC);
            payload->unk4 = GUEST(arg1);
        }
    } else {
        return 0;
    }

    return 1;
}

/* --- 0x8003CD04: battle command 0x20 "CHARA FADE": start the battle_command_chara_fade_task task --- */

/*
 * Departure from the decomp: the command's params are the resource entry's payload
 * (entry +0x0C), a guest address in the retail 0x10-byte entry (battle_resource.h).
 * The task's 0x24-byte payload keeps its retail layout and size, as its callback
 * battle_command_chara_fade_task reads it, so the pointers it holds are guest addresses.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When the params apply to the context actor (battle_command_params_apply_to_actor), creates a battle_command_chara_fade_task
 * task, counts it in the pending count at battle_state + 0x1C4, and gives it a
 * zeroed 0x24-byte payload holding the actor and the params. Returns 1, else 0. The
 * null and alignment checks only report through the empty debug_print_compiled_out.
 */

int battle_command_chara_fade_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1) {
    void *unk4C = ((BattleCommandPutmodelMinusStartInner *)TASK_SLOT0(arg1))->unk4C;
    void *unkC = HOST(arg0->unkC);

    if (battle_command_params_apply_to_actor(unkC, unk4C) != 0) {
        BattleCommandRangeFadeStartNode *node = task_set_task(task_layer4, battle_command_chara_fade_task);
        if (node == 0) {
            debug_print_compiled_out(battle_task_null_message);
        }

        if (((u32)(__UINTPTR_TYPE__)node & 0x1F) != 0) {
            debug_print_compiled_out(battle_task_misaligned_message);
        }

        battle_state.pending_command_tasks++;
        arena_allocate_filled(&node->unk24, 0x24, 0);
        {
            BattleCommandRangeFadeStartPayload *payload = node->unk24;
            payload->unk20 = GUEST(unkC);
            payload->unk4 = GUEST(arg1);
        }
    } else {
        return 0;
    }

    return 1;
}

/* --- 0x8003CDD8: battle command 0x22 "STAGE COLOR": start the battle_command_stage_color_task task --- */

/*
 * Departure from the decomp: the command's params are the resource entry's payload
 * (entry +0x0C), a guest address in the retail 0x10-byte entry (battle_resource.h).
 * The task's 0x10-byte payload keeps its retail layout and size, as its callback
 * battle_command_stage_color_task reads it, so the pointers it holds are guest addresses.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When the params apply to the context actor (battle_command_params_apply_to_actor), creates a battle_command_stage_color_task
 * task, counts it in the pending count at battle_state + 0x1C4, and gives it a
 * zeroed 0x10-byte payload holding the actor and the params. Returns 1, else 0. The
 * null and alignment checks only report through the empty debug_print_compiled_out.
 */

int battle_command_stage_color_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1) {
    void *unk4C = ((BattleCommandPutmodelMinusStartInner *)TASK_SLOT0(arg1))->unk4C;
    void *unkC = HOST(arg0->unkC);

    if (battle_command_params_apply_to_actor(unkC, unk4C) != 0) {
        BattleCommandCharaUvStartNode *node = task_set_task(task_layer4, battle_command_stage_color_task);
        if (node == 0) {
            debug_print_compiled_out(battle_task_null_message);
        }

        if (((u32)(__UINTPTR_TYPE__)node & 0x1F) != 0) {
            debug_print_compiled_out(battle_task_misaligned_message);
        }

        battle_state.pending_command_tasks++;
        arena_allocate_filled(&node->unk24, 0x10, 0);
        {
            BattleCommandCharaUvStartPayload *payload = node->unk24;
            payload->unkC = GUEST(unkC);
            payload->unk4 = GUEST(arg1);
        }
    } else {
        return 0;
    }

    return 1;
}

/* --- 0x8003CEAC: battle command 0x10 "WEAPON CONT": start the weapon effect task --- */

/*
 * Departure from the decomp: the command's params are the resource entry's payload
 * (entry +0x0C), a guest address in the retail 0x10-byte entry (battle_resource.h).
 * The context actor's battle object keeps its model reference in retail layout
 * (battle_object.h), so its handle (+0x10) is a guest address naming a host
 * registry node, whose name (retail +0x0C) is at host +0x10 (battle_resource.h).
 * The 0x3C-byte task payload keeps its retail layout and size, as battle_command_weapon_cont_task and
 * battle_weapon_effect_controller_task read it: the context actor task at +0x04 is a guest address and the
 * params copy stays at +0x14.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When the params apply to the context actor (battle_command_params_apply_to_actor), creates a battle_command_weapon_cont_task
 * task when battle_name_classify_six_pairs classifies the name of the actor's registry node as kind 2,
 * else a battle_weapon_effect_controller_task task, counts it in the pending count at battle_state + 0x1C4,
 * gives it a zeroed 0x3C-byte payload holding the actor and a copy of the params'
 * first 0x28 bytes (at +0x14), and returns 1; else 0. The null and alignment checks
 * only report through the empty debug_print_compiled_out.
 */

int battle_command_weapon_cont_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandWeaponContStartArg1 *arg1) {
    void *unk4C = arg1->unk24->unk4C;
    BattleCommandStageFadeStartCopy *unkC = (BattleCommandStageFadeStartCopy *)HOST(arg0->unkC);
    BattleCommandWeaponContStartNode *payload_node;

    if (battle_command_params_apply_to_actor(unkC, unk4C) != 0) {
        if ((signed char)battle_name_classify_six_pairs(((BattleResourceNode *)HOST(arg1->unk24->unk10))->name_10) == 2) {
            BattleCommandWeaponContStartNode *node = task_set_task(task_layer4, battle_command_weapon_cont_task);
            if (node == 0) {
                debug_print_compiled_out(battle_task_null_message);
            }

            if (((u32)(__UINTPTR_TYPE__)node & 0x1F) != 0) {
                debug_print_compiled_out(battle_task_misaligned_message);
            }

            battle_state.pending_command_tasks++;
            payload_node = node;
        } else {
            BattleCommandWeaponContStartNode *node = task_set_task(task_layer4, battle_weapon_effect_controller_task);
            if (node == 0) {
                debug_print_compiled_out(battle_task_null_message);
            }

            if (((u32)(__UINTPTR_TYPE__)node & 0x1F) != 0) {
                debug_print_compiled_out(battle_task_misaligned_message);
            }

            battle_state.pending_command_tasks++;
            payload_node = node;
        }

        arena_allocate_filled(&payload_node->unk24, 0x3C, 0);
        {
            BattleCommandWeaponContStartPayload *payload = payload_node->unk24;
            payload->copy = *unkC;
            payload->unk4 = GUEST(arg1);
        }
    } else {
        return 0;
    }

    return 1;
}

/* --- 0x8003D040: battle command 0x0A "MOTION PAUSE": start the battle_command_motion_pause_task task --- */

/*
 * Departure from the decomp: the command's params are the resource entry's
 * payload (entry +0x0C), a guest address in the retail 0x10-byte entry
 * (battle_resource.h). The task's 0x6C-byte payload keeps its retail layout and
 * size, as its callback battle_command_motion_pause_task reads it, so the pointers it holds are guest
 * addresses.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When the params apply to the context actor (battle_command_params_apply_to_actor), creates a battle_command_motion_pause_task
 * task, counts it in the pending count at battle_state + 0x1C4, and gives it a
 * zeroed 0x6C-byte payload holding the actor and a copy of the params' first 0x18
 * bytes (at +0x54), with bit 0x2000 set in the copy's +0x06 halfword. Returns 1,
 * else 0. The null and alignment checks only report through the empty debug_print_compiled_out.
 */

int battle_command_motion_pause_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1) {
    BattleCommandMotionPauseStartCopy *unkC = (BattleCommandMotionPauseStartCopy *)HOST(arg0->unkC);
    void *unk4C = ((BattleCommandPutmodelMinusStartInner *)TASK_SLOT0(arg1))->unk4C;

    if (battle_command_params_apply_to_actor(unkC, unk4C) != 0) {
        BattleCommandMotionPauseStartNode *node = task_set_task(task_layer4, battle_command_motion_pause_task);
        if (node == 0) {
            debug_print_compiled_out(battle_task_null_message);
        }

        if (((u32)(__UINTPTR_TYPE__)node & 0x1F) != 0) {
            debug_print_compiled_out(battle_task_misaligned_message);
        }

        battle_state.pending_command_tasks++;
        arena_allocate_filled(&node->unk24, 0x6C, 0);
        {
            BattleCommandMotionPauseStartPayload *payload = node->unk24;
            payload->copy = *unkC;
            payload->unk4 = GUEST(arg1);
            ((s16 *)&payload->copy)[3] |= 0x2000;
        }
    } else {
        return 0;
    }

    return 1;
}

/* --- 0x8003D14C: battle command handler: start a trail effect task (battle_trail_ribbon_task --- */

/*
 * Departure from the decomp: the command's match entry is a retail resource entry
 * (battle_resource.h), so its params (+0x0C) are a guest address. The payload is a
 * host battle object (battle_object.h): the 0x4C-byte model snapshot, the child
 * record as the host pointer at +0x50, allocated at sizeof(BattleObject) instead of
 * retail 0x58. The 0x70-byte child record keeps retail layout, so its actor task
 * word (+0x04) is a guest address, as battle_trail_ribbon_task reads it.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When the command's params (entry +0x0C) apply to the context actor (battle_command_params_apply_to_actor)
 * and, with params flag 0x8000, the params' kind byte (+0x45) is 0xFF or the
 * actor's kind (battle_active_byte_value_normalised), loads the params' model (+0x08, battle_model_reference_load_by_id) or a
 * zeroed snapshot, creates a battle_trail_ribbon_task task, counts it in the pending count at
 * battle_state + 0x1C4, and gives it the snapshot and a 0x70-byte child holding a
 * copy of the params and the actor; returns 1, else 0. The null and alignment
 * checks only report through debug_print_compiled_out.
 */

int battle_command_start_trail_effect(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandStartTrailEffectArg1 *arg1) {
    BattleCommandStartTrailEffectOwner *owner = (BattleCommandStartTrailEffectOwner *)HOST(arg0->unkC);
    u8 *resource = ((BattleCommandStartTrailEffectInner *)TASK_SLOT0(arg1))->unk4C;

    if (battle_command_params_apply_to_actor(owner, resource) != 0) {
        BattleCommandParticleSprStartSnapshot snapshot;
        BattleCommandStartTrailEffectNode *node;
        BattleCommandStartTrailEffectPayload *payload;
        BattleCommandStartTrailEffectChild *child;

        if ((owner->flags & 0x8000) != 0 && owner->unk45 != 0xFF &&
            owner->unk45 != (signed char)battle_active_byte_value_normalised(resource[0])) {
            return 0;
        }

        if (owner->unk8 != 0) {
            battle_model_reference_load_by_id(owner->unk8, &snapshot);
        } else {
            memset(&snapshot, 0, sizeof(snapshot));
        }

        node = task_set_task(task_layer4, battle_trail_ribbon_task);
        if (node == 0) {
            debug_print_compiled_out(battle_task_null_message);
        }

        if (((u32)(__UINTPTR_TYPE__)node & 0x1F) != 0) {
            debug_print_compiled_out(battle_task_misaligned_message);
        }

        battle_state.pending_command_tasks++;
        arena_allocate_filled(&node->unk24, sizeof(BattleObject), 0);
        payload = node->unk24;
        payload->snapshot = snapshot;
        arena_allocate_filled(&payload->unk4C, 0x70, 0);
        child = payload->unk4C;
        child->copy = *owner;
        child->unk4 = GUEST(arg1);
    } else {
        return 0;
    }

    return 1;
}

/* --- 0x8003D2E4: battle command handler: start a model task (battle_attachment_model_task --- */

/*
 * Departure from the decomp: the command's match entry is a retail resource
 * entry (battle_resource.h), so its params (+0x0C) are a guest address. The context
 * actor's battle object keeps its model reference in retail layout
 * (battle_object.h): its handle (+0x10, a host registry node whose name is at host
 * +0x10, battle_resource.h) is a guest address. The new payload is a host battle
 * object: the 0x4C-byte model copy and the child as the host pointer at +0x50,
 * allocated at sizeof(BattleObject) instead of retail 0x58. The 0x50-byte child
 * keeps retail layout, so its actor task word (+0x08) is a guest address.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When the command's params (entry +0x0C) apply to the context actor (battle_command_params_apply_to_actor),
 * loads a model into a copy: for an id that is a multiple of 10, or for actor kinds
 * 0x10 and 0x11, the effect model named from the actor's level (battle_name_classify_six_pairs on its
 * model name) and kind ("E99%02d%02d0" / "...1", parsed by battle_parse_save_command_name); otherwise
 * the id itself (battle_model_reference_load_by_id). Then creates a battle_attachment_model_task task (the pending count
 * at battle_state + 0x1C4 is raised and lowered again) whose payload holds the copy
 * and a 0x50-byte child with the params' first 0x30 bytes at +0x18 and the actor at
 * +0x08; returns 1, else 0.
 */

/* The translation unit's shared task registration check. It stays a plain
 * static function (inlined at its single call here) so that its two pooled
 * diagnostics precede this function's own format strings, as they do in the
 * retail string pool; the function selector retains only battle_command_start_model_task. */
static BattleCommandStartModelTaskNode *set_task(void *list, void (*handler)(void))
{
    BattleCommandStartModelTaskNode *node = task_set_task(list, handler);

    if (node == 0) {
        debug_print_compiled_out("Error: tasSetTask");
    }
    if (((u32)(__UINTPTR_TYPE__)node & 0x1F) != 0) {
        debug_print_compiled_out("Error: tasSetTask align");
    }
    return node;
}

static inline int fn_8003d2e4_body(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandStartModelTaskArg1 *arg1)
{
    BattleCommandStartModelTaskResource *resource;
    u8 *unk4C;

    resource = (BattleCommandStartModelTaskResource *)HOST(arg0->unkC);
    unk4C = arg1->unk24->unk4C;

    if (battle_command_params_apply_to_actor(resource, unk4C) != 0) {
        BattleCommandUpsmokeDxStartCopy copy;
        BattleCommandStartModelTaskNode *node;
        char name[0x20];
        u32 handle;
        s8 level;
        s8 kind;
        int id;

        level = ((s8 (*)(char *))battle_name_classify_six_pairs)(((BattleResourceNode *)HOST(arg1->unk24->name10))->name_10);
        kind = battle_active_byte_value_normalised(unk4C[0]);
        id = resource->block.words[2];
        if (id % 10 == 0) {
            fn_8025CB24(name, "E99%02d%02d0", level, kind);
            battle_parse_save_command_name(name, &handle);
            battle_model_reference_load_by_id(handle, &copy);
        } else if (kind == 0x10 || kind == 0x11) {
            fn_8025CB24(name, "E99%02d%02d1", level, kind);
            battle_parse_save_command_name(name, &handle);
            battle_model_reference_load_by_id(handle, &copy);
        } else {
            battle_model_reference_load_by_id(id, &copy);
        }
        node = set_task(task_layer4, battle_attachment_model_task);

        battle_state.pending_command_tasks++;
        battle_state.pending_command_tasks--;
        arena_allocate_filled(&node->unk24, sizeof(BattleObject), 0);
        {
            BattleCommandStartModelTaskPayload *payload = node->unk24;
            BattleCommandStartModelTaskChild *child;

            payload->copy = copy;
            arena_allocate_filled(&payload->unk4C, 0x50, 0);
            child = payload->unk4C;
            child->block18 = resource->block;
            child->unk8 = GUEST(arg1);
        }
    } else {
        return 0;
    }

    return 1;
}

int battle_command_start_model_task(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandStartModelTaskArg1 *arg1)
{
    return fn_8003d2e4_body(arg0, arg1);
}

/* --- 0x8003D520: battle command handler: start a camera path effect task (battle_camera_path_effect_task --- */

/*
 * Departure from the decomp: the command's match entry is a retail resource
 * entry (battle_resource.h), so its params (+0x0C) are a guest address. The payload
 * is a host battle object (battle_object.h): the 0x4C-byte model copy and the work
 * record as the host pointer at +0x50, allocated at sizeof(BattleObject) instead of
 * retail 0x58. The 0xC4-byte work record keeps retail layout, so its actor task
 * (+0x70) and params (+0xC0) words are guest addresses, as battle_camera_path_effect_task reads them.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When the command's params (entry +0x0C) apply to the context actor (battle_command_params_apply_to_actor),
 * loads the params' model (+0x08, battle_model_reference_load_by_id), creates a battle_camera_path_effect_task task, counts
 * it in the pending count at battle_state + 0x1C4, and gives it the model copy and
 * a 0xC4-byte work record holding the params (+0xC0) and the actor (+0x70); returns
 * 1, else 0. The null and alignment checks only report through debug_print_compiled_out.
 */

int battle_command_start_camera_path_effect(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1) {
    void *unk4C = ((BattleCommandPutmodelMinusStartInner *)TASK_SLOT0(arg1))->unk4C;
    BattleCommandPutmodelMinusStartOwner *unkC = (BattleCommandPutmodelMinusStartOwner *)HOST(arg0->unkC);

    if (battle_command_params_apply_to_actor(unkC, unk4C) != 0) {
        BattleCommandPutmodelMinusStartCopy copy;
        BattleCommandStartCameraPathEffectNode *node;

        battle_model_reference_load_by_id(unkC->unk8, &copy);
        node = task_set_task(task_layer4, battle_camera_path_effect_task);
        if (node == 0) {
            debug_print_compiled_out(battle_task_null_message);
        }

        if (((u32)(__UINTPTR_TYPE__)node & 0x1F) != 0) {
            debug_print_compiled_out(battle_task_misaligned_message);
        }

        battle_state.pending_command_tasks++;
        arena_allocate_filled(&node->unk24, sizeof(BattleObject), 0);
        {
            BattleCommandStartCameraPathEffectPayload *payload = node->unk24;
            payload->copy = copy;
            arena_allocate_filled(&payload->unk4C, 0xC4, 0);
            {
                BattleCommandStartCameraPathEffectInnerPayload *inner = payload->unk4C;
                inner->unkC0 = GUEST(unkC);
                inner->unk70 = GUEST(arg1);
            }
        }
    } else {
        return 0;
    }

    return 1;
}

/* --- 0x8003D640: battle command handler: start an effect task (battle_command_effect_model_task --- */

/*
 * Departure from the decomp: the command's match entry is a
 * retail resource entry (battle_resource.h), so its params (+0x0C) are a guest
 * address. The payload is a host battle object (battle_object.h): the 0x4C-byte
 * model snapshot and the child as the host pointer at +0x50, allocated at
 * sizeof(BattleObject) instead of retail 0x58. The 0x1C4-byte child keeps retail
 * layout, so its actor task word (+0x04) is a guest address, as battle_command_effect_model_task reads
 * it, and the params copy stays at +0x1C.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When the command's params (entry +0x0C) apply to the context actor (battle_command_params_apply_to_actor),
 * loads the params' model (+0x08, battle_model_reference_load_by_id), creates a battle_command_effect_model_task task, counts
 * it in the pending count at battle_state + 0x1C4, and gives it the snapshot and a
 * 0x1C4-byte child holding a copy of the 0x1A8-byte params at +0x1C and the actor
 * at +0x04; returns 1, else 0. The null and alignment checks only report through
 * debug_print_compiled_out.
 */

int battle_command_start_effect_task(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1) {
    BattleCommandStartEffectTaskArg0Inner *unkC = (BattleCommandStartEffectTaskArg0Inner *)HOST(arg0->unkC);
    void *unk4C = ((BattleCommandPutmodelMinusStartInner *)TASK_SLOT0(arg1))->unk4C;

    if (battle_command_params_apply_to_actor(unkC, unk4C) != 0) {
        BattleCommandParticleSprStartSnapshot snapshot;
        BattleCommandStartEffectTaskNode *node;
        BattleCommandStartEffectTaskPayload *payload;
        BattleCommandStartEffectTaskChildPayload *child;

        battle_model_reference_load_by_id(unkC->unk8, &snapshot);
        node = task_set_task(task_layer4, battle_command_effect_model_task);
        if (node == 0) {
            debug_print_compiled_out(battle_task_null_message);
        }

        if (((u32)(__UINTPTR_TYPE__)node & 0x1F) != 0) {
            debug_print_compiled_out(battle_task_misaligned_message);
        }

        battle_state.pending_command_tasks++;
        arena_allocate_filled(&node->unk24, sizeof(BattleObject), 0);
        payload = node->unk24;
        payload->snapshot = snapshot;
        arena_allocate_filled(&payload->unk4C, 0x1C4, 0);
        child = payload->unk4C;
        child->copy = *(BattleCommandStartEffectTaskInnerCopy *)unkC;
        child->unk4 = GUEST(arg1);
    } else {
        return 0;
    }

    return 1;
}

/* --- 0x8003D780: battle command 0x1E "STAGE LIGHT": start the battle_command_stage_light_task task --- */

/*
 * Departure from the decomp: the command's params are the resource entry's payload
 * (entry +0x0C), a guest address in the retail 0x10-byte entry (battle_resource.h).
 * The task's 0xF0-byte payload keeps its retail layout and size, as its callback
 * battle_command_stage_light_task reads it, so the pointers it holds are guest addresses.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When the params apply to the context actor (battle_command_params_apply_to_actor), creates a battle_command_stage_light_task
 * task, counts it in the pending count at battle_state + 0x1C4, and gives it a
 * zeroed 0xF0-byte payload holding the actor and the params. Returns 1, else 0. The
 * null and alignment checks only report through the empty debug_print_compiled_out.
 */

int battle_command_stage_light_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1) {
    void *unk4C = ((BattleCommandPutmodelMinusStartInner *)TASK_SLOT0(arg1))->unk4C;
    void *unkC = HOST(arg0->unkC);

    if (battle_command_params_apply_to_actor(unkC, unk4C) != 0) {
        BattleCommandStageLightStartNode *node = task_set_task(task_layer4, battle_command_stage_light_task);
        if (node == 0) {
            debug_print_compiled_out(battle_task_null_message);
        }
        if (((u32)(__UINTPTR_TYPE__)node & 0x1F) != 0) {
            debug_print_compiled_out(battle_task_misaligned_message);
        }
        battle_state.pending_command_tasks++;
        arena_allocate_filled(&node->unk24, 0xF0, 0);
        {
            BattleCommandStageLightStartPayload *payload = node->unk24;
            payload->unkEC = GUEST(unkC);
            payload->unk4 = GUEST(arg1);
        }
    } else {
        return 0;
    }
    return 1;
}

/* --- 0x8003D854: battle command 0x50 "SET PAUSE EX": start the battle_command_set_pause_ex_task task --- */

/*
 * Departure from the decomp: the command's params are the resource entry's
 * payload (entry +0x0C), a guest address in the retail 0x10-byte entry
 * (battle_resource.h). The task's 0x14-byte payload keeps its retail layout and
 * size, as its callback battle_command_set_pause_ex_task reads it, so the pointers it holds are guest
 * addresses.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When the params apply to the context actor (battle_command_params_apply_to_actor), creates a battle_command_set_pause_ex_task
 * task, counts it in the pending count at battle_state + 0x1C4, and gives it a
 * zeroed 0x14-byte payload holding the actor and the params. Returns 1, else 0. The
 * null and alignment checks only report through the empty debug_print_compiled_out.
 */

/*
 * Script command "SET PAUSE EX" (effect_commands_group3 entry 80, id 0x50, +0x28 handler): when
 * battle_command_params_apply_to_actor accepts the command resource for the context, spawn a
 * battle_command_set_pause_ex_task task (scheduled actions) with a zeroed payload.
 * Returns 1 on spawn, 0 on rejection.
 */
int battle_command_set_pause_ex_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1) {
    void *unk4C = ((BattleCommandPutmodelMinusStartInner *)TASK_SLOT0(arg1))->unk4C;
    void *unkC = HOST(arg0->unkC);

    /* Only spawn when the resource applies to the context state record. */
    if (battle_command_params_apply_to_actor(unkC, unk4C) != 0) {
        BattleCommandPartsSwitchStartNode *node = task_set_task(task_layer4, battle_command_set_pause_ex_task);
        if (node == 0) {
            /* "Error: tasSetTask" -- logged only; execution continues. */
            debug_print_compiled_out(battle_task_null_message);
        }
        if (((u32)(__UINTPTR_TYPE__)node & 0x1F) != 0) {
            /* "Error: tasSetTask align" (task not 32-byte aligned). */
            debug_print_compiled_out(battle_task_misaligned_message);
        }
        /* Pending-task count; the task decrements it when it finishes. */
        battle_state.pending_command_tasks++;
        arena_allocate_filled(&node->unk24, 0x14, 0);
        {
            BattleCommandPartsSwitchStartPayload *payload = node->unk24;
            payload->unk10 = GUEST(unkC);
            payload->unk4 = GUEST(arg1);
        }
    } else {
        return 0;
    }
    return 1;
}

/* --- 0x8003D928: battle command 0x27 "SET PAUSE": start the battle_command_set_pause_task task --- */

/*
 * Departure from the decomp: the command's params are the resource entry's payload
 * (entry +0x0C), a guest address in the retail 0x10-byte entry (battle_resource.h).
 * The task's 0x14-byte payload keeps its retail layout and size, as its callback
 * battle_command_set_pause_task reads it, so the pointers it holds are guest addresses.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When the params apply to the context actor (battle_command_params_apply_to_actor), creates a battle_command_set_pause_task
 * task, counts it in the pending count at battle_state + 0x1C4, and gives it a
 * zeroed 0x14-byte payload holding the actor and the params. Returns 1, else 0. The
 * null and alignment checks only report through the empty debug_print_compiled_out.
 */

/*
 * Script command "SET PAUSE" (effect_commands_group3 entry 39, id 0x27, +0x28 handler): when
 * battle_command_params_apply_to_actor accepts the command resource for the context, spawn a
 * battle_command_set_pause_task task (single-slot scheduled actions) with a zeroed payload.
 * Returns 1 on spawn, 0 on rejection.
 */
int battle_command_set_pause_start(BattleCommandPutmodelMinusStartArg0 *arg0, BattleCommandPutmodelMinusStartArg1 *arg1) {
    void *unk4C = ((BattleCommandPutmodelMinusStartInner *)TASK_SLOT0(arg1))->unk4C;
    void *unkC = HOST(arg0->unkC);

    /* Only spawn when the resource applies to the context state record. */
    if (battle_command_params_apply_to_actor(unkC, unk4C) != 0) {
        BattleCommandPartsSwitchStartNode *node = task_set_task(task_layer4, battle_command_set_pause_task);
        if (node == 0) {
            /* "Error: tasSetTask" -- logged only; execution continues. */
            debug_print_compiled_out(battle_task_null_message);
        }
        if (((u32)(__UINTPTR_TYPE__)node & 0x1F) != 0) {
            /* "Error: tasSetTask align" (task not 32-byte aligned). */
            debug_print_compiled_out(battle_task_misaligned_message);
        }
        /* Pending-task count; the task decrements it when it finishes. */
        battle_state.pending_command_tasks++;
        arena_allocate_filled(&node->unk24, 0x14, 0);
        {
            BattleCommandPartsSwitchStartPayload *payload = node->unk24;
            payload->unk10 = GUEST(unkC);
            payload->unk4 = GUEST(arg1);
        }
    } else {
        return 0;
    }
    return 1;
}

/* --- 0x8003D9FC: battle command 0x1D "POINT LIGHT": start the battle_command_point_light_task task --- */

/*
 * Departure from the decomp: the command's params are the resource entry's payload
 * (entry +0x0C), a guest address in the retail 0x10-byte entry (battle_resource.h).
 * The task's 0xAC-byte payload keeps its retail layout and size, as its callback
 * battle_command_point_light_task reads it, so the pointers it holds are guest addresses.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When the params apply to the context actor (battle_command_params_apply_to_actor), creates a battle_command_point_light_task
 * task, counts it in the pending count at battle_state + 0x1C4, and gives it a
 * zeroed 0xAC-byte payload holding the actor and the params. Returns 1, else 0. The
 * null and alignment checks only report through the empty debug_print_compiled_out.
 */

int battle_command_point_light_start(BattleCommandReviveStopStartSource *source, BattleCommandReviveStopStartTarget *target) {
    void *source_value = HOST(source->valueC);

    if (battle_command_params_apply_to_actor(source_value, ((BattleCommandReviveStopStartTargetInner *)TASK_SLOT0(target))->value4C) != 0) {
        BattleCommandPointLightStartNode *node = task_set_task(task_layer4, battle_command_point_light_task);
        if (node == 0) {
            debug_print_compiled_out(battle_task_null_message);
        }
        if (((u32)(__UINTPTR_TYPE__)node & 0x1F) != 0) {
            debug_print_compiled_out(battle_task_misaligned_message);
        }
        battle_state.pending_command_tasks++;
        arena_allocate_filled(&node->payload24, 0xAC, 0);
        {
            BattleCommandPointLightStartPayload *payload = node->payload24;
            payload->sourceA8 = GUEST(source_value);
            payload->target4 = GUEST(target);
        }
    } else {
        return 0;
    }
    return 1;
}

/* --- 0x8003DAD0: create a battle task node for a callback --- */

/*
 * battle_task_node_create: create a battle task node for a callback.
 *
 * Game: allocates from the pool task_layer4 and reports a null or invalid result.
 * In: the callback.
 * Out: the node.
 * Side effects: allocates.
 * Confirmed: read from the decompiled source; not traced in a run
 */
Fn8003DAD0Node *battle_task_node_create(void (*callback)(void)) {
    Fn8003DAD0Node *node = task_set_task(task_layer4, callback);
    if (node == 0) {
        debug_print_compiled_out(battle_task_null_message);
    }
    if (((u32)(__UINTPTR_TYPE__)node & 0x1F) != 0) {
        debug_print_compiled_out(battle_task_misaligned_message);
    }
    return node;
}

/* --- 0x8003DB34: create a battle task node and count it --- */

/*
 * battle_task_node_create_counted: create a battle task node and count it.
 *
 * Game: as battle_task_node_create, also raising the active allocation count.
 * In: the callback.
 * Out: the node.
 * Side effects: allocates; writes the counter.
 * Confirmed: read from the decompiled source; not traced in a run
 */
Fn8003DB34Node *battle_task_node_create_counted(void (*callback)(void)) {
    Fn8003DB34Node *node = task_set_task(task_layer4, callback);
    if (node == 0) {
        debug_print_compiled_out(battle_task_null_message);
    }
    if (((u32)(__UINTPTR_TYPE__)node & 0x1F) != 0) {
        debug_print_compiled_out(battle_task_misaligned_message);
    }
    battle_state.pending_command_tasks++;
    return node;
}

/* --- 0x8003DBAC: format a resource id as its seven-digit name --- */

/*
 * battle_resource_id_format_name: format a resource id as its seven-digit name.
 *
 * Game: uses the ordinary seven-digit layout, or the overflow layout past ten million.
 * In: the id, output.
 * Out: none.
 * Side effects: writes the output.
 * Confirmed: read from the decompiled source; not traced in a run
 */
s32 battle_resource_id_format_name(s32 value, char *destination) {
    BattleResourceIdFormatNameDigits table = lbl_803485D0;

    if (value == 9999999) {
        return 0;
    }
    if (value >= 10000000) {
        s16 index;

        value -= 10000000;
        index = value / 1000;
        value = (s16)(value % 1000);

        if (index >= 3) {
            index = 0;
        }
        fn_8025CB24(destination, battle_resource_name_format, table.digits[index], value);
    } else {
        s16 millions = value / 100000;
        s16 hundreds;
        s16 ones;

        value = (s16)(value % 100000);
        hundreds = value / 100;
        ones = value % 100;
        fn_8025CB24(destination, battle_resource_id_format, millions, hundreds, ones);
    }
    return 1;
}

/* --- 0x8003DCF4: test whether a command's kind and sub match the context actor --- */

/*
 * Item/actor kind match: same predicate as the standalone battle_kind_sub_match
 * (the next function in retail), auto-inlined at every call here.
 * Kinds 0x18, 0x1D and 0x1E additionally require equal sub values.
 */
static inline s32 fn_8003DCF4_matches(int item_kind_wide, int item_sub_wide, int kind_wide, int sub_wide)
{ s16 item_kind = (s16)item_kind_wide; s16 item_sub = (s16)item_sub_wide; s16 kind = (s16)kind_wide; s16 sub = (s16)sub_wide; /* skies: narrowed on entry, as on PowerPC */
    if (item_kind == kind) {
        switch (item_kind) {
        case 0x18:
        case 0x1D:
        case 0x1E:
            if (sub == item_sub) {
                return 1;
            }
            break;
        default:
            return 1;
        }
    }
    return 0;
}

/*
 * battle_command_params_apply_to_actor: test whether a command's kind and sub match the context actor.
 *
 * Game: for actor kinds 0x0B and 0x20 requires slot 2; otherwise matches the alternate kind and
 *   sub (kind 0x20 with flag 0x1000), with the flag 0x800 case of the decompiled source.
 * In: as the decompiled source.
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
s32 battle_command_params_apply_to_actor(BattleCommandParamsApplyToActorItem *item, BattleCommandParamsApplyToActorActor *actor)
{
    s32 result;

    result = 0;
    if (actor->kind_06 == 0x0B || actor->kind_06 == 0x20) {
        if (item->slot_02 != 2) {
            return 0;
        }
        result = fn_8003DCF4_matches(item->kind_00, item->sub_04, actor->alt_kind_4A, actor->alt_sub_4C);
        if (actor->flags_EC & 0x1000) {
            result = fn_8003DCF4_matches(item->kind_00, item->sub_04, 0x20, actor->alt_sub_4C);
        }
    }
    if (!(actor->flags_EC & 0x800)) {
        s16 sub = actor->sub_08;

        if (fn_8003DCF4_matches(item->kind_00, item->sub_04, actor->kind_06, sub)) {
            result = 1;
        }
    }
    if (actor->flags_EC & 0x4000) {
        result = fn_8003DCF4_matches(item->kind_00, item->sub_04, actor->extra_kind_56, actor->extra_sub_58);
    }
    return result;
}

/* --- 0x8003DE8C: test a kind and sub against another pair --- */

/*
 * Kind/sub match: kinds must be equal; kinds 0x18, 0x1D and 0x1E also
 * require equal subs. Returns 1 on a match, else 0 (the match(k, s)
 * test that battle_command_params_apply_to_actor inlines).
 */
/*
 * battle_kind_sub_match: test a kind and sub against another pair.
 *
 * Game: true when the kinds are equal and, for kinds 0x18, 0x1D and 0x1E, the subs too.
 * In: kind, sub, other kind, other sub (16-bit).
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
int battle_kind_sub_match(int a_wide, int b_wide, int c_wide, int d_wide) { s16 a = (s16)a_wide; s16 b = (s16)b_wide; s16 c = (s16)c_wide; s16 d = (s16)d_wide; /* skies: narrowed on entry, as on PowerPC */
    if (a != c) {
        goto fail;
    }

    if (a < 0x1D) {
        if (a == 0x18) {
            goto check_secondary;
        }
        goto pass;
    }

    if (a >= 0x1F) {
        goto pass;
    }

check_secondary:
    if (d != b) {
        goto fail;
    }

    return 1;

pass:
    return 1;

fail:
    return 0;
}

/* --- 0x8003DEE0: start the next STV sample-bank load task --- */

/*
 * Departure from the decomp: the battle globals battle_state keep their retail layout (src/game/include/battle_globals.h).
 * The word at +0x0C of each 0x10-byte slot from +0xC0 is the stream slots' handle at
 * +0xCC, a sound-manager stream handle (sound_request_stop_by_id takes a u32) that the decomp
 * declares `void *`, which on the host moved the second slot; it is a u32 here. The
 * 0xAC-byte payload keeps its retail layout (its callback battle_stv_load_task reads the name at
 * +0x6C), and the task's slot 0 is where the decomp's view puts it (task.h).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0010.
 *
 * Takes the bank index from battle_music_pick_category; flag 0x1000 alternates between two banks
 * (clear it and use the next index, or set it). Stops both slots' streams, creates a
 * battle_stv_load_task task with a zeroed 0xAC payload, formats "STV%02d.SAMP" into its name and
 * sets bit 31 of the battle flags and of the payload's first word.
 */

void battle_stv_start_next_load(void)
{
    s16 index;
    BattleGlobals *globals;
    s8 i;
    BattleStvStartNextLoadTask *task;

    index = battle_music_pick_category();
    globals = &battle_state;
    if ((globals->flags & 0x1000) != 0) {
        globals->flags &= ~0x1000;
        index++;
    } else {
        globals->flags |= 0x1000;
    }

    for (i = 0; i < 2; i++) {
        if (battle_state.streams[i].handle_00 != 0) {
            sound_request_stop_by_id(battle_state.streams[i].handle_00);
        }
    }

    task = task_set_task(task_layer4, battle_stv_load_task);
    arena_allocate_filled(&task->payload_24, 0xAC, 0);
    fn_8025CB24(task->payload_24->name_6C, battle_stv_bank_format, index);
    globals->flags |= 0x80000000;
    task->payload_24->flags_00 |= 0x80000000;
}

/* --- 0x8003DFE0: release the cached stream sample bank --- */

/*
 * Departure from the decomp: the
 * battle globals battle_state keep their retail layout (src/game/include/battle_globals.h), so
 * the two sample-bank buffers at +0x7C hold guest addresses (guest.h); declared as
 * pointers they would move the names at +0x84. The buffer goes back to the sound
 * manager as a host pointer.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0010.
 *
 * For slot 0 only, when its buffer is set, reloads the named bank through sound_track_load_and_wait
 * with the size rounded up to 32, clears the buffer and size, then sets the marker byte
 * +0x72 to -1.
 */

/*
 * Release the cached STV sample bank in slot 0 of battle_state
 * (sound_track_load_and_wait with the 32-byte-rounded size), clear its handle and
 * size, and reset the marker byte +0x72 to -1.
 */
void battle_stv_release_cached_bank(void)
{
    s8 index;

    /* Only slot 0 of the two slots is processed. */
    for (index = 0; index < 1; index++) {
        if (battle_state.sample_banks[index] != 0) {
            sound_track_load_and_wait(battle_state.sample_bank_names[index], HOST(battle_state.sample_banks[index]),
                        (battle_state.sample_bank_sizes[index] + 0x1F) & ~0x1F);
            battle_state.sample_banks[index] = 0;
            battle_state.sample_bank_sizes[index] = 0;
        }
    }
    battle_state.slot_72 = -1;
}

/* --- 0x8003E084: create the STV sample-bank load task with the default name --- */

/*
 * battle_stv_load_task_create_default: create the STV sample-bank load task with the default name.
 *
 * Game: allocates the task (battle_stv_load_task) and its 0xAC-byte payload, copies the name
 *   battle_stv_default_bank_name and sets the high bit of battle_state +0x6C.
 * In: none.
 * Out: none.
 * Side effects: creates a task.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_stv_load_task_create_default(void) {
    BattleStvLoadTaskCreateDefaultNode *node = task_set_task(task_layer4, battle_stv_load_task);

    arena_allocate_filled(&node->payload_24, 0xAC, 0);
    fn_8025F120(node->payload_24 + 0x6C, battle_stv_default_bank_name);
    battle_state.flags |= 0x80000000;
}

/* --- 0x8003E0F4: create the STV sample-bank load task for one or two indices --- */

/*
 * battle_stv_load_task_create_indexed: create the STV sample-bank load task for one or two indices.
 *
 * Game: formats the first index into the payload name and, when the second is not negative,
 *   installs a second name.
 * In: two indices.
 * Out: none.
 * Side effects: creates a task.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_stv_load_task_create_indexed(int first_wide, int second_wide) { s8 first = (s8)first_wide; s8 second = (s8)second_wide; /* skies: narrowed on entry, as on PowerPC */
    BattleStvLoadTaskCreateIndexedNode *node = task_set_task(task_layer4, battle_stv_load_task);

    arena_allocate_filled(&node->payload_24, 0xAC, 0);
    fn_8025CB24(node->payload_24->name_6c, battle_stv_indexed_bank_format, first);
    battle_state.flags |= 0x80000000;

    if (second >= 0) {
        node->payload_24->flags_00 |= 0x40000000U;
        fn_8025CB24(node->payload_24->secondary_name_7c, battle_stv_indexed_bank_format,
                    second);
    }
}

/* --- 0x8003E1BC: create the STV load task with two sample names --- */

/*
 * battle_stv_load_task_create_for_crew: create the STV load task with two sample names.
 *
 * Game: copies the base name, marks both entries pending, builds the active order list and picks
 *   the alternate name when no active entry is below 0x0B.
 * In: none.
 * Out: none.
 * Side effects: creates a task.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_stv_load_task_create_for_crew(void) {
    void (*callback)(void) = battle_stv_load_task;
    void *base = battle_stv_strings;
    u8 has_low = 0;
    BattleStvLoadTaskCreateIndexedNode *node;
    s8 active[0x20];
    s8 index;
    char *source;
    char *destination;

    node = task_set_task(task_layer4, callback);
    arena_allocate_filled(&node->payload_24, 0xAC, 0);
    fn_8025F120(node->payload_24->name_6c, (char *)base + 0x68);
    node->payload_24->flags_00 |= 0x80000000U;
    node->payload_24->flags_00 |= 0x40000000U;
    battle_crew_active_selectors_ordered(active);

    for (index = 0; index < 0x16; index++) {
        if (active[index] < 0) {
            break;
        }
        if (active[index] < 0x0B) {
            has_low |= 1;
        }
    }

    destination = node->payload_24->secondary_name_7c;
    source = (char *)base + 0x80;
    if ((has_low & 1) == 0) {
        source = (char *)base + 0x74;
    }
    fn_8025F120(destination, source);
}

/* --- 0x8003E2B4: STV sample-bank load task --- */

/*
 * Departure from the decomp: the battle
 * globals battle_state keep their retail layout (src/game/include/battle_globals.h), so the two
 * sample-bank buffers at +0x7C hold guest addresses (guest.h); declared as pointers they
 * moved the names at +0x84. The decomp declares sixteen names, but only two (+0x84 and
 * +0xA4, by the payload's index 0 or 1) exist before the callback lists at +0xC4; the
 * view declares those two. The 0xAC-byte payload keeps its retail layout, which its four
 * creators (battle_stv_start_next_load, battle_stv_load_task_create_default, battle_stv_load_task_create_indexed, battle_stv_load_task_create_for_crew) write at retail
 * offsets (the names at +0x6C/+0x7C): its loaded buffer (+0x9C) is a guest address too,
 * and its read operation (+0x08) is the request handle file_request_queue_read returns, already a
 * 32-bit value (request_queue.h), kept as it is; pointers would have moved the names.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0010.
 *
 * State 1 formats the path from the payload's current name and starts the read; state 2
 * waits for it, publishes the buffer, a size of 0x20 and the name in the globals, loads
 * the bank at once when the payload's bit 31 is set, and loads the second name next
 * when bit 30 is set; state 3 clears the loader claim (bit 31 of the battle flags) and
 * ends the task.
 */

void battle_stv_load_task(BattleStvLoadTaskTask *task) {
    BattleStvLoadTaskPayload *payload = task->payload_24;

    switch (task->state_19) {
    case 0:
        task->state_19 = 1;
    case 1:
        fn_8025CB24(payload->name_2c, battle_stv_path_format,
                    payload->names_6c[payload->index_8c]);
        payload->operation_08 = (GuestPtr)(__UINTPTR_TYPE__)file_request_queue_read(payload->name_2c); /* a request handle (request_queue.h) */
        task->state_19 = 2;
        break;

    case 2:
        if (file_request_is_complete((void *)(__UINTPTR_TYPE__)payload->operation_08) == 1) {
            payload->resource_9c = GUEST(file_request_take_result((void *)(__UINTPTR_TYPE__)payload->operation_08));
            battle_state.sample_banks[payload->index_8c] = payload->resource_9c;
            battle_state.sample_bank_sizes[payload->index_8c] = 0x20;
            fn_8025F120(battle_state.sample_bank_names[payload->index_8c], payload->name_2c);

            if ((payload->flags_00 & 0x80000000U) != 0) {
                sound_track_load_and_wait(payload->name_2c, HOST(payload->resource_9c), 0x20);

                if ((payload->flags_00 & 0x40000000U) != 0 && payload->index_8c == 0) {
                    payload->index_8c++;
                    task->state_19 = 1;
                } else {
                    task->state_19 = 3;
                }
            } else {
                if ((payload->flags_00 & 0x40000000U) != 0 && payload->index_8c == 0) {
                    payload->index_8c++;
                    task->state_19 = 1;
                } else {
                    task->state_19 = 3;
                }
            }
        }
        break;

    case 3:
        battle_state.flags = battle_state.flags << 1 >> 1;
        task->flags_18 |= 0x40;
        break;
    }
}

/* --- 0x8003E464: format a random member of the current sample family --- */

/*
 * battle_stv_random_family_name: format a random member of the current sample family.
 *
 * Game: takes the family base (battle_stv_family_base) plus a random 0 or 1 and formats it.
 * In: output.
 * Out: none.
 * Side effects: writes the output; draws a random number.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_stv_random_family_name(char *name) {
    s32 base = battle_stv_family_base();

    fn_8025CB24(name, battle_stv_family_format, (s16)(base + (game_rand() % 2)));
}

/* --- 0x8003E4CC: map the battle state to its sample family base --- */

/*
 * battle_stv_family_base: map the battle state to its sample family base.
 *
 * Game: classifies state byte 4 or 5, else maps the previous route (battle_previous_route_mapped) through a table.
 * In: none.
 * Out: the base id.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
s16 battle_stv_family_base(void)
{
    s8 result = 0;
    s8 category = 0;
    s8 index = 0;

    while (index < 4) {
        s8 value = ((s8 *)&game_progress)[index + 0x328];

        switch (value) {
        case 4:
            category = 2;
            index = 99;
            break;
        case 5:
            category = 4;
            index = 99;
            break;
        }

        index++;
    }

    switch (battle_previous_route_mapped()) {
    case 4:
        result = 6;
        break;
    case 23:
        result = 6;
        break;
    case 27:
        result = 12;
        break;
    case 17:
    case 18:
        result = 12;
        break;
    case 19:
        result = 14;
        break;
    case 12:
    case 24:
    case 25:
        result = 18;
        break;
    case 29:
        result = 24;
        break;
    case 13:
        result = 26;
        break;
    case 21:
        result = 28;
        break;
    case 30:
    case 35:
    case 40:
    case 45:
        result = 34;
        break;
    case 50:
        result = 40;
        break;
    case 65:
        result = 46;
        break;
    case 70:
        result = 52;
        break;
    case 85:
        result = 58;
        break;
    case 105:
        result = 64;
        break;
    case 110:
        result = (category == 4) ? 28 : 70;
        break;
    default:
        break;
    }

    return (s16)(category + result);
}

/* --- 0x8003E624: pick the battle music category --- */

/*
 * Departure from the decomp: the piece
 * task keeps its grid piece at slot 0, host +0x28 (task.h), where the decomp reads
 * retail +0x24.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0009 (task header); Decision 0010.
 *
 * Walks the twelve pieces, names each piece's model (battle_character_model_name_format), classifies it and
 * maps battle_action_id_range_group of its value to a result; returns category + result.
 * The port's addition: a pair the disc has no sample bank for falls back to the result alone
 * (a mod's battle; stv_bank_exists).
 */

/* skies: whether the disc (or a mod) has sample bank `index` ("/SOUND/STV%02d.SAMP"). */
static int stv_bank_exists(s32 index) {
    extern int file_exists_on_disc(const char *path);
    char name[0x20];
    char path[0x40];

    fn_8025CB24(name, battle_stv_bank_format, (s16)index);
    fn_8025CB24(path, battle_stv_path_format, name);
    return file_exists_on_disc(path);
}

s16 battle_music_pick_category(void) {
    char name[0x20];
    s8 index;
    s8 result = 0;
    s8 category = 0;

    for (index = 0; index < 12; index++) {
        void *object = battle_piece_tasks[index];

        if (object != 0) {
            BattleMusicPickCategoryObjectState *object_state =
                (BattleMusicPickCategoryObjectState *)((unsigned char *)object + 0x28);
            BattleMusicPickCategoryState *state = object_state->state;

            battle_character_model_name_format(name, state->value, state->mode);

            switch ((s8)battle_name_classify_six_pairs(name)) {
            case 4:
                category = 2;
                break;
            case 5:
                category = 4;
                break;
            }

            switch (battle_action_id_range_group(state->value) - 0x84) {
            case 0:
                result = 6;
                break;
            case 19:
                result = 6;
                break;
            case 23:
                result = 0x0C;
                break;
            case 13:
            case 14:
                result = 0x0C;
                break;
            case 15:
                result = 0x0E;
                break;
            case 8:
            case 20:
            case 21:
                result = 0x12;
                break;
            case 25:
                result = 0x18;
                break;
            case 9:
                result = 0x1A;
                break;
            case 17:
                result = 0x1C;
                break;
            case 26:
            case 31:
            case 36:
            case 41:
                result = 0x22;
                break;
            case 46:
            case 51:
            case 56:
                result = 0x28;
                break;
            case 61:
                result = 0x2E;
                break;
            case 66:
            case 76:
                result = 0x34;
                break;
            case 81:
            case 86:
            case 91:
                result = 0x3A;
                break;
            case 101:
                result = 0x40;
                break;
            case 106:
                result = category == 4 ? 0x1C : 0x46;
                break;
            }

            if (result != 0) {
                index = 14;
            }
        }
    }

    /* skies: mods. A battle the disc never has can make a pair the disc has no banks for: the
     * Sky Sanctum's echo of Galcian (result 6) with Enrique in the party (category 2) makes
     * STV08, which is not on the disc, and its background read failed (before cec5d67 the game
     * crashed in file_request_pump_queue). Such a pick falls back to the pair without the
     * category, which the disc has. Every pick the disc's battles make has its banks, so they
     * are unchanged (seen on the Thor 2026-12-20). */
    if (category != 0 && !stv_bank_exists(category + result) && stv_bank_exists(result)) {
        return (s16)result;
    }
    return (s16)(category + result);
}

/* --- 0x8003E7A4: map a selector to its mode code --- */

/*
 * battle_selector_mode_code: map a selector to its mode code.
 *
 * Game: a 0x110-entry jump table, -1 for the fallbacks, and a 29-entry table for selectors 0x118
 *   to 0x134.
 * In: the selector.
 * Out: the code.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
s16 battle_selector_mode_code(int value_wide) { s16 value = (s16)value_wide; /* skies: narrowed on entry, as on PowerPC */
    const s16 values[29] = {
        0x19C8, 0x17D4, 0x17D5, 0x1900, 0x1770, 0x1771, 0x1772,
        0x1773, 0x1A90, 0x1A91, 0x1A2C, 0x1A2E, 0x1964, 0x1965,
        0x1966, 0x1966, 0x1966, 0x1838, 0x1839, 0x183A, 0x183B, 0x183C,
        0x189C, 0x189D, 0x189E, 0x189F, 0x18A0, 0x0000, 0x17D5
    };

    switch (value) {
    case 0xD2:
    case 0xD3:
    case 0xD4:
    case 0xD5:
        return 0x64;
    case 0x40:
        return 0xC9;
    case 0x28:
        return 0xC8;
    case 0x14:
    case 0x25:
        return 0x12C;
    case 0x3F:
        return 0x12D;
    case 0x2F:
        return 0x12E;
    case 0x10E:
    case 0x10F:
        return 0x190;
    case 0xA2:
        return 0x1F6;
    case 0x16:
        return 0x1F7;
    case 0x46:
        return 0x1F4;
    case 0x47:
        return 0x1F5;
    case 0x1C:
    case 0x1D:
    case 0x31:
    case 0x32:
    case 0x3E:
    case 0x44:
    case 0x45:
    case 0x49:
    case 0x4E:
    case 0x52:
    case 0x57:
    case 0x58:
    case 0x59:
    case 0xC8:
    case 0xC9:
        return 0x258;
    case 0x62:
    case 0x6A:
    case 0x6B:
    case 0x6C:
    case 0x6D:
    case 0x6E:
    case 0x6F:
    case 0x71:
    case 0x73:
        return 0x259;
    case 0x43:
        return 0x25C;
    case 0x72:
        return 0x25D;
    case 0x4A:
        return 0x25A;
    case 0x61:
        return 0x2BC;
    case 0x60:
        return 0x2BD;
    case 0xD:
        return 0x320;
    case 0x27:
        return 0x384;
    case 0x38:
    case 0x4B:
        return 0x385;
    case 0xB5:
        return 0x3EB;
    case 0x33:
        return 0x3EC;
    case 0xB4:
        return 0x3E8;
    case 0xB6:
        return 0x3EA;
    case 0x35:
    case 0x42:
    case 0xB7:
    case 0xB8:
        return 0x3E9;
    case 0x5C:
    case 0x5D:
        return 0x44C;
    case 0xAA:
        return 0x4B0;
    case 0xF:
    case 0x34:
        return 0x514;
    case 0x1:
        return 0x578;
    case 0xBF:
        return 0x5DC;
    case 0xFA:
    case 0xFB:
        return 0x640;
    case 0x26:
        return 0x6A4;
    case 0xC:
        return 0x708;
    case 0x1A:
        return 0x76C;
    case 0x104:
        return 0x7D0;
    case 0xBE:
        return 0x834;
    case 0x4:
        return 0x898;
    case 0x1F:
        return 0x899;
    case 0x20:
    case 0x21:
        return 0x89A;
    case 0x3D:
        return 0x89B;
    case 0x2C:
        return 0x8FC;
    case 0x39:
        return 0x8FD;
    case 0x29:
        return 0x960;
    case 0x48:
    case 0x51:
        return 0x9C4;
    case 0x4F:
    case 0x50:
        return 0x9C5;
    case 0x9:
        return 0xA28;
    case 0xA0:
        return 0xA29;
    case 0x22:
        return 0xA2A;
    case 0x37:
        return 0xA2B;
    case 0x3A:
        return 0xA2C;
    case 0x15:
        return 0xA8C;
    case 0x13:
        return 0xA8D;
    case 0x64:
        return 0xAF0;
    case 0x63:
        return 0xB54;
    case 0x11:
        return 0xBB8;
    case 0xDC:
        return 0xC1C;
    case 0x1B:
        return 0xC80;
    case 0x2B:
    case 0x5A:
        return 0xCE4;
    case 0x30:
        return 0xD48;
    case 0x2D:
    case 0x5E:
        return 0xDAC;
    case 0x53:
        return 0xE10;
    case 0x54:
        return 0xE74;
    case 0x0:
        return 0xF3C;
    case 0x36:
    case 0x3B:
        return 0xFA0;
    case 0x1E:
        return 0x1004;
    case 0x2A:
        return 0x1068;
    case 0x7:
        return 0x10CC;
    case 0x8:
        return 0x10CD;
    case 0x24:
        return 0x1130;
    case 0x17:
        return 0x1194;
    case 0x18:
        return 0x11F8;
    case 0x5:
        return 0x125C;
    case 0x41:
        return 0x12C0;
    case 0x2E:
        return 0x12C1;
    case 0x56:
        return 0x12C2;
    case 0x3C:
        return 0x1324;
    case 0x19:
        return 0x1388;
    case 0xB:
    case 0x77:
        return 0x13EC;
    case 0x2:
        return 0x1450;
    case 0xE6:
        return 0x14B4;
    case 0x4C:
        return 0x1518;
    case 0x4D:
        return 0x16A8;
    case 0x3:
    case 0x6:
    case 0xA:
    case 0xE:
    case 0x10:
    case 0x12:
    case 0x23:
    case 0x55:
    case 0x5B:
    case 0x5F:
    case 0x65:
    case 0x66:
    case 0x67:
    case 0x68:
    case 0x69:
    case 0x70:
    case 0x74:
    case 0x75:
    case 0x76:
    case 0x78:
    case 0x79:
    case 0x7A:
    case 0x7B:
    case 0x7C:
    case 0x7D:
    case 0x7E:
    case 0x7F:
    case 0x80:
    case 0x81:
    case 0x82:
    case 0x83:
    case 0x84:
    case 0x85:
    case 0x86:
    case 0x87:
    case 0x88:
    case 0x89:
    case 0x8A:
    case 0x8B:
    case 0x8C:
    case 0x8D:
    case 0x8E:
    case 0x8F:
    case 0x90:
    case 0x91:
    case 0x92:
    case 0x93:
    case 0x94:
    case 0x95:
    case 0x96:
    case 0x97:
    case 0x98:
    case 0x99:
    case 0x9A:
    case 0x9B:
    case 0x9C:
    case 0x9D:
    case 0x9E:
    case 0x9F:
    case 0xA1:
    case 0xA3:
    case 0xA4:
    case 0xA5:
    case 0xA6:
    case 0xA7:
    case 0xA8:
    case 0xA9:
    case 0xAB:
    case 0xAC:
    case 0xAD:
    case 0xAE:
    case 0xAF:
    case 0xB0:
    case 0xB1:
    case 0xB2:
    case 0xB3:
    case 0xB9:
    case 0xBA:
    case 0xBB:
    case 0xBC:
    case 0xBD:
    case 0xC0:
    case 0xC1:
    case 0xC2:
    case 0xC3:
    case 0xC4:
    case 0xC5:
    case 0xC6:
    case 0xC7:
    case 0xCA:
    case 0xCB:
    case 0xCC:
    case 0xCD:
    case 0xCE:
    case 0xCF:
    case 0xD0:
    case 0xD1:
    case 0xD6:
    case 0xD7:
    case 0xD8:
    case 0xD9:
    case 0xDA:
    case 0xDB:
    case 0xDD:
    case 0xDE:
    case 0xDF:
    case 0xE0:
    case 0xE1:
    case 0xE2:
    case 0xE3:
    case 0xE4:
    case 0xE5:
    case 0xE7:
    case 0xE8:
    case 0xE9:
    case 0xEA:
    case 0xEB:
    case 0xEC:
    case 0xED:
    case 0xEE:
    case 0xEF:
    case 0xF0:
    case 0xF1:
    case 0xF2:
    case 0xF3:
    case 0xF4:
    case 0xF5:
    case 0xF6:
    case 0xF7:
    case 0xF8:
    case 0xF9:
    case 0xFC:
    case 0xFD:
    case 0xFE:
    case 0xFF:
    case 0x100:
    case 0x101:
    case 0x102:
    case 0x103:
    case 0x105:
    case 0x106:
    case 0x107:
    case 0x108:
    case 0x109:
    case 0x10A:
    case 0x10B:
    case 0x10C:
    case 0x10D:
        break;
    }

    if (value >= 0x118 && value <= 0x134) {
        return values[value - 0x118];
    }
    return -1;
}

/* --- 0x8003EB1C: wait for a cached stream to finish --- */

/*
 * Departure from the decomp: the
 * battle globals battle_state keep their retail layout (src/game/include/battle_globals.h). The
 * first word of each 0x10-byte stream slot at +0xCC is a sound-manager stream handle
 * (battle_voice_open_stream stores audio_stream_request_mode1_large's index + 0x10; sound_handle_is_playing takes a u32), which the
 * decomp declares `void *`; on the host that grew the slots to 0x18 bytes. It is a u32
 * here, and the slots keep their retail stride.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0010.
 *
 * Reads the payload's slot index; when the slot's stream has stopped (sound_handle_is_playing returns
 * 0) clears the handle and marks the slot -1; ends the task (flag 0x40) once the slot is
 * empty.
 */

void battle_stream_wait_cached(BattleStreamWaitCachedTask *task) {
    BattleGlobalsStream *slots = battle_state.streams;
    BattleStreamWaitCachedPayload *payload = task->payload_24;

    if (slots[(s8)payload->index_00].handle_00 != 0) {
        if (sound_handle_is_playing(slots[(s8)payload->index_00].handle_00) == 0) {
            BattleGlobals *global = &battle_state;

            slots[(s8)payload->index_00].handle_00 = 0;
            global->streams[(s8)payload->index_00].selector_04 = -1;
        }
    }

    if (slots[(s8)payload->index_00].handle_00 == 0) {
        task->flags_18 |= 0x40;
    }
}

/* --- 0x8003EBE0: stop the actor's cached stream --- */

/*
 * Departure from the decomp: the battle
 * globals battle_state keep their retail layout (src/game/include/battle_globals.h). The first
 * word of each 0x10-byte stream slot at +0xCC is a sound-manager stream handle
 * (audio_stream_start_by_handle takes a u32), which the decomp declares `void *`; on the host that grew
 * the slots to 0x18 bytes and moved selector, variant and ids. It is a u32 here. The
 * task's payload (slot 0, task.h) and the battle object's state pointer at host +0x50
 * (decision 0010) are where the decomp's views put them.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0010.
 *
 * When the actor's state allows it (battle_actor_route_available, values 0x15/0x16, modes 0x17/0x10),
 * finds the slot with the state's selector, a live stream and variant 0, stops it
 * (audio_stream_start_by_handle) and starts a battle_stream_wait_cached task with the slot index as its payload.
 */

void battle_stream_stop_actor(SkiesTask *task) {
    BattleStreamStopActorPayload *payload = ((BattleStreamStopActorPayload *)TASK_SLOT0(task));
    BattleStreamStopActorData *data = payload->data_4C;

    if (battle_actor_route_available(data->value_06, data->value_08, task) != 0 ||
        data->value_06 == 0x15 || data->value_06 == 0x16 ||
        data->mode_10 == 0x17 || data->mode_10 == 0x10) {
        s8 index = 0;

        while (index < 2) {
            if (battle_state.streams[index].selector_04 == data->selector_00 &&
                battle_state.streams[index].handle_00 != 0 &&
                battle_state.streams[index].variant_05 == 0) {
                BattleStreamStopActorNode *node;

                audio_stream_start_by_handle(battle_state.streams[index].handle_00);
                node = task_set_task(task_layer4, battle_stream_wait_cached);
                arena_allocate_filled(&node->index_24, 1, 0);
                *node->index_24 = index;
                return;
            }

            index++;
        }
    }
}

/* --- 0x8003ECF4: format the sound file name for a battle sound request --- */

/*
 * Departure from the decomp: the actors' battle objects keep their model reference in retail
 * layout (battle_object.h): the handle (+0x10) is a guest address of a host
 * registry node (battle_resource.h), whose name is at host +0x10 and whose resource
 * entry table (retail +0x30) is at host +0x38. The 0x29C battle state keeps retail
 * layout, so its match list (+0x298) is a guest address, passed to the match call
 * battle_match_list_predicate as a host pointer (its last parameter is a pointer on the host).
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Writes the sound file name for request (first, second) of the actor's battle task
 * into dst, by variant: 0 the plain id; 1 and 2..5, 9 only when the actor's match
 * list has the entry (battle_match_list_predicate), then by group the id, the per-stage name for
 * 0x18/0x3D (its mode from the first ready actor's model name), the mapped ids of
 * groups 0x1D, 0x0E, 0x1E or the ids battle_sound_series4_for_level and battle_sound_id_for_actor_action pick; 6, 7 and 8
 * the ids battle_sound_series3_for_level, battle_sound_series2_for_level and battle_sound_series1_for_level pick. Returns 1 when it wrote a
 * name, else 0.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

static inline s8 resource_mode(void) {
    BattleSoundFormatFileNameObject **entry = (BattleSoundFormatFileNameObject **)battle_character_tasks;
    s8 index;
    for (index = 0; index < 12; entry++, index++) {
        if (*entry != 0 && battle_object_is_ma_model(*entry) == 0) {
            switch ((s8)battle_name_classify_six_pairs(((BattleResourceNode *)HOST((*entry)->inner_24->value_10))->name_10)) {
            case 3: return 0;
            case 4: return 1;
            case 5: return 2;
            }
        }
    }
    return 0;
}

static inline s16 mapped_primary(BattleSoundFormatFileNameObject *object) {
    BattleSoundFormatFileNamePayload *payload = object->inner_24->payload_4C;
    s16 state = battle_action_id_range_group(payload->state_02);
    s16 mapped;

    switch (state) {
    case 0x63:
    case 0x88:
        mapped = 0x15E0;
        break;
    case 0x4D:
    case 0x9A:
        mapped = 0x15E1;
        break;
    case 0x17:
        mapped = 0x15E4;
        break;
    case 0x46:
        mapped = 0x15EE;
        break;
    case 0xEE:
        mapped = 0x15F5;
        break;
    default:
        mapped = (s16)(payload->state_02 + 0x1560);
        break;
    }

    return mapped;
}

static inline s16 mapped_secondary(BattleSoundFormatFileNameObject *object) {
    BattleSoundFormatFileNamePayload *payload = object->inner_24->payload_4C;
    s16 state = battle_action_id_range_group(payload->state_02);
    s16 mapped;

    switch (state) {
    case 0x88:
    case 0x63:
        mapped = 0x157C;
        break;
    case 0x4D:
    case 0x9A:
        mapped = 0x157D;
        break;
    case 0x97:
        mapped = 0x1580;
        break;
    case 0x98:
        mapped = 0x1588;
        break;
    case 0x46:
        mapped = 0x158A;
        break;
    case 0xEE:
        mapped = 0x1591;
        break;
    default:
        mapped = (s16)(payload->state_02 + 0x14FC);
        break;
    }

    return mapped;
}

int battle_sound_format_file_name(char *dst, int first_wide, int second_wide,
                BattleSoundFormatFileNameObject *object, int variant_wide) {
    /* skies: narrowed on entry, as on PowerPC */
    s16 first = (s16)first_wide;
    s16 second = (s16)second_wide;
    s8 variant = (s8)variant_wide;
    char *base = battle_stv_strings;
    BattleSoundFormatFileNamePayload *payload = object->inner_24->payload_4C;
    char path[8];

    fn_8025F120(path, lbl_80348618);

    switch (variant) {
    case 0:
        fn_8025CB24(dst, base + 0xAC, second, path);
        return 1;

    case 1:
        if (battle_match_list_predicate(((BattleResourceNode *)HOST(object->inner_24->value_10))->table_38, first, second,
                        0x3B, 3, 2, HOST(payload->field_298)) == 0) {
            break;
        }

        switch (first) {
        case 0x18:

            if (second == 0x3D) {
                s8 mode = resource_mode();

                fn_8025CB24(dst, lbl_80348620,
                            mode * 100 + 0x1CD, path);
            } else {
                fn_8025CB24(dst, base + 0xAC, second, path);
            }
            return 1;
        }
        return 0;

    case 2:
    case 3:
    case 4:
    case 5:
    case 9:
        if (battle_match_list_predicate(((BattleResourceNode *)HOST(object->inner_24->value_10))->table_38, first, second,
                        0x3B, 3, 2, HOST(payload->field_298)) == 0) {
            break;
        }

        switch (first) {
        case 0x1D:
            {
                s16 value = ((s16 (*)(s16))battle_selector_mode_code)(second);
                if (value < 0) {
                    return 0;
                }
                fn_8025CB24(dst, base + 0xB8, value, path);
            }
            return 1;

        case 0x0E:
            fn_8025CB24(dst, base + 0xB8, mapped_primary(object), path);
            return 1;

        case 0x14:
            {
                s16 value = ((s16 (*)(BattleSoundFormatFileNameObject *))battle_sound_series4_for_level)(object);
                if (value < 0) {
                    return 0;
                }
                fn_8025CB24(dst, lbl_80348628, value, path);
            }
            return 1;

        case 0x1A:
        case 0x1B:
        case 0x1C:
            {
                s16 value = battle_sound_id_for_actor_action(object);

                if (value < 0) {
                    return 0;
                }

                if (value >= 0x1388) {
                    fn_8025CB24(dst, base + 0xC4, value, path);
                } else {
                    fn_8025CB24(dst, lbl_80348628, value, path);
                }
            }
            return 1;

        case 0x1E:
            fn_8025CB24(dst, base + 0xB8, mapped_secondary(object), path);
            return 1;

        default:
            return 0;
        }

    case 6:
        {
            s16 value = ((s16 (*)(BattleSoundFormatFileNameObject *))battle_sound_series3_for_level)(object);
            if (value < 0) {
                return 0;
            }
            fn_8025CB24(dst, lbl_80348628, value, path);
        }
        return 1;

    case 7:
        {
            s16 value = ((s16 (*)(BattleSoundFormatFileNameObject *))battle_sound_series2_for_level)(object);
            if (value < 0) {
                return 0;
            }
            fn_8025CB24(dst, lbl_80348628, value, path);
        }
        return 1;

    case 8:
        {
            s16 value = ((s16 (*)(BattleSoundFormatFileNameObject *))battle_sound_series1_for_level)(object);
            if (value < 0) {
                return 0;
            }
            fn_8025CB24(dst, lbl_80348628, value, path);
        }
        return 1;

    default:
        break;
    }
    return 0;
}

/* --- 0x8003F228: map the actor model level to its first sound id series --- */

/*
 * Departure from the decomp: the actor's battle object keeps its model reference in retail
 * layout (battle_object.h): the handle (+0x10) is a guest address of a host
 * registry node (battle_resource.h), whose name is at host +0x10 (retail +0x0C).
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Reads the level from the actor's model name (battle_name_classify_six_pairs) and returns the
 * matching id of the first series (levels 0..5), or -1.
 */

/* Maps a signed runtime mode to this context's first offset series. */

int battle_sound_series1_for_level(Context *context) {
    switch ((s8)battle_name_classify_six_pairs(((BattleResourceNode *)HOST(context->inner_24->ref.resource_node))->name_10)) {
    default:
        return -1;
    case 0:
        return 0x8D;
    case 1:
        return 0xF1;
    case 2:
        return 0x155;
    case 3:
        return 0x1B9;
    case 4:
        return 0x21D;
    case 5:
        return 0x281;
    }
}

/* --- 0x8003F2C0: map the actor model level to its second sound id series --- */

/*
 * Departure from the decomp: the actor's battle object keeps its model reference in retail
 * layout (battle_object.h): the handle (+0x10) is a guest address of a host
 * registry node (battle_resource.h), whose name is at host +0x10 (retail +0x0C).
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Reads the level from the actor's model name (battle_name_classify_six_pairs) and returns the
 * matching id of the second series (levels 0..5), or -1.
 */

/* Maps a signed runtime mode to this context's second offset series. */

int battle_sound_series2_for_level(Context *context) {
    switch ((s8)battle_name_classify_six_pairs(((BattleResourceNode *)HOST(context->inner_24->ref.resource_node))->name_10)) {
    default:
        return -1;
    case 0:
        return 0x96;
    case 1:
        return 0xFA;
    case 2:
        return 0x15E;
    case 3:
        return 0x1C2;
    case 4:
        return 0x226;
    case 5:
        return 0x28A;
    }
}

/* --- 0x8003F358: map the actor model level to its third sound id series --- */

/*
 * Departure from the decomp: the actor's battle object keeps its model reference in retail
 * layout (battle_object.h): the handle (+0x10) is a guest address of a host
 * registry node (battle_resource.h), whose name is at host +0x10 (retail +0x0C).
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Reads the level from the actor's model name (battle_name_classify_six_pairs) and returns the
 * matching id of the third series (levels 0..5), or -1.
 */

/* Maps a signed runtime mode to this context's third offset series. */

int battle_sound_series3_for_level(Context *context) {
    switch ((s8)battle_name_classify_six_pairs(((BattleResourceNode *)HOST(context->inner_24->ref.resource_node))->name_10)) {
    default:
        return -1;
    case 0:
        return 0x97;
    case 1:
        return 0xFB;
    case 2:
        return 0x15F;
    case 3:
        return 0x1C3;
    case 4:
        return 0x227;
    case 5:
        return 0x28B;
    }
}

/* --- 0x8003F3F0: map the actor model level to its fourth sound id series --- */

/*
 * Departure from the decomp: the actor's battle object keeps its model reference in retail
 * layout (battle_object.h): the handle (+0x10) is a guest address of a host
 * registry node (battle_resource.h), whose name is at host +0x10 (retail +0x0C).
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Reads the level from the actor's model name (battle_name_classify_six_pairs) and returns the
 * matching id of the fourth series (levels 0..5), or -1.
 */

/* Maps a signed runtime mode to this context's fourth offset series. */

int battle_sound_series4_for_level(Context *context) {
    int result;

    switch ((s8)battle_name_classify_six_pairs(((BattleResourceNode *)HOST(context->inner_24->ref.resource_node))->name_10)) {
    case -1:
        return -1;
    case 0:
        result = 0x98;
        break;
    case 1:
        result = 0xFC;
        break;
    case 2:
        result = 0x160;
        break;
    case 3:
        result = 0x1C4;
        break;
    case 4:
        result = 0x228;
        break;
    case 5:
        result = 0x28C;
        break;
    }

    return result;
}

/* --- 0x8003F484: pick the sound id for an actor action from its model level --- */

/*
 * Departure from the decomp: the actor's battle object keeps its model reference in
 * retail layout (battle_object.h): the handle (+0x10) is a guest address of a host
 * registry node (battle_resource.h), whose name is at host +0x10 (retail +0x0C);
 * the state stays the host pointer at +0x50.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * For a model without a level (battle_name_classify_six_pairs returns -1) returns 5700 or 5701 for the
 * state's ids 132/151 and 140/152, else -1. Otherwise takes the level's base id
 * (153 + 100 * level) and adds 4 for state +0x06 value 28, nothing for 27, else 1
 * plus a random 0..2.
 */

s16 battle_sound_id_for_actor_action(SkiesTask *context) {
    BattleSoundIdForActorActionInner *inner = ((BattleSoundIdForActorActionInner *)TASK_SLOT0(context));
    BattleSoundIdForActorActionEntry *entry = inner->entry_4C;
    s16 result;

    switch ((s8)battle_name_classify_six_pairs(((BattleResourceNode *)HOST(inner->value_10))->name_10)) {
    case -1:
        switch (entry->state_02) {
        case 132:
        case 151:
            return 5700;
        case 140:
        case 152:
            return 5701;
        default:
            return -1;
        }
    case 0:
        result = 153;
        break;
    case 1:
        result = 253;
        break;
    case 2:
        result = 353;
        break;
    case 3:
        result = 453;
        break;
    case 4:
        result = 553;
        break;
    case 5:
        result = 653;
        break;
    }

    switch (entry->state_06) {
    case 28:
        result += 4;
        break;
    case 27:
        break;
    default:
        result = result + 1 + game_rand() % 3;
        break;
    }

    return result;
}

/* --- 0x8003F5B8: request the voice streams an actor's action mode needs --- */

/*
 * battle_actor_request_voice_for_mode: request the voice streams an actor's action mode needs.
 *
 * Game: only with state flag 0x20 (cleared when 0x8000 is set): by mode 0x0E to 0x1E opens streams
 *   through battle_voice_open_stream.
 * In: as the decompiled source.
 * Out: as the decompiled source.
 * Side effects: opens streams.
 * Confirmed: read from the decompiled source; not traced in a run
 */
s8 battle_actor_request_voice_for_mode(SkiesTask *object, int mode_wide, int value_wide,
                int first_wide, int second_wide) { s16 mode = (s16)mode_wide; s16 value = (s16)value_wide; s16 first = (s16)first_wide; s16 second = (s16)second_wide; /* skies: narrowed on entry, as on PowerPC */
    BattleActorRequestVoiceForModeState *state = ((BattleActorRequestVoiceForModeInner *)TASK_SLOT0(object))->state_4C;
    u32 flags = state->flags_F0;
    s8 first_result;
    s8 result;

    if ((flags & 0x20) == 0) {
        return 0;
    }

    if (flags & 0x8000) {
        state->flags_F0 &= ~0x20U;
        return 0;
    }

    switch (mode) {
    case 0x15:
    case 0x16:
        {
            s8 primary = ((s8 (*)(int, int, int, SkiesTask *))battle_voice_open_stream)(mode, second, 6, object);
            result = (state->flags_50 & 0x00800000) ? 0 :
                ((s8 (*)(int, int, int, SkiesTask *))battle_voice_open_stream)(first, second, 0, object);
            if (result < 0 || primary < 0) {
                result = -1;
            } else {
                result = result + primary;
            }
        }
        break;
    case 0x10:
    case 0x17:
        result = ((s8 (*)(int, int, int, SkiesTask *))battle_voice_open_stream)(first, second, 0, object);
        first_result = ((s8 (*)(int, int, int, SkiesTask *))battle_voice_open_stream)(0x10, second, 7, object);
        if (result < 0 || first_result < 0) {
            result = -1;
        } else {
            result = result + first_result;
        }
        break;
    case 0x11:
        result = ((s8 (*)(int, int, int, SkiesTask *))battle_voice_open_stream)(mode, -1, 8, object);
        break;
    case 0x18:
        if (value == 0x3C) {
            battle_stv_load_task_create_for_crew();
            battle_state.slot_72 = *(s8 *)state;
            battle_state.sample_banks[0] = 0;
            result = 1;
        } else {
            result = ((s8 (*)(int, int, int, SkiesTask *))battle_voice_open_stream)(mode, value, 1, object);
        }
        break;
    case 0x1D:
        switch (battle_route_key_classify(0x1D, value)) {
        case 0:
            result = ((s8 (*)(int, int, int, SkiesTask *))battle_voice_open_stream)(mode, value, 2, object);
            break;
        case 1:
            result = ((s8 (*)(int, int, int, SkiesTask *))battle_voice_open_stream)(first, second, 0, object);
            break;
        case 2:
            ((s8 (*)(int, int, int, SkiesTask *))battle_voice_open_stream)(mode, value, 2, object);
            result = ((s8 (*)(int, int, int, SkiesTask *))battle_voice_open_stream)(first, second, 0, object);
            break;
        }
        break;
    case 0x0E:
        result = ((s8 (*)(int, int, int, SkiesTask *))battle_voice_open_stream)(mode, value, 3, object);
        break;
    case 0x1A:
    case 0x1B:
    case 0x1C:
        result = ((s8 (*)(int, int, int, SkiesTask *))battle_voice_open_stream)(mode, value, 4, object);
        break;
    case 0x1E:
        result = ((s8 (*)(int, int, int, SkiesTask *))battle_voice_open_stream)(mode, value, 5, object);
        break;
    case 0x14:
        result = ((s8 (*)(int, int, int, SkiesTask *))battle_voice_open_stream)(mode, value, 9, object);
        break;
    case 0x0F:
    case 0x12:
    case 0x13:
    case 0x19:
    default:
        result = 0;
        break;
    }

    if (result >= 0) {
        state->flags_F0 &= ~0x20U;
    }
    return result;
}

/* --- 0x8003F890: open the actor's voice stream in a free cache slot --- */

/*
 * Departure from the decomp: the battle globals battle_state keep their retail layout
 * (src/game/include/battle_globals.h). The first word of each 0x10-byte stream slot at +0xCC
 * is the sound-manager stream handle that audio_stream_request_mode1_large returns (audio_stream_request's index +
 * 0x10, declared `void *` by the decomp); on the host the pointer grew the slots to 0x18
 * bytes and moved selector, variant and ids. It is a u32 here. The task's slot 0
 * (task.h) and the battle state pointer at host +0x50 (decision 0010) are where the
 * decomp's views put them.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0010.
 *
 * Returns 1 when a slot already holds the state's selector with the same ids and
 * variant. Otherwise takes the first free slot, builds the stream path (battle_sound_format_file_name) and
 * opens it at 22050 Hz stereo; returns 1 and records selector, ids and variant on
 * success, -1 (slot selector -1) on failure, 0 without a free slot or path.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

int battle_voice_open_stream(int first_wide, int second_wide, int variant_wide,
                SkiesTask *object) {
    /* skies: narrowed on entry, as on PowerPC */
    s16 first = (s16)first_wide;
    s16 second = (s16)second_wide;
    s8 variant = (s8)variant_wide;
    BattleVoiceOpenStreamData *data = ((BattleVoiceOpenStreamInner *)TASK_SLOT0(object))->data_4C;
    s8 index;

    for (index = 0; index < 2; index++) {
        if (battle_state.streams[index].selector_04 == data->selector_00 &&
            battle_state.streams[index].first_06 == first &&
            battle_state.streams[index].second_08 == second &&
            battle_state.streams[index].variant_05 == variant) {
            return 1;
        }
    }

    {
        s8 empty_index = -1;

        for (index = 0; index < 2; index++) {
            if (battle_state.streams[index].handle_00 == 0) {
                empty_index = index;
                break;
            }
        }

        if (empty_index < 0) {
            return 0;
        }

        {
            char name[32];
            char path[16];

            if (((int (*)(char *, s16, s16, SkiesTask *, s8))battle_sound_format_file_name)(path, first, second, object, variant) != 0) {
                fn_8025F120(name, lbl_80348630);
                fn_8025F0B0(name, path);

                battle_state.streams[empty_index].handle_00 =
                    audio_stream_request_mode1_large(2, 22050, 2, 0, 0, 0, name);
                if (battle_state.streams[empty_index].handle_00 != 0) {
                    battle_state.streams[empty_index].selector_04 = data->selector_00;
                    battle_state.streams[empty_index].first_06 = first;
                    battle_state.streams[empty_index].second_08 = second;
                    battle_state.streams[empty_index].variant_05 = variant;
                    return 1;
                }

                battle_state.streams[empty_index].selector_04 = -1;
                return -1;
            }
        }
    }

    return 0;
}

/* --- 0x8003FA30: publish the sound id of a member action --- */

/*
 * battle_member_action_sound_publish: publish the sound id of a member action.
 *
 * Game: takes battle_sound_id_for_member_action(selector, 2) and calls sound_effect_play(0, 7, id).
 * In: the selector (8-bit).
 * Out: none.
 * Side effects: as the callee.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_member_action_sound_publish(const s8 *value) {
    s32 result;

    result = battle_sound_id_for_member_action(*value, 2);
    sound_effect_play(0, 7, (s8)result);
}

/* --- 0x8003FA70: is the actor's voice ready --- */

/*
 * Departure from the decomp: the battle
 * globals battle_state keep their retail layout (src/game/include/battle_globals.h). The two
 * sample-bank buffers at +0x7C/+0x80 are guest addresses (guest.h), only tested against
 * 0 here, and the first word of each stream slot at +0xCC is a sound-manager stream
 * handle (u32); declared as pointers they moved every later field on the host. The
 * task's slot 0 (task.h) and the battle state pointer at host +0x50 (decision 0010) are
 * where the decomp's views put them.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0010.
 *
 * When the marker byte +0x72 equals the state's entry, returns 1 (resetting the marker)
 * once both sample banks are loaded, else 0. Otherwise counts the stream slots with that
 * entry and a live stream, returning 0 if one is not ready (audio_stream_always_ready), 1 if any
 * matched and -1 if none did.
 */

int battle_voice_is_ready(SkiesTask *object) {
    BattleVoiceIsReadyInner *inner = ((BattleVoiceIsReadyPayload *)TASK_SLOT0(object))->inner;
    BattleGlobals *global = &battle_state;
    s8 index;
    s8 matches = 0;

    if (global->slot_72 == inner->entry_state) {
        if (global->sample_banks[0] != 0 && global->sample_banks[1] != 0) {
            global->slot_72 = -1;
            return 1;
        }
        return 0;
    }

    for (index = 0; index < 2; index++) {
        if (inner->entry_state == global->streams[index].selector_04 &&
            global->streams[index].handle_00 != 0) {
            if (audio_stream_always_ready(global->streams[index].handle_00) == 0) {
                return 0;
            }
            matches++;
        }
    }

    if (matches != 0) {
        return 1;
    }
    return -1;
}

/* --- 0x8003FB70: create the shared event object for a state --- */

/*
 * battle_route_event_create_for_state: create the shared event object for a state.
 *
 * Game: state 13 selects mode 2 and state 12 another, as the decompiled source; creates the event and
 *   applies its first value.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: creates an object.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_route_event_create_for_state(SkiesTask *object, int selector) {
    BattleState *inner = ((BattleObject *)TASK_SLOT0(object))->state;
    int mode = 0;
    int value;
    void *result;

    switch (inner->event) {
    case 13:
        mode = 2;
        break;
    case 12:
        mode = 4;
        break;
    }

    if ((s8)mode != 4) {
        value = battle_sound_id_for_member_action((s8)selector, mode);
    } else {
        value = battle_sound_id_for_member_action(inner->slot, mode);
    }

    result = sound_effect_play(0, (s8)battle_state.count_70, (s8)value);
    if (result != 0) {
        sound_handle_set_volume(result, -16);
    }
}

/* --- 0x8003FC18: publish the active state as a shared event value --- */

/*
 * battle_active_state_event_publish: publish the active state as a shared event value.
 *
 * Game: translates the nested state, with a direct mode-0 fallback when the indexed source passes
 *   its test.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: as the helpers.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_active_state_event_publish(SkiesTask *object) {
    BattleActiveStateEventPublishState *state = ((BattleActiveStateEventPublishMiddle *)TASK_SLOT0(object))->state_4C;
    int mode = 0;

    if ((state->flags_EC & 0x100000u) == 0) {
        int value;

        {
            SkiesTask *source = battle_character_find_by_id(state->object_index_04);

            if (source != 0 && battle_actor_state_allows_mode(source) != 0) {
                mode = 1;
            }
        }

        if (mode != 0) {
            value = battle_sound_id_for_member_action(0, 0);
        } else {
            switch (state->state_4A) {
            case 4:
            case 9:
                mode = 0;
                break;
            case 5:
            case 10:
                mode = 1;
                break;
            case 8:
                mode = 3;
                break;
            default:
                return;
            }

            if ((state->flags_EC & 0x20u) != 0) {
                return;
            }

            if ((state->flags_EC & 0x40u) != 0) {
                mode = 4;
            }

            if ((s8)mode != 4) {
                value = battle_sound_id_for_member_action(state->selector_48, mode);
            } else {
                value = battle_sound_id_for_member_action(state->selector_00, mode);
            }
        }

        sound_effect_play(0, (s8)battle_state.count_70, (s8)value);
    }
}

/* --- 0x8003FD40: pick the sound id for a member action --- */

/*
 * Departure from the decomp: the member's battle object keeps its model reference in retail layout
 * (battle_object.h): the handle (+0x10) is a guest address of a host registry node
 * (battle_resource.h), whose name is at host +0x10 (retail +0x0C).
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Looks up member `value`'s battle task (battle_character_find_by_id_or_first) and the level in its model
 * name (battle_name_classify_six_pairs). Without a level, or for level 2 when battle_ma_model_find_first finds a
 * task, the id comes from battle_sound_id_from_command_table; otherwise from battle_action_sound_ids at an index from
 * the level and mode (0x18 for mode 4; level 2 has its own indices).
 */

int battle_sound_id_for_member_action(int value, int mode) {
    BattleSoundIdForMemberActionObject *object;
    int category;
    s8 category8;
    s16 index;

    object = battle_character_find_by_id_or_first((s8)value);
    category = battle_name_classify_six_pairs(((BattleResourceNode *)HOST(object->middle_24->ref.resource_node))->name_10);
    if ((s8)category >= 0) {
        if ((s8)category != 2) {
            if ((s8)mode == 4) {
                index = 0x18;
            } else {
                category8 = (s8)category;
                index = (s16)((s8)mode + category8 * 4);
            }
        } else if (battle_ma_model_find_first(&object) != 0) {
            return battle_sound_id_from_command_table(object, mode);
        } else {
            switch ((s8)mode) {
            default:
            case 0:
                index = 0x27;
                break;
            case 1:
                index = 0x27;
                break;
            case 2:
                index = 0x39;
                break;
            case 3:
                index = 0x28;
                break;
            case 4:
                index = 0x19;
                break;
            }
        }
        return battle_action_sound_ids[index];
    }

    return battle_sound_id_from_command_table(object, mode);
}

/* --- 0x8003FE54: pick the sound id for a member action from its model's command table --- */

/*
 * Departure from the decomp: the member's battle object keeps its model
 * reference in retail layout (battle_object.h): the handle (+0x10) is a guest
 * address of a host registry node (battle_resource.h), whose resource entry table
 * (retail +0x30) is at host +0x38. The table's 0x10-byte entries keep retail
 * layout, so an entry's payload (+0x0C) is a guest address.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Takes a default index by mode (0x21, 0x27, 0x39, 0x28, 0x19). Unless mode is 2,
 * finds the model's command 0x36/3 entry (battle_match_table_find) and takes the index from its
 * payload instead (+0x24, +0x28, +0x24 + 1 or +0x26 by mode). Returns
 * battle_action_sound_ids[index].
 */

int battle_sound_id_from_command_table(BattleSoundIdFromCommandTableObject *object, int mode) {
    BattleSoundIdFromCommandTableRecord *record;
    BattleSoundIdFromCommandTablePayload *payload;
    s8 mode8 = (s8)mode;
    s16 index;

    switch (mode8) {
    default:
    case 0:
        index = 0x21;
        break;
    case 1:
        index = 0x27;
        break;
    case 2:
        index = 0x39;
        break;
    case 3:
        index = 0x28;
        break;
    case 4:
        index = 0x19;
        break;
    }

    if ((s8)mode != 2 &&
        battle_match_table_find(((BattleResourceNode *)HOST(object->middle_24->ref.resource_node))->table_38,
                    0, 0, 0x36, 3, 1, &record) != 0) {
        payload = (BattleSoundIdFromCommandTablePayload *)HOST(record->payload);
        switch (mode8) {
        default:
        case 0:
        case 2:
            index = payload->value_24;
            break;
        case 1:
            index = payload->value_28;
            break;
        case 3:
            index = payload->value_24 + 1;
            break;
        case 4:
            index = payload->value_26;
            break;
        }
    }

    return battle_action_sound_ids[index];
}

/* --- 0x8003FF7C: map an id through a halfword table --- */

/*
 * battle_id_lookup_802de630: map an id through a halfword table.
 *
 * Game: returns battle_action_sound_ids[index].
 * In: the index (16-bit).
 * Out: the value.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
s16 battle_id_lookup_802de630(int index_wide) { s16 index = (s16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    return battle_action_sound_ids[index];
}

/* --- 0x8003FF94: load a randomly chosen STV sample bank synchronously --- */

/*
 * Load a randomly chosen STV sample bank synchronously: bank
 * battle_music_pick_category() + rand % 2, formatted as "STV%02d.SAMP" and then as
 * "/SOUND/%s", processed by sound_bank_load_and_wait.
 */
void battle_stv_load_random_bank_sync(void) {
    char path[32];
    char name[16];
    s32 base = battle_music_pick_category();

    fn_8025CB24(name, battle_stv_bank_format, (s16)(base + (game_rand() % 2)));
    fn_8025CB24(path, battle_stv_path_format, name);
    sound_bank_load_and_wait(path);
}

/* --- 0x80040010: map effect header flags to a render mode for battle_effect_draw_quad --- */

/*
 * Map effect header flags to a render mode for battle_effect_draw_quad:
 * 0x80 -> 1, 0x40 -> 2, 0x10 -> 3, else 0 (first match wins).
 */
int battle_effect_flags_to_render_mode(unsigned int flags) {
    if ((flags & 0x80) != 0) {
        return 1;
    }
    if ((flags & 0x40) != 0) {
        return 2;
    }
    if ((flags & 0x10) != 0) {
        return 3;
    }
    return 0;
}
