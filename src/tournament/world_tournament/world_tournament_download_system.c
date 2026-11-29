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

// The steps of the download, which index sWorldTournamentDownloadNetSteps
enum {
    WORLD_TOURNAMENT_DOWNLOAD_NET_STEP_LOGIN,
    WORLD_TOURNAMENT_DOWNLOAD_NET_STEP_LOGOUT,
    WORLD_TOURNAMENT_DOWNLOAD_NET_STEP_DOWNLOAD,
    WORLD_TOURNAMENT_DOWNLOAD_NET_STEP_TOURNAMENTS,
};

// What the step runner does at each call
enum {
    WORLD_TOURNAMENT_DOWNLOAD_NET_SEQUENCE_NEXT,
    WORLD_TOURNAMENT_DOWNLOAD_NET_SEQUENCE_SETUP,
    WORLD_TOURNAMENT_DOWNLOAD_NET_SEQUENCE_RUN,
    WORLD_TOURNAMENT_DOWNLOAD_NET_SEQUENCE_FINISH,
    WORLD_TOURNAMENT_DOWNLOAD_NET_SEQUENCE_DONE,
};

// The outer process defers once, runs its steps, then ends.
enum {
    WORLD_TOURNAMENT_DOWNLOAD_NET_MAIN_DEFER = 0,
    WORLD_TOURNAMENT_DOWNLOAD_NET_MAIN_RUN_STEPS = 1,
    WORLD_TOURNAMENT_DOWNLOAD_NET_MAIN_END = 2,
};

// What to do after the download has logged out.
enum {
    WORLD_TOURNAMENT_DOWNLOAD_NET_AFTER_LOGOUT_SHOW_TOURNAMENTS = 0,
    WORLD_TOURNAMENT_DOWNLOAD_NET_AFTER_LOGOUT_END = 1,
};

typedef struct WorldTournamentDownloadNetWork WorldTournamentDownloadNetWork;

// A step: the process to run, and the functions that make its parameter and use its result
typedef struct {
    s32 overlayId;
    const GameProcFunctions *procFunctions;
    // Makes the process's parameter, from the step that ran before
    void *(*setup)(HeapID heapId, WorldTournamentDownloadNetWork *wk, u32 prevStep);
    // Takes the result, and frees the parameter
    void (*finish)(void *param, WorldTournamentDownloadNetWork *wk);
} WorldTournamentDownloadNetStep;

// Runs the steps one after the other, each as a process of its own
typedef struct {
    GameProcManager *p_manager;
    u32 state;
    void *p_proc_param;
    u32 unkC;
    u16 heapId;
    WorldTournamentDownloadNetWork *p_userdata;
    const WorldTournamentDownloadNetStep *steps;
    u32 prevStep;
    u32 nextStep;
    u32 currentStep;
} WorldTournamentDownloadNetSequence;

struct WorldTournamentDownloadNetWork {
    WorldTournamentDownloadNetSequence seq;
    WorldTournamentDownloadNetParam *param;
    void *buffer;
    // 0 if the download worked and the tournaments are to be shown
    u32 result;
};

static BOOL WorldTournamentDownloadNet_Init(GameProc *proc, u32 *state, void *param, void *work);
static BOOL WorldTournamentDownloadNet_Exit(GameProc *proc, u32 *state, void *param, void *work);
static BOOL WorldTournamentDownloadNet_Main(GameProc *proc, u32 *state, void *param, void *work);
static void WorldTournamentDownloadNetSequence_Init(WorldTournamentDownloadNetSequence *p_wk,
                                                    const WorldTournamentDownloadNetStep *steps,
                                                    WorldTournamentDownloadNetWork *p_userdata, HeapID heapId);
static BOOL WorldTournamentDownloadNetSequence_Update(WorldTournamentDownloadNetSequence *p_wk);
static void WorldTournamentDownloadNetSequence_Free(WorldTournamentDownloadNetSequence *p_wk);
static void WorldTournamentDownloadNetSequence_SetNext(WorldTournamentDownloadNetSequence *p_wk, u32 step);
static void *WorldTournamentDownloadNet_SetupLogin(HeapID heapId, WorldTournamentDownloadNetWork *wk, u32 prevStep);
static void WorldTournamentDownloadNet_FinishLogin(void *param, WorldTournamentDownloadNetWork *wk);
static void *WorldTournamentDownloadNet_SetupLogout(HeapID heapId, WorldTournamentDownloadNetWork *wk, u32 prevStep);
static void WorldTournamentDownloadNet_FinishLogout(void *param, WorldTournamentDownloadNetWork *wk);
static void *WorldTournamentDownloadNet_SetupDownload(HeapID heapId, WorldTournamentDownloadNetWork *wk, u32 prevStep);
static void WorldTournamentDownloadNet_FinishDownload(void *param, WorldTournamentDownloadNetWork *wk);
static void *WorldTournamentDownloadNet_SetupTournaments(HeapID heapId, WorldTournamentDownloadNetWork *wk,
                                                         u32 prevStep);
