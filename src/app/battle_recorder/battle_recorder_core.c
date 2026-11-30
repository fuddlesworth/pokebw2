// The Battle Recorder's core proc, which sets up the systems its screens share and runs the screens. The name is a
// guess: the ROM gives none, and br_main.c is overlay 272's proc, which runs this one

#include "types.h"
#include "app/battle_recorder/battle_recorder_battle_video_rank_proc.h"
#include "app/battle_recorder/battle_recorder_button_data.h"
#include "app/battle_recorder/battle_recorder_core.h"
#include "app/battle_recorder/battle_recorder_start_proc.h"
#include "field/event/event_one_time_gifts.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/graphics/graphics_fade.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/task/task_gf_overlay.h"
#include "gfl/text/text_string_buffer.h"
#include "system/battle/battle_record.h"
#include "system/game/game_data.h"
#include "system/game/game_record.h"
#include "system/join_avenue/join_avenue_data.h"
#include "system/save_data/save_data_musical.h"
#include "system/save_data/save_data_save_control.h"
#include "system/sound/sound_field_sound.h"
#include "system/sound/sound_system.h"

typedef struct {
    BattleRecorderGraphic *graphic;
    BattleRecorderResource *res;
    BattleRecorderProcSystem *procSystem;
    BattleRecorderFade *fade;
    BattleRecorderSidebar *sidebar;
    BattleRecorderNet *net;
    BattleRecorderCoreParam *param;
} BattleRecorderCoreWork;

static BOOL BattleRecorderCore_ProcInit(GameProc *proc, u32 *state, void *param, void *work);
static BOOL BattleRecorderCore_ProcExit(GameProc *proc, u32 *state, void *param, void *work);
static BOOL BattleRecorderCore_ProcMain(GameProc *proc, u32 *state, void *param, void *work);
static void BattleRecorderCore_StartBefore(void *param, void *work, const void *preParam, u32 preID);
static void BattleRecorderCore_StartAfter(void *param, void *work);
static void BattleRecorderCore_MenuBefore(void *param, void *work, const void *preParam, u32 preID);
static void BattleRecorderCore_MenuAfter(void *param, void *work);
static void BattleRecorderCore_RecordBefore(void *param, void *work, const void *preParam, u32 preID);
static void BattleRecorderCore_RecordAfter(void *param, void *work);
static void BattleRecorderCore_BattleSubwayBefore(void *param, void *work, const void *preParam, u32 preID);
static void BattleRecorderCore_BattleSubwayAfter(void *param, void *work);
static void BattleRecorderCore_RndMatchBefore(void *param, void *work, const void *preParam, u32 preID);
static void BattleRecorderCore_RndMatchAfter(void *param, void *work);
static void BattleRecorderCore_BattleVideoRankBefore(void *param, void *work, const void *preParam, u32 preID);
static void BattleRecorderCore_BattleVideoRankAfter(void *param, void *work);
static void BattleRecorderCore_BattleVideoSearchBefore(void *param, void *work, const void *preParam, u32 preID);
static void BattleRecorderCore_BattleVideoSearchAfter(void *param, void *work);
static void BattleRecorderCore_CodeInputBefore(void *param, void *work, const void *preParam, u32 preID);
static void BattleRecorderCore_CodeInputAfter(void *param, void *work);
static void BattleRecorderCore_BattleVideoSendBefore(void *param, void *work, const void *preParam, u32 preID);
static void BattleRecorderCore_BattleVideoSendAfter(void *param, void *work);
static void BattleRecorderCore_BattleVideoDeleteBefore(void *param, void *work, const void *preParam, u32 preID);
static void BattleRecorderCore_BattleVideoDeleteAfter(void *param, void *work);
static void BattleRecorderCore_BattleVideoSaveBefore(void *param, void *work, const void *preParam, u32 preID);
static void BattleRecorderCore_BattleVideoSaveAfter(void *param, void *work);
static void BattleRecorderCore_MusicalLookBefore(void *param, void *work, const void *preParam, u32 preID);
static void BattleRecorderCore_MusicalLookAfter(void *param, void *work);
static void BattleRecorderCore_MusicalSendBefore(void *param, void *work, const void *preParam, u32 preID);
static void BattleRecorderCore_MusicalSendAfter(void *param, void *work);
static void BattleRecorderCore_LoadRecordInfo(BattleRecorderRecordInfo *info, BOOL keepLoaded, GameData *gameData,
                                              HeapID heapId);

const GameProcFunctions BATTLE_RECORDER_CORE_PROC_FUNCTIONS = {
    BattleRecorderCore_ProcInit,
    BattleRecorderCore_ProcMain,
    BattleRecorderCore_ProcExit,
};

