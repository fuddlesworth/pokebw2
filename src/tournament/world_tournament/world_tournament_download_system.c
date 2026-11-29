// The ROM names this file wbt_download_sys.c.
#include "types.h"
#include "constants/sound.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/task/task_gf_overlay.h"
#include "gfl/task/task_proc_system.h"
#include "system/sound/sound_system.h"
#include "tournament/world_tournament/world_tournament.h"
#include "tournament/world_tournament/world_tournament_download.h"
#include "tournament/world_tournament/world_tournament_download_net.h"
#include "tournament/world_tournament/world_tournament_download_net_util.h"
#include "wifi/login/login.h"

// The process that downloads tournaments for the Pokémon World Tournament over Wi-Fi: it logs in, runs the download of
// wbt_download_net_util.c, logs out and shows the tournaments with overlay 326's T_DOWNLOAD. The name is the ROM's
// string, from GFL_HeapAllocate's call. Our names

// The steps of the download, which index sWbtDownloadSteps
enum {
    WBT_DOWNLOAD_STEP_LOGIN,
    WBT_DOWNLOAD_STEP_LOGOUT,
    WBT_DOWNLOAD_STEP_DOWNLOAD,
    WBT_DOWNLOAD_STEP_TOURNAMENTS,
};

// What the step runner does at each call
enum {
    WBT_DOWNLOAD_SEQ_NEXT,
    WBT_DOWNLOAD_SEQ_SETUP,
    WBT_DOWNLOAD_SEQ_RUN,
    WBT_DOWNLOAD_SEQ_FINISH,
    WBT_DOWNLOAD_SEQ_DONE,
};

// The outer process defers once, runs its steps, then ends.
enum {
    WBT_DOWNLOAD_MAIN_DEFER = 0,
    WBT_DOWNLOAD_MAIN_RUN_STEPS = 1,
    WBT_DOWNLOAD_MAIN_END = 2,
};

// What to do after the download has logged out.
enum {
    WBT_DOWNLOAD_AFTER_LOGOUT_SHOW_TOURNAMENTS = 0,
    WBT_DOWNLOAD_AFTER_LOGOUT_END = 1,
};

typedef struct WbtDownloadWork WbtDownloadWork;

// A step: the process to run, and the functions that make its parameter and use its result
typedef struct {
    s32 overlayId;
    const GameProcFunctions *procFunctions;
    // Makes the process's parameter, from the step that ran before
    void *(*setup)(HeapID heapId, WbtDownloadWork *wk, u32 prevStep);
    // Takes the result, and frees the parameter
    void (*finish)(void *param, WbtDownloadWork *wk);
} WbtDownloadStep;

// Runs the steps one after the other, each as a process of its own
typedef struct {
    GameProcManager *p_manager;
    u32 state;
    void *p_proc_param;
    u32 unkC;
    u16 heapId;
    WbtDownloadWork *p_userdata;
    const WbtDownloadStep *steps;
    u32 prevStep;
    u32 nextStep;
    u32 currentStep;
} WbtDownloadSeq;

struct WbtDownloadWork {
    WbtDownloadSeq seq;
    WbtDownloadParam *param;
    void *buffer;
    // 0 if the download worked and the tournaments are to be shown
    u32 result;
};

static BOOL WbtDownload_Init(GameProc *proc, u32 *state, void *param, void *work);
static BOOL WbtDownload_Exit(GameProc *proc, u32 *state, void *param, void *work);
static BOOL WbtDownload_Main(GameProc *proc, u32 *state, void *param, void *work);
static void WbtDownloadSeq_Init(WbtDownloadSeq *p_wk, const WbtDownloadStep *steps, WbtDownloadWork *p_userdata,
                                HeapID heapId);
