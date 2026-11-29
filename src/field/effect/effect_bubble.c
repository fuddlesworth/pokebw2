// fldeff_bubble.c: the bubbles that rise from an actor in the water
#include "types.h"
#include "field/actor/actor.h"
#include "field/effect/effect.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/g3d/g3d_system.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "nitro/fx.h"
#include "system/zone/zone_data.h"

#define BUBBLE_RESOURCE_COUNT 3
#define BUBBLE_ANIM_COUNT 2
#define BUBBLE_COUNT 6

typedef struct {
    FieldEffects *effects;
    G3DResource *res[BUBBLE_RESOURCE_COUNT];
    G3DModel *mdl;
    G3DAnimation *anms[BUBBLE_ANIM_COUNT];
    G3DActor *actor;
} FieldEffectBubble;

typedef struct {
    BOOL active;
    fx32 frame;
    VecFx32 pos;
} Bubble;

typedef struct {
    FieldEffectBubble *effect;
    FieldActor *actor;
} BubbleTaskParams;

typedef struct {
    BubbleTaskParams params;
    u8 actionCommandFinished;
    s8 turnTimer;
    s8 spawnTimer;
    Bubble bubbles[BUBBLE_COUNT];
} BubbleTask;

void FieldEffectBubble_Init(FieldEffectTask *task, BubbleTask *work);
void FieldEffectBubble_Exit(FieldEffectTask *task, BubbleTask *work);
void FieldEffectBubble_Update(FieldEffectTask *task, BubbleTask *work);
void FieldEffectBubble_Draw(FieldEffectTask *task, BubbleTask *work);
void FieldEffectBubble_ClearBubble(Bubble *bubble);

static const u32 BUBBLE_MDL_INDEX[1];
static const u32 BUBBLE_ANIM_INDICES[BUBBLE_ANIM_COUNT];
static const u32 BUBBLE_FILE_IDS[BUBBLE_RESOURCE_COUNT];
static const FieldEffectTaskVTable BUBBLE_TASK_VTABLE;

void FieldEffectBubble_Start(FieldActor *actor, FieldEffects *effects) {
    BubbleTaskParams params;
    VecFx32 pos;

    params.effect = FieldEffects_GetHandleData(effects, FIELD_EFFECT_BUBBLE);
    params.actor = actor;
    CopyActorWPosition(actor, &pos);
    FieldEffects_TCBCreate(effects, &BUBBLE_TASK_VTABLE, &pos, 0, &params, 0);
}

void FieldEffectBubble_LoadResources(FieldEffectBubble *effect);
void FieldEffectBubble_FreeResources(FieldEffectBubble *effect);

void *FieldEffectBubble_CreateResource(FieldEffects *effects, HeapID heapId) {
    FieldEffectBubble *effect = GFL_HeapAllocate(heapId, sizeof(FieldEffectBubble), TRUE, "fldeff_bubble.c", 213);

    effect->effects = effects;
    FieldEffectBubble_LoadResources(effect);
    return effect;
}

void FieldEffectBubble_DeleteResource(FieldEffects *effects, void *effect) {
    FieldEffectBubble_FreeResources(effect);
    GFL_HeapFree(effect);
}

void FieldEffectBubble_LoadResources(FieldEffectBubble *effect) {
    int i;
    ArcTool *arc = FieldEffects_GetArc(effect->effects);

    for (i = 0; i < BUBBLE_RESOURCE_COUNT; i++) {
        effect->res[i] = GFL_G3DSystemReadArcToolResource(arc, BUBBLE_FILE_IDS[i]);
        if (GFL_G3DResourceCheckType(effect->res[i], 2)) {
            GFL_G3DResourceUploadTexData(effect->res[i]);
        }
    }
    effect->mdl = GFL_G3DMdlCreate(effect->res[BUBBLE_MDL_INDEX[0]], 0, effect->res[BUBBLE_MDL_INDEX[0]]);
    for (i = 0; i < BUBBLE_ANIM_COUNT; i++) {
        effect->anms[i] = GFL_G3DAnimCreate(effect->mdl, effect->res[BUBBLE_ANIM_INDICES[i]], 0);
    }
    effect->actor = GFL_G3DActorCreate(effect->mdl, effect->anms, BUBBLE_ANIM_COUNT);
    for (i = 0; i < BUBBLE_ANIM_COUNT; i++) {
        GFL_G3DActorBindAnim(effect->actor, i);
    }
}

void FieldEffectBubble_FreeResources(FieldEffectBubble *effect) {
    int i;

    GFL_G3DActorFree(effect->actor);
    for (i = 0; i < BUBBLE_ANIM_COUNT; i++) {
        GFL_G3DAnimFree(effect->anms[i]);
    }
    GFL_G3DMdlFree(effect->mdl);
    for (i = 0; i < BUBBLE_RESOURCE_COUNT; i++) {
        if (GFL_G3DResourceCheckType(effect->res[i], 2)) {
            GFL_G3DResourceFreeTexData(effect->res[i]);
        }
        GFL_G3DResourceFree(effect->res[i]);
    }
}

void FieldEffectBubble_Init(FieldEffectTask *task, BubbleTask *work) {
    BubbleTaskParams *params = FieldEffects_GetObjectParam(task);

    work->params = *params;
    work->spawnTimer = 0x78;
    work->actionCommandFinished = IsAllActorActionCommandFinished(work->params.actor);
    work->turnTimer = 5;
}

void FieldEffectBubble_Exit(FieldEffectTask *task, BubbleTask *work) {
}

