// The puff of dust where a field actor lands or steps. The ROM names it fldeff_kemuri.c, by GFL_HeapAllocate's file
// argument ("kemuri" is smoke). Function names from swan (https://github.com/ds-pokemon-hacking/swan, GPL-3.0)
#include "types.h"
#include "field/actor/actor.h"
#include "field/actor/actor_field_g3d_obj.h"
#include "field/effect/effect.h"
#include "gfl/heap/heap.h"
#include "nitro/fx.h"

typedef struct {
    FieldEffects *effects;
    u16 resourceGroup;
} FieldEffectSmoke;

// What a puff starts from
typedef struct {
    FieldEffectSmoke *smoke;
    VecFx32 pos;
} SmokeTaskParams;

typedef struct {
    FieldEffectSmoke *smoke;
    FieldG3DObjSystem *objSystem;
    u16 objIdx;
} SmokeTask;

static void FieldEffectDust_LoadResource(FieldEffectSmoke *smoke);
static void FieldEffectDust_FreeResource(FieldEffectSmoke *smoke);
static void FieldEffectDust_Init(FieldEffectTask *task, void *work);
static void FieldEffectDust_Exit(FieldEffectTask *task, void *work);
static void FieldEffectDust_Update(FieldEffectTask *task, void *work);
static void FieldEffectDust_Draw(FieldEffectTask *task, void *work);

// clang-format off
static const FieldEffectTaskVTable SMOKE_TASK_VTABLE = {
    sizeof(SmokeTask),
    FieldEffectDust_Init,
    FieldEffectDust_Exit,
    FieldEffectDust_Update,
    FieldEffectDust_Draw,
};

// clang-format on

void *playSmokeEffect(FieldEffects *effects, HeapID heapId) {
    FieldEffectSmoke *smoke = GFL_HeapAllocate(heapId, sizeof(FieldEffectSmoke), TRUE, "fldeff_kemuri.c", 82);

    smoke->effects = effects;
    FieldEffectDust_LoadResource(smoke);
    return smoke;
}

void freeSmokeEffect(FieldEffects *effects, void *data) {
    FieldEffectDust_FreeResource(data);
    GFL_HeapFree(data);
}

static void FieldEffectDust_LoadResource(FieldEffectSmoke *smoke) {
    FieldG3DObjResourceRequest request;
    FieldG3DObjSystem *objSystem = FieldEffects_GetFieldMapData(smoke->effects);
    ArcTool *arc = FieldEffects_GetArc(smoke->effects);

    FieldG3DObjResourceRequest_Clear(&request);
    FieldG3DObjResourceRequest_SetModel(&request, arc, 48);
    FieldG3DObjResourceRequest_SetAnimArc(&request, arc);
    FieldG3DObjResourceRequest_AddAnim(&request, 100);
    smoke->resourceGroup = FieldG3DObjSystem_AddResourceGroup(objSystem, &request, FALSE);
}

static void FieldEffectDust_FreeResource(FieldEffectSmoke *smoke) {
    FieldG3DObjSystem_FreeResourceGroup(FieldEffects_GetFieldMapData(smoke->effects), smoke->resourceGroup);
}

// A puff of dust under the actor
void FieldEffectDust_Start(FieldActor *actor, FieldEffects *effects) {
    VecFx32 pos;
    SmokeTaskParams params;

    CopyActorWPosition(actor, &pos);
    pos.y += FX32_ONE;
    pos.z += FX32_CONST(6);
    params.smoke = FieldEffects_GetHandleData(effects, FIELD_EFFECT_DUST);
    params.pos = pos;
    FieldEffects_TCBCreate(effects, &SMOKE_TASK_VTABLE, NULL, 0, &params, 0);
}

// A puff of dust in front of the actor
void FieldEffectDust_StartFacing(FieldActor *actor, FieldEffects *effects) {
    VecFx32 pos;
    SmokeTaskParams params;
    u16 angle = FieldActorSystem_GetCameraAngle(GetActorMModelSystem(actor));

    CopyActorWPosition(actor, &pos);
    pos.y += FX32_ONE;
    pos.z += FX_Mul(FX_CosIdx(angle), FX32_CONST(6));
    pos.x += FX_Mul(FX_SinIdx(angle), FX32_CONST(6));
    params.smoke = FieldEffects_GetHandleData(effects, FIELD_EFFECT_DUST);
    params.pos = pos;
    FieldEffects_TCBCreate(effects, &SMOKE_TASK_VTABLE, NULL, 0, &params, 0);
}

static void FieldEffectDust_Init(FieldEffectTask *task, void *work) {
    SmokeTask *smokeTask = work;
    SmokeTaskParams *params = FieldEffects_GetObjectParam(task);

    smokeTask->smoke = params->smoke;
    smokeTask->objSystem = FieldEffects_GetFieldMapData(smokeTask->smoke->effects);
    FieldEffects_SetObjectPosition(task, &params->pos);
    smokeTask->objIdx =
        FieldG3DObjSystem_AddObj(smokeTask->objSystem, smokeTask->smoke->resourceGroup, 0, &params->pos);
}

static void FieldEffectDust_Exit(FieldEffectTask *task, void *work) {
    SmokeTask *smokeTask = work;

    FieldG3DObjSystem_FreeObj(smokeTask->objSystem, smokeTask->objIdx);
}

// End when the animation does
static void FieldEffectDust_Update(FieldEffectTask *task, void *work) {
    SmokeTask *smokeTask = work;

    if (!FieldG3DObjSystem_StepObjAnim(smokeTask->objSystem, smokeTask->objIdx, FX32_ONE)) {
        FieldEffects_DeleteObject(task);
    }
}

static void FieldEffectDust_Draw(FieldEffectTask *task, void *work) {
}
