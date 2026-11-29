#include "types.h"
#include "app/ui/ui_print_message.h"
#include "app/ui/ui_scene.h"
#include "constants/arc.h"
#include "constants/sound.h"
#include "constants/text_banks.h"
#include "entralink/entralink_festival_app.h"
#include "entralink/funfest_mission/funfest_mission_app_draw.h"
#include "entralink/funfest_mission/funfest_mission_app_graphic.h"
#include "entralink/funfest_mission/funfest_mission_data.h"
#include "entralink/funfest_mission/funfest_mission_log_accessor_app.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_graphics.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_key.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/task/task_gf_overlay.h"
#include "gfl/task/task_proc_system.h"
#include "gfl/task/task_tcb_list.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/hw.h"
#include "system/game/game_data.h"
#include "system/save_data/save_data_save_control.h"
#include "system/sound/sound_system.h"
#include "system/system_funfest_mission.h"
#include "system/system_link_festival.h"
#include "system/ui/ui_app_key_cursor.h"
#include "system/ui/ui_app_print_system_common.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_wipe.h"
#include "system/ui/ui_word_set.h"
#include "text/system/funfest_mission_app.h"

// The Funfest mission screen: the mission, the player's score and the ranking while it runs, and its result, rewards
// and records when it is over. The ROM has no name for this file; "fmission_app.c" is a guess from its graphic file's,
// "fmission_app_gra.c"

// The flags of the work
#define FLAG_REDRAW 0x1
#define FLAG_DRAWN 0x2
// The player is the mission's only one, so there is no ranking and no log
#define FLAG_ALONE 0x4
#define FLAG_CLEARED 0x8
#define FLAG_BONUS 0x10
#define FLAG_ITEM2 0x20
#define FLAG_TIMED 0x40
// The bag has room for the reward
#define FLAG_ITEM_ROOM 0x80
#define FLAG_NO_SCROLL 0x100
#define FLAG_TIMELINE_DONE 0x200
#define FLAG_LEVEL_UP 0x400
#define FLAG_ITEM2_ROOM 0x800
#define FLAG_NEW_COUNT 0x1000
#define FLAG_NEW_BEST 0x4000
// The parts of the result that the timeline's steps show, from step 1
#define FLAG_STEP_SHIFT 15
#define FLAG_STEP_TITLE 0x10000
#define FLAG_STEP_SCORE 0x20000
#define FLAG_STEP_GOAL 0x40000
#define FLAG_STEP_TOTAL 0x80000
#define FLAG_STEP_RANKING 0x100000
#define FLAG_STEPS 0x1f0000
#define FLAG_JINGLE 0x200000
#define FLAG_KEY_WAIT 0x400000
// The result's messages that were shown or skipped
#define FLAG_MESSAGE_RESULT 0x1000000
#define FLAG_MESSAGE_ITEM 0x2000000
#define FLAG_MESSAGE_BONUS 0x4000000
#define FLAG_MESSAGE_ITEM2 0x8000000
#define FLAG_MESSAGE_LEVEL 0x10000000
#define FLAG_MESSAGES_DONE 0x20000000

enum {
    SEQUENCE_START = 0,
    SEQUENCE_MAIN = 100,
    SEQUENCE_JINGLE = 105,
    SEQUENCE_KEY_WAIT = 110,
    SEQUENCE_MESSAGE = 200,
    SEQUENCE_END = 10000,
};

// What FunfestMissionApp_PrintText prints
enum {
    TEXT_RESULT,
    TEXT_MISSION,
    TEXT_GOAL,
    TEXT_PLAYERS,
    TEXT_RANK,
    TEXT_SCORE,
    TEXT_BEST_SCORE,
    TEXT_BEST_NAME,
    TEXT_UNIT,
    TEXT_ITEM,
    TEXT_BONUS,
    TEXT_ITEM2,
};

enum {
    JINGLE_ITEM,
    JINGLE_CLEARED,
    JINGLE_FAILED,
};

// The steps of FunfestMissionApp_Main
enum {
    MAIN_STEP_WAIT_WIPE_IN,
    MAIN_STEP_WAIT_END,
    MAIN_STEP_START_WIPE_OUT,
    MAIN_STEP_WAIT_WIPE_OUT,
};

// The messages of a kind of score: the unit after a number, its heading and a line of the log
typedef struct {
    s16 unk0;
    s16 unit;
    s16 log;
    s16 padding;
} FunfestMissionAppUnitText;

typedef struct {
    s16 message;
    s16 window;
} FunfestMissionAppLabel;

typedef void (*FunfestMissionAppFunction)(FunfestMissionApp *work);

static BOOL FunfestMissionApp_Init(GameProc *proc, u32 *state, void *param, void *data);
static BOOL FunfestMissionApp_Exit(GameProc *proc, u32 *state, void *param, void *data);
static BOOL FunfestMissionApp_Main(GameProc *proc, u32 *state, void *param, void *data);
static void FunfestMissionApp_InitWork(FunfestMissionApp *work);
static void FunfestMissionApp_Update(FunfestMissionApp *work);
static void FunfestMissionApp_UpdateMode(FunfestMissionApp *work);
static void FunfestMissionApp_FreeWork(FunfestMissionApp *work);
static void FunfestMissionApp_UpdatePrint(FunfestMissionApp *work);
static void FunfestMissionApp_ScrollLog(FunfestMissionApp *work);
static void FunfestMissionApp_InitMission(FunfestMissionApp *work);
static void FunfestMissionApp_UpdateMission(FunfestMissionApp *work);
static void FunfestMissionApp_UpdateMissionMain(FunfestMissionApp *work);
static void FunfestMissionApp_DrawMission(FunfestMissionApp *work);
static void FunfestMissionApp_DrawRanking(FunfestMissionApp *work);
static void FunfestMissionApp_CheckMission(FunfestMissionApp *work);
static void FunfestMissionApp_ClearRanking(FunfestMissionApp *work);
static void FunfestMissionApp_UpdateLog(FunfestMissionApp *work);
static void FunfestMissionApp_InitResult(FunfestMissionApp *work);
static void FunfestMissionApp_UpdateResult(FunfestMissionApp *work);
static void FunfestMissionApp_UpdateResultMain(FunfestMissionApp *work);
static void FunfestMissionApp_DrawResult(FunfestMissionApp *work);
static void FunfestMissionApp_DrawResultRanking(FunfestMissionApp *work);
static void FunfestMissionApp_PrintText(FunfestMissionApp *work, int text, int window, int x, int y, u32 align);
static void FunfestMissionApp_DrawTotal(FunfestMissionApp *work, BOOL result);
static void FunfestMissionApp_PrintLog(FunfestMissionApp *work, int window);
static void FunfestMissionApp_ReadLog(FunfestMissionApp *work);
static void FunfestMissionApp_AddLogEntry(FunfestMissionApp *work, int index);
static void FunfestMissionApp_MoveLogEntry(FunfestMissionApp *work, int from, int to);
static void FunfestMissionApp_PrintLabels(FunfestMissionApp *work, u32 unused);
static void FunfestMissionApp_UpdateTimeline(FunfestMissionApp *work);
static BOOL FunfestMissionApp_NextMessage(FunfestMissionApp *work);
static void FunfestMissionApp_PlayJingle(FunfestMissionApp *work, int jingle);
static BOOL FunfestMissionApp_IsJinglePlaying(FunfestMissionApp *work);
static void FunfestMissionApp_Dummy(FunfestMissionApp *work);