static BOOL WbtDownloadSeq_Update(WbtDownloadSeq *p_wk);
static void WbtDownloadSeq_Free(WbtDownloadSeq *p_wk);
static void WbtDownloadSeq_SetNext(WbtDownloadSeq *p_wk, u32 step);
static void *WbtDownload_SetupLogin(HeapID heapId, WbtDownloadWork *wk, u32 prevStep);
static void WbtDownload_FinishLogin(void *param, WbtDownloadWork *wk);
static void *WbtDownload_SetupLogout(HeapID heapId, WbtDownloadWork *wk, u32 prevStep);
static void WbtDownload_FinishLogout(void *param, WbtDownloadWork *wk);
static void *WbtDownload_SetupDownload(HeapID heapId, WbtDownloadWork *wk, u32 prevStep);
static void WbtDownload_FinishDownload(void *param, WbtDownloadWork *wk);
static void *WbtDownload_SetupTournaments(HeapID heapId, WbtDownloadWork *wk, u32 prevStep);
static void WbtDownload_FinishTournaments(void *param, WbtDownloadWork *wk);

const GameProcFunctions WBT_DOWNLOAD_PROC_FUNCTIONS = {
    WbtDownload_Init,
    WbtDownload_Main,
    WbtDownload_Exit,
};

static const WbtDownloadStep sWbtDownloadSteps[] = {
    { OVERLAY_WIFILOGIN, &WIFILOGIN_PROC_FUNCTIONS, WbtDownload_SetupLogin, WbtDownload_FinishLogin },
    { OVERLAY_WIFILOGIN, &WIFILOGOUT_PROC_FUNCTIONS, WbtDownload_SetupLogout, WbtDownload_FinishLogout },
    { OVERLAY_NONE, &WBT_DOWNLOAD_NET_PROC_FUNCTIONS, WbtDownload_SetupDownload, WbtDownload_FinishDownload },
    { OVERLAY_T_DOWNLOAD, &T_DOWNLOAD_PROC_FUNCTIONS, WbtDownload_SetupTournaments, WbtDownload_FinishTournaments },
};

static BOOL WbtDownload_Init(GameProc *proc, u32 *state, void *param, void *work) {
    WbtDownloadWork *wk;

    GFL_HeapCreateChild(HEAPID_USER, HEAPID_WBT_DOWNLOAD, 0x20000);
    wk = GFL_ProcInitSubsystem(proc, sizeof(WbtDownloadWork), HEAPID_WBT_DOWNLOAD);
    MI_CpuFill8(wk, 0, sizeof(WbtDownloadWork));
    wk->buffer = GFL_HeapAllocate(HEAPID_WBT_DOWNLOAD, 0xe000, TRUE, "wbt_download_sys.c", 225);
    wk->param = param;
    WbtDownloadSeq_Init(&wk->seq, sWbtDownloadSteps, wk, HEAPID_WBT_DOWNLOAD);
    GFL_SndBGMPush();
    WbtDownloadSeq_SetNext(&wk->seq, WBT_DOWNLOAD_STEP_LOGIN);
    return TRUE;
}

static BOOL WbtDownload_Exit(GameProc *proc, u32 *state, void *param, void *work) {
    WbtDownloadWork *wk = work;

    WbtDownloadSeq_Free(&wk->seq);
    GFL_HeapFree(wk->buffer);
    GFL_ProcReleaseSubsystem(proc);
    GFL_HeapDelete(HEAPID_WBT_DOWNLOAD);
    return TRUE;
}

static BOOL WbtDownload_Main(GameProc *proc, u32 *state, void *param, void *work) {
    WbtDownloadWork *wk = work;

    switch (*state) {
    case WBT_DOWNLOAD_MAIN_DEFER:
        (*state)++;
        break;
    case WBT_DOWNLOAD_MAIN_RUN_STEPS:
        if (WbtDownloadSeq_Update(&wk->seq)) {
            (*state)++;
        }
        break;
    case WBT_DOWNLOAD_MAIN_END:
        return TRUE;
    }
    return FALSE;
}

