// Script commands of the step counter. Command names from swan (https://github.com/ds-pokemon-hacking/swan, GPL-3.0);
// the file's name is descriptive
#include "types.h"
#include "field/script/script.h"
#include "field/script/script_command_pedometer.h"
#include "system/game/game_data.h"
#include "system/game/game_system.h"
#include "system/game/game_vm.h"
#include "system/save_data/save_data_save_control.h"

BOOL ScriptCommand_Pedometer_PedometerStart(VM *vm, FieldScriptEnv *env) {
    PlayerSave_BeginStepCounter(
        SaveControl_GetPlayerSave(GameData_GetSaveControl(GSYS_GetGameData(FieldScriptEnv_GetGameSystem(env)))));
    return FALSE;
}

BOOL ScriptCommand_Pedometer_PedometerEnd(VM *vm, FieldScriptEnv *env) {
    PlayerSave_EndStepCounter(
        SaveControl_GetPlayerSave(GameData_GetSaveControl(GSYS_GetGameData(FieldScriptEnv_GetGameSystem(env)))));
    return FALSE;
}

BOOL ScriptCommand_Pedometer_PedometerGet(VM *vm, FieldScriptEnv *env) {
    GameData *gameData = GSYS_GetGameData(FieldScriptEnv_GetGameSystem(env));
    u16 *result = ScriptReadVar(vm, env);

    *result = PlayerSave_GetStepCounter(SaveControl_GetPlayerSave(GameData_GetSaveControl(gameData)));
    return FALSE;
}
