// The Tubeline Bridge's gimmick (zone 254, gimmick 11): two trains cross the bridge as 3D sounds, each moving along a
// motion curve and waiting a random time between crossings. The ROM embeds no name for this file, so its name is a
// guess. Archive 128 holds the bridge's data: each train's sound range and volume, its curve and its wait range
#include "types.h"
#include "constants/arc.h"
#include "field/camera/camera.h"
#include "field/field_sound_obj.h"
#include "field/gimmick/gimmick_tubeline_bridge.h"
#include "field/map/map.h"
#include "field/map/map_attribute.h"
#include "field/map/map_expansion_obj.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/g3d/g3d_system.h"
#include "gfl/gfl_random.h"
#include "gfl/heap/heap.h"
#include "nitro/fx.h"
#include "system/game/game_data.h"
#include "system/game/game_system.h"
#include "system/sound/interactive_sound/interactive_sound_3d_sound_system.h"
#include "system/sound/interactive_sound/interactive_sound_system.h"

#define GIMMICK_STATE_ID 11
#define TRAIN_COUNT 2

// A train's sound, from files 1 and 2 of archive 128
typedef struct {
    s32 range;
    s32 volume;
} TrainSoundParams;

// How long a train waits between crossings, from files 5 and 6 of archive 128
typedef struct {
    s32 min;
    s32 max;
} TrainWaitRange;

typedef struct {
    u16 heapId;
    InteractiveSound3DSoundSystem *soundSystem;
    FieldSoundEmitter *emitters[TRAIN_COUNT];
    s32 waits[TRAIN_COUNT];
    s32 waitMin[TRAIN_COUNT];
    s32 waitMax[TRAIN_COUNT];
} TubelineBridgeGimmickWork;

static void TubelineBridge_Init(TubelineBridgeGimmickWork *work, Field *field);
static void TubelineBridge_LoadWaitRanges(TubelineBridgeGimmickWork *work);
static void TubelineBridge_SaveFrames(TubelineBridgeGimmickWork *work, Field *field);
static void TubelineBridge_LoadFrames(TubelineBridgeGimmickWork *work, Field *field);
static void TubelineBridge_StartWait(TubelineBridgeGimmickWork *work, s32 train);
static void TubelineBridge_RestartTrain(TubelineBridgeGimmickWork *work, s32 train);

static const G3DSceneResourceSetup sResources[] = {
    { ARCID_TUBELINE_BRIDGE, 0, 0 },
};

static const G3DSceneActorSetup sActors[TRAIN_COUNT] = {
    { 0, 0, 0, 0, NULL, 0 },
    { 0, 0, 0, 0, NULL, 0 },
};

static G3DSceneSetup sSceneSetup = { sResources, NELEMS(sResources), sActors, NELEMS(sActors) };

void TubelineBridge_Setup(Field *field) {
    u16 heapId;
    TubelineBridgeGimmickWork *work;

    heapId = Field_GetHeapID(field);
    FieldExpObj_AddScene(Field_GetExpObjSystem(field), &sSceneSetup, 0);
    work = Field_AllocGimmickWorkBlock(field, 0, heapId, sizeof(TubelineBridgeGimmickWork));
    TubelineBridge_Init(work, field);
    TubelineBridge_LoadFrames(work, field);
    InteractiveSound3DSoundSystem_RequestChangeMasterVolume(work->soundSystem, 127);
}

void TubelineBridge_End(Field *field) {
    s32 i;
    TubelineBridgeGimmickWork *work;

    work = Field_GetGimmickWorkBlock(field, 0);
    InteractiveSound3DSoundSystem_RequestChangeMasterVolume(work->soundSystem, 0);
    TubelineBridge_SaveFrames(work, field);
    for (i = 0; i < TRAIN_COUNT; i++) {
        FieldSoundEmitter_Free(work->emitters[i]);
    }
    Field_DeleteGimmickWorkBlock(field, 0);
}