static const u16 sFunfestMissionAppJingles[] = { SEQ_ME_ITEM, SEQ_ME_MISSION_CLEAR, SEQ_ME_MISSION_FAILED };
// The frames at which the result's timeline goes a step further
static const s16 sFunfestMissionAppTimeline[] = { 0, 60, 120, 180, 240, 241, -1 };
static const s16 sFunfestMissionAppRankingWindows[] = { 8, 9, 10, 11, 13, 14, 15, -1 };

static const FunfestMissionAppLabel sFunfestMissionAppLabels[] = {
    { FunfestMissionApp_Text_TimeLeft, 1 },
    { FunfestMissionApp_Text_NumberPlayers, 2 },
    { FunfestMissionApp_Text_Objective, 3 },
    { FunfestMissionApp_Text_TotalScore, 4 },
    { -1, -1 },
};

static const FunfestMissionAppUnitText sFunfestMissionAppUnitTexts[] = {
    { FunfestMissionApp_Text_Empty_78, FunfestMissionApp_Text_Empty_74, FunfestMissionApp_Text_SScore_5 },
    { FunfestMissionApp_Text_Empty_75, FunfestMissionApp_Text_Empty_66, FunfestMissionApp_Text_SScore_2 },
    { FunfestMissionApp_Text_Empty_65, FunfestMissionApp_Text_Empty_69, FunfestMissionApp_Text_SScore },
    { FunfestMissionApp_Text_Empty_76, FunfestMissionApp_Text_Empty_72, FunfestMissionApp_Text_SScore_3 },
    { FunfestMissionApp_Text_Empty_77, FunfestMissionApp_Text_Empty_73, FunfestMissionApp_Text_SScore_4 },
};

const GameProcFunctions FUNFEST_MISSION_APP_PROC_FUNCTIONS = { FunfestMissionApp_Init, FunfestMissionApp_Main,
                                                               FunfestMissionApp_Exit };

static FunfestMissionAppFunction sFunfestMissionAppUpdateFuncs[FUNFEST_MISSION_APP_MODE_COUNT] = {
    FunfestMissionApp_UpdateMission, FunfestMissionApp_UpdateResult
};
static FunfestMissionAppFunction sFunfestMissionAppInitFuncs[FUNFEST_MISSION_APP_MODE_COUNT] = {
    FunfestMissionApp_InitMission, FunfestMissionApp_InitResult
};

static BOOL FunfestMissionApp_Init(GameProc *proc, u32 *state, void *param, void *data) {
    FestivalEventParam *eventParam = param;
    FunfestMissionApp *work;

    GFL_OvlLoad(OVERLAY_APP_UI);
    GFL_HeapCreateChild(HEAPID_USER, HEAPID_FUNFEST_MISSION_APP, 0x30000);
    work = GFL_ProcInitSubsystem(proc, sizeof(FunfestMissionApp), HEAPID_FUNFEST_MISSION_APP);
    MI_CpuFill8(work, 0, sizeof(FunfestMissionApp));
    work->heapId = HEAPID_FUNFEST_MISSION_APP;
    work->param = eventParam;
    work->wifiList = GameData_GetWifiList(eventParam->gameData);
    work->graphic = FunfestMissionAppGraphic_Create(0, work->heapId);
    work->font = GFL_FontCreate(ARCID_FONT, 0, 0, FALSE, work->heapId);
    work->wordSet = GFL_WordSetSystemCreateDefault(work->heapId);
    work->messageData[0] =
        GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_FUNFEST_MISSION_APP, work->heapId);
    work->messageData[1] = NULL;
    work->printQueue = PrintQueue_CreateDefault(work->heapId);
    work->tcbManager = GFL_TCBExManagerCreate(work->heapId, work->heapId, 32, 32);
    work->stream = NULL;
    work->message = NULL;
    AppPrintSystemCommon_Init(&work->printCommon, APP_PRINT_SYSTEM_COMMON_KEYS | APP_PRINT_SYSTEM_COMMON_TOUCH);
    work->keyCursor = KeyCursor_Create(15, TRUE, TRUE, work->heapId);
    work->missionText = getTextFileForFunfestMissions(work->heapId);
    work->missionArc = GFL_ArcSystemCreateFileHandle(ARCID_FMISSION_DATA, work->heapId);
    work->missions = FunfestMissionData_LoadAll(work->missionArc, work->heapId);
    work->best = LinkFestivalBest_Create(work->heapId);
    work->log = FunfestMissionLogFApp_Create(work->heapId);
    LinkFestival_GetRanking(work->param->festival, &work->ranking);
    FunfestMissionApp_InitWork(work);
    G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, 4, 8, 15, 15);
    G2x_SetBlendAlpha_(REG_DB_BLDCNT_ADDR, 4, 8, 15, 15);
    if (work->mode == FUNFEST_MISSION_APP_MODE_MISSION) {
        GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, WIPE_COLOR_BLACK, 6, 1, work->heapId);
    } else {
        GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, WIPE_COLOR_WHITE, 6, 1, work->heapId);
    }
    return TRUE;
}

static BOOL FunfestMissionApp_Exit(GameProc *proc, u32 *state, void *param, void *data) {
    FunfestMissionApp *work = data;
    HeapID heapId;
    int i;

    FunfestMissionApp_FreeWork(work);
    GFL_HeapFree(work->positions);
    for (i = 0; i < 2; i++) {
        if (work->messageData[i] != NULL) {
            GFL_MessageDataFree(work->messageData[i]);
            work->messageData[i] = NULL;
        }
    }
    GFL_WordSetSystemFree(work->wordSet);
    FestivalText_Free(work->missionText);
    work->missionText = NULL;
    GFL_ArcToolFree(work->missionArc);
    GFL_HeapFree(work->missions);
    LinkFestivalBest_Free(work->best);
    FunfestMissionLogFApp_Free(work->log);
    KeyCursor_Free(work->keyCursor);
    PrintQueue_Free(work->printQueue);
    GFL_TCBExManagerFree(work->tcbManager);
    GFL_FontFree(work->font);
    FunfestMissionAppGraphic_Free(work->graphic);
    heapId = work->heapId;
    GFL_ProcReleaseSubsystem(proc);
    GFL_HeapDelete(heapId);
    GFL_OvlUnload(OVERLAY_APP_UI);
    return TRUE;
}

static BOOL FunfestMissionApp_Main(GameProc *proc, u32 *state, void *param, void *data) {
    FunfestMissionApp *work = data;

    switch (*state) {
    case MAIN_STEP_WAIT_WIPE_IN:
        if (GFL_WipeIsFinished()) {
            (*state)++;
        }
        break;
    case MAIN_STEP_WAIT_END:
        if (work->seq == SEQUENCE_END && PrintQueue_IsEmpty(work->printQueue) == TRUE) {
            (*state)++;
        }
        break;
    case MAIN_STEP_START_WIPE_OUT:
        if (work->mode == FUNFEST_MISSION_APP_MODE_MISSION) {
            GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, WIPE_COLOR_BLACK, 6, 1, work->heapId);
        } else {
            GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, WIPE_COLOR_WHITE, 6, 1, work->heapId);
        }
        (*state)++;
        break;
    case MAIN_STEP_WAIT_WIPE_OUT:
        if (GFL_WipeIsFinished()) {
            return TRUE;
        }
        break;
    }
    FunfestMissionApp_Update(work);
    GFL_TCBExManagerUpdate(work->tcbManager);
    FunfestMissionApp_UpdatePrint(work);
    FunfestMissionAppGraphic_Update(work->graphic);
    FunfestMissionAppGraphic_Begin3D(work->graphic);
    FunfestMissionAppGraphic_End3D(work->graphic);
    WirelessScanDwc_GetStatus(work->wifiList);
    return FALSE;
}

