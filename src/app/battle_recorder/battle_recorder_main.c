// The Battle Recorder's proc (br_main.c, the name its allocation passes). It holds the data that outlives the core
// proc and switches between the core proc of overlay 271 and the battle system, which plays a battle video

#include "types.h"
#include "app/battle_recorder/battle_recorder.h"
#include "app/battle_recorder/battle_recorder_core.h"
#include "app/battle_recorder/battle_recorder_tool.h"
#include "battle/battle_proc.h"
#include "constants/sound.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "gfl/task/task_gf_overlay.h"
#include "gfl/task/task_proc_system.h"
#include "gfl/text/text_string_buffer.h"
#include "system/battle/battle_setup.h"
#include "system/game/game_data.h"
#include "system/save_data/save_data_save_control.h"
#include "system/sound/sound_field_sound.h"
#include "system/sound/sound_system.h"
#include "tournament/battle_subway/battle_subway_script.h"

// The procs that br_main.c switches between, which index sBattleRecorderMainProcTable
enum {
    BATTLE_RECORDER_MAIN_PROCID_CORE,
    BATTLE_RECORDER_MAIN_PROCID_BATTLE,
};

// The steps of the Battle Recorder's proc
enum {
    BATTLE_RECORDER_MAIN_STATE_START,
    BATTLE_RECORDER_MAIN_STATE_RUN,
    BATTLE_RECORDER_MAIN_STATE_END,
};

// The steps of running a proc: pick the next one, start it, wait for it and free its parameter
enum {
    BATTLE_RECORDER_MAIN_SEQUENCE_SWITCH,
    BATTLE_RECORDER_MAIN_SEQUENCE_START,
    BATTLE_RECORDER_MAIN_SEQUENCE_WAIT,
    BATTLE_RECORDER_MAIN_SEQUENCE_FREE,
    BATTLE_RECORDER_MAIN_SEQUENCE_END,
};

// Makes a proc's parameter. preID is the proc that ran before it
typedef void *(*BattleRecorderMainCreateParamFunction)(HeapID heapId, void *work, u32 preID);
// Reads the results from a proc's parameter once it has ended and frees it
typedef void (*BattleRecorderMainFreeParamFunction)(void *param, void *work);

typedef struct {
    s32 overlayId;
    const GameProcFunctions *procFuncs;
    BattleRecorderMainCreateParamFunction createParam;
    BattleRecorderMainFreeParamFunction freeParam;
} BattleRecorderMainProcData;

// Runs one proc at a time, the next one being the one that the last freeParam asked for
typedef struct {
    GameProcManager *procMgr;
    u32 seq;
    void *p_proc_param;
    u32 unk0c;
    u16 heapId;
    void *work;
    const BattleRecorderMainProcData *tbl;
    u32 preProcID;
    u32 nextProcID;
    u32 procID;
} BattleRecorderMainProcSystem;

typedef struct {
    BattleRecorderMainProcSystem procSystem;
    BattleRecorderData data;
    BattleRecorderParam *param;
} BattleRecorderMainWork;

static BOOL BattleRecorderMain_ProcInit(GameProc *proc, u32 *state, void *param, void *work);
static BOOL BattleRecorderMain_ProcExit(GameProc *proc, u32 *state, void *param, void *work);
static BOOL BattleRecorderMain_ProcMain(GameProc *proc, u32 *state, void *param, void *work);
static void BattleRecorderMainProcSystem_Init(BattleRecorderMainProcSystem *p_wk, const BattleRecorderMainProcData *tbl,
                                              void *work, HeapID heapId);
static BOOL BattleRecorderMainProcSystem_Main(BattleRecorderMainProcSystem *p_wk);
static void BattleRecorderMainProcSystem_Exit(BattleRecorderMainProcSystem *p_wk);
static void BattleRecorderMainProcSystem_SetNext(BattleRecorderMainProcSystem *p_wk, u32 procID);
static void *BattleRecorderMain_CoreCreateParam(HeapID heapId, void *work, u32 preID);
static void BattleRecorderMain_CoreFreeParam(void *param, void *work);
static void *BattleRecorderMain_BattleCreateParam(HeapID heapId, void *work, u32 preID);
static void BattleRecorderMain_BattleFreeParam(void *param, void *work);
static void BattleRecorderMain_CheckBgm(u16 *bgm, u16 *winBgm);

const GameProcFunctions BR_MAIN_PROC_FUNCTIONS = {
    BattleRecorderMain_ProcInit,
    BattleRecorderMain_ProcMain,
    BattleRecorderMain_ProcExit,
};

static const BattleRecorderMainProcData sBattleRecorderMainProcTable[] = {
    [BATTLE_RECORDER_MAIN_PROCID_CORE] = { OVERLAY_ID(271), &BATTLE_RECORDER_CORE_PROC_FUNCTIONS,
                                           BattleRecorderMain_CoreCreateParam, BattleRecorderMain_CoreFreeParam },
    [BATTLE_RECORDER_MAIN_PROCID_BATTLE] = { OVERLAY_ID(167), &BATTLE_PROC_FUNCTIONS,
                                             BattleRecorderMain_BattleCreateParam, BattleRecorderMain_BattleFreeParam },
};

