#include "types.h"
#include "app/battle_recorder/battle_recorder.h"
#include "app/battle_recorder/battle_recorder_battle_video.h"
#include "dwc/connectinet.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "gfl/heap/heap.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/task/task_proc_system.h"
#include "nitro/gx.h"
#include "wifi/login/login.h"

// The proc of the Global Link's Battle Videos and musical photos: logs in, runs the Battle Recorder of overlay 272
// online and logs out, with a proc manager of its own. The file's name is a guess, from what it does: the ROM has no
// string for it

#define HEAPID_BATTLE_VIDEO 0x5b

enum {
    BATTLE_VIDEO_START,
    BATTLE_VIDEO_LOGIN,
    BATTLE_VIDEO_WAIT_LOGIN,
    BATTLE_VIDEO_RECORDER,
    BATTLE_VIDEO_WAIT_RECORDER,
    BATTLE_VIDEO_LOGOUT,
    BATTLE_VIDEO_WAIT_LOGOUT,
    BATTLE_VIDEO_END,
};

typedef struct {
    BattleVideoParam *param;
    // Set while logged in
    BOOL online;
    GameProcManager *manager;
    u8 loginBuffer[0x174];
    // The parameter of the proc that runs
    union {
        WifiLoginParam login;
        BattleRecorderParam recorder;
        WifiLogoutParam logout;
    } sub;
} BattleVideoWork;

static BOOL BattleVideo_Init(GameProc *proc, u32 *state, void *param, void *work);
static BOOL BattleVideo_Main(GameProc *proc, u32 *state, void *param, void *work);
static BOOL BattleVideo_Exit(GameProc *proc, u32 *state, void *param, void *work);

const GameProcFunctions BATTLE_VIDEO_PROC_FUNCTIONS = {
    BattleVideo_Init,
    BattleVideo_Main,
    BattleVideo_Exit,
};

static BOOL BattleVideo_Init(GameProc *proc, u32 *state, void *param, void *data) {
    BattleVideoWork *work;

    GFL_BGSystemSetEnabledBGsA(0);
    GFL_BGSystemSetEnabledBGsB(0);
    GX_SetVisiblePlane(0);
    GXS_SetVisiblePlane(0);
    GX_SetVisibleWnd(GX_WNDMASK_NONE);
    GXS_SetVisibleWnd(GX_WNDMASK_NONE);
    G2_BlendNone();
    G2S_BlendNone();
    GFL_HeapCreateChild(HEAPID_USER, HEAPID_BATTLE_VIDEO, 0x800);
    work = GFL_ProcInitSubsystem(proc, sizeof(BattleVideoWork), HEAPID_BATTLE_VIDEO);
    MI_CpuFill8(work, 0, sizeof(BattleVideoWork));
    work->param = param;
    work->manager = CreateGameProcManager(HEAPID_BATTLE_VIDEO);
    return TRUE;
}

static BOOL BattleVideo_Main(GameProc *proc, u32 *state, void *param, void *data) {
    BattleVideoWork *work = data;
    int status = GFL_ProcManagerUpdate(work->manager);

    if (status == 2 || status == 0) {
        GFL_NetErrorShow(0);
    }
    switch (*state) {
    case BATTLE_VIDEO_START:
        (*state)++;
        break;
    case BATTLE_VIDEO_LOGIN: {
        // Whether the Battle Recorder lost the connection, and so comes back here
        BOOL retry = work->sub.recorder.result == BATTLE_RECORDER_RESULT_NETWORK_FAILED;

        MI_CpuFill8(&work->sub.login, 0, sizeof(WifiLoginParam));
        work->sub.login.gameData = work->param->gameData;
        work->sub.login.displayStyle = WIFILOGIN_DISPLAY_STYLE_PDW_ACCOUNT;
        work->sub.login.messageStyle = WIFILOGIN_MESSAGE_STYLE_GAME_SYNC;
        work->sub.login.buffer = work->loginBuffer;
        work->sub.login.serviceId = WIFILOGIN_SERVICE_BATTLE_RECORDER;
        if (retry) {
            work->sub.login.mode = WIFILOGIN_MODE_RETRY;
        } else {
            work->sub.login.mode = WIFILOGIN_MODE_NORMAL;
        }
        QueueGameProc(work->manager, OVERLAY_WIFILOGIN, &WIFILOGIN_PROC_FUNCTIONS, &work->sub.login);
        (*state)++;
        break;
    }
    case BATTLE_VIDEO_WAIT_LOGIN:
        if (status == 0) {
            if (work->sub.login.result == WIFILOGIN_RESULT_OK) {
                work->online = TRUE;
                (*state)++;
            } else {
                *state = BATTLE_VIDEO_END;
            }
        }
        break;
    case BATTLE_VIDEO_RECORDER:
        MI_CpuFill8(&work->sub.recorder, 0, sizeof(BattleRecorderParam));
        work->sub.recorder.mode = work->param->mode;
        work->sub.recorder.gameData = work->param->gameData;
        work->sub.recorder.loginBuffer = (u32)work->loginBuffer;
        QueueGameProc(work->manager, OVERLAY_ID(272), &BATTLE_RECORDER_MAIN_PROC_FUNCTIONS, &work->sub.recorder);
        (*state)++;
        break;
    case BATTLE_VIDEO_WAIT_RECORDER:
        if (status == 0) {
            if (work->sub.recorder.result == BATTLE_RECORDER_RESULT_NETWORK_FAILED) {
                *state = BATTLE_VIDEO_LOGIN;
            } else {
                (*state)++;
            }
        }
        break;
    case BATTLE_VIDEO_LOGOUT:
        MI_CpuFill8(&work->sub.logout, 0, sizeof(WifiLogoutParam));
        work->sub.logout.gameData = work->param->gameData;
        work->sub.logout.displayStyle = WIFILOGIN_DISPLAY_STYLE_PDW_ACCOUNT;
        work->sub.logout.messageStyle = WIFILOGIN_MESSAGE_STYLE_GAME_SYNC;
        QueueGameProc(work->manager, OVERLAY_WIFILOGIN, &WIFILOGOUT_PROC_FUNCTIONS, &work->sub.logout);
        work->online = FALSE;
        (*state)++;
        break;
    case BATTLE_VIDEO_WAIT_LOGOUT:
        if (status == 0) {
            (*state)++;
        }
        break;
    case BATTLE_VIDEO_END:
        return TRUE;
    }
    if (work->online == TRUE) {
        DWC_UpdateConnection();
    }
    return FALSE;
}

static BOOL BattleVideo_Exit(GameProc *proc, u32 *state, void *param, void *data) {
    BattleVideoWork *work = data;

    FreeGameProcManager(work->manager);
    GFL_ProcReleaseSubsystem(proc);
    GFL_HeapDelete(HEAPID_BATTLE_VIDEO);
    return TRUE;
}
