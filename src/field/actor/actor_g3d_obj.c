// The ROM names this file fldmmdl_g3dobj.c.
// Names from swan (https://github.com/ds-pokemon-hacking/swan, GPL-3.0).
// Additional helper and table names are our descriptive guesses.
#include "types.h"
#include "constants/directions.h"
#include "constants/sound.h"
#include "field/actor/actor.h"
#include "field/actor/actor_field_g3d_obj.h"
#include "field/effect/effect.h"
#include "field/map/map.h"
#include "field/map/map_attribute.h"
#include "field/map/map_no_grid_mapper.h"
#include "field/rail/rail_field_rail.h"
#include "gfl/heap/heap.h"
#include "nitro/fx.h"
#include "system/sound/sound_system.h"

// The 3D models of the field actors (the ROM's fldmmdl_g3dobj.c, by the file name that its allocation passes): which
// resource group holds the model of each object code, and the actors' per-frame tile checks and animation commands

// A resource group and the object code whose model it holds
typedef struct {
    u16 resourceGroup;
    u16 objCode;
} ActorG3DEntry;

struct ActorG3DSystem {
    MMSystem *system;
    FieldG3DObjSystem *objSystem;
    u16 count;
    ActorG3DEntry *entries;
};

// What an animation command with a wait keeps in the actor's work
typedef struct {
    s16 drawStatus;
    s16 wait;
} ActorWaitWork;

#define RESOURCE_NONE 0xffff

static void FieldActorG3DSystem_InitEntries(ActorG3DSystem *sys, HeapID heapId);
static void FieldActorG3DSystem_FreeEntries(ActorG3DSystem *sys);
static u16 FieldActorG3DSystem_RegistObj(ActorG3DSystem *sys, u16 objCode, u16 resourceGroup);
static u16 FieldActorG3DSystem_FindResourceGroup(ActorG3DSystem *sys, u16 objCode);
static u16 FieldActorSystem_SetupG3DObj(MMSystem *system, ActorG3DSystem *sys, u16 objCode,
                                        const FieldActorResourceGroup *group);
static void FieldActorG3DSystem_UnloadObjCode(ActorG3DSystem *sys, u16 objCode);
static BOOL RailActor_CheckMoveStart(FieldActor *actor);
static void RailActor_UpdateAttributeBeforeMove(FieldActor *actor);
static void RailActor_ProcMoveStartFirst(FieldActor *actor);
static void RailActor_ProcMoveStartSecond(FieldActor *actor);
static void RailActor_ProcMoveEnd(FieldActor *actor);
static BOOL RailActor_CacheTerrain(FieldActor *actor);
static void RailActor_MapAttributeProcMoveStartFirst(FieldActor *actor);
static void RailActor_MapAttributeProcMoveStartSecond(FieldActor *actor);
static void RailActor_MapAttributeProcMoveStartJumpSecond(FieldActor *actor);
static void RailActor_MapAttributeProcMoveEnd(FieldActor *actor);
static void RailActor_MapAttributeProcMoveEndJump(FieldActor *actor);
static void RailActor_MapAttributeGrassProc0(FieldActor *actor, u32 tile, u32 origYTile, const FieldActorConfig *info);
static void RailActor_MapAttributeGrassProc12(FieldActor *actor, u32 tile, u32 origYTile, const FieldActorConfig *info);
static void RailActor_MapAttributeFootMarkProc1(FieldActor *actor, u32 tile, u32 origYTile,
                                                const FieldActorConfig *info);
static void RailActor_MapAttributeShadowProc(FieldActor *actor, u32 tile, u32 origYTile, const FieldActorConfig *info);
static void RailActor_EnsureShadow(FieldActor *actor, u32 tile, u32 origYTile, const FieldActorConfig *info);
static void func_ov036_02194dec(FieldActor *actor, u32 tile, u32 origYTile, const FieldActorConfig *info);
static void RailActor_MapAttributeLandingDustProc(FieldActor *actor, u32 tile, u32 origYTile,
                                                  const FieldActorConfig *info);
static void RailActor_StartReflection(FieldActor *actor, u32 tile, u32 origYTile, const FieldActorConfig *info);
static void RailActor_ClearReflectionIfOffTile(FieldActor *actor, u32 tile, u32 origYTile,
                                               const FieldActorConfig *info);
static void RailActor_UpdateShadowGroup(FieldActor *actor, u32 tile, u32 origYTile, const FieldActorConfig *info);
static FieldEffects *FieldActor_GetFieldEffects(FieldActor *actor);
static void RailActorActionCommand_InitTurn(FieldActor *actor, u32 dir);
static void RailActorActionCommand_InitMove(FieldActor *actor, u32 dir, u32 speed, u32 drawStatus);
static void RailActorActionCommand_InitWait(FieldActor *actor, u32 dir, u32 frames, u32 drawStatus);
static void RailActorActionCommand_InitJump(FieldActor *actor, u32 dir, u32 speed, u32 timer, u16 drawStatus,
                                            s16 height, u16 step, u32 se);

