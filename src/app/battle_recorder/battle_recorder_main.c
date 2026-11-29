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
    GameProcManager *procManager;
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
static void BattleRecorderMainProcSystem_Init(BattleRecorderMainProcSystem *p_work,
                                              const BattleRecorderMainProcData *tbl, void *work, HeapID heapId);
static BOOL BattleRecorderMainProcSystem_Main(BattleRecorderMainProcSystem *p_work);
static void BattleRecorderMainProcSystem_Exit(BattleRecorderMainProcSystem *p_work);
static void BattleRecorderMainProcSystem_SetNext(BattleRecorderMainProcSystem *p_work, u32 procID);
static void *BattleRecorderMain_CoreCreateParam(HeapID heapId, void *work, u32 preID);
static void BattleRecorderMain_CoreFreeParam(void *param, void *work);
static void *BattleRecorderMain_BattleCreateParam(HeapID heapId, void *work, u32 preID);
static void BattleRecorderMain_BattleFreeParam(void *param, void *work);
static void BattleRecorderMain_CheckBgm(u16 *bgm, u16 *windowBgm);

const GameProcFunctions BATTLE_RECORDER_MAIN_PROC_FUNCTIONS = {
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

static BOOL BattleRecorderMain_ProcInit(GameProc *proc, u32 *state, void *param, void *data) {
    BattleRecorderMainWork *work;

    GFL_HeapCreateChild(HEAPID_USER, HEAPID_BATTLE_RECORDER_SYSTEM, 0x12000);
    work = GFL_ProcInitSubsystem(proc, sizeof(BattleRecorderMainWork), HEAPID_BATTLE_RECORDER_SYSTEM);
    MI_CpuFill8(work, 0, sizeof(BattleRecorderMainWork));
    work->param = param;
    BattleRecord_Init(HEAPID_BATTLE_RECORDER_SYSTEM);
    BattleRecorderMainProcSystem_Init(&work->procSystem, sBattleRecorderMainProcTable, work,
                                      HEAPID_BATTLE_RECORDER_SYSTEM);
    BattleRecorderMainProcSystem_SetNext(&work->procSystem, BATTLE_RECORDER_MAIN_PROCID_CORE);
    return TRUE;
}

static BOOL BattleRecorderMain_ProcExit(GameProc *proc, u32 *state, void *param, void *data) {
    BattleRecorderMainWork *work = data;
    int i;

    if (work->data.recordInfo.isInit) {
        for (i = 0; i < BATTLE_RECORDER_RECORD_NUMBER; i++) {
            if (work->data.recordInfo.name[i] != NULL) {
                GFL_StringBufFree(work->data.recordInfo.name[i]);
            }
        }
    }
    BattleRecorderMainProcSystem_Exit(&work->procSystem);
    freeVSPlayerBlkClearPtr();
    GFL_ProcReleaseSubsystem(proc);
    GFL_HeapDelete(HEAPID_BATTLE_RECORDER_SYSTEM);
    return TRUE;
}

static BOOL BattleRecorderMain_ProcMain(GameProc *proc, u32 *state, void *param, void *data) {
    BattleRecorderMainWork *work = data;

    switch (*state) {
    case BATTLE_RECORDER_MAIN_STATE_START:
        *state = BATTLE_RECORDER_MAIN_STATE_RUN;
        break;
    case BATTLE_RECORDER_MAIN_STATE_RUN:
        if (BattleRecorderMainProcSystem_Main(&work->procSystem)) {
            *state = BATTLE_RECORDER_MAIN_STATE_END;
        }
        break;
    case BATTLE_RECORDER_MAIN_STATE_END:
        return TRUE;
    }
    return FALSE;
}

static void BattleRecorderMainProcSystem_Init(BattleRecorderMainProcSystem *p_work,
                                              const BattleRecorderMainProcData *tbl, void *data, HeapID heapId) {
    MI_CpuFill8(p_work, 0, sizeof(BattleRecorderMainProcSystem));
    p_work->procManager = CreateGameProcManager(heapId);
    p_work->work = data;
    p_work->tbl = tbl;
    p_work->heapId = heapId;
}

static BOOL BattleRecorderMainProcSystem_Main(BattleRecorderMainProcSystem *p_work) {
    switch (p_work->seq) {
    case BATTLE_RECORDER_MAIN_SEQUENCE_SWITCH:
        p_work->preProcID = p_work->procID;
        p_work->procID = p_work->nextProcID;
        p_work->seq = BATTLE_RECORDER_MAIN_SEQUENCE_START;
        break;
    case BATTLE_RECORDER_MAIN_SEQUENCE_START:
        if (p_work->tbl[p_work->procID].createParam != NULL) {
            p_work->p_proc_param =
                p_work->tbl[p_work->procID].createParam(p_work->heapId, p_work->work, p_work->preProcID);
        } else {
            p_work->p_proc_param = NULL;
        }
        QueueGameProc(p_work->procManager, p_work->tbl[p_work->procID].overlayId, p_work->tbl[p_work->procID].procFuncs,
                      p_work->p_proc_param);
        p_work->seq = BATTLE_RECORDER_MAIN_SEQUENCE_WAIT;
        break;
    case BATTLE_RECORDER_MAIN_SEQUENCE_WAIT:
        if (!GFL_ProcManagerUpdate(p_work->procManager)) {
            p_work->seq = BATTLE_RECORDER_MAIN_SEQUENCE_FREE;
        }
        break;
    case BATTLE_RECORDER_MAIN_SEQUENCE_FREE:
        if (p_work->tbl[p_work->procID].freeParam != NULL) {
            p_work->tbl[p_work->procID].freeParam(p_work->p_proc_param, p_work->work);
            p_work->p_proc_param = NULL;
        }
        if (p_work->procID != p_work->nextProcID) {
            p_work->seq = BATTLE_RECORDER_MAIN_SEQUENCE_SWITCH;
        } else {
            p_work->seq = BATTLE_RECORDER_MAIN_SEQUENCE_END;
        }
        break;
    case BATTLE_RECORDER_MAIN_SEQUENCE_END:
        return TRUE;
    }
    return FALSE;
}

static void BattleRecorderMainProcSystem_Exit(BattleRecorderMainProcSystem *p_work) {
    // GFL_ASSERT written out: the game prints the names this code had before, for p_work (p_wk)
    if (!(p_work->p_proc_param == NULL)) {
        GFL_DebugAssertFail("", 0, "p_wk->p_proc_param == NULL");
    }
    FreeGameProcManager(p_work->procManager);
    MI_CpuFill8(p_work, 0, sizeof(BattleRecorderMainProcSystem));
}

static void BattleRecorderMainProcSystem_SetNext(BattleRecorderMainProcSystem *p_work, u32 procID) {
    p_work->nextProcID = procID;
}

static void *BattleRecorderMain_CoreCreateParam(HeapID heapId, void *data, u32 preID) {
    BattleRecorderMainWork *work = data;
    BattleRecorderCoreParam *param = GFL_HeapAllocate(heapId, sizeof(BattleRecorderCoreParam), FALSE, "br_main.c", 487);

    MI_CpuFill8(param, 0, sizeof(BattleRecorderCoreParam));
    param->mainParam = work->param;
    param->data = &work->data;
    if (preID == BATTLE_RECORDER_MAIN_PROCID_BATTLE) {
        param->mode = BATTLE_RECORDER_CORE_MODE_RETURN;
    } else {
        param->mode = BATTLE_RECORDER_CORE_MODE_INIT;
    }
    return param;
}

static void BattleRecorderMain_CoreFreeParam(void *param, void *data) {
    BattleRecorderCoreParam *coreParam = param;

    switch (coreParam->result) {
    case BATTLE_RECORDER_CORE_RESULT_EXIT:
        break;
    case BATTLE_RECORDER_CORE_RESULT_PLAY_VIDEO:
        BattleRecorderMainProcSystem_SetNext(data, BATTLE_RECORDER_MAIN_PROCID_BATTLE);
        break;
    }
    GFL_HeapFree(coreParam);
}

static void *BattleRecorderMain_BattleCreateParam(HeapID heapId, void *data, u32 preID) {
    BattleRecorderMainWork *work = data;
    BattleSetup *setup = BattleSetup_Create(heapId);

    BattleSetup_InitForRecord(setup, work->param->gameData, heapId);
    BattleRecord_LoadToolOverlay();
    BattleRecordTool_LoadSetup(setup, BATTLE_RECORD_TOOL_SOURCE_VIDEO, heapId);
    BattleRecord_UnloadToolOverlay();
    GFL_SoundBGMSetPaused(TRUE);
    GFL_SoundBGMPush();
    BattleRecorderMain_CheckBgm(&setup->fieldSituation.bgm, &setup->fieldSituation.windowBgm);
    GFL_SoundBGMPlay(setup->fieldSituation.bgm, 0xffff);
    return setup;
}

static void BattleRecorderMain_BattleFreeParam(void *param, void *data) {
    BattleSetup *setup = param;
    BattleRecorderMainWork *work = data;
    FieldSound *fieldSound = GameData_GetFieldSoundSystem(work->param->gameData);

    GFL_SoundBGMPop();
    GFL_SoundBGMSetPaused(FALSE);
    GFL_SoundBGMFadeIn(30);
    if (work->param->mode == BATTLE_RECORDER_MODE_BROWSE) {
        FieldSound_SetPlayerVolumeFade(fieldSound, 64, 0);
    }
    work->data.recordReadComplete = setup->recordReadComplete;
    GFL_HeapFree(setup->playerInfo[0]);
    BattleSetup_FreeForRecord(setup);
    BattleSetup_Free(setup);
    BattleRecorderMainProcSystem_SetNext(data, BATTLE_RECORDER_MAIN_PROCID_CORE);
}

// A battle video plays with the music of a link battle: any other battle music becomes the Wi-Fi trainer battle's,
// and any other victory music the second one
static void BattleRecorderMain_CheckBgm(u16 *bgm, u16 *windowBgm) {
    u16 win = *windowBgm;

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
        *windowBgm = SEQ_BGM_WIN2;
    }
}
