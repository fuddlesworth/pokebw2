// The ROM names this file fldmmdl.c.
#include "types.h"
#include "constants/arc.h"
#include "constants/obj_codes.h"
#include "field/actor/actor.h"
#include "field/actor/actor_internal.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "gfl/task/task_tcb.h"
#include "nitro/fx.h"
#include "nitro/os.h"
#include "system/game/game_event_work.h"
#include "system/player/player_action_perms.h"
#include "system/zone/zone_data.h"

// The field actors (the ROM's fldmmdl.c, by the file name that its allocations pass): the system that holds them, their
// creation from a zone's entities, their state, and the saved positions of the strength boulders. swan's names here are
// in English: its MMDL is FieldActor and its BlAct BillboardActor

// The grid coordinate of a world coordinate
#define POSITION_TO_GRID(pos) ((s16)(((pos) >> 4) / FX32_ONE))

// An object code of no actor
#define OBJCODE_NONE 0xffff
// The work value of OBJ_CODE_WORK_00, the first of the object codes that stand for the object code in a work value
#define WORK_OBJCODE_FIRST 0x4020

// The configs that the cache can hold
#define CONFIG_CACHE_MAX 26

// The slot of a boulder that has none in the table
#define STRENGTH_ROCK_SLOT_NONE 80

// A boulder whose position is saved, by the zone and the ID of its actor
typedef struct {
    u16 zoneId;
    u16 uid;
    u16 slot;
    u16 unk6;
} StrengthRockSlot;

// The actors on a grid position
typedef struct {
    s32 count;
    FieldActor *actors[16];
} FieldActorList;

static void FieldActorSystem_FreeFieldResources(MMSystem *system);
static FieldActor *CreateNewActorByEntity(MMSystem *system, const ZoneNPC *npc, s32 zoneId, EventWork *eventWork);
static void LoadZoneNPCParamsToActor(FieldActor *actor, const ZoneNPC *npc);
static void SetupNPCPositionBasic(FieldActor *actor, const ZoneNPC *npc);
static void LoadActorParamsByZoneNPC(FieldActor *actor, const ZoneNPC *npc, EventWork *eventWork, MMSystem *system);
static void SetupActorOnRailIfRail(FieldActor *actor, const ZoneNPC *npc, u32 unused);
static void InitActorZoneNPCGridPositon(FieldActor *actor, const ZoneNPC *npc);
static void InitNewActor(FieldActor *actor, MMSystem *system, s32 zoneId);
static void SetAllActorDirectionToDefault(FieldActor *actor);
static void UpdateActorMoveCodeExecutor(FieldActor *actor);
static void FieldActor_SetupMoveCode(MMSystem *system, FieldActor *actor);
static void FieldActor_InitMoveProc(MMSystem *system, FieldActor *actor);
static void FieldActor_UpdateMoveProc(FieldActor *actor);
static void FieldActor_Update(FieldActor *actor);
static void FieldActor_UpdateTask(TCB *tcb, void *data);
static void FieldActor_UpdateDraw(FieldActor *actor);
static void FieldActorSystem_SetFlag(MMSystem *system, u32 flag);
static void ClearMMSystemFlag(MMSystem *system, u32 flag);
static void IncrementMMSystemActorCount(MMSystem *system);
static void FieldActorSystem_DecrementActorCount(MMSystem *system);
static void SetFieldActorUID(FieldActor *actor, u16 uid);
static void SetActorZoneID(FieldActor *actor, u16 zoneId);
static void FieldActor_SetObjCode(FieldActor *actor, u16 objCode);
static void SetActorMoveCode(FieldActor *actor, u16 moveCode);
static void SetActorSpawnFlag(FieldActor *actor, u16 flag);
static BOOL GetActorSCRIDIsMinusOne(FieldActor *actor);
static void FieldActor_CallMoveReturnProc(FieldActor *actor);
static void FieldActor_InvokeOnCreateCallback(FieldActor *actor);
static void FieldActor_InvokeSuspendCallback(FieldActor *actor);
static void FieldActor_InvokeWakeUpCallback(FieldActor *actor);
static void SetActorDefaultGPositionX(FieldActor *actor, s16 x);
static void SetActorDefaultGPositionY(FieldActor *actor, s16 y);
static void SetActorDefaultGPositionZ(FieldActor *actor, s16 z);
static BOOL FieldActorSystem_IsDrawInited(MMSystem *system);
static void FieldActor_SetDrawCreated(FieldActor *actor);
static void FieldActor_ClearDrawCreated(FieldActor *actor);
static void SetActorIsNonInteractibleFlag(FieldActor *actor, BOOL value);
static BOOL checkBit11Set(FieldActor *actor);
static BOOL isBit19Set(FieldActor *actor);
static BOOL FieldActor_IsForceOffShadow(FieldActor *actor);
static s32 GetAllActorsOverGPosition(MMSystem *system, s16 x, s16 z, BOOL checkInit, FieldActorList *list);
static FieldActor *GetPtrToFirstFreeActorSlot(MMSystem *system);
static void FieldActor_AddTask(FieldActor *actor, MMSystem *system);
static void FieldActor_CreateDraw(FieldActor *actor);
static void FieldActor_LoadVTable(FieldActor *actor);
static void FieldActor_ClearEffectFlags(FieldActor *actor);
static void FieldActor_Reset(FieldActor *actor);
static void FieldActor_RefreshTerrainEffects(FieldActor *actor);
static void FieldActorSystem_InitConfigArc(MMSystem *system, HeapID heapId);
static void FieldActorSystem_FreeConfigArc(MMSystem *system);
static void LoadInfoForNewActorModelID(MMSystem *system, u16 objCode, FieldActor *actor);
static u16 GetWKOBJCODENPCOBJCODE(EventWork *eventWork, u16 objCode);
static const FieldActorMoveCode *GetMoveCodeExecutorFunction(u16 moveCode);
static const FieldActorSceneNodeVTable *FieldActor_GetMainVTableAddr(u8 sceneNodeType);
static BOOL IsNPCSCRID0xFFFF(const ZoneNPC *npc);
static BOOL CheckNPCSpawnFlag(EventWork *eventWork, u16 flag);
static BOOL IsStrengthRockLastPositionInSaveData(StrengthRockSave *save, s32 slot);
static u16 GetStrengthRockSaveDataPositionSlotID(u16 zoneId, u16 uid);
static u16 GetActorSaveDataPositionSlotID(FieldActor *actor);
static BOOL IsActorLastPositionInSaveData(FieldActor *actor);
static BOOL LoadSaveDataStrengthRockPosition(FieldActor *actor, VecFx32 *pos);

// clang-format off
static StrengthRockSlot RELOADABLE_STRENGTH_ROCKS[] = {
    { 0x13f, 0, 0 },
    { 0x14d, 0, 1 },
    { 0x14d, 1, 2 },
    { 0x14d, 2, 3 },
    { 0x14e, 0, 4 },
    { 0x14e, 1, 5 },
    { 0x14e, 2, 6 },
    { 0x14f, 0, 7 },
    { 0x14f, 1, 8 },
    { 0xe2, 0, 9 },
    { 0xe0, 0, 10 },
    { 0xd8, 0, 11 },
    { 0x172, 0, 12 },
    { 0x172, 1, 13 },
    { 0x17a, 0, 14 },
    { 0x17a, 1, 15 },
    { 0x183, 0, 16 },
    { 0x183, 1, 17 },
    { 0x98, 1, 18 },
    { 0xd0, 0, 19 },
    { 0xe7, 0, 20 },
    { 0xe7, 1, 21 },
    { 0xe7, 3, 22 },
    { 0xe7, 2, 23 },
    { 0x17f, 1, 24 },
    { 0x15a, 1, 25 },
    { 0x1e5, 0, 26 },
    { 0x1e5, 1, 27 },
    { 0x1e5, 2, 28 },
    { 0x1e5, 3, 29 },
    { 0x24b, 0, 30 },
    { 0x24b, 1, 31 },
    { 0x252, 0, 32 },
    { 0x252, 1, 33 },
    { 0x24e, 0, 34 },
    { 0x24e, 1, 35 },
    { 0x24e, 2, 36 },
    { 0x24e, 3, 37 },
    { 0x1db, 10, 38 },
    { 0x1db, 11, 39 },
    { 0x1db, 12, 40 },
    { 0x1db, 13, 41 },
    { 0x1db, 14, 42 },
    { 0x1db, 15, 43 },
    { 0x1fa, 2, 44 },
    { 0x1fa, 3, 45 },
    { 0x1fb, 3, 46 },
    { 0x1fb, 4, 47 },
    { 0x1fc, 4, 48 },
    { 0x1fc, 5, 49 },
    { 0x204, 4, 50 },
    { 0x204, 5, 51 },
    { 0x204, 6, 52 },
    { 0x204, 7, 53 },
    { 0x204, 8, 54 },
    { 0x204, 9, 55 },
    { 0x204, 10, 56 },
    { 0x1da, 12, 57 },
    { 0x1fd, 0, 58 },
    { 0x1fd, 1, 59 },
    { 0x1fd, 2, 60 },
    { 0x1f7, 5, 61 },
    { 0x1f8, 8, 62 },
    { 0x1f8, 9, 63 },
    { 0x1f9, 4, 64 },
    { 0xffff, 0xffff, STRENGTH_ROCK_SLOT_NONE },
};

// clang-format on

