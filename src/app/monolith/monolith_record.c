// The Entralink monolith's mission records on the bottom screen: the Funfest missions hosted, joined and completed,
// the most participants and the best score, with the return button. The ROM gives no name for this file;
// monolith_record.c is a guess from its title, "MISSION RECORDS"

#include "types.h"
#include "app/monolith/monolith_record.h"
#include "app/monolith/monolith_tool.h"
#include "constants/sound.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "gfl/input/input_key.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/input/input_ui.h"
#include "gfl/task/task_proc_system.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/gx.h"
#include "system/game/game_data.h"
#include "system/game/game_system.h"
#include "system/save_data/save_data_save_control.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_word_set.h"

// The window slots, shared by their bitmap and print-window arrays
enum {
    MONOLITH_RECORD_WINDOW_TITLE = 0,
    MONOLITH_RECORD_WINDOW_HOSTED = 1,
    MONOLITH_RECORD_WINDOW_JOINED = 2,
    MONOLITH_RECORD_WINDOW_COMPLETED = 3,
    MONOLITH_RECORD_WINDOW_MOST_PARTICIPANTS = 4,
    MONOLITH_RECORD_WINDOW_TOP_SCORES = 5,
};

// The phases of this screen's initialization task
enum {
    MONOLITH_RECORD_INIT_SETUP = 0,
    MONOLITH_RECORD_INIT_WAIT_PRINT = 1,
};

// The BGs of the records' text and of their background
#define MONOLITH_RECORD_BG_TEXT 4
#define MONOLITH_RECORD_BG 6

// The title and the five records
#define MONOLITH_RECORD_WINDOW_COUNT 6

// Where the values end, from the left of their windows
#define MONOLITH_RECORD_VALUE_RIGHT 224

// How MonolithRecord_GetAlignOffset places a string
enum {
    MONOLITH_ALIGN_LEFT,
    MONOLITH_ALIGN_RIGHT,
    MONOLITH_ALIGN_CENTER,
};

enum {
    MONOLITH_RECORD_SEQUENCE_INPUT,
    MONOLITH_RECORD_SEQUENCE_RETURN,
};

typedef struct {
    BmpWindow *windows[MONOLITH_RECORD_WINDOW_COUNT];
    PrintWindow prints[MONOLITH_RECORD_WINDOW_COUNT];
    MonolithReturnButton returnButton;
} MonolithRecordWork;

static BOOL MonolithRecord_Init(GameProc *proc, u32 *state, void *param, void *work);
static BOOL MonolithRecord_Main(GameProc *proc, u32 *state, void *param, void *work);
static BOOL MonolithRecord_Exit(GameProc *proc, u32 *state, void *param, void *work);
static void MonolithRecord_CreateBGs(void);
static void MonolithRecord_ReleaseBGs(void);
static void MonolithRecord_LoadScreen(MonolithWork *work);
static void MonolithRecord_CreateWindows(MonolithWork *work, MonolithRecordWork *rw);
static void MonolithRecord_FreeWindows(MonolithRecordWork *rw);
static void MonolithRecord_Draw(MonolithScreenParam *screen, MonolithWork *work, MonolithRecordWork *rw);
static void MonolithRecord_CreateReturnButton(MonolithScreenParam *screen, MonolithRecordWork *rw);
static void MonolithRecord_DeleteReturnButton(MonolithRecordWork *rw);
static void MonolithRecord_UpdateReturnButton(MonolithRecordWork *rw);
static u16 MonolithRecord_GetAlignOffset(StringBuf *str, Font *font, int align);

static const TouchRect sMonolithRecordTouchRects[] = {
    { 172, 188, 232, 248 },
    { TOUCH_RECT_END, 0, 0, 0 },
};

// The messages of the title, the records' labels and their values, which nothing reads
const u16 MonolithRecord_UnusedMessageIds[] = { 4, 12, 13, 11, 14, 15, 17, 18, 16, 19, 20, 0 };

// Reconstructed, not known from the ROM: MWCC puts the table with the touch rectangles in .rodata, as the original has
// it, only when some code refers to it, even code it never emits. Nothing calls this
static inline const u16 *MonolithRecord_GetUnusedMessageIds(void) {
    return MonolithRecord_UnusedMessageIds;
}

