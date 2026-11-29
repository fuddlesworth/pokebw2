// The Entralink monolith's top screen over the list of Funfest missions: the description of the mission that the
// list's cursor is on at its level, its time limit and what it asks for, and the player's records of it. The ROM
// gives no name for this file; monolith_mission_info.c is a guess from what it shows

#include "types.h"
#include "app/monolith/monolith_mission_info.h"
#include "app/monolith/monolith_tool.h"
#include "constants/arc.h"
#include "entralink/funfest_mission/funfest_mission_data.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "gfl/heap/heap.h"
#include "gfl/task/task_proc_system.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/gx.h"
#include "system/game/game_data.h"
#include "system/game/game_system.h"
#include "system/save_data/save_data_save_control.h"
#include "system/system_funfest_mission.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_word_set.h"

// The end marker in a mission-info window table's BG field
#define MONOLITH_MISSION_INFO_WINDOW_END 0xff

// The phases of this screen's initialization task
enum {
    MONOLITH_MISSION_INFO_INIT_SETUP = 0,
    MONOLITH_MISSION_INFO_INIT_WAIT_PRINT = 1,
};

// The BGs of the text and of the background
#define MONOLITH_MISSION_INFO_BG_TEXT 0
#define MONOLITH_MISSION_INFO_BG 2

// The windows, in the order of MONOLITH_MISSION_INFO_WINDOW_*
#define MONOLITH_MISSION_INFO_WINDOW_COUNT 9

enum {
    MONOLITH_MISSION_INFO_WINDOW_TITLE,
    MONOLITH_MISSION_INFO_WINDOW_DESCRIPTION,
    MONOLITH_MISSION_INFO_WINDOW_TIME_LABEL,
    MONOLITH_MISSION_INFO_WINDOW_TARGET_LABEL,
    MONOLITH_MISSION_INFO_WINDOW_BEST_LABEL,
    MONOLITH_MISSION_INFO_WINDOW_TIME,
    MONOLITH_MISSION_INFO_WINDOW_TARGET,
    MONOLITH_MISSION_INFO_WINDOW_BEST_COUNT_LABEL,
    MONOLITH_MISSION_INFO_WINDOW_BEST_COUNT,
};

enum {
    MONOLITH_MISSION_INFO_SEQUENCE_MAIN,
};

typedef struct {
    BmpWindow *windows[MONOLITH_MISSION_INFO_WINDOW_COUNT];
    PrintWindow prints[MONOLITH_MISSION_INFO_WINDOW_COUNT];
    FestivalText *funfestText;
    ArcTool *arc;
    // All the missions' data
    FunfestMissionData *missions;
    // The mission and level shown
    int mission;
    int level;
} MonolithMissionInfoWork;

// A window to create
typedef struct {
    u8 bg;
    u8 x;
    u8 y;
    u8 width;
    u8 height;
    u8 palette;
} MonolithMissionInfoWindow;

// A line of text that is drawn once, at a height; a height of -1 is drawn with the mission instead
typedef struct {
    s16 messageId;
    s16 y;
    // The message when the time limit is whole minutes
    s16 wholeMinutesMessageId;
    s16 unused;
} MonolithMissionInfoText;

// A mission's record in the save, as MonolithMissionInfo_DrawRecords reads it
typedef struct {
    u16 count;
    u16 best;
} MonolithMissionInfoRecord;

static BOOL MonolithMissionInfo_Init(GameProc *proc, u32 *state, void *param, void *work);
static BOOL MonolithMissionInfo_Main(GameProc *proc, u32 *state, void *param, void *work);
static BOOL MonolithMissionInfo_Exit(GameProc *proc, u32 *state, void *param, void *work);
static void MonolithMissionInfo_Setup(MonolithScreenParam *screen, MonolithMissionInfoWork *miw);
static void MonolithMissionInfo_CreateBGs(void);
static void MonolithMissionInfo_ReleaseBGs(void);
static void MonolithMissionInfo_LoadGraphics(MonolithScreenParam *screen, MonolithWork *work);
static void MonolithMissionInfo_CreateWindows(MonolithWork *work, MonolithMissionInfoWork *miw);
static void MonolithMissionInfo_FreeWindows(MonolithMissionInfoWork *miw);
static void MonolithMissionInfo_DrawAll(MonolithScreenParam *screen, MonolithWork *work, MonolithMissionInfoWork *miw,
                                        BOOL unused);