MMSystem *FieldActorSystem_Create(HeapID heapId, u32 capacity, StrengthRockSave *save) {
    MMSystem *system = GFL_HeapAllocate(heapId, sizeof(MMSystem), TRUE, "fldmmdl.c", 202);

    system->actorHeap = GFL_HeapAllocate(heapId, capacity * sizeof(FieldActor), TRUE, "fldmmdl.c", 203);
    system->actorCapacity = capacity;
    system->heapId = heapId;
    system->mmodelSave = save;
    system->taskPriority = 0x80;
    system->reflectLights = 1;
    FieldActorSystem_InitConfigArc(system, heapId);
    system->actorConfigCache = GFL_HeapAllocate(heapId, 0x310, TRUE, "fldmmdl.c", 215);
    return system;
}

void FieldActorSystem_Free(MMSystem *system) {
    FieldActorSystem_FreeConfigArc(system);
    GFL_HeapFree(system->actorConfigCache);
    GFL_HeapFree(system->actorHeap);
    GFL_HeapFree(system);
}

void FieldActorSystem_ClearCache(MMSystem *system) {
    MI_CpuFill8(system->actorConfigCache, 0, 0x310);
}

void FieldActorSystem_AttachField(MMSystem *system, HeapID heapId, GameData *gameData, Field *field,
                                  FieldG3DMapper *mapper, NoGridMapper *noGridMapper, FieldColorPostFX *colorPostFx) {
    system->g3dMapper = mapper;
    system->fieldHeapId = heapId;
    system->colorPostFx = colorPostFx;
    system->gameData = gameData;
    system->field = field;
    system->tcbManagerHeap =
        GFL_HeapAllocate(heapId, GFL_TCBManagerCalculationAllocSize(system->actorCapacity), FALSE, "fldmmdl.c", 274);
    system->tcbManager = GFL_TCBManagerCreate(system->actorCapacity, system->tcbManagerHeap);
    system->dataArc = GFL_ArcSystemCreateFileHandle(0x30, heapId);
    system->noGridMapper = noGridMapper;
    FieldActorSystem_SetFlag(system, 0x10);
}

static void FieldActorSystem_FreeFieldResources(MMSystem *system) {
    GFL_TCBManagerDelete(system->tcbManager);
    GFL_HeapFree(system->tcbManagerHeap);
    GFL_ArcToolFree(system->dataArc);
    ClearMMSystemFlag(system, 0x10);
}

void FieldActorSystem_DetachField(MMSystem *system) {
    FieldActionCommandTCB_DeleteDrawSystem(system);
    system->cameraAngle = NULL;
    FieldActorSystem_FreeFieldResources(system);
}

void FieldActorSystem_Update(MMSystem *system) {
    GFL_TCBManagerUpdate(system->tcbManager);
    FieldActorSystem_UpdateResourceLoader(system);
}

void FieldActorSystem_FinishAsyncMatLoadSafe(MMSystem *system) {
    if (system->fieldBillboardActor != NULL) {
        FieldActorSystem_FinishAsyncMatLoad(system);
    }
}

void FieldActorSystem_ForceFullSync(MMSystem *system) {
    while (FieldActorSystem_IsAsyncLoadPending(system) == TRUE) {
        FieldActorSystem_Update(system);
        OS_WaitInterrupt(TRUE, 1);
        FieldActorSystem_FinishAsyncMatLoadSafe(system);
    }
}

void FieldActorSystem_InitDraw(MMSystem *system, u16 *cameraAngle) {
    system->cameraAngle = cameraAngle;
    FieldActorSystem_SetDrawInited(system, TRUE);
}

static FieldActor *CreateNewActorByEntity(MMSystem *system, const ZoneNPC *npc, s32 zoneId, EventWork *eventWork) {
    FieldActor *actor;
    ZoneNPC entity = *npc;

    actor = GetPtrToFirstFreeActorSlot(system);
    InitNewActor(actor, system, zoneId);
    LoadActorParamsByZoneNPC(actor, &entity, eventWork, system);
    SetAllActorDirectionToDefault(actor);
    if (IsActorLastPositionInSaveData(actor) == TRUE) {
        SetActorFlag(actor, 0x280);
    }
    if (CheckMMSystemFlag(system, 0x10)) {
        FieldActor_SetupMoveCode(system, actor);
        FieldActor_InitMoveProc(system, actor);
    }
    if (CheckMMSystemFlag(system, 1)) {
        FieldActor_CreateDraw(actor);
    }
    IncrementMMSystemActorCount(GetActorMModelSystem(actor));
    SetupActorOnRailIfRail(actor, &entity, 0);
    return actor;
}

FieldActor *CreateNewActorByEntityNoWKOBJCODE(MMSystem *mmSystem, const ZoneNPC *npc, u32 zoneId) {
    return CreateNewActorByEntity(mmSystem, npc, zoneId, NULL);
}

FieldActor *CreateNewActorByParam(MMSystem *mmSystem, s16 x, s16 z, u16 dir, u16 id, u16 objCode, u16 moveCode,
                                  u32 zoneId) {
    ZoneNPC npc;
    ZoneNPCGridPosition *pos;

    MI_CpuFill8(&npc, 0, sizeof(ZoneNPC));
    npc.uid = id;
    npc.modelId = objCode;
    npc.moveCode = moveCode;
    npc.direction = dir;
    npc.isRail = FALSE;
    pos = &npc.pos.grid;
    pos->x = x;
    pos->z = z;
    return CreateNewActorByEntityNoWKOBJCODE(mmSystem, &npc, zoneId);
}

void SpawnAllZoneNPCs(MMSystem *mmSystem, ZoneNPC *npcs, s32 zoneId, u32 count, EventWork *eventWork) {
    do {
        if (IsNPCSCRID0xFFFF(npcs) == TRUE || CheckNPCSpawnFlag(eventWork, npcs->spawnFlag) == FALSE) {
            CreateNewActorByEntity(mmSystem, npcs, zoneId, eventWork);
        }
        npcs++;
    } while (--count);
}

FieldActor *SpawnZoneNPCByUID(MMSystem *mmSystem, ZoneNPC *npcs, s32 zoneId, u32 count, EventWork *eventWork, u16 uid) {
    // BUG: The actor is not set when no entity has the ID
#ifdef BUGFIX
    FieldActor *actor = NULL;
#else
    FieldActor *actor;
#endif

    do {
        if (IsNPCSCRID0xFFFF(npcs) == FALSE && npcs->uid == uid &&
            CheckNPCSpawnFlag(eventWork, npcs->spawnFlag) == FALSE) {
            actor = CreateNewActorByEntity(mmSystem, npcs, zoneId, eventWork);
            break;
        }
        npcs++;
    } while (--count);
    return actor;
}

static inline void RemoveActorTCB(FieldActor *actor) {
    if (actor->tcb != NULL) {
        GFL_TCBRemove(actor->tcb);
        actor->tcb = NULL;
    }
}

void DeleteActor(FieldActor *actor) {
    if (FieldActorSystem_IsDrawInited(actor->actorSystem)) {
        if (actor->sceneNodeVTable->onDelete != NULL) {
            actor->sceneNodeVTable->onDelete(actor);
        }
    }
    if (actor->flags & 2) {
        if (actor->moveCodeVTable->delete != NULL) {
            actor->moveCodeVTable->delete(actor);
        }
        RemoveActorTCB(actor);
    }
    actor->actorSystem->actorCount--;
    MIi_CpuClear32(0, actor, sizeof(FieldActor));
}

void FieldActorSystem_DeleteAllActors(MMSystem *mmSystem) {
    u32 index = 0;
    FieldActor *actor;

    while (NextActor(mmSystem, &actor, &index)) {
        if (FieldActorSystem_IsDrawInited(mmSystem) == TRUE) {
            if (actor->sceneNodeVTable->onDelete != NULL) {
                actor->sceneNodeVTable->onDelete(actor);
            }
        }
        // The result is not used: the actor's task is not removed here, as DeleteActor does
        CheckActorFlag(actor, 2);
        FieldActorSystem_DecrementActorCount(actor->actorSystem);
        FieldActor_Reset(actor);
    }
}

static void LoadZoneNPCParamsToActor(FieldActor *actor, const ZoneNPC *npc) {
    SetFieldActorUID(actor, npc->uid);
    SetActorMoveCode(actor, npc->moveCode);
    SetActorEvType(actor, npc->evType);
    SetActorSpawnFlag(actor, npc->spawnFlag);
    SetActorSCRID(actor, npc->scriptId);
    actor->defaultDirection = npc->direction;
    actor->motionDirection = npc->direction;
    SetActorUserParam(actor, npc->userParam0, 0);
    SetActorUserParam(actor, npc->userParam1, 1);
    SetActorUserParam(actor, npc->userParam2, 2);
    SetActorAreaW(actor, npc->areaW);
    SetActorAreaH(actor, npc->areaH);
}

static void SetupNPCPositionBasic(FieldActor *actor, const ZoneNPC *npc) {
    if (npc->isRail == FALSE) {
        InitActorZoneNPCGridPositon(actor, npc);
    } else {
        SetRailActorFlag(actor);
    }
}