static void WorldTournamentDownloadNet_FinishTournaments(void *param, WorldTournamentDownloadNetWork *wk);

const GameProcFunctions WORLD_TOURNAMENT_DOWNLOAD_NET_PROC_FUNCTIONS = {
    WorldTournamentDownloadNet_Init,
    WorldTournamentDownloadNet_Main,
    WorldTournamentDownloadNet_Exit,
};

static const WorldTournamentDownloadNetStep sWorldTournamentDownloadNetSteps[] = {
    { OVERLAY_WIFILOGIN, &WIFILOGIN_PROC_FUNCTIONS, WorldTournamentDownloadNet_SetupLogin,
      WorldTournamentDownloadNet_FinishLogin },
    { OVERLAY_WIFILOGIN, &WIFILOGOUT_PROC_FUNCTIONS, WorldTournamentDownloadNet_SetupLogout,
      WorldTournamentDownloadNet_FinishLogout },
    { OVERLAY_NONE, &WORLD_TOURNAMENT_DOWNLOAD_NET_NET_PROC_FUNCTIONS, WorldTournamentDownloadNet_SetupDownload,
      WorldTournamentDownloadNet_FinishDownload },
    { OVERLAY_WORLD_TOURNAMENT_DOWNLOAD, &WORLD_TOURNAMENT_DOWNLOAD_PROC_FUNCTIONS,
      WorldTournamentDownloadNet_SetupTournaments, WorldTournamentDownloadNet_FinishTournaments },
};

static BOOL WorldTournamentDownloadNet_Init(GameProc *proc, u32 *state, void *param, void *work) {
    WorldTournamentDownloadNetWork *wk;

    GFL_HeapCreateChild(HEAPID_USER, HEAPID_WBT_DOWNLOAD, 0x20000);
    wk = GFL_ProcInitSubsystem(proc, sizeof(WorldTournamentDownloadNetWork), HEAPID_WBT_DOWNLOAD);
    MI_CpuFill8(wk, 0, sizeof(WorldTournamentDownloadNetWork));
    wk->buffer = GFL_HeapAllocate(HEAPID_WBT_DOWNLOAD, 0xe000, TRUE, "wbt_download_sys.c", 225);
    wk->param = param;
    WorldTournamentDownloadNetSequence_Init(&wk->seq, sWorldTournamentDownloadNetSteps, wk, HEAPID_WBT_DOWNLOAD);
    GFL_SndBGMPush();
    WorldTournamentDownloadNetSequence_SetNext(&wk->seq, WORLD_TOURNAMENT_DOWNLOAD_NET_STEP_LOGIN);
    return TRUE;
}

static BOOL WorldTournamentDownloadNet_Exit(GameProc *proc, u32 *state, void *param, void *work) {
    WorldTournamentDownloadNetWork *wk = work;

    WorldTournamentDownloadNetSequence_Free(&wk->seq);
    GFL_HeapFree(wk->buffer);
    GFL_ProcReleaseSubsystem(proc);
    GFL_HeapDelete(HEAPID_WBT_DOWNLOAD);
    return TRUE;
}

static BOOL WorldTournamentDownloadNet_Main(GameProc *proc, u32 *state, void *param, void *work) {
    WorldTournamentDownloadNetWork *wk = work;

    switch (*state) {
    case WORLD_TOURNAMENT_DOWNLOAD_NET_MAIN_DEFER:
        (*state)++;
        break;
    case WORLD_TOURNAMENT_DOWNLOAD_NET_MAIN_RUN_STEPS:
        if (WorldTournamentDownloadNetSequence_Update(&wk->seq)) {
            (*state)++;
        }
        break;
    case WORLD_TOURNAMENT_DOWNLOAD_NET_MAIN_END:
        return TRUE;
    }
    return FALSE;
}

static void WorldTournamentDownloadNetSequence_Init(WorldTournamentDownloadNetSequence *p_wk,
                                                    const WorldTournamentDownloadNetStep *steps,
                                                    WorldTournamentDownloadNetWork *p_userdata, HeapID heapId) {
    MI_CpuFill8(p_wk, 0, sizeof(WorldTournamentDownloadNetSequence));
    p_wk->p_manager = CreateGameProcManager(heapId);
    p_wk->p_userdata = p_userdata;
    p_wk->steps = steps;
    p_wk->heapId = heapId;
}

