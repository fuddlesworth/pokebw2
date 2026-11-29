// The script commands that change the map: warps, warp pads, quicksand, the Union Room, rails and flying. The ROM has
// no name for the file; scrcmd_mapchange.c is descriptive. Function names from swan
// (https://github.com/ds-pokemon-hacking/swan, GPL-3.0)
#include "types.h"
#include "constants/directions.h"
#include "field/effect/effect.h"
#include "field/event/event_data.h"
#include "field/event/event_map_change.h"
#include "field/field_grid.h"
#include "field/map/map.h"
#include "field/map/map_no_grid_mapper.h"
#include "field/script/script.h"
#include "field/script/script_command_map_change.h"
#include "gfl/heap/heap.h"
#include "nitro/fx.h"
#include "system/game/game_data.h"
#include "system/game/game_event.h"
#include "system/game/game_system.h"
#include "system/game/game_vm.h"
#include "system/zone/zone_data.h"

// The world position of a tile

BOOL ScriptCommand_MapChange_MapChangeWarp(VM *vm, FieldScriptEnv *env) {
    VecFx32 pos;
    GameSystem *gsys = ScriptWork_GetGameSystem(FieldScriptEnv_GetScriptWork(env));
    Field *field = GSYS_GetField(gsys);
    u16 zoneId = VM_Read16(vm);
    u16 x = VM_Read16(vm);
    u16 z = VM_Read16(vm);
    u16 dir = VM_Read16(vm);
    GameEvent *event;

    pos.x = FIELD_GRID_TO_FX32(x);
    pos.y = 0;
    pos.z = FIELD_GRID_TO_FX32(z);
    event = GSYS_GetNowEvent(gsys);
    GameEvent_ChainNext(event, EventMapChangeWarp_CreateGrid(gsys, field, zoneId, &pos, dir, FALSE));
    return TRUE;
}

BOOL ScriptCommand_MapChange_MapChangeFake(VM *vm, FieldScriptEnv *env) {
    VecFx32 pos;
    GameSystem *gsys = ScriptWork_GetGameSystem(FieldScriptEnv_GetScriptWork(env));
    Field *field = GSYS_GetField(gsys);
    u16 zoneId = VM_Read16(vm);
    u16 x = VM_Read16(vm);
    u16 z = VM_Read16(vm);
    u16 dir = VM_Read16(vm);
    GameEvent *event;

    pos.x = FIELD_GRID_TO_FX32(x);
    pos.y = 0;
    pos.z = FIELD_GRID_TO_FX32(z);
    event = GSYS_GetNowEvent(gsys);
    GameEvent_ChainNext(event, EventMapChangeFakeWarp_Create(gsys, field, zoneId, &pos, dir));
    return TRUE;
}

// Sink into the quicksand under the player
BOOL ScriptCommand_MapChange_MapChangeQuicksand(VM *vm, FieldScriptEnv *env) {
    VecFx32 effectPosition;
    VecFx32 pos;
    VecFx32 playerPosition;
    ZoneTrigger *trigger;
    GameData *gameData;
    EventData *eventData;
    EventWork *eventWork;
    GameEvent *event;
    FieldActor *actor;
    GameSystem *gsys = ScriptWork_GetGameSystem(FieldScriptEnv_GetScriptWork(env));
    Field *field = GSYS_GetField(gsys);
    u16 zoneId = VM_Read16(vm);
    u16 x = VM_Read16(vm);
    u16 z = VM_Read16(vm);

    gameData = GSYS_GetGameData(gsys);
    eventData = GameData_GetEventData(gameData);
    eventWork = GameData_GetEventWork(gameData);
    FieldPlayer_GetWPosition(Field_GetPlayer(field), &playerPosition);
    trigger = FindQuicksandTrigger(eventData, eventWork, &playerPosition, DIR_NONE);
    if (trigger != NULL) {
        GetTriggerCenterPosition(trigger, &effectPosition);
    }
    pos.x = FIELD_GRID_TO_FX32(x);
    pos.y = 0;
    pos.z = FIELD_GRID_TO_FX32(z);
    event = GSYS_GetNowEvent(gsys);
    GameEvent_ChainNext(event, EventMapChangeQuicksand_Create(gsys, field, &effectPosition, zoneId, &pos));
    actor = FieldPlayer_GetActor(Field_GetPlayer(field));
    FieldEffectEmotionBubble_StartHeld(Field_GetFieldEffects(field), actor, 0, TRUE);
    return TRUE;
}