void TubelineBridge_Update(Field *field) {
    s32 i;
    TubelineBridgeGimmickWork *work;
    G3DCamera *camera;
    VecFx32 pos;
    VecFx32 target;

    work = Field_GetGimmickWorkBlock(field, 0);
    camera = FieldCamera_GetG3DCamera(Field_GetCameraSystem(field));
    GFL_G3DCameraGetLookatPosition(camera, &pos);
    GFL_G3DCameraGetLookatTarget(camera, &target);
    InteractiveSound3DSoundSystem_SetListener(work->soundSystem, &pos, &target);
    for (i = 0; i < TRAIN_COUNT; i++) {
        if (work->waits[i] > 0) {
            if (--work->waits[i] <= 0) {
                TubelineBridge_RestartTrain(work, i);
            }
        } else if (FieldSoundEmitter_StepTransRot(work->emitters[i], FX32_ONE)) {
            TubelineBridge_StartWait(work, i);
        }
    }
}

static void TubelineBridge_Init(TubelineBridgeGimmickWork *work, Field *field) {
    s32 i;
    u16 heapId;
    FieldExpObjSystem *system;
    TrainSoundParams *params;
    FieldSoundEmitter *emitter;

    heapId = Field_GetHeapID(field);
    system = Field_GetExpObjSystem(field);
    work->heapId = heapId;
    work->soundSystem = InteractiveSound_Get3DSoundSystem(GameSystem_GetInteractiveSound(Field_GetGameSystem(field)));

    params = GFL_ArcSystemReadHeapNew(ARCID_TUBELINE_BRIDGE, 1, heapId);
    emitter = FieldSoundEmitter_CreateAndSet(field, FieldExpObj_GetActorMatrixPtr(system, 0, 0), 8,
                                             params->range * FX32_ONE, params->volume);
    FieldSoundEmitter_BindMotionCurve(emitter, ARCID_TUBELINE_BRIDGE, 3, 10);
    work->emitters[0] = emitter;
    GFL_HeapFree(params);

    params = GFL_ArcSystemReadHeapNew(ARCID_TUBELINE_BRIDGE, 2, heapId);
    emitter = FieldSoundEmitter_CreateAndSet(field, FieldExpObj_GetActorMatrixPtr(system, 0, 1), 9,
                                             params->range * FX32_ONE, params->volume);
    FieldSoundEmitter_BindMotionCurve(emitter, ARCID_TUBELINE_BRIDGE, 4, 10);
    work->emitters[1] = emitter;
    GFL_HeapFree(params);

    for (i = 0; i < TRAIN_COUNT; i++) {
        work->waits[i] = 0;
    }
    TubelineBridge_LoadWaitRanges(work);
}

static void TubelineBridge_LoadWaitRanges(TubelineBridgeGimmickWork *work) {
    u32 fileIds[TRAIN_COUNT] = { 5, 6 };
    s32 i;
    TrainWaitRange *range;

    for (i = 0; i < TRAIN_COUNT; i++) {
        range = GFL_ArcSystemReadHeapNew(ARCID_TUBELINE_BRIDGE, fileIds[i], work->heapId);
        work->waitMin[i] = range->min;
        work->waitMax[i] = range->max;
        GFL_HeapFree(range);
    }
}

// The gimmick state keeps each train's frame on its curve while the zone is unloaded
static void TubelineBridge_SaveFrames(TubelineBridgeGimmickWork *work, Field *field) {
    s32 i;
    s32 *frames;

    frames = GimmickState_GetUserData(GameData_GetGimmickState(GSYS_GetGameData(Field_GetGameSystem(field))),
                                      GIMMICK_STATE_ID);
    for (i = 0; i < TRAIN_COUNT; i++) {
        frames[i] = FX_Whole(FieldSoundEmitter_GetAnimFrame(work->emitters[i]));
    }
}

static void TubelineBridge_LoadFrames(TubelineBridgeGimmickWork *work, Field *field) {
    s32 i;
    s32 *frames;

    frames = GimmickState_GetUserData(GameData_GetGimmickState(GSYS_GetGameData(Field_GetGameSystem(field))),
                                      GIMMICK_STATE_ID);
    for (i = 0; i < TRAIN_COUNT; i++) {
        FieldSoundEmitter_SetAnimFrame(work->emitters[i], frames[i] * FX32_ONE);
    }
}

static void TubelineBridge_StartWait(TubelineBridgeGimmickWork *work, s32 train) {
    work->waits[train] = work->waitMin[train] + GFL_RandomLCAlt(work->waitMax[train] - work->waitMin[train] + 1);
}

static void TubelineBridge_RestartTrain(TubelineBridgeGimmickWork *work, s32 train) {
    FieldSoundEmitter_SetAnimFrame(work->emitters[train], 0);
}