static void LoadActorParamsByZoneNPC(FieldActor *actor, const ZoneNPC *npc, EventWork *eventWork, MMSystem *system) {
    u16 objCode;
    const FieldActorConfig *config;

    LoadZoneNPCParamsToActor(actor, npc);
    objCode = GetWKOBJCODENPCOBJCODE(eventWork, npc->modelId);
    FieldActor_SetObjCode(actor, objCode);
    LoadInfoForNewActorModelID(system, objCode, actor);
    config = &actor->config;
    if (objCode == OBJ_CODE_185) {
        actor->collisionWidth = npc->userParam0;
        actor->collisionHeight = npc->userParam1;
        if (actor->collisionWidth == 0) {
            actor->collisionWidth++;
        }
        if (actor->collisionHeight == 0) {
            actor->collisionHeight++;
        }
    } else {
        actor->collisionWidth = config->collWidth;
        actor->collisionHeight = config->collHeight;
    }
    actor->modelPositionOffsetX = config->wPositionOffsetX;
    actor->modelPositionOffsetY = config->wPositionOffsetY;
    actor->modelPositionOffsetZ = config->wPositionOffsetZ;
    SetupNPCPositionBasic(actor, npc);
}

static void SetupActorOnRailIfRail(FieldActor *actor, const ZoneNPC *npc, u32 unused) {
    if (npc->isRail == TRUE) {
        InitRailActor(actor, npc);
    }
}

static void InitActorZoneNPCGridPositon(FieldActor *actor, const ZoneNPC *npc) {
    s32 x;
    s32 z;
    s32 gridY;
    fx32 y;
    VecFx32 pos;
    const ZoneNPCGridPosition *gridPosition = &npc->pos.grid;

    if (IsActorLastPositionInSaveData(actor) == FALSE) {
        x = gridPosition->x;
        z = gridPosition->z;
        y = gridPosition->y;
    } else {
        LoadSaveDataStrengthRockPosition(actor, &pos);
        x = (pos.x >> 4) / FX32_ONE;
        z = (pos.z >> 4) / FX32_ONE;
        y = pos.y;
    }
    pos.x = (x << 16) + 0x8000;
    SetActorDefaultGPositionX(actor, gridPosition->x);
    SetActorInitialGPositionX(actor, x);
    SetActorGPositionX(actor, x);
    gridY = (gridPosition->y >> 4) / FX32_ONE;
    SetActorDefaultGPositionY(actor, gridY);
    pos.y = y;
    gridY = (y >> 4) / FX32_ONE;
    SetActorInitialGPositionY(actor, gridY);
    SetActorGPositionY(actor, gridY);
    pos.z = (z << 16) + 0x8000;
    SetActorDefaultGPositionZ(actor, gridPosition->z);
    SetActorInitialGPositionZ(actor, z);
    SetActorGPositionZ(actor, z);
    SetActorWPositionValue(actor, &pos);
}

static void InitNewActor(FieldActor *actor, MMSystem *system, s32 zoneId) {
    actor->actorSystem = system;
    SetActorZoneID(actor, zoneId);
    SetActorFlag(actor, 1);
    SetActorMovementFlag(actor, 0x1800);
    if (GetActorSCRIDIsMinusOne(actor) == TRUE) {
        SetActorIsNonInteractibleFlag(actor, TRUE);
    }
    FieldActor_FreeActionCommand(actor);
}

static void SetAllActorDirectionToDefault(FieldActor *actor) {
    SetActorFaceDirection(actor, GetDefaultActorDirection(actor));
    SetActorMotionDirection(actor, GetDefaultActorDirection(actor));
}

static void UpdateActorMoveCodeExecutor(FieldActor *actor) {
    actor->moveCodeVTable = GetMoveCodeExecutorFunction(GetActorMoveCode(actor));
}

static void FieldActor_SetupMoveCode(MMSystem *system, FieldActor *actor) {
    UpdateActorMoveCodeExecutor(actor);
    FieldActor_AddTask(actor, system);
    SetActorMovementFlag(actor, 0x1820);
}

static void FieldActor_InitMoveProc(MMSystem *system, FieldActor *actor) {
    if (!CheckActorFlag(actor, ACTOR_FLAG_RAIL)) {
        FieldActor_InitMoveProcGrid(actor);
    } else {
        RailActor_InitMove(actor);
    }
}

static void FieldActor_UpdateMoveProc(FieldActor *actor) {
    if (!CheckActorFlag(actor, ACTOR_FLAG_RAIL)) {
        FieldActor_UpdateMoveProcGrid(actor);
    } else {
        RailActor_UpdateMove(actor);
    }
}

void FieldActorSystem_SuspendAllActors(MMSystem *system) {
    u32 index = 0;
    FieldActor *actor;

    if (FieldActorSystem_IsDrawInited(system)) {
        while (NextActor(system, &actor, &index) == TRUE) {
            RemoveActorTCB(actor);
            FieldActor_InvokeSuspendCallback(actor);
            SetActorMovementFlag(actor, 5);
        }
    }
}

void FieldActorSystem_WakeUpAllActors(MMSystem *system) {
    u16 moveCode;
    u32 index = 0;
    FieldActor *actor;

    while (NextActor(system, &actor, &index) == TRUE) {
        moveCode = GetActorMoveCode(actor);
        FieldActor_SetupMoveCode(system, actor);
        if (!CheckActorFlag(actor, 2)) {
            FieldActor_InitMoveProc(system, actor);
        }
        if (moveCode != MOVE_CODE_HIDE_LEAVES && CheckActorMovementFlag(actor, 1)) {
            FieldActor_CallMoveReturnProc(actor);
            ClearActorMovementFlag(actor, 1);
        }
        if (!FieldActor_IsDrawCreated(actor)) {
            FieldActor_CreateDraw(actor);
        }
        if (CheckActorMovementFlag(actor, 4)) {
            FieldActor_InvokeWakeUpCallback(actor);
            ClearActorMovementFlag(actor, 4);
        }
        FieldActor_ClearEffectFlags(actor);
        if (moveCode == MOVE_CODE_HIDE_LEAVES && CheckActorMovementFlag(actor, 1)) {
            FieldActor_CallMoveReturnProc(actor);
            ClearActorMovementFlag(actor, 1);
        }
    }
}

static void FieldActor_Update(FieldActor *actor) {
    FieldActor_UpdateMoveProc(actor);
    if (FieldActor_IsInUse(actor) == TRUE) {
        FieldActor_UpdateDraw(actor);
    }
}

static void FieldActor_UpdateTask(TCB *tcb, void *data) {
    FieldActor_Update(data);
}

static void FieldActor_UpdateDraw(FieldActor *actor) {
    if (FieldActorSystem_IsDrawInited(GetActorMModelSystem(actor)) == TRUE) {
        FieldActionCommandTCB_DrawIfInitialized(actor);
    }
}

BOOL IsAllActorActionCommandFinished(FieldActor *actor) {
    if (!CheckActorFlag(actor, 1)) {
        return FALSE;
    }
    if (CheckActorMovementFlag(actor, 0x10)) {
        return FALSE;
    }
    if (CheckActorMovementFlag(actor, 0x200) && !CheckActorMovementFlag(actor, 0x400)) {
        return FALSE;
    }
    return TRUE;
}

void FieldActor_SetActionCommand(FieldActor *actor, u16 actionCommand) {
    SetNextActorActionCommand(actor, actionCommand);
    FieldActor_SetActionCommandState(actor, 0);
    SetActorMovementFlag(actor, 0x200);
    ClearActorMovementFlag(actor, 0x400);
}

void FieldActor_SetLocalActionCommand(FieldActor *actor, u16 actionCommand) {
    SetNextActorActionCommand(actor, actionCommand);
    FieldActor_SetActionCommandState(actor, 0);
    ClearActorMovementFlag(actor, 0x400);
}

BOOL FieldActor_CheckActionCommandEnd(FieldActor *actor) {
    if (!CheckActorMovementFlag(actor, 0x200)) {
        return TRUE;
    }
    if (CheckActorMovementFlag(actor, 0x400)) {
        return TRUE;
    }
    return FALSE;
}

BOOL FieldActor_EndActionCommand(FieldActor *actor) {
    if (!CheckActorMovementFlag(actor, 0x200)) {
        return TRUE;
    }
    if (!CheckActorMovementFlag(actor, 0x400)) {
        return FALSE;
    }
    ClearActorMovementFlag(actor, 0x600);
    return TRUE;
}

void FieldActor_FreeActionCommand(FieldActor *actor) {
    ClearActorMovementFlag(actor, 0x600);
    SetNextActorActionCommand(actor, 0xff);
    FieldActor_SetActionCommandState(actor, 0);
}

u32 CheckMMSystemFlag(MMSystem *system, u32 flag) {
    return system->flags & flag;
}

static void FieldActorSystem_SetFlag(MMSystem *system, u32 flag) {
    system->flags |= flag;
}

static void ClearMMSystemFlag(MMSystem *system, u32 flag) {
    system->flags &= ~flag;
}

u16 GetActorLimit(const MMSystem *system) {
    return system->actorCapacity;
}

u16 FieldActorSystem_GetTaskPriority(MMSystem *system) {
    return system->taskPriority;
}

HeapID FieldActorSystem_GetFieldHeapID(MMSystem *system) {
    return system->fieldHeapId;
}

static void IncrementMMSystemActorCount(MMSystem *system) {
    system->actorCount++;
}

static void FieldActorSystem_DecrementActorCount(MMSystem *system) {
    system->actorCount--;
}

TCBManager *GetMMSystemTCBManager(MMSystem *system) {
    return system->tcbManager;
}

ArcTool *GetMMSystemDataArcHandle(MMSystem *system) {
    return system->dataArc;
}

void FieldActorSystem_BindFieldBillboardActor(MMSystem *system, FieldBillboardActor *fieldBillboardActor) {
    system->fieldBillboardActor = fieldBillboardActor;
}

FieldBillboardActor *FieldActorSystem_GetFieldBillboardActor(MMSystem *system) {
    return system->fieldBillboardActor;
}