static void MonolithMissionInfo_LoadMissions(MonolithMissionInfoWork *miw);
static void MonolithMissionInfo_FreeMissions(MonolithMissionInfoWork *miw);
static void MonolithMissionInfo_DrawTitle(MonolithWork *work, MonolithMissionInfoWork *miw);
static void MonolithMissionInfo_DrawDescription(MonolithWork *work, MonolithMissionInfoWork *miw, int mission,
                                                int level);
static void MonolithMissionInfo_DrawValue(MonolithWork *work, MonolithMissionInfoWork *miw, int mission, int level,
                                          int window);
static void MonolithMissionInfo_DrawRecords(MonolithScreenParam *screen, MonolithMissionInfoWork *miw, int mission);
static void MonolithMissionInfo_ClearWindow(MonolithMissionInfoWork *miw, int window);
static void MonolithMissionInfo_ClearAll(MonolithMissionInfoWork *miw);

// The messages of what a mission asks for, by the kind of its target
static const s16 sMonolithMissionInfoTargetMsgs[5] = { 68, 66, 61, 31, 67 };

// clang-format off
static const MonolithMissionInfoWindow sMonolithMissionInfoWindows[] = {
    { 0, 2, 0, 28, 3, 13 },  { 0, 2, 4, 28, 8, 13 },   { 0, 2, 15, 12, 2, 13 },
    { 0, 2, 17, 12, 2, 13 }, { 0, 2, 19, 12, 2, 13 },  { 0, 14, 15, 15, 2, 13 },
    { 0, 14, 17, 15, 2, 13 }, { 0, 14, 19, 15, 2, 13 }, { 0, 14, 21, 15, 2, 13 },
    { MONOLITH_MISSION_INFO_WINDOW_END, 0, 0, 0, 0, 0 },
};

// clang-format on

const GameProcFunctions MONOLITH_MISSION_INFO_PROC_FUNCTIONS = {
    MonolithMissionInfo_Init,
    MonolithMissionInfo_Main,
    MonolithMissionInfo_Exit,
};

// The setups of MONOLITH_MISSION_INFO_BG_TEXT and MONOLITH_MISSION_INFO_BG
static const BGSetup sMonolithMissionInfoBGSetups[2] = {
    { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x2000), GX_BG_CHARBASE(0x0c000), 0x8000,
      GX_BG_EXTPLTT_01, 2, GX_BG_AREAOVER_XLU, FALSE },
    { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x1000), GX_BG_CHARBASE(0x04000), 0x8000,
      GX_BG_EXTPLTT_01, 3, GX_BG_AREAOVER_XLU, FALSE },
};

static const MonolithMissionInfoText sMonolithMissionInfoTexts[MONOLITH_MISSION_INFO_WINDOW_COUNT] = {
    { 55, 4, 0, 0 },   { 0, -1, 0, 0 },  { 56, 0, 0, 0 },   { 57, 0, 0, 0 },   { 71, -1, 0, 0 },
    { 60, -1, 64, 0 }, { 61, -1, 0, 0 }, { 61, -1, 69, 0 }, { 61, -1, 70, 0 },
};

static BOOL MonolithMissionInfo_Init(GameProc *proc, u32 *state, void *param, void *data) {
    MonolithScreenParam *screen = param;
    MonolithMissionInfoWork *miw;
    BOOL printing;
    int i;

    switch (*state) {
    case MONOLITH_MISSION_INFO_INIT_SETUP:
        miw = GFL_ProcInitSubsystem(proc, sizeof(MonolithMissionInfoWork), HEAPID_MONOLITH);
        MI_CpuFill8(miw, 0, sizeof(MonolithMissionInfoWork));
        MonolithMissionInfo_Setup(screen, miw);
        (*state)++;
        break;
    case MONOLITH_MISSION_INFO_INIT_WAIT_PRINT:
        miw = data;
        printing = FALSE;
        for (i = 0; i < MONOLITH_MISSION_INFO_WINDOW_COUNT; i++) {
            PrintWindow_Flush(&miw->prints[i], screen->work->printQueue);
            if (PrintWindow_IsPrinted(&miw->prints[i]) == FALSE) {
                printing = TRUE;
            }
        }
        if (printing == FALSE) {
            GFL_BGSystemSetBGEnabled(MONOLITH_MISSION_INFO_BG_TEXT, TRUE);
            GFL_BGSystemSetBGEnabled(MONOLITH_MISSION_INFO_BG, TRUE);
            return TRUE;
        }
        break;
    }
    return FALSE;
}

