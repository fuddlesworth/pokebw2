#include "types.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/task/task_proc_system.h"
#include "nitro/os.h"
#include "system/game/game_data.h"
#include "system/save_data/save_data_dream_world.h"
#include "system/save_data/save_data_save_control.h"
#include "wifi/game_sync/game_sync.h"
#include "wifi/login/login.h"

// The proc of the start menu's Game Sync settings: logs in, runs the Dream World account screens of overlay 199,
// logs out and restarts the game. The file's name is a guess, from what it does: the ROM has no string for it

enum {
    GAME_SYNC_SETTINGS_LOGIN,
    GAME_SYNC_SETTINGS_ACCOUNT,
    GAME_SYNC_SETTINGS_CHECK_ERROR,
    GAME_SYNC_SETTINGS_LOGOUT,
    GAME_SYNC_SETTINGS_END,
};

typedef struct {
    WifiLoginParam login;
    WifiLogoutParam logout;
    GameData *gameData;
    PdwAccParam account;
    u8 loginBuffer[0x174];
    HeapID heapId;
    u32 state;
} GameSyncSettingsWork;

static BOOL GameSyncSettings_Init(GameProc *proc, u32 *state, void *param, void *work);
static BOOL GameSyncSettings_Main(GameProc *proc, u32 *state, void *param, void *work);
static BOOL freeMemResetSystem(GameProc *proc, u32 *state, void *param, void *work);

const GameProcFunctions GAME_SYNC_SETTINGS_PROC_FUNCTIONS = {
    GameSyncSettings_Init,
    GameSyncSettings_Main,
    freeMemResetSystem,
};

// With an account, the proc skips the login and only shows the Game Sync ID
static BOOL GameSyncSettings_Init(GameProc *proc, u32 *state, void *param, void *work) {
    GameSyncSettingsWork *wk;

    GFL_HeapCreateChild(HEAPID_USER, HEAPID_GAMESYNC, 0x78000);
    wk = GFL_ProcInitSubsystem(proc, sizeof(GameSyncSettingsWork), HEAPID_GAMESYNC);
    MI_CpuFill8(wk, 0, sizeof(GameSyncSettingsWork));
    wk->heapId = HEAPID_GAMESYNC;
    wk->gameData = GameData_Create(HEAPID_GAMESYNC);
    if (DreamWorldSave_GetIDShown(getDreamWorldStuffAddress(GameData_GetSaveControl(wk->gameData)))) {
        wk->state = GAME_SYNC_SETTINGS_ACCOUNT;
        wk->account.mode = PDW_ACCOUNT_MODE_SHOW_ID;
    } else {
        wk->state = GAME_SYNC_SETTINGS_LOGIN;
        wk->account.mode = PDW_ACCOUNT_MODE_CREATE;
    }
    return TRUE;
}

static BOOL GameSyncSettings_Main(GameProc *proc, u32 *state, void *param, void *work) {
    GameSyncSettingsWork *wk = work;

    switch (wk->state) {
    case GAME_SYNC_SETTINGS_LOGIN:
        wk->login.gameData = wk->gameData;
        wk->login.displayStyle = WIFILOGIN_DISPLAY_STYLE_PDW_ACCOUNT;
        wk->login.messageStyle = WIFILOGIN_MESSAGE_STYLE_GAME_SYNC;
        wk->login.serviceId = WIFILOGIN_SERVICE_GAME_SYNC_ACCOUNT;
        wk->login.buffer = wk->loginBuffer;
        GCTX_ProcManagerQueueProc(OVERLAY_WIFILOGIN, &WIFILOGIN_PROC_FUNCTIONS, &wk->login);
        wk->state++;
        break;
    case GAME_SYNC_SETTINGS_ACCOUNT:
        if (wk->login.result == WIFILOGIN_RESULT_FAILED) {
            wk->state = GAME_SYNC_SETTINGS_END;
        } else {
            wk->account.gameData = wk->gameData;
            wk->account.heapId = wk->heapId;
            wk->account.loginBuffer = wk->loginBuffer;
            GCTX_ProcManagerQueueProc(OVERLAY_GAME_SYNC, &PDW_ACCOUNT_PROC_FUNCTIONS, &wk->account);
            wk->state++;
        }
        break;
    case GAME_SYNC_SETTINGS_CHECK_ERROR:
        if (wk->account.mode == PDW_ACCOUNT_MODE_SHOW_ID) {
            wk->state = GAME_SYNC_SETTINGS_END;
        } else {
            GFL_NetErrShow(0);
            wk->state++;
        }
        break;
    case GAME_SYNC_SETTINGS_LOGOUT:
        // Without a connection left, it logs in again
        if (!GFL_NetIsInitialized() || wk->account.disconnected == TRUE) {
            wk->login.mode = WIFILOGIN_MODE_RETRY;
            wk->state = GAME_SYNC_SETTINGS_LOGIN;
        } else {
            wk->logout.gameData = wk->gameData;
            wk->logout.displayStyle = WIFILOGIN_DISPLAY_STYLE_PDW_ACCOUNT;
            wk->logout.messageStyle = WIFILOGIN_MESSAGE_STYLE_GAME_SYNC;
            GCTX_ProcManagerQueueProc(OVERLAY_WIFILOGIN, &WIFILOGOUT_PROC_FUNCTIONS, &wk->logout);
            wk->state++;
        }
        break;
    default:
        return TRUE;
    }
    return FALSE;
}

static BOOL freeMemResetSystem(GameProc *proc, u32 *state, void *param, void *work) {
    GameSyncSettingsWork *wk = work;

    GameData_Free(wk->gameData);
    GFL_ProcReleaseSubsystem(proc);
    GFL_HeapDelete(HEAPID_GAMESYNC);
    OS_ResetSystem(0);
    return TRUE;
}