void FieldActorSystem_BindActorG3DSystem(MMSystem *system, ActorG3DSystem *actorG3DSystem) {
    system->actorG3DSystem = actorG3DSystem;
}

ActorG3DSystem *FieldActorSystem_GetActorG3DSystem(MMSystem *system) {
    return system->actorG3DSystem;
}

FieldG3DMapper *GetMMSystemG3DMapper(MMSystem *system) {
    return system->g3dMapper;
}

NoGridMapper *FieldActorSystem_GetNoGridMapper(MMSystem *system) {
    return system->noGridMapper;
}

Field *GetMMSystemField(MMSystem *mmSystem) {
    return mmSystem->field;
}

u16 FieldActorSystem_GetCameraAngle(MMSystem *system) {
    if (system->cameraAngle != NULL) {
        return *system->cameraAngle;
    }
    return 0;
}

u32 FieldActorSystem_GetReflectLights(MMSystem *system) {
    return system->reflectLights;
}

void FieldActorSystem_SetReflectLights(MMSystem *system, u32 value) {
    system->reflectLights = value;
}

void SetActorFlag(FieldActor *actor, u32 flag) {
    actor->flags |= flag;
}

void ClearActorFlag(FieldActor *actor, u32 flag) {
    actor->flags &= ~flag;
}

BOOL CheckActorFlag(FieldActor *actor, u32 flag) {
    return actor->flags & flag;
}

u32 GetActorMovementFlags(FieldActor *actor) {
    return actor->movementFlags;
}

void SetActorMovementFlag(FieldActor *actor, u32 flag) {
    actor->movementFlags |= flag;
}

void ClearActorMovementFlag(FieldActor *actor, u32 flag) {
    actor->movementFlags &= ~flag;
}

BOOL CheckActorMovementFlag(FieldActor *actor, u32 flag) {
    return actor->movementFlags & flag;
}

static void SetFieldActorUID(FieldActor *actor, u16 uid) {
    actor->uid = uid;
}

u16 GetActorUID(FieldActor *actor) {
    return actor->uid;
}

static void SetActorZoneID(FieldActor *actor, u16 zoneId) {
    actor->zoneId = zoneId;
}

u16 GetActorZoneID(FieldActor *actor) {
    return actor->zoneId;
}

static void FieldActor_SetObjCode(FieldActor *actor, u16 objCode) {
    actor->modelId = objCode;
}

u16 FieldActor_GetObjCode(FieldActor *actor) {
    return actor->modelId;
}

static void SetActorMoveCode(FieldActor *actor, u16 moveCode) {
    actor->moveCode = moveCode;
}

u16 GetActorMoveCode(FieldActor *actor) {
    return actor->moveCode;
}

void SetActorEvType(FieldActor *actor, u16 evType) {
    actor->evType = evType;
}

u16 GetActorEvType(FieldActor *actor) {
    return actor->evType;
}

static void SetActorSpawnFlag(FieldActor *actor, u16 flag) {
    actor->spawnFlag = flag;
}

u16 GetActorSpawnFlag(FieldActor *actor) {
    return actor->spawnFlag;
}

void SetActorSCRID(FieldActor *actor, u16 scriptId) {
    actor->scriptId = scriptId;
}

u16 FieldActor_GetSCRID(FieldActor *actor) {
    return actor->scriptId;
}

static BOOL GetActorSCRIDIsMinusOne(FieldActor *actor) {
    if (FieldActor_GetSCRID(actor) == 0xffff) {
        return TRUE;
    }
    return FALSE;
}

u32 GetDefaultActorDirection(FieldActor *actor) {
    return actor->defaultDirection;
}

void SetActorFaceDirection(FieldActor *actor, u16 dir) {
    actor->lastFaceDirection = actor->faceDirection;
    actor->faceDirection = dir;
}

void CheckSetActorFaceDirection(FieldActor *actor, u16 dir) {
    if (!CheckActorFlag(actor, ACTOR_FLAG_FACE_DIRECTION_LOCK)) {
        actor->lastFaceDirection = actor->faceDirection;
        actor->faceDirection = dir;
    }
}

u16 GetActorFaceDirection(FieldActor *actor) {
    return actor->faceDirection;
}

u16 GetActorLastFaceDirection(FieldActor *actor) {
    return actor->lastFaceDirection;
}

void SetActorMotionDirection(FieldActor *actor, u16 dir) {
    actor->lastMotionDirection = actor->motionDirection;
    actor->motionDirection = dir;
}

u16 GetActorMotionDirection(FieldActor *actor) {
    return actor->motionDirection;
}

void ChangeActorDirection(FieldActor *actor, u16 dir) {
    CheckSetActorFaceDirection(actor, dir);
    SetActorMotionDirection(actor, dir);
}

void SetActorUserParam(FieldActor *actor, u16 value, u32 index) {
    switch (index) {
    case 0:
        actor->userParam0 = value;
        break;
    case 1:
        actor->userParam1 = value;
        break;
    case 2:
        actor->userParam2 = value;
        break;
    }
}

u16 GetActorUserParam(FieldActor *actor, u32 index) {
    switch (index) {
    case 0:
        return actor->userParam0;
    case 1:
        return actor->userParam1;
    case 2:
        return actor->userParam2;
    }
    return 0;
}

void SetActorAreaW(FieldActor *actor, s16 w) {
    actor->areaW = w;
}

s16 GetActorWalkAreaW(FieldActor *actor) {
    return actor->areaW;
}

void SetActorAreaH(FieldActor *actor, s16 h) {
    actor->areaH = h;
}

s16 GetActorWalkAreaH(FieldActor *actor) {
    return actor->areaH;
}

void FieldActor_SetDrawStatus(FieldActor *actor, u32 value) {
    actor->drawStatus = value;
}

u16 FieldActor_GetDrawStatus(FieldActor *actor) {
    return actor->drawStatus;
}

MMSystem *GetActorMModelSystem(FieldActor *actor) {
    return actor->actorSystem;
}

void *ClearActorPositionBlock(FieldActor *actor, u32 size) {
    void *block = GetNPCRailPositionPtrAddr(actor);

    MI_CpuFill8(block, 0, size);
    return block;
}

void *GetNPCRailPositionPtrAddr(FieldActor *actor) {
    return &actor->defaultRailPosition;
}

void *FieldActor_InitMoveSubProcWork(FieldActor *actor, u32 size) {
    void *block = FieldActor_GetMoveSubProcWork(actor);

    MI_CpuFill8(block, 0, size);
    return block;
}

void *FieldActor_GetMoveSubProcWork(FieldActor *actor) {
    return actor->moveSubProcWork;
}

void *FieldActor_InitMoveCommandWork(FieldActor *actor, u32 size) {
    void *block = FieldActor_GetMoveCommandWork(actor);

    MI_CpuFill8(block, 0, size);
    return block;
}

void *FieldActor_GetMoveCommandWork(FieldActor *actor) {
    return actor->moveCommandWork;
}

void *FieldActor_ResetBillboardActorWork(FieldActor *actor, u32 size) {
    void *work = FieldActor_GetBillboardActorWorkPtr(actor);

    MI_CpuFill8(work, 0, size);
    return work;
}

void *FieldActor_GetBillboardActorWorkPtr(FieldActor *actor) {
    return actor->billboardActorWork;
}

void FieldActor_CallMoveInitProc(FieldActor *actor) {
    if (actor->moveCodeVTable->init != NULL) {
        actor->moveCodeVTable->init(actor);
    }
}

void FieldActor_CallMoveProc(FieldActor *actor) {
    if (actor->moveCodeVTable->move != NULL) {
        actor->moveCodeVTable->move(actor);
    }
}

static void FieldActor_CallMoveReturnProc(FieldActor *actor) {
    if (actor->moveCodeVTable->returnProc != NULL) {
        actor->moveCodeVTable->returnProc(actor);
    }
}

static void FieldActor_InvokeOnCreateCallback(FieldActor *actor) {
    if (actor->sceneNodeVTable->onCreate != NULL) {
        actor->sceneNodeVTable->onCreate(actor);
    }
}

void FieldActor_InvokeUpdateCallback(FieldActor *actor) {
    if (actor->sceneNodeVTable->update != NULL) {
        actor->sceneNodeVTable->update(actor);
    }
}

static void FieldActor_InvokeSuspendCallback(FieldActor *actor) {
    if (actor->sceneNodeVTable->suspend != NULL) {
        actor->sceneNodeVTable->suspend(actor);
    }
}

static void FieldActor_InvokeWakeUpCallback(FieldActor *actor) {
    if (actor->sceneNodeVTable->wakeUp != NULL) {
        actor->sceneNodeVTable->wakeUp(actor);
    }
}

u32 FieldActor_GetBillboardActorIdx(FieldActor *actor, u32 param) {
    if (actor->sceneNodeVTable->getBillboardActorIdx != NULL) {
        return actor->sceneNodeVTable->getBillboardActorIdx(actor, param);
    }
    return 0;
}

void SetNextActorActionCommand(FieldActor *actor, u16 actionCommand) {
    actor->nextActionCommand = actionCommand;
}

u16 FieldActor_GetActionCommand(FieldActor *actor) {
    return actor->nextActionCommand;
}

void FieldActor_SetActionCommandState(FieldActor *actor, u16 state) {
    actor->actionCommandState = state;
}

void FieldActor_NextActionCommandState(FieldActor *actor) {
    actor->actionCommandState++;
}

