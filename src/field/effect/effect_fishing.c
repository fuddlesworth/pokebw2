// The ROM names this file fldeff_fishing.c.
// The ripples where the fishing line meets the water. The name is the ROM's own, from GFL_HeapAllocate's file
// argument. Function names from swan (https://github.com/ds-pokemon-hacking/swan, GPL-3.0)
#include "types.h"
#include "field/effect/effect.h"
#include "gfl/g3d/g3d_system.h"
#include "gfl/heap/heap.h"
#include "nitro/fx.h"

typedef struct {
    FieldEffects *effects;
    G3DResource *mdlResource;
    G3DResource *animResource;
    G3DActor *actor;
    G3DAnimation *anm;
    G3DModel *mdl;
} FieldEffectFishing;

// What the ripples start from
typedef struct {
    FieldEffectFishing *effect;
    VecFx32 pos;
} FishingTaskParams;

typedef struct {
    FieldEffectFishing *effect;
    // How fast the ripples play, once set
    u16 speed;
    u16 speedSet;
} FishingTask;

static void FieldEffectFishing_LoadResources(FieldEffectFishing *effect);
static void FieldEffectFishing_FreeResources(FieldEffectFishing *effect);
static void FieldEffectFishing_Init(FieldEffectTask *task, void *work);
static void FieldEffectFishing_Exit(FieldEffectTask *task, void *work);
static void FieldEffectFishing_Update(FieldEffectTask *task, void *work);
static void FieldEffectFishing_Draw(FieldEffectTask *task, void *work);

// clang-format off
static const FieldEffectTaskVTable FISHING_TASK_VTABLE = {
    sizeof(FishingTask),
    FieldEffectFishing_Init,
    FieldEffectFishing_Exit,
    FieldEffectFishing_Update,
    FieldEffectFishing_Draw,
};

// clang-format on

static u16 FISHING_ANIM_ID = 107;

void *FieldEffectFishing_Create(FieldEffects *effects, HeapID heapId) {
    FieldEffectFishing *effect = GFL_HeapAllocate(heapId, sizeof(FieldEffectFishing), TRUE, "fldeff_fishing.c", 96);

    effect->effects = effects;
    FieldEffectFishing_LoadResources(effect);
    return effect;
}

void FieldEffectFishing_Delete(FieldEffects *effects, void *data) {
    FieldEffectFishing_FreeResources(data);
    GFL_HeapFree(data);
}

static void FieldEffectFishing_LoadResources(FieldEffectFishing *effect) {
    ArcTool *arc = FieldEffects_GetArc(effect->effects);

    effect->mdlResource = GFL_G3DSystemReadArcToolResource(arc, 84);
    GFL_G3DResourceUploadTexData(effect->mdlResource);
    effect->animResource = GFL_G3DSystemReadArcToolResource(arc, FISHING_ANIM_ID);
    effect->mdl = GFL_G3DMdlCreate(effect->mdlResource, 0, effect->mdlResource);
    effect->anm = GFL_G3DAnimCreate(effect->mdl, effect->animResource, 0);
    effect->actor = GFL_G3DActorCreate(effect->mdl, &effect->anm, 1);
    GFL_G3DActorBindAnim(effect->actor, 0);
}

static void FieldEffectFishing_FreeResources(FieldEffectFishing *effect) {
    GFL_G3DActorFree(effect->actor);
    GFL_G3DAnimFree(effect->anm);
    GFL_G3DMdlFree(effect->mdl);
    GFL_G3DResourceFree(effect->animResource);
    GFL_G3DResourceFreeTexData(effect->mdlResource);
    GFL_G3DResourceFree(effect->mdlResource);
}

// Ripples at the end of the line, cast in dir from pos, a little further away when the water is lower
FieldEffectTask *FieldEffectFishing_Start(FieldEffects *effects, const VecFx32 *pos, u32 dir, u32 sameHeight) {
    u8 zOffsets[2][4] = { { 0, 0, 0, 0 }, { 0, 0, 3, 3 } };
    FishingTaskParams params;

    params.effect = FieldEffects_GetHandleData(effects, FIELD_EFFECT_FISHING);
    params.pos = *pos;
    params.pos.z += FX32_CONST(zOffsets[sameHeight][dir]);
    return FieldEffects_TCBCreate(effects, &FISHING_TASK_VTABLE, NULL, 0, &params, 0);
}

void FieldEffectFishing_SetAnimSpeed(FieldEffectTask *task, u16 speed) {
    if (task != NULL) {
        FishingTask *fishingTask = FieldEffects_GetObjectWork(task);

        fishingTask->speedSet = TRUE;
        fishingTask->speed = speed;
    }
}

static void FieldEffectFishing_Init(FieldEffectTask *task, void *work) {
    FishingTask *fishingTask = work;
    FishingTaskParams *params = FieldEffects_GetObjectParam(task);

    fishingTask->effect = params->effect;
    FieldEffects_SetObjectPosition(task, &params->pos);
}

static void FieldEffectFishing_Exit(FieldEffectTask *task, void *work) {
}

static void FieldEffectFishing_Update(FieldEffectTask *task, void *work) {
    FishingTask *fishingTask = work;
    FieldEffectFishing *effect = fishingTask->effect;

    GFL_G3DActorStepAnimFrameLoop(effect->actor, 0, FX32_CONST(fishingTask->speed * 2 + 1));
}

static void FieldEffectFishing_Draw(FieldEffectTask *task, void *work) {
    FishingTask *fishingTask = work;
    FieldEffectFishing *effect = fishingTask->effect;
    SRTMatrix srt = { { 0, 0, 0 }, { FX32_ONE, FX32_ONE, FX32_ONE } };

    MTX_Identity33_(&srt.rotation);
    FieldEffects_GetObjectPosition(task, &srt.translation);
    GFL_G3DSystemDrawObjBBoxCull(effect->actor, &srt);
}