// clang-format off
static const BattleRecorderProcData sBattleRecorderProcTable[BATTLE_RECORDER_PROCID_COUNT] = {
    [BATTLE_RECORDER_PROCID_START] = { &BATTLE_RECORDER_START_PROC_FUNCTIONS, sizeof(BattleRecorderStartProcParam), OVERLAY_ID(268), BattleRecorderCore_StartBefore,
                          BattleRecorderCore_StartAfter },
    [BATTLE_RECORDER_PROCID_MENU] = { &BATTLE_RECORDER_MENU_PROC_FUNCTIONS, sizeof(BattleRecorderMenuProcParam), OVERLAY_ID(268), BattleRecorderCore_MenuBefore,
                         BattleRecorderCore_MenuAfter },
    [BATTLE_RECORDER_PROCID_RECORD] = { &BATTLE_RECORDER_RECORD_PROC_FUNCTIONS, sizeof(BattleRecorderRecordProcParam), OVERLAY_ID(268), BattleRecorderCore_RecordBefore,
                           BattleRecorderCore_RecordAfter },
    [BATTLE_RECORDER_PROCID_BATTLE_SUBWAY] = { &BATTLE_RECORDER_BATTLE_SUBWAY_PROC_FUNCTIONS, sizeof(BattleRecorderBattleSubwayProcParam), OVERLAY_ID(268),
                              BattleRecorderCore_BattleSubwayBefore, BattleRecorderCore_BattleSubwayAfter },
    [BATTLE_RECORDER_PROCID_RANDOM_MATCH] = { &BATTLE_RECORDER_RANDOM_MATCH_PROC_FUNCTIONS, sizeof(BattleRecorderRndMatchProcParam), OVERLAY_ID(268), BattleRecorderCore_RndMatchBefore,
                             BattleRecorderCore_RndMatchAfter },
    [BATTLE_RECORDER_PROCID_BATTLE_VIDEO_RANK] = { &BATTLE_RECORDER_BATTLE_VIDEO_RANK_PROC_FUNCTIONS, sizeof(BattleRecorderBattleVideoRankProcParam), OVERLAY_ID(268), BattleRecorderCore_BattleVideoRankBefore,
                            BattleRecorderCore_BattleVideoRankAfter },
    [BATTLE_RECORDER_PROCID_BATTLE_VIDEO_SEARCH] = { &BATTLE_RECORDER_BATTLE_VIDEO_SEARCH_PROC_FUNCTIONS, sizeof(BattleRecorderBattleVideoSearchProcParam), OVERLAY_ID(268), BattleRecorderCore_BattleVideoSearchBefore,
                              BattleRecorderCore_BattleVideoSearchAfter },
    [BATTLE_RECORDER_PROCID_CODE_INPUT] = { &BATTLE_RECORDER_CODE_INPUT_PROC_FUNCTIONS, sizeof(BattleRecorderCodeInputProcParam), OVERLAY_ID(268), BattleRecorderCore_CodeInputBefore,
                           BattleRecorderCore_CodeInputAfter },
    [BATTLE_RECORDER_PROCID_BATTLE_VIDEO_SEND] = { &BATTLE_RECORDER_BATTLE_VIDEO_SEND_PROC_FUNCTIONS, sizeof(BattleRecorderBattleVideoSendProcParam), OVERLAY_ID(268), BattleRecorderCore_BattleVideoSendBefore,
                            BattleRecorderCore_BattleVideoSendAfter },
    [BATTLE_RECORDER_PROCID_BATTLE_VIDEO_DELETE] = { &BATTLE_RECORDER_BATTLE_VIDEO_DELETE_PROC_FUNCTIONS, sizeof(BattleRecorderBattleVideoDeleteProcParam), OVERLAY_ID(268), BattleRecorderCore_BattleVideoDeleteBefore,
                              BattleRecorderCore_BattleVideoDeleteAfter },
    [BATTLE_RECORDER_PROCID_BATTLE_VIDEO_SAVE] = { &BATTLE_RECORDER_BATTLE_VIDEO_SAVE_PROC_FUNCTIONS, sizeof(BattleRecorderBattleVideoSaveProcParam), OVERLAY_ID(268), BattleRecorderCore_BattleVideoSaveBefore,
                            BattleRecorderCore_BattleVideoSaveAfter },
    [BATTLE_RECORDER_PROCID_MUSICAL_LOOK] = { &BATTLE_RECORDER_MUSICAL_LOOK_PROC_FUNCTIONS, sizeof(BattleRecorderMusicalLookProcParam), OVERLAY_ID(270),
                                 BattleRecorderCore_MusicalLookBefore, BattleRecorderCore_MusicalLookAfter },
    [BATTLE_RECORDER_PROCID_MUSICAL_SEND] = { &BATTLE_RECORDER_MUSICAL_SEND_PROC_FUNCTIONS, sizeof(BattleRecorderMusicalSendProcParam), OVERLAY_ID(269),
                                 BattleRecorderCore_MusicalSendBefore, BattleRecorderCore_MusicalSendAfter },
};

