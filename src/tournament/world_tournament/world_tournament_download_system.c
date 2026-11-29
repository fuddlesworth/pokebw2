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
    void *(*setup)(HeapID heapId, WorldTournamentDownloadNetWork *work, u32 previousStep);
    // Takes the result, and frees the parameter
    void (*finish)(void *param, WorldTournamentDownloadNetWork *work);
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
    u32 previousStep;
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
static void WorldTournamentDownloadNetSequence_Init(WorldTournamentDownloadNetSequence *p_work,
                                                    const WorldTournamentDownloadNetStep *steps,
                                                    WorldTournamentDownloadNetWork *p_userdata, HeapID heapId);
static BOOL WorldTournamentDownloadNetSequence_Update(WorldTournamentDownloadNetSequence *p_work);
static void WorldTournamentDownloadNetSequence_Free(WorldTournamentDownloadNetSequence *p_work);
static void WorldTournamentDownloadNetSequence_SetNext(WorldTournamentDownloadNetSequence *p_work, u32 step);
static void *WorldTournamentDownloadNet_SetupLogin(HeapID heapId, WorldTournamentDownloadNetWork *work,
                                                   u32 previousStep);
static void WorldTournamentDownloadNet_FinishLogin(void *param, WorldTournamentDownloadNetWork *work);
static void *WorldTournamentDownloadNet_SetupLogout(HeapID heapId, WorldTournamentDownloadNetWork *work,
                                                    u32 previousStep);
static void WorldTournamentDownloadNet_FinishLogout(void *param, WorldTournamentDownloadNetWork *work);
static void *WorldTournamentDownloadNet_SetupDownload(HeapID heapId, WorldTournamentDownloadNetWork *work,
                                                      u32 previousStep);
static void WorldTournamentDownloadNet_FinishDownload(void *param, WorldTournamentDownloadNetWork *work);
static void *WorldTournamentDownloadNet_SetupTournaments(HeapID heapId, WorldTournamentDownloadNetWork *work,
                                                         u32 previousStep);
static void WorldTournamentDownloadNet_FinishTournaments(void *param, WorldTournamentDownloadNetWork *work);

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

static BOOL WorldTournamentDownloadNet_Init(GameProc *proc, u32 *state, void *param, void *data) {
    WorldTournamentDownloadNetWork *work;

    GFL_HeapCreateChild(HEAPID_USER, HEAPID_WORLD_TOURNAMENT_DOWNLOAD_NET, 0x20000);
    work = GFL_ProcInitSubsystem(proc, sizeof(WorldTournamentDownloadNetWork), HEAPID_WORLD_TOURNAMENT_DOWNLOAD_NET);
    MI_CpuFill8(work, 0, sizeof(WorldTournamentDownloadNetWork));
    work->buffer = GFL_HeapAllocate(HEAPID_WORLD_TOURNAMENT_DOWNLOAD_NET, 0xe000, TRUE, "wbt_download_sys.c", 225);
    work->param = param;
    WorldTournamentDownloadNetSequence_Init(&work->seq, sWorldTournamentDownloadNetSteps, work,
                                            HEAPID_WORLD_TOURNAMENT_DOWNLOAD_NET);
    GFL_SoundBGMPush();
    WorldTournamentDownloadNetSequence_SetNext(&work->seq, WORLD_TOURNAMENT_DOWNLOAD_NET_STEP_LOGIN);
    return TRUE;
}

static BOOL WorldTournamentDownloadNet_Exit(GameProc *proc, u32 *state, void *param, void *data) {
    WorldTournamentDownloadNetWork *work = data;

    WorldTournamentDownloadNetSequence_Free(&work->seq);
    GFL_HeapFree(work->buffer);
    GFL_ProcReleaseSubsystem(proc);
    GFL_HeapDelete(HEAPID_WORLD_TOURNAMENT_DOWNLOAD_NET);
    return TRUE;
}

static BOOL WorldTournamentDownloadNet_Main(GameProc *proc, u32 *state, void *param, void *data) {
    WorldTournamentDownloadNetWork *work = data;

    switch (*state) {
    case WORLD_TOURNAMENT_DOWNLOAD_NET_MAIN_DEFER:
        (*state)++;
        break;
    case WORLD_TOURNAMENT_DOWNLOAD_NET_MAIN_RUN_STEPS:
        if (WorldTournamentDownloadNetSequence_Update(&work->seq)) {
            (*state)++;
        }
        break;
    case WORLD_TOURNAMENT_DOWNLOAD_NET_MAIN_END:
        return TRUE;
    }
    return FALSE;
}

