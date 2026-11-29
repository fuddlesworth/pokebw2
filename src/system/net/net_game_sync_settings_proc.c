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
static BOOL GameSyncSettings_Init(GameProc *proc, u32 *state, void *param, void *data) {
    GameSyncSettingsWork *work;

    GFL_HeapCreateChild(HEAPID_USER, HEAPID_GAME_SYNC_SETTINGS, 0x78000);
    work = GFL_ProcInitSubsystem(proc, sizeof(GameSyncSettingsWork), HEAPID_GAME_SYNC_SETTINGS);
    MI_CpuFill8(work, 0, sizeof(GameSyncSettingsWork));
    work->heapId = HEAPID_GAME_SYNC_SETTINGS;
    work->gameData = GameData_Create(HEAPID_GAME_SYNC_SETTINGS);
    if (DreamWorldSave_GetIDShown(getDreamWorldStuffAddress(GameData_GetSaveControl(work->gameData)))) {
        work->state = GAME_SYNC_SETTINGS_ACCOUNT;
        work->account.mode = PDW_ACCOUNT_MODE_SHOW_ID;
    } else {
        work->state = GAME_SYNC_SETTINGS_LOGIN;
        work->account.mode = PDW_ACCOUNT_MODE_CREATE;
    }
    return TRUE;
}

static BOOL GameSyncSettings_Main(GameProc *proc, u32 *state, void *param, void *data) {
    GameSyncSettingsWork *work = data;

    switch (work->state) {
    case GAME_SYNC_SETTINGS_LOGIN:
        work->login.gameData = work->gameData;
        work->login.displayStyle = WIFILOGIN_DISPLAY_STYLE_PDW_ACCOUNT;
        work->login.messageStyle = WIFILOGIN_MESSAGE_STYLE_GAME_SYNC;
        work->login.serviceId = WIFILOGIN_SERVICE_GAME_SYNC_ACCOUNT;
        work->login.buffer = work->loginBuffer;
        GCTX_ProcManagerQueueProc(OVERLAY_WIFILOGIN, &WIFILOGIN_PROC_FUNCTIONS, &work->login);
        work->state++;
        break;
    case GAME_SYNC_SETTINGS_ACCOUNT:
        if (work->login.result == WIFILOGIN_RESULT_FAILED) {
            work->state = GAME_SYNC_SETTINGS_END;
        } else {
            work->account.gameData = work->gameData;
            work->account.heapId = work->heapId;
            work->account.loginBuffer = work->loginBuffer;
            GCTX_ProcManagerQueueProc(OVERLAY_GAME_SYNC, &PDW_ACCOUNT_PROC_FUNCTIONS, &work->account);
            work->state++;
        }
        break;
    case GAME_SYNC_SETTINGS_CHECK_ERROR:
        if (work->account.mode == PDW_ACCOUNT_MODE_SHOW_ID) {
            work->state = GAME_SYNC_SETTINGS_END;
        } else {
            GFL_NetErrorShow(0);
            work->state++;
        }
        break;
    case GAME_SYNC_SETTINGS_LOGOUT:
        // Without a connection left, it logs in again
        if (!GFL_NetIsInitialized() || work->account.disconnected == TRUE) {
            work->login.mode = WIFILOGIN_MODE_RETRY;
            work->state = GAME_SYNC_SETTINGS_LOGIN;
        } else {
            work->logout.gameData = work->gameData;
            work->logout.displayStyle = WIFILOGIN_DISPLAY_STYLE_PDW_ACCOUNT;
            work->logout.messageStyle = WIFILOGIN_MESSAGE_STYLE_GAME_SYNC;
            GCTX_ProcManagerQueueProc(OVERLAY_WIFILOGIN, &WIFILOGOUT_PROC_FUNCTIONS, &work->logout);
            work->state++;
        }
        break;
    default:
        return TRUE;
    }
    return FALSE;
}

static BOOL freeMemResetSystem(GameProc *proc, u32 *state, void *param, void *data) {
    GameSyncSettingsWork *work = data;

    GameData_Free(work->gameData);
    GFL_ProcReleaseSubsystem(proc);
    GFL_HeapDelete(HEAPID_GAME_SYNC_SETTINGS);
    OS_ResetSystem(0);
    return TRUE;
}