// clang-format on

static BOOL BattleRecorderCore_ProcInit(GameProc *proc, u32 *state, void *param, void *data) {
    BattleRecorderCoreParam *coreParam = param;
    BattleRecorderCoreWork *work;
    u8 color;

    GFL_HeapCreateChild(HEAPID_USER, HEAPID_BATTLE_RECORDER, 0x90000);
    work = GFL_ProcInitSubsystem(proc, sizeof(BattleRecorderCoreWork), HEAPID_BATTLE_RECORDER);
    MI_CpuFill8(work, 0, sizeof(BattleRecorderCoreWork));
    work->param = coreParam;
    coreParam->mainParam->result = BATTLE_RECORDER_RESULT_EXIT;

    work->graphic = BattleRecorderGraphic_Init(work->param->mainParam->mode == BATTLE_RECORDER_MODE_GLOBAL_MUSICAL, 1,
                                               HEAPID_BATTLE_RECORDER);
    color = TrainerCard_GetBattleRecorderColor(getTrainerCardDataBlkAddress(work->param->mainParam->gameData));
    work->res = BattleRecorderResource_Init(color, work->param->mainParam->mode == BATTLE_RECORDER_MODE_BROWSE,
                                            HEAPID_BATTLE_RECORDER);
    BattleRecorderResource_LoadBG(work->res, BATTLE_RECORDER_RESOURCE_BG_COMMON_M, HEAPID_BATTLE_RECORDER);
    BattleRecorderResource_LoadBG(work->res, BATTLE_RECORDER_RESOURCE_BG_COMMON_S, HEAPID_BATTLE_RECORDER);
    work->procSystem = BattleRecorderProcSystem_Init(BATTLE_RECORDER_PROCID_START, sBattleRecorderProcTable,
                                                     BATTLE_RECORDER_PROCID_COUNT, work,
                                                     &work->param->data->procRecovery, HEAPID_BATTLE_RECORDER);
    work->fade = BattleRecorderFade_Init(HEAPID_BATTLE_RECORDER);
    BattleRecorderFade_LoadPltt(work->fade);
    BattleRecorderFade_SetColor(work->fade, BattleRecorderResource_GetFadeColor(work->res));
    if (work->param->mode == BATTLE_RECORDER_CORE_MODE_INIT) {
        BattleRecorderFade_FillColor(work->fade, BATTLE_RECORDER_FADE_DISPLAY_BOTH);
    }
    work->sidebar = BattleRecorderSidebar_Init(BattleRecorderGraphic_GetCellActorUnit(work->graphic), work->fade,
                                               work->res, HEAPID_BATTLE_RECORDER);
    BattleRecorderCore_LoadRecordInfo(&work->param->data->recordInfo, TRUE, work->param->mainParam->gameData,
                                      HEAPID_BATTLE_RECORDER);

    if (work->param->mainParam->mode != BATTLE_RECORDER_MODE_BROWSE) {
        work->net = BattleRecorderNet_Init(work->param->mainParam->gameData, work->param->mainParam->loginBuffer,
                                           HEAPID_BATTLE_RECORDER);
    } else {
        GFL_OvlLoad(OVERLAY_ID(201));
    }
    if (GFL_NetIsInitialized()) {
        GFL_NetSetIconScreen(FALSE, HEAPID_BATTLE_RECORDER);
    }

    if (work->param->mainParam->mode == BATTLE_RECORDER_MODE_BROWSE) {
        if (work->param->mode != BATTLE_RECORDER_CORE_MODE_RETURN) {
            FieldSound_SetPlayerVolumeFade(GameData_GetFieldSoundSystem(work->param->mainParam->gameData), 64, 0);
        }
    } else {
        GFL_SoundBGMPlay(0x484, 0xffff);
    }

    if (work->param->mode == BATTLE_RECORDER_CORE_MODE_RETURN) {
        BattleRecorderSidebar_SetEndPosition(work->sidebar);
        BattleRecorderSidebar_StartBound(work->sidebar);
        BattleRecorderFade_SetAlpha(work->fade, BATTLE_RECORDER_FADE_DISPLAY_BOTH, 0);
    }
    if (work->param->mainParam->mode == BATTLE_RECORDER_MODE_GLOBAL_BATTLE_VIDEO &&
        work->param->mode == BATTLE_RECORDER_CORE_MODE_INIT) {
        JoinAvenue_RecordActivity(0x13);
    }
    return TRUE;
}

