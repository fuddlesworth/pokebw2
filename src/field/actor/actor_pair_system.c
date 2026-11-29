// The ROM names this file pair_sys.c.
// The NPC who follows the player, such as an ally on a route, and its script commands. The name is the ROM's own, from
// GFL_HeapAllocate's file argument. Function names from swan (https://github.com/ds-pokemon-hacking/swan, GPL-3.0)
#include "types.h"
#include "field/actor/actor.h"
#include "field/actor/actor_pair_system.h"
#include "field/script/script.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "system/game/game_data.h"
#include "system/game/game_event_work.h"
#include "system/game/game_vm.h"
#include "system/zone/zone_data.h"

// The flag set while the follower follows, and the work that holds its index
#define FLAG_FOLLOWER 0x966
#define WORK_FOLLOWER 0x4043
// The follower's actor ID
#define FOLLOWER_ACTOR_ID 0xfe

static void ClearFollowNpcData(FieldFollowWork *work);

FieldFollowWork *InitFieldFollowWork(HeapID heapId) {
    FieldFollowWork *work = GFL_HeapAllocate(heapId, sizeof(FieldFollowWork), TRUE, "pair_sys.c", 39);

    work->heapId = heapId;
    ClearFollowNpcData(work);
    return work;
}

void FreeFieldFollowWork(FieldFollowWork *work) {
    MI_CpuFill8(work, 0, sizeof(FieldFollowWork));
    GFL_HeapFree(work);
}

BOOL GameData_CheckPairFlag(GameData *gameData) {
    return EventWork_FlagGet(GameData_GetEventWork(gameData), FLAG_FOLLOWER);
}

static BOOL setupNpcFollower(GameData *gameData, u8 index, u8 isPersistent, u32 originActorId, u16 objCode,
                             u16 scriptId, u16 trainerId) {
    FieldFollowWork *work = GetFieldFollowerCfg(gameData);
    EventWork *eventWork = GameData_GetEventWork(gameData);

    if (GameData_CheckPairFlag(gameData)) {
        return FALSE;
    }
    if (index >= 8) {
        return FALSE;
    }
    ClearFollowNpcData(work);
    work->index = index;
    work->isPersistent = isPersistent;
    work->originActorId = originActorId;
    work->objCode = objCode;
    work->scriptId = scriptId;
    work->trainerId = trainerId;
    EventWork_FlagSet(eventWork, FLAG_FOLLOWER);
    *EventWork_GetWorkPtr(eventWork, WORK_FOLLOWER) = index;
    return TRUE;
}

void ShutdownFollowWork(GameData *gameData) {
    FieldFollowWork *work = GetFieldFollowerCfg(gameData);
    EventWork *eventWork = GameData_GetEventWork(gameData);

    if (GameData_CheckPairFlag(gameData)) {
        EventWork_FlagReset(eventWork, FLAG_FOLLOWER);
        *EventWork_GetWorkPtr(eventWork, WORK_FOLLOWER) = FOLLOWER_INDEX_NONE;
        ClearFollowNpcData(work);
    }
}

void TryRespawnFollowActor(GameData *gameData, u32 behind) {
    FieldFollowWork *work = GetFieldFollowerCfg(gameData);
    EventWork *eventWork = GameData_GetEventWork(gameData);
    MMSystem *mmSystem = GameData_GetMMSystem(gameData);
    FieldActor *player;
    FieldActor *actor;
    s16 x, z;
    u32 dir;
    u32 zoneId;
    BOOL hidden;

    if (!EventWork_FlagGet(eventWork, FLAG_FOLLOWER)) {
        return;
    }
    if (work->isPersistent != TRUE) {
        ShutdownFollowWork(gameData);
        return;
    }
    player = FindPlayerFieldActor(mmSystem);
    x = GetGPositionX(player);
    z = GetGPositionZ(player);
    dir = GetActorFaceDirection(player);
    zoneId = GetActorZoneID(player);
    hidden = TRUE;
    if (behind == 1) {
        hidden = FALSE;
        AdjusGridXZByDirection(GetInverseDirection((u16)dir), &x, &z, 1);
    }
    actor =
        CreateNewActorByParam(mmSystem, x, z, dir, FOLLOWER_ACTOR_ID, work->objCode, MOVE_CODE_FOLLOW_PLAYER, zoneId);
    SetActorSCRID(actor, work->scriptId);
    SetActorFlag32(actor, TRUE);
    SetActorHidden(actor, hidden);
    SetActorFlag256(actor, hidden);
}

