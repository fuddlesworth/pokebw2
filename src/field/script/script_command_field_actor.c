// The ROM names this file scrcmd_fldmmdl.c.
// The script commands of field actors: action commands and walked routes, adding, removing and placing actors, their
// positions, directions and rail positions, and pausing the actors that a script doesn't move. The name is the ROM's
// own, from GFL_HeapAllocate's file argument. Function names from swan (https://github.com/ds-pokemon-hacking/swan,
// GPL-3.0)
// Additional helper and table names are our descriptive guesses.
#include "types.h"
#include "constants/directions.h"
#include "constants/sound.h"
#include "field/actor/actor.h"
#include "field/actor/actor_action_command.h"
#include "field/event/event_action_call.h"
#include "field/event/event_actor_move.h"
#include "field/event/event_dive.h"
#include "field/field_task.h"
#include "field/map/map.h"
#include "field/map/map_attribute.h"
#include "field/map/map_g3d_mapper.h"
#include "field/player/player.h"
#include "field/player/player_state.h"
#include "field/rail/rail_field_rail.h"
#include "field/script/script.h"
#include "field/script/script_command_field_actor.h"
#include "gfl/heap/heap.h"
#include "nitro/fx.h"
#include "system/game/game_data.h"
#include "system/game/game_system.h"
#include "system/game/game_vm.h"
#include "system/sound/sound_system.h"
#include "system/zone/zone_data.h"

u8 g_ScriptEventActorFlags;

// The world position of a tile's corner, and of its center
#define GRID_TO_FX32(n) ((n) * FX32_CONST(16))
#define GRID_CENTER(n) ((n) * FX32_CONST(16) + FX32_CONST(8))
// The tile of a world position
#define FX32_TO_GRID(x) (((x) >> FX32_SHIFT) / 16)
#define HEIGHT_TO_GRID(height) ((s16)(((height) >> 4) / FX32_ONE))

// The actor IDs of the follower and of the script's own actor
#define SCRIPT_ACTOR_FOLLOWER 0xf2
#define SCRIPT_ACTOR_SELF 0xf1

// The actors that DisableAllButEventActorsMovement left moving, which WaitAndDisableEventMovement stops once they
// finish
#define EVENT_ACTOR_PLAYER (1 << 0)
#define EVENT_ACTOR_FOLLOWER (1 << 1)
#define EVENT_ACTOR_PARENT (1 << 2)
#define EVENT_ACTOR_PAIR (1 << 3)

// The route's flags: walk through actors, through blocked tiles, or check only the map's bounds
#define WALK_ROUTE_FLAG_THROUGH_ACTORS (1 << 0)
#define WALK_ROUTE_FLAG_THROUGH_BLOCKED (1 << 1)
#define WALK_ROUTE_FLAG_BOUNDS_ONLY (1 << 2)

// The axis the route walks first
enum {
    WALK_ROUTE_AXIS_X,
    WALK_ROUTE_AXIS_Z,
};

// The steps toward the destination along an axis: +x, -x, -z and +z
enum {
    WALK_ROUTE_STEP_RIGHT,
    WALK_ROUTE_STEP_LEFT,
    WALK_ROUTE_STEP_UP,
    WALK_ROUTE_STEP_DOWN,
};

// An action command as the walked route writes it
typedef struct {
    u16 code;
    u16 count;
} WalkRouteActionCommand;

// The route that ScriptCommand_FieldActor_ActorWalkRoute has an actor walk: to the tile (x, z), first along axis
typedef struct {
    FieldScriptEnv *env;
    Field *field;
    u16 x;
    u16 z;
    // WALK_ROUTE_FLAG_*
    u16 flags;
    // Frames per tile
    u16 speed;
    u16 axis;
} WalkRoute;

static FieldActor *FindScriptEnvPlayerActor(FieldScriptEnv *env);

static const u32 ACTION_COMMAND_QUEUE_TURN_N_8F[2] = { ACTION_COMMAND(ACTION_COMMAND_STAY_WALK_8F + DIR_UP, 1),
                                                       ACTION_COMMAND_END };
static const u32 ACTION_COMMAND_QUEUE_TURN_S_8F[2] = { ACTION_COMMAND(ACTION_COMMAND_STAY_WALK_8F + DIR_DOWN, 1),
                                                       ACTION_COMMAND_END };
static const u32 ACTION_COMMAND_QUEUE_TURN_W_8F[2] = { ACTION_COMMAND(ACTION_COMMAND_STAY_WALK_8F + DIR_LEFT, 1),
                                                       ACTION_COMMAND_END };
static const u32 ACTION_COMMAND_QUEUE_TURN_E_8F[2] = { ACTION_COMMAND(ACTION_COMMAND_STAY_WALK_8F + DIR_RIGHT, 1),
                                                       ACTION_COMMAND_END };

static FieldActor *FindScriptActor(FieldScriptEnv *env, u16 id) {
    FieldActor *actor;
    MMSystem *mmSystem = GetScriptEnvActorSystem(env);

    if (id == SCRIPT_ACTOR_FOLLOWER) {
        actor = FindActorByMoveCode(mmSystem, MOVE_CODE_FOLLOW_PLAYER);
    } else if (id == SCRIPT_ACTOR_SELF) {
        ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
        // BUG: The script's own actor is never looked up, so the actor returned is garbage
#ifdef BUGFIX
        actor = ScriptWork_GetParentActor(work);
#endif
    } else {
        actor = FindFieldActor(mmSystem, id);
    }
    return actor;
}

BOOL ScriptCommand_FieldActor_ActorCommandExec(VM *vm, FieldScriptEnv *env) {
    FieldScriptEnv_GetScriptWork(env);
    u16 id = ScriptReadAny(vm, env);
    u32 offset = VM_Read32(vm);
    FieldActor *actor = FindScriptActor(env, id);

    if (actor == NULL) {
        return FALSE;
    }
    FieldScriptEnv_AddActionCommandTask(env, FieldActionCommandTCB_Create(actor, (const u32 *)(vm->pc + offset)));
    return FALSE;
}