static BOOL BattleRecorderCore_ProcExit(GameProc *proc, u32 *state, void *param, void *data) {
    BattleRecorderCoreWork *work = data;

    if (work->param->mainParam->mode == BATTLE_RECORDER_MODE_BROWSE) {
        FieldSound_SetPlayerVolumeFade(GameData_GetFieldSoundSystem(work->param->mainParam->gameData), 127, 0);
    }

    if (work->net != NULL) {
        if (BattleRecorderNet_IsFailed(work->net)) {
            work->param->mainParam->result = BATTLE_RECORDER_RESULT_NETWORK_FAILED;
        }
        BattleRecorderNet_Exit(work->net);
        work->net = NULL;
    } else {
        GFL_OvlUnload(OVERLAY_ID(201));
    }

    BattleRecorderSidebar_Exit(work->sidebar, work->res);
    BattleRecorderFade_Exit(work->fade);
    BattleRecorderProcSystem_Exit(work->procSystem);
    if (work->param->mainParam->mode == BATTLE_RECORDER_MODE_BROWSE) {
        TrainerCardSave *trainerCard = getTrainerCardDataBlkAddress(work->param->mainParam->gameData);
        TrainerCard_SetBattleRecorderColor(trainerCard, BattleRecorderResource_GetColor(work->res));
    }
    BattleRecorderResource_UnloadBG(work->res, BATTLE_RECORDER_RESOURCE_BG_COMMON_M);
    BattleRecorderResource_UnloadBG(work->res, BATTLE_RECORDER_RESOURCE_BG_COMMON_S);
    BattleRecorderResource_Exit(work->res);
    BattleRecorderGraphic_Exit(work->graphic);

    GFL_ProcReleaseSubsystem(proc);
    GFL_HeapDelete(HEAPID_BATTLE_RECORDER);
    return TRUE;
}

enum {
    STEP_START,
    STEP_FADE_IN,
    STEP_WAIT_FADE_IN,
    STEP_RUN,
    STEP_FADE_OUT,
    STEP_WAIT_FADE_OUT,
    STEP_END,
};

static BOOL BattleRecorderCore_ProcMain(GameProc *proc, u32 *state, void *param, void *data) {
    BattleRecorderCoreWork *work = data;

    switch (*state) {
    case STEP_START:
        *state = STEP_FADE_IN;
        break;
    case STEP_FADE_IN:
        GFL_FadeSet(FADE_ENGINE_A_BLACK | FADE_ENGINE_B_BLACK, 16, 0, 0);
        *state = STEP_WAIT_FADE_IN;
        break;
    case STEP_WAIT_FADE_IN:
        if (!GFL_FadeIsRunning()) {
            *state = STEP_RUN;
        }
        break;
    case STEP_RUN:
        BattleRecorderFade_Main(work->fade);
        BattleRecorderSidebar_Main(work->sidebar);
        BattleRecorderProcSystem_Main(work->procSystem);
        BattleRecorderGraphic_Main(work->graphic);
        if (work->net != NULL) {
            BattleRecorderNet_Main(work->net);
        }
        if (BattleRecorderProcSystem_IsEnd(work->procSystem)) {
            *state = STEP_FADE_OUT;
        }
        break;
    case STEP_FADE_OUT:
        GFL_FadeSet(FADE_ENGINE_A_BLACK | FADE_ENGINE_B_BLACK, 0, 16, 0);
        *state = STEP_WAIT_FADE_OUT;
        break;
    case STEP_WAIT_FADE_OUT:
        if (!GFL_FadeIsRunning()) {
            *state = STEP_END;
        }
        break;
    case STEP_END:
        return TRUE;
    }
    return FALSE;
}

static void BattleRecorderCore_StartBefore(void *param, void *data, const void *preParam, u32 preID) {
    BattleRecorderStartProcParam *p = param;
    BattleRecorderCoreWork *work = data;

    p->res = work->res;
    p->fade = work->fade;
    p->procSystem = work->procSystem;
    p->unit = BattleRecorderGraphic_GetCellActorUnit(work->graphic);
    p->sidebar = work->sidebar;
    if (preID == BATTLE_RECORDER_PROCID_MENU) {
        p->mode = BATTLE_RECORDER_START_MODE_CLOSE;
    } else if (work->param->mode == BATTLE_RECORDER_CORE_MODE_INIT) {
        p->mode = BATTLE_RECORDER_START_MODE_OPEN;
    } else {
        p->mode = BATTLE_RECORDER_START_MODE_RETURN;
    }
}

static void BattleRecorderCore_StartAfter(void *param, void *data) {
}