u16 FieldActor_GetActionCommandState(FieldActor *actor) {
    return actor->actionCommandState;
}

void SetCachedTileUnderActor(FieldActor *actor, u32 tileType) {
    actor->currentTileUnder = tileType;
}

u32 GetCachedTileUnderActor(FieldActor *actor) {
    return actor->currentTileUnder;
}

void SetCachedOrigYTileUnderActor(FieldActor *actor, u32 tileType) {
    actor->currentTileUnderOrigY = tileType;
}

u32 GetCachedOrigYTileUnderActor(FieldActor *actor) {
    return actor->currentTileUnderOrigY;
}

s16 GetActorDefaultGPositionX(FieldActor *actor) {
    return actor->defaultGPosition.x;
}

static void SetActorDefaultGPositionX(FieldActor *actor, s16 x) {
    actor->defaultGPosition.x = x;
}

static void SetActorDefaultGPositionY(FieldActor *actor, s16 y) {
    actor->defaultGPosition.y = y;
}

s16 GetActorDefaultGPositionZ(FieldActor *actor) {
    return actor->defaultGPosition.z;
}

static void SetActorDefaultGPositionZ(FieldActor *actor, s16 z) {
    actor->defaultGPosition.z = z;
}

void GetActorInitGPosition(FieldActor *actor, GridPosition *pos) {
    pos->x = actor->initGPosition.x;
    pos->y = actor->initGPosition.y;
    pos->z = actor->initGPosition.z;
}

s16 FieldActor_GetInitGPositionX(FieldActor *actor) {
    return actor->initGPosition.x;
}

void SetActorInitialGPositionX(FieldActor *actor, s16 x) {
    actor->initGPosition.x = x;
}

s16 FieldActor_GetInitGPositionY(FieldActor *actor) {
    return actor->initGPosition.y;
}

void SetActorInitialGPositionY(FieldActor *actor, s16 y) {
    actor->initGPosition.y = y;
}

s16 FieldActor_GetInitGPositionZ(FieldActor *actor) {
    return actor->initGPosition.z;
}

void SetActorInitialGPositionZ(FieldActor *actor, s16 z) {
    actor->initGPosition.z = z;
}

void FieldActor_GetGPosition(FieldActor *actor, GridPosition *pos) {
    pos->x = actor->gPos.x;
    pos->y = actor->gPos.y;
    pos->z = actor->gPos.z;
}

s16 GetGPositionX(FieldActor *actor) {
    return actor->gPos.x;
}

void SetActorGPositionX(FieldActor *actor, s16 x) {
    actor->gPos.x = x;
}

void adjustXPosition(FieldActor *actor, s16 dx) {
    actor->gPos.x += dx;
}

s16 FieldActor_GetGPositionY(FieldActor *actor) {
    return actor->gPos.y;
}

void SetActorGPositionY(FieldActor *actor, s16 y) {
    actor->gPos.y = y;
}

void adjustZPosition(FieldActor *actor, s16 dy) {
    actor->gPos.y += dy;
}

s16 GetGPositionZ(FieldActor *actor) {
    return actor->gPos.z;
}

void SetActorGPositionZ(FieldActor *actor, s16 z) {
    actor->gPos.z = z;
}

void adjustYPosition(FieldActor *actor, s16 dz) {
    actor->gPos.z += dz;
}

VecFx32 *GetMModelWPositionPtr(FieldActor *actor) {
    return &actor->wPosition;
}

void CopyActorWPosition(FieldActor *actor, VecFx32 *dest) {
    *dest = actor->wPosition;
}

void SetActorWPositionValue(FieldActor *actor, const VecFx32 *pos) {
    actor->wPosition = *pos;
}

fx32 GetActorPositionY(FieldActor *actor) {
    return actor->wPosition.y;
}

void CopyActorWPositionOffset(FieldActor *actor, VecFx32 *dest) {
    *dest = actor->wPositionOffset;
}

void SetActorWPositionOffset(FieldActor *actor, const VecFx32 *offset) {
    actor->wPositionOffset = *offset;
}

void FieldActor_GetOuterDrawOffset(FieldActor *actor, VecFx32 *dest) {
    *dest = actor->outerDrawOffset;
}

void FieldActor_SetOuterDrawOffset(FieldActor *actor, const VecFx32 *value) {
    actor->outerDrawOffset = *value;
}

void FieldActor_GetAttributeDrawOffset(FieldActor *actor, VecFx32 *dest) {
    *dest = actor->attributeDrawOffset;
}

void FieldActor_SetAttributeDrawOffset(FieldActor *actor, const VecFx32 *offset) {
    actor->attributeDrawOffset = *offset;
}

FieldBillboardActor *FieldActor_GetFieldBillboardActor(FieldActor *actor) {
    return FieldActorSystem_GetFieldBillboardActor(GetActorMModelSystem(actor));
}

u8 GetActorCollWidth(FieldActor *actor) {
    return actor->collisionWidth;
}

u8 GetActorCollHeight(FieldActor *actor) {
    return actor->collisionHeight;
}

void CopyActorPositionOffset(FieldActor *actor, VecFx32 *offset) {
    offset->x = actor->modelPositionOffsetX * FX32_ONE;
    offset->y = actor->modelPositionOffsetY * FX32_ONE;
    offset->z = actor->modelPositionOffsetZ * FX32_ONE;
}

static BOOL FieldActorSystem_IsDrawInited(MMSystem *system) {
    BOOL result = TRUE;

    if (!CheckMMSystemFlag(system, 1)) {
        result = FALSE;
    }
    return result;
}

void FieldActorSystem_SetDrawInited(MMSystem *system, BOOL flag) {
    if (flag == TRUE) {
        FieldActorSystem_SetFlag(system, 1);
    } else {
        ClearMMSystemFlag(system, 1);
    }
}

void FieldActorSystem_SetShadowsEnabled(MMSystem *system, BOOL flag) {
    if (flag == FALSE) {
        FieldActorSystem_SetFlag(system, 8);
    } else {
        ClearMMSystemFlag(system, 8);
    }
}

BOOL FieldActorSystem_AreShadowsEnabled(MMSystem *system) {
    if (!CheckMMSystemFlag(system, 8)) {
        return TRUE;
    }
    return FALSE;
}

void DisableAllActorsMovement(MMSystem *mmSystem) {
    u32 index = 0;
    FieldActor *actor;

    while (NextActor(mmSystem, &actor, &index) == TRUE) {
        if (!isBit19Set(actor)) {
            DisableActorMovement(actor);
        }
    }
    FieldActorSystem_SetFlag(mmSystem, 0x20);
}

void EnableAllActorsMovement(MMSystem *mmSystem) {
    u32 index = 0;
    FieldActor *actor;

    while (NextActor(mmSystem, &actor, &index) == TRUE) {
        EnableActorMovement(actor);
    }
    ClearMMSystemFlag(mmSystem, 0x20);
}

u32 CheckActorMMSystemFlag(FieldActor *actor, u32 flag) {
    return CheckMMSystemFlag(GetActorMModelSystem(actor), flag);
}

BOOL FieldActor_IsInUse(FieldActor *actor) {
    BOOL result = TRUE;

    if (!CheckActorFlag(actor, 1)) {
        result = FALSE;
    }
    return result;
}

void FieldActor_SetMoving(FieldActor *actor) {
    SetActorMovementFlag(actor, 0x10);
}

void FieldActor_ClearMoving(FieldActor *actor) {
    ClearActorMovementFlag(actor, 0x10);
}

BOOL IsActorFlag16(FieldActor *actor) {
    if (CheckActorMovementFlag(actor, 0x10)) {
        return TRUE;
    }
    return FALSE;
}

void FieldActor_SetMoveStart(FieldActor *actor) {
    SetActorMovementFlag(actor, 0x20);
}

void FieldActor_ClearMoveEnd(FieldActor *actor) {
    ClearActorMovementFlag(actor, 0x40);
}

static void FieldActor_SetDrawCreated(FieldActor *actor) {
    SetActorMovementFlag(actor, 2);
}

static void FieldActor_ClearDrawCreated(FieldActor *actor) {
    ClearActorMovementFlag(actor, 2);
}

BOOL FieldActor_IsDrawCreated(FieldActor *actor) {
    if (CheckActorMovementFlag(actor, 2)) {
        return TRUE;
    }
    return FALSE;
}

BOOL IsActorHidden(FieldActor *actor) {
    if (CheckActorFlag(actor, 4)) {
        return TRUE;
    }
    return FALSE;
}

void SetActorHidden(FieldActor *actor, BOOL hidden) {
    if (hidden == TRUE) {
        SetActorFlag(actor, 4);
    } else {
        ClearActorFlag(actor, 4);
    }
}

BOOL IsActorReflectionHidden(FieldActor *actor) {
    if (CheckActorFlag(actor, 0x4000)) {
        return TRUE;
    }
    return FALSE;
}

void SetActorReflectionHidden(FieldActor *actor, u32 value) {
    if (value == TRUE) {
        SetActorFlag(actor, 0x4000);
    } else {
        ClearActorFlag(actor, 0x4000);
    }
}

void SetActorCollisionEnabled(FieldActor *actor, BOOL value) {
    if (value == TRUE) {
        ClearActorFlag(actor, 0x80);
    } else {
        SetActorFlag(actor, 0x80);
    }
}

void SetActorFlag8000(FieldActor *actor, BOOL value) {
    if (value == TRUE) {
        ClearActorFlag(actor, 0x8000);
    } else {
        SetActorFlag(actor, 0x8000);
    }
}

