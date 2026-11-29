#ifndef POKEBW2_FIELD_SCRIPT_SCRIPT_COMMAND_FIELD_ACTOR_H
#define POKEBW2_FIELD_SCRIPT_SCRIPT_COMMAND_FIELD_ACTOR_H

// Overlay 36's scrcmd_field_actor.c: the script commands of field actors. PauseEventMModels and
// EnableAllActorsMovementScript, which overlay 12 calls, are in field/field_script.h. Names from swan
// (https://github.com/ds-pokemon-hacking/swan, GPL-3.0)

#include "types.h"
#include "struct_decls.h"
#include "system/game/game_vm.h"

BOOL ScriptCommand_FieldActor_ActorCommandExec(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_FieldActor_ActorWalkRoute(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_FieldActor_ActorCommandWait(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_FieldActor_ActorGetMoveCode(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_FieldActor_ActorSetMoveCode(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_FieldActor_ActorGetGPosition(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_FieldActor_PlayerGetGPosition(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_FieldActor_PlayerGetDirection(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_FieldActor_ActorNew(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_FieldActor_ActorDelete(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_FieldActor_ActorAdd(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_FieldActor_ActorSetGPosition(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_FieldActor_ActorGetSpawnFlag(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_FieldActor_ActorGetUserParam(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_FieldActor_SetActorZoneDeleteOff(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_FieldActor_ActorSetEyeToEye(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_FieldActor_ActorFindByGPosition(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_FieldActor_PlayerGetActorInFront(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_FieldActor_PlayerSetSpecialSequence(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_FieldActor_PlayerMoveToYAsync(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_FieldActor_PlayerMoveToYAsync_0248(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_FieldActor_PlayerTurnByTrigger(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_FieldActor_PlayerGetExState(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_FieldActor_ActorJumpToGPosition(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_FieldActor_CheckPlayerFormModel(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_FieldActor_ActorMoveLinear(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_FieldActor_PlayerGetRailPosition(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_FieldActor_ActorGetRailPosition(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_FieldActor_ActorPlayRailSlipdown(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_FieldActor_PlayerSetRailPosition(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_FieldActor_ActorSetRailPosition(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_FieldActor_ActorPlayTeleportSequence(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_FieldActor_ActorFallDownToXZ(VM *vm, FieldScriptEnv *env);

// The actors the script waits on to stop, among the common symbols at the end of the .bss
extern u8 g_ScriptEventActorFlags;

#endif // POKEBW2_FIELD_SCRIPT_SCRIPT_COMMAND_FIELD_ACTOR_H