static void BattleRecorderCore_MenuBefore(void *param, void *data, const void *preParam, u32 preID) {
    BattleRecorderMenuProcParam *p = param;
    BattleRecorderCoreWork *work = data;

    p->fadeType = BATTLE_RECORDER_FADE_TYPE_ALPHA_BG012;
    p->result = &work->param->mainParam->result;
    p->buttonRecovery = &work->param->data->buttonRecovery;

    if (work->param->mode == BATTLE_RECORDER_CORE_MODE_RETURN) {
        switch (work->param->mainParam->mode) {
        case BATTLE_RECORDER_MODE_BROWSE:
            p->menuID = BATTLE_RECORDER_MENUID_BROWSE_RECORD;
            break;
        case BATTLE_RECORDER_MODE_GLOBAL_BATTLE_VIDEO:
            p->menuID = BATTLE_RECORDER_MENUID_GBV_LIST;
            break;
        case BATTLE_RECORDER_MODE_GLOBAL_MUSICAL:
            p->menuID = BATTLE_RECORDER_MENUID_MUSICAL_TOP;
            break;
        }
    } else {
        switch (preID) {
        case BATTLE_RECORDER_PROCID_RECORD: {
            const BattleRecorderRecordProcParam *recordParam = preParam;

            switch (recordParam->mode) {
            case BATTLE_RECORDER_RECORD_MODE_MINE:
                p->menuID = BATTLE_RECORDER_MENUID_BROWSE_RECORD;
                break;
            case BATTLE_RECORDER_RECORD_MODE_OTHER1:
            case BATTLE_RECORDER_RECORD_MODE_OTHER2:
            case BATTLE_RECORDER_RECORD_MODE_OTHER3:
                p->menuID = BATTLE_RECORDER_MENUID_BROWSE_OTHER;
                break;
            case BATTLE_RECORDER_RECORD_MODE_BROWSE:
                GFL_ASSERT(0);
                p->menuID = BATTLE_RECORDER_MENUID_GBV_LIST;
                break;
            case BATTLE_RECORDER_RECORD_MODE_CODE_INPUT:
                GFL_ASSERT(0);
                p->menuID = BATTLE_RECORDER_MENUID_GBV_LIST;
                break;
            }
            break;
        }
        case BATTLE_RECORDER_PROCID_BATTLE_VIDEO_RANK:
            p->menuID = BATTLE_RECORDER_MENUID_GBV_LIST;
            break;
        case BATTLE_RECORDER_PROCID_BATTLE_VIDEO_SEARCH:
        case BATTLE_RECORDER_PROCID_CODE_INPUT:
            p->menuID = BATTLE_RECORDER_MENUID_GBV_BROWSE;
            break;
        case BATTLE_RECORDER_PROCID_MUSICAL_SEND: {
            const BattleRecorderMusicalSendProcParam *musicalParam = preParam;

            if (!musicalParam->isSend) {
                p->fadeType = BATTLE_RECORDER_FADE_TYPE_MASTER_BRIGHT_AND_ALPHA;
            }
            p->menuID = BATTLE_RECORDER_MENUID_MUSICAL_TOP;
            break;
        }
        default:
            switch (work->param->mainParam->mode) {
            case BATTLE_RECORDER_MODE_BROWSE:
                p->menuID = BATTLE_RECORDER_MENUID_BROWSE_TOP;
                break;
            case BATTLE_RECORDER_MODE_GLOBAL_BATTLE_VIDEO:
                p->menuID = BATTLE_RECORDER_MENUID_GBV_TOP;
                break;
            case BATTLE_RECORDER_MODE_GLOBAL_MUSICAL:
                p->menuID = BATTLE_RECORDER_MENUID_MUSICAL_TOP;
                break;
            }
        }
    }

    p->res = work->res;
    p->fade = work->fade;
    p->procSystem = work->procSystem;
    p->unit = BattleRecorderGraphic_GetCellActorUnit(work->graphic);
    p->recordInfo = &work->param->data->recordInfo;
}

static void BattleRecorderCore_MenuAfter(void *param, void *data) {
    BattleRecorderMenuProcParam *p = param;
    BattleRecorderButtonRecovery *recovery = p->buttonRecovery;
    u16 last = recovery->stackNumber - 1;

    if (recovery->stack[last].menuID == BATTLE_RECORDER_MENUID_GBV_UPLOAD_CONFIRM) {
        recovery->stackNumber = recovery->stackNumber - 1;
    }
}

