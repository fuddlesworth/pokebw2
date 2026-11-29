// The sparkles of the Join Avenue's festival: one model drawn at up to eight places. The ROM names it
// fldeff_fes_kira.c, by GFL_HeapAllocate's file argument ("kira" is sparkle). Function names from swan
// (https://github.com/ds-pokemon-hacking/swan, GPL-3.0)
#include "types.h"
#include "entralink/funfest_mission/funfest_mission_sparkle.h"
#include "field/effect/effect.h"
#include "field/map/map.h"
#include "gfl/g3d/g3d_system.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "nitro/fx.h"

// The model and animations of the sparkle
typedef struct {
    u8 animCount;
    u16 mdlId;
    u16 animIds[4];
} FunfestSparkleSpec;

typedef struct {
    G3DActor *actor;
    G3DAnimation *anms[4];
    G3DModel *mdl;
} FunfestSparkleObj;

typedef struct {
    FieldEffects *effects;
    G3DResource *mdlResource;
    G3DResource *animResource[4];
    FunfestSparkleObj obj;
    FunfestSparkleSpec spec;
} FieldEffectFunfestSparkle;

// What the sparkles start from
typedef struct {
    FieldEffectFunfestSparkle *effect;
    MMSystem *actorSystem;
    u32 unk08;
} FunfestSparkleTaskParams;

typedef struct {
    VecFx32 pos;
    u16 active;
    u16 value;
} FunfestSparkle;

typedef struct {
    FunfestSparkleTaskParams params;
    FunfestSparkle sparkles[FUNFEST_SPARKLE_MAX];
} FunfestSparkleTask;

static FieldEffectFunfestSparkle *FieldEffectFunfestSparkle_CreateCore(FieldEffects *effects, HeapID heapId);
static void FieldEffectFunfestSparkle_LoadSpec(FieldEffectFunfestSparkle *effect);
static void FunfestSparkleObj_Create(FunfestSparkleObj *obj, FieldEffectFunfestSparkle *effect);
static void FunfestSparkleObj_Free(FunfestSparkleObj *obj, FieldEffectFunfestSparkle *effect);
static void FieldEffectFunfestSparkle_LoadModel(FieldEffectFunfestSparkle *effect, const FunfestSparkleSpec *spec,
                                                ArcTool *arc);
static void FieldEffectFunfestSparkle_FreeResources(FieldEffectFunfestSparkle *effect);
static void FieldEffectFunfestSparkle_Init(FieldEffectTask *task, void *work);
static void FieldEffectFunfestSparkle_Exit(FieldEffectTask *task, void *work);
static void FieldEffectFunfestSparkle_Update(FieldEffectTask *task, void *work);
static void FieldEffectFunfestSparkle_Draw(FieldEffectTask *task, void *work);

// clang-format off
static const FieldEffectTaskVTable FUNFEST_SPARKLE_TASK_VTABLE = {
    sizeof(FunfestSparkleTask),
    FieldEffectFunfestSparkle_Init,
    FieldEffectFunfestSparkle_Exit,
    FieldEffectFunfestSparkle_Update,
    FieldEffectFunfestSparkle_Draw,
};

// clang-format on

static FunfestSparkleSpec FUNFEST_SPARKLE_SPEC = { 1, 99, { 158, 0, 0, 0 } };

void *FieldEffectFunfestSparkle_Create(FieldEffects *effects, HeapID heapId) {
    return FieldEffectFunfestSparkle_CreateCore(effects, heapId);
}

void FieldEffectFunfestSparkle_Delete(FieldEffects *effects, void *data) {
    FieldEffectFunfestSparkle_FreeResources(data);
    GFL_HeapFree(data);
}

static FieldEffectFunfestSparkle *FieldEffectFunfestSparkle_CreateCore(FieldEffects *effects, HeapID heapId) {
    FieldEffectFunfestSparkle *effect =
        GFL_HeapAllocate(heapId, sizeof(FieldEffectFunfestSparkle), TRUE, "fldeff_fes_kira.c", 179);

    effect->effects = effects;
    FieldEffectFunfestSparkle_LoadSpec(effect);
    return effect;
}

static void FieldEffectFunfestSparkle_LoadSpec(FieldEffectFunfestSparkle *effect) {
    effect->spec = FUNFEST_SPARKLE_SPEC;
    FieldEffectFunfestSparkle_LoadModel(effect, &effect->spec, FieldEffects_GetArc(effect->effects));
}

static void FunfestSparkleObj_Create(FunfestSparkleObj *obj, FieldEffectFunfestSparkle *effect) {
    int i;

    obj->mdl = GFL_G3DMdlCreate(effect->mdlResource, 0, effect->mdlResource);
    for (i = 0; i < effect->spec.animCount; i++) {
        obj->anms[i] = GFL_G3DAnimCreate(obj->mdl, effect->animResource[i], 0);
    }
    obj->actor = GFL_G3DActorCreate(obj->mdl, obj->anms, effect->spec.animCount);
    for (i = 0; i < effect->spec.animCount; i++) {
        GFL_G3DActorBindAnim(obj->actor, i);
    }
}

static void FunfestSparkleObj_Free(FunfestSparkleObj *obj, FieldEffectFunfestSparkle *effect) {
    int i;

    for (i = 0; i < effect->spec.animCount; i++) {
        GFL_G3DAnimFree(obj->anms[i]);
    }
    GFL_G3DActorFree(obj->actor);
    GFL_G3DMdlFree(obj->mdl);
}