const GameProcFunctions MONOLITH_RECORD_PROC_FUNCTIONS = {
    MonolithRecord_Init,
    MonolithRecord_Main,
    MonolithRecord_Exit,
};

// The setups of MONOLITH_RECORD_BG_TEXT and MONOLITH_RECORD_BG. One array: two setups would be laid out ahead of the
// proc table, where the ROM has them after it
static const BGSetup sMonolithRecordBGSetups[2] = {
    { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x1000), GX_BG_CHARBASE(0x0c000), 0x8000,
      GX_BG_EXTPLTT_01, 2, GX_BG_AREAOVER_XLU, FALSE },
    { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x2000), GX_BG_CHARBASE(0x04000), 0x8000,
      GX_BG_EXTPLTT_01, 3, GX_BG_AREAOVER_XLU, FALSE },
};

static BOOL MonolithRecord_Init(GameProc *proc, u32 *state, void *param, void *data) {
    MonolithScreenParam *screen = param;
    MonolithRecordWork *rw;
    BOOL printing;
    int i;

    switch (*state) {
    case MONOLITH_RECORD_INIT_SETUP:
        rw = GFL_ProcInitSubsystem(proc, sizeof(MonolithRecordWork), HEAPID_MONOLITH);
        MI_CpuFill8(rw, 0, sizeof(MonolithRecordWork));
        MonolithRecord_CreateBGs();
        MonolithRecord_LoadScreen(screen->work);
        MonolithRecord_CreateWindows(screen->work, rw);
        MonolithRecord_CreateReturnButton(screen, rw);
        MonolithRecord_Draw(screen, screen->work, rw);
        (*state)++;
        break;
    case MONOLITH_RECORD_INIT_WAIT_PRINT:
        rw = data;
        printing = FALSE;
        for (i = 0; i < MONOLITH_RECORD_WINDOW_COUNT; i++) {
            PrintWindow_Flush(&rw->prints[i], screen->work->printQueue);
            if (PrintWindow_IsPrinted(&rw->prints[i]) == FALSE) {
                printing = TRUE;
            }
        }
        if (printing == FALSE) {
            GFL_BGSystemSetBGEnabled(MONOLITH_RECORD_BG_TEXT, TRUE);
            GFL_BGSystemSetBGEnabled(MONOLITH_RECORD_BG, TRUE);
            GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_OBJ, TRUE);
            return TRUE;
        }
        break;
    }
    return FALSE;
}

static BOOL MonolithRecord_Main(GameProc *proc, u32 *state, void *param, void *data) {
    MonolithScreenParam *screen = param;
    MonolithRecordWork *rw = data;
    int i;
    u32 pressed;

    if (screen->exiting == TRUE) {
        return TRUE;
    }
    for (i = 0; i < MONOLITH_RECORD_WINDOW_COUNT; i++) {
        PrintWindow_Flush(&rw->prints[i], screen->work->printQueue);
    }
    MonolithRecord_UpdateReturnButton(rw);
    switch (*state) {
    case MONOLITH_RECORD_SEQUENCE_INPUT:
        pressed = GCTX_HIDGetPressedKeys();
        if (GFL_HIDGetTouchPressedRect(sMonolithRecordTouchRects) != TOUCH_RECT_NONE || (pressed & PAD_BUTTON_B)) {
            MonolithTool_PressReturnButton(&rw->returnButton);
            if (pressed & PAD_BUTTON_B) {
                GCTX_HIDSetUsingTouch(FALSE);
            } else {
                GCTX_HIDSetUsingTouch(TRUE);
            }
            GFL_SoundSEPlay(SEQ_SE_CANCEL1);
            (*state)++;
        }
        break;
    case MONOLITH_RECORD_SEQUENCE_RETURN:
        if (MonolithTool_IsReturnButtonBlinking(&rw->returnButton) == FALSE) {
            screen->next = MONOLITH_SCREEN_MENU;
            screen->state->menuCursor = MONOLITH_MENU_RECORDS;
            return TRUE;
        }
        break;
    }
    return FALSE;
}