static BOOL MonolithMissionInfo_Main(GameProc *proc, u32 *state, void *param, void *data) {
    MonolithScreenParam *screen = param;
    MonolithMissionInfoWork *miw = data;
    int i;

    if (screen->endTop == TRUE) {
        return TRUE;
    }
    for (i = 0; i < MONOLITH_MISSION_INFO_WINDOW_COUNT; i++) {
        PrintWindow_Flush(&miw->prints[i], screen->work->printQueue);
    }
    if (PrintQueue_IsEmpty(screen->work->printQueue) == FALSE) {
        return FALSE;
    }
    if (screen->state->missionIndex != miw->mission || screen->state->missionLevel != miw->level) {
        miw->mission = screen->state->missionIndex;
        miw->level = screen->state->missionLevel;
        if (miw->mission != MONOLITH_MISSION_INFO_NONE) {
            MonolithMissionInfo_DrawAll(screen, screen->work, miw, TRUE);
        } else {
            MonolithMissionInfo_ClearAll(miw);
        }
    }
    switch (*state) {
    case MONOLITH_MISSION_INFO_SEQUENCE_MAIN:
        return FALSE;
    }
    return FALSE;
}

static BOOL MonolithMissionInfo_Exit(GameProc *proc, u32 *state, void *param, void *data) {
    MonolithScreenParam *screen = param;
    MonolithMissionInfoWork *miw = data;

    if (PrintQueue_IsEmpty(screen->work->printQueue) == FALSE) {
        return FALSE;
    }
    GFL_BGSystemSetEnabledBGsA(GX_PLANEMASK_BG3);
    MonolithMissionInfo_FreeMissions(miw);
    MonolithMissionInfo_ReleaseBGs();
    MonolithMissionInfo_FreeWindows(miw);
    GFL_ProcReleaseSubsystem(proc);
    return TRUE;
}

static void MonolithMissionInfo_Setup(MonolithScreenParam *screen, MonolithMissionInfoWork *miw) {
    miw->mission = MONOLITH_MISSION_INFO_NONE;
    miw->level = 0;
    screen->state->missionIndex = MONOLITH_MISSION_INFO_NONE;
    screen->state->missionLevel = 0;
    MonolithMissionInfo_CreateBGs();
    MonolithMissionInfo_LoadGraphics(screen, screen->work);
    MonolithMissionInfo_CreateWindows(screen->work, miw);
    MonolithMissionInfo_LoadMissions(miw);
    MonolithMissionInfo_DrawTitle(screen->work, miw);
}

static void MonolithMissionInfo_CreateBGs(void) {
    GFL_BGSystemCreateBG(MONOLITH_MISSION_INFO_BG_TEXT, &sMonolithMissionInfoBGSetups[0], BGMODE_TEXT);
    GFL_BGSystemCreateBG(MONOLITH_MISSION_INFO_BG, &sMonolithMissionInfoBGSetups[1], BGMODE_TEXT);
    GFL_BGSystemFillScriptArea(MONOLITH_MISSION_INFO_BG_TEXT, 0, 0, 0, 32, 32, 17);
    GFL_BGSystemFillScriptArea(MONOLITH_MISSION_INFO_BG, 0, 0, 0, 32, 32, 17);
}