static BOOL WorldTournamentDownloadNetSequence_Update(WorldTournamentDownloadNetSequence *p_wk) {
    switch (p_wk->state) {
    case WORLD_TOURNAMENT_DOWNLOAD_NET_SEQUENCE_NEXT:
        p_wk->prevStep = p_wk->currentStep;
        p_wk->currentStep = p_wk->nextStep;
        p_wk->state = WORLD_TOURNAMENT_DOWNLOAD_NET_SEQUENCE_SETUP;
        break;
    case WORLD_TOURNAMENT_DOWNLOAD_NET_SEQUENCE_SETUP:
        if (p_wk->steps[p_wk->currentStep].setup != NULL) {
            p_wk->p_proc_param = p_wk->steps[p_wk->currentStep].setup(p_wk->heapId, p_wk->p_userdata, p_wk->prevStep);
        } else {
            p_wk->p_proc_param = NULL;
        }
        QueueGameProc(p_wk->p_manager, p_wk->steps[p_wk->currentStep].overlayId,
                      p_wk->steps[p_wk->currentStep].procFunctions, p_wk->p_proc_param);
        p_wk->state = WORLD_TOURNAMENT_DOWNLOAD_NET_SEQUENCE_RUN;
        break;
    case WORLD_TOURNAMENT_DOWNLOAD_NET_SEQUENCE_RUN: {
        BOOL running = GFL_ProcMgrUpdate(p_wk->p_manager);

        if (running == PROCMGR_DONE || running == PROCMGR_PROC_ENDED) {
            GFL_NetErrShow(0);
        }
        if (running == PROCMGR_DONE) {
            p_wk->state = WORLD_TOURNAMENT_DOWNLOAD_NET_SEQUENCE_FINISH;
        }
        break;
    }
    case WORLD_TOURNAMENT_DOWNLOAD_NET_SEQUENCE_FINISH: {
        const WorldTournamentDownloadNetStep *step = &p_wk->steps[p_wk->currentStep];

        if (step->finish != NULL) {
            step->finish(p_wk->p_proc_param, p_wk->p_userdata);
            p_wk->p_proc_param = NULL;
        }
        if (p_wk->currentStep != p_wk->nextStep) {
            p_wk->state = WORLD_TOURNAMENT_DOWNLOAD_NET_SEQUENCE_NEXT;
        } else {
            p_wk->state = WORLD_TOURNAMENT_DOWNLOAD_NET_SEQUENCE_DONE;
        }
        break;
    }
    case WORLD_TOURNAMENT_DOWNLOAD_NET_SEQUENCE_DONE:
        return TRUE;
    }
    return FALSE;
}

static void WorldTournamentDownloadNetSequence_Free(WorldTournamentDownloadNetSequence *p_wk) {
    GFL_ASSERT(p_wk->p_proc_param == NULL);
    FreeGameProcManager(p_wk->p_manager);
    MI_CpuFill8(p_wk, 0, sizeof(WorldTournamentDownloadNetSequence));
}

static void WorldTournamentDownloadNetSequence_SetNext(WorldTournamentDownloadNetSequence *p_wk, u32 step) {
    p_wk->nextStep = step;
}

static void *WorldTournamentDownloadNet_SetupLogin(HeapID heapId, WorldTournamentDownloadNetWork *wk, u32 prevStep) {
    WifiLoginParam *login = GFL_HeapAllocate(heapId, sizeof(WifiLoginParam), TRUE, "wbt_download_sys.c", 494);

    login->gameData = wk->param->gameData;
    login->displayStyle = WIFILOGIN_DISP_STYLE_PDWACC;
    login->messageStyle = WIFILOGIN_MESSAGE_STYLE_GSYNC;
    login->buffer = NULL;
    login->keepBgm = 1;
    login->serviceId = WIFILOGIN_SERVICE_TOURNAMENT_DOWNLOAD;
    if (prevStep == WORLD_TOURNAMENT_DOWNLOAD_NET_STEP_DOWNLOAD) {
        login->mode = WIFILOGIN_MODE_RETRY;
    } else {
        GFL_SndBGMPlay(SEQ_BGM_WIFI_ACCESS, SND_CHANNEL_MASK_ALL);
        GFL_SndBGMFadeIn(6);
        login->mode = WIFILOGIN_MODE_NORMAL;
    }
    return login;
}

