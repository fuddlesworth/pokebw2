#ifndef POKEBW2_FIELD_SCRIPT_SCRIPT_COMMAND_PROC_FIELD_H
#define POKEBW2_FIELD_SCRIPT_SCRIPT_COMMAND_PROC_FIELD_H

// Overlay 36's scrcmd_proc_fld.c: the script commands that open other screens from the field. Names from swan
// (https://github.com/ds-pokemon-hacking/swan, GPL-3.0), except our descriptive ones of commands 0x231, 0x265 and 0x28F

#include "types.h"
#include "struct_decls.h"
#include "system/game/game_vm.h"

BOOL ScriptCommand_ProcField_CallPC(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_ProcField_CallGreetingPhraseInput(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_ProcField_CallThanksPhraseInput(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_ProcField_CallHappyPhraseInput(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_ProcField_CallGameClear(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_ProcField_CGearPowerOn(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_ProcField_CallGeonet(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_ProcField_CallRecordSystem(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_ProcField_CallGameManual(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_ProcField_CallXTransceiver(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_ProcField_CallXTransceiverSecret(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_ProcField_CallPlaceSelect(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_ProcField_CallRivalNameInput(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_ProcField_CallWordSetPokemonNameInput(VM *vm, FieldScriptEnv *env);

#endif // POKEBW2_FIELD_SCRIPT_SCRIPT_COMMAND_PROC_FIELD_H