static void FunfestMissionApp_InitWork(FunfestMissionApp *work) {
    int i;

    work->seq = SEQUENCE_START;
    work->mode = work->param->mode;
    work->flags = 0;
    work->scroll = 0;
    work->timer = 0;
    work->step = 0;
    work->lastSeconds = -1;
    work->lastCount = -1;
    work->lastTotal = -1;
    work->lastScore = -1;
    work->shownName = NULL;
    work->shownScore = 0;
    work->shownTrainerId = 0;
    work->logCount = 0;
    for (i = 0; i < FUNFEST_MISSION_LOG_FAPP_COUNT; i++) {
        work->logEntries[i].name = NULL;
        work->logEntries[i].score = 0;
        work->logEntries[i].trainerId = 0;
    }
    for (i = 0; i < FUNFEST_MISSION_APP_WINDOW_COUNT; i++) {
        work->windows[i].window = NULL;
    }
    for (i = 0; i < FUNFEST_MISSION_APP_UPPER_ACTOR_COUNT; i++) {
        work->upperActors[i] = NULL;
    }
    for (i = 0; i < FUNFEST_MISSION_APP_LOWER_ACTOR_COUNT; i++) {
        work->lowerActors[i] = NULL;
    }
    work->recordActors[0] = NULL;
    work->positions = GFL_ArcSystemReadHeapNew(ARCID_FMISSION_APP, 14, work->heapId);
    FunfestMissionAppDraw_Init(work, work->mode);
    sFunfestMissionAppInitFuncs[work->mode](work);
    work->flags |= FLAG_REDRAW;
}

static void FunfestMissionApp_Update(FunfestMissionApp *work) {
    FunfestMissionApp_UpdateMode(work);
}

static void FunfestMissionApp_UpdateMode(FunfestMissionApp *work) {
    if (work->mode >= 0 && work->mode < FUNFEST_MISSION_APP_MODE_COUNT) {
        sFunfestMissionAppUpdateFuncs[work->mode](work);
    }
}

static void FunfestMissionApp_FreeWork(FunfestMissionApp *work) {
    int i;

    FunfestMissionAppDraw_Free(work);
    if (work->shownName != NULL) {
        GFL_StringBufFree(work->shownName);
        work->shownName = NULL;
    }
    for (i = 0; i < FUNFEST_MISSION_LOG_FAPP_COUNT; i++) {
        if (work->logEntries[i].name != NULL) {
            GFL_StringBufFree(work->logEntries[i].name);
            work->logEntries[i].name = NULL;
        }
    }
}

static void FunfestMissionApp_UpdatePrint(FunfestMissionApp *work) {
    int i;

    PrintQueue_Main(work->printQueue);
    for (i = 0; i < FUNFEST_MISSION_APP_WINDOW_COUNT; i++) {
        if (work->windows[i].window != NULL) {
            PrintWindow_Flush(&work->windows[i], work->printQueue);
        }
    }
}

// Scrolls the sub screen's BG1, which is two screens wide and holds a line of the log on each
static void FunfestMissionApp_ScrollLog(FunfestMissionApp *work) {
    if (!(work->flags & FLAG_NO_SCROLL)) {
        GFL_BGSystemMoveBG(5, BG_MOVE_SET_X, work->scroll >> 8);
        work->scroll += 0x80;
        if (work->scroll >= 512 << 8) {
            work->scroll -= 512 << 8;
        }
    }
}

static void FunfestMissionApp_InitMission(FunfestMissionApp *work) {
    if (work->ranking.count <= 1) {
        work->flags |= FLAG_ALONE;
    }
}

static void FunfestMissionApp_UpdateMission(FunfestMissionApp *work) {
    switch (work->seq) {
    case SEQUENCE_START:
        work->seq = SEQUENCE_MAIN;
        // fallthrough
    case SEQUENCE_MAIN:
        FunfestMissionApp_UpdateMissionMain(work);
        break;
    case SEQUENCE_MESSAGE:
        if (!FunfestMissionAppDraw_IsActorAnimActive(work, FUNFEST_MISSION_APP_ACTOR_LOWER, 0)) {
            work->seq = SEQUENCE_END;
        }
        break;
    case SEQUENCE_END:
        break;
    }
    FunfestMissionApp_UpdateLog(work);
    FunfestMissionApp_CheckMission(work);
    FunfestMissionApp_ScrollLog(work);
    FunfestMissionApp_Dummy(work);
}

static void FunfestMissionApp_UpdateMissionMain(FunfestMissionApp *work) {
    BOOL exit = FALSE;

    if (FunfestMissionAppDraw_CheckTouch(work) == 0) {
        exit = TRUE;
    } else if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_B) {
        exit = TRUE;
    }
    if (exit == TRUE) {
        work->seq = SEQUENCE_MESSAGE;
        FunfestMissionAppDraw_SetActorAnim(work, FUNFEST_MISSION_APP_ACTOR_LOWER, 0, 9);
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
    }
    if (work->flags & FLAG_REDRAW) {
        FunfestMissionApp_DrawMission(work);
        FunfestMissionApp_DrawRanking(work);
        work->flags |= FLAG_DRAWN;
        work->flags &= ~FLAG_REDRAW;
    }
}

static void FunfestMissionApp_DrawMission(FunfestMissionApp *work) {
    if (!(work->flags & FLAG_DRAWN)) {
        FunfestMissionApp_PrintText(work, TEXT_MISSION, 0, 0, 4, PRINT_ALIGN_LEFT);
        FunfestMissionAppDraw_SetLevelIcon(work, 2);
        FunfestMissionApp_PrintLabels(work, 0);
        FunfestMissionApp_PrintText(work, TEXT_GOAL, 6, 48, 0, PRINT_ALIGN_RIGHT);
        FunfestMissionApp_PrintText(work, TEXT_UNIT, 7, 48, 0, PRINT_ALIGN_RIGHT);
    }
    FunfestMissionAppDraw_ClearWindow(work, 5);
    FunfestMissionApp_PrintText(work, TEXT_PLAYERS, 5, 48, 0, PRINT_ALIGN_RIGHT);
    FunfestMissionApp_DrawTotal(work, FALSE);
}

static void FunfestMissionApp_DrawRanking(FunfestMissionApp *work) {
    StringBuf *stringBuffer;

    if (!(work->flags & FLAG_DRAWN)) {
        FunfestMissionApp_PrintText(work, TEXT_RESULT, 12, 0, 0, PRINT_ALIGN_LEFT);
    }
    FunfestMissionApp_ClearRanking(work);
    if (!(work->flags & FLAG_ALONE)) {
        stringBuffer = GFL_MessageDataLoadStringBufferNew(work->messageData[0], FunfestMissionApp_Text_Score);
        FunfestMissionAppDraw_Print(work, 8, 0, 0, stringBuffer, PRINT_ALIGN_LEFT, FUNFEST_MISSION_APP_COLOR_TEXT);
        GFL_StringBufFree(stringBuffer);
        FunfestMissionApp_PrintText(work, TEXT_SCORE, 13, 64, 0, PRINT_ALIGN_RIGHT);
        stringBuffer = GFL_MessageDataLoadStringBufferNew(work->messageData[0], FunfestMissionApp_Text_Rank);
        FunfestMissionAppDraw_Print(work, 9, 0, 0, stringBuffer, PRINT_ALIGN_LEFT, FUNFEST_MISSION_APP_COLOR_TEXT);
        GFL_StringBufFree(stringBuffer);
        FunfestMissionApp_PrintText(work, TEXT_RANK, 14, 152, 0, PRINT_ALIGN_RIGHT);
        stringBuffer = GFL_MessageDataLoadStringBufferNew(work->messageData[0], FunfestMissionApp_Text_TopScore);
        FunfestMissionAppDraw_Print(work, 10, 0, 0, stringBuffer, PRINT_ALIGN_LEFT, FUNFEST_MISSION_APP_COLOR_TEXT);
        GFL_StringBufFree(stringBuffer);
        FunfestMissionApp_PrintText(work, TEXT_BEST_NAME, 11, 0, 0, PRINT_ALIGN_LEFT);
        FunfestMissionApp_PrintText(work, TEXT_BEST_SCORE, 15, 64, 0, PRINT_ALIGN_RIGHT);
    }
}