BOOL ScriptCommand_MapChange_MapChangeWarpPad(VM *vm, FieldScriptEnv *env) {
    VecFx32 pos;
    GameSystem *gsys = ScriptWork_GetGameSystem(FieldScriptEnv_GetScriptWork(env));
    Field *field = GSYS_GetField(gsys);
    u16 zoneId = VM_Read16(vm);
    u16 x = VM_Read16(vm);
    u16 z = VM_Read16(vm);
    u16 dir = VM_Read16(vm);
    GameEvent *event;

    pos.x = FIELD_GRID_TO_FX32(x);
    pos.y = 0;
    pos.z = FIELD_GRID_TO_FX32(z);
    event = GSYS_GetNowEvent(gsys);
    GameEvent_ChainNext(event, EventMapChangeWarpPad_Create(gsys, field, zoneId, &pos, dir));
    return TRUE;
}

BOOL ScriptCommand_MapChange_MapChangeUnionRoom(VM *vm, FieldScriptEnv *env) {
    GameSystem *gsys = ScriptWork_GetGameSystem(FieldScriptEnv_GetScriptWork(env));
    Field *field = GSYS_GetField(gsys);
    GameEvent *event = GSYS_GetNowEvent(gsys);

    GameEvent_ChainNext(event, EventUnionRoomWarp_Create(gsys, field));
    return TRUE;
}

BOOL ScriptCommand_MapChange_MapChangeCore(VM *vm, FieldScriptEnv *env) {
    VecFx32 pos;
    GameSystem *gsys = ScriptWork_GetGameSystem(FieldScriptEnv_GetScriptWork(env));
    Field *field = GSYS_GetField(gsys);
    u16 zoneId = VM_Read16(vm);
    u16 x = VM_Read16(vm);
    u16 y = VM_Read16(vm);
    u16 z = VM_Read16(vm);
    u16 dir = VM_Read16(vm);
    GameEvent *event;

    FieldPlayer_GetActor(Field_GetPlayer(field));
    pos.x = FIELD_GRID_TO_FX32(x);
    pos.y = FIELD_GRID_TO_FX32(y);
    pos.z = FIELD_GRID_TO_FX32(z);
    event = GSYS_GetNowEvent(gsys);
    GameEvent_ChainNext(event, EventMapChange_CreateGridDefault(gsys, field, zoneId, &pos, dir));
    return TRUE;
}

BOOL ScriptCommand_MapChange_MapChangeWarpRail(VM *vm, FieldScriptEnv *env) {
    RailPosition pos;
    GameSystem *gsys = ScriptWork_GetGameSystem(FieldScriptEnv_GetScriptWork(env));
    Field *field = GSYS_GetField(gsys);
    u16 zoneId = VM_Read16(vm);
    u16 componentId = VM_Read16(vm);
    u16 front = VM_Read16(vm);
    u16 side = VM_Read16(vm);
    u16 dir = VM_Read16(vm);
    GameEvent *event = GSYS_GetNowEvent(gsys);

    FieldNoGridMapper_CreatePositionExternal(Field_GetNoGridMapper(field), zoneId, componentId, front, side, &pos,
                                             HEAPID_FIELD_MAP);
    GameEvent_ChainNext(event, EventMapChangeWarp_CreateRail(gsys, field, zoneId, &pos, dir, FALSE));
    return TRUE;
}

BOOL ScriptCommand_MapChange_MapChangeRail(VM *vm, FieldScriptEnv *env) {
    RailPosition pos;
    GameSystem *gsys = ScriptWork_GetGameSystem(FieldScriptEnv_GetScriptWork(env));
    Field *field = GSYS_GetField(gsys);
    u16 zoneId = VM_Read16(vm);
    u16 componentId = VM_Read16(vm);
    u16 front = VM_Read16(vm);
    u16 side = VM_Read16(vm);
    u16 dir = VM_Read16(vm);
    GameEvent *event = GSYS_GetNowEvent(gsys);

    FieldNoGridMapper_CreatePositionExternal(Field_GetNoGridMapper(field), zoneId, componentId, front, side, &pos,
                                             HEAPID_FIELD_MAP);
    GameEvent_ChainNext(event, EventMapChange_CreateRail(gsys, field, zoneId, &pos, dir, FALSE));
    return TRUE;
}

// Fly to the zone's spawn point
BOOL ScriptCommand_MapChange_MapChangeFlyWarp(VM *vm, FieldScriptEnv *env) {
    ZoneSpawnInfo spawn;
    GameEvent *event;
    GameSystem *gsys = ScriptWork_GetGameSystem(FieldScriptEnv_GetScriptWork(env));
    Field *field = GSYS_GetField(gsys);
    u16 zoneId = VM_Read16(vm);
    u16 dir = VM_Read16(vm);

    LoadZoneSpawnInfoCheckRail(&spawn, zoneId);
    event = GSYS_GetNowEvent(gsys);
    GameEvent_ChainNext(event, EventMapChangeWarp_CreateGrid(gsys, field, zoneId, &spawn.pos.vec, dir, FALSE));
    return TRUE;
}