static void MonolithMissionInfo_ReleaseBGs(void) {
    GFL_BGSystemSetBGEnabled(MONOLITH_MISSION_INFO_BG_TEXT, FALSE);
    GFL_BGSystemSetBGEnabled(MONOLITH_MISSION_INFO_BG, FALSE);
    GFL_BGSystemReleaseBG(MONOLITH_MISSION_INFO_BG_TEXT);
    GFL_BGSystemReleaseBG(MONOLITH_MISSION_INFO_BG);
}

static void MonolithMissionInfo_LoadGraphics(MonolithScreenParam *screen, MonolithWork *work) {
    loadBGScreenToVramByFileNoReserveNegAlign(work->arc, 15, MONOLITH_MISSION_INFO_BG, 0, 0, TRUE, HEAPID_MONOLITH);
    GFL_BGSystemLoadScript(MONOLITH_MISSION_INFO_BG_TEXT);
    GFL_BGSystemLoadScript(MONOLITH_MISSION_INFO_BG);
}

static void MonolithMissionInfo_CreateWindows(MonolithWork *work, MonolithMissionInfoWork *miw) {
    const MonolithMissionInfoWindow *info = sMonolithMissionInfoWindows;
    int i;

    for (i = 0; i < MONOLITH_MISSION_INFO_WINDOW_COUNT; i++, info++) {
        if (info->bg == MONOLITH_MISSION_INFO_WINDOW_END) {
            break;
        }
        miw->windows[i] =
            BmpWindow_CreateDynamic(info->bg, info->x, info->y, info->width, info->height, info->palette, TRUE);
        BmpWindow_FlushChar(miw->windows[i]);
        BmpWindow_FlushMap(miw->windows[i]);
    }
    for (i = 0; i < MONOLITH_MISSION_INFO_WINDOW_COUNT; i++) {
        PrintWindow_Init(&miw->prints[i], miw->windows[i]);
    }
    GFL_BGSystemLoadScript(MONOLITH_MISSION_INFO_BG_TEXT);
}

static void MonolithMissionInfo_FreeWindows(MonolithMissionInfoWork *miw) {
    int i;

    for (i = 0; i < MONOLITH_MISSION_INFO_WINDOW_COUNT; i++) {
        BmpWindow_Free(miw->windows[i]);
    }
}

// Draws the texts of the windows that don't depend on the mission, then those that do
static void MonolithMissionInfo_DrawAll(MonolithScreenParam *screen, MonolithWork *work, MonolithMissionInfoWork *miw,
                                        BOOL unused) {
    int i;

    for (i = 0; i < MONOLITH_MISSION_INFO_WINDOW_COUNT; i++) {
        if (i != MONOLITH_MISSION_INFO_WINDOW_TITLE && sMonolithMissionInfoTexts[i].y != -1) {
            StringBuf *str =
                GFL_MessageDataLoadStringBufferNew(work->messageMonolith, sMonolithMissionInfoTexts[i].messageId);

            PrintWindow_PrintNoColor(&miw->prints[i], work->printQueue, 0, sMonolithMissionInfoTexts[i].y, str,
                                     work->font);
            GFL_StringBufFree(str);
        }
    }
    MonolithMissionInfo_DrawDescription(work, miw, miw->mission, miw->level);
    MonolithMissionInfo_DrawValue(work, miw, miw->mission, miw->level, MONOLITH_MISSION_INFO_WINDOW_TIME);
    MonolithMissionInfo_DrawValue(work, miw, miw->mission, miw->level, MONOLITH_MISSION_INFO_WINDOW_TARGET);
    MonolithMissionInfo_DrawRecords(screen, miw, miw->mission);
}

static void MonolithMissionInfo_LoadMissions(MonolithMissionInfoWork *miw) {
    miw->funfestText = getTextFileForFunfestMissions(HEAPID_MONOLITH);
    miw->arc = GFL_ArcSystemCreateFileHandle(ARCID_FMISSION_DATA, HEAPID_MONOLITH);
    miw->missions = FunfestMissionData_LoadAll(miw->arc, HEAPID_MONOLITH);
}

static void MonolithMissionInfo_FreeMissions(MonolithMissionInfoWork *miw) {
    FestivalText_Free(miw->funfestText);
    miw->funfestText = NULL;
    GFL_ArcToolFree(miw->arc);
    GFL_HeapFree(miw->missions);
}