// Adds the action command that walks count tiles in dir at the route's speed
static void WriteWalkRouteActionCommandCore(WalkRouteActionCommand *actionCommand, u32 dir, u16 *index, u16 count,
                                            WalkRoute *route) {
    u32 code;

    // The command that walks up at the speed, uphill's for 12 and 6 frames: the next three walk down, left and right
    switch (route->speed) {
    case 32:
        code = ACTION_COMMAND_WALK_32F;
        break;
    case 16:
        code = ACTION_COMMAND_WALK_16F;
        break;
    case 12:
        code = ACTION_COMMAND_WALK_UPHILL_8F;
        break;
    case 8:
        code = ACTION_COMMAND_WALK_8F;
        break;
    case 7:
        code = ACTION_COMMAND_WALK_7F;
        break;
    case 6:
        code = ACTION_COMMAND_WALK_UPHILL_4F;
        break;
    case 4:
        code = ACTION_COMMAND_WALK_4F;
        break;
    case 3:
        code = ACTION_COMMAND_WALK_3F;
        break;
    case 2:
        code = ACTION_COMMAND_WALK_2F;
        break;
    default:
        code = ACTION_COMMAND_WALK_16F;
        break;
    }
    switch (dir) {
    case DIR_UP:
        actionCommand[*index].code = code + DIR_UP;
        actionCommand[*index].count = count;
        break;
    case DIR_DOWN:
        actionCommand[*index].code = code + DIR_DOWN;
        actionCommand[*index].count = count;
        break;
    case DIR_LEFT:
        actionCommand[*index].code = code + DIR_LEFT;
        actionCommand[*index].count = count;
        break;
    case DIR_RIGHT:
        actionCommand[*index].code = code + DIR_RIGHT;
        actionCommand[*index].count = count;
        break;
    }
    (*index)++;
}

static void AdjustVecByDirection(u32 dir, VecFx32 *pos, u16 tiles) {
    switch (dir) {
    case DIR_UP:
        pos->z -= GRID_TO_FX32(tiles);
        break;
    case DIR_DOWN:
        pos->z += GRID_TO_FX32(tiles);
        break;
    case DIR_LEFT:
        pos->x -= GRID_TO_FX32(tiles);
        break;
    case DIR_RIGHT:
        pos->x += GRID_TO_FX32(tiles);
        break;
    }
}

static BOOL WalkRouteDestPositionBlockCheck(WalkRoute *route, VecFx32 pos) {
    FieldG3DMapper *mapper;
    u32 tileFlags;

    if (route->flags & WALK_ROUTE_FLAG_BOUNDS_ONLY) {
        mapper = Field_GetG3DMapper(route->field);
        tileFlags = GetTileFlags(GetTileTypeAtPosition(mapper, &pos));
        if (FieldG3DMapper_IsPositionOutOfBounds(mapper, &pos) == TRUE) {
            return TRUE;
        }
        return FALSE;
    }
    mapper = Field_GetG3DMapper(route->field);
    if (!(route->flags & WALK_ROUTE_FLAG_THROUGH_BLOCKED)) {
        tileFlags = GetTileFlags(GetTileTypeAtPosition(mapper, &pos));
        if ((tileFlags & TILE_FLAG_COLLISION) || (tileFlags & TILE_FLAG_WATER)) {
            return TRUE;
        }
    }
    if (FieldG3DMapper_IsPositionOutOfBounds(mapper, &pos) == TRUE) {
        return TRUE;
    }
    if (!(route->flags & WALK_ROUTE_FLAG_THROUGH_ACTORS)) {
        if (GetFirstActorOnGPosition(Field_GetActorSystem(route->field), FX32_TO_GRID(pos.x), FX32_TO_GRID(pos.z),
                                     TRUE) != NULL) {
            return TRUE;
        }
    }
    return FALSE;
}

// Steps around the blocked tile in dir: one tile and more to the side, then one tile in dir
static BOOL WalkRoute_Detour(u32 dir, VecFx32 *pos, WalkRouteActionCommand *actionCommand, u16 *index,
                             WalkRoute *route) {
    VecFx32 start;
    VecFx32 sideZ;
    VecFx32 sideX;
    u16 i;

    start.x = pos->x;
    start.y = pos->y;
    start.z = pos->z;

    switch (dir) {
    case DIR_LEFT:
    case DIR_RIGHT:
        for (i = 1;; i++) {
            sideZ = start;
            AdjustVecByDirection(DIR_UP, &sideZ, i);
            AdjustVecByDirection(dir, &sideZ, 1);
            if (!WalkRouteDestPositionBlockCheck(route, sideZ)) {
                WriteWalkRouteActionCommandCore(actionCommand, DIR_UP, index, i, route);
                WriteWalkRouteActionCommandCore(actionCommand, dir, index, 1, route);
                VEC_Set(pos, sideZ.x, sideZ.y, sideZ.z);
                break;
            }
            sideZ = start;
            AdjustVecByDirection(DIR_DOWN, &sideZ, i);
            AdjustVecByDirection(dir, &sideZ, 1);
            if (!WalkRouteDestPositionBlockCheck(route, sideZ)) {
                WriteWalkRouteActionCommandCore(actionCommand, DIR_DOWN, index, i, route);
                WriteWalkRouteActionCommandCore(actionCommand, dir, index, 1, route);
                VEC_Set(pos, sideZ.x, sideZ.y, sideZ.z);
                break;
            }
            if (i > 10) {
                return FALSE;
            }
        }
        break;
    case DIR_UP:
    case DIR_DOWN:
        for (i = 1;; i++) {
            sideX = start;
            AdjustVecByDirection(DIR_LEFT, &sideX, i);
            AdjustVecByDirection(dir, &sideX, 1);
            if (!WalkRouteDestPositionBlockCheck(route, sideX)) {
                WriteWalkRouteActionCommandCore(actionCommand, DIR_LEFT, index, i, route);
                WriteWalkRouteActionCommandCore(actionCommand, dir, index, 1, route);
                VEC_Set(pos, sideX.x, sideX.y, sideX.z);
                break;
            }
            sideX = start;
            AdjustVecByDirection(DIR_RIGHT, &sideX, i);
            AdjustVecByDirection(dir, &sideX, 1);
            if (!WalkRouteDestPositionBlockCheck(route, sideX)) {
                WriteWalkRouteActionCommandCore(actionCommand, DIR_RIGHT, index, i, route);
                WriteWalkRouteActionCommandCore(actionCommand, dir, index, 1, route);
                VEC_Set(pos, sideX.x, sideX.y, sideX.z);
                break;
            }
            if (i > 10) {
                return FALSE;
            }
        }
        break;
    }
    return TRUE;
}

