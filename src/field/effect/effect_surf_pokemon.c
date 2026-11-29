// The Pokémon a field actor surfs on and its wake, and the splashes around it: FIELD_EFFECT_SURF_POKEMON and
// FIELD_EFFECT_SURF_POKEMON_SPLASH. The ROM names it fldeff_namipoke.c, by GFL_HeapAllocate's file argument ("namipoke"
// is the surfing Pokémon). Function names from swan (https://github.com/ds-pokemon-hacking/swan, GPL-3.0)
#include "types.h"
#include "constants/obj_codes.h"
#include "field/actor/actor.h"
#include "field/actor/actor_field_g3d_obj.h"
#include "field/effect/effect.h"
#include "gfl/g3d/g3d_system.h"
#include "gfl/gfl_calculation_tool.h"
#include "gfl/heap/heap.h"
#include "nitro/fx.h"

// How far behind the Pokémon its wake trails at most, and the wake's scale, in thousandths of its full size, below
// which it hides
#define WAKE_MAX_DISTANCE FX32_CONST(64)
#define WAKE_MIN_SCALE 40

#define SPLASH_KIND_COUNT 5

// FIELD_EFFECT_SURF_POKEMON: the Pokémon and its wake, which every task shares
typedef struct {
    FieldEffects *effects;
    u16 pokemonResourceGroup;
    u16 wakeResourceGroup;
    u16 pokemonObj;
    u16 wakeObj;
} FieldEffectSurfPokemon;

// What the Pokémon's task starts from
typedef struct {
    FieldEffectSurfPokemon *surfPokemon;
    FieldActor *actor;
    u16 uid;
    u16 zoneId;
    u16 dir;
    VecFx32 pos;
} SurfPokemonTaskParams;

typedef struct {
    u16 hidden;
    u16 dir;
    VecFx32 pos;
    // Where the actor was on the last update
    VecFx32 actorPosition;
    u16 objIdx;
    VecFx32 scale;
    VecFx32 offset;
} SurfPokemonWake;

typedef struct {
    u32 unk0;
    u32 unk4;
    u8 unk8;
    u8 mode;
    u8 hideWake;
    u16 dir;
    // The height the Pokémon bobs to, and how fast
    fx32 bob;
    fx32 bobSpeed;
    u16 objIdx;
    SurfPokemonTaskParams params;
    SurfPokemonWake wake;
} SurfPokemonTask;

// FIELD_EFFECT_SURF_POKEMON_SPLASH: the splashes, a resource group of each kind
typedef struct {
    FieldEffects *effects;
    u16 resourceGroup0;
    u16 resourceGroup1;
    u16 resourceGroup3;
    u16 resourceGroup2;
    u16 resourceGroup4;
} FieldEffectSurfPokemonSplash;

// What a splash's task starts from
typedef struct {
    BOOL endWithAnim;
    FieldEffectSurfPokemonSplash *splash;
    u32 kind;
    // The task of the Pokémon the splash follows, or NULL
    FieldEffectTask *parent;
} SurfPokemonSplashTaskParams;

typedef struct {
    VecFx32 offset;
    BOOL animEnded;
    u16 objIdx;
    SurfPokemonSplashTaskParams params;
} SurfPokemonSplashTask;

static void FieldEffectSurfPokemon_LoadResources(FieldEffectSurfPokemon *surfPokemon);
static void FieldEffectSurfPokemon_FreeResources(FieldEffectSurfPokemon *surfPokemon);
static fx32 FieldEffectSurfPokemon_GetWakeScale(fx32 distance);
static fx32 FieldEffectSurfPokemon_GetWakeLength(const VecFx32 *actorPosition, const VecFx32 *wakePosition, u16 dir);
static void FieldEffectSurfPokemon_Init(FieldEffectTask *task, void *work);
static void FieldEffectSurfPokemon_Exit(FieldEffectTask *task, void *work);
static void FieldEffectSurfPokemon_PlaceObjects(FieldEffectTask *task, SurfPokemonTask *surfTask);
static void FieldEffectSurfPokemon_UpdateGrid(FieldEffectTask *task, void *work);
static void FieldEffectSurfPokemon_DrawGrid(FieldEffectTask *task, void *work);
static void FieldEffectSurfPokemon_UpdateRail(FieldEffectTask *task, void *work);
static void FieldEffectSurfPokemon_DrawRail(FieldEffectTask *task, void *work);
static void FieldEffectSurfPokemonSplash_LoadResources(FieldEffectSurfPokemonSplash *splash);
static void FieldEffectSurfPokemonSplash_FreeResources(FieldEffectSurfPokemonSplash *splash);
static void FieldEffectSurfPokemonSplash_Init(FieldEffectTask *task, void *work);
static void FieldEffectSurfPokemonSplash_Exit(FieldEffectTask *task, void *work);
static void FieldEffectSurfPokemonSplash_Update(FieldEffectTask *task, void *work);
static void FieldEffectSurfPokemonSplash_Draw(FieldEffectTask *task, void *work);

