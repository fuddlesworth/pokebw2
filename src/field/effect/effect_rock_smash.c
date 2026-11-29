// The rock that breaks into pieces when Rock Smash is used on it. The ROM names it fldeff_iwakudaki.c, by
// GFL_HeapAllocate's file argument ("iwakudaki" is Rock Smash). Function names from swan
// (https://github.com/ds-pokemon-hacking/swan, GPL-3.0)
#include "types.h"
#include "field/actor/actor.h"
#include "field/effect/effect.h"
#include "gfl/g3d/g3d_system.h"
#include "gfl/heap/heap.h"
#include "gfl/task/task_tcb.h"
#include "nitro/fx.h"

#define ROCK_SMASH_ANIM_COUNT 4

typedef struct {
    FieldEffects *effects;
    G3DResource *mdlResource;
    G3DResource *animResource[ROCK_SMASH_ANIM_COUNT];
    TCB *uploadTcb;
    // Set once the model's textures are in VRAM
    BOOL uploaded;
} FieldEffectRockSmash;

// What the breaking starts from
typedef struct {
    FieldEffectRockSmash *effect;
    VecFx32 pos;
} RockSmashTaskParams;

typedef struct {
    FieldEffectRockSmash *effect;
    G3DActor *actor;
    G3DAnimation *anms[ROCK_SMASH_ANIM_COUNT];
    G3DModel *mdl;
} RockSmashTask;

static void FieldEffectRockSmash_LoadResources(FieldEffectRockSmash *effect);
static void FieldEffectRockSmash_FreeResources(FieldEffectRockSmash *effect);
static void FieldEffectRockSmash_UploadTexturesTask(TCB *tcb, void *data);
static void FieldEffectRockSmash_Init(FieldEffectTask *task, void *work);
static void FieldEffectRockSmash_Exit(FieldEffectTask *task, void *work);
static void FieldEffectRockSmash_Update(FieldEffectTask *task, void *work);
static void FieldEffectRockSmash_Draw(FieldEffectTask *task, void *work);

// clang-format off
static const FieldEffectTaskVTable ROCK_SMASH_TASK_VTABLE = {
    sizeof(RockSmashTask),
    FieldEffectRockSmash_Init,
    FieldEffectRockSmash_Exit,
    FieldEffectRockSmash_Update,
    FieldEffectRockSmash_Draw,
};

// clang-format on

static u32 ROCK_SMASH_ANIM_IDS[ROCK_SMASH_ANIM_COUNT] = { 117, 105, 155, 136 };

void *FieldEffectRockSmash_Create(FieldEffects *effects, HeapID heapId) {
    FieldEffectRockSmash *effect =
        GFL_HeapAllocate(heapId, sizeof(FieldEffectRockSmash), TRUE, "fldeff_iwakudaki.c", 103);

    effect->effects = effects;
    FieldEffectRockSmash_LoadResources(effect);
    return effect;
}

void FieldEffectRockSmash_Delete(FieldEffects *effects, void *data) {
    FieldEffectRockSmash_FreeResources(data);
    GFL_HeapFree(data);
}

static void FieldEffectRockSmash_LoadResources(FieldEffectRockSmash *effect) {
    int i;
    ArcTool *arc = FieldEffects_GetArc(effect->effects);

    effect->mdlResource = GFL_G3DSystemReadArcToolResource(arc, 77);
    GFL_G3DResourceSetupTexData(effect->mdlResource);
    effect->uploadTcb = GFL_VBlankTCBAdd(FieldEffectRockSmash_UploadTexturesTask, effect, 0);
    for (i = 0; i < ROCK_SMASH_ANIM_COUNT; i++) {
        effect->animResource[i] = GFL_G3DSystemReadArcToolResource(arc, ROCK_SMASH_ANIM_IDS[i]);
    }
}