// Walks one tile toward the destination, or around the tile if it is blocked
static void WalkRoute_WriteStep(u32 step, VecFx32 *pos, WalkRouteActionCommand *actionCommand, u16 *index,
                                WalkRoute *route) {
    VecFx32 next;
    u32 dir;

    VEC_Set(&next, pos->x, pos->y, pos->z);
    switch (step) {
    case WALK_ROUTE_STEP_LEFT:
        dir = DIR_LEFT;
        break;
    case WALK_ROUTE_STEP_RIGHT:
        dir = DIR_RIGHT;
        break;
    case WALK_ROUTE_STEP_UP:
        dir = DIR_UP;
        break;
    case WALK_ROUTE_STEP_DOWN:
        dir = DIR_DOWN;
        break;
    }
    AdjustVecByDirection(dir, &next, 1);
    if (WalkRouteDestPositionBlockCheck(route, next)) {
        WalkRoute_Detour(dir, pos, actionCommand, index, route);
        return;
    }
    WriteWalkRouteActionCommandCore(actionCommand, dir, index, 1, route);
    AdjustVecByDirection(dir, pos, 1);
}

// Walks back to the line the route started on, after a step around a blocked tile
static BOOL WalkRoute_ReturnToLine(u32 step, fx32 line, fx32 now, VecFx32 *pos, WalkRouteActionCommand *actionCommand,
                                   u16 *index, WalkRoute *route) {
    VecFx32 next;
    s16 diff = FX32_TO_GRID(now) - FX32_TO_GRID(line);
    u32 dir;
    u16 count;

    VEC_Set(&next, pos->x, pos->y, pos->z);
    switch (step) {
    case WALK_ROUTE_STEP_RIGHT:
    case WALK_ROUTE_STEP_LEFT:
        if (diff > 0) {
            dir = DIR_UP;
        } else {
            dir = DIR_DOWN;
        }
        break;
    case WALK_ROUTE_STEP_UP:
    case WALK_ROUTE_STEP_DOWN:
        dir = DIR_LEFT;
        if (diff <= 0) {
            dir = DIR_RIGHT;
        }
        break;
    }
    count = diff < 0 ? -diff : diff;
    AdjustVecByDirection(dir, &next, count);
    if (WalkRouteDestPositionBlockCheck(route, next)) {
        return FALSE;
    }
    WriteWalkRouteActionCommandCore(actionCommand, dir, index, count, route);
    AdjustVecByDirection(dir, pos, count);
    return TRUE;
}

// Walks along one axis until pos reaches dest on it
static void WalkRoute_WriteAxis(WalkRouteActionCommand *actionCommand, u16 *index, VecFx32 *pos, VecFx32 *dest,
                                WalkRoute *route) {
    fx32 *positionOther;
    u32 step;
    fx32 *positionAxis;
    fx32 *destAxis;
    fx32 line;

    if (route->axis == WALK_ROUTE_AXIS_X) {
        positionOther = &pos->z;
        line = pos->z;
        if (dest->x > pos->x) {
            step = WALK_ROUTE_STEP_RIGHT;
        } else {
            step = WALK_ROUTE_STEP_LEFT;
        }
        positionAxis = &pos->x;
        destAxis = &dest->x;
    } else {
        line = pos->x;
        positionOther = &pos->x;
        if (dest->z > pos->z) {
            step = WALK_ROUTE_STEP_DOWN;
        } else {
            step = WALK_ROUTE_STEP_UP;
        }
        positionAxis = &pos->z;
        destAxis = &dest->z;
    }
    while (FX32_TO_GRID(*positionAxis) != FX32_TO_GRID(*destAxis)) {
        WalkRoute_WriteStep(step, pos, actionCommand, index, route);
        if (*positionOther != line && FX32_TO_GRID(*positionAxis) != FX32_TO_GRID(*destAxis)) {
            if (WalkRoute_ReturnToLine(step, line, *positionOther, pos, actionCommand, index, route) == TRUE) {
                line = *positionOther;
            }
        }
    }
}

static u16 CreateRouteActionQueue(WalkRouteActionCommand *actionCommand, FieldActor *actor, WalkRoute *route) {
    VecFx32 pos;
    VecFx32 dest;
    u16 index = 0;

    CopyActorWPosition(actor, &pos);
    dest.x = GRID_TO_FX32(route->x);
    dest.z = GRID_TO_FX32(route->z);
    // BUG: The original passes an unset destination Y to the tile and bounds checks
#ifdef BUGFIX
    dest.y = pos.y;
    WalkRouteDestPositionBlockCheck(route, dest);
#else
    WalkRouteDestPositionBlockCheck(route, dest);
#endif
    WalkRoute_WriteAxis(actionCommand, &index, &pos, &dest, route);
    route->axis = route->axis == WALK_ROUTE_AXIS_X ? WALK_ROUTE_AXIS_Z : WALK_ROUTE_AXIS_X;
    WalkRoute_WriteAxis(actionCommand, &index, &pos, &dest, route);
    // The route ends with ACTION_COMMAND_END_KEEP, not ACTION_COMMAND_END
    actionCommand[index].code = ACTION_COMMAND_END_KEEP;
    actionCommand[index].count = 0;
    return index;
}

