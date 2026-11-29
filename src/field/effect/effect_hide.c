// The ROM names this file fldeff_hide.c.
// The objects an actor hides in or behind. The name is the ROM's own, from GFL_HeapAllocate's file argument. Function
// names from swan (https://github.com/ds-pokemon-hacking/swan, GPL-3.0)
// Additional helper and table names are our descriptive guesses.
#include "types.h"
#include "constants/sound.h"
#include "field/actor/actor.h"
#include "field/actor/actor_field_g3d_obj.h"
#include "field/effect/effect.h"
#include "field/map/map.h"
#include "gfl/heap/heap.h"
#include "nitro/fx.h"
#include "system/sound/sound_system.h"

#define HIDE_KIND_COUNT 3

typedef struct {
    u16 resourceGroup[HIDE_KIND_COUNT];
    u16 pad;
    FieldEffects *effects;
    u16 objIdx[HIDE_KIND_COUNT];
} FieldEffectHide;

// What a hiding object starts from
typedef struct {
    FieldEffectHide *effect;
    FieldG3DObjSystem *objSystem;
    FieldActor *actor;
    u32 kind;
} HideTaskParams;

typedef struct {
    HideTaskParams params;
    FieldActorIdentity identity;
    u16 pad;
    u16 objIdx;
    u16 soundPlayed;
    u16 animDone;
    fx32 animFrame;
} HideTask;

typedef struct {
    u16 modelId;
    u16 animId;
} HideResourceIds;

static void Hide_LoadObjects(FieldEffectHide *effect);
static void Hide_FreeObjects(FieldEffectHide *effect);
static void HideTask_Init(FieldEffectTask *task, void *work);
static void HideTask_Exit(FieldEffectTask *task, void *work);
static void HideTask_UpdatePosition(FieldEffectTask *task, void *work);
static void HideTask_Draw(FieldEffectTask *task, void *work);

static const u32 HIDE_SE_IDS[HIDE_KIND_COUNT] = { SEQ_SE_TB_START, SEQ_SE_FLD_149, SEQ_SE_OCHIBA_01 };

static const HideResourceIds HIDE_RESOURCE_IDS[HIDE_KIND_COUNT] = { { 0x5e, 0x6d }, { 0x5d, 0x6c }, { 0x62, 0x86 } };

static const FieldEffectTaskVTable HIDE_TASK_VTABLE = {
    sizeof(HideTask), HideTask_Init, HideTask_Exit, HideTask_UpdatePosition, HideTask_Draw,
};

void *Hide_CreateResources(FieldEffects *effects, HeapID heapId) {
    FieldEffectHide *effect = GFL_HeapAllocate(heapId, sizeof(FieldEffectHide), TRUE, "fldeff_hide.c", 107);

    effect->effects = effects;
    Hide_LoadObjects(effect);
    return effect;
}

void Hide_DeleteResources(FieldEffects *effects, void *data) {
    Hide_FreeObjects(data);
    GFL_HeapFree(data);
}

static void Hide_LoadObjects(FieldEffectHide *effect) {
    FieldG3DObjResourceRequest request;
    int i = 0;
    const HideResourceIds *ids = HIDE_RESOURCE_IDS;
    ArcTool *arc = FieldEffects_GetArc(effect->effects);
    FieldG3DObjSystem *objSystem = FieldEffects_GetFieldMapData(effect->effects);

    for (; i < HIDE_KIND_COUNT; i++, ids++) {
        FieldG3DObjResourceRequest_Clear(&request);
        FieldG3DObjResourceRequest_SetModel(&request, arc, ids->modelId);
        FieldG3DObjResourceRequest_SetAnimArc(&request, arc);
        FieldG3DObjResourceRequest_AddAnim(&request, ids->animId);
        effect->resourceGroup[i] = FieldG3DObjSystem_AddResourceGroup(objSystem, &request, FALSE);
        effect->objIdx[i] = FieldG3DObjSystem_AddObj(objSystem, effect->resourceGroup[i], 0, NULL);
        FieldG3DObjSystem_SetObjectManualDraw(objSystem, effect->objIdx[i], TRUE);
    }
}