static void MonolithMissionInfo_DrawTitle(MonolithWork *work, MonolithMissionInfoWork *miw) {
    StringBuf *str = GFL_MessageDataLoadStringBufferNew(work->messageMonolith, 55);

    PrintWindow_PrintNoColor(&miw->prints[MONOLITH_MISSION_INFO_WINDOW_TITLE], work->printQueue, 0, 4, str, work->font);
    GFL_StringBufFree(str);
}

static void MonolithMissionInfo_DrawDescription(MonolithWork *work, MonolithMissionInfoWork *miw, int mission,
                                                int level) {
    FunfestMissionConfig data;
    StringBuf *str;

    GFL_BitmapFill(BmpWindow_GetBitmap(miw->prints[MONOLITH_MISSION_INFO_WINDOW_DESCRIPTION].window), 0);
    FestivalText_LoadMission(miw->funfestText, mission, level, &data);
    str = GFL_StringBufCreate(256, HEAPID_MONOLITH);
    FunfestMission_GetResultMessage(miw->funfestText, str, &data, HEAPID_MONOLITH);
    PrintWindow_PrintNoColor(&miw->prints[MONOLITH_MISSION_INFO_WINDOW_DESCRIPTION], work->printQueue, 0, 0, str,
                             work->font);
    GFL_StringBufFree(str);
}

// Draws the time limit or what the mission asks for, right-aligned in a window
static void MonolithMissionInfo_DrawValue(MonolithWork *work, MonolithMissionInfoWork *miw, int mission, int level,
                                          int window) {
    StringBuf *str;
    u16 width;
    StringBuf *format;
    PrintQueue *queue;
    u8 kind;
    u16 minutes;
    u16 seconds;

    GFL_BitmapFill(BmpWindow_GetBitmap(miw->prints[window].window), 0);
    if (window == MONOLITH_MISSION_INFO_WINDOW_TIME) {
        u16 limit = miw->missions[miw->mission].params.levels[miw->level].seconds;

        seconds = limit % 60;
        minutes = limit / 60;
        WordSetNumber(work->wordSet, 0, minutes, 2, 0, TRUE);
        WordSetNumber(work->wordSet, 1, seconds, 2, 0, TRUE);
        str = GFL_StringBufCreate(64, HEAPID_MONOLITH);
        if (seconds != 0) {
            format =
                GFL_MessageDataLoadStringBufferNew(work->messageMonolith, sMonolithMissionInfoTexts[window].messageId);
        } else {
            format = GFL_MessageDataLoadStringBufferNew(work->messageMonolith,
                                                        sMonolithMissionInfoTexts[window].wholeMinutesMessageId);
        }
        GFL_WordSetFormatStringBuffer(work->wordSet, str, format);
    } else if (window == MONOLITH_MISSION_INFO_WINDOW_TARGET) {
        kind = miw->missions[miw->mission].params.targetKind;

        WordSetNumber(work->wordSet, 0, miw->missions[miw->mission].params.levels[miw->level].count, 4, 0, TRUE);
        str = GFL_StringBufCreate(64, HEAPID_MONOLITH);
        format = GFL_MessageDataLoadStringBufferNew(work->messageMonolith, sMonolithMissionInfoTargetMsgs[kind]);
        GFL_WordSetFormatStringBuffer(work->wordSet, str, format);
    }
    width = GFL_FontGetBlockWidth(str, work->font, 0);
    queue = work->printQueue;
    PrintWindow_PrintNoColor(&miw->prints[window], queue, 120 - width, 0, str, work->font);
    GFL_StringBufFree(format);
    GFL_StringBufFree(str);
}

