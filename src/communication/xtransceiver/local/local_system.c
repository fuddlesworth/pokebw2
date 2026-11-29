// The ROM names this file local_tvt_sys.c.
#include "types.h"
#include "communication/xtransceiver/local/local_call_mode.h"
#include "communication/xtransceiver/local/local_character.h"
#include "communication/xtransceiver/local/local_common.h"
#include "communication/xtransceiver/local/local_graphic.h"
#include "communication/xtransceiver/local/local_message.h"
#include "communication/xtransceiver/local/local_script_mode.h"
#include "communication/xtransceiver/local/local_util.h"
#include "communication/xtransceiver/xtransceiver.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_key.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/task/task_proc_system.h"
#include "system/game/game_data.h"
#include "system/save_data/save_data_save_control.h"
#include "system/zone/zone_data.h"

// The proc of the Xtransceiver's calls with the game's characters, named after the ROM's "local_tvt_sys.c": it makes
// the parts every mode shares and runs the mode the parameters ask for

struct LocalTvtSys {
    u16 heapId;
    LocalTvtScriptMode *scriptMode;
    LocalTvtCallMode *callMode;
    LocalTvtParam *param;
    LocalTvtGraphic *graphic;
    LocalTvtChara *character;
    LocalTvtMessage *message;
    LocalTvtBG *bg;
    void (*initMode)(LocalTvtSys *sys);
    BOOL (*mainMode)(LocalTvtSys *sys);
    void (*exitMode)(LocalTvtSys *sys);
};

static BOOL LocalXtransceiver_ProcInit(GameProc *proc, u32 *state, void *param, void *work);
static BOOL LocalXtransceiver_ProcExit(GameProc *proc, u32 *state, void *param, void *work);
static BOOL LocalXtransceiver_ProcMain(GameProc *proc, u32 *state, void *param, void *work);
static void LocalXtransceiverSystem_SetMode(LocalTvtSys *sys, u32 mode);
static void LocalXtransceiverSystem_InitScriptMode(LocalTvtSys *sys);
static BOOL LocalXtransceiverSystem_MainScriptMode(LocalTvtSys *sys);
static void LocalXtransceiverSystem_ExitScriptMode(LocalTvtSys *sys);
static void LocalXtransceiverSystem_InitCallMode(LocalTvtSys *sys);
static void LocalXtransceiverSystem_InitCallSecretMode(LocalTvtSys *sys);
static BOOL LocalXtransceiverSystem_MainCallMode(LocalTvtSys *sys);
static void LocalXtransceiverSystem_ExitCallMode(LocalTvtSys *sys);

const GameProcFunctions XTRANSCEIVER_PROC_FUNCTIONS = {
    LocalXtransceiver_ProcInit,
    LocalXtransceiver_ProcMain,
    LocalXtransceiver_ProcExit,
};

static BOOL LocalXtransceiver_ProcInit(GameProc *proc, u32 *state, void *param, void *work) {
    LocalTvtSys *sys;
    LocalTvtParam *xtransceiverParam = param;
    LocalTvtCharaSetup characterSetup;

    GFL_HeapCreateChild(HEAPID_USER, HEAPID_LOCAL_XTRANSCEIVER, 0x40000);
    sys = GFL_ProcInitSubsystem(proc, sizeof(LocalTvtSys), HEAPID_LOCAL_XTRANSCEIVER);
    // Without parameters it runs on its own, as a debug start would
    if (xtransceiverParam == NULL) {
        InitZoneDataSystem(HEAPID_USER);
        xtransceiverParam =
            GFL_HeapAllocate(HEAPID_LOCAL_XTRANSCEIVER, sizeof(LocalTvtParam), FALSE, "local_tvt_sys.c", 104);
        xtransceiverParam->gameData = GameData_Create(HEAPID_USER);
        xtransceiverParam->scriptId = 1;
        if (GCTX_HIDGetHeldKeys() & PAD_BUTTON_R) {
            xtransceiverParam->scriptId = 5;
        }
    }
    sys->heapId = HEAPID_LOCAL_XTRANSCEIVER;
    sys->param = xtransceiverParam;
    LocalXtransceiverSystem_SetMode(sys, xtransceiverParam->mode);
    sys->graphic = LocalXtransceiverGraphic_Create(1, sys->heapId);
    sys->message = LocalXtransceiverMessage_Create(sys->heapId);
    LocalXtransceiverMessage_SetPlayerName(sys->message, sys->param->gameData);
    MI_CpuFill8(&characterSetup, 0, sizeof(characterSetup));
    characterSetup.unit = LocalXtransceiverGraphic_GetCellActorUnit(sys->graphic);
    characterSetup.playerInfo = GetGameDataPlayerInfo(xtransceiverParam->gameData);
    characterSetup.rival = getHollow_RivalData(GameData_GetSaveControl(xtransceiverParam->gameData));
    characterSetup.message = sys->message;
    characterSetup.timeOfDay = LocalXtransceiverUtil_GetTime(xtransceiverParam->gameData);
    sys->character = LocalXtransceiverCharacter_Create(&characterSetup, sys->heapId);
    sys->bg = LocalXtransceiverBG_Create(xtransceiverParam->gameData, sys->heapId, sys->param->swapPalette);
    sys->initMode(sys);
    GFL_NetSetIconScreen(FALSE, sys->heapId);
    return TRUE;
}