BOOL IsActorFlag256Clear(FieldActor *actor) {
    if (!CheckActorFlag(actor, 0x100)) {
        return TRUE;
    }
    return FALSE;
}

void SetActorFlag256(FieldActor *actor, BOOL value) {
    if (value == TRUE) {
        SetActorFlag(actor, 0x100);
    } else {
        ClearActorFlag(actor, 0x100);
    }
}

void DisableActorMovement(FieldActor *actor) {
    SetActorMovementFlag(actor, 8);
}

void EnableActorMovement(FieldActor *actor) {
    ClearActorMovementFlag(actor, 8);
}

BOOL IsActorMovementDisabled(FieldActor *actor) {
    if (CheckActorMovementFlag(actor, 8)) {
        return TRUE;
    }
    return FALSE;
}

BOOL FieldActor_IsDrawReady(FieldActor *actor) {
    if (!FieldActorSystem_IsDrawInited(GetActorMModelSystem(actor))) {
        return FALSE;
    }
    if (FieldActor_IsDrawCreated(actor)) {
        return TRUE;
    }
    return FALSE;
}

void FieldActor_SetHeightCalculationDisabled(FieldActor *actor, BOOL disabled) {
    if (disabled == TRUE) {
        SetActorFlag(actor, 0x200);
    } else {
        ClearActorFlag(actor, 0x200);
    }
}

BOOL FieldActor_IsHeightCalculationDisabled(FieldActor *actor) {
    if (CheckActorFlag(actor, 0x200)) {
        return TRUE;
    }
    return FALSE;
}

void SetActorFlag32(FieldActor *actor, BOOL value) {
    if (value == TRUE) {
        SetActorFlag(actor, 0x20);
    } else {
        ClearActorFlag(actor, 0x20);
    }
}

static void SetActorIsNonInteractibleFlag(FieldActor *actor, BOOL value) {
    if (value == TRUE) {
        SetActorFlag(actor, 0x800);
    } else {
        ClearActorFlag(actor, 0x800);
    }
}

static BOOL checkBit11Set(FieldActor *actor) {
    if (CheckActorFlag(actor, 0x800)) {
        return TRUE;
    }
    return FALSE;
}

void FieldActor_SetSplashed(FieldActor *actor, BOOL value) {
    if (value == TRUE) {
        SetActorMovementFlag(actor, 0x40000);
    } else {
        ClearActorMovementFlag(actor, 0x40000);
    }
}

BOOL FieldActor_IsSplashed(FieldActor *actor) {
    if (CheckActorMovementFlag(actor, 0x40000)) {
        return TRUE;
    }
    return FALSE;
}

BOOL FieldActor_CheckStatusBitAttributeOffsetOff(FieldActor *actor) {
    if (CheckActorFlag(actor, 0x1000)) {
        return TRUE;
    }
    return FALSE;
}

void FieldActor_SetReflectingFlag(FieldActor *actor, BOOL value) {
    if (value == TRUE) {
        SetActorMovementFlag(actor, 0x20000);
    } else {
        ClearActorMovementFlag(actor, 0x20000);
    }
}

BOOL FieldActor_CheckReflectingFlag(FieldActor *actor) {
    if (CheckActorMovementFlag(actor, 0x20000)) {
        return TRUE;
    }
    return FALSE;
}

BOOL FieldActor_CheckActionCommandSet(FieldActor *actor) {
    if (CheckActorMovementFlag(actor, 0x200)) {
        return TRUE;
    }
    return FALSE;
}

void FieldActor_SetIgnoreDisableAll(FieldActor *actor, BOOL value) {
    if (value == TRUE) {
        SetActorMovementFlag(actor, 0x80000);
    } else {
        ClearActorMovementFlag(actor, 0x80000);
    }
}

static BOOL isBit19Set(FieldActor *actor) {
    if (CheckActorMovementFlag(actor, 0x80000)) {
        return TRUE;
    }
    return FALSE;
}

void FieldActor_SetMapAttributeDisabled(FieldActor *actor, BOOL value) {
    if (value == TRUE) {
        SetActorFlag(actor, 0x400);
    } else {
        ClearActorFlag(actor, 0x400);
    }
}

BOOL FieldActor_IsMapAttributeDisabled(FieldActor *actor) {
    if (CheckActorFlag(actor, 0x400)) {
        return TRUE;
    }
    return FALSE;
}

void FieldActor_SetMoveBitAttributeEffectOff(FieldActor *actor, BOOL value) {
    if (value == TRUE) {
        SetActorMovementFlag(actor, 0x100000);
    } else {
        ClearActorMovementFlag(actor, 0x100000);
    }
}

void FieldActor_SetLandingDustDisabled(FieldActor *actor, BOOL value) {
    if (value == TRUE) {
        SetActorMovementFlag(actor, 0x200000);
    } else {
        ClearActorMovementFlag(actor, 0x200000);
    }
}

BOOL FieldActor_IsLandingDustDisabled(FieldActor *actor) {
    if (CheckActorMovementFlag(actor, 0x200000)) {
        return TRUE;
    }
    return FALSE;
}

void FieldActor_SetShadowGroup(FieldActor *actor, u32 group) {
    if (FieldActor_IsForceOffShadow(actor)) {
        group = 0;
    }
    actor->shadowGroup = group;
}

u8 FieldActor_GetShadowGroup(FieldActor *actor) {
    if (FieldActor_IsForceOffShadow(actor)) {
        return 0;
    }
    return actor->shadowGroup;
}

void FieldActor_SetForceOffShadow(FieldActor *actor, BOOL value) {
    if (value == TRUE) {
        SetActorFlag(actor, 0x10000);
    } else {
        ClearActorFlag(actor, 0x10000);
    }
}

static BOOL FieldActor_IsForceOffShadow(FieldActor *actor) {
    if (CheckActorFlag(actor, 0x10000)) {
        return TRUE;
    }
    return FALSE;
}

BOOL NextActor(const MMSystem *mmSystem, FieldActor **actor, u32 *index) {
    u32 limit = GetActorLimit(mmSystem);
    FieldActor *candidate;

    if (*index < limit) {
        candidate = &mmSystem->actorHeap[*index];
        do {
            (*index)++;
            if (CheckActorFlag(candidate, 1)) {
                *actor = candidate;
                return TRUE;
            }
            candidate++;
        } while (*index < limit);
    }
    return FALSE;
}

static s32 GetAllActorsOverGPosition(MMSystem *system, s16 x, s16 z, BOOL checkInit, FieldActorList *list) {
    u32 index = 0;
    FieldActor *actor;

    MI_CpuFill8(list, 0, sizeof(FieldActorList));
    while (NextActor(system, &actor, &index) == TRUE) {
        if (CheckActorVolumeOverGPosition(actor, x, z, checkInit) == TRUE) {
            list->actors[list->count++] = actor;
            if (list->count >= 16) {
                break;
            }
        }
    }
    return list->count;
}

FieldActor *GetFirstActorOnGPosition(MMSystem *system, s16 x, s16 z, BOOL checkInit) {
    FieldActorList list;

    if (GetAllActorsOverGPosition(system, x, z, checkInit, &list)) {
        return list.actors[0];
    }
    return NULL;
}

FieldActor *FindActorByGPosition(MMSystem *system, s16 x, s16 z, fx32 y, fx32 maxHeightDiff, BOOL checkInit) {
    return FindActorByGPosition_(system, x, z, y, maxHeightDiff, checkInit, NULL);
}

FieldActor *FindActorByGPosition_(MMSystem *system, s16 x, s16 z, fx32 y, fx32 maxHeightDiff, BOOL checkInit,
                                  FieldActor *exclude) {
    u32 i;
    fx32 diff;
    FieldActorList list;
    u32 count = GetAllActorsOverGPosition(system, x, z, checkInit, &list);

    if (count == 0) {
        return NULL;
    }
    for (i = 0; i < count; i++) {
        if (exclude != NULL && list.actors[i] == exclude) {
            continue;
        }
        diff = GetActorPositionY(list.actors[i]) - y;
        if (diff < 0) {
            diff = FX_MUL(diff, -FX32_ONE);
        }
        if (diff < maxHeightDiff) {
            return list.actors[i];
        }
    }
    return NULL;
}

FieldActor *FindActorByMoveCode(MMSystem *mmSystem, u16 code) {
    u32 index = 0;
    FieldActor *actor;

    while (NextActor(mmSystem, &actor, &index) == TRUE) {
        if (code == GetActorMoveCode(actor)) {
            return actor;
        }
    }
    return NULL;
}

FieldActor *FindFieldActor(MMSystem *mmSystem, u16 id) {
    u32 index = 0;
    FieldActor *actor;

    while (NextActor(mmSystem, &actor, &index) == TRUE) {
        if (!checkBit11Set(actor) && id == GetActorUID(actor)) {
            return actor;
        }
    }
    return NULL;
}

FieldActor *FindPlayerFieldActor(MMSystem *mmSystem) {
    return FindFieldActor(mmSystem, ACTOR_UID_PLAYER);
}

static FieldActor *GetPtrToFirstFreeActorSlot(MMSystem *system) {
    s32 i = 0;
    s32 limit = GetActorLimit(system);
    FieldActor *actor = system->actorHeap;

    do {
        if (!CheckActorFlag(actor, 1)) {
            return actor;
        }
        i++;
        actor++;
    } while (i < limit);
    return NULL;
}

