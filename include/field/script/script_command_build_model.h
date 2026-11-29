#ifndef POKEBW2_FIELD_SCRIPT_SCRIPT_COMMAND_BUILD_MODEL_H
#define POKEBW2_FIELD_SCRIPT_SCRIPT_COMMAND_BUILD_MODEL_H

// Overlay 36's scrcmd_buildmodel.c: the script commands of build models. Names from swan
// (https://github.com/ds-pokemon-hacking/swan, GPL-3.0)

#include "types.h"
#include "struct_decls.h"
#include "system/game/game_vm.h"

BOOL ScriptCommand_Buildmodel_BMPlayHOFMachineSequence(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Buildmodel_PokecenPlayHealingSequence(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Buildmodel_PokecenPCOpen(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Buildmodel_PokecenPCIdle(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Buildmodel_PokecenPCClose(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Buildmodel_BMAnimPlayInv(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Buildmodel_BMAnimPlayLoop(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Buildmodel_BMSetVisible(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Buildmodel_BMChangeMdlID(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Buildmodel_BMCreateHandleByGPosition(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Buildmodel_BMReleaseHandle(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Buildmodel_BMHndAudioVisualAnimPlay(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Buildmodel_BMHndAnimPlay(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Buildmodel_BMHndAnimPause(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Buildmodel_BMHndAnimWait(VM *vm, FieldScriptEnv *env);

// The handle that ScriptCommand_Buildmodel_BMHndAnimWait waits on, among the common symbols at the end of the .bss
extern u16 g_ScriptBMAnimWaitHandleID;

#endif // POKEBW2_FIELD_SCRIPT_SCRIPT_COMMAND_BUILD_MODEL_H