BOOL ScriptCommand_FieldActor_ActorWalkRoute(VM *vm, FieldScriptEnv *env) {
    WalkRoute route;
    u16 id = ScriptReadAny(vm, env);
    ScriptFieldWork *fieldWork = ScriptWork_GetFieldWork(FieldScriptEnv_GetScriptWork(env));
    HeapID heapId = Field_GetHeapID(fieldWork->field);
    FieldActor *actor = FindScriptActor(env, id);
    WalkRouteActionCommand *actionCommand;

    if (actor == NULL) {
        return FALSE;
    }
    actionCommand = GFL_HeapAllocate(heapId, sizeof(WalkRouteActionCommand) * 30, TRUE, "scrcmd_fldmmdl.c", 793);
    route.env = env;
    route.field = fieldWork->field;
    route.x = ScriptReadAny(vm, env);
    route.z = ScriptReadAny(vm, env);
    route.flags = ScriptReadAny(vm, env);
    route.speed = ScriptReadAny(vm, env);
    route.axis = ScriptReadAny(vm, env);
    CreateRouteActionQueue(actionCommand, actor, &route);
    FieldScriptEnv_AddActionCommandTask(env, FieldActionCommandTCB_Create(actor, (const u32 *)actionCommand));
    return FALSE;
}

static BOOL ScriptNative_ActionCommandWait(VM *vm, void *data) {
    if (!FieldScriptEnv_CheckActionCommandQueueRunning(data)) {
        return TRUE;
    }
    return FALSE;
}

BOOL ScriptCommand_FieldActor_ActorCommandWait(VM *vm, FieldScriptEnv *env) {
    VM_SetNativeCallback(vm, ScriptNative_ActionCommandWait);
    return TRUE;
}

BOOL ScriptCommand_FieldActor_ActorGetMoveCode(VM *vm, FieldScriptEnv *env) {
    MMSystem *mmSystem = GetScriptEnvActorSystem(env);
    u16 *result = ScriptReadVar(vm, env);

    *result = 0;
    *result = GetActorMoveCode(FindFieldActor(mmSystem, ScriptReadAny(vm, env)));
    return FALSE;
}

BOOL ScriptCommand_FieldActor_ActorSetMoveCode(VM *vm, FieldScriptEnv *env) {
    MMSystem *mmSystem = GetScriptEnvActorSystem(env);
    u16 id = ScriptReadAny(vm, env);
    u16 moveCode = ScriptReadAny(vm, env);

    ChangeActorMoveCodeSequence(FindFieldActor(mmSystem, id), moveCode);
    return FALSE;
}

BOOL ScriptCommand_FieldActor_ActorGetGPosition(VM *vm, FieldScriptEnv *env) {
    MMSystem *mmSystem = GetScriptEnvActorSystem(env);
    FieldActor *actor = FindFieldActor(mmSystem, ScriptReadAny(vm, env));
    u16 *x = ScriptReadVar(vm, env);
    u16 *z = ScriptReadVar(vm, env);

    *x = GetGPositionX(actor);
    *z = GetGPositionZ(actor);
    return FALSE;
}

BOOL ScriptCommand_FieldActor_PlayerGetGPosition(VM *vm, FieldScriptEnv *env) {
    ScriptFieldWork *fieldWork = ScriptWork_GetFieldWork(FieldScriptEnv_GetScriptWork(env));
    FieldActor *actor = FieldPlayer_GetActor(Field_GetPlayer(fieldWork->field));
    u16 *x = ScriptReadVar(vm, env);
    u16 *z = ScriptReadVar(vm, env);

    *x = GetGPositionX(actor);
    *z = GetGPositionZ(actor);
    return FALSE;
}

BOOL ScriptCommand_FieldActor_PlayerGetDirection(VM *vm, FieldScriptEnv *env) {
    FieldActor *actor = FindScriptEnvPlayerActor(env);
    u16 *result = ScriptReadVar(vm, env);

    *result = GetActorFaceDirection(actor);
    return FALSE;
}

BOOL ScriptCommand_FieldActor_ActorNew(VM *vm, FieldScriptEnv *env) {
    ScriptFieldWork *fieldWork = ScriptWork_GetFieldWork(FieldScriptEnv_GetScriptWork(env));
    u16 x = ScriptReadAny(vm, env);
    u16 z = ScriptReadAny(vm, env);
    u16 dir = ScriptReadAny(vm, env);
    u16 id = ScriptReadAny(vm, env);
    u16 objCode = ScriptReadAny(vm, env);
    u16 moveCode = ScriptReadAny(vm, env);
    u16 zoneId = Field_GetPlayerStateZoneID(fieldWork->field);
    MMSystem *mmSystem = GetScriptEnvActorSystem(env);
    FieldActor *actor = CreateNewActorByParam(
        mmSystem, x, z, dir, id,
        ResolvePossibleWKOBJCODE(GameData_GetEventWork(FieldScriptEnv_GetGameData(env)), objCode), moveCode, zoneId);

    if (actor != NULL) {
        DisableActorMovement(actor);
    }
    return FALSE;
}

BOOL ScriptCommand_FieldActor_ActorDelete(VM *vm, FieldScriptEnv *env) {
    MMSystem *mmSystem = GetScriptEnvActorSystem(env);
    FieldActor *actor = FindFieldActor(mmSystem, ScriptReadAny(vm, env));

    if (actor != NULL) {
        DeleteActor(actor);
    }
    return FALSE;
}

BOOL ScriptCommand_FieldActor_ActorAdd(VM *vm, FieldScriptEnv *env) {
    MMSystem *mmSystem = GetScriptEnvActorSystem(env);
    GameData *gameData = FieldScriptEnv_GetGameData(env);
    EventData *eventData = GameData_GetEventData(gameData);
    u32 count = GetZoneNPCsCount(eventData);
    u16 zoneId = PlayerState_GetZoneID(GameData_GetPlayerState(gameData));
    u16 uid = ScriptReadAny(vm, env);

    if (count != 0) {
        EventWork *eventWork = GameData_GetEventWork(gameData);
        FieldActor *actor = SpawnZoneNPCByUID(mmSystem, GetZoneNPCs(eventData), zoneId, count, eventWork, uid);

        if (actor != NULL) {
            DisableActorMovement(actor);
        }
    }
    return FALSE;
}

