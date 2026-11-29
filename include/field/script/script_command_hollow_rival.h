#ifndef POKEBW2_FIELD_SCRIPT_SCRIPT_COMMAND_HOLLOW_RIVAL_H
#define POKEBW2_FIELD_SCRIPT_SCRIPT_COMMAND_HOLLOW_RIVAL_H

// Overlay 12's scrcmd_hollow_rival.c (a descriptive name): the script commands of the rival's hollows

#include "types.h"
#include "struct_decls.h"
#include "system/game/game_vm.h"

BOOL ScriptCommand_HollowRival_HollowRivalSetValue(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_HollowRival_HollowRivalGetValue(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_HollowRival_HollowRivalSetFlag(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_HollowRival_HollowRivalCheckCount(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_HollowRival_HollowRivalGetCounter(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_HollowRival_HollowRivalSetMet(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_HollowRival_HollowRivalSetSpecies(VM *vm, FieldScriptEnv *env);

#endif // POKEBW2_FIELD_SCRIPT_SCRIPT_COMMAND_HOLLOW_RIVAL_H