// The direction an actor on the rails faces, by the sixteenth of a turn from the camera angle to its way along the rail
static const u8 FACE_DIRS_BY_ANGLE[16] = { 1, 3, 3, 3, 3, 3, 3, 0, 0, 2, 2, 2, 2, 2, 2, 1 };

void FieldActorG3DSystem_Create(MMSystem *system, FieldG3DObjSystem *g3dObjSystem) {
    HeapID heapId = FieldActorSystem_GetFieldHeapID(system);
    ActorG3DSystem *sys = GFL_HeapAllocate(heapId, sizeof(ActorG3DSystem), TRUE, "fldmmdl_g3dobj.c", 72);

    sys->system = system;
    sys->objSystem = g3dObjSystem;
    sys->count = GetActorLimit(system);
    FieldActorG3DSystem_InitEntries(sys, heapId);
    FieldActorSystem_BindActorG3DSystem(system, sys);
}

void FieldActorG3DSystem_Delete(MMSystem *system) {
    ActorG3DSystem *sys = FieldActorSystem_GetActorG3DSystem(system);

    FieldActorG3DSystem_FreeEntries(sys);
    GFL_HeapFree(sys);
}

FieldG3DObjSystem *FieldActor_GetG3DObjSystem(FieldActor *actor) {
    ActorG3DSystem *sys = FieldActorSystem_GetActorG3DSystem(GetActorMModelSystem(actor));

    return sys->objSystem;
}

static void FieldActorG3DSystem_InitEntries(ActorG3DSystem *sys, HeapID heapId) {
    int i;

    sys->entries = GFL_HeapAllocate(heapId, sys->count * sizeof(ActorG3DEntry), TRUE, "fldmmdl_g3dobj.c", 127);
    for (i = 0; i < sys->count; i++) {
        sys->entries[i].objCode = RESOURCE_NONE;
    }
}

static void FieldActorG3DSystem_FreeEntries(ActorG3DSystem *sys) {
    int i;
    ActorG3DEntry *entry = sys->entries;

    for (i = 0; i < sys->count; i++, entry++) {
        if (entry->objCode != RESOURCE_NONE) {
            FieldG3DObjSystem_FreeResourceGroup(sys->objSystem, entry->resourceGroup);
        }
    }
    GFL_HeapFree(sys->entries);
}

static u16 FieldActorG3DSystem_RegistObj(ActorG3DSystem *sys, u16 objCode, u16 resourceGroup) {
    int i;
    ActorG3DEntry *entry = sys->entries;

    for (i = 0; i < sys->count; i++, entry++) {
        if (entry->objCode == RESOURCE_NONE) {
            entry->objCode = objCode;
            entry->resourceGroup = resourceGroup;
            return i;
        }
    }
    return 0;
}

static u16 FieldActorG3DSystem_FindResourceGroup(ActorG3DSystem *sys, u16 objCode) {
    int i;
    ActorG3DEntry *entry = sys->entries;

    for (i = 0; i < sys->count; i++, entry++) {
        if (entry->objCode == objCode) {
            return entry->resourceGroup;
        }
    }
    return RESOURCE_NONE;
}

static u16 FieldActorSystem_SetupG3DObj(MMSystem *system, ActorG3DSystem *sys, u16 objCode,
                                        const FieldActorResourceGroup *group) {
    FieldG3DObjResourceRequest req;
    ArcTool *arc = GetMMSystemDataArcHandle(system);
    int i;
    u16 resourceGroup;

    FieldG3DObjResourceRequest_Clear(&req);
    if (group->resource1 != RESOURCE_NONE) {
        FieldG3DObjResourceRequest_SetModel(&req, arc, group->resource1);
    }
    if (group->resource2 != RESOURCE_NONE) {
        FieldG3DObjResourceRequest_SetModel(&req, arc, group->resource2);
    }
    FieldG3DObjResourceRequest_SetAnimArc(&req, arc);
    for (i = 0; i < 3; i++) {
        if (group->animations[i] != RESOURCE_NONE) {
            FieldG3DObjResourceRequest_AddAnim(&req, group->animations[i]);
        }
    }
    resourceGroup = FieldG3DObjSystem_AddResourceGroup(sys->objSystem, &req, FALSE);
    FieldActorG3DSystem_RegistObj(sys, objCode, resourceGroup);
    return resourceGroup;
}