BOOL ScriptCommand_FieldActor_ActorSetGPosition(VM *vm, FieldScriptEnv *env) {
    u16 id = ScriptReadAny(vm, env);
    s16 x = ScriptReadAny(vm, env);
    s16 y = ScriptReadAny(vm, env);
    s16 z = ScriptReadAny(vm, env);
    u16 dir = ScriptReadAny(vm, env);
    FieldActor *actor = FindFieldActor(GetScriptEnvActorSystem(env), id);

    if (actor != NULL) {
        SetActorGPosition(actor, x, y, z, dir);
    }
    return FALSE;
}

BOOL ScriptCommand_FieldActor_ActorGetSpawnFlag(VM *vm, FieldScriptEnv *env) {
    u16 id = ScriptReadAny(vm, env);
    u16 *result = ScriptReadVar(vm, env);
    FieldActor *actor = FindFieldActor(GetScriptEnvActorSystem(env), id);

    if (actor != NULL) {
        *result = GetActorSpawnFlag(actor);
    }
    return FALSE;
}

BOOL ScriptCommand_FieldActor_ActorGetUserParam(VM *vm, FieldScriptEnv *env) {
    u16 id = ScriptReadAny(vm, env);
    u16 index = ScriptReadAny(vm, env);
    u16 *result = ScriptReadVar(vm, env);
    FieldActor *actor = FindFieldActor(GetScriptEnvActorSystem(env), id);

    if (index <= 2 && actor != NULL) {
        *result = GetActorUserParam(actor, index);
    }
    return FALSE;
}

BOOL ScriptCommand_FieldActor_SetActorZoneDeleteOff(VM *vm, FieldScriptEnv *env) {
    u16 id = ScriptReadAny(vm, env);
    FieldActor *actor = FindFieldActor(GetScriptEnvActorSystem(env), id);

    if (actor != NULL) {
        SetActorFlag32(actor, TRUE);
    }
    return FALSE;
}

// Stops each actor that DisableAllButEventActorsMovement left moving once it has finished its move
static BOOL WaitAndDisableEventMovement(VM *vm, void *data) {
    FieldScriptEnv *env = data;
    FieldActor *parent = ScriptWork_GetParentActor(FieldScriptEnv_GetScriptWork(env));
    FieldActor *actor = FindScriptEnvPlayerActor(env);
    MMSystem *mmSystem = GetScriptEnvActorSystem(env);

    if ((g_ScriptEventActorFlags & EVENT_ACTOR_PLAYER) && FieldActor_CheckActionCommandEnd(actor) == TRUE) {
        DisableActorMovement(actor);
        g_ScriptEventActorFlags &= ~EVENT_ACTOR_PLAYER;
    }
    if ((g_ScriptEventActorFlags & EVENT_ACTOR_PARENT) && IsActorFlag16(parent) == FALSE) {
        DisableActorMovement(parent);
        g_ScriptEventActorFlags &= ~EVENT_ACTOR_PARENT;
    }
    if (g_ScriptEventActorFlags & EVENT_ACTOR_FOLLOWER) {
        actor = FindActorByMoveCode(mmSystem, MOVE_CODE_FOLLOW_PLAYER);
        if (IsActorFlag16(actor) == FALSE) {
            DisableActorMovement(actor);
            g_ScriptEventActorFlags &= ~EVENT_ACTOR_FOLLOWER;
        }
    }
    if (g_ScriptEventActorFlags & EVENT_ACTOR_PAIR) {
        parent = FindPairedTrainerActor(parent);
        if (parent == NULL) {
            g_ScriptEventActorFlags &= ~EVENT_ACTOR_PAIR;
        } else if (IsActorFlag16(parent) == FALSE) {
            DisableActorMovement(parent);
            g_ScriptEventActorFlags &= ~EVENT_ACTOR_PAIR;
        }
    }
    if (g_ScriptEventActorFlags == 0) {
        return TRUE;
    }
    return FALSE;
}

// Stops every actor but the player, the script's actor, the follower and the paired Trainer, and waits for those to
// finish their moves
static BOOL DisableAllButEventActorsMovement(VM *vm, FieldScriptEnv *env) {
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    MMSystem *mmSystem = GetScriptEnvActorSystem(env);
    FieldActor *parent = ScriptWork_GetParentActor(work);
    FieldActor *player = FindScriptEnvPlayerActor(env);
    FieldActor *follower = FindActorByMoveCode(mmSystem, MOVE_CODE_FOLLOW_PLAYER);
    FieldActor *pair = FindPairedTrainerActor(parent);

    g_ScriptEventActorFlags = 0;
    DisableAllActorsMovement(mmSystem);
    if (FieldActor_CheckActionCommandEnd(player) == FALSE) {
        g_ScriptEventActorFlags |= EVENT_ACTOR_PLAYER;
        EnableActorMovement(player);
    }
    if (parent != NULL && IsActorFlag16(parent) == TRUE) {
        g_ScriptEventActorFlags |= EVENT_ACTOR_PARENT;
        EnableActorMovement(parent);
    }
    if (follower != NULL && IsActorFlag16(follower) == TRUE) {
        g_ScriptEventActorFlags |= EVENT_ACTOR_FOLLOWER;
        EnableActorMovement(follower);
    }
    if (pair != NULL && IsActorFlag16(pair) == TRUE) {
        g_ScriptEventActorFlags |= EVENT_ACTOR_PAIR;
        EnableActorMovement(pair);
    }
    VM_SetNativeCallback(vm, WaitAndDisableEventMovement);
    return TRUE;
}