static BOOL LocalXtransceiver_ProcExit(GameProc *proc, u32 *state, void *param, void *work) {
    LocalTvtSys *sys = work;

    sys->exitMode(sys);
    LocalXtransceiverBG_Free(sys->bg);
    LocalXtransceiverCharacter_Free(sys->character);
    LocalXtransceiverMessage_Free(sys->message);
    LocalXtransceiverGraphic_Free(sys->graphic);
    if (param == NULL) {
        GameData_Free(sys->param->gameData);
        GFL_HeapFree(sys->param);
        FreeZoneDataSystem();
    }
    GFL_ProcReleaseSubsystem(proc);
    GFL_HeapDelete(HEAPID_LOCAL_XTRANSCEIVER);
    return TRUE;
}

static BOOL LocalXtransceiver_ProcMain(GameProc *proc, u32 *state, void *param, void *work) {
    LocalTvtSys *sys = work;
    BOOL finished = sys->mainMode(sys);

    LocalXtransceiverMessage_Update(sys->message);
    LocalXtransceiverCharacter_Update(sys->character);
    LocalXtransceiverGraphic_Update(sys->graphic);
    return finished == TRUE ? TRUE : FALSE;
}

static void LocalXtransceiverSystem_SetMode(LocalTvtSys *sys, u32 mode) {
    switch (mode) {
    case LOCAL_XTRANSCEIVER_MODE_SCRIPT:
        sys->initMode = LocalXtransceiverSystem_InitScriptMode;
        sys->mainMode = LocalXtransceiverSystem_MainScriptMode;
        sys->exitMode = LocalXtransceiverSystem_ExitScriptMode;
        break;
    case LOCAL_XTRANSCEIVER_MODE_CALL:
        sys->initMode = LocalXtransceiverSystem_InitCallMode;
        sys->mainMode = LocalXtransceiverSystem_MainCallMode;
        sys->exitMode = LocalXtransceiverSystem_ExitCallMode;
        break;
    case LOCAL_XTRANSCEIVER_MODE_CALL_SECRET:
        sys->initMode = LocalXtransceiverSystem_InitCallSecretMode;
        sys->mainMode = LocalXtransceiverSystem_MainCallMode;
        sys->exitMode = LocalXtransceiverSystem_ExitCallMode;
        break;
    }
}

static void LocalXtransceiverSystem_InitScriptMode(LocalTvtSys *sys) {
    sys->scriptMode = LocalXtransceiverScriptMode_Create(sys->heapId, sys->param->gsys, sys->param->gameData,
                                                         sys->param->scriptId, sys->character);
}

static BOOL LocalXtransceiverSystem_MainScriptMode(LocalTvtSys *sys) {
    return LocalXtransceiverScriptMode_Main(sys->scriptMode);
}

static void LocalXtransceiverSystem_ExitScriptMode(LocalTvtSys *sys) {
    LocalXtransceiverScriptMode_Free(sys->scriptMode);
}

static void LocalXtransceiverSystem_InitCallMode(LocalTvtSys *sys) {
    LocalTvtCallModeSetup setup;

    MI_CpuFill8(&setup, 0, sizeof(setup));
    setup.gameData = sys->param->gameData;
    setup.character = sys->character;
    setup.message = sys->message;
    setup.unit = LocalXtransceiverGraphic_GetCellActorUnit(sys->graphic);
    setup.mode = LOCAL_XTRANSCEIVER_CALL_MODE_SELECT;
    setup.gsys = sys->param->gsys;
    sys->callMode = LocalXtransceiverCallMode_Create(&setup, sys->heapId);
}

static void LocalXtransceiverSystem_InitCallSecretMode(LocalTvtSys *sys) {
    LocalTvtCallModeSetup setup;

    MI_CpuFill8(&setup, 0, sizeof(setup));
    setup.gameData = sys->param->gameData;
    setup.character = sys->character;
    setup.message = sys->message;
    setup.unit = LocalXtransceiverGraphic_GetCellActorUnit(sys->graphic);
    setup.mode = LOCAL_XTRANSCEIVER_CALL_MODE_SECRET;
    setup.gsys = sys->param->gsys;
    sys->callMode = LocalXtransceiverCallMode_Create(&setup, sys->heapId);
}

static BOOL LocalXtransceiverSystem_MainCallMode(LocalTvtSys *sys) {
    return LocalXtransceiverCallMode_Main(sys->callMode);
}

static void LocalXtransceiverSystem_ExitCallMode(LocalTvtSys *sys) {
    LocalXtransceiverCallMode_Free(sys->callMode);
}
