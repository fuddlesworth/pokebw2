#ifndef POKEBW2_FIELD_SCRIPT_SCRIPT_COMMAND_PEDOMETER_H
#define POKEBW2_FIELD_SCRIPT_SCRIPT_COMMAND_PEDOMETER_H

// Overlay 12's scrcmd_pedometer.c (a descriptive name): the script commands of the step counter. Names from swan
// (https://github.com/ds-pokemon-hacking/swan, GPL-3.0)

#include "types.h"
#include "struct_decls.h"
#include "system/game/game_vm.h"

BOOL ScriptCommand_Pedometer_PedometerStart(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Pedometer_PedometerEnd(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Pedometer_PedometerGet(VM *vm, FieldScriptEnv *env);

#endif // POKEBW2_FIELD_SCRIPT_SCRIPT_COMMAND_PEDOMETER_H