// Asks for a redraw when the mission's players, total, the player's score or the best score changed, and shows the
// time left
static void FunfestMissionApp_CheckMission(FunfestMissionApp *work) {
    int count;
    s16 total;
    s16 score;

    if (work->seq == SEQUENCE_END) {
        return;
    }
    LinkFestival_GetRanking(work->param->festival, &work->ranking);
    if (work->lastSeconds != 0) {
        u16 seconds = LinkFestival_GetSecondsLeft(work->param->festival);

        if (work->lastSeconds != seconds) {
            s16 i;

            FunfestMissionAppDraw_SetTime(work, FUNFEST_MISSION_APP_ACTOR_UPPER, 3, (s16)(seconds / 60),
                                          (s16)(seconds % 60));
            if (seconds < 10) {
                for (i = 0; i < 5; i++) {
                    FunfestMissionAppDraw_SetActorPalette(work, FUNFEST_MISSION_APP_ACTOR_UPPER, i + 3, 1);
                }
                GFL_SoundSEPlay(SEQ_SE_DECIDE5);
            }
            work->lastSeconds = seconds;
        }
    }
    count = work->ranking.count;
    if (work->lastCount != count) {
        if (count <= 1) {
            work->flags |= FLAG_ALONE;
            work->flags |= FLAG_NO_SCROLL;
            work->scroll = 0;
            FunfestMissionAppDraw_ClearWindow(work, 16);
            FunfestMissionAppDraw_ClearWindow(work, 17);
        } else {
            work->flags &= ~FLAG_ALONE;
            work->flags &= ~FLAG_NO_SCROLL;
        }
        work->flags |= FLAG_REDRAW;
        work->lastCount = count;
    }
    total = work->ranking.total;
    if (work->lastTotal != total) {
        work->flags |= FLAG_REDRAW;
        work->lastTotal = total;
    }
    score = work->ranking.score;
    if (work->lastScore != score) {
        work->flags |= FLAG_REDRAW;
        work->lastScore = score;
    }
    if (LinkFestival_IsBestChanged(work->param->festival) == TRUE) {
        work->flags |= FLAG_REDRAW;
    }
}

static void FunfestMissionApp_ClearRanking(FunfestMissionApp *work) {
    int i;

    for (i = 0; i < 32; i++) {
        if (sFunfestMissionAppRankingWindows[i] == -1) {
            break;
        }
        FunfestMissionAppDraw_ClearWindow(work, sFunfestMissionAppRankingWindows[i]);
    }
}

// Reads the log, and prints its next line into the half of the scrolling BG that has just left the screen
static void FunfestMissionApp_UpdateLog(FunfestMissionApp *work) {
    u32 halves = 0;

    if (work->seq == SEQUENCE_END) {
        return;
    }
    FunfestMissionApp_ReadLog(work);
    if (work->flags & FLAG_ALONE) {
        return;
    }
    if (work->scroll != 0 && work->scroll != 256 << 8) {
        return;
    }
    if (work->scroll == 0) {
        halves |= 1;
    }
    if (work->scroll == 256 << 8) {
        halves |= 2;
    }
    if (halves & 2) {
        FunfestMissionAppDraw_ClearWindow(work, 16);
        FunfestMissionApp_PrintLog(work, 16);
    }
    if (halves & 1) {
        FunfestMissionAppDraw_ClearWindow(work, 17);
        FunfestMissionApp_PrintLog(work, 17);
    }
}

static void FunfestMissionApp_InitResult(FunfestMissionApp *work) {
    FunfestRecords_GetFromSave(GameData_GetSaveControl(work->param->gameData));
    FunfestMissionAppDraw_SetActorVisible(work, FUNFEST_MISSION_APP_ACTOR_LOWER, 0, FALSE);
    if (work->ranking.count <= 1) {
        work->flags |= FLAG_ALONE;
    }
    FunfestMissionLogFApp_EndMission(work->param->festival, &work->result);
    if (work->result.cleared == TRUE) {
        work->flags |= FLAG_CLEARED;
        if (work->result.itemCount != 0) {
            if (FunfestMissionAppDraw_GetItemRoom(work, work->result.item) > 0) {
                work->flags |= FLAG_ITEM_ROOM;
            }
        }
    }
    if (work->result.bonusCount != 0) {
        work->flags |= FLAG_BONUS;
    }
    if (work->result.item2 != 0) {
        work->flags |= FLAG_ITEM2;
        if (work->result.item2Count != 0) {
            if (FunfestMissionAppDraw_GetItemRoom(work, work->result.item2) > 0) {
                work->flags |= FLAG_ITEM2_ROOM;
            }
        }
    }
    if (work->param->missionConfig->info.endsAtTarget == TRUE) {
        work->flags |= FLAG_TIMED;
    }
    if (work->result.newCount == TRUE) {
        work->flags |= FLAG_NEW_COUNT;
    }
    if (work->result.levels != 0) {
        work->flags |= FLAG_LEVEL_UP;
    }
    if (work->result.newBest == TRUE) {
        work->flags |= FLAG_NEW_BEST;
    }
}

static void FunfestMissionApp_UpdateResult(FunfestMissionApp *work) {
    switch (work->seq) {
    case SEQUENCE_START:
        work->seq = SEQUENCE_MAIN;
        // fallthrough
    case SEQUENCE_MAIN:
        FunfestMissionApp_UpdateResultMain(work);
        break;
    case SEQUENCE_JINGLE:
        if (!(work->flags & FLAG_JINGLE)) {
            break;
        }
        if (FunfestMissionApp_IsJinglePlaying(work)) {
            break;
        }
        work->flags &= ~FLAG_JINGLE;
        work->flags |= FLAG_KEY_WAIT;
        work->seq = SEQUENCE_KEY_WAIT;
        break;
    case SEQUENCE_KEY_WAIT:
        if (work->flags & FLAG_MESSAGES_DONE) {
            work->seq = SEQUENCE_MAIN;
            work->flags |= FLAG_KEY_WAIT;
            break;
        }
        if (work->flags & FLAG_KEY_WAIT) {
            FunfestMissionAppDraw_SetKeyCursor(work, TRUE);
        }
        if (GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) {
            work->flags &= ~FLAG_KEY_WAIT;
            FunfestMissionApp_NextMessage(work);
            work->seq = SEQUENCE_MESSAGE;
            GFL_SoundSEPlay(SEQ_SE_MESSAGE);
        }
        break;
    case SEQUENCE_MESSAGE:
        if (FunfestMissionAppDraw_UpdateMessage(work)) {
            break;
        }
        if (work->flags & FLAG_MESSAGES_DONE) {
            if (work->flags & FLAG_JINGLE) {
                if (FunfestMissionApp_IsJinglePlaying(work)) {
                    break;
                }
                work->flags &= ~FLAG_JINGLE;
                work->flags |= FLAG_KEY_WAIT;
                work->seq = SEQUENCE_MAIN;
            } else {
                work->flags |= FLAG_KEY_WAIT;
                work->seq = SEQUENCE_MAIN;
            }
            break;
        }
        if (work->flags & FLAG_JINGLE) {
            if (FunfestMissionApp_IsJinglePlaying(work)) {
                break;
            }
            work->flags &= ~FLAG_JINGLE;
            work->flags |= FLAG_KEY_WAIT;
            break;
        }
        if (work->flags & FLAG_KEY_WAIT) {
            FunfestMissionAppDraw_SetKeyCursor(work, TRUE);
        }
        if (GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) {
            work->flags &= ~FLAG_KEY_WAIT;
            FunfestMissionApp_NextMessage(work);
            GFL_SoundSEPlay(SEQ_SE_MESSAGE);
        }
        break;
    case SEQUENCE_END:
        break;
    }
    FunfestMissionApp_UpdateTimeline(work);
    FunfestMissionApp_Dummy(work);
}

