// The ROM names this file scrcmd_network.c.
#include "types.h"
#include "field/map/map.h"
#include "field/script/script.h"
#include "field/script/script_network.h"
#include "gfl/heap/heap.h"
#include "system/game/game_data.h"
#include "system/game/game_dsi.h"
#include "system/game/game_system.h"
#include "system/game/game_vm.h"
#include "system/net/net_game_comm.h"

BOOL ScriptNative_WaitGameCommDisconnect(VM *vm, void *arg) {
    FieldScriptEnv *env = arg;
    GameSystem *gsys;
    ScriptWork *work;
    GameCommSystem *commSystem;
    void *data;

    gsys = FieldScriptEnv_GetGameSystem(env);
    work = FieldScriptEnv_GetScriptWork(env);
    commSystem = GSYS_GetGameCommSystem(gsys);
    GSYS_GetField(gsys);
    data = *ScriptWork_GetUserHeapPtr(work);
    switch (Field_CheckCommExit(commSystem)) {
    case 0:
        return FALSE;
    case 1:
        GFL_HeapFree(data);
        return TRUE;
    case 2:
        **(u16 **)data = 2;
        GFL_HeapFree(data);
        return TRUE;
    }
    return FALSE;
}

BOOL ScriptCommand_Network_GameCommDisconnect(VM *vm, FieldScriptEnv *env) {
    ScriptWork *work;
    void **slot;
    u16 *result;
    void *memory;

    work = FieldScriptEnv_GetScriptWork(env);
    slot = ScriptWork_GetUserHeapPtr(work);
    result = ScriptReadVar(vm, env);
    memory = GFL_HeapAllocate(HEAPID_GAME_EVENT, 4, TRUE, "scrcmd_network.c", 0x63);
    *slot = memory;
    *(u16 **)memory = result;
    *result = 0;
    VM_SetNativeCallback(vm, ScriptNative_WaitGameCommDisconnect);
    return TRUE;
}

BOOL ScriptCommand_Network_GameCommCheckDSiWiFi(VM *vm, FieldScriptEnv *env) {
    u16 *result = ScriptReadVar(vm, env);
    *result = isWirelessEnabled();
    return FALSE;
}

BOOL ScriptCommand_Network_GameCommTryBoot(VM *vm, FieldScriptEnv *env) {
    GameSystem *gsys;

    gsys = FieldScriptEnv_GetGameSystem(env);
    GSYS_TryBootGameComm(gsys);
    return TRUE;
}

BOOL ScriptCommand_Network_GameCommPause(VM *vm, FieldScriptEnv *env) {
    GameSystem *gsys;
    GameCommSystem *commSystem;

    gsys = FieldScriptEnv_GetGameSystem(env);
    commSystem = GSYS_GetGameCommSystem(gsys);
    switch (GameCommSystem_BootCheck(commSystem)) {
    case GAME_COMM_NO_NULL:
    case GAME_COMM_NO_UNION:
    case GAME_COMM_NO_MUSICAL:
        break;
    case GAME_COMM_NO_BEACON_SEARCH:
    case GAME_COMM_NO_INTRUDE:
    case GAME_COMM_NO_BEACON_SEARCH_UNUSED:
        GameCommSystem_ExitRequest(commSystem);
        break;
    }
    GSYS_SetGameCommPaused(gsys, 1);
    FieldScriptSubEvent_Register(SCRIPT_SUB_EVENT_GAME_COMM_PAUSE);
    return TRUE;
}

BOOL ScriptCommand_Network_GameCommResume(VM *vm, FieldScriptEnv *env) {
    GameSystem *gsys;

    gsys = FieldScriptEnv_GetGameSystem(env);
    GSYS_SetGameCommPaused(gsys, 0);
    GSYS_TryBootGameComm(gsys);
    FieldScriptSubEvent_Unregister(SCRIPT_SUB_EVENT_GAME_COMM_PAUSE);
    return TRUE;
}

BOOL GameCommPause_Finish(FinishScriptSubEventsWork *work, u32 *state) {
    GameSystem *gsys;

    gsys = work->gsys;
    GSYS_SetGameCommPaused(gsys, 0);
    GSYS_TryBootGameComm(gsys);
    return TRUE;
}

BOOL ScriptCommand_Network_FieldSubscreenIsEnabled(VM *vm, FieldScriptEnv *env) {
    GameSystem *gsys;
    u16 *value;

    gsys = FieldScriptEnv_GetGameSystem(env);
    value = ScriptReadVar(vm, env);
    *value = GSYS_IsCGearOn(gsys);
    return FALSE;
}

BOOL ScriptCommand_Network_FieldSubscreenDisable(VM *vm, FieldScriptEnv *env) {
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    GSYS_SetCGearOn(gsys, 0);
    GameData_SetCGearPowerRequest(GSYS_GetGameData(gsys), 0);
    return FALSE;
}