static void Hide_FreeObjects(FieldEffectHide *effect) {
    int i = 0;
    FieldG3DObjSystem *objSystem = FieldEffects_GetFieldMapData(effect->effects);

    for (; i < HIDE_KIND_COUNT; i++) {
        FieldG3DObjSystem_FreeObj(objSystem, effect->objIdx[i]);
        FieldG3DObjSystem_FreeResourceGroup(objSystem, effect->resourceGroup[i]);
    }
}

// A hiding object of the given kind for the actor
FieldEffectTask *HideTask_Start(FieldEffects *effects, FieldActor *actor, u32 kind) {
    HideTaskParams params;

    params.effect = FieldEffects_GetHandleData(effects, FIELD_EFFECT_HIDE);
    params.objSystem = FieldEffects_GetFieldMapData(effects);
    params.actor = actor;
    params.kind = kind;
    return FieldEffects_TCBCreate(effects, &HIDE_TASK_VTABLE, NULL, 0, &params, 0);
}

// Starts the object's animation and its sound
void HideTask_RequestEnd(FieldEffectTask *task) {
    if (task != NULL) {
        HideTask *hideTask = FieldEffects_GetObjectWork(task);

        hideTask->soundPlayed = TRUE;
        GFL_SoundSEPlay(HIDE_SE_IDS[hideTask->params.kind]);
    }
}

// Whether the object's animation has ended
u16 HideTask_IsFinished(FieldEffectTask *task) {
    if (task != NULL) {
        HideTask *hideTask = FieldEffects_GetObjectWork(task);

        return hideTask->animDone;
    }
    return TRUE;
}

static void HideTask_Init(FieldEffectTask *task, void *work) {
    HideTask *hideTask = work;
    HideTaskParams *params = FieldEffects_GetObjectParam(task);

    hideTask->params = *params;
    FieldActor_GetIdentity(hideTask->params.actor, &hideTask->identity);
    hideTask->objIdx = hideTask->params.effect->objIdx[hideTask->params.kind];
}

static void HideTask_Exit(FieldEffectTask *task, void *work) {
    HideTask *hideTask = work;

    if (FieldActor_CheckIdentity(hideTask->params.actor, &hideTask->identity) == TRUE) {
        FieldActorMove_SetHideEffect(hideTask->params.actor, NULL);
    }
}

static void HideTask_UpdatePosition(FieldEffectTask *task, void *work) {
    HideTask *hideTask = work;
    VecFx32 pos;
    fx32 height;

    if (FieldActor_CheckIdentity(hideTask->params.actor, &hideTask->identity) == FALSE) {
        FieldEffects_DeleteObject(task);
        return;
    }
    CopyActorWPosition(hideTask->params.actor, &pos);
    if (GetHeightFromMap(hideTask->params.actor, &pos, &height) == TRUE) {
        pos.y = height;
    }
    FieldEffects_SetObjectPosition(task, &pos);
}

static void HideTask_Draw(FieldEffectTask *task, void *work) {
    HideTask *hideTask = work;
    VecFx32 pos;

    if (hideTask->soundPlayed == TRUE && hideTask->animDone == FALSE) {
        FieldG3DObjSystem_SetAnimFrame(hideTask->params.objSystem, hideTask->objIdx, 0, hideTask->animFrame);
        if (!FieldG3DObjSystem_StepObjAnim(hideTask->params.objSystem, hideTask->objIdx, FX32_ONE)) {
            hideTask->animDone = TRUE;
        }
        hideTask->animFrame = FieldG3DObjSystem_GetAnimFrame(hideTask->params.objSystem, hideTask->objIdx, 0);
    } else {
        FieldG3DObjSystem_SetAnimFrame(hideTask->params.objSystem, hideTask->objIdx, 0, hideTask->animFrame);
    }
    FieldEffects_GetObjectPosition(task, &pos);
    FieldG3DObjSystem_SetObjPosition(hideTask->params.objSystem, hideTask->objIdx, &pos);
    FieldG3DObjSystem_DrawObj(hideTask->params.objSystem, hideTask->objIdx);
}
