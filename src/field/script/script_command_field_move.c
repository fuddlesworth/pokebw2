#include "types.h"
#include "field/actor/actor.h"
#include "field/effect/effect.h"
#include "field/event/event_dive.h"
#include "field/map/map.h"
#include "field/map/map_attribute.h"
#include "field/player/player.h"
#include "field/player/player_grid_event.h"
#include "field/script/script.h"
#include "field/script/script_command_field_move.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"
#include "system/game/game_system.h"
#include "system/game/game_vm.h"

BOOL ScriptNative_SurfTCBWait(VM *vm, void *env) {
    TCB *tcb;

    tcb = FieldScriptEnv_GetPlayerGridEventTCB(env);
    if (FieldSurfTCB_CheckEnd(tcb) == TRUE) {
        FieldSurfTCB_Free(tcb);
        return TRUE;
    }
    return FALSE;
}

BOOL ScriptCommand_FieldMove_CallSurf(VM *vm, FieldScriptEnv *env) {
    VecFx32 position;
    Field *field;
    FieldPlayer *player;
    FieldG3DMapper *mapper;
    u16 direction;
    HeapID heapId;
    u32 tileType;
    TCB *tcb;

    field = GSYS_GetField(FieldScriptEnv_GetGameSystem(env));
    player = Field_GetPlayer(field);
    direction = GetActorFaceDirection(FieldPlayer_GetActor(player));
    mapper = Field_GetG3DMapper(field);
    heapId = FieldScriptEnv_GetHeapID(env);
    FieldPlayer_GetWPositionInDirection(player, direction, &position);
    tileType = GetTileTypeAtPosition(mapper, &position);
    tcb = FieldSurfTCB_Create(player, direction, tileType, heapId);
    FieldScriptEnv_SetPlayerGridEventTCB(env, tcb);
    VM_SetNativeCallback(vm, ScriptNative_SurfTCBWait);
    return TRUE;
}

BOOL ScriptNative_WaterfallTCBWait(VM *vm, void *env) {
    TCB *tcb;

    tcb = FieldScriptEnv_GetPlayerGridEventTCB(env);
    if (FieldWaterfallTCB_CheckEnd(tcb) == TRUE) {
        FieldWaterfallTCB_Free(tcb);
        return TRUE;
    }
    return FALSE;
}

BOOL ScriptCommand_FieldMove_CallWaterfall(VM *vm, FieldScriptEnv *env) {
    FieldPlayer *player;
    HeapID heapId;
    u32 direction;
    u32 param;
    TCB *tcb;

    heapId = FieldScriptEnv_GetHeapID(env);
    player = Field_GetPlayer(GSYS_GetField(FieldScriptEnv_GetGameSystem(env)));
    direction = FieldPlayer_GetFaceDirection(player);
    param = ScriptReadAny(vm, env);
    tcb = FieldWaterfallTCB_Create(player, direction, param, heapId);
    FieldScriptEnv_SetPlayerGridEventTCB(env, tcb);
    VM_SetNativeCallback(vm, ScriptNative_WaterfallTCBWait);
    return TRUE;
}

BOOL ScriptCommand_FieldMove_CallCut(VM *vm, FieldScriptEnv *env) {
    Field *field;
    FieldActor *actor;

    field = GSYS_GetField(FieldScriptEnv_GetGameSystem(env));
    actor = FieldPlayer_GetActor(Field_GetPlayer(field));
    FieldEffectCut_Start(actor, Field_GetFieldEffects(field));
    return FALSE;
}

BOOL ScriptCommand_FieldMove_CallDiving(VM *vm, FieldScriptEnv *env) {
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    Field *field = GSYS_GetField(gsys);
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    u16 mode = ScriptReadAny(vm, env);

    if (mode == 0) {
        ScriptWork_CallEvent(work, EventDiveIn_Create(gsys, field));
    } else if (mode == 1) {
        ScriptWork_CallEvent(work, CreateDiveOutEvent(gsys, field, FALSE));
    } else {
        ScriptWork_CallEvent(work, CreateDiveOutEvent(gsys, field, TRUE));
    }
    return TRUE;
}