// clang-format off
static const FieldEffectTaskVTable SPLASH_TASK_VTABLE = {
    sizeof(SurfPokemonSplashTask),
    FieldEffectSurfPokemonSplash_Init,
    FieldEffectSurfPokemonSplash_Exit,
    FieldEffectSurfPokemonSplash_Update,
    FieldEffectSurfPokemonSplash_Draw,
};

// clang-format on

// The Pokémon of an actor on the grid
// clang-format off
static const FieldEffectTaskVTable SURF_POKEMON_TASK_VTABLE = {
    sizeof(SurfPokemonTask),
    FieldEffectSurfPokemon_Init,
    FieldEffectSurfPokemon_Exit,
    FieldEffectSurfPokemon_UpdateGrid,
    FieldEffectSurfPokemon_DrawGrid,
};

// clang-format on

// The Pokémon of an actor on a rail
// clang-format off
static const FieldEffectTaskVTable SURF_POKEMON_RAIL_TASK_VTABLE = {
    sizeof(SurfPokemonTask),
    FieldEffectSurfPokemon_Init,
    FieldEffectSurfPokemon_Exit,
    FieldEffectSurfPokemon_UpdateRail,
    FieldEffectSurfPokemon_DrawRail,
};

// clang-format on

void *FieldEffectSurfPokemon_Create(FieldEffects *effects, HeapID heapId) {
    FieldEffectSurfPokemon *surfPokemon =
        GFL_HeapAllocate(heapId, sizeof(FieldEffectSurfPokemon), TRUE, "fldeff_namipoke.c", 172);

    surfPokemon->effects = effects;
    FieldEffectSurfPokemon_LoadResources(surfPokemon);
    return surfPokemon;
}

void FieldEffectSurfPokemon_Delete(FieldEffects *effects, void *data) {
    FieldEffectSurfPokemon_FreeResources(data);
    GFL_HeapFree(data);
}

static void FieldEffectSurfPokemon_LoadResources(FieldEffectSurfPokemon *surfPokemon) {
    FieldG3DObjResourceRequest request;
    FieldG3DObjSystem *objSystem = FieldEffects_GetFieldMapData(surfPokemon->effects);
    ArcTool *arc = FieldEffects_GetArc(surfPokemon->effects);

    FieldG3DObjResourceRequest_Clear(&request);
    FieldG3DObjResourceRequest_SetModel(&request, arc, 49);
    surfPokemon->pokemonResourceGroup = FieldG3DObjSystem_AddResourceGroup(objSystem, &request, FALSE);
    surfPokemon->pokemonObj = FieldG3DObjSystem_AddObj(objSystem, surfPokemon->pokemonResourceGroup, 0, NULL);
    FieldG3DObjSystem_SetObjectManualDraw(objSystem, surfPokemon->pokemonObj, TRUE);

    FieldG3DObjResourceRequest_Clear(&request);
    FieldG3DObjResourceRequest_SetModel(&request, arc, 54);
    FieldG3DObjResourceRequest_SetAnimArc(&request, arc);
    FieldG3DObjResourceRequest_AddAnim(&request, 111);
    FieldG3DObjResourceRequest_AddAnim(&request, 140);
    surfPokemon->wakeResourceGroup = FieldG3DObjSystem_AddResourceGroup(objSystem, &request, FALSE);
    surfPokemon->wakeObj = FieldG3DObjSystem_AddObj(objSystem, surfPokemon->wakeResourceGroup, 0, NULL);
    FieldG3DObjSystem_SetObjectManualDraw(objSystem, surfPokemon->wakeObj, TRUE);
}

static void FieldEffectSurfPokemon_FreeResources(FieldEffectSurfPokemon *surfPokemon) {
    FieldG3DObjSystem *objSystem = FieldEffects_GetFieldMapData(surfPokemon->effects);

    FieldG3DObjSystem_FreeObj(objSystem, surfPokemon->pokemonObj);
    FieldG3DObjSystem_FreeObj(objSystem, surfPokemon->wakeObj);
    FieldG3DObjSystem_FreeResourceGroup(objSystem, surfPokemon->pokemonResourceGroup);
    FieldG3DObjSystem_FreeResourceGroup(objSystem, surfPokemon->wakeResourceGroup);
}