void updateFollowerModel(GameData *gameData) {
    EventWork *eventWork;
    MMSystem *mmSystem;
    FieldActor *actor;

    GetFieldFollowerCfg(gameData);
    eventWork = GameData_GetEventWork(gameData);
    mmSystem = GameData_GetMMSystem(gameData);
    if (!EventWork_FlagGet(eventWork, FLAG_FOLLOWER)) {
        return;
    }
    actor = FindFieldActor(mmSystem, FOLLOWER_ACTOR_ID);
    if (actor == NULL) {
        ShutdownFollowWork(gameData);
        return;
    }
    if (IsActorHidden(actor)) {
        FieldActor *player = FindPlayerFieldActor(mmSystem);
        GridPosition pos;

        GetActorInitGPosition(player, &pos);
        SetActorGPosition(actor, pos.x, pos.y, pos.z, GetActorFaceDirection(player));
        SetActorHidden(actor, FALSE);
        SetActorFlag256(actor, FALSE);
    }
}

static u16 getFollowFlagStatus(GameData *gameData) {
    EventWork *eventWork = GameData_GetEventWork(gameData);

    if (EventWork_FlagGet(eventWork, FLAG_FOLLOWER)) {
        return *EventWork_GetWorkPtr(eventWork, WORK_FOLLOWER);
    }
    return FOLLOWER_INDEX_NONE;
}

u16 GetNowFollowerAllyTrainerID(GameData *gameData) {
    u16 status = getFollowFlagStatus(gameData);
    FieldFollowWork *work = GetFieldFollowerCfg(gameData);

    if (status == FOLLOWER_INDEX_NONE) {
        return 0;
    }
    return work->trainerId;
}

static u8 GetFollowActorOriginActorID(GameData *gameData) {
    return GetFieldFollowerCfg(gameData)->originActorId;
}

static BOOL GetFollowWorkIsPersistent(GameData *gameData) {
    return GetFieldFollowerCfg(gameData)->isPersistent;
}

static void ClearFollowNpcData(FieldFollowWork *work) {
    work->index = FOLLOWER_INDEX_NONE;
    work->isPersistent = FALSE;
    work->originActorId = 0;
    work->objCode = 0;
    work->scriptId = 0;
    work->trainerId = 0;
}

BOOL ScriptCommand_PairSystem_ActorPairSet(VM *vm, FieldScriptEnv *env) {
    u16 actorId = ScriptReadAny(vm, env);
    u16 index = ScriptReadAny(vm, env);
    u16 isPersistent = ScriptReadAny(vm, env);
    u16 trainerId = ScriptReadAny(vm, env);
    u16 scriptId = ScriptReadAny(vm, env);
    GameData *gameData = FieldScriptEnv_GetGameData(env);
    FieldActor *actor = FindFieldActor(GameData_GetMMSystem(gameData), actorId);

    if (actor == NULL) {
        return TRUE;
    }
    if (scriptId == 0) {
        scriptId = FieldActor_GetSCRID(actor);
    }
    setupNpcFollower(gameData, index, isPersistent, actorId, FieldActor_GetObjCode(actor), scriptId, trainerId);
    ChangeActorMoveCodeSequence(actor, MOVE_CODE_FOLLOW_PLAYER);
    ChangeActorUID(actor, FOLLOWER_ACTOR_ID);
    SetActorSCRID(actor, scriptId);
    if (isPersistent == TRUE) {
        SetActorFlag32(actor, TRUE);
    }
    return TRUE;
}

BOOL ScriptCommand_PairSystem_ActorPairEnd(VM *vm, FieldScriptEnv *env) {
    u16 scriptId = ScriptReadAny(vm, env);
    u16 moveCode = ScriptReadAny(vm, env);
    GameData *gameData = FieldScriptEnv_GetGameData(env);
    FieldActor *actor = FindFieldActor(GameData_GetMMSystem(gameData), FOLLOWER_ACTOR_ID);

    if (actor != NULL) {
        SetActorSCRID(actor, scriptId);
        ChangeActorMoveCodeSequence(actor, moveCode);
        if (!GetFollowWorkIsPersistent(gameData)) {
            ChangeActorUID(actor, GetFollowActorOriginActorID(gameData));
        }
        SetActorFlag32(actor, FALSE);
        SetActorFlag8000(actor, TRUE);
    }
    ShutdownFollowWork(gameData);
    return TRUE;
}

BOOL ScriptCommand_PairSystem_ActorPairGetTrainerID(VM *vm, FieldScriptEnv *env) {
    u16 *result = ScriptReadVar(vm, env);
    GameData *gameData = FieldScriptEnv_GetGameData(env);

    GameData_CheckPairFlag(gameData);
    *result = GetNowFollowerAllyTrainerID(gameData);
    return TRUE;
}

BOOL ScriptCommand_PairSystem_ActorPairSetMoveEnable(VM *vm, FieldScriptEnv *env) {
    u8 enable = VM_Read8(vm);
    FieldActor *actor = FindFieldActor(GameData_GetMMSystem(FieldScriptEnv_GetGameData(env)), FOLLOWER_ACTOR_ID);

    if (actor == NULL) {
        return TRUE;
    }
    if (enable) {
        EnableActorMovement(actor);
    } else {
        DisableActorMovement(actor);
    }
    return TRUE;
}
