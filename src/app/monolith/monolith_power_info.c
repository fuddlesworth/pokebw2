// The Entralink monolith's top screen over the pass power list: the three pass powers that are equipped, and the
// description of the one that the list's cursor is on, or what the player needs to unlock it. The ROM gives no name
// for this file; monolith_power_info.c is a guess from what it shows

#include "types.h"
#include "app/monolith/monolith_power_info.h"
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
#include "system/save_data/save_data_high_link.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_word_set.h"

// The window slots, shared by their bitmap and print-window arrays
enum {
    MONOLITH_POWER_INFO_WINDOW_TITLE = 0,
    MONOLITH_POWER_INFO_WINDOW_EQUIPPED = 1,
    MONOLITH_POWER_INFO_WINDOW_DESCRIPTION = 2,
};

// The phases of this screen's initialization task
enum {
    MONOLITH_POWER_INFO_INIT_SETUP = 0,
    MONOLITH_POWER_INFO_INIT_WAIT_PRINT = 1,
};

// The BGs of the text and of the background
#define MONOLITH_POWER_INFO_BG_TEXT 0
#define MONOLITH_POWER_INFO_BG 2

// The title, the equipped pass powers and the description
#define MONOLITH_POWER_INFO_WINDOW_COUNT 3

enum {
    MONOLITH_POWER_INFO_SEQUENCE_MAIN,
};

typedef struct {
    BmpWindow *windows[MONOLITH_POWER_INFO_WINDOW_COUNT];
    PrintWindow prints[MONOLITH_POWER_INFO_WINDOW_COUNT];
    // The pass power whose description is shown, or HIGH_LINK_POWER_NONE
    u32 shownPower;
} MonolithPowerInfoWork;

static BOOL MonolithPowerInfo_Init(GameProc *proc, u32 *state, void *param, void *work);
static BOOL MonolithPowerInfo_Main(GameProc *proc, u32 *state, void *param, void *work);
static BOOL MonolithPowerInfo_Exit(GameProc *proc, u32 *state, void *param, void *work);
static void MonolithPowerInfo_CreateBGs(void);
static void MonolithPowerInfo_ReleaseBGs(void);
static void MonolithPowerInfo_LoadGraphics(MonolithWork *work);
static void MonolithPowerInfo_CreateWindows(MonolithWork *work, MonolithPowerInfoWork *piw);
static void MonolithPowerInfo_FreeWindows(MonolithPowerInfoWork *piw);
static void MonolithPowerInfo_DrawTitle(MonolithWork *work, MonolithPowerInfoWork *piw);
static void MonolithPowerInfo_DrawEquipped(MonolithScreenParam *screen, MonolithWork *work, MonolithPowerInfoWork *piw);
static void MonolithPowerInfo_DrawDescription(MonolithScreenParam *screen, MonolithWork *work,
                                              MonolithPowerInfoWork *piw);
static int MonolithPowerInfo_FindEquipped(MonolithScreenParam *screen, u32 passPower);

const GameProcFunctions MONOLITH_POWER_INFO_PROC_FUNCTIONS = {
    MonolithPowerInfo_Init,
    MonolithPowerInfo_Main,
    MonolithPowerInfo_Exit,
};

static const BGSetup sMonolithPowerInfoBGSetupText = {
    0,
    0,
    0x800,
    0,
    BGRES_256x256,
    GX_BG_COLORMODE_16,
    GX_BG_SCRBASE(0x2000),
    GX_BG_CHARBASE(0x0c000),
    0x8000,
    GX_BG_EXTPLTT_01,
    2,
    GX_BG_AREAOVER_XLU,
    FALSE,
};

static const BGSetup sMonolithPowerInfoBGSetup = {
    0,
    0,
    0x800,
    0,
    BGRES_256x256,
    GX_BG_COLORMODE_16,
    GX_BG_SCRBASE(0x1000),
    GX_BG_CHARBASE(0x04000),
    0x8000,
    GX_BG_EXTPLTT_01,
    3,
    GX_BG_AREAOVER_XLU,
    FALSE,
};