static void FieldActorG3DSystem_UnloadObjCode(ActorG3DSystem *sys, u16 objCode) {
    int i;
    ActorG3DEntry *entry = sys->entries;

    for (i = 0; i < sys->count; i++, entry++) {
        if (entry->objCode == objCode) {
            FieldG3DObjSystem_FreeResourceGroup(sys->objSystem, entry->resourceGroup);
            entry->objCode = RESOURCE_NONE;
            return;
        }
    }
}

u16 FieldActorG3DSystem_AddObj(FieldActor *actor) {
    const FieldActorConfig *info = GetActorMdlInfo(actor);
    MMSystem *system = GetActorMModelSystem(actor);
    ActorG3DSystem *sys = FieldActorSystem_GetActorG3DSystem(system);
    u16 resourceGroup = FieldActorG3DSystem_FindResourceGroup(sys, info->uid);

    if (resourceGroup == RESOURCE_NONE) {
        resourceGroup = FieldActorSystem_SetupG3DObj(system, sys, info->uid, GetNPCMdlInfoG3DRscGroup(info));
    }
    return FieldG3DObjSystem_AddObj(sys->objSystem, resourceGroup, 0, NULL);
}

void FieldActorG3DSystem_DelObj(FieldActor *actor, u16 objIdx) {
    ActorG3DSystem *sys = FieldActorSystem_GetActorG3DSystem(GetActorMModelSystem(actor));
    u16 objCode = FieldActor_GetObjCode(actor);

    FieldG3DObjSystem_FreeObj(sys->objSystem, objIdx);
    if (!FieldActor_CheckObjCodeShared(actor, objCode)) {
        FieldActorG3DSystem_UnloadObjCode(sys, objCode);
    }
}

void RailActor_InitMove(FieldActor *actor) {
    FieldActor_CallMoveInitProc(actor);
    SetActorFlag(actor, 2);
}

void RailActor_UpdateMove(FieldActor *actor) {
    if (CheckActorMMSystemFlag(actor, 2) == 0) {
        RailActor_UpdateAttributeBeforeMove(actor);
        RailActor_ProcMoveStartFirst(actor);
        if (CheckActorMovementFlag(actor, 0x200)) {
            FieldActionCommandTCB_RunCmds(actor);
        } else if (IsActorMovementDisabled(actor) == FALSE) {
            if (RailActor_CheckMoveStart(actor) == TRUE) {
                FieldActor_CallMoveProc(actor);
            }
        }
        RailActor_ProcMoveStartSecond(actor);
        RailActor_ProcMoveEnd(actor);
    }
}

u32 RailActor_GetLocationAttribute(FieldActor *actor, const RailPosition *pos) {
    return FieldNoGridMapper_GetTileAtPosition(FieldActorSystem_GetNoGridMapper(GetActorMModelSystem(actor)), pos);
}

u8 RailActor_GetDirectionByAngle(FieldActor *actor, int angle) {
    VecFx16 vec;
    int diff;

    RailActor_GetDrawOffsetByDirection(actor, GetActorFaceDirection(actor), &vec);
    vec.y = 0;
    VEC_Fx16Normalize(&vec, &vec);
    diff = FX_Atan2Idx(vec.x, vec.z) - angle;
    if (diff < 0) {
        diff += 0x10000;
    }
    return FACE_DIRS_BY_ANGLE[diff >> 12];
}

static BOOL RailActor_CheckMoveStart(FieldActor *actor) {
    if (IsActorFlag16(actor) == TRUE) {
        return TRUE;
    }
    if (CheckActorMovementFlag(actor, 0x800) == FALSE) {
        return TRUE;
    }
    GetActorMoveCode(actor);
    return TRUE;
}

static void RailActor_UpdateAttributeBeforeMove(FieldActor *actor) {
    if (CheckActorMovementFlag(actor, 0x800)) {
        if (RailActor_CacheTerrain(actor) == TRUE) {
            FieldActor_SetMoveStart(actor);
        }
    }
}

static void RailActor_ProcMoveStartFirst(FieldActor *actor) {
    if (CheckActorMovementFlag(actor, 0x20)) {
        RailActor_MapAttributeProcMoveStartFirst(actor);
    }
    ClearActorMovementFlag(actor, 0xa0);
}

static void RailActor_ProcMoveStartSecond(FieldActor *actor) {
    if (CheckActorMovementFlag(actor, 0x80)) {
        RailActor_MapAttributeProcMoveStartJumpSecond(actor);
    } else if (CheckActorMovementFlag(actor, 0x20)) {
        RailActor_MapAttributeProcMoveStartSecond(actor);
    }
    ClearActorMovementFlag(actor, 0xa0);
}