static void FieldEffectRockSmash_FreeResources(FieldEffectRockSmash *effect) {
    int i;

    for (i = 0; i < ROCK_SMASH_ANIM_COUNT; i++) {
        GFL_G3DResourceFree(effect->animResource[i]);
    }
    GFL_G3DResourceFreeTexData(effect->mdlResource);
    GFL_G3DResourceFree(effect->mdlResource);
    GFL_TCBRemove(effect->uploadTcb);
}

// Upload the model's textures in the first VBlank
static void FieldEffectRockSmash_UploadTexturesTask(TCB *tcb, void *data) {
    FieldEffectRockSmash *effect = data;

    if (!effect->uploaded) {
        GFL_G3DResourceUploadTexDataCore(effect->mdlResource);
        effect->uploaded = TRUE;
    }
}

// Break the rock in front of the actor, loading the effect first if the map hasn't
void FieldEffectRockSmash_Start(FieldActor *actor, FieldEffects *effects) {
    VecFx32 pos;
    RockSmashTaskParams params;
    u32 id;

    CopyActorWPosition(actor, &pos);
    pos.y += FX32_ONE;
    pos.z += FX32_CONST(12);
    if (!FieldEffects_IsLoaded(effects, FIELD_EFFECT_ROCK_SMASH)) {
        id = FIELD_EFFECT_ROCK_SMASH;
        FieldEffects_Load(effects, &id, 1);
    }
    params.effect = FieldEffects_GetHandleData(effects, FIELD_EFFECT_ROCK_SMASH);
    params.pos = pos;
    FieldEffects_TCBCreate(effects, &ROCK_SMASH_TASK_VTABLE, NULL, 0, &params, 0);
}

static void FieldEffectRockSmash_Init(FieldEffectTask *task, void *work) {
    int i;
    RockSmashTask *rockTask = work;
    RockSmashTaskParams *params = FieldEffects_GetObjectParam(task);

    rockTask->effect = params->effect;
    FieldEffects_SetObjectPosition(task, &params->pos);
    rockTask->mdl = GFL_G3DMdlCreate(rockTask->effect->mdlResource, 0, rockTask->effect->mdlResource);
    for (i = 0; i < ROCK_SMASH_ANIM_COUNT; i++) {
        rockTask->anms[i] = GFL_G3DAnimCreate(rockTask->mdl, rockTask->effect->animResource[i], 0);
    }
    rockTask->actor = GFL_G3DActorCreate(rockTask->mdl, rockTask->anms, ROCK_SMASH_ANIM_COUNT);
    for (i = 0; i < ROCK_SMASH_ANIM_COUNT; i++) {
        GFL_G3DActorBindAnim(rockTask->actor, i);
    }
}

static void FieldEffectRockSmash_Exit(FieldEffectTask *task, void *work) {
    int i;
    RockSmashTask *rockTask = work;

    for (i = 0; i < ROCK_SMASH_ANIM_COUNT; i++) {
        GFL_G3DAnimFree(rockTask->anms[i]);
    }
    GFL_G3DActorFree(rockTask->actor);
    GFL_G3DMdlFree(rockTask->mdl);
}

// End once every animation has
static void FieldEffectRockSmash_Update(FieldEffectTask *task, void *work) {
    int i;
    RockSmashTask *rockTask = work;
    BOOL done = TRUE;

    for (i = 0; i < ROCK_SMASH_ANIM_COUNT; i++) {
        if (GFL_G3DActorStepAnimFrame(rockTask->actor, i, FX32_ONE) == TRUE) {
            done = FALSE;
        }
    }
    if (done) {
        FieldEffects_DeleteObject(task);
    }
}

static void FieldEffectRockSmash_Draw(FieldEffectTask *task, void *work) {
    SRTMatrix srt = { { 0, 0, 0 }, { FX32_ONE, FX32_ONE, FX32_ONE } };
    RockSmashTask *rockTask = work;

    MTX_Identity33_(&srt.rotation);
    FieldEffects_GetObjectPosition(task, &srt.translation);
    GFL_G3DSystemDrawObjBBoxCull(rockTask->actor, &srt);
}