static BOOL MonolithPowerInfo_Init(GameProc *proc, u32 *state, void *param, void *data) {
    MonolithScreenParam *screen = param;
    MonolithPowerInfoWork *piw;
    BOOL printing;
    int i;

    switch (*state) {
    case MONOLITH_POWER_INFO_INIT_SETUP:
        piw = GFL_ProcInitSubsystem(proc, sizeof(MonolithPowerInfoWork), HEAPID_MONOLITH);
        MI_CpuFill8(piw, 0, sizeof(MonolithPowerInfoWork));
        piw->shownPower = HIGH_LINK_POWER_NONE;
        MonolithPowerInfo_CreateBGs();
        MonolithPowerInfo_LoadGraphics(screen->work);
        MonolithPowerInfo_CreateWindows(screen->work, piw);
        MonolithPowerInfo_DrawTitle(screen->work, piw);
        MonolithPowerInfo_DrawEquipped(screen, screen->work, piw);
        (*state)++;
        break;
    case MONOLITH_POWER_INFO_INIT_WAIT_PRINT:
        piw = data;
        printing = FALSE;
        for (i = 0; i < MONOLITH_POWER_INFO_WINDOW_COUNT; i++) {
            PrintWindow_Flush(&piw->prints[i], screen->work->printQueue);
            if (PrintWindow_IsPrinted(&piw->prints[i]) == FALSE) {
                printing = TRUE;
            }
        }
        if (printing == FALSE) {
            GFL_BGSystemSetBGEnabled(MONOLITH_POWER_INFO_BG_TEXT, TRUE);
            GFL_BGSystemSetBGEnabled(MONOLITH_POWER_INFO_BG, TRUE);
            GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_OBJ, TRUE);
            return TRUE;
        }
        break;
    }
    return FALSE;
}

// PrintWindow_Flush as the library's inline most likely is: it also says whether the window's text has been sent,
// which is what this file alone uses. printsys.h's returns nothing
static inline BOOL MonolithPowerInfo_FlushWindow(PrintWindow *printWindow, PrintQueue *queue) {
    if (printWindow->flushPending) {
        if (!PrintQueue_IsBitmapPending(queue, BmpWindow_GetBitmap(printWindow->window))) {
            BmpWindow_FlushChar(printWindow->window);
            printWindow->flushPending = FALSE;
        }
    }
    return !printWindow->flushPending;
}

static BOOL MonolithPowerInfo_Main(GameProc *proc, u32 *state, void *param, void *data) {
    MonolithScreenParam *screen = param;
    MonolithPowerInfoWork *piw = data;
    u8 printed[MONOLITH_POWER_INFO_WINDOW_COUNT];
    int i;

    if (screen->endTop == TRUE) {
        return TRUE;
    }
    for (i = 0; i < MONOLITH_POWER_INFO_WINDOW_COUNT; i++) {
        printed[i] = MonolithPowerInfo_FlushWindow(&piw->prints[i], screen->work->printQueue);
    }
    if (PrintQueue_IsEmpty(screen->work->printQueue) == FALSE) {
        return FALSE;
    }
    if (*state == MONOLITH_POWER_INFO_SEQUENCE_MAIN) {
        if (screen->state->equipChanged == TRUE && printed[MONOLITH_POWER_INFO_WINDOW_EQUIPPED] == TRUE) {
            MonolithPowerInfo_DrawEquipped(screen, screen->work, piw);
            screen->state->equipChanged = FALSE;
        }
        if (screen->state->focusPower != piw->shownPower && printed[MONOLITH_POWER_INFO_WINDOW_DESCRIPTION] == TRUE) {
            MonolithPowerInfo_DrawDescription(screen, screen->work, piw);
            piw->shownPower = screen->state->focusPower;
        }
        return FALSE;
    }
    return FALSE;
}

static BOOL MonolithPowerInfo_Exit(GameProc *proc, u32 *state, void *param, void *data) {
    MonolithScreenParam *screen = param;
    MonolithPowerInfoWork *piw = data;

    if (PrintQueue_IsEmpty(screen->work->printQueue) == FALSE) {
        return FALSE;
    }
    GFL_BGSystemSetEnabledBGsA(GX_PLANEMASK_BG3);
    MonolithPowerInfo_FreeWindows(piw);
    MonolithPowerInfo_ReleaseBGs();
    GFL_ProcReleaseSubsystem(proc);
    return TRUE;
}

static void MonolithPowerInfo_CreateBGs(void) {
    GFL_BGSystemCreateBG(MONOLITH_POWER_INFO_BG_TEXT, &sMonolithPowerInfoBGSetupText, BGMODE_TEXT);
    GFL_BGSystemCreateBG(MONOLITH_POWER_INFO_BG, &sMonolithPowerInfoBGSetup, BGMODE_TEXT);
    GFL_BGSystemFillScriptArea(MONOLITH_POWER_INFO_BG_TEXT, 0, 0, 0, 32, 32, 17);
    GFL_BGSystemFillScriptArea(MONOLITH_POWER_INFO_BG, 0, 0, 0, 32, 32, 17);
}