static void WbtDownloadSeq_Init(WbtDownloadSeq *p_wk, const WbtDownloadStep *steps, WbtDownloadWork *p_userdata,
                                HeapID heapId) {
    MI_CpuFill8(p_wk, 0, sizeof(WbtDownloadSeq));
    p_wk->p_manager = CreateGameProcManager(heapId);
    p_wk->p_userdata = p_userdata;
    p_wk->steps = steps;
    p_wk->heapId = heapId;
}

static BOOL WbtDownloadSeq_Update(WbtDownloadSeq *p_wk) {
    switch (p_wk->state) {
    case WBT_DOWNLOAD_SEQ_NEXT:
        p_wk->prevStep = p_wk->currentStep;
        p_wk->currentStep = p_wk->nextStep;
        p_wk->state = WBT_DOWNLOAD_SEQ_SETUP;
        break;
    case WBT_DOWNLOAD_SEQ_SETUP:
        if (p_wk->steps[p_wk->currentStep].setup != NULL) {
            p_wk->p_proc_param = p_wk->steps[p_wk->currentStep].setup(p_wk->heapId, p_wk->p_userdata, p_wk->prevStep);
        } else {
            p_wk->p_proc_param = NULL;
        }
        QueueGameProc(p_wk->p_manager, p_wk->steps[p_wk->currentStep].overlayId,
                      p_wk->steps[p_wk->currentStep].procFunctions, p_wk->p_proc_param);
        p_wk->state = WBT_DOWNLOAD_SEQ_RUN;
        break;
    case WBT_DOWNLOAD_SEQ_RUN: {
        BOOL running = GFL_ProcMgrUpdate(p_wk->p_manager);

        if (running == PROCMGR_DONE || running == PROCMGR_PROC_ENDED) {
            GFL_NetErrShow(0);
        }
        if (running == PROCMGR_DONE) {
            p_wk->state = WBT_DOWNLOAD_SEQ_FINISH;
        }
        break;
    }
    case WBT_DOWNLOAD_SEQ_FINISH: {
        const WbtDownloadStep *step = &p_wk->steps[p_wk->currentStep];

        if (step->finish != NULL) {
            step->finish(p_wk->p_proc_param, p_wk->p_userdata);
            p_wk->p_proc_param = NULL;
        }
        if (p_wk->currentStep != p_wk->nextStep) {
            p_wk->state = WBT_DOWNLOAD_SEQ_NEXT;
        } else {
            p_wk->state = WBT_DOWNLOAD_SEQ_DONE;
        }
        break;
    }
    case WBT_DOWNLOAD_SEQ_DONE:
        return TRUE;
    }
    return FALSE;
}

static void WbtDownloadSeq_Free(WbtDownloadSeq *p_wk) {
    GFL_ASSERT(p_wk->p_proc_param == NULL);
    FreeGameProcManager(p_wk->p_manager);
    MI_CpuFill8(p_wk, 0, sizeof(WbtDownloadSeq));
}

static void WbtDownloadSeq_SetNext(WbtDownloadSeq *p_wk, u32 step) {
    p_wk->nextStep = step;
}

static void *WbtDownload_SetupLogin(HeapID heapId, WbtDownloadWork *wk, u32 prevStep) {
    WifiLoginParam *login = GFL_HeapAllocate(heapId, sizeof(WifiLoginParam), TRUE, "wbt_download_sys.c", 494);

    login->gameData = wk->param->gameData;
    login->displayStyle = WIFILOGIN_DISP_STYLE_PDWACC;
    login->messageStyle = WIFILOGIN_MESSAGE_STYLE_GSYNC;
    login->buffer = NULL;
    login->keepBgm = 1;
    login->serviceId = WIFILOGIN_SERVICE_TOURNAMENT_DOWNLOAD;
    if (prevStep == WBT_DOWNLOAD_STEP_DOWNLOAD) {
        login->mode = WIFILOGIN_MODE_RETRY;
    } else {
        GFL_SndBGMPlay(SEQ_BGM_WIFI_ACCESS, SND_CHANNEL_MASK_ALL);
        GFL_SndBGMFadeIn(6);
        login->mode = WIFILOGIN_MODE_NORMAL;
    }
    return login;
}