static BOOL WaitAndDisableFollowerMovement(VM *vm, void *data) {
    FieldScriptEnv *env = data;
    FieldScriptEnv_GetScriptWork(env);
    FieldActor *follower = FindActorByMoveCode(GetScriptEnvActorSystem(env), MOVE_CODE_FOLLOW_PLAYER);

    if (IsActorFlag16(follower) == FALSE) {
        DisableActorMovement(follower);
        return TRUE;
    }
    return FALSE;
}

BOOL PauseEventMModels(VM *vm, FieldScriptEnv *env) {
    if (ScriptWork_GetParentActor(FieldScriptEnv_GetScriptWork(env)) == NULL) {
        MMSystem *mmSystem = GetScriptEnvActorSystem(env);
        FieldActor *follower;

        DisableAllActorsMovement(mmSystem);
        follower = FindActorByMoveCode(mmSystem, MOVE_CODE_FOLLOW_PLAYER);
        if (follower != NULL && IsActorFlag16(follower) == TRUE) {
            EnableActorMovement(follower);
            VM_SetNativeCallback(vm, WaitAndDisableFollowerMovement);
            return TRUE;
        }
    } else {
        return DisableAllButEventActorsMovement(vm, env);
    }
    return FALSE;
}

void EnableAllActorsMovementScript(FieldScriptEnv *env) {
    EnableAllActorsMovement(GetScriptEnvActorSystem(env));
}

BOOL ScriptCommand_FieldActor_ActorSetEyeToEye(VM *vm, FieldScriptEnv *env) {
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    u16 dir = GetInverseDirection(GetActorFaceDirection(FindScriptEnvPlayerActor(env)));
    FieldActor *actor = ScriptWork_GetParentActor(work);

    if (actor != NULL) {
        CheckSetActorFaceDirection(actor, dir);
        FieldActor_SetDrawStatus(actor, DRAW_STATUS_STOP);
    }
    return FALSE;
}

BOOL ScriptCommand_FieldActor_ActorFindByGPosition(VM *vm, FieldScriptEnv *env) {
    ScriptFieldWork *fieldWork = ScriptWork_GetFieldWork(FieldScriptEnv_GetScriptWork(env));
    Field *field = fieldWork->field;
    u16 *uid = ScriptReadVar(vm, env);
    u16 *found = ScriptReadVar(vm, env);
    u16 x = ScriptReadAny(vm, env);
    u16 y = ScriptReadAny(vm, env);
    u16 z = ScriptReadAny(vm, env);
    FieldActor *actor = FindActorByGPosition(Field_GetActorSystem(field), x, z, GRID_TO_FX32(y), FX32_CONST(8), FALSE);

    if (actor != NULL) {
        *found = TRUE;
        *uid = GetActorUID(actor);
    } else {
        *found = FALSE;
    }
    return FALSE;
}

BOOL ScriptCommand_FieldActor_PlayerGetActorInFront(VM *vm, FieldScriptEnv *env) {
    FieldPlayer *player = Field_GetPlayer(GSYS_GetField(FieldScriptEnv_GetGameSystem(env)));
    u16 *uid = ScriptReadVar(vm, env);
    u16 *found = ScriptReadVar(vm, env);
    FieldActor *actor = FieldPlayer_GetActorInFrontEx(player, FX32_CONST(8));

    if (actor != NULL) {
        *found = TRUE;
        *uid = GetActorUID(actor);
    } else {
        *found = FALSE;
    }
    return FALSE;
}

static BOOL ScriptNative_WaitPlayerSpecialSequence(VM *vm, void *data) {
    FieldScriptEnv *env = data;
    ScriptFieldWork *fieldWork = ScriptWork_GetFieldWork(FieldScriptEnv_GetScriptWork(env));

    if (FieldPlayer_StepFormChange(Field_GetPlayer(fieldWork->field)) == TRUE) {
        return TRUE;
    }
    return FALSE;
}

BOOL ScriptCommand_FieldActor_PlayerSetSpecialSequence(VM *vm, FieldScriptEnv *env) {
    ScriptFieldWork *fieldWork = ScriptWork_GetFieldWork(FieldScriptEnv_GetScriptWork(env));
    u16 seq = VM_Read16(vm);
    FieldPlayer *player = Field_GetPlayer(fieldWork->field);

    FieldPlayer_SetSpecialSequence(player, seq);
    if (FieldPlayer_StepFormChange(player) == TRUE) {
        return FALSE;
    }
    VM_SetNativeCallback(vm, ScriptNative_WaitPlayerSpecialSequence);
    return TRUE;
}

BOOL ScriptCommand_FieldActor_PlayerMoveToYAsync(VM *vm, FieldScriptEnv *env) {
    VecFx32 pos;
    ScriptFieldWork *fieldWork = ScriptWork_GetFieldWork(FieldScriptEnv_GetScriptWork(env));
    Field *field = fieldWork->field;
    FieldTaskManager *taskManager = Field_GetTaskManager(field);
    u16 negate = ScriptReadAny(vm, env);
    u16 frames = ScriptReadAny(vm, env);
    u16 y = ScriptReadAny(vm, env);
    u16 up = ScriptReadAny(vm, env);
    s32 duration = frames;

    if (negate) {
        duration = -frames;
    }
    if (up == 0) {
        VEC_Set(&pos, 0, -y * FX32_ONE, 0);
    } else {
        VEC_Set(&pos, 0, y * FX32_ONE, 0);
    }
    FieldTaskManager_AddTask(
        taskManager, FieldActorMoveTask_CreateAbs(field, duration, &pos, FieldPlayer_GetActor(Field_GetPlayer(field))),
        0);
    return FALSE;
}