static void FunfestMissionApp_UpdateResultMain(FunfestMissionApp *work) {
    if ((GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) && (work->flags & FLAG_MESSAGES_DONE)) {
        work->seq = SEQUENCE_END;
        GFL_SoundSEPlay(SEQ_SE_MESSAGE);
    }
    if (work->flags & FLAG_REDRAW) {
        FunfestMissionApp_DrawResult(work);
        FunfestMissionApp_DrawResultRanking(work);
        work->flags &= ~FLAG_REDRAW;
        work->flags &= ~FLAG_STEPS;
    }
    if ((work->flags & FLAG_MESSAGES_DONE) && (work->flags & FLAG_KEY_WAIT)) {
        FunfestMissionAppDraw_SetKeyCursor(work, TRUE);
    }
}

// Draws the parts of the result that the timeline has reached: the mission, the players, the goal and the total
static void FunfestMissionApp_DrawResult(FunfestMissionApp *work) {
    BOOL record = FALSE;
    StringBuf *stringBuffer;

    if (work->flags & FLAG_STEP_TITLE) {
        FunfestMissionApp_PrintText(work, TEXT_MISSION, 0, 0, 4, PRINT_ALIGN_LEFT);
        FunfestMissionAppDraw_SetLevelIcon(work, 1);
        stringBuffer = GFL_MessageDataLoadStringBufferNew(work->messageData[0], FunfestMissionApp_Text_NumberPlayers);
        FunfestMissionAppDraw_Print(work, 1, 0, 0, stringBuffer, PRINT_ALIGN_LEFT, FUNFEST_MISSION_APP_COLOR_TEXT);
        GFL_StringBufFree(stringBuffer);
        FunfestMissionAppDraw_SetActorVisible(work, FUNFEST_MISSION_APP_ACTOR_UPPER, 0, TRUE);
        stringBuffer = GFL_MessageDataLoadStringBufferNew(work->messageData[0], FunfestMissionApp_Text_Objective);
        FunfestMissionAppDraw_Print(work, 2, 0, 0, stringBuffer, PRINT_ALIGN_LEFT, FUNFEST_MISSION_APP_COLOR_TEXT);
        GFL_StringBufFree(stringBuffer);
        stringBuffer = GFL_MessageDataLoadStringBufferNew(work->messageData[0], FunfestMissionApp_Text_TotalScore);
        FunfestMissionAppDraw_Print(work, 3, 0, 0, stringBuffer, PRINT_ALIGN_LEFT, FUNFEST_MISSION_APP_COLOR_TEXT);
        GFL_StringBufFree(stringBuffer);
        if (work->flags & FLAG_TIMED) {
            stringBuffer = GFL_MessageDataLoadStringBufferNew(work->messageData[0], FunfestMissionApp_Text_TimeLeft_2);
            FunfestMissionAppDraw_Print(work, 4, 0, 0, stringBuffer, PRINT_ALIGN_LEFT, FUNFEST_MISSION_APP_COLOR_TEXT);
            GFL_StringBufFree(stringBuffer);
        }
    }
    if (work->flags & FLAG_STEP_SCORE) {
        FunfestMissionApp_PrintText(work, TEXT_PLAYERS, 5, 48, 0, PRINT_ALIGN_RIGHT);
        GFL_SoundSEPlay(SEQ_SE_SW_FES_06);
    }
    if (work->flags & FLAG_STEP_GOAL) {
        FunfestMissionApp_PrintText(work, TEXT_GOAL, 6, 48, 0, PRINT_ALIGN_RIGHT);
        GFL_SoundSEPlay(SEQ_SE_SW_FES_06);
    }
    if (work->flags & FLAG_STEP_TOTAL) {
        FunfestMissionApp_DrawTotal(work, TRUE);
        stringBuffer = GFL_MessageDataLoadStringBufferNew(
            work->messageData[0],
            sFunfestMissionAppUnitTexts[work->missions[work->param->missionConfig->info.index].params.targetKind].unit);
        FunfestMissionAppDraw_Print(work, 7, 48, 0, stringBuffer, PRINT_ALIGN_RIGHT, FUNFEST_MISSION_APP_COLOR_TEXT);
        GFL_StringBufFree(stringBuffer);
        if (work->flags & FLAG_TIMED) {
            u16 seconds = work->result.seconds;

            FunfestMissionAppDraw_SetTime(work, FUNFEST_MISSION_APP_ACTOR_UPPER, 2, seconds / 60, seconds % 60);
        }
        if (work->flags & FLAG_NEW_COUNT) {
            record = TRUE;
            FunfestMissionAppDraw_SetActorVisible(work, FUNFEST_MISSION_APP_ACTOR_UPPER, 11, TRUE);
        }
        if (!record) {
            GFL_SoundSEPlay(SEQ_SE_SW_FES_06);
        } else {
            GFL_SoundSEPlay(SEQ_SE_SW_FES_07);
        }
    }
}