static BOOL MonolithRecord_Exit(GameProc *proc, u32 *state, void *param, void *data) {
    MonolithScreenParam *screen = param;
    MonolithRecordWork *rw = data;

    if (PrintQueue_IsEmpty(screen->work->printQueue) == FALSE) {
        return FALSE;
    }
    GFL_BGSystemSetEnabledBGsB(GX_PLANEMASK_BG3);
    MonolithRecord_DeleteReturnButton(rw);
    MonolithRecord_FreeWindows(rw);
    MonolithRecord_ReleaseBGs();
    GFL_ProcReleaseSubsystem(proc);
    return TRUE;
}

static void MonolithRecord_CreateBGs(void) {
    GFL_BGSystemCreateBG(MONOLITH_RECORD_BG_TEXT, &sMonolithRecordBGSetups[0], BGMODE_TEXT);
    GFL_BGSystemCreateBG(MONOLITH_RECORD_BG, &sMonolithRecordBGSetups[1], BGMODE_TEXT);
    GFL_BGSystemFillScriptArea(MONOLITH_RECORD_BG_TEXT, 0, 0, 0, 32, 32, 17);
    GFL_BGSystemFillScriptArea(MONOLITH_RECORD_BG, 0, 0, 0, 32, 32, 17);
}

static void MonolithRecord_ReleaseBGs(void) {
    GFL_BGSystemSetBGEnabled(MONOLITH_RECORD_BG_TEXT, FALSE);
    GFL_BGSystemSetBGEnabled(MONOLITH_RECORD_BG, FALSE);
    GFL_BGSystemReleaseBG(MONOLITH_RECORD_BG_TEXT);
    GFL_BGSystemReleaseBG(MONOLITH_RECORD_BG);
}

static void MonolithRecord_LoadScreen(MonolithWork *work) {
    loadBGScreenToVramByFileNoReserveNegAlign(work->arc, 5, MONOLITH_RECORD_BG, 0, 0, TRUE, HEAPID_MONOLITH);
    GFL_BGSystemLoadScript(MONOLITH_RECORD_BG);
    GFL_BGSystemLoadScript(MONOLITH_RECORD_BG_TEXT);
}

static void MonolithRecord_CreateWindows(MonolithWork *work, MonolithRecordWork *rw) {
    int i;

    rw->windows[MONOLITH_RECORD_WINDOW_TITLE] = BmpWindow_CreateDynamic(MONOLITH_RECORD_BG_TEXT, 2, 0, 30, 3, 13, TRUE);
    BmpWindow_FlushChar(rw->windows[MONOLITH_RECORD_WINDOW_TITLE]);
    BmpWindow_FlushMap(rw->windows[MONOLITH_RECORD_WINDOW_TITLE]);
    rw->windows[MONOLITH_RECORD_WINDOW_HOSTED] =
        BmpWindow_CreateDynamic(MONOLITH_RECORD_BG_TEXT, 2, 5, 30, 2, 13, TRUE);
    BmpWindow_FlushChar(rw->windows[MONOLITH_RECORD_WINDOW_HOSTED]);
    BmpWindow_FlushMap(rw->windows[MONOLITH_RECORD_WINDOW_HOSTED]);
    rw->windows[MONOLITH_RECORD_WINDOW_JOINED] =
        BmpWindow_CreateDynamic(MONOLITH_RECORD_BG_TEXT, 2, 7, 30, 2, 13, TRUE);
    BmpWindow_FlushChar(rw->windows[MONOLITH_RECORD_WINDOW_JOINED]);
    BmpWindow_FlushMap(rw->windows[MONOLITH_RECORD_WINDOW_JOINED]);
    rw->windows[MONOLITH_RECORD_WINDOW_COMPLETED] =
        BmpWindow_CreateDynamic(MONOLITH_RECORD_BG_TEXT, 2, 9, 30, 4, 13, TRUE);
    BmpWindow_FlushChar(rw->windows[MONOLITH_RECORD_WINDOW_COMPLETED]);
    BmpWindow_FlushMap(rw->windows[MONOLITH_RECORD_WINDOW_COMPLETED]);
    rw->windows[MONOLITH_RECORD_WINDOW_MOST_PARTICIPANTS] =
        BmpWindow_CreateDynamic(MONOLITH_RECORD_BG_TEXT, 2, 14, 30, 2, 13, TRUE);
    BmpWindow_FlushChar(rw->windows[MONOLITH_RECORD_WINDOW_MOST_PARTICIPANTS]);
    BmpWindow_FlushMap(rw->windows[MONOLITH_RECORD_WINDOW_MOST_PARTICIPANTS]);
    rw->windows[MONOLITH_RECORD_WINDOW_TOP_SCORES] =
        BmpWindow_CreateDynamic(MONOLITH_RECORD_BG_TEXT, 2, 16, 30, 2, 13, TRUE);
    BmpWindow_FlushChar(rw->windows[MONOLITH_RECORD_WINDOW_TOP_SCORES]);
    BmpWindow_FlushMap(rw->windows[MONOLITH_RECORD_WINDOW_TOP_SCORES]);
    for (i = 0; i < MONOLITH_RECORD_WINDOW_COUNT; i++) {
        PrintWindow_Init(&rw->prints[i], rw->windows[i]);
    }
    GFL_BGSystemLoadScript(MONOLITH_RECORD_BG_TEXT);
}