Bubble *FieldEffectBubble_FindFreeBubble(BubbleTask *work);
void FieldEffectBubble_SpawnBubble(Bubble *bubble, FieldActor *actor);
void FieldEffectBubble_UpdateBubble(Bubble *bubble, fx32 count);

void FieldEffectBubble_Update(FieldEffectTask *task, BubbleTask *work) {
    Bubble *bubble;
    fx32 count;
    int i;

    work->spawnTimer++;
    if (work->spawnTimer >= 0x78) {
        bubble = FieldEffectBubble_FindFreeBubble(work);
        if (bubble != NULL) {
            FieldEffectBubble_SpawnBubble(bubble, work->params.actor);
        }
        work->spawnTimer = 0;
    }
    if (work->actionCommandFinished != IsAllActorActionCommandFinished(work->params.actor)) {
        work->turnTimer++;
        if (work->turnTimer >= 5) {
            bubble = FieldEffectBubble_FindFreeBubble(work);
            if (bubble != NULL) {
                FieldEffectBubble_SpawnBubble(bubble, work->params.actor);
            }
            work->turnTimer = 0;
        }
        work->actionCommandFinished = IsAllActorActionCommandFinished(work->params.actor);
    }
    GFL_G3DActorGetAnimFrameCount(work->params.effect->actor, 0, &count);
    for (i = 0; i < BUBBLE_COUNT; i++) {
        FieldEffectBubble_UpdateBubble(&work->bubbles[i], count);
    }
}

void FieldEffectBubble_DrawBubble(Bubble *bubble, G3DActor *actor);

void FieldEffectBubble_Draw(FieldEffectTask *task, BubbleTask *work) {
    int i;

    for (i = 0; i < BUBBLE_COUNT; i++) {
        FieldEffectBubble_DrawBubble(&work->bubbles[i], work->params.effect->actor);
    }
}

Bubble *FieldEffectBubble_FindFreeBubble(BubbleTask *work) {
    int i;

    for (i = 0; i < BUBBLE_COUNT; i++) {
        if (!work->bubbles[i].active) {
            return &work->bubbles[i];
        }
    }
    return NULL;
}

u16 FieldEffectBubble_GetFacingVector(FieldActor *actor, VecFx16 *dir);

void FieldEffectBubble_SpawnBubble(Bubble *bubble, FieldActor *actor) {
    VecFx16 dir;
    fx32 scale;

    bubble->active = TRUE;
    bubble->frame = 0;
    CopyActorWPosition(actor, &bubble->pos);
    if (FieldEffectBubble_GetFacingVector(actor, &dir) == 0) {
        scale = FX32_CONST(14);
    } else {
        scale = FX32_CONST(4);
    }
    bubble->pos.y += FX32_CONST(7);
    bubble->pos.x += FX_MUL(dir.x, scale);
    bubble->pos.z += FX_MUL(dir.z, scale);
}

void FieldEffectBubble_ClearBubble(Bubble *bubble) {
    MI_CpuFill8(bubble, 0, sizeof(Bubble));
}

void FieldEffectBubble_UpdateBubble(Bubble *bubble, fx32 count) {
    if (bubble->active) {
        bubble->frame += FX32_ONE;
        if (bubble->frame > count) {
            FieldEffectBubble_ClearBubble(bubble);
        }
    }
}

static SRTMatrix sBubbleMatrix = {
    { 0, 0, 0 },
    { FX32_ONE, FX32_ONE, FX32_ONE },
    { FX32_ONE, 0, 0, 0, FX32_ONE, 0, 0, 0, FX32_ONE },
};

void FieldEffectBubble_DrawBubble(Bubble *bubble, G3DActor *actor) {
    int i;

    if (bubble->active) {
        sBubbleMatrix.translation = bubble->pos;
        for (i = 0; i < BUBBLE_ANIM_COUNT; i++) {
            GFL_G3DActorSetAnimFrame(actor, i, &bubble->frame);
        }
        GFL_G3DSystemDrawObjBBoxCull(actor, &sBubbleMatrix);
    }
}

u16 FieldEffectBubble_GetFacingVector(FieldActor *actor, VecFx16 *dir) {
    u16 faceDirection = GetActorFaceDirection(actor);

    if (!CheckActorFlag(actor, ACTOR_FLAG_RAIL)) {
        dir->y = 0;
        dir->x = GetDirectionVectorCompX(faceDirection);
        dir->z = GetDirectionVectorCompZ(faceDirection);
        dir->x = dir->x << 16;
        dir->z = dir->z << 16;
    } else {
        RailActor_GetDrawOffsetByDirection(actor, faceDirection, dir);
        dir->y = 0;
    }
    VEC_Fx16Normalize(dir, dir);
    return faceDirection;
}

static const u32 BUBBLE_MDL_INDEX[1] = { 0 };
static const u32 BUBBLE_ANIM_INDICES[BUBBLE_ANIM_COUNT] = { 1, 2 };
static const u32 BUBBLE_FILE_IDS[BUBBLE_RESOURCE_COUNT] = { 0x53, 0x9d, 0x8a };
static const FieldEffectTaskVTable BUBBLE_TASK_VTABLE = {
    0x84,
    (FieldEffectTaskFunction)FieldEffectBubble_Init,
    (FieldEffectTaskFunction)FieldEffectBubble_Exit,
    (FieldEffectTaskFunction)FieldEffectBubble_Update,
    (FieldEffectTaskFunction)FieldEffectBubble_Draw,
};