FieldEffectTask *FieldEffectSurfPokemon_Start(FieldEffects *effects, u16 dir, const VecFx32 *pos, FieldActor *actor,
                                              u32 mode) {
    SurfPokemonTaskParams params;

    params.surfPokemon = FieldEffects_GetHandleData(effects, FIELD_EFFECT_SURF_POKEMON);
    params.actor = actor;
    params.uid = GetActorUID(actor);
    params.zoneId = GetActorZoneID(actor);
    params.dir = dir;
    params.pos = *pos;
    if (CheckActorFlag(actor, ACTOR_FLAG_RAIL)) {
        return FieldEffects_TCBCreate(effects, &SURF_POKEMON_RAIL_TASK_VTABLE, &params.pos, mode, &params, 0);
    }
    return FieldEffects_TCBCreate(effects, &SURF_POKEMON_TASK_VTABLE, &params.pos, mode, &params, 0);
}

void FieldEffectSurfPokemon_SetFollowMode(FieldEffectTask *task, u8 mode) {
    if (task != NULL) {
        SurfPokemonTask *surfTask = FieldEffects_GetObjectWork(task);

        surfTask->mode = mode;
    }
}

void FieldEffectSurfPokemon_SetWakeEnabled(FieldEffectTask *task, BOOL showWake) {
    if (task != NULL) {
        SurfPokemonTask *surfTask = FieldEffects_GetObjectWork(task);

        if (showWake == TRUE) {
            surfTask->hideWake = FALSE;
        } else {
            surfTask->hideWake = TRUE;
        }
    }
}

// The wake's scale for its distance behind the Pokémon
static fx32 FieldEffectSurfPokemon_GetWakeScale(fx32 distance) {
    if (distance > WAKE_MAX_DISTANCE) {
        distance = WAKE_MAX_DISTANCE;
    }
    return distance / (WAKE_MAX_DISTANCE / 100) * WAKE_MIN_SCALE;
}

// How far the wake is behind the actor, along the direction it faces
static fx32 FieldEffectSurfPokemon_GetWakeLength(const VecFx32 *actorPosition, const VecFx32 *wakePosition, u16 dir) {
    fx32 distance = 0;

    switch (dir) {
    case DIR_UP:
        distance = wakePosition->z - actorPosition->z;
        break;
    case DIR_DOWN:
        distance = actorPosition->z - wakePosition->z;
        break;
    case DIR_LEFT:
        distance = wakePosition->x - actorPosition->x;
        break;
    case DIR_RIGHT:
        distance = actorPosition->x - wakePosition->x;
        break;
    }
    return distance;
}

static void FieldEffectSurfPokemon_Init(FieldEffectTask *task, void *work) {
    SurfPokemonTask *surfTask = work;
    SurfPokemonTaskParams *params = FieldEffects_GetObjectParam(task);
    SurfPokemonWake *wake;

    surfTask->params = *params;
    FieldEffects_SetObjectPosition(task, &params->pos);
    surfTask->dir = params->dir;
    // The game fetches the 3D object system here and doesn't use it
    FieldEffects_GetFieldMapData(surfTask->params.surfPokemon->effects);
    surfTask->objIdx = surfTask->params.surfPokemon->pokemonObj;
    surfTask->mode = FieldEffects_GetObjectMode(task);
    surfTask->bob = FX32_ONE;
    surfTask->bobSpeed = FX32_CONST(0.25);
    wake = &surfTask->wake;
    wake->objIdx = surfTask->params.surfPokemon->wakeObj;
    wake->hidden = TRUE;
    wake->dir = DIR_NONE;
    wake->scale.x = FX32_ONE;
    wake->scale.y = FX32_ONE;
    wake->scale.z = FX32_ONE;
    FieldEffects_UpdateObject(task);
}

static void FieldEffectSurfPokemon_Exit(FieldEffectTask *task, void *work) {
}