void DeleteAllActors(MMSystem *system) {
    u32 i;
    FieldActor *actor;
    u32 limit = GetActorLimit(system);
    BOOL created = FieldActorSystem_IsDrawInited(system);

    for (i = 0; i < limit; i++) {
        actor = &system->actorHeap[i];
        if ((actor->flags & 1) && !(actor->flags & 0x20) && actor->uid != ACTOR_UID_PLAYER) {
            if (created && actor->sceneNodeVTable->onDelete != NULL) {
                actor->sceneNodeVTable->onDelete(actor);
            }
            if (actor->flags & 2) {
                if (actor->moveCodeVTable->delete != NULL) {
                    actor->moveCodeVTable->delete(actor);
                }
                RemoveActorTCB(actor);
            }
            actor->actorSystem->actorCount--;
            MIi_CpuClear32(0, actor, sizeof(FieldActor));
        }
    }
}

static void FieldActor_AddTask(FieldActor *actor, MMSystem *system) {
    s32 priorityOffset = 0;
    u16 priority = FieldActorSystem_GetTaskPriority(system);
    u16 moveCode = GetActorMoveCode(actor);

    if (moveCode == MOVE_CODE_FOLLOW_PLAYER || moveCode == MOVE_CODE_FOLLOW_PAIRED_TRAINER) {
        priorityOffset = 1;
    } else if (GetActorUID(actor) == ACTOR_UID_PLAYER) {
        priorityOffset--;
    }
    actor->tcb =
        GFL_TCBManagerAddTask(GetMMSystemTCBManager(system), FieldActor_UpdateTask, actor, priority + priorityOffset);
}

BOOL FieldActor_CheckObjCodeShared(FieldActor *actor, u16 objCode) {
    u16 otherObjCode;
    u32 index = 0;
    FieldActor *other;
    MMSystem *system = GetActorMModelSystem(actor);

    while (NextActor(system, &other, &index) == TRUE) {
        if (other != actor) {
            otherObjCode = FieldActor_GetObjCode(other);
            if (otherObjCode != OBJCODE_NONE && otherObjCode == objCode) {
                return TRUE;
            }
        }
    }
    return FALSE;
}

void SetActorWPositionAll(FieldActor *actor, const VecFx32 *pos, u16 dir) {
    SetActorGPositionX(actor, POSITION_TO_GRID(pos->x));
    SetActorGPositionY(actor, POSITION_TO_GRID(pos->y));
    SetActorGPositionZ(actor, POSITION_TO_GRID(pos->z));
    SetActorWPositionValue(actor, pos);
    SetActorInitialGPositionToNowGPosition(actor);
    SetActorFaceDirection(actor, dir);
    FieldActor_FreeActionCommand(actor);
    SetActorMovementFlag(actor, 0x20);
    ClearActorMovementFlag(actor, 0x50);
}

void SetActorGPosition(FieldActor *actor, s16 x, s16 y, s16 z, u16 dir) {
    VecFx32 pos;

    pos.x = (x << 16) + 0x8000;
    pos.y = y << 16;
    pos.z = (z << 16) + 0x8000;
    SetActorWPositionAll(actor, &pos, dir);
}

void FieldActor_Transplant(FieldActor *actor, const ZoneNPC *npc) {
    MMSystem *system = GetActorMModelSystem(actor);

    if (actor->moveCodeVTable->delete != NULL) {
        actor->moveCodeVTable->delete(actor);
    }
    LoadZoneNPCParamsToActor(actor, npc);
    SetupNPCPositionBasic(actor, npc);
    UpdateActorMoveCodeExecutor(actor);
    FieldActor_InitMoveProc(system, actor);
    SetupActorOnRailIfRail(actor, npc, 0);
}

void ChangeActorMoveCodeSequence(FieldActor *actor, u16 moveCode) {
    MMSystem *system = GetActorMModelSystem(actor);

    if (actor->moveCodeVTable->delete != NULL) {
        actor->moveCodeVTable->delete(actor);
    }
    SetActorMoveCode(actor, moveCode);
    UpdateActorMoveCodeExecutor(actor);
    FieldActor_InitMoveProc(system, actor);
}

static void FieldActor_CreateDraw(FieldActor *actor) {
    if (FieldActorSystem_IsDrawInited(GetActorMModelSystem(actor))) {
        if (CheckActorMovementFlag(actor, 0x1000)) {
            CheckRecalcActorY(actor);
        }
        FieldActor_SetDrawStatus(actor, DRAW_STATUS_STOP);
        if (!FieldActor_IsDrawCreated(actor)) {
            FieldActor_LoadVTable(actor);
            FieldActor_InvokeOnCreateCallback(actor);
            FieldActor_SetDrawCreated(actor);
        }
    }
}

static void FieldActor_LoadVTable(FieldActor *actor) {
    actor->sceneNodeVTable = FieldActor_GetMainVTableAddr(GetActorMdlInfo(actor)->sceneNodeType);
}

static void FieldActor_ClearEffectFlags(FieldActor *actor) {
    ClearActorMovementFlag(actor, 0x6c000);
}

void ChangeActorUID(FieldActor *actor, u16 uid) {
    SetFieldActorUID(actor, uid);
    FieldActor_SetMoveStart(actor);
    FieldActor_ClearEffectFlags(actor);
}

static void FieldActor_Reset(FieldActor *actor) {
    MI_CpuFill8(actor, 0, sizeof(FieldActor));
}

static void FieldActor_RefreshTerrainEffects(FieldActor *actor) {
    SetActorMovementFlag(actor, 0x20);
    FieldActor_ClearEffectFlags(actor);
}

void FieldActor_GetIdentity(FieldActor *actor, FieldActorIdentity *identity) {
    identity->uid = GetActorUID(actor);
    identity->objCode = FieldActor_GetObjCode(actor);
    identity->zoneId = GetActorZoneID(actor);
}

BOOL FieldActor_CheckIdentity(FieldActor *actor, const FieldActorIdentity *identity) {
    if (CheckActorFlag(actor, 1) && identity->uid == GetActorUID(actor) &&
        identity->objCode == FieldActor_GetObjCode(actor) && identity->zoneId == GetActorZoneID(actor)) {
        return TRUE;
    }
    return FALSE;
}

void FieldActor_UpdateBlInfoForNewObjCode(FieldActor *actor, u16 objCode) {
    const FieldActorConfig *config;
    MMSystem *system = GetActorMModelSystem(actor);

    if (FieldActorSystem_IsDrawInited(system) == TRUE && FieldActor_IsDrawCreated(actor) == TRUE &&
        actor->sceneNodeVTable->onDelete != NULL) {
        actor->sceneNodeVTable->onDelete(actor);
    }
    FieldActor_SetObjCode(actor, objCode);
    LoadInfoForNewActorModelID(system, objCode, actor);
    config = &actor->config;
    actor->collisionWidth = config->collWidth;
    actor->collisionHeight = config->collHeight;
    actor->modelPositionOffsetX = config->wPositionOffsetX;
    actor->modelPositionOffsetY = config->wPositionOffsetY;
    actor->modelPositionOffsetZ = config->wPositionOffsetZ;
    FieldActor_ClearDrawCreated(actor);
    FieldActor_RefreshTerrainEffects(actor);
    FieldActor_CreateDraw(actor);
}

static void FieldActorSystem_InitConfigArc(MMSystem *system, HeapID heapId) {
    system->actorConfigArc = GFL_ArcSystemCreateFileHandle(0x2f, heapId);
}

static void FieldActorSystem_FreeConfigArc(MMSystem *system) {
    GFL_ArcToolFree(system->actorConfigArc);
}

void LoadMModelSystemInfoCache(MMSystem *mmSystem, s32 index) {
    GFL_ArcSystemRead(mmSystem->actorConfigCache, ARCID_FIELD_ACTOR_CONFIG, index);
}

void GetMMSystemMdlInfoCacheEntry(MMSystem *system, u32 index, FieldActorConfig *config) {
    u16 *cache = system->actorConfigCache;
    u16 count = cache[0];

    if (index < count) {
        u16 codesSize = (count + 1) / 2 * 2;
        FieldActorConfig *configs = (FieldActorConfig *)&cache[codesSize + 2];

        *config = configs[index];
    }
}

u16 GetMMSystemMdlInfoCacheEntryCount(MMSystem *system) {
    return system->actorConfigCache[0];
}

void GetNPCMdlInfoForOBJCODE(const MMSystem *actorSystem, u16 objCode, FieldActorConfig *config) {
    s32 i;
    u32 index;
    FieldActor *actor;
    u16 offset;
    u16 *cache = actorSystem->actorConfigCache;
    u16 count = cache[0];

    if (count < CONFIG_CACHE_MAX) {
        u16 codesSize = (count + 1) / 2 * 2;
        FieldActorConfig *configs = (FieldActorConfig *)&cache[codesSize + 2];

        for (i = 0; i < count; i++) {
            if (objCode == cache[1 + i]) {
                *config = configs[i];
                return;
            }
        }
    }
    index = 0;
    while (NextActor(actorSystem, &actor, &index)) {
        if (objCode == FieldActor_GetObjCode(actor)) {
            *config = actor->config;
            return;
        }
    }
    offset = GetIndexOfObjID(objCode) * sizeof(FieldActorConfig) + 4;
    GFL_ArcToolReadRange(actorSystem->actorConfigArc, 0, offset, sizeof(FieldActorConfig), config);
}

static void LoadInfoForNewActorModelID(MMSystem *system, u16 objCode, FieldActor *actor) {
    ClearActorFlag(actor, 1);
    GetNPCMdlInfoForOBJCODE(system, objCode, &actor->config);
    SetActorFlag(actor, 1);
}

