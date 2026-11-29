// The Entralink monolith's top screen under the menu and the records: the Entree's total level, its White and Black
// levels with their bar, and how many pass powers can be received. The ROM gives no name for this file;
// monolith_status.c is a guess from what it shows

#include "types.h"
#include "app/monolith/monolith_status.h"
#include "app/monolith/monolith_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "gfl/task/task_proc_system.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/gx.h"
#include "system/game/game_data.h"
#include "system/game/game_event_work.h"
#include "system/game/game_system.h"
#include "system/save_data/save_data_high_link.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_word_set.h"

// The window slots, shared by their bitmap and print-window arrays
enum {
    MONOLITH_STATUS_WINDOW_TITLE = 0,
    MONOLITH_STATUS_WINDOW_TOTAL_LEVEL = 1,
    MONOLITH_STATUS_WINDOW_BLACK_WHITE_LEVELS = 2,
    MONOLITH_STATUS_WINDOW_UNLOCKED_POWERS = 3,
};

// The phases of this screen's initialization task
enum {
    MONOLITH_STATUS_INIT_SETUP = 0,
    MONOLITH_STATUS_INIT_WAIT_PRINT = 1,
};

// The BGs of the text and of the background
#define MONOLITH_STATUS_BG_TEXT 0
#define MONOLITH_STATUS_BG 2

// The title, the total level, the White and Black levels and the pass powers
#define MONOLITH_STATUS_WINDOW_COUNT 4

enum {
    MONOLITH_STATUS_SEQUENCE_MAIN,
};

typedef struct {
    BmpWindow *windows[MONOLITH_STATUS_WINDOW_COUNT];
    PrintWindow prints[MONOLITH_STATUS_WINDOW_COUNT];
    u8 unk30[8];
} MonolithStatusWork;

static BOOL MonolithStatus_Init(GameProc *proc, u32 *state, void *param, void *work);
static BOOL MonolithStatus_Main(GameProc *proc, u32 *state, void *param, void *work);
static BOOL MonolithStatus_Exit(GameProc *proc, u32 *state, void *param, void *work);
static void MonolithStatus_CreateBGs(MonolithStatusWork *sw);
static void MonolithStatus_ReleaseBGs(MonolithStatusWork *sw);
static void MonolithStatus_LoadScreen(MonolithScreenParam *screen, MonolithWork *work, MonolithStatusWork *sw);
static void MonolithStatus_CreateWindows(MonolithWork *work, MonolithStatusWork *sw);
static void MonolithStatus_FreeWindows(MonolithStatusWork *sw);
static void MonolithStatus_Draw(MonolithScreenParam *screen, MonolithWork *work, MonolithStatusWork *sw);

const GameProcFunctions MONOLITH_STATUS_PROC_FUNCTIONS = {
    MonolithStatus_Init,
    MonolithStatus_Main,
    MonolithStatus_Exit,
};

static const BGSetup sMonolithStatusBGSetupText = {
    0,
    0,
    0x800,
    0,
    BGRES_256x256,
    GX_BG_COLORMODE_16,
    GX_BG_SCRBASE(0x1000),
    GX_BG_CHARBASE(0x0c000),
    0x8000,
    GX_BG_EXTPLTT_01,
    2,
    GX_BG_AREAOVER_XLU,
    FALSE,
};

static const BGSetup sMonolithStatusBGSetup = {
    0,
    0,
    0x800,
    0,
    BGRES_256x256,
    GX_BG_COLORMODE_16,
    GX_BG_SCRBASE(0x2000),
    GX_BG_CHARBASE(0x04000),
    0x8000,
    GX_BG_EXTPLTT_01,
    3,
    GX_BG_AREAOVER_XLU,
    FALSE,
};

static BOOL MonolithStatus_Init(GameProc *proc, u32 *state, void *param, void *data) {
    MonolithScreenParam *screen = param;
    MonolithStatusWork *sw;
    BOOL printing;
    int i;

    switch (*state) {
    case MONOLITH_STATUS_INIT_SETUP:
        sw = GFL_ProcInitSubsystem(proc, sizeof(MonolithStatusWork), HEAPID_MONOLITH);
        MI_CpuFill8(sw, 0, sizeof(MonolithStatusWork));
        MonolithStatus_CreateBGs(sw);
        MonolithStatus_LoadScreen(screen, screen->work, sw);
        MonolithStatus_CreateWindows(screen->work, sw);
        MonolithStatus_Draw(screen, screen->work, sw);
        (*state)++;
        break;
    case MONOLITH_STATUS_INIT_WAIT_PRINT:
        sw = data;
        printing = FALSE;
        for (i = 0; i < MONOLITH_STATUS_WINDOW_COUNT; i++) {
            PrintWindow_Flush(&sw->prints[i], screen->work->printQueue);
            if (PrintWindow_IsPrinted(&sw->prints[i]) == FALSE) {
                printing = TRUE;
            }
        }
        if (printing == FALSE) {
            GFL_BGSystemSetBGEnabled(MONOLITH_STATUS_BG_TEXT, TRUE);
            GFL_BGSystemSetBGEnabled(MONOLITH_STATUS_BG, TRUE);
            GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_OBJ, TRUE);
            return TRUE;
        }
        break;
    }
    return FALSE;
}

