// The ROM names this file fldeff_splash.c.
// The splash around an actor wading through water: field effect FIELD_EFFECT_SPLASH. The name is the ROM's own, from
// GFL_HeapAllocate's file argument.
#include "types.h"
#include "field/actor/actor.h"
#include "field/actor/actor_field_g3d_obj.h"
#include "field/effect/effect.h"
#include "gfl/g3d/g3d_system.h"
#include "gfl/heap/heap.h"
#include "nitro/fx.h"

typedef struct {
    FieldEffects *effects;
    u16 resourceGroup;
    u16 obj;
} FieldEffectSplash;

// What a splash starts from
typedef struct {
    FieldEffectSplash *splash;
    FieldActor *actor;
} SplashTaskParams;

typedef struct {
    FieldEffectSplash *splash;
    FieldActor *actor;
    FieldActorIdentity identity;
    u16 unkE;
    u16 obj;
} SplashTask;

static void FieldEffectSplash_LoadModel(FieldEffectSplash *splash);
static void FieldEffectSplash_UnloadModel(FieldEffectSplash *splash);
static void FieldEffectSplash_InitModelObj(FieldEffectTask *task, void *work);
static void FieldEffectSplash_ExitModelObj(FieldEffectTask *task, void *work);
static void FieldEffectSplash_UpdateModelObj(FieldEffectTask *task, void *work);
static void FieldEffectSplash_DrawModelObj(FieldEffectTask *task, void *work);

static const FieldEffectTaskVTable SPLASH_TASK_VTABLE = {
    sizeof(SplashTask),
    FieldEffectSplash_InitModelObj,
    FieldEffectSplash_ExitModelObj,
    FieldEffectSplash_UpdateModelObj,
    FieldEffectSplash_DrawModelObj,
};

void *FieldEffectSplash_CreateModelResource(FieldEffects *effects, HeapID heapId) {
    FieldEffectSplash *splash = GFL_HeapAllocate(heapId, sizeof(FieldEffectSplash), TRUE, "fldeff_splash.c", 91);

    splash->effects = effects;
    FieldEffectSplash_LoadModel(splash);
    return splash;
}

void FieldEffectSplash_DeleteModelResource(FieldEffects *effects, void *data) {
    FieldEffectSplash_UnloadModel(data);
    GFL_HeapFree(data);
}

static void FieldEffectSplash_LoadModel(FieldEffectSplash *splash) {
    FieldG3DObjResourceRequest request;
    FieldG3DObjSystem *objSystem = FieldEffects_GetFieldMapData(splash->effects);
    ArcTool *arc = FieldEffects_GetArc(splash->effects);

    FieldG3DObjResourceRequest_Clear(&request);
    FieldG3DObjResourceRequest_SetModel(&request, arc, 95);
    FieldG3DObjResourceRequest_SetAnimArc(&request, arc);
    FieldG3DObjResourceRequest_AddAnim(&request, 110);
    splash->resourceGroup = FieldG3DObjSystem_AddResourceGroup(objSystem, &request, FALSE);
    splash->obj = FieldG3DObjSystem_AddObj(objSystem, splash->resourceGroup, 0, NULL);
    FieldG3DObjSystem_SetObjectManualDraw(objSystem, splash->obj, TRUE);
}

static void FieldEffectSplash_UnloadModel(FieldEffectSplash *splash) {
    FieldG3DObjSystem *objSystem = FieldEffects_GetFieldMapData(splash->effects);

    FieldG3DObjSystem_FreeObj(objSystem, splash->obj);
    FieldG3DObjSystem_FreeResourceGroup(objSystem, splash->resourceGroup);
}

void FieldEffectSplash_AddModel(FieldEffects *effects, FieldActor *actor) {
    SplashTaskParams params;

    params.splash = FieldEffects_GetHandleData(effects, FIELD_EFFECT_SPLASH);
    params.actor = actor;
    FieldEffects_TCBCreate(effects, &SPLASH_TASK_VTABLE, NULL, 0, &params, 0);
}

static void FieldEffectSplash_InitModelObj(FieldEffectTask *task, void *work) {
    SplashTask *splashTask = work;
    SplashTaskParams *params = FieldEffects_GetObjectParam(task);
    VecFx32 pos;

    *(SplashTaskParams *)splashTask = *params;
    FieldActor_GetIdentity(splashTask->actor, &splashTask->identity);
    CopyActorWPosition(splashTask->actor, &pos);
    pos.z += FX32_CONST(8);
    FieldEffects_SetObjectPosition(task, &pos);
    splashTask->obj = splashTask->splash->obj;
}

static void FieldEffectSplash_ExitModelObj(FieldEffectTask *task, void *work) {
}

static void FieldEffectSplash_UpdateModelObj(FieldEffectTask *task, void *work) {
    SplashTask *splashTask = work;
    FieldG3DObjSystem *objSystem;
    u16 obj;
    VecFx32 pos;

    if (FieldActor_CheckIdentity(splashTask->actor, &splashTask->identity) == FALSE) {
        FieldEffects_DeleteObject(task);
        return;
    }
    if (FieldActor_IsSplashed(splashTask->actor) == FALSE) {
        FieldEffects_DeleteObject(task);
        return;
    }
    obj = splashTask->obj;
    objSystem = FieldEffects_GetFieldMapData(splashTask->splash->effects);
    FieldG3DObjSystem_GetObjTransform(objSystem, obj);
    if (FieldG3DObjSystem_GetObjectRedrawFlag(objSystem, obj) == FALSE) {
        FieldG3DObjSystem_StepObjAnimLoop(objSystem, obj, FX32_ONE);
        FieldG3DObjSystem_SetObjectRedrawFlag(objSystem, obj, TRUE);
    }
    CopyActorWPosition(splashTask->actor, &pos);
    pos.z += FX32_CONST(8);
    FieldEffects_SetObjectPosition(task, &pos);
}

static void FieldEffectSplash_DrawModelObj(FieldEffectTask *task, void *work) {
    SplashTask *splashTask = work;
    u16 obj = splashTask->obj;
    FieldG3DObjSystem *objSystem = FieldEffects_GetFieldMapData(splashTask->splash->effects);
    SRTMatrix *transform = FieldG3DObjSystem_GetObjTransform(objSystem, obj);
    VecFx32 pos;

    FieldEffects_GetObjectPosition(task, &pos);
    transform->translation = pos;
    FieldG3DObjSystem_DrawObj(objSystem, obj);
}