// Turn the Pokémon and its wake on the grid to the direction it faces, and put them where the task is
static void FieldEffectSurfPokemon_PlaceObjects(FieldEffectTask *task, SurfPokemonTask *surfTask) {
    u16 pokemonRotations[4][3] = {
        { 0, 0x8000, 0 },
        { 0, 0, 0 },
        { 0, 0xc000, 0 },
        { 0, 0x4000, 0 },
    };
    u16 *rotation = pokemonRotations[surfTask->dir];
    FieldG3DObjSystem *objSystem = FieldEffects_GetFieldMapData(surfTask->params.surfPokemon->effects);
    SRTMatrix *transform = FieldG3DObjSystem_GetObjTransform(objSystem, surfTask->objIdx);

    MAT3_RotationEulerZYX(rotation[0], rotation[1], rotation[2], &transform->rotation);
    FieldEffects_GetObjectPosition(task, &transform->translation);
    if (surfTask->wake.hidden == FALSE) {
        SurfPokemonWake *wake = &surfTask->wake;
        VecFx32 wakeOffsets[4] = {
            { 0, FX32_CONST(-4), FX32_CONST(14) },
            { 0, FX32_CONST(-4), FX32_CONST(-14) },
            { FX32_CONST(14), FX32_CONST(-4), 0 },
            { FX32_CONST(-14), FX32_CONST(-4), 0 },
        };
        u16 wakeRotations[4][3] = {
            { 0, 0, 0 },
            { 0, 0x8000, 0 },
            { 0, 0x4000, 0 },
            { 0, 0xc000, 0 },
        };
        VecFx32 *offset = &wakeOffsets[surfTask->dir];

        rotation = wakeRotations[surfTask->dir];
        transform = FieldG3DObjSystem_GetObjTransform(objSystem, wake->objIdx);
        MAT3_RotationEulerZYX(rotation[0], rotation[1], rotation[2], &transform->rotation);
        FieldEffects_GetObjectPosition(task, &transform->translation);
        transform->translation.x += wake->offset.x + offset->x;
        transform->translation.y += wake->offset.y + offset->y;
        transform->translation.z += wake->offset.z + offset->z;
        transform->scale = wake->scale;
        FieldG3DObjSystem_SetObjectHidden(objSystem, wake->objIdx, FALSE);
    } else {
        FieldG3DObjSystem_SetObjectHidden(objSystem, surfTask->wake.objIdx, TRUE);
    }
}

// On the grid: bob under the actor, and trail the wake behind it
static void FieldEffectSurfPokemon_UpdateGrid(FieldEffectTask *task, void *work) {
    VecFx32 offset = { 0, 0, 0 };
    VecFx32 pos;
    VecFx32 actorPosition;
    SurfPokemonTask *surfTask = work;
    u16 objCode;

    if (surfTask->mode == SURF_POKEMON_FOLLOW_NONE) {
        FieldEffectSurfPokemon_PlaceObjects(task, surfTask);
        return;
    }
    surfTask->dir = GetActorFaceDirection(surfTask->params.actor);
    if (surfTask->mode == SURF_POKEMON_FOLLOW_BOB) {
        surfTask->bob += surfTask->bobSpeed;
        if (surfTask->bob >= FX32_CONST(4)) {
            surfTask->bob = FX32_CONST(4);
            surfTask->bobSpeed = -surfTask->bobSpeed;
        } else if (surfTask->bob <= FX32_ONE) {
            surfTask->bob = FX32_ONE;
            surfTask->bobSpeed = -surfTask->bobSpeed;
        }
        offset.x = 0;
        offset.y = surfTask->bob + FX32_ONE;
        offset.z = FX32_CONST(5);
        // These object codes sit higher on the Pokémon
        objCode = FieldActor_GetObjCode(surfTask->params.actor);
        if (objCode == OBJ_CODE_160 || objCode == OBJ_CODE_161) {
            offset.y = surfTask->bob + FX32_CONST(8);
        }
        FieldActor_SetOuterDrawOffset(surfTask->params.actor, &offset);
    } else if (surfTask->mode == SURF_POKEMON_FOLLOW_KEEP_OFFSET) {
        FieldActor_GetOuterDrawOffset(surfTask->params.actor, &offset);
    }
    CopyActorPositionAllAdd(surfTask->params.actor, &pos);
    pos.x -= offset.x;
    pos.y -= offset.y;
    pos.z -= offset.z;
    if (surfTask->mode != SURF_POKEMON_FOLLOW_KEEP_OFFSET) {
        pos.y += surfTask->bob - FX32_ONE;
    }
    FieldEffects_SetObjectPosition(task, &pos);
    if (surfTask->mode == SURF_POKEMON_FOLLOW_KEEP_OFFSET || surfTask->hideWake == TRUE) {
        SurfPokemonWake *wake = &surfTask->wake;

        wake->dir = DIR_NONE;
        if (surfTask->hideWake == TRUE) {
            wake->hidden = TRUE;
        }
    } else {
        SurfPokemonWake *wake = &surfTask->wake;
        fx32 distance;
        fx32 scale;

        FieldG3DObjSystem_StepObjAnimLoop(FieldEffects_GetFieldMapData(surfTask->params.surfPokemon->effects),
                                          wake->objIdx, FX32_ONE);
        CopyActorWPosition(surfTask->params.actor, &actorPosition);
        if (surfTask->dir != wake->dir) {
            wake->dir = surfTask->dir;
            wake->pos = actorPosition;
        } else if (actorPosition.x == wake->actorPosition.x && actorPosition.y == wake->actorPosition.y &&
                   actorPosition.z == wake->actorPosition.z) {
            // The actor stopped: the wake catches up
            switch (wake->dir) {
            case DIR_UP:
                wake->pos.z -= FX32_CONST(4);
                if (wake->pos.z < actorPosition.z) {
                    wake->pos.z = actorPosition.z;
                }
                break;
            case DIR_DOWN:
                wake->pos.z += FX32_CONST(4);
                if (wake->pos.z > actorPosition.z) {
                    wake->pos.z = actorPosition.z;
                }
                break;
            case DIR_LEFT:
                wake->pos.x -= FX32_CONST(4);
                if (wake->pos.x < actorPosition.x) {
                    wake->pos.x = actorPosition.x;
                }
                break;
            case DIR_RIGHT:
                wake->pos.x += FX32_CONST(4);
                if (wake->pos.x > actorPosition.x) {
                    wake->pos.x = actorPosition.x;
                }
                break;
            }
        }
        distance = FieldEffectSurfPokemon_GetWakeLength(&actorPosition, &wake->pos, wake->dir);
        if (distance >= WAKE_MAX_DISTANCE) {
            switch (wake->dir) {
            case DIR_UP:
                wake->pos.z = actorPosition.z + WAKE_MAX_DISTANCE;
                break;
            case DIR_DOWN:
                wake->pos.z = actorPosition.z - WAKE_MAX_DISTANCE;
                break;
            case DIR_LEFT:
                wake->pos.x = actorPosition.x + WAKE_MAX_DISTANCE;
                break;
            case DIR_RIGHT:
                wake->pos.x = actorPosition.x - WAKE_MAX_DISTANCE;
                break;
            }
        }
        scale = FieldEffectSurfPokemon_GetWakeScale(distance);
        if (scale < WAKE_MIN_SCALE) {
            wake->hidden = TRUE;
        } else {
            wake->hidden = FALSE;
            wake->scale.x = scale;
            wake->scale.y = scale;
            wake->scale.z = scale;
        }
        wake->actorPosition = actorPosition;
    }
    FieldEffectSurfPokemon_PlaceObjects(task, surfTask);
}