static void BattleRecorderCore_RecordBefore(void *param, void *data, const void *preParam, u32 preID) {
    BattleRecorderRecordProcParam *p = param;
    BattleRecorderCoreWork *work = data;
    u32 result;

    p->res = work->res;
    p->fade = work->fade;
    p->procSystem = work->procSystem;
    p->unit = BattleRecorderGraphic_GetCellActorUnit(work->graphic);
    p->net = work->net;
    p->gameData = work->param->mainParam->gameData;
    p->downloadedVideoNumberLowWord = &work->param->data->downloadedVideoNumberLowWord;
    p->isRecovery = FALSE;
    p->recordInfo = &work->param->data->recordInfo;
    p->recordReadComplete = &work->param->data->recordReadComplete;

    switch (preID) {
    case BATTLE_RECORDER_PROCID_MENU: {
        const BattleRecorderMenuProcParam *menuParam = preParam;
        GameData *gameData;

        p->mode = menuParam->nextMode;
        p->outline = NULL;
        work->param->data->recordMode = menuParam->nextMode;
        gameData = work->param->mainParam->gameData;
        BattleRecord_LoadToCurrent(GameData_GetSaveControl(gameData), HEAPID_BATTLE_RECORDER_SYSTEM, &result, p->mode);
        if (result == BATTLE_RECORD_LOAD_RESULT_VALID) {
            if (p->mode == BATTLE_RECORDER_RECORD_MODE_MINE) {
                GdsProfile_SetFromGameData(getVSPlayerAllocation(), gameData);
            }
        } else {
            GFL_ASSERT(0);
        }
        break;
    }
    case BATTLE_RECORDER_PROCID_BATTLE_VIDEO_RANK:
        p->mode = BATTLE_RECORDER_RECORD_MODE_BROWSE;
        p->outline = &work->param->data->outline;
        work->param->data->recordMode = BATTLE_RECORDER_RECORD_MODE_BROWSE;
        break;
    case BATTLE_RECORDER_PROCID_CODE_INPUT: {
        const BattleRecorderCodeInputProcParam *codeInputParam = preParam;

        p->mode = BATTLE_RECORDER_RECORD_MODE_CODE_INPUT;
        p->videoNumber = codeInputParam->videoNumber;
        p->outline = NULL;
        work->param->data->recordMode = BATTLE_RECORDER_RECORD_MODE_CODE_INPUT;
        break;
    }
    case BATTLE_RECORDER_PROCID_BATTLE_VIDEO_SAVE: {
        const BattleRecorderBattleVideoSaveProcParam *saveParam = preParam;

        p->mode = work->param->data->recordMode;
        p->outline = &work->param->data->outline;
        p->videoNumber = saveParam->videoNumber;
        p->isRecovery = TRUE;
        break;
    }
    case BATTLE_RECORDER_PROCID_START:
        break;
    case BATTLE_RECORDER_PROCID_RECOVERY:
        p->mode = work->param->data->recordMode;
        p->outline = &work->param->data->outline;
        p->isRecovery = TRUE;
        break;
    }
}

static void BattleRecorderCore_RecordAfter(void *param, void *data) {
    BattleRecorderRecordProcParam *p = param;
    BattleRecorderCoreWork *work = data;

    if (p->result == BATTLE_RECORDER_RECORD_RESULT_PLAY_VIDEO) {
        work->param->result = BATTLE_RECORDER_CORE_RESULT_PLAY_VIDEO;
    }
}

static void BattleRecorderCore_BattleSubwayBefore(void *param, void *data, const void *preParam, u32 preID) {
    BattleRecorderBattleSubwayProcParam *p = param;
    BattleRecorderCoreWork *work = data;
    SaveControl *save = GameData_GetSaveControl(work->param->mainParam->gameData);

    p->res = work->res;
    p->fade = work->fade;
    p->procSystem = work->procSystem;
    p->unit = BattleRecorderGraphic_GetCellActorUnit(work->graphic);
    p->score = SaveControl_GetBlockPtr(save, SAVE_BLOCK_BATTLE_SUBWAY_SCORE);
    p->gameData = work->param->mainParam->gameData;
}

static void BattleRecorderCore_BattleSubwayAfter(void *param, void *data) {
}

static void BattleRecorderCore_RndMatchBefore(void *param, void *data, const void *preParam, u32 preID) {
    BattleRecorderRndMatchProcParam *p = param;
    BattleRecorderCoreWork *work = data;
    SaveControl *save = GameData_GetSaveControl(work->param->mainParam->gameData);

    p->res = work->res;
    p->fade = work->fade;
    p->procSystem = work->procSystem;
    p->unit = BattleRecorderGraphic_GetCellActorUnit(work->graphic);
    p->gameData = work->param->mainParam->gameData;
    p->record = RecordSave_GetRndMatchData(getRecordBlkAddress(save));
}

static void BattleRecorderCore_RndMatchAfter(void *param, void *data) {
}