// Draws the last part of the result: the player's score and rank, the best score and the rewards
static void FunfestMissionApp_DrawResultRanking(FunfestMissionApp *work) {
    StringBuf *stringBuffer;

    if (!(work->flags & FLAG_STEP_RANKING)) {
        return;
    }
    stringBuffer = GFL_MessageDataLoadStringBufferNew(work->messageData[0], FunfestMissionApp_Text_Score);
    FunfestMissionAppDraw_Print(work, 8, 0, 0, stringBuffer, PRINT_ALIGN_LEFT, FUNFEST_MISSION_APP_COLOR_TEXT);
    GFL_StringBufFree(stringBuffer);
    FunfestMissionApp_PrintText(work, TEXT_SCORE, 15, 64, 0, PRINT_ALIGN_RIGHT);
    if (work->flags & FLAG_NEW_BEST) {
        FunfestMissionAppDraw_SetActorVisible(work, FUNFEST_MISSION_APP_ACTOR_RECORD, 0, TRUE);
    }
    stringBuffer = GFL_MessageDataLoadStringBufferNew(work->messageData[0], FunfestMissionApp_Text_Rank);
    FunfestMissionAppDraw_Print(work, 9, 0, 0, stringBuffer, PRINT_ALIGN_LEFT, FUNFEST_MISSION_APP_COLOR_TEXT);
    GFL_StringBufFree(stringBuffer);
    FunfestMissionApp_PrintText(work, TEXT_RANK, 16, 152, 0, PRINT_ALIGN_RIGHT);
    if (!(work->flags & FLAG_ALONE)) {
        stringBuffer = GFL_MessageDataLoadStringBufferNew(work->messageData[0], FunfestMissionApp_Text_TopScore);
        FunfestMissionAppDraw_Print(work, 10, 0, 0, stringBuffer, PRINT_ALIGN_LEFT, FUNFEST_MISSION_APP_COLOR_TEXT);
        GFL_StringBufFree(stringBuffer);
        FunfestMissionApp_PrintText(work, TEXT_BEST_NAME, 11, 0, 0, PRINT_ALIGN_LEFT);
        FunfestMissionApp_PrintText(work, TEXT_BEST_SCORE, 17, 64, 0, PRINT_ALIGN_RIGHT);
    }
    if (work->flags & FLAG_CLEARED) {
        stringBuffer = GFL_MessageDataLoadStringBufferNew(work->messageData[0], FunfestMissionApp_Text_Reward);
        FunfestMissionAppDraw_Print(work, 12, 0, 0, stringBuffer, PRINT_ALIGN_LEFT, FUNFEST_MISSION_APP_COLOR_TEXT);
        GFL_StringBufFree(stringBuffer);
        FunfestMissionApp_PrintText(work, TEXT_ITEM, 18, 128, 0, PRINT_ALIGN_RIGHT);
    }
    if (work->flags & FLAG_BONUS) {
        stringBuffer = GFL_MessageDataLoadStringBufferNew(work->messageData[0], FunfestMissionApp_Text_BonusScore);
        FunfestMissionAppDraw_Print(work, 13, 0, 0, stringBuffer, PRINT_ALIGN_LEFT, FUNFEST_MISSION_APP_COLOR_TEXT);
        GFL_StringBufFree(stringBuffer);
        FunfestMissionApp_PrintText(work, TEXT_BONUS, 19, 48, 0, PRINT_ALIGN_RIGHT);
    }
    if (work->flags & FLAG_ITEM2) {
        stringBuffer = GFL_MessageDataLoadStringBufferNew(work->messageData[0], FunfestMissionApp_Text_DoubleScore);
        FunfestMissionAppDraw_Print(work, 14, 0, 0, stringBuffer, PRINT_ALIGN_LEFT, FUNFEST_MISSION_APP_COLOR_TEXT);
        GFL_StringBufFree(stringBuffer);
        FunfestMissionApp_PrintText(work, TEXT_ITEM2, 20, 128, 0, PRINT_ALIGN_RIGHT);
    }
}

// Prints one of the screen's texts into a window
static void FunfestMissionApp_PrintText(FunfestMissionApp *work, int text, int window, int x, int y, u32 align) {
    // Nothing reads this pair of messages
    static const s16 unused[] = { FunfestMissionApp_Text_Empty_70, FunfestMissionApp_Text_Empty_79 };
    StringBuf *stringBuffer;
    StringBuf *format;
    u32 index = work->param->missionConfig->info.index;
    u32 level = work->param->missionConfig->info.level;

    if (text == TEXT_RESULT) {
        stringBuffer = GFL_StringBufCreate(256, work->heapId);
        FunfestMission_GetResultMessage(work->missionText, stringBuffer, work->param->missionConfig, work->heapId);
    } else if (text == TEXT_MISSION) {
        stringBuffer = GFL_StringBufCreate(128, work->heapId);
        FunfestMission_GetMessage(work->missionText, stringBuffer, work->param->missionConfig, work->heapId);
    } else if (text == TEXT_GOAL) {
        u32 unit = work->missions[index].params.targetKind;

        WordSetNumber(work->wordSet, 0, work->missions[index].params.levels[level].count, 4, 0, TRUE);
        stringBuffer = GFL_StringBufCreate(64, work->heapId);
        format = GFL_MessageDataLoadStringBufferNew(work->messageData[0], sFunfestMissionAppUnitTexts[unit].unit);
        GFL_WordSetFormatStringBuffer(work->wordSet, stringBuffer, format);
        GFL_StringBufFree(format);
    } else if (text == TEXT_PLAYERS) {
        WordSetNumber(work->wordSet, 0, work->ranking.count, 3, 0, TRUE);
        stringBuffer = GFL_StringBufCreate(128, work->heapId);
        format = GFL_MessageDataLoadStringBufferNew(work->messageData[0], FunfestMissionApp_Text_Empty_66);
        GFL_WordSetFormatStringBuffer(work->wordSet, stringBuffer, format);
        GFL_StringBufFree(format);
    } else if (text == TEXT_RANK) {
        u32 rank = work->ranking.rank;

        WordSetNumber(work->wordSet, 0, work->ranking.count, 3, 0, TRUE);
        WordSetNumber(work->wordSet, 1, rank, 3, 0, TRUE);
        stringBuffer = GFL_StringBufCreate(128, work->heapId);
        format = GFL_MessageDataLoadStringBufferNew(work->messageData[0], FunfestMissionApp_Text_Of);
        GFL_WordSetFormatStringBuffer(work->wordSet, stringBuffer, format);
        GFL_StringBufFree(format);
    } else if (text == TEXT_SCORE) {
        u32 unit = work->missions[index].params.targetKind;

        WordSetNumber(work->wordSet, 0, work->ranking.score, 4, 0, TRUE);
        stringBuffer = GFL_StringBufCreate(128, work->heapId);
        format = GFL_MessageDataLoadStringBufferNew(work->messageData[0], sFunfestMissionAppUnitTexts[unit].unit);
        GFL_WordSetFormatStringBuffer(work->wordSet, stringBuffer, format);
        GFL_StringBufFree(format);
    } else if (text == TEXT_BEST_SCORE) {
        u32 unit;

        LinkFestival_GetBest(work->param->festival, work->best);
        if (work->best->name == NULL) {
            return;
        }
        unit = work->missions[index].params.targetKind;
        WordSetNumber(work->wordSet, 0, work->best->score, 4, 0, TRUE);
        stringBuffer = GFL_StringBufCreate(128, work->heapId);
        format = GFL_MessageDataLoadStringBufferNew(work->messageData[0], sFunfestMissionAppUnitTexts[unit].unit);
        GFL_WordSetFormatStringBuffer(work->wordSet, stringBuffer, format);
        GFL_StringBufFree(format);
    } else if (text == TEXT_BEST_NAME) {
        LinkFestival_GetBest(work->param->festival, work->best);
        if (work->best->name == NULL) {
            return;
        }
        FunfestMissionAppDraw_Print(work, window, x, y, work->best->name, align, FUNFEST_MISSION_APP_COLOR_TEXT);
        return;
    } else if (text == TEXT_UNIT) {
        stringBuffer = GFL_MessageDataLoadStringBufferNew(
            work->messageData[0], sFunfestMissionAppUnitTexts[work->missions[index].params.targetKind].unit);
    } else if (text == TEXT_ITEM) {
        u32 count = work->result.itemCount;
        BOOL plural = TRUE;

        if (count == 1) {
            plural = FALSE;
        }
        loadItemText(work->wordSet, 0, work->result.item, plural, FALSE);
        WordSetNumber(work->wordSet, 1, count, 2, 0, TRUE);
        stringBuffer = GFL_StringBufCreate(128, work->heapId);
        format = GFL_MessageDataLoadStringBufferNew(work->messageData[0], FunfestMissionApp_Text_Empty_70);
        GFL_WordSetFormatStringBuffer(work->wordSet, stringBuffer, format);
        GFL_StringBufFree(format);
    } else if (text == TEXT_BONUS) {
        WordSetNumber(work->wordSet, 0, work->result.bonusCount, 2, 0, TRUE);
        stringBuffer = GFL_StringBufCreate(128, work->heapId);
        format = GFL_MessageDataLoadStringBufferNew(work->messageData[0], FunfestMissionApp_Text_Empty_71);
        GFL_WordSetFormatStringBuffer(work->wordSet, stringBuffer, format);
        GFL_StringBufFree(format);
    } else if (text == TEXT_ITEM2) {
        u32 count = work->result.item2Count;
        BOOL plural = TRUE;

        if (count == 1) {
            plural = FALSE;
        }
        loadItemText(work->wordSet, 0, work->result.item2, plural, FALSE);
        WordSetNumber(work->wordSet, 1, count, 2, 0, TRUE);
        stringBuffer = GFL_StringBufCreate(128, work->heapId);
        format = GFL_MessageDataLoadStringBufferNew(work->messageData[0], FunfestMissionApp_Text_Empty_70);
        GFL_WordSetFormatStringBuffer(work->wordSet, stringBuffer, format);
        GFL_StringBufFree(format);
    }
    FunfestMissionAppDraw_Print(work, window, x, y, stringBuffer, align, FUNFEST_MISSION_APP_COLOR_TEXT);
    GFL_StringBufFree(stringBuffer);
}