static void FieldEffectSurfPokemon_DrawGrid(FieldEffectTask *task, void *work) {
    SurfPokemonTask *surfTask = work;
    FieldG3DObjSystem *objSystem = FieldEffects_GetFieldMapData(surfTask->params.surfPokemon->effects);

    FieldG3DObjSystem_DrawObj(objSystem, surfTask->objIdx);
    FieldG3DObjSystem_DrawObj(objSystem, surfTask->wake.objIdx);
}

// On a rail: the same along the rail's directions
static void FieldEffectSurfPokemon_UpdateRail(FieldEffectTask *task, void *work) {
    VecFx32 offset = { 0, 0, 0 };
    VecFx32 pos;
    VecFx32 actorPosition;
    VecFx16 up;
    VecFx16 forward;
    SurfPokemonTask *surfTask = work;

    if (surfTask->mode == SURF_POKEMON_FOLLOW_NONE) {
        return;
    }
    surfTask->dir = GetActorFaceDirection(surfTask->params.actor);
    RailActor_GetDrawOffsetByDirection(surfTask->params.actor, DIR_UP, &up);
    RailActor_GetDrawOffsetByDirection(surfTask->params.actor, surfTask->dir, &forward);
    up.y = 0;
    VEC_Fx16Normalize(&up, &up);
    forward.y = 0;
    VEC_Fx16Normalize(&forward, &forward);
    if (surfTask->mode == SURF_POKEMON_FOLLOW_BOB) {
        surfTask->bob += surfTask->bobSpeed;
        if (surfTask->bob >= FX32_CONST(4)) {
            surfTask->bob = FX32_CONST(4);
            surfTask->bobSpeed = -surfTask->bobSpeed;
        } else if (surfTask->bob <= FX32_ONE) {
            surfTask->bob = FX32_ONE;
            surfTask->bobSpeed = -surfTask->bobSpeed;
        }
        offset.x = FX_Mul(-up.x, FX32_CONST(7));
        offset.y = surfTask->bob + FX32_CONST(5);
        offset.z = FX_Mul(-up.z, FX32_CONST(7));
        FieldActor_SetOuterDrawOffset(surfTask->params.actor, &offset);
    }
    CopyActorPositionAllAdd(surfTask->params.actor, &pos);
    pos.x -= offset.x;
    pos.y -= offset.y;
    pos.z -= offset.z;
    pos.y += surfTask->bob - FX32_ONE;
    FieldEffects_SetObjectPosition(task, &pos);
    if (surfTask->mode == SURF_POKEMON_FOLLOW_KEEP_OFFSET || surfTask->hideWake == TRUE) {
        SurfPokemonWake *wake = &surfTask->wake;

        wake->dir = DIR_NONE;
        if (surfTask->hideWake == TRUE) {
            wake->hidden = TRUE;
        }
    } else {
        SurfPokemonWake *wake = &surfTask->wake;
        fx32 distance;
        fx32 scale;

        FieldG3DObjSystem_StepObjAnimLoop(FieldEffects_GetFieldMapData(surfTask->params.surfPokemon->effects),
                                          wake->objIdx, FX32_ONE);
        CopyActorWPosition(surfTask->params.actor, &actorPosition);
        if (surfTask->dir != wake->dir) {
            wake->dir = surfTask->dir;
            wake->pos = actorPosition;
        } else if (actorPosition.x == wake->actorPosition.x && actorPosition.y == wake->actorPosition.y &&
                   actorPosition.z == wake->actorPosition.z) {
            // The actor stopped: the wake catches up
            wake->pos.x += FX_Mul(forward.x, FX32_CONST(4));
            wake->pos.z += FX_Mul(forward.z, FX32_CONST(4));
            wake->pos.y = actorPosition.y;
            if (forward.x > 0) {
                if (wake->pos.x > actorPosition.x) {
                    wake->pos.x = actorPosition.x;
                }
            } else if (forward.x < 0) {
                if (wake->pos.x < actorPosition.x) {
                    wake->pos.x = actorPosition.x;
                }
            }
            if (forward.z > 0) {
                if (wake->pos.z > actorPosition.z) {
                    wake->pos.z = actorPosition.z;
                }
            } else if (forward.z < 0) {
                if (wake->pos.z < actorPosition.z) {
                    wake->pos.z = actorPosition.z;
                }
            }
        }
        distance = VEC_Distance(&actorPosition, &wake->pos);
        if (distance >= WAKE_MAX_DISTANCE) {
            wake->pos.x = actorPosition.x - FX_Mul(forward.x, WAKE_MAX_DISTANCE);
            wake->pos.z = actorPosition.z - FX_Mul(forward.z, WAKE_MAX_DISTANCE);
        }
        scale = FieldEffectSurfPokemon_GetWakeScale(distance);
        if (scale <= WAKE_MIN_SCALE) {
            wake->hidden = TRUE;
        } else {
            wake->hidden = FALSE;
            wake->scale.x = scale;
            wake->scale.y = scale;
            wake->scale.z = scale;
        }
        wake->actorPosition = actorPosition;
    }
}

