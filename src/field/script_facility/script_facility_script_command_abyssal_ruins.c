#include "types.h"
#include "field/gimmick/gimmick_underwater_effect.h"
#include "field/map/map_function.h"
#include "field/script/script.h"
#include "system/game/game_data.h"
#include "system/game/game_system.h"
#include "system/save_data/save_data_save_control.h"

// The script plugin of the Abyssal Ruins (plugin 5), commands from 1000

// Starts the underwater effect
static BOOL ScriptCommand_AbyssalRuins_StartUnderwaterEffect(VM *vm, FieldScriptEnv *env) {
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    FieldAsyncProcManager *mgr = Field_GetAsyncProcManager(GSYS_GetField(FieldScriptEnv_GetGameSystem(env)));

    FieldAsyncProcManager_AddProc(OVERLAY_UNDERWATER_EFFECT, mgr, &UNDERWATER_EFFECT_PROC);
    return FALSE;
}

// Sets a variable to the steps counted in the Abyssal Ruins
static BOOL ScriptCommand_AbyssalRuins_GetStepCounter(VM *vm, FieldScriptEnv *env) {
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    PlayerSave *playerSave =
        SaveControl_GetPlayerSave(GameData_GetSaveControl(GSYS_GetGameData(FieldScriptEnv_GetGameSystem(env))));
    u16 *var = ScriptReadVar(vm, env);

    *var = PlayerSave_GetAbyssalRuinsStepCounter(playerSave);
    return FALSE;
}

const FieldScriptCommand ABYSSAL_RUINS_SCRIPT_COMMANDS[] = {
    ScriptCommand_AbyssalRuins_StartUnderwaterEffect,
    ScriptCommand_AbyssalRuins_GetStepCounter,
    (FieldScriptCommand)0xFFFFFFFF,
};