static void BattleRecorderCore_BattleVideoRankBefore(void *param, void *data, const void *preParam, u32 preID) {
    BattleRecorderBattleVideoRankProcParam *p = param;
    BattleRecorderCoreWork *work = data;

    p->outline = &work->param->data->outline;
    p->listPosition = &work->param->data->battleVideoRankListPosition;
    if (preID == BATTLE_RECORDER_PROCID_MENU) {
        const BattleRecorderMenuProcParam *menuParam = preParam;

        p->mode = menuParam->nextMode;
        work->param->data->battleVideoRankMode = menuParam->nextMode;
        MI_CpuFill8(p->listPosition, 0, sizeof(BattleRecorderListPosition));
    } else if (preID == BATTLE_RECORDER_PROCID_BATTLE_VIDEO_SEARCH) {
        const BattleRecorderBattleVideoSearchProcParam *searchParam = preParam;

        p->mode = BATTLE_RECORDER_BATTLE_VIDEO_RANK_MODE_SEARCH;
        p->search = searchParam->search;
        work->param->data->battleVideoRankMode = BATTLE_RECORDER_BATTLE_VIDEO_RANK_MODE_SEARCH;
        MI_CpuFill8(p->listPosition, 0, sizeof(BattleRecorderListPosition));
    } else if (preID == BATTLE_RECORDER_PROCID_RECORD) {
        p->mode = work->param->data->battleVideoRankMode;
        p->isReturn = TRUE;
    }
    p->res = work->res;
    p->fade = work->fade;
    p->procSystem = work->procSystem;
    p->unit = BattleRecorderGraphic_GetCellActorUnit(work->graphic);
    p->net = work->net;
}

static void BattleRecorderCore_BattleVideoRankAfter(void *param, void *data) {
}

static void BattleRecorderCore_BattleVideoSearchBefore(void *param, void *data, const void *preParam, u32 preID) {
    BattleRecorderBattleVideoSearchProcParam *p = param;
    BattleRecorderCoreWork *work = data;

    p->res = work->res;
    p->fade = work->fade;
    p->procSystem = work->procSystem;
    p->unit = BattleRecorderGraphic_GetCellActorUnit(work->graphic);
    p->gameData = work->param->mainParam->gameData;
}

static void BattleRecorderCore_BattleVideoSearchAfter(void *param, void *data) {
}

static void BattleRecorderCore_CodeInputBefore(void *param, void *data, const void *preParam, u32 preID) {
    BattleRecorderCodeInputProcParam *p = param;
    BattleRecorderCoreWork *work = data;

    p->res = work->res;
    p->fade = work->fade;
    p->procSystem = work->procSystem;
    p->unit = BattleRecorderGraphic_GetCellActorUnit(work->graphic);
}

static void BattleRecorderCore_CodeInputAfter(void *param, void *data) {
}

static void BattleRecorderCore_BattleVideoSendBefore(void *param, void *data, const void *preParam, u32 preID) {
    BattleRecorderBattleVideoSendProcParam *p = param;
    BattleRecorderCoreWork *work = data;

    p->res = work->res;
    p->fade = work->fade;
    p->procSystem = work->procSystem;
    p->unit = BattleRecorderGraphic_GetCellActorUnit(work->graphic);
    p->net = work->net;
    p->gameData = work->param->mainParam->gameData;
}

static void BattleRecorderCore_BattleVideoSendAfter(void *param, void *data) {
}

static void BattleRecorderCore_BattleVideoDeleteBefore(void *param, void *data, const void *preParam, u32 preID) {
    BattleRecorderBattleVideoDeleteProcParam *p = param;
    BattleRecorderCoreWork *work = data;

    if (preID == BATTLE_RECORDER_PROCID_MENU) {
        const BattleRecorderMenuProcParam *menuParam = preParam;

        p->mode = menuParam->nextMode;
        p->res = work->res;
        p->fade = work->fade;
        p->procSystem = work->procSystem;
        p->unit = BattleRecorderGraphic_GetCellActorUnit(work->graphic);
        p->gameData = work->param->mainParam->gameData;
        p->recordInfo = &work->param->data->recordInfo;
    } else {
        GFL_ASSERT(0);
    }
}

static void BattleRecorderCore_BattleVideoDeleteAfter(void *param, void *data) {
    BattleRecorderBattleVideoDeleteProcParam *p = param;
    BattleRecorderCoreWork *work = data;

    if (p->isDelete) {
        BattleRecorderCore_LoadRecordInfo(&work->param->data->recordInfo, FALSE, work->param->mainParam->gameData,
                                          HEAPID_BATTLE_RECORDER);
    }
}