static void RailActor_ProcMoveEnd(FieldActor *actor) {
    if (CheckActorMovementFlag(actor, 0x100)) {
        RailActor_MapAttributeProcMoveEndJump(actor);
    } else if (CheckActorMovementFlag(actor, 0x40)) {
        RailActor_MapAttributeProcMoveEnd(actor);
    }
    ClearActorMovementFlag(actor, 0x140);
}

static BOOL RailActor_CacheTerrain(FieldActor *actor) {
    u32 origYTile = TILE_TYPE_NONE;
    u32 tile = TILE_TYPE_NONE;

    if (!FieldActor_IsMapAttributeDisabled(actor)) {
        NoGridMapper *mapper = FieldActorSystem_GetNoGridMapper(GetActorMModelSystem(actor));
        RailPosition origYPosition;
        RailPosition pos;

        GetActorRailPosition(actor, &pos);
        RailActor_GetNowLocation(actor, &origYPosition);
        origYTile = FieldNoGridMapper_GetTileAtPosition(mapper, &origYPosition);
        tile = FieldNoGridMapper_GetTileAtPosition(mapper, &pos);
    }
    SetCachedOrigYTileUnderActor(actor, origYTile);
    SetCachedTileUnderActor(actor, tile);
    if (tile == TILE_TYPE_NONE) {
        SetActorMovementFlag(actor, 0x800);
        return FALSE;
    }
    ClearActorMovementFlag(actor, 0x800);
    return TRUE;
}

static void RailActor_MapAttributeProcMoveStartFirst(FieldActor *actor) {
    if (RailActor_CacheTerrain(actor) && FieldActor_IsDrawReady(actor) == TRUE) {
        u32 tile = GetCachedTileUnderActor(actor);
        u32 origYTile = GetCachedOrigYTileUnderActor(actor);
        const FieldActorConfig *info = GetActorMdlInfo(actor);

        RailActor_MapAttributeGrassProc0(actor, tile, origYTile, info);
        RailActor_MapAttributeShadowProc(actor, tile, origYTile, info);
        RailActor_StartReflection(actor, tile, origYTile, info);
        RailActor_UpdateShadowGroup(actor, tile, origYTile, info);
    }
}

static void RailActor_MapAttributeProcMoveStartSecond(FieldActor *actor) {
    if (RailActor_CacheTerrain(actor) && FieldActor_IsDrawReady(actor) == TRUE) {
        u32 tile = GetCachedTileUnderActor(actor);
        u32 origYTile = GetCachedOrigYTileUnderActor(actor);
        const FieldActorConfig *info = GetActorMdlInfo(actor);

        RailActor_MapAttributeGrassProc12(actor, tile, origYTile, info);
        RailActor_MapAttributeFootMarkProc1(actor, tile, origYTile, info);
        RailActor_EnsureShadow(actor, tile, origYTile, info);
        RailActor_StartReflection(actor, tile, origYTile, info);
        RailActor_UpdateShadowGroup(actor, tile, origYTile, info);
    }
}

static void RailActor_MapAttributeProcMoveStartJumpSecond(FieldActor *actor) {
    if (RailActor_CacheTerrain(actor) && FieldActor_IsDrawReady(actor) == TRUE) {
        u32 tile = GetCachedTileUnderActor(actor);
        u32 origYTile = GetCachedOrigYTileUnderActor(actor);
        const FieldActorConfig *info = GetActorMdlInfo(actor);

        RailActor_EnsureShadow(actor, tile, origYTile, info);
        RailActor_StartReflection(actor, tile, origYTile, info);
        RailActor_UpdateShadowGroup(actor, tile, origYTile, info);
    }
}

static void RailActor_MapAttributeProcMoveEnd(FieldActor *actor) {
    if (RailActor_CacheTerrain(actor) && FieldActor_IsDrawReady(actor) == TRUE) {
        u32 tile = GetCachedTileUnderActor(actor);
        u32 origYTile = GetCachedOrigYTileUnderActor(actor);
        const FieldActorConfig *info = GetActorMdlInfo(actor);

        RailActor_ClearReflectionIfOffTile(actor, tile, origYTile, info);
        func_ov036_02194dec(actor, tile, origYTile, info);
        RailActor_UpdateShadowGroup(actor, tile, origYTile, info);
    }
}