// Shows the total with digit actors, left of where its unit's text starts
static void FunfestMissionApp_DrawTotal(FunfestMissionApp *work, BOOL result) {
    StringBuf *stringBuffer = GFL_MessageDataLoadStringBufferNew(
        work->messageData[0],
        sFunfestMissionAppUnitTexts[work->missions[work->param->missionConfig->info.index].params.targetKind].unit);
    int offset = 24 - (u16)GFL_FontGetBlockWidth(stringBuffer, work->font, 0);
    int x;
    int y;

    GFL_StringBufFree(stringBuffer);
    if (!result) {
        x = FunfestMissionAppDraw_GetPosition(work, 8);
        y = FunfestMissionAppDraw_GetPosition(work, 9);
        FunfestMissionAppDraw_SetNumber(work, FUNFEST_MISSION_APP_ACTOR_UPPER, 8, work->ranking.total, 4, FALSE,
                                        x + offset, y);
    } else {
        x = FunfestMissionAppDraw_GetPosition(work, 14);
        y = FunfestMissionAppDraw_GetPosition(work, 15);
        FunfestMissionAppDraw_SetNumber(work, FUNFEST_MISSION_APP_ACTOR_UPPER, 7, work->result.total, 4, FALSE,
                                        x + offset, y);
    }
}

// Prints the log's line after the one that was shown last
static void FunfestMissionApp_PrintLog(FunfestMissionApp *work, int window) {
    u32 unit = work->missions[work->param->missionConfig->info.index].params.targetKind;
    int i;
    int shown;
    int next;
    StringBuf *format;
    StringBuf *stringBuffer;

    if (work->logCount == 0) {
        return;
    }
    if (work->shownName == NULL) {
        work->shownName = GFL_StringBufClone(work->logEntries[0].name, work->heapId);
        work->shownScore = work->logEntries[0].score;
        work->shownTrainerId = work->logEntries[0].trainerId;
    } else {
        shown = -1;
        for (i = 0; i < work->logCount; i++) {
            if (work->shownTrainerId == work->logEntries[i].trainerId) {
                shown = i;
                break;
            }
        }
        next = shown + 1;
        if (next >= work->logCount) {
            next = 0;
        }
        GFL_StringBufFree(work->shownName);
        work->shownName = GFL_StringBufClone(work->logEntries[next].name, work->heapId);
        work->shownScore = work->logEntries[next].score;
        work->shownTrainerId = work->logEntries[next].trainerId;
    }
    format = GFL_MessageDataLoadStringBufferNew(work->messageData[0], sFunfestMissionAppUnitTexts[unit].log);
    GFL_WordSetSetStringBuffer(work->wordSet, 0, work->shownName, 0, 1, 2);
    WordSetNumber(work->wordSet, 1, work->shownScore, 4, 0, TRUE);
    stringBuffer = GFL_StringBufCreate(64, work->heapId);
    GFL_WordSetFormatStringBuffer(work->wordSet, stringBuffer, format);
    FunfestMissionAppDraw_Print(work, window, 0, 0, stringBuffer, PRINT_ALIGN_LEFT, FUNFEST_MISSION_APP_COLOR_TEXT);
    GFL_StringBufFree(format);
    GFL_StringBufFree(stringBuffer);
}

// Takes the log's last lines from the festival, the oldest first so that the newest ends up in front
static void FunfestMissionApp_ReadLog(FunfestMissionApp *work) {
    int i;
    int count;

    FunfestMissionLogFApp_Read(LinkFestival_GetLog(work->param->festival), work->log);
    for (i = 0; i < FUNFEST_MISSION_LOG_FAPP_COUNT; i++) {
        FunfestMissionApp_AddLogEntry(work, FUNFEST_MISSION_LOG_FAPP_COUNT - 1 - i);
    }
    count = 0;
    for (i = 0; i < FUNFEST_MISSION_LOG_FAPP_COUNT; i++) {
        if (work->logEntries[i].trainerId != 0) {
            count++;
        }
    }
    work->logCount = count;
}

// Puts a line of the festival's log in front of the screen's lines, where each player has one line
// Whether a line of the festival's log has no player
static inline BOOL FunfestMissionApp_IsLogEntryEmpty(FunfestMissionApp *work, u32 index) {
    return work->log->entries[index].trainerId == 0;
}

static void FunfestMissionApp_AddLogEntry(FunfestMissionApp *work, int index) {
    int found;
    int i;

    if (FunfestMissionApp_IsLogEntryEmpty(work, index)) {
        return;
    }
    found = -1;
    for (i = 0; i < FUNFEST_MISSION_LOG_FAPP_COUNT; i++) {
        if (work->log->entries[index].trainerId == work->logEntries[i].trainerId &&
            GFL_StringBufCmp(work->log->entries[index].name, work->logEntries[i].name) == TRUE) {
            found = i;
            break;
        }
    }
    if (found == 0) {
        work->logEntries[found].trainerId = work->log->entries[index].trainerId;
        work->logEntries[found].score = work->log->entries[index].score;
        if (work->logEntries[found].name != NULL) {
            GFL_StringBufFree(work->logEntries[found].name);
        }
        work->logEntries[found].name = GFL_StringBufClone(work->log->entries[index].name, work->heapId);
    } else if (found == 1) {
        FunfestMissionApp_MoveLogEntry(work, 0, 1);
        work->logEntries[0].trainerId = work->log->entries[index].trainerId;
        work->logEntries[0].score = work->log->entries[index].score;
        if (work->logEntries[0].name != NULL) {
            GFL_StringBufFree(work->logEntries[0].name);
        }
        work->logEntries[0].name = GFL_StringBufClone(work->log->entries[index].name, work->heapId);
    } else if (found == 2 || found == -1) {
        if (work->logEntries[1].trainerId != 0) {
            FunfestMissionApp_MoveLogEntry(work, 1, 2);
        }
        if (work->logEntries[0].trainerId != 0) {
            FunfestMissionApp_MoveLogEntry(work, 0, 1);
        }
        work->logEntries[0].trainerId = work->log->entries[index].trainerId;
        work->logEntries[0].score = work->log->entries[index].score;
        if (work->logEntries[0].name != NULL) {
            GFL_StringBufFree(work->logEntries[0].name);
        }
        work->logEntries[0].name = GFL_StringBufClone(work->log->entries[index].name, work->heapId);
    }
}

// Copies one of the screen's lines over another, or clears it when from is -1
static void FunfestMissionApp_MoveLogEntry(FunfestMissionApp *work, int from, int to) {
    if (from == -1) {
        work->logEntries[to].trainerId = 0;
        work->logEntries[to].score = 0;
        if (work->logEntries[to].name != NULL) {
            GFL_StringBufFree(work->logEntries[to].name);
        }
        return;
    }
    work->logEntries[to].trainerId = work->logEntries[from].trainerId;
    work->logEntries[to].score = work->logEntries[from].score;
    if (work->logEntries[to].name != NULL) {
        GFL_StringBufFree(work->logEntries[to].name);
    }
    work->logEntries[to].name = GFL_StringBufClone(work->logEntries[from].name, work->heapId);
}