static void FieldEffectSurfPokemon_DrawRail(FieldEffectTask *task, void *work) {
    VecFx32 forward;
    VecFx32 back;
    MtxFx33 pokemonRotation;
    MtxFx33 wakeRotation;
    VecFx16 dir;
    FieldG3DObjSystem *objSystem;
    SRTMatrix *transform;
    SurfPokemonTask *surfTask = work;
    SurfPokemonWake *wake = &surfTask->wake;

    RailActor_GetDrawOffsetByDirection(surfTask->params.actor, surfTask->dir, &dir);
    forward.x = dir.x;
    forward.y = 0;
    forward.z = dir.z;
    back.x = -dir.x;
    back.y = 0;
    back.z = -dir.z;
    MAT3_RotationDirection(&forward, &pokemonRotation);
    MAT3_RotationDirection(&back, &wakeRotation);
    objSystem = FieldEffects_GetFieldMapData(surfTask->params.surfPokemon->effects);
    transform = FieldG3DObjSystem_GetObjTransform(objSystem, surfTask->objIdx);
    transform->rotation = pokemonRotation;
    FieldEffects_GetObjectPosition(task, &transform->translation);
    if (surfTask->wake.hidden == FALSE) {
        FieldG3DObjSystem_SetObjectHidden(objSystem, wake->objIdx, FALSE);
        transform = FieldG3DObjSystem_GetObjTransform(objSystem, wake->objIdx);
        transform->rotation = wakeRotation;
        FieldEffects_GetObjectPosition(task, &transform->translation);
        transform->translation.x += wake->offset.x - FX_Mul(forward.x, FX32_CONST(14));
        transform->translation.y += wake->offset.y - FX32_CONST(4) - FX_Mul(forward.y, FX32_CONST(14));
        transform->translation.z += wake->offset.z - FX_Mul(forward.z, FX32_CONST(14));
        transform->scale = wake->scale;
    } else {
        FieldG3DObjSystem_SetObjectHidden(objSystem, wake->objIdx, TRUE);
    }
    FieldG3DObjSystem_DrawObj(objSystem, surfTask->objIdx);
    FieldG3DObjSystem_DrawObj(objSystem, wake->objIdx);
}