static void RailActor_MapAttributeProcMoveEndJump(FieldActor *actor) {
    if (RailActor_CacheTerrain(actor) && FieldActor_IsDrawReady(actor) == TRUE) {
        u32 tile = GetCachedTileUnderActor(actor);
        u32 origYTile = GetCachedOrigYTileUnderActor(actor);
        const FieldActorConfig *info = GetActorMdlInfo(actor);

        RailActor_ClearReflectionIfOffTile(actor, tile, origYTile, info);
        func_ov036_02194dec(actor, tile, origYTile, info);
        RailActor_MapAttributeGrassProc12(actor, tile, origYTile, info);
        RailActor_MapAttributeLandingDustProc(actor, tile, origYTile, info);
        RailActor_UpdateShadowGroup(actor, tile, origYTile, info);
    }
}

static void RailActor_MapAttributeGrassProc0(FieldActor *actor, u32 tile, u32 origYTile, const FieldActorConfig *info) {
    if (GetTileFlags(tile) & 0x20) {
        GrassTask_Start(FieldActor_GetFieldEffects(actor), actor, FALSE, 0);
    }
}

static void RailActor_MapAttributeGrassProc12(FieldActor *actor, u32 tile, u32 origYTile,
                                              const FieldActorConfig *info) {
    if (tile != TILE_TYPE_NONE && (GetTileFlags(tile) & 0x20)) {
        GrassTask_Start(FieldActor_GetFieldEffects(actor), actor, TRUE, 0);
    }
}

static void RailActor_MapAttributeFootMarkProc1(FieldActor *actor, u32 tile, u32 origYTile,
                                                const FieldActorConfig *info) {
    if (origYTile != TILE_TYPE_NONE && (GetTileFlags(origYTile) & 0x8)) {
        FieldEffects *effects = FieldActor_GetFieldEffects(actor);
        u32 kind = 0;

        if (info->footprintType == 2) {
            kind = 1;
        }
        Footmark_SetActor(actor, effects, kind);
    }
}

static void RailActor_MapAttributeShadowProc(FieldActor *actor, u32 tile, u32 origYTile, const FieldActorConfig *info) {
    RailActor_EnsureShadow(actor, tile, origYTile, info);
}

static void RailActor_EnsureShadow(FieldActor *actor, u32 tile, u32 origYTile, const FieldActorConfig *info) {
    if (FieldActorSystem_AreShadowsEnabled(GetActorMModelSystem(actor))) {
        if (!CheckActorMovementFlag(actor, 0x4000)) {
            FieldEffectShadow_Start(actor, FieldActor_GetFieldEffects(actor));
            SetActorMovementFlag(actor, 0x4000);
        }
    }
}

static void func_ov036_02194dec(FieldActor *actor, u32 tile, u32 origYTile, const FieldActorConfig *info) {
}

static void RailActor_MapAttributeLandingDustProc(FieldActor *actor, u32 tile, u32 origYTile,
                                                  const FieldActorConfig *info) {
    FieldEffectDust_StartFacing(actor, FieldActor_GetFieldEffects(actor));
}

static void RailActor_StartReflection(FieldActor *actor, u32 tile, u32 origYTile, const FieldActorConfig *info) {
    if (info->enableReflections != 0 && !FieldActor_CheckReflectingFlag(actor)) {
        u32 reflectTile = TILE_TYPE_NONE;

        if (tile != TILE_TYPE_NONE) {
            if (GetTileFlags(tile) & 0x40) {
                reflectTile = tile;
            } else {
                tile = FieldActor_GetTileTypeInDirection(actor, 1);
                if (GetTileFlags(tile) & 0x40) {
                    reflectTile = tile;
                }
            }
            if (reflectTile != TILE_TYPE_NONE) {
                FieldEffects *effects = FieldActor_GetFieldEffects(actor);
                MMSystem *system = GetActorMModelSystem(actor);

                FieldActor_SetReflectingFlag(actor, TRUE);
                ReflectTask_SetActor(system, actor, effects, 1);
            }
        }
    }
}

static void RailActor_ClearReflectionIfOffTile(FieldActor *actor, u32 tile, u32 origYTile,
                                               const FieldActorConfig *info) {
    if (info->enableReflections != 0 && FieldActor_CheckReflectingFlag(actor)) {
        u32 reflectTile = FieldActor_GetTileTypeInDirection(actor, 1);

        if (reflectTile == TILE_TYPE_NONE) {
            FieldActor_SetReflectingFlag(actor, FALSE);
            return;
        }
        if (!(GetTileFlags(reflectTile) & 0x40)) {
            FieldActor_SetReflectingFlag(actor, FALSE);
        }
    }
}

static void RailActor_UpdateShadowGroup(FieldActor *actor, u32 tile, u32 origYTile, const FieldActorConfig *info) {
    if (GetTileFlags(tile) & 0x100) {
        FieldActor_SetShadowGroup(actor, 1);
    } else {
        FieldActor_SetShadowGroup(actor, 0);
    }
}