static void FieldEffectFunfestSparkle_LoadModel(FieldEffectFunfestSparkle *effect, const FunfestSparkleSpec *spec,
                                                ArcTool *arc) {
    int i;

    effect->mdlResource = GFL_G3DSystemReadArcToolResource(arc, spec->mdlId);
    GFL_G3DResourceUploadTexData(effect->mdlResource);
    for (i = 0; i < spec->animCount; i++) {
        effect->animResource[i] = GFL_G3DSystemReadArcToolResource(arc, spec->animIds[i]);
    }
    FunfestSparkleObj_Create(&effect->obj, effect);
}

static void FieldEffectFunfestSparkle_FreeResources(FieldEffectFunfestSparkle *effect) {
    int i;

    FunfestSparkleObj_Free(&effect->obj, effect);
    for (i = 0; i < effect->spec.animCount; i++) {
        GFL_G3DResourceFree(effect->animResource[i]);
    }
    GFL_G3DResourceFreeTexData(effect->mdlResource);
    GFL_G3DResourceFree(effect->mdlResource);
}

// Start the sparkles' task, with none shown, if the map has loaded the effect
FieldEffectTask *FieldEffectFunfestSparkle_Start(FieldEffects *effects) {
    FunfestSparkleTaskParams params;
    Field *field = FieldEffects_GetField(effects);
    FieldEffectFunfestSparkle *effect = FieldEffects_GetHandleData(effects, FIELD_EFFECT_FUNFEST_SPARKLE);

    if (effect == NULL) {
        return NULL;
    }
    MI_CpuFill8(&params, 0, sizeof(FunfestSparkleTaskParams));
    params.effect = effect;
    params.actorSystem = Field_GetActorSystem(field);
    return FieldEffects_TCBCreate(effects, &FUNFEST_SPARKLE_TASK_VTABLE, NULL, 0, &params, 0);
}

// Show sparkle idx at pos
void FieldEffectFunfestSparkle_Show(FieldEffectTask *task, u8 idx, u16 value, const VecFx32 *pos) {
    FunfestSparkleTask *sparkleTask = FieldEffects_GetObjectWork(task);

    if (idx < FUNFEST_SPARKLE_MAX) {
        sparkleTask->sparkles[idx].active = TRUE;
        sparkleTask->sparkles[idx].pos = *pos;
        sparkleTask->sparkles[idx].value = value;
    }
}

// Hide sparkle idx, and every sparkle
void FieldEffectFunfestSparkle_Hide(FieldEffectTask *task, u8 idx) {
    FunfestSparkleTask *sparkleTask = FieldEffects_GetObjectWork(task);

    if (idx < FUNFEST_SPARKLE_MAX) {
        sparkleTask->sparkles[idx].active = FALSE;
    }
}

void FieldEffectFunfestSparkle_HideAll(FieldEffectTask *task) {
    int i;
    FunfestSparkleTask *sparkleTask = FieldEffects_GetObjectWork(task);

    for (i = 0; i < FUNFEST_SPARKLE_MAX; i++) {
        sparkleTask->sparkles[i].active = FALSE;
    }
}

// Whether sparkle idx shows, and its value
u16 FieldEffectFunfestSparkle_IsShown(FieldEffectTask *task, u8 idx) {
    FunfestSparkleTask *sparkleTask = FieldEffects_GetObjectWork(task);

    if (idx >= FUNFEST_SPARKLE_MAX) {
        return 0;
    }
    return sparkleTask->sparkles[idx].active;
}

u16 FieldEffectFunfestSparkle_GetValue(FieldEffectTask *task, u8 idx) {
    FunfestSparkleTask *sparkleTask = FieldEffects_GetObjectWork(task);

    if (idx >= FUNFEST_SPARKLE_MAX) {
        return 0;
    }
    return sparkleTask->sparkles[idx].value;
}

static void FieldEffectFunfestSparkle_Init(FieldEffectTask *task, void *work) {
    FunfestSparkleTask *sparkleTask = work;

    sparkleTask->params = *(FunfestSparkleTaskParams *)FieldEffects_GetObjectParam(task);
    FieldEffects_UpdateObject(task);
}

static void FieldEffectFunfestSparkle_Exit(FieldEffectTask *task, void *work) {
}

static void FieldEffectFunfestSparkle_Update(FieldEffectTask *task, void *work) {
    int i;
    FunfestSparkleTask *sparkleTask = work;
    FieldEffectFunfestSparkle *effect = sparkleTask->params.effect;

    for (i = 0; i < effect->spec.animCount; i++) {
        GFL_G3DActorStepAnimFrameLoop(effect->obj.actor, i, FX32_ONE);
    }
}

static void FieldEffectFunfestSparkle_Draw(FieldEffectTask *task, void *work) {
    SRTMatrix srt = { { 0, 0, 0 }, { FX32_ONE, FX32_ONE, FX32_ONE } };
    int i;
    FunfestSparkleTask *sparkleTask = work;
    FieldEffectFunfestSparkle *effect = sparkleTask->params.effect;

    MTX_Identity33_(&srt.rotation);
    for (i = 0; i < FUNFEST_SPARKLE_MAX; i++) {
        if (sparkleTask->sparkles[i].active) {
            srt.translation = sparkleTask->sparkles[i].pos;
            GFL_G3DSystemDrawObjBBoxCull(effect->obj.actor, &srt);
        }
    }
}