static BOOL BattleRecorderMain_ProcInit(GameProc *proc, u32 *state, void *param, void *work) {
    BattleRecorderMainWork *wk;

    GFL_HeapCreateChild(HEAPID_USER, HEAPID_BATTLE_RECORDER_SYS, 0x12000);
    wk = GFL_ProcInitSubsystem(proc, sizeof(BattleRecorderMainWork), HEAPID_BATTLE_RECORDER_SYS);
    MI_CpuFill8(wk, 0, sizeof(BattleRecorderMainWork));
    wk->param = param;
    BattleRec_Init(HEAPID_BATTLE_RECORDER_SYS);
    BattleRecorderMainProcSystem_Init(&wk->procSystem, sBattleRecorderMainProcTable, wk, HEAPID_BATTLE_RECORDER_SYS);
    BattleRecorderMainProcSystem_SetNext(&wk->procSystem, BATTLE_RECORDER_MAIN_PROCID_CORE);
    return TRUE;
}

static BOOL BattleRecorderMain_ProcExit(GameProc *proc, u32 *state, void *param, void *work) {
    BattleRecorderMainWork *wk = work;
    int i;

    if (wk->data.recordInfo.isInit) {
        for (i = 0; i < BATTLE_RECORDER_RECORD_NUMBER; i++) {
            if (wk->data.recordInfo.name[i] != NULL) {
                GFL_StrBufFree(wk->data.recordInfo.name[i]);
            }
        }
    }
    BattleRecorderMainProcSystem_Exit(&wk->procSystem);
    freeVSPlayerBlkClearPtr();
    GFL_ProcReleaseSubsystem(proc);
    GFL_HeapDelete(HEAPID_BATTLE_RECORDER_SYS);
    return TRUE;
}

static BOOL BattleRecorderMain_ProcMain(GameProc *proc, u32 *state, void *param, void *work) {
    BattleRecorderMainWork *wk = work;

    switch (*state) {
    case BATTLE_RECORDER_MAIN_STATE_START:
        *state = BATTLE_RECORDER_MAIN_STATE_RUN;
        break;
    case BATTLE_RECORDER_MAIN_STATE_RUN:
        if (BattleRecorderMainProcSystem_Main(&wk->procSystem)) {
            *state = BATTLE_RECORDER_MAIN_STATE_END;
        }
        break;
    case BATTLE_RECORDER_MAIN_STATE_END:
        return TRUE;
    }
    return FALSE;
}

static void BattleRecorderMainProcSystem_Init(BattleRecorderMainProcSystem *p_wk, const BattleRecorderMainProcData *tbl,
                                              void *work, HeapID heapId) {
    MI_CpuFill8(p_wk, 0, sizeof(BattleRecorderMainProcSystem));
    p_wk->procMgr = CreateGameProcManager(heapId);
    p_wk->work = work;
    p_wk->tbl = tbl;
    p_wk->heapId = heapId;
}

static BOOL BattleRecorderMainProcSystem_Main(BattleRecorderMainProcSystem *p_wk) {
    switch (p_wk->seq) {
    case BATTLE_RECORDER_MAIN_SEQUENCE_SWITCH:
        p_wk->preProcID = p_wk->procID;
        p_wk->procID = p_wk->nextProcID;
        p_wk->seq = BATTLE_RECORDER_MAIN_SEQUENCE_START;
        break;
    case BATTLE_RECORDER_MAIN_SEQUENCE_START:
        if (p_wk->tbl[p_wk->procID].createParam != NULL) {
            p_wk->p_proc_param = p_wk->tbl[p_wk->procID].createParam(p_wk->heapId, p_wk->work, p_wk->preProcID);
        } else {
            p_wk->p_proc_param = NULL;
        }
        QueueGameProc(p_wk->procMgr, p_wk->tbl[p_wk->procID].overlayId, p_wk->tbl[p_wk->procID].procFuncs,
                      p_wk->p_proc_param);
        p_wk->seq = BATTLE_RECORDER_MAIN_SEQUENCE_WAIT;
        break;
    case BATTLE_RECORDER_MAIN_SEQUENCE_WAIT:
        if (!GFL_ProcMgrUpdate(p_wk->procMgr)) {
            p_wk->seq = BATTLE_RECORDER_MAIN_SEQUENCE_FREE;
        }
        break;
    case BATTLE_RECORDER_MAIN_SEQUENCE_FREE:
        if (p_wk->tbl[p_wk->procID].freeParam != NULL) {
            p_wk->tbl[p_wk->procID].freeParam(p_wk->p_proc_param, p_wk->work);
            p_wk->p_proc_param = NULL;
        }
        if (p_wk->procID != p_wk->nextProcID) {
            p_wk->seq = BATTLE_RECORDER_MAIN_SEQUENCE_SWITCH;
        } else {
            p_wk->seq = BATTLE_RECORDER_MAIN_SEQUENCE_END;
        }
        break;
    case BATTLE_RECORDER_MAIN_SEQUENCE_END:
        return TRUE;
    }
    return FALSE;
}

