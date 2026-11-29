// The ROM names this file fldeff_btrain.c.
// The Battle Subway's trains. The name is the ROM's own, from GFL_HeapAllocate's file argument. Function names from
// swan (https://github.com/ds-pokemon-hacking/swan, GPL-3.0)
#include "types.h"
#include "field/effect/effect.h"
#include "field/map/map.h"
#include "gfl/g3d/g3d_system.h"
#include "gfl/heap/heap.h"
#include "nitro/fx.h"

#define BTRAIN_COUNT 8
#define BTRAIN_ANIM_COUNT 4

typedef struct {
    FieldEffects *effects;
    G3DResource *mdlResource[BTRAIN_COUNT];
    G3DResource *animResource[BTRAIN_ANIM_COUNT];
    G3DModel *mdl[BTRAIN_COUNT];
} FieldEffectBTrain;

// What a train starts from
typedef struct {
    FieldEffectBTrain *effect;
    u32 trainIdx;
} BTrainTaskParams;

typedef struct {
    u8 unk0;
    u8 hidden;
    u8 animIdx;
    u8 animDone;
    FieldEffectBTrain *effect;
    u32 trainIdx;
    G3DActor *actor;
    G3DAnimation *anm[BTRAIN_ANIM_COUNT];
} BTrainTask;

static void FieldEffectBtrain_LoadResources(FieldEffectBTrain *effect, u32 trainIdx);
static void FieldEffectBtrain_FreeResources(FieldEffectBTrain *effect);
static void FieldEffectBtrain_Init(FieldEffectTask *task, void *work);
static void FieldEffectBtrain_Exit(FieldEffectTask *task, void *work);
static void FieldEffectBtrain_Update(FieldEffectTask *task, void *work);
static void FieldEffectBtrain_Draw(FieldEffectTask *task, void *work);

static const u16 BTRAIN_ANIM_DATIDS[BTRAIN_ANIM_COUNT] = { 0x80, 0x81, 0x82, 0x83 };

static const u16 BATTLE_SUBWAY_TRAIN_EFFECT_DATIDS[BTRAIN_COUNT] = { 0x55, 0x56, 0x57, 0x58, 0x59, 0x5a, 0x5b, 0x5c };

static const FieldEffectTaskVTable BTRAIN_TASK_VTABLE = {
    sizeof(BTrainTask),       FieldEffectBtrain_Init, FieldEffectBtrain_Exit,
    FieldEffectBtrain_Update, FieldEffectBtrain_Draw,
};

static const SRTMatrix BTRAIN_SRT = { { 0, 0, 0 }, { FX32_ONE, FX32_ONE, FX32_ONE } };

void *FieldEffect_BTrain_Create(FieldEffects *effects, HeapID heapId) {
    FieldEffectBTrain *effect = GFL_HeapAllocate(heapId, sizeof(FieldEffectBTrain), TRUE, "fldeff_btrain.c", 95);

    effect->effects = effects;
    return effect;
}

void FieldEffect_BTrain_Free(FieldEffects *effects, void *data) {
    FieldEffectBtrain_FreeResources(data);
    GFL_HeapFree(data);
}

static void FieldEffectBtrain_LoadResources(FieldEffectBTrain *effect, u32 trainIdx) {
    ArcTool *arc = FieldEffects_GetArc(effect->effects);
    const u16 *trainIds = BATTLE_SUBWAY_TRAIN_EFFECT_DATIDS;
    const u16 *animIds;
    int i;

    if (effect->mdlResource[trainIdx] == NULL) {
        effect->mdlResource[trainIdx] = GFL_G3DSystemReadArcToolResource(arc, trainIds[trainIdx]);
        GFL_G3DResourceUploadTexData(effect->mdlResource[trainIdx]);
        effect->mdl[trainIdx] = GFL_G3DMdlCreate(effect->mdlResource[trainIdx], 0, effect->mdlResource[trainIdx]);
    }
    animIds = BTRAIN_ANIM_DATIDS;
    for (i = 0; i < BTRAIN_ANIM_COUNT; i++, animIds++) {
        if (effect->animResource[i] == NULL) {
            effect->animResource[i] = GFL_G3DSystemReadArcToolResource(arc, *animIds);
        }
    }
}