static void MonolithRecord_FreeWindows(MonolithRecordWork *rw) {
    int i;

    for (i = 0; i < MONOLITH_RECORD_WINDOW_COUNT; i++) {
        BmpWindow_Free(rw->windows[i]);
    }
}

static void MonolithRecord_Draw(MonolithScreenParam *screen, MonolithWork *work, MonolithRecordWork *rw) {
    FunfestSave *records;
    StringBuf *str;
    StringBuf *expanded;
    u32 value;
    u16 width;

    MonolithTool_GetPlayerInfo(screen);
    records = FunfestRecords_GetFromSave(GameData_GetSaveControl(GSYS_GetGameData(screen->param->gsys)));
    MonolithTool_GetLevels(screen);
    str = GFL_StringBufCreate(256, HEAPID_MONOLITH);
    expanded = GFL_StringBufCreate(256, HEAPID_MONOLITH);
    GFL_MessageDataLoadStringBuffer(work->messageMonolith, 4, str);
    PrintWindow_PrintNoColor(&rw->prints[MONOLITH_RECORD_WINDOW_TITLE], work->printQueue, 0, 4, str, work->font);
    GFL_MessageDataLoadStringBuffer(work->messageMonolith, 12, str);
    PrintWindow_PrintNoColor(&rw->prints[MONOLITH_RECORD_WINDOW_HOSTED], work->printQueue, 0, 0, str, work->font);
    value = FunfestRecords_GetHosted(records);
    GFL_MessageDataLoadStringBuffer(work->messageMonolith, 17, str);
    WordSetNumber(work->wordSet, 0, value, 4, 0, TRUE);
    GFL_WordSetFormatStringBuffer(work->wordSet, expanded, str);
    width = MonolithRecord_GetAlignOffset(expanded, work->font, MONOLITH_ALIGN_RIGHT);
    PrintWindow_PrintNoColor(&rw->prints[MONOLITH_RECORD_WINDOW_HOSTED], work->printQueue,
                             MONOLITH_RECORD_VALUE_RIGHT - width, 0, expanded, work->font);
    GFL_MessageDataLoadStringBuffer(work->messageMonolith, 13, str);
    PrintWindow_PrintNoColor(&rw->prints[MONOLITH_RECORD_WINDOW_JOINED], work->printQueue, 0, 0, str, work->font);
    value = FunfestRecords_GetJoined(records);
    GFL_MessageDataLoadStringBuffer(work->messageMonolith, 18, str);
    WordSetNumber(work->wordSet, 0, value, 4, 0, TRUE);
    GFL_WordSetFormatStringBuffer(work->wordSet, expanded, str);
    width = MonolithRecord_GetAlignOffset(expanded, work->font, MONOLITH_ALIGN_RIGHT);
    PrintWindow_PrintNoColor(&rw->prints[MONOLITH_RECORD_WINDOW_JOINED], work->printQueue,
                             MONOLITH_RECORD_VALUE_RIGHT - width, 0, expanded, work->font);
    GFL_MessageDataLoadStringBuffer(work->messageMonolith, 11, str);
    PrintWindow_PrintNoColor(&rw->prints[MONOLITH_RECORD_WINDOW_COMPLETED], work->printQueue, 0, 0, str, work->font);
    value = FunfestRecords_GetCompleted(records);
    GFL_MessageDataLoadStringBuffer(work->messageMonolith, 16, str);
    WordSetNumber(work->wordSet, 0, value, 4, 0, TRUE);
    GFL_WordSetFormatStringBuffer(work->wordSet, expanded, str);
    width = MonolithRecord_GetAlignOffset(expanded, work->font, MONOLITH_ALIGN_RIGHT);
    PrintWindow_PrintNoColor(&rw->prints[MONOLITH_RECORD_WINDOW_COMPLETED], work->printQueue,
                             MONOLITH_RECORD_VALUE_RIGHT - width, 0, expanded, work->font);
    GFL_MessageDataLoadStringBuffer(work->messageMonolith, 14, str);
    PrintWindow_PrintNoColor(&rw->prints[MONOLITH_RECORD_WINDOW_MOST_PARTICIPANTS], work->printQueue, 0, 0, str,
                             work->font);
    value = FunfestRecords_GetMostParticipants(records);
    GFL_MessageDataLoadStringBuffer(work->messageMonolith, 19, str);
    WordSetNumber(work->wordSet, 0, value, 4, 0, TRUE);
    GFL_WordSetFormatStringBuffer(work->wordSet, expanded, str);
    width = MonolithRecord_GetAlignOffset(expanded, work->font, MONOLITH_ALIGN_RIGHT);
    PrintWindow_PrintNoColor(&rw->prints[MONOLITH_RECORD_WINDOW_MOST_PARTICIPANTS], work->printQueue,
                             MONOLITH_RECORD_VALUE_RIGHT - width, 0, expanded, work->font);
    GFL_MessageDataLoadStringBuffer(work->messageMonolith, 15, str);
    PrintWindow_PrintNoColor(&rw->prints[MONOLITH_RECORD_WINDOW_TOP_SCORES], work->printQueue, 0, 0, str, work->font);
    value = FunfestRecords_GetTopScores(records);
    GFL_MessageDataLoadStringBuffer(work->messageMonolith, 20, str);
    WordSetNumber(work->wordSet, 0, value, 4, 0, TRUE);
    GFL_WordSetFormatStringBuffer(work->wordSet, expanded, str);
    width = MonolithRecord_GetAlignOffset(expanded, work->font, MONOLITH_ALIGN_RIGHT);
    PrintWindow_PrintNoColor(&rw->prints[MONOLITH_RECORD_WINDOW_TOP_SCORES], work->printQueue,
                             MONOLITH_RECORD_VALUE_RIGHT - width, 0, expanded, work->font);
    GFL_StringBufFree(str);
    GFL_StringBufFree(expanded);
}

static void MonolithRecord_CreateReturnButton(MonolithScreenParam *screen, MonolithRecordWork *rw) {
    MonolithTool_CreateReturnButton(screen->work, &rw->returnButton);
}

static void MonolithRecord_DeleteReturnButton(MonolithRecordWork *rw) {
    MonolithTool_DeleteReturnButton(&rw->returnButton);
}

static void MonolithRecord_UpdateReturnButton(MonolithRecordWork *rw) {
    MonolithTool_UpdateReturnButton(&rw->returnButton);
}

// How far from the left a string's start goes for an alignment, or how far from the right
static u16 MonolithRecord_GetAlignOffset(StringBuf *str, Font *font, int align) {
    if (align == MONOLITH_ALIGN_RIGHT) {
        return GFL_FontGetBlockWidth(str, font, 0);
    }
    if (align == MONOLITH_ALIGN_CENTER) {
        return GFL_FontGetBlockWidth(str, font, 0) / 2;
    }
    return 0;
}
