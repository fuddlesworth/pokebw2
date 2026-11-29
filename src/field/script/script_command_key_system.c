// The ROM names this file scrcmd_keysystem.c.
// Script commands of the Key System: the game's difficulty and the Unova Link's key unlocking. The name is the file's
// own; ScriptCommand_Keysystem_GameGetDifficulty and ScriptCommand_Keysystem_CallUnovaLinkKeyUnlock are swan's names
// (https://github.com/ds-pokemon-hacking/swan, GPL-3.0)
#include "types.h"
#include "app/unova_link/unova_link.h"
#include "field/script/script.h"
#include "field/script/script_command_key_system.h"
#include "gfl/heap/heap.h"
#include "gfl/task/task_gf_overlay.h"
#include "system/game/game_data.h"
#include "system/game/game_event.h"
#include "system/game/game_system.h"
#include "system/game/game_vm.h"
#include "system/save_data/save_data_save_control.h"
#include "system/ui/ui_key_info.h"

static void FreeUnovaLinkKeyParam(void *param);

BOOL ScriptCommand_Keysystem_GameGetMyCity(VM *vm, FieldScriptEnv *env) {
    GameData *gameData;
    u16 *result;

    FieldScriptEnv_GetScriptWork(env);
    gameData = GSYS_GetGameData(FieldScriptEnv_GetGameSystem(env));
    result = ScriptReadVar(vm, env);
    *result = GameData_GetMyCity(gameData);
    return FALSE;
}

BOOL ScriptCommand_Keysystem_GameGetDifficulty(VM *vm, FieldScriptEnv *env) {
    KeyInfoSave *keyInfo;
    u16 *result;

    FieldScriptEnv_GetScriptWork(env);
    keyInfo = getKeyInfoSaveBlk(GameData_GetSaveControl(GSYS_GetGameData(FieldScriptEnv_GetGameSystem(env))));
    result = ScriptReadVar(vm, env);
    *result = GetGameDifficulty(keyInfo);
    return FALSE;
}

BOOL ScriptCommand_Keysystem_KeyInfoGetChamberKey(VM *vm, FieldScriptEnv *env) {
    KeyInfoSave *keyInfo;
    u16 *result;

    FieldScriptEnv_GetScriptWork(env);
    keyInfo = getKeyInfoSaveBlk(GameData_GetSaveControl(GSYS_GetGameData(FieldScriptEnv_GetGameSystem(env))));
    result = ScriptReadVar(vm, env);
    *result = KeyInfo_GetChamberKey(keyInfo);
    return FALSE;
}

static void FreeUnovaLinkKeyParam(void *param) {
    GFL_HeapFree(param);
}

BOOL ScriptCommand_Keysystem_CallUnovaLinkKeyUnlock(VM *vm, FieldScriptEnv *env) {
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    Field *field = GSYS_GetField(gsys);
    GameData *gameData = GSYS_GetGameData(gsys);
    u16 key = ScriptReadAny(vm, env);
    UnovaLinkParam *param =
        GFL_HeapAllocate(HEAPID_GAME_EVENT, sizeof(UnovaLinkParam), TRUE, "scrcmd_keysystem.c", 140);

    param->gameData = gameData;
    param->mode = UNOVA_LINK_MODE_GAME_CLEAR;
    param->key = key;
    ScriptWork_CallEvent(work, EventFieldSubprocessTransition_CreateWithCallback(gsys, field, OVERLAY_ID(332),
                                                                                 &UNOVA_LINK_PROC_FUNCTIONS, param,
                                                                                 FreeUnovaLinkKeyParam, param));
    return TRUE;
}