static void WorldTournamentDownloadNetSequence_Init(WorldTournamentDownloadNetSequence *p_work,
                                                    const WorldTournamentDownloadNetStep *steps,
                                                    WorldTournamentDownloadNetWork *p_userdata, HeapID heapId) {
    MI_CpuFill8(p_work, 0, sizeof(WorldTournamentDownloadNetSequence));
    p_work->p_manager = CreateGameProcManager(heapId);
    p_work->p_userdata = p_userdata;
    p_work->steps = steps;
    p_work->heapId = heapId;
}

static BOOL WorldTournamentDownloadNetSequence_Update(WorldTournamentDownloadNetSequence *p_work) {
    switch (p_work->state) {
    case WORLD_TOURNAMENT_DOWNLOAD_NET_SEQUENCE_NEXT:
        p_work->previousStep = p_work->currentStep;
        p_work->currentStep = p_work->nextStep;
        p_work->state = WORLD_TOURNAMENT_DOWNLOAD_NET_SEQUENCE_SETUP;
        break;
    case WORLD_TOURNAMENT_DOWNLOAD_NET_SEQUENCE_SETUP:
        if (p_work->steps[p_work->currentStep].setup != NULL) {
            p_work->p_proc_param =
                p_work->steps[p_work->currentStep].setup(p_work->heapId, p_work->p_userdata, p_work->previousStep);
        } else {
            p_work->p_proc_param = NULL;
        }
        QueueGameProc(p_work->p_manager, p_work->steps[p_work->currentStep].overlayId,
                      p_work->steps[p_work->currentStep].procFunctions, p_work->p_proc_param);
        p_work->state = WORLD_TOURNAMENT_DOWNLOAD_NET_SEQUENCE_RUN;
        break;
    case WORLD_TOURNAMENT_DOWNLOAD_NET_SEQUENCE_RUN: {
        BOOL running = GFL_ProcManagerUpdate(p_work->p_manager);

        if (running == PROCMGR_DONE || running == PROCMGR_PROC_ENDED) {
            GFL_NetErrorShow(0);
        }
        if (running == PROCMGR_DONE) {
            p_work->state = WORLD_TOURNAMENT_DOWNLOAD_NET_SEQUENCE_FINISH;
        }
        break;
    }
    case WORLD_TOURNAMENT_DOWNLOAD_NET_SEQUENCE_FINISH: {
        const WorldTournamentDownloadNetStep *step = &p_work->steps[p_work->currentStep];

        if (step->finish != NULL) {
            step->finish(p_work->p_proc_param, p_work->p_userdata);
            p_work->p_proc_param = NULL;
        }
        if (p_work->currentStep != p_work->nextStep) {
            p_work->state = WORLD_TOURNAMENT_DOWNLOAD_NET_SEQUENCE_NEXT;
        } else {
            p_work->state = WORLD_TOURNAMENT_DOWNLOAD_NET_SEQUENCE_DONE;
        }
        break;
    }
    case WORLD_TOURNAMENT_DOWNLOAD_NET_SEQUENCE_DONE:
        return TRUE;
    }
    return FALSE;
}

static void WorldTournamentDownloadNetSequence_Free(WorldTournamentDownloadNetSequence *p_work) {
    // GFL_ASSERT written out: the game prints the names this code had before, for p_work (p_wk)
    if (!(p_work->p_proc_param == NULL)) {
        GFL_DebugAssertFail("", 0, "p_wk->p_proc_param == NULL");
    }
    FreeGameProcManager(p_work->p_manager);
    MI_CpuFill8(p_work, 0, sizeof(WorldTournamentDownloadNetSequence));
}

static void WorldTournamentDownloadNetSequence_SetNext(WorldTournamentDownloadNetSequence *p_work, u32 step) {
    p_work->nextStep = step;
}

static void *WorldTournamentDownloadNet_SetupLogin(HeapID heapId, WorldTournamentDownloadNetWork *work,
                                                   u32 previousStep) {
    WifiLoginParam *login = GFL_HeapAllocate(heapId, sizeof(WifiLoginParam), TRUE, "wbt_download_sys.c", 494);

    login->gameData = work->param->gameData;
    login->displayStyle = WIFILOGIN_DISPLAY_STYLE_PDW_ACCOUNT;
    login->messageStyle = WIFILOGIN_MESSAGE_STYLE_GAME_SYNC;
    login->buffer = NULL;
    login->keepBgm = 1;
    login->serviceId = WIFILOGIN_SERVICE_TOURNAMENT_DOWNLOAD;
    if (previousStep == WORLD_TOURNAMENT_DOWNLOAD_NET_STEP_DOWNLOAD) {
        login->mode = WIFILOGIN_MODE_RETRY;
    } else {
        GFL_SoundBGMPlay(SEQ_BGM_WIFI_ACCESS, SND_CHANNEL_MASK_ALL);
        GFL_SoundBGMFadeIn(6);
        login->mode = WIFILOGIN_MODE_NORMAL;
    }
    return login;
}