static void FunfestMissionApp_PrintLabels(FunfestMissionApp *work, u32 unused) {
    // Nothing reads this table of the screen's messages
    static const s16 messages[] = {
        FunfestMissionApp_Text_TimeLeft,   FunfestMissionApp_Text_NumberPlayers, FunfestMissionApp_Text_Objective,
        FunfestMissionApp_Text_TotalScore, FunfestMissionApp_Text_Reward,        FunfestMissionApp_Text_Score,
        FunfestMissionApp_Text_Rank,       FunfestMissionApp_Text_TopScore,      FunfestMissionApp_Text_Empty_68,
        FunfestMissionApp_Text_TimeLeft_2, FunfestMissionApp_Text_BonusScore,    FunfestMissionApp_Text_DoubleScore,
        FunfestMissionApp_Text_Empty_66,   FunfestMissionApp_Text_Empty_71,      FunfestMissionApp_Text_Empty_70,
        FunfestMissionApp_Text_Of,
    };
    int i;

    for (i = 0; i < 32; i++) {
        StringBuf *stringBuffer;

        if (sFunfestMissionAppLabels[i].message == -1) {
            break;
        }
        stringBuffer = GFL_MessageDataLoadStringBufferNew(work->messageData[0], sFunfestMissionAppLabels[i].message);
        FunfestMissionAppDraw_Print(work, sFunfestMissionAppLabels[i].window, 0, 0, stringBuffer, PRINT_ALIGN_LEFT,
                                    FUNFEST_MISSION_APP_COLOR_TEXT);
        GFL_StringBufFree(stringBuffer);
    }
}

// Counts the result's frames: each step asks for the next part of the result, and the end starts its messages
static void FunfestMissionApp_UpdateTimeline(FunfestMissionApp *work) {
    if (work->seq == SEQUENCE_END) {
        return;
    }
    if (work->flags & FLAG_TIMELINE_DONE) {
        return;
    }
    work->timer++;
    if (work->timer < sFunfestMissionAppTimeline[work->step]) {
        return;
    }
    work->step++;
    if (sFunfestMissionAppTimeline[work->step] == -1) {
        work->flags |= FLAG_TIMELINE_DONE;
        FunfestMissionApp_NextMessage(work);
        work->seq = SEQUENCE_JINGLE;
        return;
    }
    work->flags |= 1 << (work->step + FLAG_STEP_SHIFT);
    work->flags |= FLAG_REDRAW;
}

// Shows the next of the result's messages that applies; FALSE when there is none left
static BOOL FunfestMissionApp_NextMessage(FunfestMissionApp *work) {
    int message;

    if (!(work->flags & FLAG_MESSAGE_RESULT)) {
        if (work->flags & FLAG_CLEARED) {
            message = FUNFEST_MISSION_APP_MESSAGE_CLEARED;
            FunfestMissionApp_PlayJingle(work, JINGLE_CLEARED);
        } else {
            message = FUNFEST_MISSION_APP_MESSAGE_FAILED;
            FunfestMissionApp_PlayJingle(work, JINGLE_FAILED);
            work->flags |= FLAG_MESSAGES_DONE;
        }
        FunfestMissionAppDraw_ShowMessage(work, FUNFEST_MISSION_APP_WINDOW_MESSAGE, message, FALSE);
        work->flags |= FLAG_MESSAGE_RESULT;
        return TRUE;
    }
    if (!(work->flags & FLAG_MESSAGE_ITEM)) {
        if (work->flags & FLAG_ITEM_ROOM) {
            message = FUNFEST_MISSION_APP_MESSAGE_ITEM;
            FunfestMissionApp_PlayJingle(work, JINGLE_ITEM);
        } else {
            message = FUNFEST_MISSION_APP_MESSAGE_ITEM_NO_ROOM;
            work->flags |= FLAG_KEY_WAIT;
        }
        if (!(work->flags & FLAG_ITEM2) && !(work->flags & FLAG_LEVEL_UP)) {
            work->flags |= FLAG_MESSAGES_DONE;
        }
        FunfestMissionAppDraw_ShowMessage(work, FUNFEST_MISSION_APP_WINDOW_MESSAGE, message, TRUE);
        work->flags |= FLAG_MESSAGE_ITEM;
        return TRUE;
    }
    if (!(work->flags & FLAG_MESSAGE_BONUS)) {
        if (work->flags & FLAG_ITEM2) {
            FunfestMissionAppDraw_ShowMessage(work, FUNFEST_MISSION_APP_WINDOW_MESSAGE,
                                              FUNFEST_MISSION_APP_MESSAGE_BONUS, TRUE);
            work->flags |= FLAG_MESSAGE_BONUS;
            work->flags |= FLAG_KEY_WAIT;
            return TRUE;
        }
        work->flags |= FLAG_MESSAGE_BONUS;
    }
    if (!(work->flags & FLAG_MESSAGE_ITEM2)) {
        if (work->flags & FLAG_ITEM2) {
            if (work->flags & FLAG_ITEM2_ROOM) {
                message = FUNFEST_MISSION_APP_MESSAGE_ITEM2;
                FunfestMissionApp_PlayJingle(work, JINGLE_ITEM);
            } else {
                message = FUNFEST_MISSION_APP_MESSAGE_ITEM2_NO_ROOM;
                work->flags |= FLAG_KEY_WAIT;
            }
            if (!(work->flags & FLAG_LEVEL_UP)) {
                work->flags |= FLAG_MESSAGES_DONE;
            }
            FunfestMissionAppDraw_ShowMessage(work, FUNFEST_MISSION_APP_WINDOW_MESSAGE, message, TRUE);
            work->flags |= FLAG_MESSAGE_ITEM2;
            return TRUE;
        }
        work->flags |= FLAG_MESSAGE_ITEM2;
    }
    if (!(work->flags & FLAG_MESSAGE_LEVEL)) {
        if (work->flags & FLAG_LEVEL_UP) {
            if (work->flags & FLAG_ALONE) {
                message = FUNFEST_MISSION_APP_MESSAGE_LEVEL_ALONE;
            } else {
                message = FUNFEST_MISSION_APP_MESSAGE_LEVEL;
            }
            FunfestMissionAppDraw_ShowMessage(work, FUNFEST_MISSION_APP_WINDOW_MESSAGE, message, TRUE);
            work->flags |= FLAG_MESSAGE_LEVEL;
            work->flags |= FLAG_MESSAGES_DONE;
            return TRUE;
        }
        work->flags |= FLAG_MESSAGE_LEVEL;
        work->flags |= FLAG_MESSAGES_DONE;
    }
    return FALSE;
}

// Plays a jingle over the music, which FunfestMissionApp_IsJinglePlaying brings back
static void FunfestMissionApp_PlayJingle(FunfestMissionApp *work, int jingle) {
    GFL_SoundBGMSetPaused(TRUE);
    GFL_SoundBGMPush();
    GFL_SoundBGMPlay(sFunfestMissionAppJingles[jingle], 0xffff);
    work->flags |= FLAG_JINGLE;
}

static BOOL FunfestMissionApp_IsJinglePlaying(FunfestMissionApp *work) {
    BOOL playing = TRUE;

    if (!GFL_SoundBGMIsPlaying()) {
        GFL_SoundBGMPop();
        playing = FALSE;
        GFL_SoundBGMSetPaused(FALSE);
    }
    return playing;
}

static void FunfestMissionApp_Dummy(FunfestMissionApp *work) {
}