static BOOL MonolithStatus_Main(GameProc *proc, u32 *state, void *param, void *data) {
    MonolithScreenParam *screen = param;
    MonolithStatusWork *sw = data;
    int i;

    if (screen->exiting == TRUE) {
        return TRUE;
    }
    for (i = 0; i < MONOLITH_STATUS_WINDOW_COUNT; i++) {
        PrintWindow_Flush(&sw->prints[i], screen->work->printQueue);
    }
    switch (*state) {
    case MONOLITH_STATUS_SEQUENCE_MAIN:
        if (screen->endTop == TRUE) {
            return TRUE;
        }
        break;
    }
    return FALSE;
}

static BOOL MonolithStatus_Exit(GameProc *proc, u32 *state, void *param, void *data) {
    MonolithScreenParam *screen = param;
    MonolithStatusWork *sw = data;

    if (PrintQueue_IsEmpty(screen->work->printQueue) == FALSE) {
        return FALSE;
    }
    GFL_BGSystemSetEnabledBGsA(GX_PLANEMASK_BG3);
    MonolithStatus_FreeWindows(sw);
    MonolithStatus_ReleaseBGs(sw);
    GFL_ProcReleaseSubsystem(proc);
    return TRUE;
}

static void MonolithStatus_CreateBGs(MonolithStatusWork *sw) {
    GFL_BGSystemCreateBG(MONOLITH_STATUS_BG_TEXT, &sMonolithStatusBGSetupText, BGMODE_TEXT);
    GFL_BGSystemCreateBG(MONOLITH_STATUS_BG, &sMonolithStatusBGSetup, BGMODE_TEXT);
    GFL_BGSystemFillScriptArea(MONOLITH_STATUS_BG_TEXT, 0, 0, 0, 32, 32, 17);
    GFL_BGSystemFillScriptArea(MONOLITH_STATUS_BG, 0, 0, 0, 32, 32, 17);
}

static void MonolithStatus_ReleaseBGs(MonolithStatusWork *sw) {
    GFL_BGSystemSetBGEnabled(MONOLITH_STATUS_BG_TEXT, FALSE);
    GFL_BGSystemSetBGEnabled(MONOLITH_STATUS_BG, FALSE);
    GFL_BGSystemReleaseBG(MONOLITH_STATUS_BG_TEXT);
    GFL_BGSystemReleaseBG(MONOLITH_STATUS_BG);
}

static void MonolithStatus_LoadScreen(MonolithScreenParam *screen, MonolithWork *work, MonolithStatusWork *sw) {
    loadBGScreenToVramByFileNoReserveNegAlign(work->arc, 12, MONOLITH_STATUS_BG, 0, 0, TRUE, HEAPID_MONOLITH);
    MonolithTool_DrawLevelBar(screen, FALSE, MONOLITH_STATUS_BG);
    GFL_BGSystemLoadScript(MONOLITH_STATUS_BG);
    GFL_BGSystemLoadScript(MONOLITH_STATUS_BG_TEXT);
}