static void WorldTournamentDownloadNet_FinishLogin(void *param, WorldTournamentDownloadNetWork *work) {
    WifiLoginParam *login = param;

    switch (login->result) {
    case WIFILOGIN_RESULT_OK:
        WorldTournamentDownloadNetSequence_SetNext(&work->seq, WORLD_TOURNAMENT_DOWNLOAD_NET_STEP_DOWNLOAD);
        break;
    case WIFILOGIN_RESULT_FAILED:
        GFL_SoundBGMPop();
        break;
    }
    GFL_HeapFree(login);
}

static void *WorldTournamentDownloadNet_SetupLogout(HeapID heapId, WorldTournamentDownloadNetWork *work,
                                                    u32 previousStep) {
    WifiLogoutParam *logout = GFL_HeapAllocate(heapId, sizeof(WifiLogoutParam), TRUE, "wbt_download_sys.c", 559);

    logout->gameData = work->param->gameData;
    logout->displayStyle = WIFILOGIN_DISPLAY_STYLE_PDW_ACCOUNT;
    logout->messageStyle = WIFILOGIN_MESSAGE_STYLE_GAME_SYNC;
    logout->keepBgm = 1;
    logout->wipeFlags = 0;
    return logout;
}

static void WorldTournamentDownloadNet_FinishLogout(void *param, WorldTournamentDownloadNetWork *work) {
    WifiLogoutParam *logout = param;

    switch (work->result) {
    case WORLD_TOURNAMENT_DOWNLOAD_NET_AFTER_LOGOUT_SHOW_TOURNAMENTS:
        WorldTournamentDownloadNetSequence_SetNext(&work->seq, WORLD_TOURNAMENT_DOWNLOAD_NET_STEP_TOURNAMENTS);
        break;
    case WORLD_TOURNAMENT_DOWNLOAD_NET_AFTER_LOGOUT_END:
        break;
    }
    GFL_SoundBGMFadeOut(6);
    GFL_SoundBGMPop();
    GFL_HeapFree(logout);
}

static void *WorldTournamentDownloadNet_SetupDownload(HeapID heapId, WorldTournamentDownloadNetWork *work,
                                                      u32 previousStep) {
    WorldTournamentDownloadNetNetParam *net =
        GFL_HeapAllocate(heapId, sizeof(WorldTournamentDownloadNetNetParam), TRUE, "wbt_download_sys.c", 614);

    net->gameData = work->param->gameData;
    net->buffer = work->buffer;
    return net;
}

static void WorldTournamentDownloadNet_FinishDownload(void *param, WorldTournamentDownloadNetWork *work) {
    WorldTournamentDownloadNetNetParam *net = param;

    switch (net->result) {
    case WORLD_TOURNAMENT_DOWNLOAD_NET_NET_RESULT_VALID_FILE:
    default:
        work->result = WORLD_TOURNAMENT_DOWNLOAD_NET_AFTER_LOGOUT_SHOW_TOURNAMENTS;
        WorldTournamentDownloadNetSequence_SetNext(&work->seq, WORLD_TOURNAMENT_DOWNLOAD_NET_STEP_LOGOUT);
        break;
    case WORLD_TOURNAMENT_DOWNLOAD_NET_NET_RESULT_NO_VALID_FILE:
        work->result = WORLD_TOURNAMENT_DOWNLOAD_NET_AFTER_LOGOUT_END;
        WorldTournamentDownloadNetSequence_SetNext(&work->seq, WORLD_TOURNAMENT_DOWNLOAD_NET_STEP_LOGOUT);
        break;
    case WORLD_TOURNAMENT_DOWNLOAD_NET_NET_RESULT_RETRY_LOGIN:
        WorldTournamentDownloadNetSequence_SetNext(&work->seq, WORLD_TOURNAMENT_DOWNLOAD_NET_STEP_LOGIN);
        break;
    }
    GFL_HeapFree(net);
}

static void *WorldTournamentDownloadNet_SetupTournaments(HeapID heapId, WorldTournamentDownloadNetWork *work,
                                                         u32 previousStep) {
    WorldTournamentOv326Param2 *tournaments =
        GFL_HeapAllocate(heapId, sizeof(WorldTournamentOv326Param2), TRUE, "wbt_download_sys.c", 673);

    tournaments->gsys = work->param->gsys;
    tournaments->downloadBuffer = (u32)work->buffer;
    tournaments->mode = 1;
    return tournaments;
}

static void WorldTournamentDownloadNet_FinishTournaments(void *param, WorldTournamentDownloadNetWork *work) {
    GFL_HeapFree(param);
}