static void BattleRecorderCore_BattleVideoSaveBefore(void *param, void *data, const void *preParam, u32 preID) {
    BattleRecorderBattleVideoSaveProcParam *p = param;
    BattleRecorderCoreWork *work = data;
    const BattleRecorderRecordProcParam *recordParam = preParam;

    // GFL_ASSERT written out: the game prints the names this code had before, for BATTLE_RECORDER_PROCID_RECORD
    // (BR_PROCID_RECORD)
    if (!(preID == BATTLE_RECORDER_PROCID_RECORD)) {
        GFL_DebugAssertFail("", 0, "preID == BR_PROCID_RECORD");
    }
    p->res = work->res;
    p->fade = work->fade;
    p->net = work->net;
    p->procSystem = work->procSystem;
    p->unit = BattleRecorderGraphic_GetCellActorUnit(work->graphic);
    p->videoNumber = recordParam->videoNumber;
    p->gameData = work->param->mainParam->gameData;
    p->recordInfo = &work->param->data->recordInfo;
    p->isSecure = recordParam->isSecure;
}

static void BattleRecorderCore_BattleVideoSaveAfter(void *param, void *data) {
    BattleRecorderBattleVideoSaveProcParam *p = param;
    BattleRecorderCoreWork *work = data;
    u32 result;

    if (p->isSave) {
        BattleRecorderCore_LoadRecordInfo(&work->param->data->recordInfo, FALSE, work->param->mainParam->gameData,
                                          HEAPID_BATTLE_RECORDER);
        BattleRecord_LoadToCurrent(GameData_GetSaveControl(work->param->mainParam->gameData),
                                   HEAPID_TAIL(HEAPID_BATTLE_RECORDER), &result, p->saveSlot);
    }
}

static void BattleRecorderCore_MusicalLookBefore(void *param, void *data, const void *preParam, u32 preID) {
    BattleRecorderMusicalLookProcParam *p = param;
    BattleRecorderCoreWork *work = data;

    p->res = work->res;
    p->fade = work->fade;
    p->procSystem = work->procSystem;
    p->graphic = work->graphic;
    p->net = work->net;
    p->sidebar = work->sidebar;
    p->gameData = work->param->mainParam->gameData;
}

static void BattleRecorderCore_MusicalLookAfter(void *param, void *data) {
}

static void BattleRecorderCore_MusicalSendBefore(void *param, void *data, const void *preParam, u32 preID) {
    BattleRecorderMusicalSendProcParam *p = param;
    BattleRecorderCoreWork *work = data;

    p->res = work->res;
    p->fade = work->fade;
    p->procSystem = work->procSystem;
    p->graphic = work->graphic;
    p->net = work->net;
    p->sidebar = work->sidebar;
    p->gameData = work->param->mainParam->gameData;
}

static void BattleRecorderCore_MusicalSendAfter(void *param, void *data) {
}

// Loads the names and numbers of the saved videos, unless keepLoaded is set and they are loaded already
static void BattleRecorderCore_LoadRecordInfo(BattleRecorderRecordInfo *info, BOOL keepLoaded, GameData *gameData,
                                              HeapID heapId) {
    BOOL load = TRUE;
    SaveControl *save;
    int i;
    u32 result;

    if (keepLoaded && info->isInit) {
        load = FALSE;
    }
    if (load) {
        save = GameData_GetSaveControl(gameData);
        if (info->isInit) {
            for (i = 0; i < BATTLE_RECORDER_RECORD_NUMBER; i++) {
                if (info->name[i] != NULL) {
                    GFL_StringBufFree(info->name[i]);
                    info->name[i] = NULL;
                }
            }
        }
        MI_CpuFill8(info, 0, sizeof(BattleRecorderRecordInfo));

        for (i = 0; i < BATTLE_RECORDER_RECORD_NUMBER; i++) {
            BattleRecord_LoadToCurrent(save, HEAPID_TAIL(heapId), &result, i);
            if (result == BATTLE_RECORD_LOAD_RESULT_VALID) {
                GdsProfile *profile = getVSPlayerAllocation();

                if (i == 0) {
                    GdsProfile_SetFromGameData(profile, gameData);
                }
                info->isValid[i] = TRUE;
                info->name[i] = GdsProfile_CreateNameStringBuf(profile, HEAPID_BATTLE_RECORDER_SYSTEM);
                info->sex[i] = GdsProfile_GetSex(profile);
                info->videoNumber[i] =
                    BattleRecord_GetHeaderValue(BattleRecord_GetHeader(), BATTLE_RECORD_HEADER_DATA_NUMBER, 0);
            }
        }
        info->hasMusicalShot = MusicalSave_HasShot(getAddressOfMusicalDataInfo(GameData_GetSaveControl(gameData)));
        info->isInit = TRUE;
    }
}