static FieldEffects *FieldActor_GetFieldEffects(FieldActor *actor) {
    return Field_GetFieldEffects(GetMMSystemField(GetActorMModelSystem(actor)));
}

BOOL RailActor_AcSetActionCommandEnd(FieldActor *actor) {
    SetActorMovementFlag(actor, 0x400);
    return FALSE;
}

BOOL RailActor_AcNextState(FieldActor *actor) {
    FieldActor_NextActionCommandState(actor);
    return TRUE;
}

static void RailActorActionCommand_InitTurn(FieldActor *actor, u32 dir) {
    CheckSetActorFaceDirection(actor, dir);
    FieldActor_SetDrawStatus(actor, DRAW_STATUS_STOP);
    SetActorInitialGPositionToNowGPosition(actor);
    FieldActor_NextActionCommandState(actor);
}

BOOL RailActor_AcFaceU(FieldActor *actor) {
    RailActorActionCommand_InitTurn(actor, DIR_UP);
    return TRUE;
}

BOOL RailActor_AcFaceD(FieldActor *actor) {
    RailActorActionCommand_InitTurn(actor, DIR_DOWN);
    return TRUE;
}

BOOL RailActor_AcFaceL(FieldActor *actor) {
    RailActorActionCommand_InitTurn(actor, DIR_LEFT);
    return TRUE;
}

BOOL RailActor_AcFaceR(FieldActor *actor) {
    RailActorActionCommand_InitTurn(actor, DIR_RIGHT);
    return TRUE;
}

static void RailActorActionCommand_InitMove(FieldActor *actor, u32 dir, u32 speed, u32 drawStatus) {
    RailActor_SetMoveRequest(actor, dir, speed);
    RailActor_SetGridPositionByDirection(actor, dir);
    ChangeActorDirection(actor, dir);
    FieldActor_SetDrawStatus(actor, drawStatus);
    SetActorMovementFlag(actor, 0x20);
    FieldActor_NextActionCommandState(actor);
}

BOOL RailActor_AcWalk1(FieldActor *actor) {
    VecFx32 pos;
    RailUnit *unit = FieldActor_GetRailUnit(actor);

    RailActor_UpdateRailWork(actor);
    RailUnit_GetCalculationPosition(unit, &pos);
    SetActorWPositionValue(actor, &pos);
    if (RailUnit_IsMovePending(unit)) {
        return FALSE;
    }
    SetActorMovementFlag(actor, 0x440);
    FieldActor_SetDrawStatus(actor, DRAW_STATUS_STOP);
    FieldActor_NextActionCommandState(actor);
    return FALSE;
}

BOOL RailActor_AcWalkEnd(FieldActor *actor) {
    FieldActor_SetDrawStatus(actor, DRAW_STATUS_STOP);
    return FALSE;
}