static void MonolithPowerInfo_ReleaseBGs(void) {
    GFL_BGSystemSetBGEnabled(MONOLITH_POWER_INFO_BG_TEXT, FALSE);
    GFL_BGSystemSetBGEnabled(MONOLITH_POWER_INFO_BG, FALSE);
    GFL_BGSystemReleaseBG(MONOLITH_POWER_INFO_BG_TEXT);
    GFL_BGSystemReleaseBG(MONOLITH_POWER_INFO_BG);
}

static void MonolithPowerInfo_LoadGraphics(MonolithWork *work) {
    loadBGScreenToVramByFileNoReserveNegAlign(work->arc, 14, MONOLITH_POWER_INFO_BG, 0, 0, TRUE, HEAPID_MONOLITH);
    GFL_BGSystemLoadScript(MONOLITH_POWER_INFO_BG_TEXT);
    GFL_BGSystemLoadScript(MONOLITH_POWER_INFO_BG);
}

static void MonolithPowerInfo_CreateWindows(MonolithWork *work, MonolithPowerInfoWork *piw) {
    int i;

    piw->windows[MONOLITH_POWER_INFO_WINDOW_TITLE] =
        BmpWindow_CreateDynamic(MONOLITH_POWER_INFO_BG_TEXT, 2, 0, 28, 3, 13, TRUE);
    BmpWindow_FlushChar(piw->windows[MONOLITH_POWER_INFO_WINDOW_TITLE]);
    BmpWindow_FlushMap(piw->windows[MONOLITH_POWER_INFO_WINDOW_TITLE]);
    piw->windows[MONOLITH_POWER_INFO_WINDOW_EQUIPPED] =
        BmpWindow_CreateDynamic(MONOLITH_POWER_INFO_BG_TEXT, 2, 4, 28, 8, 13, TRUE);
    BmpWindow_FlushChar(piw->windows[MONOLITH_POWER_INFO_WINDOW_EQUIPPED]);
    BmpWindow_FlushMap(piw->windows[MONOLITH_POWER_INFO_WINDOW_EQUIPPED]);
    piw->windows[MONOLITH_POWER_INFO_WINDOW_DESCRIPTION] =
        BmpWindow_CreateDynamic(MONOLITH_POWER_INFO_BG_TEXT, 2, 15, 28, 9, 13, TRUE);
    BmpWindow_FlushChar(piw->windows[MONOLITH_POWER_INFO_WINDOW_DESCRIPTION]);
    BmpWindow_FlushMap(piw->windows[MONOLITH_POWER_INFO_WINDOW_DESCRIPTION]);
    for (i = 0; i < MONOLITH_POWER_INFO_WINDOW_COUNT; i++) {
        PrintWindow_Init(&piw->prints[i], piw->windows[i]);
    }
    GFL_BGSystemLoadScript(MONOLITH_POWER_INFO_BG_TEXT);
}

static void MonolithPowerInfo_FreeWindows(MonolithPowerInfoWork *piw) {
    int i;

    for (i = 0; i < MONOLITH_POWER_INFO_WINDOW_COUNT; i++) {
        BmpWindow_Free(piw->windows[i]);
    }
}

static void MonolithPowerInfo_DrawTitle(MonolithWork *work, MonolithPowerInfoWork *piw) {
    StringBuf *str = GFL_MessageDataLoadStringBufferNew(work->messageMonolith, 39);

    PrintWindow_PrintNoColor(&piw->prints[MONOLITH_POWER_INFO_WINDOW_TITLE], work->printQueue, 0, 4, str, work->font);
    GFL_StringBufFree(str);
}