BOOL ScriptCommand_FieldActor_PlayerMoveToYAsync_0248(VM *vm, FieldScriptEnv *env) {
    VecFx32 pos;
    ScriptFieldWork *fieldWork = ScriptWork_GetFieldWork(FieldScriptEnv_GetScriptWork(env));
    Field *field = fieldWork->field;
    FieldTaskManager *taskManager = Field_GetTaskManager(field);
    u16 negate = ScriptReadAny(vm, env);
    u16 frames = ScriptReadAny(vm, env);
    u16 y = ScriptReadAny(vm, env);
    u16 up = ScriptReadAny(vm, env);
    s32 duration = frames;

    if (negate) {
        duration = -frames;
    }
    if (up == 0) {
        VEC_Set(&pos, 0, -y * FX32_ONE, 0);
    } else {
        VEC_Set(&pos, 0, y * FX32_ONE, 0);
    }
    FieldTaskManager_AddTask(
        taskManager, FieldActorMoveTask_CreateAbs(field, duration, &pos, FieldPlayer_GetActor(Field_GetPlayer(field))),
        0);
    return FALSE;
}

static FieldActor *FindScriptEnvPlayerActor(FieldScriptEnv *env) {
    return FindPlayerFieldActor(GetScriptEnvActorSystem(env));
}

// Turns the player to face the trigger the player stands on
BOOL ScriptCommand_FieldActor_PlayerTurnByTrigger(VM *vm, FieldScriptEnv *env) {
    int i;
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    ScriptFieldWork *fieldWork = ScriptWork_GetFieldWork(work);
    Field *field = fieldWork->field;
    GameData *gameData = FieldScriptEnv_GetGameData(env);
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    u16 dirs[4] = { DIR_UP, DIR_DOWN, DIR_LEFT, DIR_RIGHT };
    EventData *eventData = GameData_GetEventData(gameData);
    EventWork *eventWork = GameData_GetEventWork(gameData);
    FieldPlayer *player = Field_GetPlayer(field);
    VecFx32 pos;
    u32 dir;
    u32 trigDirection;
    u32 faceDirection;
    const u32 *action;

    FieldPlayer_GetWPosition(player, &pos);
    for (i = 0; i < 4; i++) {
        trigDirection = dirs[i];
        if (FindTriggerAtPositionGrid(eventData, eventWork, &pos, trigDirection) != NULL) {
            dir = trigDirection;
            break;
        }
    }
    // BUG: With no trigger, the original compares an uninitialized direction.
#ifdef BUGFIX
    if (i == NELEMS(dirs)) {
        return FALSE;
    }
    faceDirection = FieldPlayer_GetFaceDirection(player);
#else
    faceDirection = FieldPlayer_GetFaceDirection(player);
#endif
    if (faceDirection != dir) {
        if (dir == DIR_UP) {
            action = ACTION_COMMAND_QUEUE_TURN_N_8F;
        } else if (dir == DIR_DOWN) {
            action = ACTION_COMMAND_QUEUE_TURN_S_8F;
        } else if (dir == DIR_LEFT) {
            action = ACTION_COMMAND_QUEUE_TURN_W_8F;
        } else if (dir == DIR_RIGHT) {
            action = ACTION_COMMAND_QUEUE_TURN_E_8F;
        } else {
            return FALSE;
        }
        ScriptWork_CallEvent(work, EventActionCall_Create(gsys, field, ACTOR_UID_PLAYER, action));
        return TRUE;
    }
    return FALSE;
}

BOOL ScriptCommand_FieldActor_PlayerGetExState(VM *vm, FieldScriptEnv *env) {
    ScriptFieldWork *fieldWork = ScriptWork_GetFieldWork(FieldScriptEnv_GetScriptWork(env));
    FieldPlayer *player = Field_GetPlayer(fieldWork->field);
    u16 *result = ScriptReadVar(vm, env);

    switch (FieldPlayer_GetExState(player)) {
    case FIELD_PLAYER_EXSTATE_NONE:
        *result = FIELD_PLAYER_EXSTATE_NONE;
        break;
    case FIELD_PLAYER_EXSTATE_CYCLING:
        *result = FIELD_PLAYER_EXSTATE_CYCLING;
        break;
    case FIELD_PLAYER_EXSTATE_SURF:
        *result = FIELD_PLAYER_EXSTATE_SURF;
        break;
    case FIELD_PLAYER_EXSTATE_DIVE:
        *result = FIELD_PLAYER_EXSTATE_DIVE;
        break;
    default:
        *result = FIELD_PLAYER_EXSTATE_NONE;
        break;
    }
    return FALSE;
}

BOOL ScriptCommand_FieldActor_ActorJumpToGPosition(VM *vm, FieldScriptEnv *env) {
    VecFx32 start;
    VecFx32 end;
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    u16 id = ScriptReadAny(vm, env);
    u16 x = ScriptReadAny(vm, env);
    u16 y = ScriptReadAny(vm, env);
    u16 z = ScriptReadAny(vm, env);
    MMSystem *mmSystem = GetScriptEnvActorSystem(env);
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    FieldActor *actor = FindFieldActor(mmSystem, id);

    CopyActorWPosition(actor, &start);
    end.x = GRID_CENTER(x);
    end.y = GRID_TO_FX32(y);
    end.z = GRID_CENTER(z);
    ScriptWork_CallEvent(work, EventActorJump_Create(gsys, actor, &start, &end));
    return TRUE;
}

BOOL ScriptCommand_FieldActor_CheckPlayerFormModel(VM *vm, FieldScriptEnv *env) {
    ScriptFieldWork *fieldWork = ScriptWork_GetFieldWork(FieldScriptEnv_GetScriptWork(env));
    FieldPlayer *player = Field_GetPlayer(fieldWork->field);
    u16 *result = ScriptReadVar(vm, env);

    *result = FieldPlayer_CheckFormModel(player);
    return FALSE;
}

BOOL ScriptCommand_FieldActor_ActorMoveLinear(VM *vm, FieldScriptEnv *env) {
    VecFx32 start;
    VecFx32 end;
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    u16 id = ScriptReadAny(vm, env);
    u16 x = ScriptReadAny(vm, env);
    u16 y = ScriptReadAny(vm, env);
    u16 z = ScriptReadAny(vm, env);
    u16 frames = ScriptReadAny(vm, env);
    FieldActor *actor = FindScriptActor(env, id);
    GameEvent *event;

    if (actor == NULL) {
        return FALSE;
    }
    CopyActorWPosition(actor, &start);
    end.x = GRID_CENTER(x);
    end.y = GRID_TO_FX32(y);
    end.z = GRID_CENTER(z);
    event = EventActorLinearMove_Create(gsys, actor, &start, &end, frames);
    if (event == NULL) {
        return FALSE;
    }
    ScriptWork_CallEvent(work, event);
    return TRUE;
}