static void MonolithStatus_CreateWindows(MonolithWork *work, MonolithStatusWork *sw) {
    int i;

    sw->windows[MONOLITH_STATUS_WINDOW_TITLE] = BmpWindow_CreateDynamic(MONOLITH_STATUS_BG_TEXT, 2, 0, 30, 3, 13, TRUE);
    BmpWindow_FlushChar(sw->windows[MONOLITH_STATUS_WINDOW_TITLE]);
    BmpWindow_FlushMap(sw->windows[MONOLITH_STATUS_WINDOW_TITLE]);
    sw->windows[MONOLITH_STATUS_WINDOW_TOTAL_LEVEL] =
        BmpWindow_CreateDynamic(MONOLITH_STATUS_BG_TEXT, 2, 8, 30, 2, 13, TRUE);
    BmpWindow_FlushChar(sw->windows[MONOLITH_STATUS_WINDOW_TOTAL_LEVEL]);
    BmpWindow_FlushMap(sw->windows[MONOLITH_STATUS_WINDOW_TOTAL_LEVEL]);
    sw->windows[MONOLITH_STATUS_WINDOW_BLACK_WHITE_LEVELS] =
        BmpWindow_CreateDynamic(MONOLITH_STATUS_BG_TEXT, 2, 11, 30, 2, 13, TRUE);
    BmpWindow_FlushChar(sw->windows[MONOLITH_STATUS_WINDOW_BLACK_WHITE_LEVELS]);
    BmpWindow_FlushMap(sw->windows[MONOLITH_STATUS_WINDOW_BLACK_WHITE_LEVELS]);
    sw->windows[MONOLITH_STATUS_WINDOW_UNLOCKED_POWERS] =
        BmpWindow_CreateDynamic(MONOLITH_STATUS_BG_TEXT, 2, 14, 30, 2, 13, TRUE);
    BmpWindow_FlushChar(sw->windows[MONOLITH_STATUS_WINDOW_UNLOCKED_POWERS]);
    BmpWindow_FlushMap(sw->windows[MONOLITH_STATUS_WINDOW_UNLOCKED_POWERS]);
    for (i = 0; i < MONOLITH_STATUS_WINDOW_COUNT; i++) {
        PrintWindow_Init(&sw->prints[i], sw->windows[i]);
    }
    GFL_BGSystemLoadScript(MONOLITH_STATUS_BG_TEXT);
}

static void MonolithStatus_FreeWindows(MonolithStatusWork *sw) {
    int i;

    for (i = 0; i < MONOLITH_STATUS_WINDOW_COUNT; i++) {
        BmpWindow_Free(sw->windows[i]);
    }
}

static void MonolithStatus_Draw(MonolithScreenParam *screen, MonolithWork *work, MonolithStatusWork *sw) {
    BOOL visited;
    PassPowerLevel *levels;
    StringBuf *str;
    StringBuf *expanded;

    MonolithTool_GetPlayerInfo(screen);
    visited = EventWork_FlagGet(GameData_GetEventWork(GSYS_GetGameData(screen->param->gsys)), MONOLITH_FLAG_VISITED);
    levels = MonolithTool_GetLevels(screen);
    str = GFL_StringBufCreate(256, HEAPID_MONOLITH);
    expanded = GFL_StringBufCreate(256, HEAPID_MONOLITH);

    GFL_MessageDataLoadStringBuffer(work->messageMonolith, 0, str);
    PrintWindow_PrintNoColor(&sw->prints[MONOLITH_STATUS_WINDOW_TITLE], work->printQueue, 0, 4, str, work->font);

    GFL_MessageDataLoadStringBuffer(work->messageMonolith, 7, str);
    WordSetNumber(work->wordSet, 0, levels->level2 + levels->level1, 5, 0, TRUE);
    GFL_WordSetFormatStringBuffer(work->wordSet, expanded, str);
    PrintWindow_PrintNoColor(&sw->prints[MONOLITH_STATUS_WINDOW_TOTAL_LEVEL], work->printQueue, 0, 0, expanded,
                             work->font);

    GFL_MessageDataLoadStringBuffer(work->messageMonolith, 9, str);
    WordSetNumber(work->wordSet, 0, levels->level2, 4, 0, TRUE);
    GFL_WordSetFormatStringBuffer(work->wordSet, expanded, str);
    PrintWindow_PrintNoColor(&sw->prints[MONOLITH_STATUS_WINDOW_BLACK_WHITE_LEVELS], work->printQueue, 0, 0, expanded,
                             work->font);

    GFL_MessageDataLoadStringBuffer(work->messageMonolith, 8, str);
    WordSetNumber(work->wordSet, 0, levels->level1, 4, 0, TRUE);
    GFL_WordSetFormatStringBuffer(work->wordSet, expanded, str);
    PrintWindow_PrintNoColor(&sw->prints[MONOLITH_STATUS_WINDOW_BLACK_WHITE_LEVELS], work->printQueue, 120, 0, expanded,
                             work->font);

    GFL_MessageDataLoadStringBuffer(work->messageMonolith, 10, str);
    if (visited == TRUE) {
        WordSetNumber(
            work->wordSet, 0,
            GetUnlockedPassPowerCount(work->passPowerData, MonolithTool_GetLevels(screen), screen->param->powerFlags),
            4, 0, TRUE);
    } else {
        WordSetNumber(work->wordSet, 0, 0, 4, 0, TRUE);
    }
    GFL_WordSetFormatStringBuffer(work->wordSet, expanded, str);
    PrintWindow_PrintNoColor(&sw->prints[MONOLITH_STATUS_WINDOW_UNLOCKED_POWERS], work->printQueue, 0, 0, expanded,
                             work->font);

    GFL_StringBufFree(str);
    GFL_StringBufFree(expanded);
}