void *FieldEffectSurfPokemonSplash_Create(FieldEffects *effects, HeapID heapId) {
    FieldEffectSurfPokemonSplash *splash =
        GFL_HeapAllocate(heapId, sizeof(FieldEffectSurfPokemonSplash), TRUE, "fldeff_namipoke.c", 975);

    splash->effects = effects;
    FieldEffectSurfPokemonSplash_LoadResources(splash);
    return splash;
}

void FieldEffectSurfPokemonSplash_Delete(FieldEffects *effects, void *data) {
    FieldEffectSurfPokemonSplash_FreeResources(data);
    GFL_HeapFree(data);
}

static void FieldEffectSurfPokemonSplash_LoadResources(FieldEffectSurfPokemonSplash *splash) {
    FieldG3DObjResourceRequest request;
    FieldG3DObjSystem *objSystem = FieldEffects_GetFieldMapData(splash->effects);
    ArcTool *arc = FieldEffects_GetArc(splash->effects);

    FieldG3DObjResourceRequest_Clear(&request);
    FieldG3DObjResourceRequest_SetModel(&request, arc, 55);
    FieldG3DObjResourceRequest_SetAnimArc(&request, arc);
    FieldG3DObjResourceRequest_AddAnim(&request, 135);
    FieldG3DObjResourceRequest_AddAnim(&request, 112);
    splash->resourceGroup0 = FieldG3DObjSystem_AddResourceGroup(objSystem, &request, FALSE);

    FieldG3DObjResourceRequest_Clear(&request);
    FieldG3DObjResourceRequest_SetModel(&request, arc, 58);
    FieldG3DObjResourceRequest_SetAnimArc(&request, arc);
    FieldG3DObjResourceRequest_AddAnim(&request, 115);
    FieldG3DObjResourceRequest_AddAnim(&request, 103);
    splash->resourceGroup1 = FieldG3DObjSystem_AddResourceGroup(objSystem, &request, FALSE);

    FieldG3DObjResourceRequest_Clear(&request);
    FieldG3DObjResourceRequest_SetModel(&request, arc, 57);
    FieldG3DObjResourceRequest_SetAnimArc(&request, arc);
    FieldG3DObjResourceRequest_AddAnim(&request, 114);
    FieldG3DObjResourceRequest_AddAnim(&request, 102);
    splash->resourceGroup2 = FieldG3DObjSystem_AddResourceGroup(objSystem, &request, FALSE);

    FieldG3DObjResourceRequest_Clear(&request);
    FieldG3DObjResourceRequest_SetModel(&request, arc, 59);
    FieldG3DObjResourceRequest_SetAnimArc(&request, arc);
    FieldG3DObjResourceRequest_AddAnim(&request, 116);
    FieldG3DObjResourceRequest_AddAnim(&request, 104);
    splash->resourceGroup3 = FieldG3DObjSystem_AddResourceGroup(objSystem, &request, FALSE);

    FieldG3DObjResourceRequest_Clear(&request);
    FieldG3DObjResourceRequest_SetModel(&request, arc, 56);
    FieldG3DObjResourceRequest_SetAnimArc(&request, arc);
    FieldG3DObjResourceRequest_AddAnim(&request, 113);
    FieldG3DObjResourceRequest_AddAnim(&request, 101);
    splash->resourceGroup4 = FieldG3DObjSystem_AddResourceGroup(objSystem, &request, FALSE);
}

static void FieldEffectSurfPokemonSplash_FreeResources(FieldEffectSurfPokemonSplash *splash) {
    FieldG3DObjSystem *objSystem = FieldEffects_GetFieldMapData(splash->effects);

    FieldG3DObjSystem_FreeResourceGroup(objSystem, splash->resourceGroup0);
    FieldG3DObjSystem_FreeResourceGroup(objSystem, splash->resourceGroup1);
    FieldG3DObjSystem_FreeResourceGroup(objSystem, splash->resourceGroup2);
    FieldG3DObjSystem_FreeResourceGroup(objSystem, splash->resourceGroup3);
    FieldG3DObjSystem_FreeResourceGroup(objSystem, splash->resourceGroup4);
}

FieldEffectTask *FieldEffectSurfPokemonSplash_StartOnEffect(FieldEffects *effects, u32 kind, FieldEffectTask *parent) {
    SurfPokemonSplashTaskParams params;

    params.splash = FieldEffects_GetHandleData(effects, FIELD_EFFECT_SURF_POKEMON_SPLASH);
    params.kind = kind;
    params.parent = parent;
    params.endWithAnim = FALSE;
    return FieldEffects_TCBCreate(effects, &SPLASH_TASK_VTABLE, NULL, 0, &params, 1);
}