BOOL ScriptCommand_FieldActor_PlayerGetRailPosition(VM *vm, FieldScriptEnv *env) {
    FieldActor *actor = FindScriptEnvPlayerActor(env);
    u16 *lineIndex = ScriptReadVar(vm, env);
    u16 *front = ScriptReadVar(vm, env);
    u16 *side = ScriptReadVar(vm, env);

    SetWorkToActorRailPosition(FieldActor_GetRailUnit(actor), lineIndex, front, side);
    return FALSE;
}

BOOL ScriptCommand_FieldActor_ActorGetRailPosition(VM *vm, FieldScriptEnv *env) {
    MMSystem *mmSystem = GetScriptEnvActorSystem(env);
    FieldActor *actor = FindFieldActor(mmSystem, ScriptReadAny(vm, env));
    u16 *lineIndex = ScriptReadVar(vm, env);
    u16 *front = ScriptReadVar(vm, env);
    u16 *side = ScriptReadVar(vm, env);

    SetWorkToActorRailPosition(FieldActor_GetRailUnit(actor), lineIndex, front, side);
    return FALSE;
}

BOOL ScriptCommand_FieldActor_ActorPlayRailSlipdown(VM *vm, FieldScriptEnv *env) {
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    MMSystem *mmSystem = GetScriptEnvActorSystem(env);
    FieldActor *actor = FindFieldActor(mmSystem, ScriptReadAny(vm, env));
    ScriptFieldWork *fieldWork = ScriptWork_GetFieldWork(work);

    ScriptWork_CallEvent(work, EventRailSlipdown_CreateActor(gsys, fieldWork->field, actor));
    return TRUE;
}

BOOL ScriptCommand_FieldActor_PlayerSetRailPosition(VM *vm, FieldScriptEnv *env) {
    RailPosition railPosition;
    FieldActor *actor = FindScriptEnvPlayerActor(env);
    u16 lineIndex = ScriptReadAny(vm, env);
    u16 front = ScriptReadAny(vm, env);
    u16 side = ScriptReadAny(vm, env);
    RailUnit *unit = FieldActor_GetRailUnit(actor);

    RailUnit_SetLineLocation(unit, lineIndex, front, side);
    RailUnit_GetRailPosition(unit, &railPosition);
    SetActorInitedPositionRail(actor, &railPosition);
    return FALSE;
}

BOOL ScriptCommand_FieldActor_ActorSetRailPosition(VM *vm, FieldScriptEnv *env) {
    RailPosition railPosition;
    MMSystem *mmSystem = GetScriptEnvActorSystem(env);
    FieldActor *actor = FindFieldActor(mmSystem, ScriptReadAny(vm, env));
    u16 lineIndex = ScriptReadAny(vm, env);
    u16 front = ScriptReadAny(vm, env);
    u16 side = ScriptReadAny(vm, env);
    RailUnit *unit = FieldActor_GetRailUnit(actor);

    RailUnit_SetLineLocation(unit, lineIndex, front, side);
    RailUnit_GetRailPosition(unit, &railPosition);
    SetActorInitedPositionRail(actor, &railPosition);
    return FALSE;
}

BOOL ScriptCommand_FieldActor_ActorPlayTeleportSequence(VM *vm, FieldScriptEnv *env) {
    VecFx32 offset;
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    u16 id = ScriptReadAny(vm, env);
    FieldActor *actor = FindFieldActor(GetScriptEnvActorSystem(env), id);
    ScriptFieldWork *fieldWork = ScriptWork_GetFieldWork(work);
    Field *field = fieldWork->field;
    FieldTaskManager *taskManager = Field_GetTaskManager(field);
    FieldTask *moveTask;

    GFL_SoundSEPlay(SEQ_SE_FLD_05);
    offset.x = 0;
    offset.y = FX32_CONST(150);
    offset.z = 0;
    moveTask = FieldActorMoveTask_CreateRel(field, 24, &offset, actor);
    FieldTaskManager_AddTask(taskManager, FieldActorSpinTask_Create(field, 24, 3, actor), 0);
    FieldTaskManager_AddTask(taskManager, moveTask, 0);
    return FALSE;
}

BOOL ScriptCommand_FieldActor_ActorFallDownToXZ(VM *vm, FieldScriptEnv *env) {
    VecFx32 pos;
    fx32 height;
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    u16 id = ScriptReadAny(vm, env);
    u16 x = ScriptReadAny(vm, env);
    u16 z = ScriptReadAny(vm, env);
    u16 dir = ScriptReadAny(vm, env);
    FieldActor *actor = FindFieldActor(GetScriptEnvActorSystem(env), id);
    ScriptFieldWork *fieldWork = ScriptWork_GetFieldWork(work);
    Field *field = fieldWork->field;
    FieldTaskManager *taskManager = Field_GetTaskManager(field);

    if (actor == NULL) {
        return FALSE;
    }
    height = 0;
    pos.x = GRID_CENTER(x);
    pos.y = FX32_CONST(250);
    pos.z = GRID_CENTER(z);
    GetHeightFromMap(actor, &pos, &height);
    pos.y = height;
    SetActorGPosition(actor, x, HEIGHT_TO_GRID(pos.y), z, dir);
    SetActorWPositionValue(actor, &pos);
    {
        VecFx32 offset = { 0, FX32_CONST(250), 0 };

        SetActorWPositionOffset(actor, &offset);
    }
    FieldTaskManager_AddTask(taskManager, FieldActorFallTask_Create(field, actor, 40, 250), 0);
    return FALSE;
}