static void WbtDownload_FinishLogin(void *param, WbtDownloadWork *wk) {
    WifiLoginParam *login = param;

    switch (login->result) {
    case WIFILOGIN_RESULT_OK:
        WbtDownloadSeq_SetNext(&wk->seq, WBT_DOWNLOAD_STEP_DOWNLOAD);
        break;
    case WIFILOGIN_RESULT_FAILED:
        GFL_SndBGMPop();
        break;
    }
    GFL_HeapFree(login);
}

static void *WbtDownload_SetupLogout(HeapID heapId, WbtDownloadWork *wk, u32 prevStep) {
    WifiLogoutParam *logout = GFL_HeapAllocate(heapId, sizeof(WifiLogoutParam), TRUE, "wbt_download_sys.c", 559);

    logout->gameData = wk->param->gameData;
    logout->displayStyle = WIFILOGIN_DISP_STYLE_PDWACC;
    logout->messageStyle = WIFILOGIN_MESSAGE_STYLE_GSYNC;
    logout->keepBgm = 1;
    logout->wipeFlags = 0;
    return logout;
}

static void WbtDownload_FinishLogout(void *param, WbtDownloadWork *wk) {
    WifiLogoutParam *logout = param;

    switch (wk->result) {
    case WBT_DOWNLOAD_AFTER_LOGOUT_SHOW_TOURNAMENTS:
        WbtDownloadSeq_SetNext(&wk->seq, WBT_DOWNLOAD_STEP_TOURNAMENTS);
        break;
    case WBT_DOWNLOAD_AFTER_LOGOUT_END:
        break;
    }
    GFL_SndBGMFadeOut(6);
    GFL_SndBGMPop();
    GFL_HeapFree(logout);
}

static void *WbtDownload_SetupDownload(HeapID heapId, WbtDownloadWork *wk, u32 prevStep) {
    WbtDownloadNetParam *net = GFL_HeapAllocate(heapId, sizeof(WbtDownloadNetParam), TRUE, "wbt_download_sys.c", 614);

    net->gameData = wk->param->gameData;
    net->buffer = wk->buffer;
    return net;
}

static void WbtDownload_FinishDownload(void *param, WbtDownloadWork *wk) {
    WbtDownloadNetParam *net = param;

    switch (net->result) {
    case WBT_DOWNLOAD_NET_RESULT_VALID_FILE:
    default:
        wk->result = WBT_DOWNLOAD_AFTER_LOGOUT_SHOW_TOURNAMENTS;
        WbtDownloadSeq_SetNext(&wk->seq, WBT_DOWNLOAD_STEP_LOGOUT);
        break;
    case WBT_DOWNLOAD_NET_RESULT_NO_VALID_FILE:
        wk->result = WBT_DOWNLOAD_AFTER_LOGOUT_END;
        WbtDownloadSeq_SetNext(&wk->seq, WBT_DOWNLOAD_STEP_LOGOUT);
        break;
    case WBT_DOWNLOAD_NET_RESULT_RETRY_LOGIN:
        WbtDownloadSeq_SetNext(&wk->seq, WBT_DOWNLOAD_STEP_LOGIN);
        break;
    }
    GFL_HeapFree(net);
}

static void *WbtDownload_SetupTournaments(HeapID heapId, WbtDownloadWork *wk, u32 prevStep) {
    WbtOv326Param2 *tournaments = GFL_HeapAllocate(heapId, sizeof(WbtOv326Param2), TRUE, "wbt_download_sys.c", 673);

    tournaments->gsys = wk->param->gsys;
    tournaments->downloadBuffer = (u32)wk->buffer;
    tournaments->mode = 1;
    return tournaments;
}

static void WbtDownload_FinishTournaments(void *param, WbtDownloadWork *wk) {
    GFL_HeapFree(param);
}