FieldEffectTask *FieldEffectSurfPokemonSplash_StartAtPosition(FieldEffects *effects, u32 kind, const VecFx32 *pos) {
    SurfPokemonSplashTaskParams params;

    params.splash = FieldEffects_GetHandleData(effects, FIELD_EFFECT_SURF_POKEMON_SPLASH);
    params.kind = kind;
    params.parent = NULL;
    params.endWithAnim = TRUE;
    return FieldEffects_TCBCreate(effects, &SPLASH_TASK_VTABLE, pos, 0, &params, 1);
}

BOOL FieldEffectSurfPokemonSplash_IsFinished(FieldEffectTask *task) {
    if (task != NULL) {
        SurfPokemonSplashTask *splashTask = FieldEffects_GetObjectWork(task);

        return splashTask->animEnded;
    }
    return TRUE;
}

static void FieldEffectSurfPokemonSplash_Init(FieldEffectTask *task, void *work) {
    SurfPokemonSplashTask *splashTask = work;
    SurfPokemonSplashTaskParams *params = FieldEffects_GetObjectParam(task);
    FieldG3DObjSystem *objSystem;

    splashTask->params = *params;
    objSystem = FieldEffects_GetFieldMapData(splashTask->params.splash->effects);
    switch (splashTask->params.kind) {
    case 0:
        splashTask->objIdx = FieldG3DObjSystem_AddObj(objSystem, splashTask->params.splash->resourceGroup0, 0, NULL);
        break;
    case 1:
        splashTask->objIdx = FieldG3DObjSystem_AddObj(objSystem, splashTask->params.splash->resourceGroup1, 0, NULL);
        break;
    case 2:
        splashTask->objIdx = FieldG3DObjSystem_AddObj(objSystem, splashTask->params.splash->resourceGroup2, 0, NULL);
        break;
    case 3:
        splashTask->objIdx = FieldG3DObjSystem_AddObj(objSystem, splashTask->params.splash->resourceGroup3, 0, NULL);
        break;
    case 4:
        splashTask->objIdx = FieldG3DObjSystem_AddObj(objSystem, splashTask->params.splash->resourceGroup4, 0, NULL);
        break;
    }
    if (splashTask->params.parent != NULL) {
        VecFx32 pos;
        VecFx32 offsets[SPLASH_KIND_COUNT] = {
            { 0, 0, 0 }, { 0, 0, 0 }, { 0, FX32_CONST(-4), 0 }, { 0, 0, 0 }, { 0, 0, 0 },
        };

        splashTask->offset = offsets[splashTask->params.kind];
        FieldEffects_GetObjectPosition(splashTask->params.parent, &pos);
        pos.x += splashTask->offset.x;
        pos.y += splashTask->offset.y;
        pos.z += splashTask->offset.z;
        FieldEffects_SetObjectPosition(task, &pos);
    }
}

static void FieldEffectSurfPokemonSplash_Exit(FieldEffectTask *task, void *work) {
    SurfPokemonSplashTask *splashTask = work;

    FieldG3DObjSystem_FreeObj(FieldEffects_GetFieldMapData(splashTask->params.splash->effects), splashTask->objIdx);
}

// Play the animation, once for kind 0 and over and over for the others, and follow the Pokémon
static void FieldEffectSurfPokemonSplash_Update(FieldEffectTask *task, void *work) {
    VecFx32 pos;
    SurfPokemonSplashTask *splashTask = work;
    FieldG3DObjSystem *objSystem;

    if (splashTask->animEnded == TRUE && splashTask->params.endWithAnim == TRUE) {
        FieldEffects_DeleteObject(task);
        return;
    }
    objSystem = FieldEffects_GetFieldMapData(splashTask->params.splash->effects);
    if (splashTask->params.kind == 0) {
        if (splashTask->animEnded == FALSE && !FieldG3DObjSystem_StepObjAnim(objSystem, splashTask->objIdx, FX32_ONE)) {
            splashTask->animEnded = TRUE;
        }
    } else {
        FieldG3DObjSystem_StepObjAnimLoop(objSystem, splashTask->objIdx, FX32_ONE);
    }
    if (splashTask->params.parent != NULL) {
        FieldEffects_GetObjectPosition(splashTask->params.parent, &pos);
        pos.x += splashTask->offset.x;
        pos.y += splashTask->offset.y;
        pos.z += splashTask->offset.z;
        FieldEffects_SetObjectPosition(task, &pos);
    }
}

static void FieldEffectSurfPokemonSplash_Draw(FieldEffectTask *task, void *work) {
    SurfPokemonSplashTask *splashTask = work;
    SRTMatrix *transform = FieldG3DObjSystem_GetObjTransform(
        FieldEffects_GetFieldMapData(splashTask->params.splash->effects), splashTask->objIdx);

    FieldEffects_GetObjectPosition(task, &transform->translation);
}