// Draws the player's records of the mission, if it has been played
static void MonolithMissionInfo_DrawRecords(MonolithScreenParam *screen, MonolithMissionInfoWork *miw, int mission) {
    BOOL unplayed = FALSE;
    FunfestSave *records = FunfestRecords_GetFromSave(GameData_GetSaveControl(GSYS_GetGameData(screen->param->gsys)));
    FunfestMissionConfig data;
    MonolithMissionInfoRecord record;
    StringBuf *str;
    StringBuf *format;
    u32 width;
    s16 messageId;

    FestivalText_LoadMission(miw->funfestText, mission, 0, &data);
    record.best = FunfestRecords_GetMissionBest(records, mission);
    if (record.best == 0) {
        unplayed = TRUE;
    } else {
        record.count = FunfestRecords_GetMissionCount(records, mission);
    }
    MonolithMissionInfo_ClearWindow(miw, MONOLITH_MISSION_INFO_WINDOW_BEST_LABEL);
    MonolithMissionInfo_ClearWindow(miw, MONOLITH_MISSION_INFO_WINDOW_BEST_COUNT_LABEL);
    MonolithMissionInfo_ClearWindow(miw, MONOLITH_MISSION_INFO_WINDOW_BEST_COUNT);
    if (!unplayed) {
        str = GFL_MessageDataLoadStringBufferNew(screen->work->messageMonolith, 71);
        PrintWindow_PrintNoColor(&miw->prints[MONOLITH_MISSION_INFO_WINDOW_BEST_LABEL], screen->work->printQueue, 0, 0,
                                 str, screen->work->font);
        GFL_StringBufFree(str);
        WordSetNumber(screen->work->wordSet, 0, record.count, 4, 0, TRUE);
        messageId = sMonolithMissionInfoTargetMsgs[miw->missions[miw->mission].params.targetKind];
        format = GFL_MessageDataLoadStringBufferNew(screen->work->messageMonolith, messageId);
        str = GFL_StringBufCreate(64, HEAPID_MONOLITH);
        GFL_WordSetFormatStringBuffer(screen->work->wordSet, str, format);
        GFL_StringBufFree(format);
        width = GFL_FontGetBlockWidth(str, screen->work->font, 0);
        PrintWindow_PrintNoColor(&miw->prints[MONOLITH_MISSION_INFO_WINDOW_BEST_COUNT_LABEL], screen->work->printQueue,
                                 120 - width, 0, str, screen->work->font);
        GFL_StringBufFree(str);
        str = GFL_MessageDataLoadStringBufferNew(screen->work->messageMonolith, 69);
        PrintWindow_PrintNoColor(&miw->prints[MONOLITH_MISSION_INFO_WINDOW_BEST_COUNT_LABEL], screen->work->printQueue,
                                 0, 0, str, screen->work->font);
        GFL_StringBufFree(str);
        WordSetNumber(screen->work->wordSet, 0, record.best, 4, 0, TRUE);
        format = GFL_MessageDataLoadStringBufferNew(screen->work->messageMonolith, messageId);
        str = GFL_StringBufCreate(64, HEAPID_MONOLITH);
        GFL_WordSetFormatStringBuffer(screen->work->wordSet, str, format);
        GFL_StringBufFree(format);
        width = GFL_FontGetBlockWidth(str, screen->work->font, 0);
        PrintWindow_PrintNoColor(&miw->prints[MONOLITH_MISSION_INFO_WINDOW_BEST_COUNT], screen->work->printQueue,
                                 120 - width, 0, str, screen->work->font);
        GFL_StringBufFree(str);
        str = GFL_MessageDataLoadStringBufferNew(screen->work->messageMonolith, 70);
        PrintWindow_PrintNoColor(&miw->prints[MONOLITH_MISSION_INFO_WINDOW_BEST_COUNT], screen->work->printQueue, 0, 0,
                                 str, screen->work->font);
        GFL_StringBufFree(str);
    }
}

static void MonolithMissionInfo_ClearWindow(MonolithMissionInfoWork *miw, int window) {
    GFL_BitmapFill(BmpWindow_GetBitmap(miw->prints[window].window), 0);
    miw->prints[window].flushPending = TRUE;
}

static void MonolithMissionInfo_ClearAll(MonolithMissionInfoWork *miw) {
    int i;

    for (i = 0; i < MONOLITH_MISSION_INFO_WINDOW_COUNT; i++) {
        if (i != MONOLITH_MISSION_INFO_WINDOW_TITLE) {
            MonolithMissionInfo_ClearWindow(miw, i);
        }
    }
}