static void WorldTournamentDownloadNet_FinishLogin(void *param, WorldTournamentDownloadNetWork *wk) {
    WifiLoginParam *login = param;

    switch (login->result) {
    case WIFILOGIN_RESULT_OK:
        WorldTournamentDownloadNetSequence_SetNext(&wk->seq, WORLD_TOURNAMENT_DOWNLOAD_NET_STEP_DOWNLOAD);
        break;
    case WIFILOGIN_RESULT_FAILED:
        GFL_SndBGMPop();
        break;
    }
    GFL_HeapFree(login);
}

static void *WorldTournamentDownloadNet_SetupLogout(HeapID heapId, WorldTournamentDownloadNetWork *wk, u32 prevStep) {
    WifiLogoutParam *logout = GFL_HeapAllocate(heapId, sizeof(WifiLogoutParam), TRUE, "wbt_download_sys.c", 559);

    logout->gameData = wk->param->gameData;
    logout->displayStyle = WIFILOGIN_DISP_STYLE_PDWACC;
    logout->messageStyle = WIFILOGIN_MESSAGE_STYLE_GSYNC;
    logout->keepBgm = 1;
    logout->wipeFlags = 0;
    return logout;
}

static void WorldTournamentDownloadNet_FinishLogout(void *param, WorldTournamentDownloadNetWork *wk) {
    WifiLogoutParam *logout = param;

    switch (wk->result) {
    case WORLD_TOURNAMENT_DOWNLOAD_NET_AFTER_LOGOUT_SHOW_TOURNAMENTS:
        WorldTournamentDownloadNetSequence_SetNext(&wk->seq, WORLD_TOURNAMENT_DOWNLOAD_NET_STEP_TOURNAMENTS);
        break;
    case WORLD_TOURNAMENT_DOWNLOAD_NET_AFTER_LOGOUT_END:
        break;
    }
    GFL_SndBGMFadeOut(6);
    GFL_SndBGMPop();
    GFL_HeapFree(logout);
}

static void *WorldTournamentDownloadNet_SetupDownload(HeapID heapId, WorldTournamentDownloadNetWork *wk, u32 prevStep) {
    WorldTournamentDownloadNetNetParam *net =
        GFL_HeapAllocate(heapId, sizeof(WorldTournamentDownloadNetNetParam), TRUE, "wbt_download_sys.c", 614);

    net->gameData = wk->param->gameData;
    net->buffer = wk->buffer;
    return net;
}

static void WorldTournamentDownloadNet_FinishDownload(void *param, WorldTournamentDownloadNetWork *wk) {
    WorldTournamentDownloadNetNetParam *net = param;

    switch (net->result) {
    case WORLD_TOURNAMENT_DOWNLOAD_NET_NET_RESULT_VALID_FILE:
    default:
        wk->result = WORLD_TOURNAMENT_DOWNLOAD_NET_AFTER_LOGOUT_SHOW_TOURNAMENTS;
        WorldTournamentDownloadNetSequence_SetNext(&wk->seq, WORLD_TOURNAMENT_DOWNLOAD_NET_STEP_LOGOUT);
        break;
    case WORLD_TOURNAMENT_DOWNLOAD_NET_NET_RESULT_NO_VALID_FILE:
        wk->result = WORLD_TOURNAMENT_DOWNLOAD_NET_AFTER_LOGOUT_END;
        WorldTournamentDownloadNetSequence_SetNext(&wk->seq, WORLD_TOURNAMENT_DOWNLOAD_NET_STEP_LOGOUT);
        break;
    case WORLD_TOURNAMENT_DOWNLOAD_NET_NET_RESULT_RETRY_LOGIN:
        WorldTournamentDownloadNetSequence_SetNext(&wk->seq, WORLD_TOURNAMENT_DOWNLOAD_NET_STEP_LOGIN);
        break;
    }
    GFL_HeapFree(net);
}

static void *WorldTournamentDownloadNet_SetupTournaments(HeapID heapId, WorldTournamentDownloadNetWork *wk,
                                                         u32 prevStep) {
    WbtOv326Param2 *tournaments = GFL_HeapAllocate(heapId, sizeof(WbtOv326Param2), TRUE, "wbt_download_sys.c", 673);

    tournaments->gsys = wk->param->gsys;
    tournaments->downloadBuffer = (u32)wk->buffer;
    tournaments->mode = 1;
    return tournaments;
}

static void WorldTournamentDownloadNet_FinishTournaments(void *param, WorldTournamentDownloadNetWork *wk) {
    GFL_HeapFree(param);
}