BOOL RailActor_AcWalkU16F0(FieldActor *actor) {
    RailActorActionCommand_InitMove(actor, DIR_UP, 16, DRAW_STATUS_WALK_16F);
    return TRUE;
}
BOOL RailActor_AcWalkD16F0(FieldActor *actor) {
    RailActorActionCommand_InitMove(actor, DIR_DOWN, 16, DRAW_STATUS_WALK_16F);
    return TRUE;
}
BOOL RailActor_AcWalkL16F0(FieldActor *actor) {
    RailActorActionCommand_InitMove(actor, DIR_LEFT, 16, DRAW_STATUS_WALK_16F);
    return TRUE;
}
BOOL RailActor_AcWalkR16F0(FieldActor *actor) {
    RailActorActionCommand_InitMove(actor, DIR_RIGHT, 16, DRAW_STATUS_WALK_16F);
    return TRUE;
}
BOOL RailActor_AcWalkU8F0(FieldActor *actor) {
    RailActorActionCommand_InitMove(actor, DIR_UP, 8, DRAW_STATUS_WALK_8F);
    return TRUE;
}
BOOL RailActor_AcWalkD8F0(FieldActor *actor) {
    RailActorActionCommand_InitMove(actor, DIR_DOWN, 8, DRAW_STATUS_WALK_8F);
    return TRUE;
}
BOOL RailActor_AcWalkL8F0(FieldActor *actor) {
    RailActorActionCommand_InitMove(actor, DIR_LEFT, 8, DRAW_STATUS_WALK_8F);
    return TRUE;
}
BOOL RailActor_AcWalkR8F0(FieldActor *actor) {
    RailActorActionCommand_InitMove(actor, DIR_RIGHT, 8, DRAW_STATUS_WALK_8F);
    return TRUE;
}
BOOL RailActor_AcWalkU4F0(FieldActor *actor) {
    RailActorActionCommand_InitMove(actor, DIR_UP, 4, DRAW_STATUS_WALK_4F);
    return TRUE;
}
BOOL RailActor_AcWalkD4F0(FieldActor *actor) {
    RailActorActionCommand_InitMove(actor, DIR_DOWN, 4, DRAW_STATUS_WALK_4F);
    return TRUE;
}
BOOL RailActor_AcWalkL4F0(FieldActor *actor) {
    RailActorActionCommand_InitMove(actor, DIR_LEFT, 4, DRAW_STATUS_WALK_4F);
    return TRUE;
}
BOOL RailActor_AcWalkR4F0(FieldActor *actor) {
    RailActorActionCommand_InitMove(actor, DIR_RIGHT, 4, DRAW_STATUS_WALK_4F);
    return TRUE;
}
BOOL RailActor_AcWalkU2F0(FieldActor *actor) {
    RailActorActionCommand_InitMove(actor, DIR_UP, 2, DRAW_STATUS_WALK_2F);
    return TRUE;
}
BOOL RailActor_AcWalkD2F0(FieldActor *actor) {
    RailActorActionCommand_InitMove(actor, DIR_DOWN, 2, DRAW_STATUS_WALK_2F);
    return TRUE;
}
BOOL RailActor_AcWalkL2F0(FieldActor *actor) {
    RailActorActionCommand_InitMove(actor, DIR_LEFT, 2, DRAW_STATUS_WALK_2F);
    return TRUE;
}
BOOL RailActor_AcWalkR2F0(FieldActor *actor) {
    RailActorActionCommand_InitMove(actor, DIR_RIGHT, 2, DRAW_STATUS_WALK_2F);
    return TRUE;
}
BOOL RailActor_AcDashU4F0(FieldActor *actor) {
    RailActorActionCommand_InitMove(actor, DIR_UP, 4, DRAW_STATUS_ANIM_10);
    return TRUE;
}
BOOL RailActor_AcDashD4F0(FieldActor *actor) {
    RailActorActionCommand_InitMove(actor, DIR_DOWN, 4, DRAW_STATUS_ANIM_10);
    return TRUE;
}
BOOL RailActor_AcDashL4F0(FieldActor *actor) {
    RailActorActionCommand_InitMove(actor, DIR_LEFT, 4, DRAW_STATUS_ANIM_10);
    return TRUE;
}
BOOL RailActor_AcDashR4F0(FieldActor *actor) {
    RailActorActionCommand_InitMove(actor, DIR_RIGHT, 4, DRAW_STATUS_ANIM_10);
    return TRUE;
}
static void RailActorActionCommand_InitWait(FieldActor *actor, u32 dir, u32 frames, u32 drawStatus) {
    ActorWaitWork *work = FieldActor_InitMoveCommandWork(actor, sizeof(ActorWaitWork));

    work->drawStatus = drawStatus;
    work->wait = frames;
    CheckSetActorFaceDirection(actor, dir);
    FieldActor_SetDrawStatus(actor, drawStatus);
    SetActorInitialGPositionToNowGPosition(actor);
    FieldActor_NextActionCommandState(actor);
}
BOOL RailActor_AcStayWalk1(FieldActor *actor) {
    ActorWaitWork *work = FieldActor_GetMoveCommandWork(actor);

    work->wait--;
    if (work->wait > 0) {
        return FALSE;
    }
    SetActorMovementFlag(actor, 0x400);
    FieldActor_SetDrawStatus(actor, DRAW_STATUS_STOP);
    FieldActor_NextActionCommandState(actor);
    return TRUE;
}
BOOL RailActor_AcStayWalkU32F0(FieldActor *actor) {
    RailActorActionCommand_InitWait(actor, DIR_UP, 32, DRAW_STATUS_WALK_32F);
    return TRUE;
}
BOOL RailActor_AcStayWalkD32F0(FieldActor *actor) {
    RailActorActionCommand_InitWait(actor, DIR_DOWN, 32, DRAW_STATUS_WALK_32F);
    return TRUE;
}
BOOL RailActor_AcStayWalkL32F0(FieldActor *actor) {
    RailActorActionCommand_InitWait(actor, DIR_LEFT, 32, DRAW_STATUS_WALK_32F);
    return TRUE;
}
BOOL RailActor_AcStayWalkR32F0(FieldActor *actor) {
    RailActorActionCommand_InitWait(actor, DIR_RIGHT, 32, DRAW_STATUS_WALK_32F);
    return TRUE;
}
BOOL RailActor_AcStayWalkU16F0(FieldActor *actor) {
    RailActorActionCommand_InitWait(actor, DIR_UP, 16, DRAW_STATUS_WALK_16F);
    return TRUE;
}
BOOL RailActor_AcStayWalkD16F0(FieldActor *actor) {
    RailActorActionCommand_InitWait(actor, DIR_DOWN, 16, DRAW_STATUS_WALK_16F);
    return TRUE;
}
BOOL RailActor_AcStayWalkL16F0(FieldActor *actor) {
    RailActorActionCommand_InitWait(actor, DIR_LEFT, 16, DRAW_STATUS_WALK_16F);
    return TRUE;
}
BOOL RailActor_AcStayWalkR16F0(FieldActor *actor) {
    RailActorActionCommand_InitWait(actor, DIR_RIGHT, 16, DRAW_STATUS_WALK_16F);
    return TRUE;
}
BOOL RailActor_AcStayWalkU8F0(FieldActor *actor) {
    RailActorActionCommand_InitWait(actor, DIR_UP, 8, DRAW_STATUS_WALK_8F);
    return TRUE;
}
BOOL RailActor_AcStayWalkD8F0(FieldActor *actor) {
    RailActorActionCommand_InitWait(actor, DIR_DOWN, 8, DRAW_STATUS_WALK_8F);
    return TRUE;
}
BOOL RailActor_AcStayWalkL8F0(FieldActor *actor) {
    RailActorActionCommand_InitWait(actor, DIR_LEFT, 8, DRAW_STATUS_WALK_8F);
    return TRUE;
}
BOOL RailActor_AcStayWalkR8F0(FieldActor *actor) {
    RailActorActionCommand_InitWait(actor, DIR_RIGHT, 8, DRAW_STATUS_WALK_8F);
    return TRUE;
}
BOOL RailActor_AcStayWalkU2F0(FieldActor *actor) {
    RailActorActionCommand_InitWait(actor, DIR_UP, 2, DRAW_STATUS_WALK_2F);
    return TRUE;
}
BOOL RailActor_AcStayWalkD2F0(FieldActor *actor) {
    RailActorActionCommand_InitWait(actor, DIR_DOWN, 2, DRAW_STATUS_WALK_2F);
    return TRUE;
}
BOOL RailActor_AcStayWalkL2F0(FieldActor *actor) {
    RailActorActionCommand_InitWait(actor, DIR_LEFT, 2, DRAW_STATUS_WALK_2F);
    return TRUE;
}
BOOL RailActor_AcStayWalkR2F0(FieldActor *actor) {
    RailActorActionCommand_InitWait(actor, DIR_RIGHT, 2, DRAW_STATUS_WALK_2F);
    return TRUE;
}
BOOL RailActor_AcStayWalkU4F0(FieldActor *actor) {
    RailActorActionCommand_InitWait(actor, DIR_UP, 4, DRAW_STATUS_WALK_4F);
    return TRUE;
}
BOOL RailActor_AcStayWalkD4F0(FieldActor *actor) {
    RailActorActionCommand_InitWait(actor, DIR_DOWN, 4, DRAW_STATUS_WALK_4F);
    return TRUE;
}
BOOL RailActor_AcStayWalkL4F0(FieldActor *actor) {
    RailActorActionCommand_InitWait(actor, DIR_LEFT, 4, DRAW_STATUS_WALK_4F);
    return TRUE;
}
BOOL RailActor_AcStayWalkR4F0(FieldActor *actor) {
    RailActorActionCommand_InitWait(actor, DIR_RIGHT, 4, DRAW_STATUS_WALK_4F);
    return TRUE;
}
static void RailActorActionCommand_InitJump(FieldActor *actor, u32 dir, u32 speed, u32 timer, u16 drawStatus,
                                            s16 height, u16 step, u32 se) {
    ActorRailJumpWork *work = FieldActor_InitMoveCommandWork(actor, sizeof(ActorRailJumpWork));

    work->dir = dir;
    work->speed = speed;
    work->timer = timer;
    work->drawStatus = drawStatus;
    work->height = height;
    work->step = step;
    if (speed == 0) {
        SetActorInitialGPositionToNowGPosition(actor);
    } else {
        RailActor_SetMoveRequest(actor, dir, 8);
        RailActor_SetGridPositionByDirection(actor, dir);
    }
    SetActorMovementFlag(actor, 0xa0);
    ChangeActorDirection(actor, dir);
    FieldActor_SetDrawStatus(actor, drawStatus);
    FieldActor_NextActionCommandState(actor);
    if (se != 0) {
        GFL_SoundSEPlay(se);
    }
}

void RailActorActionCommand_InitJumpWithSe(FieldActor *actor, u16 dir, u32 speed, u32 timer, u16 drawStatus, s16 height,
                                           u16 step) {
    RailActorActionCommand_InitJump(actor, dir, speed, timer, drawStatus, height, step, SEQ_SE_DANSA);
}