static void FieldEffectBtrain_FreeResources(FieldEffectBTrain *effect) {
    int i;

    for (i = 0; i < BTRAIN_COUNT; i++) {
        if (effect->mdlResource[i] != NULL) {
            GFL_G3DMdlFree(effect->mdl[i]);
            GFL_G3DResourceFreeTexData(effect->mdlResource[i]);
            GFL_G3DResourceFree(effect->mdlResource[i]);
        }
    }
    for (i = 0; i < BTRAIN_ANIM_COUNT; i++) {
        if (effect->animResource[i] != NULL) {
            GFL_G3DResourceFree(effect->animResource[i]);
        }
    }
}

// A train of the given kind, which starts at pos
FieldEffectTask *FieldEffectBtrain_Start(FieldEffects *effects, u32 trainIdx, const VecFx32 *pos) {
    BTrainTaskParams params;

    params.effect = FieldEffects_GetHandleData(effects, FIELD_EFFECT_BTRAIN);
    params.trainIdx = trainIdx;
    FieldEffectBtrain_LoadResources(params.effect, trainIdx);
    return FieldEffects_TCBCreate(effects, &BTRAIN_TASK_VTABLE, pos, 0, &params, 0);
}

// Plays the animation animIdx from its start
void FieldEffectBtrain_SetAnim(FieldEffectTask *task, u16 animIdx) {
    if (task != NULL) {
        int i;
        BTrainTask *trainTask = FieldEffects_GetObjectWork(task);

        for (i = 0; i < BTRAIN_ANIM_COUNT; i++) {
            GFL_G3DActorResetAnimFrame(trainTask->actor, i);
            if (i == animIdx) {
                GFL_G3DActorBindAnim(trainTask->actor, i);
            } else {
                GFL_G3DActorUnbindAnim(trainTask->actor, i);
            }
        }
        trainTask->animIdx = animIdx;
        trainTask->animDone = FALSE;
    }
}

void FieldEffectBtrain_SetHidden(FieldEffectTask *task, u16 hidden) {
    if (task != NULL) {
        BTrainTask *trainTask = FieldEffects_GetObjectWork(task);

        trainTask->hidden = hidden;
    }
}

static void FieldEffectBtrain_Init(FieldEffectTask *task, void *work) {
    BTrainTask *trainTask = work;
    BTrainTaskParams *params = FieldEffects_GetObjectParam(task);
    FieldEffectBTrain *effect = params->effect;
    u32 trainIdx = params->trainIdx;
    int i;
    int j;

    trainTask->effect = effect;
    trainTask->trainIdx = trainIdx;
    for (i = 0; i < BTRAIN_ANIM_COUNT; i++) {
        trainTask->anm[i] = GFL_G3DAnimCreate(effect->mdl[trainIdx], effect->animResource[i], 0);
    }
    trainTask->animIdx = BTRAIN_ANIM_COUNT;
    trainTask->actor = GFL_G3DActorCreate(effect->mdl[trainIdx], trainTask->anm, BTRAIN_ANIM_COUNT);
    for (j = 0; j < BTRAIN_ANIM_COUNT; j++) {
        GFL_G3DActorUnbindAnim(trainTask->actor, j);
    }
}

static void FieldEffectBtrain_Exit(FieldEffectTask *task, void *work) {
    BTrainTask *trainTask = work;
    int i;

    GFL_G3DActorFree(trainTask->actor);
    for (i = 0; i < BTRAIN_ANIM_COUNT; i++) {
        GFL_G3DAnimFree(trainTask->anm[i]);
    }
}

static void FieldEffectBtrain_Update(FieldEffectTask *task, void *work) {
    BTrainTask *trainTask = work;

    if (trainTask->animIdx != BTRAIN_ANIM_COUNT) {
        trainTask->animDone = FALSE;
        if (!GFL_G3DActorStepAnimFrame(trainTask->actor, trainTask->animIdx, FX32_ONE)) {
            trainTask->animDone = TRUE;
        }
    }
}

static void FieldEffectBtrain_Draw(FieldEffectTask *task, void *work) {
    BTrainTask *trainTask = work;
    SRTMatrix srt;

    if (trainTask->hidden == 0) {
        srt = BTRAIN_SRT;
        MTX_Identity33_(&srt.rotation);
        FieldEffects_GetObjectPosition(task, &srt.translation);
        GFL_G3DSystemDrawObjBBoxCull(trainTask->actor, &srt);
    }
}