// Draws the names of the equipped pass powers
static void MonolithPowerInfo_DrawEquipped(MonolithScreenParam *screen, MonolithWork *work,
                                           MonolithPowerInfoWork *piw) {
    BOOL drawn = FALSE;
    StringBuf *str;
    s16 i;

    GFL_BitmapFill(BmpWindow_GetBitmap(piw->windows[MONOLITH_POWER_INFO_WINDOW_EQUIPPED]), 0);
    for (i = 0; i < 3; i++) {
        u8 passPower = screen->state->equipped[i];

        if (passPower != HIGH_LINK_POWER_NONE) {
            PassPowerData *powers = work->passPowerData;

            str = GFL_MessageDataLoadStringBufferNew(work->messagePowerNames, powers[passPower].name);
            PrintWindow_PrintNoColor(&piw->prints[MONOLITH_POWER_INFO_WINDOW_EQUIPPED], work->printQueue, 0, i * 16,
                                     str, work->font);
            GFL_StringBufFree(str);
            drawn = TRUE;
        }
    }
    if (drawn == FALSE) {
        str = GFL_MessageDataLoadStringBufferNew(work->messageMonolith, 40);
        PrintWindow_PrintNoColor(&piw->prints[MONOLITH_POWER_INFO_WINDOW_EQUIPPED], work->printQueue, 0, 0, str,
                                 work->font);
        GFL_StringBufFree(str);
    }
}

// Draws the description of the pass power that the cursor is on, if it can be received or is equipped, and what is
// needed to unlock it otherwise
static void MonolithPowerInfo_DrawDescription(MonolithScreenParam *screen, MonolithWork *work,
                                              MonolithPowerInfoWork *piw) {
    u8 passPower = screen->state->focusPower;
    BOOL show = FALSE;
    StringBuf *info;
    StringBuf *format;
    StringBuf *str;
    PassPowerLevel *levels;
    u32 messageId;
    u32 level;

    GFL_BitmapFill(BmpWindow_GetBitmap(piw->windows[MONOLITH_POWER_INFO_WINDOW_DESCRIPTION]), 0);
    if (passPower != HIGH_LINK_POWER_NONE) {
        if (MonolithPowerInfo_FindEquipped(screen, passPower) != -1) {
            show = TRUE;
        }
        if (screen->state->focusPowerAvailability == MONOLITH_POWER_RECEIVABLE) {
            show = TRUE;
        }
        if (show == TRUE) {
            WordSetNumber(work->wordSet, 0, work->passPowerData[passPower].price, 4, 0, TRUE);
            info = GFL_MessageDataLoadStringBufferNew(work->messagePowerInfo, work->passPowerData[passPower].info);
            format = GFL_MessageDataLoadStringBufferNew(work->messageMonolith, 41);
            str = GFL_StringBufCreate(64, HEAPID_MONOLITH);
            GFL_WordSetFormatStringBuffer(work->wordSet, str, format);
            PrintWindow_PrintNoColor(&piw->prints[MONOLITH_POWER_INFO_WINDOW_DESCRIPTION], work->printQueue, 0, 4, info,
                                     work->font);
            PrintWindow_PrintNoColor(&piw->prints[MONOLITH_POWER_INFO_WINDOW_DESCRIPTION], work->printQueue, 112, 52,
                                     str, work->font);
            GFL_StringBufFree(info);
            GFL_StringBufFree(format);
            GFL_StringBufFree(str);
        } else {
            levels = MonolithTool_GetLevels(screen);
            if (work->passPowerData[passPower].level1 > levels->level1) {
                level = work->passPowerData[passPower].level1;
                messageId = 42;
            } else {
                level = work->passPowerData[passPower].level2;
                messageId = 43;
            }
            WordSetNumber(work->wordSet, 0, level, 3, 0, TRUE);
            WordSetNumber(work->wordSet, 1, levels->level1, 3, 0, TRUE);
            WordSetNumber(work->wordSet, 2, levels->level2, 3, 0, TRUE);
            format = GFL_MessageDataLoadStringBufferNew(work->messageMonolith, messageId);
            str = GFL_StringBufCreate(128, HEAPID_MONOLITH);
            GFL_WordSetFormatStringBuffer(work->wordSet, str, format);
            PrintWindow_PrintNoColor(&piw->prints[MONOLITH_POWER_INFO_WINDOW_DESCRIPTION], work->printQueue, 0, 4, str,
                                     work->font);
            GFL_StringBufFree(str);
            GFL_StringBufFree(format);
        }
    } else {
        BmpWindow_FlushChar(piw->windows[MONOLITH_POWER_INFO_WINDOW_DESCRIPTION]);
    }
}

// Which slot a pass power is equipped in, or -1
static int MonolithPowerInfo_FindEquipped(MonolithScreenParam *screen, u32 passPower) {
    int i;

    for (i = 0; i < 3; i++) {
        if (passPower == screen->state->equipped[i]) {
            return i;
        }
    }
    return -1;
}