const FieldActorConfig *GetActorMdlInfo(FieldActor *actor) {
    return &actor->config;
}

const FieldActorResourceGroup *GetNPCMdlInfoG2DRscGroup(const FieldActorConfig *config) {
    return &config->rscIndices;
}

const FieldActorResourceGroup *GetNPCMdlInfoG3DRscGroup(const FieldActorConfig *config) {
    return &config->rscIndices;
}

u16 ResolvePossibleWKOBJCODE(EventWork *eventWork, u16 objCode) {
    return GetWKOBJCODENPCOBJCODE(eventWork, objCode);
}

static u16 GetWKOBJCODENPCOBJCODE(EventWork *eventWork, u16 objCode) {
    if (objCode >= OBJ_CODE_WORK_00 && objCode <= OBJ_CODE_WORK_0F) {
        if (eventWork == NULL) {
            objCode = 10;
        } else {
            objCode = *EventWork_GetWorkPtr(eventWork, objCode - OBJ_CODE_WORK_00 + WORK_OBJCODE_FIRST);
        }
    }
    return objCode;
}

static const FieldActorMoveCode *GetMoveCodeExecutorFunction(u16 moveCode) {
    return ACTOR_MOVE_CODE_FUNCTION_TABLES[moveCode];
}

static const FieldActorSceneNodeVTable *FieldActor_GetMainVTableAddr(u8 sceneNodeType) {
    return FIELD_ACTOR_MAIN_VTABLES[sceneNodeType];
}

static BOOL IsNPCSCRID0xFFFF(const ZoneNPC *npc) {
    if (npc->scriptId == 0xffff) {
        return TRUE;
    }
    return FALSE;
}

static BOOL CheckNPCSpawnFlag(EventWork *eventWork, u16 flag) {
    return EventWork_FlagGet(eventWork, flag);
}

u16 EvType_GetSightType(u16 type) {
    switch (type) {
    case ACTOR_EVENT_TYPE_TRAINER_LOOK_AROUND:
    case ACTOR_EVENT_TYPE_TRAINER_SPIN_COUNTERCLOCKWISE:
    case ACTOR_EVENT_TYPE_TRAINER_SPIN_CLOCKWISE:
    case ACTOR_EVENT_TYPE_TRAINER_WALK_SPIN_COUNTERCLOCKWISE:
    case ACTOR_EVENT_TYPE_TRAINER_WALK_SPIN_CLOCKWISE:
    case ACTOR_EVENT_TYPE_TRAINER_TURN_ON_B_PRESS:
    case ACTOR_EVENT_TYPE_TRAINER_MOVE_ON_B_PRESS:
    case ACTOR_EVENT_TYPE_TRAINER_DASH:
        return TRAINER_SIGHT_FACING;
    }
    return type;
}

void MoveCodeNone_Init(FieldActor *actor) {
}

void MoveCodeNone_Move(FieldActor *actor) {
}

void MoveCodeNone_Delete(FieldActor *actor) {
}

void MoveCodeNone_Return(FieldActor *actor) {
}

u32 StrengthRockSave_GetSize(void) {
    return sizeof(StrengthRockSave);
}

void StrengthRockSave_Init(StrengthRockSave *save) {
    MIi_CpuClear16(STRENGTH_ROCK_POSITION_NONE, save, sizeof(StrengthRockSave));
}

static BOOL IsStrengthRockLastPositionInSaveData(StrengthRockSave *save, s32 slot) {
    if (save->x[slot] != STRENGTH_ROCK_POSITION_NONE || save->y[slot] != STRENGTH_ROCK_POSITION_NONE ||
        save->z[slot] != STRENGTH_ROCK_POSITION_NONE) {
        return TRUE;
    }
    return FALSE;
}

static u16 GetStrengthRockSaveDataPositionSlotID(u16 zoneId, u16 uid) {
    u16 entryZoneId;
    u16 entryUid;
    s32 i = 0;

    do {
        entryZoneId = RELOADABLE_STRENGTH_ROCKS[i].zoneId;
        entryUid = RELOADABLE_STRENGTH_ROCKS[i].uid;
        if (entryZoneId == zoneId && entryUid == uid) {
            return RELOADABLE_STRENGTH_ROCKS[i].slot;
        }
        i++;
    } while (entryZoneId != 0xffff && entryUid != 0xffff);
    return STRENGTH_ROCK_SLOT_NONE;
}

static u16 GetActorSaveDataPositionSlotID(FieldActor *actor) {
    u16 slot = STRENGTH_ROCK_SLOT_NONE;

    if (IsNPCStrengthRock(FieldActor_GetObjCode(actor)) == TRUE) {
        slot = GetStrengthRockSaveDataPositionSlotID(GetActorZoneID(actor), GetActorUID(actor));
    }
    return slot;
}

static BOOL IsActorLastPositionInSaveData(FieldActor *actor) {
    u16 slot = GetActorSaveDataPositionSlotID(actor);

    if (slot != STRENGTH_ROCK_SLOT_NONE) {
        return IsStrengthRockLastPositionInSaveData(GetActorMModelSystem(actor)->mmodelSave, slot);
    }
    return FALSE;
}

static BOOL LoadSaveDataStrengthRockPosition(FieldActor *actor, VecFx32 *pos) {
    StrengthRockSave *save;
    fx32 y;
    u16 slot = GetActorSaveDataPositionSlotID(actor);

    if (slot != STRENGTH_ROCK_SLOT_NONE) {
        save = GetActorMModelSystem(actor)->mmodelSave;
        if (IsStrengthRockLastPositionInSaveData(save, slot)) {
            pos->x = save->x[slot] << 16;
            pos->y = y = save->y[slot] << 16;
            pos->z = save->z[slot] << 16;
            pos->y = y -= (FieldActor_GetObjCode(actor) == OBJ_CODE_STRENGTH_ROCK ? 14 : 26) * FX32_ONE;
            pos->y = y + ((save->y[slot] <= 0 ? 1 : 2) << 16);
            return TRUE;
        }
    }
    return FALSE;
}

void SaveActorStrengthRockPosition(FieldActor *actor) {
    StrengthRockSave *save;
    VecFx32 pos;
    u16 slot = GetActorSaveDataPositionSlotID(actor);

    if (slot != STRENGTH_ROCK_SLOT_NONE) {
        save = GetActorMModelSystem(actor)->mmodelSave;
        CopyActorWPosition(actor, &pos);
        save->x[slot] = (pos.x >> 4) / FX32_ONE;
        save->y[slot] = (pos.y >> 4) / FX32_ONE;
        save->z[slot] = (pos.z >> 4) / FX32_ONE;
    }
}

BOOL IsSavedStrengthRockAtPosition(MMSystem *actorSystem, const VecFx32 *position) {
    FieldActor *actor = FindActorByGPosition(actorSystem, POSITION_TO_GRID(position->x), POSITION_TO_GRID(position->z),
                                             position->y, 0x20000, FALSE);

    if (actor != NULL && IsActorLastPositionInSaveData(actor) == TRUE) {
        return TRUE;
    }
    return FALSE;
}

void ResetStrengthRockSaveDataPosition(MMSystem *system, u16 zoneId, u16 uid) {
    StrengthRockSave *save;
    u16 slot = GetStrengthRockSaveDataPositionSlotID(zoneId, uid);

    if (slot != STRENGTH_ROCK_SLOT_NONE) {
        save = system->mmodelSave;
        save->x[slot] = STRENGTH_ROCK_POSITION_NONE;
        save->y[slot] = STRENGTH_ROCK_POSITION_NONE;
        save->z[slot] = STRENGTH_ROCK_POSITION_NONE;
    }
}

BOOL IsNPCStrengthRock(u16 objCode) {
    if (objCode == OBJ_CODE_STRENGTH_ROCK || objCode == OBJ_CODE_MODEL_3 || objCode == OBJ_CODE_MODEL_4 ||
        objCode == OBJ_CODE_MODEL_BIGROCK2) {
        return TRUE;
    }
    return FALSE;
}

u32 CountMovedStrengthRocks(MMSystem *system) {
    s32 i;
    s32 count = 0;

    for (i = 0; i < STRENGTH_ROCK_SLOT_COUNT; i++) {
        if (IsStrengthRockLastPositionInSaveData(system->mmodelSave, i)) {
            count++;
        }
    }
    return count;
}

void ZoneNPC_SetGridPosition(ZoneNPC *npc, u16 x, u16 z, s32 y) {
    ZoneNPCGridPosition *pos;

    npc->isRail = FALSE;
    pos = &npc->pos.grid;
    pos->x = x;
    pos->z = z;
    pos->y = y;
}

void ZoneNPC_SetRailPosition(ZoneNPC *npc, u16 railIndex, u16 frontPosition, u16 sidePosition) {
    ZoneNPCRailPosition *pos;

    npc->isRail = TRUE;
    pos = &npc->pos.rail;
    pos->railIndex = railIndex;
    pos->frontPosition = frontPosition;
    pos->sidePosition = sidePosition;
}

void FieldActor_SetMoveCodeFuncs(FieldActor *actor, const FieldActorMoveCode *moveCode) {
    MMSystem *system = GetActorMModelSystem(actor);

    if (actor->moveCodeVTable->delete != NULL) {
        actor->moveCodeVTable->delete(actor);
    }
    SetActorMoveCode(actor, moveCode->code);
    actor->moveCodeVTable = moveCode;
    FieldActor_InitMoveProc(system, actor);
}
