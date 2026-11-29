#ifndef POKEBW2_FIELD_SCRIPT_SCRIPT_COMMAND_CAMERA_H
#define POKEBW2_FIELD_SCRIPT_SCRIPT_COMMAND_CAMERA_H

// Overlay 36's scrcmd_camera.c: the script commands of the event camera. Names from swan
// (https://github.com/ds-pokemon-hacking/swan, GPL-3.0)

#include "types.h"
#include "field/script/script.h"
#include "struct_decls.h"
#include "system/game/game_vm.h"

BOOL ScriptCommand_Camera_EvCameraInit(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Camera_EvCameraEnd(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Camera_EvCameraUnbind(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Camera_EvCameraRebind(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Camera_EvCameraMoveTo(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Camera_EvCameraMoveToCommon(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Camera_EvCameraReturn(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Camera_EvCameraMoveToDefault(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Camera_EvCameraWait(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Camera_EvCameraShake(VM *vm, FieldScriptEnv *env);
// FIELD_SCRIPT_SUB_EVENT_FINISH_FUNCS's entry for the event camera
BOOL FieldScriptSubEventFinish_EvCamera(FinishScriptSubEventsWork *work, u32 *state);

#endif // POKEBW2_FIELD_SCRIPT_SCRIPT_COMMAND_CAMERA_H