static void BattleRecorderMainProcSystem_Exit(BattleRecorderMainProcSystem *p_wk) {
    GFL_ASSERT(p_wk->p_proc_param == NULL);
    FreeGameProcManager(p_wk->procMgr);
    MI_CpuFill8(p_wk, 0, sizeof(BattleRecorderMainProcSystem));
}

static void BattleRecorderMainProcSystem_SetNext(BattleRecorderMainProcSystem *p_wk, u32 procID) {
    p_wk->nextProcID = procID;
}

static void *BattleRecorderMain_CoreCreateParam(HeapID heapId, void *work, u32 preID) {
    BattleRecorderMainWork *wk = work;
    BattleRecorderCoreParam *param = GFL_HeapAllocate(heapId, sizeof(BattleRecorderCoreParam), FALSE, "br_main.c", 487);

    MI_CpuFill8(param, 0, sizeof(BattleRecorderCoreParam));
    param->mainParam = wk->param;
    param->data = &wk->data;
    if (preID == BATTLE_RECORDER_MAIN_PROCID_BATTLE) {
        param->mode = BATTLE_RECORDER_CORE_MODE_RETURN;
    } else {
        param->mode = BATTLE_RECORDER_CORE_MODE_INIT;
    }
    return param;
}

static void BattleRecorderMain_CoreFreeParam(void *param, void *work) {
    BattleRecorderCoreParam *coreParam = param;

    switch (coreParam->result) {
    case BATTLE_RECORDER_CORE_RESULT_EXIT:
        break;
    case BATTLE_RECORDER_CORE_RESULT_PLAY_VIDEO:
        BattleRecorderMainProcSystem_SetNext(work, BATTLE_RECORDER_MAIN_PROCID_BATTLE);
        break;
    }
    GFL_HeapFree(coreParam);
}

static void *BattleRecorderMain_BattleCreateParam(HeapID heapId, void *work, u32 preID) {
    BattleRecorderMainWork *wk = work;
    BtlSetup *setup = BtlSetup_Create(heapId);

    BtlSetup_InitForRecord(setup, wk->param->gameData, heapId);
    BattleRec_LoadToolOverlay();
    BattleRecTool_LoadSetup(setup, BATTLE_REC_TOOL_SOURCE_VIDEO, heapId);
    BattleRec_UnloadToolOverlay();
    GFL_SndBGMSetPaused(TRUE);
    GFL_SndBGMPush();
    BattleRecorderMain_CheckBgm(&setup->fieldSituation.bgm, &setup->fieldSituation.winBgm);
    GFL_SndBGMPlay(setup->fieldSituation.bgm, 0xffff);
    return setup;
}

static void BattleRecorderMain_BattleFreeParam(void *param, void *work) {
    BtlSetup *setup = param;
    BattleRecorderMainWork *wk = work;
    FieldSound *fieldSound = GameData_GetFieldSoundSystem(wk->param->gameData);

    GFL_SndBGMPop();
    GFL_SndBGMSetPaused(FALSE);
    GFL_SndBGMFadeIn(30);
    if (wk->param->mode == BATTLE_RECORDER_MODE_BROWSE) {
        FieldSnd_SetPlayerVolumeFade(fieldSound, 64, 0);
    }
    wk->data.recReadComplete = setup->recReadComplete;
    GFL_HeapFree(setup->playerInfo[0]);
    BtlSetup_FreeForRecord(setup);
    BtlSetup_Free(setup);
    BattleRecorderMainProcSystem_SetNext(work, BATTLE_RECORDER_MAIN_PROCID_CORE);
}

// A battle video plays with the music of a link battle: any other battle music becomes the Wi-Fi trainer battle's,
// and any other victory music the second one
static void BattleRecorderMain_CheckBgm(u16 *bgm, u16 *winBgm) {
    u16 win = *winBgm;

    switch (*bgm) {
    case SEQ_BGM_VS_SUBWAY_TRAINER:
    case SEQ_BGM_VS_CHAMP:
    case SEQ_BGM_VS_WCS:
    case SEQ_BGM_VS_TRAINER_WIFI:
        break;
    case SEQ_BGM_VS_TRAINER_M:
    case SEQ_BGM_VS_TRAINER_S:
    default:
        *bgm = SEQ_BGM_VS_TRAINER_WIFI;
        break;
    }
    if (win != SEQ_BGM_WIN2 && win != SEQ_BGM_WIN5) {
        *winBgm = SEQ_BGM_WIN2;
    }
}
