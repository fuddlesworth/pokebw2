#ifndef POKEBW2_FIELD_SCRIPT_SCRIPT_COMMAND_FIELD_MOVE_H
#define POKEBW2_FIELD_SCRIPT_SCRIPT_COMMAND_FIELD_MOVE_H

#include "field/script/script.h"

BOOL ScriptNative_SurfTCBWait(VM *vm, void *env);
BOOL ScriptCommand_FieldMove_CallSurf(VM *vm, FieldScriptEnv *env);
BOOL ScriptNative_WaterfallTCBWait(VM *vm, void *env);
BOOL ScriptCommand_FieldMove_CallWaterfall(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_FieldMove_CallCut(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_FieldMove_CallDiving(VM *vm, FieldScriptEnv *env);

#endif // POKEBW2_FIELD_SCRIPT_SCRIPT_COMMAND_FIELD_MOVE_H
