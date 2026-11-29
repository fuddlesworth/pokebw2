#include "types.h"
#include "app/ui/ui_frame_list.h"
#include "app/ui/ui_scene.h"
#include "constants/arc.h"
#include "constants/sound.h"
#include "constants/text_banks.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_key.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/input/input_ui.h"
#include "gfl/task/task_gf_overlay.h"
#include "gfl/task/task_proc_system.h"
#include "gfl/task/task_tcb_list.h"
#include "gfl/text/text_message_data.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_app_key_cursor.h"
#include "system/ui/ui_app_print_system_common.h"
#include "system/ui/ui_app_task_menu.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_wipe.h"
#include "system/ui/ui_word_set.h"
#include "tournament/world_tournament/world_tournament_download.h"
#include "tournament/world_tournament/world_tournament_download_graphic.h"
#include "tournament/world_tournament/world_tournament_download_local.h"
#include "tournament/world_tournament/world_tournament_download_save.h"
#include "tournament/world_tournament/world_tournament_download_util.h"

// Key changes distinguish tab selection, a page button and a jump to either end.
enum {
    T_DOWNLOAD_DETAIL_KEY_INPUT_NONE = 0,
    T_DOWNLOAD_DETAIL_KEY_INPUT_TAB = 1,
    T_DOWNLOAD_DETAIL_KEY_INPUT_PAGE = 2,
    T_DOWNLOAD_DETAIL_KEY_INPUT_JUMP = 3,
};

// Touch changes redraw a page, or drag the page scroll bar.
enum {
    T_DOWNLOAD_DETAIL_TOUCH_INPUT_NONE = 0,
    T_DOWNLOAD_DETAIL_TOUCH_INPUT_CHANGED = 1,
    T_DOWNLOAD_DETAIL_TOUCH_INPUT_DRAG = 2,
};

// Buttons processed by either details input handler.
enum {
    T_DOWNLOAD_DETAIL_BUTTON_NONE = 0,
    T_DOWNLOAD_DETAIL_BUTTON_BACK = 1,
    T_DOWNLOAD_DETAIL_BUTTON_PREVIOUS_PAGE = 2,
    T_DOWNLOAD_DETAIL_BUTTON_NEXT_PAGE = 3,
};

// The details screen's touch controls, in its rectangle table order.
enum {
    T_DOWNLOAD_DETAIL_TOUCH_BACK = 1,
    T_DOWNLOAD_DETAIL_TOUCH_NEXT_PAGE = 2,
    T_DOWNLOAD_DETAIL_TOUCH_PREVIOUS_PAGE = 3,
    T_DOWNLOAD_DETAIL_TOUCH_POKEMON_TAB = 4,
    T_DOWNLOAD_DETAIL_TOUCH_ITEMS_TAB = 5,
    T_DOWNLOAD_DETAIL_TOUCH_MOVES_TAB = 6,
    T_DOWNLOAD_DETAIL_TOUCH_SCROLL_BAR = 7,
};

// The saved screen sequence; these values share wk->seq with the other screens.
enum {
    T_DOWNLOAD_SAVED_INIT = 0,
    T_DOWNLOAD_SAVED_WAIT_INTRO = 10,
    T_DOWNLOAD_SAVED_INPUT = 100,
    T_DOWNLOAD_SAVED_WAIT_CLOSE_BUTTON = 110,
    T_DOWNLOAD_SAVED_WAIT_CLOSE_MENU = 115,
    T_DOWNLOAD_SAVED_WAIT_BUTTON = 120,
    T_DOWNLOAD_SAVED_WAIT_PRINT = 130,
    T_DOWNLOAD_SAVED_OPEN_ACTION_MENU = 200,
    T_DOWNLOAD_SAVED_WAIT_DELETE_MENU = 210,
    T_DOWNLOAD_SAVED_WAIT_DETAILS_MENU = 220,
    T_DOWNLOAD_SAVED_WAIT_DELETE_CONFIRM = 240,
    T_DOWNLOAD_SAVED_RETURN_RECEIVED = 300,
    T_DOWNLOAD_SAVED_OPEN_DETAILS = 310,
    T_DOWNLOAD_SAVED_WAIT_DELETED_MESSAGE = 400,
    T_DOWNLOAD_SAVED_START_FREE_SAVE = 405,
    T_DOWNLOAD_SAVED_START_SELECTED_SAVE = 410,
    T_DOWNLOAD_SAVED_WAIT_SAVE = 500,
    T_DOWNLOAD_SAVED_WAIT_SAVED_MESSAGE = 510,
};

// The received screen sequence; these values share wk->seq with the other screens.
enum {
    T_DOWNLOAD_RECEIVED_INIT = 0,
    T_DOWNLOAD_RECEIVED_WAIT_LIST = 5,
    T_DOWNLOAD_RECEIVED_WAIT_INTRO = 10,
    T_DOWNLOAD_RECEIVED_INPUT = 100,
    T_DOWNLOAD_RECEIVED_WAIT_CLOSE_BUTTON = 110,
    T_DOWNLOAD_RECEIVED_WAIT_CLOSE_MENU = 115,
    T_DOWNLOAD_RECEIVED_WAIT_ARROW = 120,
    T_DOWNLOAD_RECEIVED_WAIT_PRINT = 130,
    T_DOWNLOAD_RECEIVED_OPEN_ACTION_MENU = 200,
    T_DOWNLOAD_RECEIVED_WAIT_ACTION_MENU = 210,
    T_DOWNLOAD_RECEIVED_SHOW_ALREADY_SAVED = 230,
    T_DOWNLOAD_RECEIVED_WAIT_ALREADY_SAVED = 240,
    T_DOWNLOAD_RECEIVED_OPEN_DETAILS = 300,
    T_DOWNLOAD_RECEIVED_OPEN_SAVE_SLOTS = 400,
};

// The detail screen sequence; these values share wk->seq with the other screens.
enum {
    T_DOWNLOAD_DETAIL_INIT = 0,
    T_DOWNLOAD_DETAIL_INPUT = 100,
    T_DOWNLOAD_DETAIL_WAIT_BACK_BUTTON = 110,
    T_DOWNLOAD_DETAIL_WAIT_PREVIOUS_BUTTON = 120,
    T_DOWNLOAD_DETAIL_WAIT_NEXT_BUTTON = 130,
    T_DOWNLOAD_DETAIL_RETURN = 300,
};

// The select screen sequence; these values share wk->seq with the other screens.
enum {
    T_DOWNLOAD_SELECT_INIT = 0,
    T_DOWNLOAD_SELECT_WAIT_INTRO = 10,
    T_DOWNLOAD_SELECT_INPUT = 100,
    T_DOWNLOAD_SELECT_WAIT_CLOSE_BUTTON = 110,
    T_DOWNLOAD_SELECT_WAIT_BUTTON = 120,
    T_DOWNLOAD_SELECT_WAIT_PRINT = 130,
    T_DOWNLOAD_SELECT_OPEN_ACTION_MENU = 200,
    T_DOWNLOAD_SELECT_WAIT_ACTION_MENU = 210,
    T_DOWNLOAD_SELECT_OPEN_DETAILS = 300,
    T_DOWNLOAD_SELECT_EMPTY = 500,
};

// The Pokémon World Tournament's downloaded tournaments: the tournaments received over Wi-Fi, which can be saved in one
// of the save's three slots, the tournaments in the slots, and the details of one. The name is ours, after the ROM's
// "t_download_graphic.c" and "t_download_save.c". Each screen steps through its own seq: 0 starts it, 100 is its main
// loop and 10000 ends the process

#define T_DOWNLOAD_SEQ_END 10000

// The bits of the work's flags
// The save has no tournament
#define T_DOWNLOAD_FLAG_NO_SAVED 0x1
// The details are to be printed again
#define T_DOWNLOAD_FLAG_REDRAW 0x200
#define T_DOWNLOAD_FLAG_RECEIVED_SHOWN 0x400
#define T_DOWNLOAD_FLAG_SELECT_SHOWN 0x800
#define T_DOWNLOAD_FLAG_SELECTED 0x4000
#define T_DOWNLOAD_FLAG_PAGE 0x8000
// Entering the saved screen saves directly into the first free slot.
#define T_DOWNLOAD_FLAG_SAVE_TO_FREE_SLOT 0x10000
#define T_DOWNLOAD_FLAG_SAVED 0x20000
// Returning from details resumes the saved screen without its initial prompt.
#define T_DOWNLOAD_FLAG_RESUMING_SAVED 0x40000
#define T_DOWNLOAD_FLAG_SELECT_MOVED 0x100000
#define T_DOWNLOAD_FLAG_SAVED_MOVED 0x200000
// The page of the tab can't change, as it has only one
#define T_DOWNLOAD_FLAG_ONE_PAGE 0x400000
#define T_DOWNLOAD_FLAG_TAB 0x800000
#define T_DOWNLOAD_FLAG_LIST_PRINTED 0x1000000

// How a button was pressed
enum {
    T_DOWNLOAD_INPUT_KEY = 1,
    T_DOWNLOAD_INPUT_TOUCH,
};

static BOOL TDownload_Init(GameProc *proc, u32 *state, void *param, void *work);
static BOOL TDownload_Exit(GameProc *proc, u32 *state, void *param, void *work);
static BOOL TDownload_Main(GameProc *proc, u32 *state, void *param, void *work);
static void TDownload_InitWork(TDownloadWork *wk);
static void TDownload_Update(TDownloadWork *wk);
static void TDownload_ExitWork(TDownloadWork *wk);
static void TDownload_InitMode(TDownloadWork *wk);
static void TDownload_RunMode(TDownloadWork *wk);
static void TDownload_FlushWindows(TDownloadWork *wk);
static void TDownload_InitSelect(TDownloadWork *wk);
static void TDownload_SelectMain(TDownloadWork *wk);
static BOOL TDownload_SelectTouch(TDownloadWork *wk);
static BOOL TDownload_SelectKeys(TDownloadWork *wk);
static BOOL TDownload_WaitInput(TDownloadWork *wk);
static void TDownload_Select(TDownloadWork *wk);
static void TDownload_ExitSelect(TDownloadWork *wk);
static void TDownload_InitDetail(TDownloadWork *wk);
static void TDownload_DetailMain(TDownloadWork *wk);
static BOOL TDownload_DetailTouch(TDownloadWork *wk);
static BOOL TDownload_DetailKeys(TDownloadWork *wk);
static void TDownload_Detail(TDownloadWork *wk);
static void TDownload_ExitDetail(TDownloadWork *wk);
static void TDownload_InitReceived(TDownloadWork *wk);
static void TDownload_ReceivedMain(TDownloadWork *wk);
static BOOL TDownload_ReceivedTouch(TDownloadWork *wk);
static BOOL TDownload_ReceivedKeys(TDownloadWork *wk);
static void TDownload_Received(TDownloadWork *wk);
static void TDownload_ExitReceived(TDownloadWork *wk);
static void TDownload_InitSaved(TDownloadWork *wk);
static void TDownload_SavedMain(TDownloadWork *wk);
static BOOL TDownload_SavedTouch(TDownloadWork *wk);
static BOOL TDownload_SavedKeys(TDownloadWork *wk);
static void TDownload_Saved(TDownloadWork *wk);
static void TDownload_ExitSaved(TDownloadWork *wk);

const GameProcFunctions T_DOWNLOAD_PROC_FUNCTIONS = {
    TDownload_Init,
    TDownload_Main,
    TDownload_Exit,
};

static void (*sTDownloadModeInits[T_DOWNLOAD_MODE_COUNT])(TDownloadWork *wk) = {
    TDownload_InitSaved,
    TDownload_InitReceived,
    TDownload_InitSelect,
    TDownload_InitDetail,
};

static void (*sTDownloadModeMains[T_DOWNLOAD_MODE_COUNT])(TDownloadWork *wk) = {
    TDownload_Saved,
    TDownload_Received,
    TDownload_Select,
    TDownload_Detail,
};

static BOOL TDownload_Init(GameProc *proc, u32 *state, void *param, void *work) {
    TDownloadWork *wk;

    GFL_OvlLoad(OVERLAY_APP_UI);
    GFL_HeapCreateChild(HEAPID_USER, HEAPID_WBT_RECORD, 0x40000);
    wk = GFL_ProcInitSubsystem(proc, sizeof(TDownloadWork), HEAPID_WBT_RECORD);
    MI_CpuFill8(wk, 0, sizeof(TDownloadWork));
    wk->heapId = HEAPID_WBT_RECORD;
    wk->param = param;
    wk->graphic = TDownloadGraphic_Create(0, wk->heapId);
    wk->font = GFL_FontCreate(ARCID_FONT, 0, 0, FALSE, wk->heapId);
    wk->wordSet = GFL_WordSetSystemCreate(8, 40, wk->heapId);
    wk->msgData[0] = GFL_MsgSysLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_WORLD_TOURNAMENT_DOWNLOAD, wk->heapId);
    wk->msgData[1] = NULL;
    wk->printQueue = PrintQueue_CreateDefault(wk->heapId);
    wk->tcbEx = GFL_TCBExMgrCreate(wk->heapId, wk->heapId, 32, 32);
    wk->stream = NULL;
    wk->streamStr = NULL;
    wk->waitIcon = NULL;
    TDownload_InitWork(wk);
    GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, 0, 6, 1, wk->heapId);
    return TRUE;
}

static BOOL TDownload_Exit(GameProc *proc, u32 *state, void *param, void *work) {
    TDownloadWork *wk = work;
    HeapID heapId;
    int i;

    TDownload_ExitWork(wk);
    TDownloadSave_FreeSaved(wk);
    KeyCursor_Free(wk->keyCursor);
    AppTaskMenuRes_Free(wk->taskMenuRes);
    for (i = 0; i < 2; i++) {
        if (wk->msgData[i] != NULL) {
            GFL_MsgDataFree(wk->msgData[i]);
            wk->msgData[i] = NULL;
        }
    }
    TDownloadSave_FreeWaitIcon(wk);
    PrintQueue_Free(wk->printQueue);
    GFL_WordSetSystemFree(wk->wordSet);
    GFL_FontFree(wk->font);
    GFL_TCBExMgrFree(wk->tcbEx);
    TDownloadGraphic_Delete(wk->graphic);
    heapId = wk->heapId;
    GFL_ProcReleaseSubsystem(proc);
    GFL_HeapDelete(heapId);
    GFL_OvlUnload(OVERLAY_APP_UI);
    return TRUE;
}

enum {
    STEP_WAIT_WIPE_IN,
    STEP_WAIT_SEQ_END,
    STEP_WIPE_OUT,
    STEP_WAIT_WIPE_OUT,
};

static BOOL TDownload_Main(GameProc *proc, u32 *state, void *param, void *work) {
    TDownloadWork *wk = work;

    switch (*state) {
    case STEP_WAIT_WIPE_IN:
        if (GFL_WipeIsFinished()) {
            (*state)++;
        }
        break;
    case STEP_WAIT_SEQ_END:
        if (wk->seq == T_DOWNLOAD_SEQ_END && PrintQueue_IsEmpty(wk->printQueue) == TRUE) {
            (*state)++;
        }
        break;
    case STEP_WIPE_OUT:
        GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, 0, 6, 1, wk->heapId);
        (*state)++;
        break;
    case STEP_WAIT_WIPE_OUT:
        if (GFL_WipeIsFinished()) {
            return TRUE;
        }
        break;
    }
    TDownload_Update(wk);
    GFL_TCBExMgrUpdate(wk->tcbEx);
    TDownloadSave_UpdateWaitIcon(wk);
    TDownload_FlushWindows(wk);
    TDownloadGraphic_Main(wk->graphic);
    TDownloadGraphic_Begin3D(wk->graphic);
    TDownloadGraphic_End3D(wk->graphic);
    return FALSE;
}

static void TDownload_InitWork(TDownloadWork *wk) {
    int i;

    wk->seq = 0;
    wk->mode = wk->param->mode;
    wk->flags = 0;
    wk->objFlags = 0;
    wk->bgScroll = 0;
    wk->listCount = 0;
    wk->mapFlushMask = 0;
    wk->saveFlags = 0;
    wk->copySrc = 0;
    wk->copyDest = 0;
    wk->slotPos = 0;
    wk->slotCursor = 0;
    for (i = 0; i < 3; i++) {
        wk->listPos[i] = 0;
        wk->listCursor[i] = 0;
        wk->listScroll[i] = 0;
    }
    for (i = 0; i < T_DOWNLOAD_TABS; i++) {
        wk->itemCount[i] = 0;
        wk->pageCount[i] = 0;
        wk->page[i] = 0;
    }
    wk->lastSlot = -1;
    wk->palAnimCount = 0;
    wk->tab = T_DOWNLOAD_TAB_BANNED_POKEMON;
    wk->returnMode = -1;
    wk->seqAfterList = 0;
    for (i = 0; i < T_DOWNLOAD_WINDOW_COUNT; i++) {
        wk->windows[i].window = NULL;
    }
    wk->list = NULL;
    wk->record = NULL;
    for (i = 0; i < T_DOWNLOAD_SAVE_SLOTS; i++) {
        wk->savedData[i] = NULL;
    }
    wk->objPos = GFL_ArcSysReadHeapNew(ARCID_T_DOWNLOAD, 16, wk->heapId);
    wk->unk284 = NULL;
    for (i = 0; i < T_DOWNLOAD_RECEIVED_MAX; i++) {
        wk->receivedData[i] = NULL;
    }
    wk->slotCount = TDownloadSave_LoadSaved(wk);
    wk->slotPos = TDownloadSave_FindSlot(wk, 0);
    wk->receivedCount = 0;
    if (wk->mode == T_DOWNLOAD_MODE_RECEIVED) {
        wk->receivedCount = TDownloadSave_LoadDownloaded(wk);
    }
    TDownloadUtil_Init(wk);
    AppPrintsysCommon_Init(&wk->printWait, 6);
    wk->keyCursor = KeyCursor_Create(15, TRUE, TRUE, wk->heapId);
    TDownload_InitMode(wk);
}

static void TDownload_Update(TDownloadWork *wk) {
    TDownload_RunMode(wk);
    TDownloadUtil_ScrollBG(wk);
    TDownloadUtil_Nop(wk);
}

static void TDownload_ExitWork(TDownloadWork *wk) {
    int i;

    if (wk->objFlags & T_DOWNLOAD_OBJ_FLAG_YES) {
        if (wk->param->yesVar != NULL) {
            *wk->param->yesVar = TRUE;
        }
    } else {
        if (wk->param->yesVar != NULL) {
            *wk->param->yesVar = FALSE;
        }
    }
    if (wk->flags & T_DOWNLOAD_FLAG_SELECTED) {
        if (wk->param->slotVar != NULL) {
            *wk->param->slotVar = wk->slotPos + 1;
        }
    } else {
        if (wk->param->slotVar != NULL) {
            *wk->param->slotVar = 0;
        }
    }
    TDownloadUtil_FreeList(wk);
    for (i = 0; i < T_DOWNLOAD_RECEIVED_MAX; i++) {
        if (wk->receivedData[i] != NULL) {
            GFL_HeapFree(wk->receivedData[i]);
            wk->receivedData[i] = NULL;
        }
    }
    GFL_HeapFree(wk->objPos);
    if (wk->unk284 != NULL) {
        GFL_HeapFree(wk->unk284);
    }
    TDownloadUtil_Exit(wk);
}

static void TDownload_InitMode(TDownloadWork *wk) {
    if (wk->mode >= 0 && wk->mode < T_DOWNLOAD_MODE_COUNT) {
        sTDownloadModeInits[wk->mode](wk);
    }
}

static void TDownload_RunMode(TDownloadWork *wk) {
    if (wk->mode >= 0 && wk->mode < T_DOWNLOAD_MODE_COUNT) {
        sTDownloadModeMains[wk->mode](wk);
    }
}

static void TDownload_FlushWindows(TDownloadWork *wk) {
    int i;

    PrintQueue_Main(wk->printQueue);
    for (i = 0; i < T_DOWNLOAD_WINDOW_COUNT; i++) {
        if (wk->windows[i].window != NULL) {
            PrintWindow_Flush(&wk->windows[i], wk->printQueue);
            if (wk->mapFlushMask & (1 << i)) {
                BmpWin_FlushMap(wk->windows[i].window);
                GFL_BGSysLoadScr(BmpWin_GetBGIndex(wk->windows[i].window));
                wk->mapFlushMask &= ~(1 << i);
            }
        }
    }
}

static void TDownload_InitSelect(TDownloadWork *wk) {
    int i;

    GFL_BGSysMoveBG(2, BG_MOVE_SET_Y, 0);
    wk->listCount = wk->lastSlot + 1;
    wk->flags &= ~T_DOWNLOAD_FLAG_NO_SAVED;
    if (wk->listCount == 0) {
        wk->flags |= T_DOWNLOAD_FLAG_NO_SAVED;
    }
    for (i = 0; i < wk->listCount; i++) {
        if (wk->saveFlags & (1 << (i + T_DOWNLOAD_SAVE_FLAG_SLOT_SHIFT))) {
            TDownloadUtil_SetActorVisible(wk, T_DOWNLOAD_ACTOR_OBJ, i + 6, TRUE);
        }
    }
    TDownloadUtil_SetActorVisible(wk, T_DOWNLOAD_ACTOR_OBJ, 0, FALSE);
    TDownloadUtil_PrintTitle(wk, wk->mode, T_DOWNLOAD_TAB_BANNED_POKEMON);
    if (wk->flags & T_DOWNLOAD_FLAG_NO_SAVED) {
        TDownloadUtil_SetActorVisible(wk, T_DOWNLOAD_ACTOR_OBJ, 2, FALSE);
    } else {
        TDownloadUtil_SetActorVisible(wk, T_DOWNLOAD_ACTOR_OBJ, 2, TRUE);
        TDownloadUtil_MoveCursor(wk, T_DOWNLOAD_CURSOR_SLOTS, wk->slotPos);
        TDownloadUtil_SetCursorKeys(wk, FALSE);
    }
    TDownloadUtil_SetActorVisible(wk, T_DOWNLOAD_ACTOR_BUTTON, 2, FALSE);
    TDownloadUtil_SetActorVisible(wk, T_DOWNLOAD_ACTOR_BUTTON, 0, FALSE);
    TDownloadUtil_SetActorVisible(wk, T_DOWNLOAD_ACTOR_BUTTON, 1, FALSE);
    TDownloadUtil_InitModeWindows(wk, wk->mode);
    for (i = 0; i < wk->listCount; i++) {
        if (wk->saveFlags & (1 << (i + T_DOWNLOAD_SAVE_FLAG_SLOT_SHIFT))) {
            TDownloadUtil_PrintSlotName(wk, T_DOWNLOAD_SOURCE_SAVED, i);
        }
    }
    if (wk->flags & T_DOWNLOAD_FLAG_NO_SAVED) {
        wk->seq = T_DOWNLOAD_SELECT_EMPTY;
        return;
    }
    if (!(wk->flags & T_DOWNLOAD_FLAG_SELECT_SHOWN)) {
        TDownloadUtil_PrintMessage(wk, T_DOWNLOAD_WINDOW_MESSAGE, T_DOWNLOAD_MESSAGE_SELECT_INTRO, TRUE);
        TDownloadUtil_DimScreen(wk, TRUE);
        TDownloadUtil_PauseActors(wk, TRUE);
        wk->seq = T_DOWNLOAD_SELECT_WAIT_INTRO;
        wk->flags |= T_DOWNLOAD_FLAG_SELECT_SHOWN;
    }
    TDownloadUtil_UpdateCursorMode(wk, FALSE, FALSE, FALSE);
    TDownloadUtil_PrintSlotInfo(wk, T_DOWNLOAD_SOURCE_SAVED, wk->slotPos);
}

static void TDownload_SelectMain(TDownloadWork *wk) {
    if (PrintQueue_IsEmpty(wk->printQueue)) {
        if (TDownload_SelectTouch(wk) == FALSE) {
            TDownload_SelectKeys(wk);
        }
        if (wk->flags & T_DOWNLOAD_FLAG_SELECT_MOVED) {
            TDownloadUtil_MoveCursor(wk, T_DOWNLOAD_CURSOR_SLOTS, wk->slotPos);
            TDownloadUtil_PrintSlotInfo(wk, T_DOWNLOAD_SOURCE_SAVED, wk->slotPos);
            wk->flags &= ~T_DOWNLOAD_FLAG_SELECT_MOVED;
        }
    }
}

static BOOL TDownload_SelectTouch(TDownloadWork *wk) {
    int touched;
    s16 slot;
    int input = 0;
    BOOL moved = FALSE;
    BOOL result = FALSE;

    touched = TDownloadUtil_GetTouch(wk, FALSE, wk->mode);
    switch (touched) {
    case 3:
    case 4:
    case 5:
        slot = touched - 3;
        if (wk->saveFlags & (1 << (slot + T_DOWNLOAD_SAVE_FLAG_SLOT_SHIFT))) {
            wk->slotPos = slot;
            moved = TRUE;
            GCTX_HIDSetUsingTouch(TRUE);
        }
        break;
    }
    if (moved == FALSE && touched == 0) {
        TDownloadUtil_PressButton(wk, T_DOWNLOAD_BUTTON_X, T_DOWNLOAD_BUTTON_STATE_PRESSED);
        input = T_DOWNLOAD_INPUT_TOUCH;
        GCTX_HIDSetUsingTouch(TRUE);
    }
    if (moved == TRUE) {
        wk->flags |= T_DOWNLOAD_FLAG_SELECT_MOVED;
        TDownloadUtil_SetCursorKeys(wk, TRUE);
        wk->seq = T_DOWNLOAD_SELECT_WAIT_PRINT;
        GFL_SndSEPlay(SEQ_SE_DECIDE1);
        GCTX_HIDSetUsingTouch(TRUE);
    }
    if (input != 0) {
        TDownloadUtil_UpdateCursorMode(wk, FALSE, TRUE, FALSE);
        wk->seq = T_DOWNLOAD_SELECT_WAIT_CLOSE_BUTTON;
        GFL_SndSEPlay(SEQ_SE_CANCEL1);
        result = TRUE;
    }
    return result;
}

static BOOL TDownload_SelectKeys(TDownloadWork *wk) {
    int input = 0;
    BOOL moved = FALSE;
    BOOL done = FALSE;
    BOOL result = FALSE;
    int pos;

    if (GCTX_HIDIsUsingTouch() == TRUE) {
        if (GCTX_HIDGetPressedKeys()) {
            TDownloadUtil_UpdateCursorMode(wk, TRUE, input, input);
            GFL_SndSEPlay(SEQ_SE_SELECT1);
        }
        done = TRUE;
    }
    if (done == FALSE) {
        if (GCTX_HIDGetTypedKeys() & PAD_KEY_UP) {
            pos = TDownloadSave_NextSlot(wk, FALSE, wk->slotPos);
            if (pos != wk->slotPos) {
                moved = TRUE;
                GFL_SndSEPlay(SEQ_SE_SELECT1);
            }
            wk->slotPos = pos;
        } else if (GCTX_HIDGetTypedKeys() & PAD_KEY_DOWN) {
            pos = TDownloadSave_NextSlot(wk, TRUE, wk->slotPos);
            if (pos != wk->slotPos) {
                moved = TRUE;
                GFL_SndSEPlay(SEQ_SE_SELECT1);
            }
            wk->slotPos = pos;
        } else if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_A) {
            TDownloadUtil_SetCursorKeys(wk, TRUE);
            wk->seq = T_DOWNLOAD_SELECT_WAIT_PRINT;
            GFL_SndSEPlay(SEQ_SE_DECIDE1);
            GCTX_HIDSetUsingTouch(FALSE);
        } else if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_B) {
            TDownloadUtil_PressButton(wk, T_DOWNLOAD_BUTTON_X, T_DOWNLOAD_BUTTON_STATE_PRESSED);
            input = T_DOWNLOAD_INPUT_KEY;
            TDownloadUtil_UpdateCursorMode(wk, TRUE, FALSE, FALSE);
        }
    }
    if (moved == TRUE) {
        wk->flags |= T_DOWNLOAD_FLAG_SELECT_MOVED;
        TDownloadUtil_UpdateCursorMode(wk, TRUE, FALSE, FALSE);
    }
    if (input == T_DOWNLOAD_INPUT_KEY) {
        result = TRUE;
        wk->seq = T_DOWNLOAD_SELECT_WAIT_CLOSE_BUTTON;
        GFL_SndSEPlay(SEQ_SE_CANCEL1);
    }
    return result;
}

static BOOL TDownload_WaitInput(TDownloadWork *wk) {
    BOOL result = FALSE;

    if (GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) {
        result = TRUE;
        TDownloadUtil_UpdateCursorMode(wk, TRUE, FALSE, FALSE);
    } else if (GFL_HIDIsTouchPressed() == TRUE) {
        result = TRUE;
        TDownloadUtil_UpdateCursorMode(wk, FALSE, TRUE, FALSE);
    }
    return result;
}

static void TDownload_Select(TDownloadWork *wk) {
    int result;
    int i;

    switch (wk->seq) {
    case T_DOWNLOAD_SELECT_INIT:
        wk->seq = T_DOWNLOAD_SELECT_INPUT;
    case T_DOWNLOAD_SELECT_WAIT_INTRO:
        if (TDownloadUtil_UpdateMessage(wk) == FALSE) {
            TDownloadUtil_ClearMessage(wk, TRUE);
            TDownloadUtil_DimScreen(wk, FALSE);
            TDownloadUtil_PauseActors(wk, FALSE);
            TDownloadUtil_PrintTitle(wk, wk->mode, T_DOWNLOAD_TAB_BANNED_POKEMON);
            wk->seq = T_DOWNLOAD_SELECT_INPUT;
            TDownloadUtil_UpdateCursorMode(wk, FALSE, FALSE, FALSE);
        }
        break;
    case T_DOWNLOAD_SELECT_INPUT:
        TDownload_SelectMain(wk);
        break;
    case T_DOWNLOAD_SELECT_WAIT_CLOSE_BUTTON:
        if (TDownloadUtil_IsButtonDone(wk, 0) == TRUE) {
            wk->seq = T_DOWNLOAD_SEQ_END;
        }
        break;
    case T_DOWNLOAD_SELECT_WAIT_BUTTON:
        if (TDownloadUtil_IsButtonDone(wk, 1) == TRUE) {
            wk->objFlags |= T_DOWNLOAD_OBJ_FLAG_LIST_MOVED;
            wk->seq = T_DOWNLOAD_SELECT_INPUT;
        }
        break;
    case T_DOWNLOAD_SELECT_WAIT_PRINT:
        if (PrintQueue_IsEmpty(wk->printQueue) == TRUE) {
            TDownloadUtil_UpdateCursorMode(wk, FALSE, FALSE, TRUE);
            wk->seq = T_DOWNLOAD_SELECT_OPEN_ACTION_MENU;
        }
        break;
    case T_DOWNLOAD_SELECT_OPEN_ACTION_MENU:
        if (TDownloadUtil_IsActorAnimating(wk, T_DOWNLOAD_ACTOR_OBJ, 2) == FALSE) {
            TDownloadUtil_PrintMessage(wk, 7, T_DOWNLOAD_MESSAGE_ENTER_PROMPT, FALSE);
            TDownloadUtil_InitTaskMenu(wk, T_DOWNLOAD_MENU_ENTER);
            TDownloadUtil_DimScreen(wk, TRUE);
            TDownloadUtil_PauseActors(wk, TRUE);
            wk->seq = T_DOWNLOAD_SELECT_WAIT_ACTION_MENU;
        }
        break;
    case T_DOWNLOAD_SELECT_WAIT_ACTION_MENU:
        result = TDownloadUtil_UpdateTaskMenu(wk);
        if (result != T_DOWNLOAD_MENU_PENDING) {
            TDownloadUtil_FreeTaskMenu(wk);
            TDownloadUtil_DimScreen(wk, FALSE);
            TDownloadUtil_PauseActors(wk, FALSE);
            if (result == 0) {
                TDownloadUtil_ClearMessage(wk, TRUE);
                wk->seq = T_DOWNLOAD_SEQ_END;
                wk->flags |= T_DOWNLOAD_FLAG_SELECTED;
            } else if (result == 1) {
                wk->seq = T_DOWNLOAD_SELECT_OPEN_DETAILS;
                TDownloadUtil_SetActorVisible(wk, T_DOWNLOAD_ACTOR_OBJ, 2, FALSE);
                for (i = 0; i < 3; i++) {
                    TDownloadUtil_SetActorVisible(wk, T_DOWNLOAD_ACTOR_OBJ, i + 6, FALSE);
                }
            } else {
                TDownloadUtil_ClearMessage(wk, TRUE);
                wk->seq = T_DOWNLOAD_SELECT_INPUT;
                TDownloadUtil_PrintTitle(wk, wk->mode, T_DOWNLOAD_TAB_BANNED_POKEMON);
                TDownloadUtil_SetCursorKeys(wk, FALSE);
                TDownloadUtil_UpdateCursorMode(wk, FALSE, FALSE, FALSE);
            }
        }
        break;
    case T_DOWNLOAD_SELECT_OPEN_DETAILS:
        TDownloadUtil_ClearMessage(wk, FALSE);
        wk->returnMode = wk->mode;
        TDownload_ExitSelect(wk);
        wk->seq = T_DOWNLOAD_DETAIL_INIT;
        wk->mode = T_DOWNLOAD_MODE_DETAIL;
        TDownload_InitMode(wk);
        break;
    case T_DOWNLOAD_SELECT_EMPTY:
        if (TDownload_WaitInput(wk) == TRUE) {
            TDownloadUtil_PressButton(wk, T_DOWNLOAD_BUTTON_X, T_DOWNLOAD_BUTTON_STATE_PRESSED);
            wk->seq = T_DOWNLOAD_SELECT_WAIT_CLOSE_BUTTON;
        }
        break;
    case T_DOWNLOAD_SEQ_END:
        break;
    }
}

static void TDownload_ExitSelect(TDownloadWork *wk) {
    int i;

    for (i = 0; i < 3; i++) {
        TDownloadUtil_SetActorVisible(wk, T_DOWNLOAD_ACTOR_OBJ, i + 6, FALSE);
    }
    TDownloadUtil_ExitModeWindows(wk, wk->mode);
}

static void TDownload_InitDetail(TDownloadWork *wk) {
    int i;

    GFL_BGSysMoveBG(2, BG_MOVE_SET_Y, 0);
    for (i = 0; i < 3; i++) {
        TDownloadUtil_SetActorVisible(wk, T_DOWNLOAD_ACTOR_OBJ, i + 3, TRUE);
    }
    TDownloadUtil_UpdateCursorMode(wk, FALSE, FALSE, TRUE);
    TDownloadUtil_SetActorVisible(wk, T_DOWNLOAD_ACTOR_OBJ, 2, FALSE);
    TDownloadUtil_SetActorVisible(wk, T_DOWNLOAD_ACTOR_BUTTON, 0, FALSE);
    TDownloadUtil_SetActorVisible(wk, T_DOWNLOAD_ACTOR_BUTTON, 1, FALSE);
    TDownloadUtil_SetActorVisible(wk, T_DOWNLOAD_ACTOR_BUTTON, 2, FALSE);
    TDownloadUtil_LoadModeBG(wk, wk->mode);
    TDownloadUtil_SetPaletteAnim(wk, TRUE);
    TDownloadUtil_InitModeWindows(wk, wk->mode);
    wk->tab = T_DOWNLOAD_TAB_BANNED_POKEMON;
    wk->flags |= T_DOWNLOAD_FLAG_REDRAW;
    wk->flags |= T_DOWNLOAD_FLAG_TAB;
    wk->palAnimCount = 0x8000;
    if (wk->returnMode == T_DOWNLOAD_MODE_RECEIVED) {
        TDownloadUtil_CountDetails(wk, T_DOWNLOAD_SOURCE_RECEIVED, wk->listPos[2]);
        TDownloadUtil_PrintDetails(wk, T_DOWNLOAD_SOURCE_RECEIVED, wk->listPos[2], wk->tab);
    } else if (wk->returnMode == T_DOWNLOAD_MODE_SELECT) {
        TDownloadUtil_CountDetails(wk, T_DOWNLOAD_SOURCE_SAVED, wk->slotPos);
        TDownloadUtil_PrintDetails(wk, T_DOWNLOAD_SOURCE_SAVED, wk->slotPos, wk->tab);
    } else {
        TDownloadUtil_CountDetails(wk, T_DOWNLOAD_SOURCE_SAVED, wk->slotCursor);
        TDownloadUtil_PrintDetails(wk, T_DOWNLOAD_SOURCE_SAVED, wk->slotCursor, wk->tab);
    }
    TDownloadUtil_PrintTitle(wk, wk->mode, T_DOWNLOAD_TAB_BANNED_POKEMON);
    TDownloadUtil_UpdateArrows(wk, T_DOWNLOAD_ARROWS_PAGES, 0, wk->pageCount[wk->tab] - 1, wk->page[wk->tab]);
}

static void TDownload_DetailMain(TDownloadWork *wk) {
    if (PrintQueue_IsEmpty(wk->printQueue)) {
        if (TDownload_DetailTouch(wk) == FALSE) {
            TDownload_DetailKeys(wk);
        }
        if (wk->flags & T_DOWNLOAD_FLAG_REDRAW) {
            if (wk->returnMode == T_DOWNLOAD_MODE_RECEIVED) {
                TDownloadUtil_PrintDetails(wk, T_DOWNLOAD_SOURCE_RECEIVED, wk->listPos[2], wk->tab);
            } else if (wk->returnMode == T_DOWNLOAD_MODE_SELECT) {
                TDownloadUtil_PrintDetails(wk, T_DOWNLOAD_SOURCE_SAVED, wk->slotPos, wk->tab);
            } else {
                TDownloadUtil_PrintDetails(wk, T_DOWNLOAD_SOURCE_SAVED, wk->slotCursor, wk->tab);
            }
            if (wk->flags & T_DOWNLOAD_FLAG_TAB) {
                TDownloadUtil_SetTab(wk, wk->tab);
                wk->flags &= ~T_DOWNLOAD_FLAG_TAB;
            }
            TDownloadUtil_ShowPageButtons(wk, wk->tab);
            wk->flags &= ~T_DOWNLOAD_FLAG_ONE_PAGE;
            if (wk->pageCount[wk->tab] == 1) {
                wk->flags |= T_DOWNLOAD_FLAG_ONE_PAGE;
            }
            wk->flags &= ~T_DOWNLOAD_FLAG_REDRAW;
        }
        if (wk->flags & T_DOWNLOAD_FLAG_PAGE) {
            TDownloadUtil_PrintTitle(wk, wk->mode, wk->tab);
            wk->flags &= ~T_DOWNLOAD_FLAG_PAGE;
        }
    }
}

static BOOL TDownload_DetailTouch(TDownloadWork *wk) {
    int button = T_DOWNLOAD_DETAIL_BUTTON_NONE;
    int input = T_DOWNLOAD_DETAIL_TOUCH_INPUT_NONE;
    BOOL result = FALSE;
    int page = wk->page[wk->tab];
    int touched = TDownloadUtil_GetTouch(wk, FALSE, wk->mode);
    int held = TDownloadUtil_GetTouch(wk, TRUE, wk->mode);
    int newPage;

    if (touched == T_DOWNLOAD_DETAIL_TOUCH_BACK) {
        TDownloadUtil_PressButton(wk, T_DOWNLOAD_BUTTON_X, T_DOWNLOAD_BUTTON_STATE_PRESSED);
        button = T_DOWNLOAD_DETAIL_BUTTON_BACK;
        GFL_SndSEPlay(SEQ_SE_CANCEL1);
        GCTX_HIDSetUsingTouch(TRUE);
    } else if (touched == T_DOWNLOAD_DETAIL_TOUCH_PREVIOUS_PAGE) {
        if (!(wk->flags & T_DOWNLOAD_FLAG_ONE_PAGE) && wk->page[wk->tab] != 0) {
            wk->page[wk->tab]--;
            if (wk->page[wk->tab] <= 0) {
                wk->page[wk->tab] = 0;
            }
            TDownloadUtil_PressButton(wk, T_DOWNLOAD_BUTTON_TAB_DOWN, T_DOWNLOAD_BUTTON_STATE_PRESSED);
            button = T_DOWNLOAD_DETAIL_BUTTON_PREVIOUS_PAGE;
            input = T_DOWNLOAD_DETAIL_TOUCH_INPUT_CHANGED;
            GFL_SndSEPlay(SEQ_SE_SELECT1);
            GCTX_HIDSetUsingTouch(TRUE);
        }
    } else if (touched == T_DOWNLOAD_DETAIL_TOUCH_NEXT_PAGE) {
        if (!(wk->flags & T_DOWNLOAD_FLAG_ONE_PAGE) && wk->page[wk->tab] != wk->pageCount[wk->tab] - 1) {
            wk->page[wk->tab]++;
            if (wk->page[wk->tab] >= wk->pageCount[wk->tab] - 1) {
                wk->page[wk->tab] = wk->pageCount[wk->tab] - 1;
            }
            TDownloadUtil_PressButton(wk, T_DOWNLOAD_BUTTON_TAB_UP, T_DOWNLOAD_BUTTON_STATE_PRESSED);
            button = T_DOWNLOAD_DETAIL_BUTTON_NEXT_PAGE;
            input = T_DOWNLOAD_DETAIL_TOUCH_INPUT_CHANGED;
            GFL_SndSEPlay(SEQ_SE_SELECT1);
            GCTX_HIDSetUsingTouch(TRUE);
        }
    } else if (touched == T_DOWNLOAD_DETAIL_TOUCH_POKEMON_TAB) {
        wk->tab = T_DOWNLOAD_TAB_BANNED_POKEMON;
        input = T_DOWNLOAD_DETAIL_TOUCH_INPUT_CHANGED;
        GFL_SndSEPlay(SEQ_SE_SELECT1);
        wk->flags |= T_DOWNLOAD_FLAG_TAB;
        GCTX_HIDSetUsingTouch(TRUE);
    } else if (touched == T_DOWNLOAD_DETAIL_TOUCH_ITEMS_TAB) {
        wk->tab = T_DOWNLOAD_TAB_BANNED_ITEMS;
        input = T_DOWNLOAD_DETAIL_TOUCH_INPUT_CHANGED;
        GFL_SndSEPlay(SEQ_SE_SELECT1);
        wk->flags |= T_DOWNLOAD_FLAG_TAB;
        GCTX_HIDSetUsingTouch(TRUE);
    } else if (touched == T_DOWNLOAD_DETAIL_TOUCH_MOVES_TAB) {
        input = T_DOWNLOAD_DETAIL_TOUCH_INPUT_CHANGED;
        wk->tab = T_DOWNLOAD_TAB_BANNED_MOVES;
        GFL_SndSEPlay(SEQ_SE_SELECT1);
        wk->flags |= T_DOWNLOAD_FLAG_TAB;
        GCTX_HIDSetUsingTouch(TRUE);
    } else if (held == T_DOWNLOAD_DETAIL_TOUCH_SCROLL_BAR) {
        if (wk->pageCount[wk->tab] > 1) {
            input = T_DOWNLOAD_DETAIL_TOUCH_INPUT_DRAG;
            GCTX_HIDSetUsingTouch(TRUE);
        }
    }
    if (input == T_DOWNLOAD_DETAIL_TOUCH_INPUT_CHANGED) {
        TDownloadUtil_UpdatePageBar(wk, wk->tab, wk->page[wk->tab], FALSE);
        wk->flags |= T_DOWNLOAD_FLAG_REDRAW;
        wk->flags |= T_DOWNLOAD_FLAG_PAGE;
        TDownloadUtil_UpdateArrows(wk, T_DOWNLOAD_ARROWS_PAGES, 0, wk->pageCount[wk->tab] - 1, wk->page[wk->tab]);
    } else if (input == T_DOWNLOAD_DETAIL_TOUCH_INPUT_DRAG) {
        TDownloadUtil_UpdatePageBar(wk, wk->tab, 0, TRUE);
        newPage = TDownloadUtil_GetTouchedPage(wk, wk->tab);
        if (newPage != -1 && newPage != page) {
            wk->page[wk->tab] = newPage;
            wk->flags |= T_DOWNLOAD_FLAG_REDRAW;
            TDownloadUtil_UpdateArrows(wk, T_DOWNLOAD_ARROWS_PAGES, 0, wk->pageCount[wk->tab] - 1, wk->page[wk->tab]);
            GFL_SndSEPlay(SEQ_SE_SYS_06);
        }
    }
    if (button != T_DOWNLOAD_DETAIL_BUTTON_NONE) {
        result = TRUE;
        if (button == T_DOWNLOAD_DETAIL_BUTTON_BACK) {
            wk->seq = T_DOWNLOAD_DETAIL_WAIT_BACK_BUTTON;
            GCTX_HIDSetUsingTouch(result);
        } else if (button == T_DOWNLOAD_DETAIL_BUTTON_PREVIOUS_PAGE) {
            wk->seq = T_DOWNLOAD_DETAIL_WAIT_PREVIOUS_BUTTON;
        } else if (button == T_DOWNLOAD_DETAIL_BUTTON_NEXT_PAGE) {
            wk->seq = T_DOWNLOAD_DETAIL_WAIT_NEXT_BUTTON;
        }
    }
    return result;
}

static BOOL TDownload_DetailKeys(TDownloadWork *wk) {
    int button = T_DOWNLOAD_DETAIL_BUTTON_NONE;
    int input = T_DOWNLOAD_DETAIL_KEY_INPUT_NONE;
    BOOL result = FALSE;

    if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_B) {
        TDownloadUtil_PressButton(wk, T_DOWNLOAD_BUTTON_X, T_DOWNLOAD_BUTTON_STATE_PRESSED);
        button = T_DOWNLOAD_DETAIL_BUTTON_BACK;
        GFL_SndSEPlay(SEQ_SE_CANCEL1);
    } else if (GCTX_HIDGetTypedKeys() & PAD_KEY_LEFT) {
        if (--wk->tab < 0) {
            wk->tab = T_DOWNLOAD_TAB_BANNED_MOVES;
        }
        input = T_DOWNLOAD_DETAIL_KEY_INPUT_TAB;
        GFL_SndSEPlay(SEQ_SE_SELECT1);
        wk->flags |= T_DOWNLOAD_FLAG_TAB;
    } else if (GCTX_HIDGetTypedKeys() & PAD_KEY_RIGHT) {
        if (++wk->tab >= T_DOWNLOAD_TABS) {
            wk->tab = T_DOWNLOAD_TAB_BANNED_POKEMON;
        }
        input = T_DOWNLOAD_DETAIL_KEY_INPUT_TAB;
        GFL_SndSEPlay(SEQ_SE_SELECT1);
        wk->flags |= T_DOWNLOAD_FLAG_TAB;
    } else if (GCTX_HIDGetTypedKeys() & PAD_KEY_UP) {
        if (!(wk->flags & T_DOWNLOAD_FLAG_ONE_PAGE) && wk->page[wk->tab] != 0) {
            wk->page[wk->tab]--;
            if (wk->page[wk->tab] <= 0) {
                wk->page[wk->tab] = 0;
            }
            TDownloadUtil_PressButton(wk, T_DOWNLOAD_BUTTON_TAB_DOWN, T_DOWNLOAD_BUTTON_STATE_PRESSED);
            button = T_DOWNLOAD_DETAIL_BUTTON_PREVIOUS_PAGE;
            input = T_DOWNLOAD_DETAIL_KEY_INPUT_PAGE;
            GFL_SndSEPlay(SEQ_SE_SELECT1);
        }
    } else if (GCTX_HIDGetTypedKeys() & PAD_KEY_DOWN) {
        if (!(wk->flags & T_DOWNLOAD_FLAG_ONE_PAGE) && wk->page[wk->tab] != wk->pageCount[wk->tab] - 1) {
            wk->page[wk->tab]++;
            if (wk->page[wk->tab] >= wk->pageCount[wk->tab] - 1) {
                wk->page[wk->tab] = wk->pageCount[wk->tab] - 1;
            }
            TDownloadUtil_PressButton(wk, T_DOWNLOAD_BUTTON_TAB_UP, T_DOWNLOAD_BUTTON_STATE_PRESSED);
            button = T_DOWNLOAD_DETAIL_BUTTON_NEXT_PAGE;
            input = T_DOWNLOAD_DETAIL_KEY_INPUT_PAGE;
            GFL_SndSEPlay(SEQ_SE_SELECT1);
        }
    } else if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_R) {
        if (!(wk->flags & T_DOWNLOAD_FLAG_ONE_PAGE)) {
            wk->page[wk->tab] = wk->pageCount[wk->tab] - 1;
            input = T_DOWNLOAD_DETAIL_KEY_INPUT_JUMP;
            GFL_SndSEPlay(SEQ_SE_SELECT1);
        }
    } else if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_L) {
        if (!(wk->flags & T_DOWNLOAD_FLAG_ONE_PAGE)) {
            wk->page[wk->tab] = 0;
            input = T_DOWNLOAD_DETAIL_KEY_INPUT_JUMP;
            GFL_SndSEPlay(SEQ_SE_SELECT1);
        }
    }
    if (input != T_DOWNLOAD_DETAIL_KEY_INPUT_NONE) {
        TDownloadUtil_UpdatePageBar(wk, wk->tab, wk->page[wk->tab], FALSE);
        wk->flags |= T_DOWNLOAD_FLAG_REDRAW;
        if (input == T_DOWNLOAD_DETAIL_KEY_INPUT_TAB) {
            wk->flags |= T_DOWNLOAD_FLAG_PAGE;
        }
        if (input == T_DOWNLOAD_DETAIL_KEY_INPUT_TAB || input == T_DOWNLOAD_DETAIL_KEY_INPUT_JUMP) {
            TDownloadUtil_UpdateArrows(wk, T_DOWNLOAD_ARROWS_PAGES, 0, wk->pageCount[wk->tab] - 1, wk->page[wk->tab]);
        }
    }
    if (button != T_DOWNLOAD_DETAIL_BUTTON_NONE) {
        result = TRUE;
        if (button == T_DOWNLOAD_DETAIL_BUTTON_BACK) {
            wk->seq = T_DOWNLOAD_DETAIL_WAIT_BACK_BUTTON;
            GCTX_HIDSetUsingTouch(FALSE);
        } else if (button == T_DOWNLOAD_DETAIL_BUTTON_PREVIOUS_PAGE) {
            wk->seq = T_DOWNLOAD_DETAIL_WAIT_PREVIOUS_BUTTON;
        } else if (button == T_DOWNLOAD_DETAIL_BUTTON_NEXT_PAGE) {
            wk->seq = T_DOWNLOAD_DETAIL_WAIT_NEXT_BUTTON;
        }
    }
    return result;
}

static void TDownload_Detail(TDownloadWork *wk) {
    int i;

    switch (wk->seq) {
    case T_DOWNLOAD_DETAIL_INIT:
        wk->seq = T_DOWNLOAD_DETAIL_INPUT;
    case T_DOWNLOAD_DETAIL_INPUT:
        TDownload_DetailMain(wk);
        break;
    case T_DOWNLOAD_DETAIL_WAIT_BACK_BUTTON:
        if (TDownloadUtil_IsButtonDone(wk, 0) == TRUE) {
            if (wk->returnMode == -1) {
                wk->seq = T_DOWNLOAD_SEQ_END;
            } else {
                wk->seq = T_DOWNLOAD_DETAIL_RETURN;
                for (i = 0; i < 3; i++) {
                    TDownloadUtil_SetActorVisible(wk, T_DOWNLOAD_ACTOR_OBJ, i + 3, FALSE);
                }
                TDownloadUtil_SetActorVisible(wk, T_DOWNLOAD_ACTOR_BUTTON, 5, FALSE);
                TDownloadUtil_SetActorVisible(wk, T_DOWNLOAD_ACTOR_BUTTON, 4, FALSE);
            }
        }
        break;
    case T_DOWNLOAD_DETAIL_WAIT_PREVIOUS_BUTTON:
        if (TDownloadUtil_IsButtonDone(wk, 1) == TRUE) {
            wk->seq = T_DOWNLOAD_DETAIL_INPUT;
            TDownloadUtil_UpdateArrows(wk, T_DOWNLOAD_ARROWS_PAGES, 0, wk->pageCount[wk->tab] - 1, wk->page[wk->tab]);
        }
        break;
    case T_DOWNLOAD_DETAIL_WAIT_NEXT_BUTTON:
        if (TDownloadUtil_IsButtonDone(wk, 1) == TRUE) {
            wk->seq = T_DOWNLOAD_DETAIL_INPUT;
            TDownloadUtil_UpdateArrows(wk, T_DOWNLOAD_ARROWS_PAGES, 0, wk->pageCount[wk->tab] - 1, wk->page[wk->tab]);
        }
        break;
    case T_DOWNLOAD_DETAIL_RETURN:
        TDownloadUtil_UpdateCursorMode(wk, FALSE, FALSE, FALSE);
        TDownload_ExitDetail(wk);
        wk->seq = 0;
        wk->mode = wk->returnMode;
        wk->returnMode = -1;
        TDownload_InitMode(wk);
        break;
    case T_DOWNLOAD_SEQ_END:
        break;
    }
    TDownloadUtil_AnimatePalette(wk);
}

static void TDownload_ExitDetail(TDownloadWork *wk) {
    int i;

    TDownloadUtil_SetPaletteAnim(wk, FALSE);
    for (i = 0; i < 3; i++) {
        TDownloadUtil_SetActorVisible(wk, T_DOWNLOAD_ACTOR_OBJ, i + 3, FALSE);
    }
    TDownloadUtil_ExitModeWindows(wk, wk->mode);
    GFL_BGSysClearBG(2);
    TDownloadUtil_SetActorVisible(wk, T_DOWNLOAD_ACTOR_BUTTON, 0, TRUE);
    TDownloadUtil_SetActorVisible(wk, T_DOWNLOAD_ACTOR_BUTTON, 1, TRUE);
    TDownloadUtil_SetActorVisible(wk, T_DOWNLOAD_ACTOR_BUTTON, 5, FALSE);
    TDownloadUtil_SetActorVisible(wk, T_DOWNLOAD_ACTOR_BUTTON, 4, FALSE);
}

static void TDownload_InitReceived(TDownloadWork *wk) {
    wk->listCount = wk->receivedCount;
    wk->listPos[0] = wk->listPos[2];
    wk->listCursor[0] = wk->listCursor[2];
    wk->listScroll[0] = wk->listScroll[2];
    GFL_BGSysSetBGEnabled(2, FALSE);
    wk->flags &= ~T_DOWNLOAD_FLAG_LIST_PRINTED;
    TDownloadUtil_InitList(wk, wk->mode);
    if (FrameList_Draw(wk->list) == FALSE) {
        wk->flags |= T_DOWNLOAD_FLAG_LIST_PRINTED;
    }
    FrameList_SetShownRows(wk->list, 7);
    TDownloadUtil_SetActorVisible(wk, T_DOWNLOAD_ACTOR_OBJ, 2, TRUE);
    TDownloadUtil_SetCursorKeys(wk, FALSE);
    if (wk->listCount <= 6) {
        TDownloadUtil_SetActorVisible(wk, T_DOWNLOAD_ACTOR_OBJ, 0, FALSE);
    } else {
        TDownloadUtil_SetActorVisible(wk, T_DOWNLOAD_ACTOR_OBJ, 0, TRUE);
        TDownloadUtil_ClampScrollBar(wk);
    }
    TDownloadUtil_SetActorVisible(wk, T_DOWNLOAD_ACTOR_BUTTON, 0, TRUE);
    TDownloadUtil_SetActorVisible(wk, T_DOWNLOAD_ACTOR_BUTTON, 1, TRUE);
    TDownloadUtil_UpdateArrows(wk, T_DOWNLOAD_ARROWS_LIST, 0, wk->listCount - 1, wk->listPos[0]);
    TDownloadUtil_MoveCursor(wk, T_DOWNLOAD_CURSOR_LIST, wk->listCursor[0]);
    TDownloadUtil_PrintTitle(wk, wk->mode, T_DOWNLOAD_TAB_BANNED_POKEMON);
    TDownloadUtil_SetActorVisible(wk, T_DOWNLOAD_ACTOR_BUTTON, 2, FALSE);
    TDownloadUtil_UpdateCursorMode(wk, FALSE, FALSE, FALSE);
    TDownloadUtil_PrintSlotInfo(wk, T_DOWNLOAD_SOURCE_RECEIVED, wk->listPos[0]);
    wk->seq = T_DOWNLOAD_RECEIVED_WAIT_LIST;
    wk->seqAfterList = T_DOWNLOAD_RECEIVED_INPUT;
    if (!(wk->flags & T_DOWNLOAD_FLAG_RECEIVED_SHOWN)) {
        TDownloadUtil_PrintMessage(wk, T_DOWNLOAD_WINDOW_MESSAGE, T_DOWNLOAD_MESSAGE_RECEIVED_INTRO, TRUE);
        TDownloadUtil_DimScreen(wk, TRUE);
        TDownloadUtil_PauseActors(wk, TRUE);
        wk->seqAfterList = T_DOWNLOAD_RECEIVED_WAIT_INTRO;
        wk->flags |= T_DOWNLOAD_FLAG_RECEIVED_SHOWN;
    }
    TDownloadUtil_SetActorVisible(wk, T_DOWNLOAD_ACTOR_OBJ, 2, FALSE);
    if (wk->flags & T_DOWNLOAD_FLAG_LIST_PRINTED) {
        wk->seq = wk->seqAfterList;
        GFL_BGSysSetBGEnabled(2, TRUE);
        if (GCTX_HIDIsUsingTouch() == FALSE) {
            TDownloadUtil_SetActorVisible(wk, T_DOWNLOAD_ACTOR_OBJ, 2, TRUE);
            TDownloadUtil_MoveCursor(wk, T_DOWNLOAD_CURSOR_LIST, wk->listCursor[0]);
        }
    }
}

static void TDownload_ReceivedMain(TDownloadWork *wk) {
    BOOL handled = FALSE;
    int result;

    if (PrintQueue_IsEmpty(wk->printQueue)) {
        if (GCTX_HIDIsUsingTouch() == TRUE && GCTX_HIDGetPressedKeys()) {
            TDownloadUtil_UpdateCursorMode(wk, FALSE, FALSE, TRUE);
            GFL_SndSEPlay(SEQ_SE_SELECT1);
        }
        result = TDownloadUtil_ListResult(wk, TDownloadUtil_UpdateList(wk));
        if (result != T_DOWNLOAD_LIST_NONE) {
            handled = TRUE;
            if (result != T_DOWNLOAD_LIST_DECIDED) {
                TDownloadUtil_UpdateCursorMode(wk, FALSE, FALSE, FALSE);
            }
        }
        if (result == T_DOWNLOAD_LIST_DECIDED) {
            handled = TRUE;
            TDownloadUtil_SetCursorKeys(wk, TRUE);
            wk->seq = T_DOWNLOAD_RECEIVED_WAIT_PRINT;
            GFL_SndSEPlay(SEQ_SE_DECIDE1);
        } else if (result == T_DOWNLOAD_LIST_ARROW) {
            wk->seq = T_DOWNLOAD_RECEIVED_WAIT_ARROW;
            GFL_SndSEPlay(SEQ_SE_SELECT1);
            handled = TRUE;
        }
        if (handled == FALSE && TDownload_ReceivedTouch(wk) == FALSE) {
            TDownload_ReceivedKeys(wk);
        }
        if (wk->objFlags & T_DOWNLOAD_OBJ_FLAG_LIST_MOVED) {
            TDownloadUtil_PrintSlotInfo(wk, T_DOWNLOAD_SOURCE_RECEIVED, wk->listPos[0]);
            TDownloadUtil_MoveCursor(wk, T_DOWNLOAD_CURSOR_LIST, wk->listCursor[0]);
            TDownloadUtil_UpdateArrows(wk, T_DOWNLOAD_ARROWS_LIST, 0, wk->listCount - 1, wk->listPos[0]);
            wk->objFlags &= ~T_DOWNLOAD_OBJ_FLAG_LIST_MOVED;
        }
        TDownloadUtil_ClampScrollBar(wk);
    }
}

static BOOL TDownload_ReceivedTouch(TDownloadWork *wk) {
    BOOL pressed = FALSE;
    BOOL result = FALSE;

    if (TDownloadUtil_GetTouch(wk, FALSE, wk->mode) == 1) {
        TDownloadUtil_PressButton(wk, T_DOWNLOAD_BUTTON_X, T_DOWNLOAD_BUTTON_STATE_PRESSED);
        pressed = TRUE;
        GCTX_HIDSetUsingTouch(TRUE);
    }
    if (pressed) {
        wk->seq = T_DOWNLOAD_RECEIVED_WAIT_CLOSE_BUTTON;
        result = TRUE;
        GFL_SndSEPlay(SEQ_SE_CANCEL1);
        TDownloadUtil_UpdateCursorMode(wk, FALSE, TRUE, FALSE);
    }
    return result;
}

static BOOL TDownload_ReceivedKeys(TDownloadWork *wk) {
    int button = 0;
    BOOL result = FALSE;

    if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_B) {
        TDownloadUtil_PressButton(wk, T_DOWNLOAD_BUTTON_X, T_DOWNLOAD_BUTTON_STATE_PRESSED);
        button = 1;
    }
    if (button != 0) {
        result = TRUE;
        TDownloadUtil_UpdateCursorMode(wk, TRUE, FALSE, FALSE);
        if (button == 1) {
            wk->seq = T_DOWNLOAD_RECEIVED_WAIT_CLOSE_BUTTON;
            GFL_SndSEPlay(SEQ_SE_CANCEL1);
        } else {
            wk->seq = T_DOWNLOAD_RECEIVED_WAIT_ARROW;
            GFL_SndSEPlay(SEQ_SE_SELECT1);
        }
    }
    return result;
}

static void TDownload_Received(TDownloadWork *wk) {
    int result;

    switch (wk->seq) {
    case T_DOWNLOAD_RECEIVED_INIT:
        wk->seq = T_DOWNLOAD_RECEIVED_INPUT;
    case T_DOWNLOAD_RECEIVED_WAIT_LIST:
        if (!(wk->flags & T_DOWNLOAD_FLAG_LIST_PRINTED)) {
            if (FrameList_Draw(wk->list) == FALSE) {
                wk->flags |= T_DOWNLOAD_FLAG_LIST_PRINTED;
                wk->seq = wk->seqAfterList;
                GFL_BGSysSetBGEnabled(2, TRUE);
                if (GCTX_HIDIsUsingTouch() == FALSE) {
                    TDownloadUtil_SetActorVisible(wk, T_DOWNLOAD_ACTOR_OBJ, 2, TRUE);
                    TDownloadUtil_MoveCursor(wk, T_DOWNLOAD_CURSOR_LIST, wk->listCursor[0]);
                }
            }
        } else {
            wk->seq = wk->seqAfterList;
        }
        break;
    case T_DOWNLOAD_RECEIVED_WAIT_INTRO:
        if (TDownloadUtil_UpdateMessage(wk) == FALSE) {
            TDownloadUtil_ClearMessage(wk, TRUE);
            TDownloadUtil_DimScreen(wk, FALSE);
            TDownloadUtil_PauseActors(wk, FALSE);
            TDownloadUtil_PrintTitle(wk, wk->mode, T_DOWNLOAD_TAB_BANNED_POKEMON);
            wk->seq = T_DOWNLOAD_RECEIVED_INPUT;
            TDownloadUtil_UpdateCursorMode(wk, FALSE, FALSE, FALSE);
        }
        break;
    case T_DOWNLOAD_RECEIVED_INPUT:
        TDownload_ReceivedMain(wk);
        break;
    case T_DOWNLOAD_RECEIVED_WAIT_CLOSE_BUTTON:
        if (TDownloadUtil_IsButtonDone(wk, 0) == TRUE) {
            TDownloadUtil_PrintMessage(wk, 7, T_DOWNLOAD_MESSAGE_LEAVE_RECEIVED, FALSE);
            TDownloadUtil_InitTaskMenu(wk, T_DOWNLOAD_MENU_YES_NO);
            TDownloadUtil_DimScreen(wk, TRUE);
            TDownloadUtil_PauseActors(wk, TRUE);
            wk->seq = T_DOWNLOAD_RECEIVED_WAIT_CLOSE_MENU;
        }
        break;
    case T_DOWNLOAD_RECEIVED_WAIT_CLOSE_MENU:
        result = TDownloadUtil_UpdateTaskMenu(wk);
        if (result != T_DOWNLOAD_MENU_PENDING) {
            TDownloadUtil_FreeTaskMenu(wk);
            TDownloadUtil_DimScreen(wk, FALSE);
            TDownloadUtil_PauseActors(wk, FALSE);
            if (result == 0) {
                wk->seq = T_DOWNLOAD_SEQ_END;
            } else {
                TDownloadUtil_ClearMessage(wk, TRUE);
                wk->seq = T_DOWNLOAD_RECEIVED_INPUT;
                TDownloadUtil_PrintTitle(wk, wk->mode, T_DOWNLOAD_TAB_BANNED_POKEMON);
                TDownloadUtil_SetCursorKeys(wk, FALSE);
                wk->objFlags &= ~T_DOWNLOAD_OBJ_FLAG_RESULT;
                TDownloadUtil_UpdateCursorMode(wk, FALSE, FALSE, FALSE);
            }
        }
        break;
    case T_DOWNLOAD_RECEIVED_WAIT_ARROW:
        if (TDownloadUtil_UpdateList(wk) == FRAMELIST_NONE && TDownloadUtil_IsButtonDone(wk, 1) == TRUE) {
            TDownloadUtil_UpdateArrows(wk, T_DOWNLOAD_ARROWS_LIST, 0, wk->listCount - 1, wk->listPos[0]);
            wk->seq = T_DOWNLOAD_RECEIVED_INPUT;
        }
        break;
    case T_DOWNLOAD_RECEIVED_WAIT_PRINT:
        if (PrintQueue_IsEmpty(wk->printQueue) == TRUE) {
            TDownloadUtil_UpdateCursorMode(wk, FALSE, FALSE, TRUE);
            wk->seq = T_DOWNLOAD_RECEIVED_OPEN_ACTION_MENU;
        }
        break;
    case T_DOWNLOAD_RECEIVED_OPEN_ACTION_MENU:
        if (TDownloadUtil_IsActorAnimating(wk, T_DOWNLOAD_ACTOR_OBJ, 2) == FALSE) {
            TDownloadUtil_PrintMessage(wk, 7, T_DOWNLOAD_MESSAGE_ACTIONS_PROMPT, FALSE);
            TDownloadUtil_InitTaskMenu(wk, T_DOWNLOAD_MENU_RECEIVED);
            TDownloadUtil_DimScreen(wk, TRUE);
            TDownloadUtil_PauseActors(wk, TRUE);
            wk->seq = T_DOWNLOAD_RECEIVED_WAIT_ACTION_MENU;
        }
        break;
    case T_DOWNLOAD_RECEIVED_WAIT_ACTION_MENU:
        result = TDownloadUtil_UpdateTaskMenu(wk);
        if (result != T_DOWNLOAD_MENU_PENDING) {
            TDownloadUtil_FreeTaskMenu(wk);
            if (result == 0) {
                if (TDownloadSave_IsSaved(wk, wk->listPos[0]) == TRUE) {
                    TDownloadUtil_ClearMessage(wk, TRUE);
                    TDownloadUtil_PrintTitle(wk, wk->mode, T_DOWNLOAD_TAB_BANNED_POKEMON);
                    wk->seq = T_DOWNLOAD_RECEIVED_SHOW_ALREADY_SAVED;
                } else if (TDownloadSave_FindFreeSlot(wk) == -1) {
                    TDownloadUtil_DimScreen(wk, FALSE);
                    TDownloadUtil_PauseActors(wk, FALSE);
                    wk->seq = T_DOWNLOAD_RECEIVED_OPEN_SAVE_SLOTS;
                    TDownloadUtil_UpdateCursorMode(wk, FALSE, FALSE, FALSE);
                    TDownloadUtil_SetActorVisible(wk, T_DOWNLOAD_ACTOR_OBJ, 2, FALSE);
                    TDownloadUtil_SetActorVisible(wk, T_DOWNLOAD_ACTOR_OBJ, 0, FALSE);
                    wk->slotCursor = 0;
                } else {
                    TDownloadUtil_PauseActors(wk, FALSE);
                    wk->seq = T_DOWNLOAD_RECEIVED_OPEN_SAVE_SLOTS;
                    TDownloadUtil_SetActorVisible(wk, T_DOWNLOAD_ACTOR_OBJ, 2, FALSE);
                    TDownloadUtil_SetActorVisible(wk, T_DOWNLOAD_ACTOR_OBJ, 0, FALSE);
                    wk->flags |= T_DOWNLOAD_FLAG_SAVE_TO_FREE_SLOT;
                }
            } else if (result == 1) {
                TDownloadUtil_DimScreen(wk, FALSE);
                TDownloadUtil_PauseActors(wk, FALSE);
                wk->seq = T_DOWNLOAD_RECEIVED_OPEN_DETAILS;
                TDownloadUtil_SetActorVisible(wk, T_DOWNLOAD_ACTOR_OBJ, 2, FALSE);
            } else {
                TDownloadUtil_DimScreen(wk, FALSE);
                TDownloadUtil_PauseActors(wk, FALSE);
                TDownloadUtil_ClearMessage(wk, TRUE);
                wk->seq = T_DOWNLOAD_RECEIVED_INPUT;
                TDownloadUtil_PrintTitle(wk, wk->mode, T_DOWNLOAD_TAB_BANNED_POKEMON);
                TDownloadUtil_SetCursorKeys(wk, FALSE);
                TDownloadUtil_UpdateCursorMode(wk, FALSE, FALSE, FALSE);
            }
        }
        break;
    case T_DOWNLOAD_RECEIVED_SHOW_ALREADY_SAVED:
        if (TDownloadUtil_IsActorAnimating(wk, T_DOWNLOAD_ACTOR_OBJ, 2) == FALSE) {
            TDownloadUtil_PrintMessage(wk, T_DOWNLOAD_WINDOW_MESSAGE, T_DOWNLOAD_MESSAGE_ALREADY_SAVED, TRUE);
            TDownloadUtil_DimScreen(wk, TRUE);
            TDownloadUtil_PauseActors(wk, TRUE);
            wk->seq = T_DOWNLOAD_RECEIVED_WAIT_ALREADY_SAVED;
        }
        break;
    case T_DOWNLOAD_RECEIVED_WAIT_ALREADY_SAVED:
        if (TDownloadUtil_UpdateMessage(wk) == FALSE) {
            TDownloadUtil_ClearMessage(wk, TRUE);
            TDownloadUtil_DimScreen(wk, FALSE);
            TDownloadUtil_PauseActors(wk, FALSE);
            TDownloadUtil_PrintTitle(wk, wk->mode, T_DOWNLOAD_TAB_BANNED_POKEMON);
            wk->seq = T_DOWNLOAD_RECEIVED_INPUT;
            TDownloadUtil_UpdateCursorMode(wk, FALSE, FALSE, FALSE);
        }
        break;
    case T_DOWNLOAD_RECEIVED_OPEN_DETAILS:
        TDownloadUtil_ClearMessage(wk, FALSE);
        wk->returnMode = wk->mode;
        TDownload_ExitReceived(wk);
        wk->seq = T_DOWNLOAD_DETAIL_INIT;
        wk->mode = T_DOWNLOAD_MODE_DETAIL;
        TDownload_InitMode(wk);
        break;
    case T_DOWNLOAD_RECEIVED_OPEN_SAVE_SLOTS:
        TDownloadUtil_ClearMessage(wk, TRUE);
        wk->returnMode = wk->mode;
        TDownload_ExitReceived(wk);
        wk->seq = T_DOWNLOAD_SAVED_INIT;
        wk->mode = T_DOWNLOAD_MODE_SAVED;
        TDownload_InitMode(wk);
        break;
    case T_DOWNLOAD_SEQ_END:
        break;
    }
}

static void TDownload_ExitReceived(TDownloadWork *wk) {
    TDownloadUtil_FreeList(wk);
    GFL_BGSysClearBG(2);
    wk->listPos[2] = wk->listPos[0];
    wk->listCursor[2] = wk->listCursor[0];
    wk->listScroll[2] = wk->listScroll[0];
}

static void TDownload_InitSaved(TDownloadWork *wk) {
    int i;

    GFL_BGSysMoveBG(2, BG_MOVE_SET_Y, 0);
    wk->listCount = wk->lastSlot + 1;
    wk->flags &= ~T_DOWNLOAD_FLAG_NO_SAVED;
    if (wk->listCount == 0) {
        wk->flags |= T_DOWNLOAD_FLAG_NO_SAVED;
    }
    TDownloadUtil_SetActorVisible(wk, T_DOWNLOAD_ACTOR_OBJ, 0, FALSE);
    TDownloadUtil_SetActorVisible(wk, T_DOWNLOAD_ACTOR_BUTTON, 2, FALSE);
    TDownloadUtil_SetActorVisible(wk, T_DOWNLOAD_ACTOR_BUTTON, 0, FALSE);
    TDownloadUtil_SetActorVisible(wk, T_DOWNLOAD_ACTOR_BUTTON, 1, FALSE);
    TDownloadUtil_InitModeWindows(wk, wk->mode);
    for (i = 0; i < wk->listCount; i++) {
        if (wk->saveFlags & (1 << (i + T_DOWNLOAD_SAVE_FLAG_SLOT_SHIFT))) {
            TDownloadUtil_PrintSlotName(wk, T_DOWNLOAD_SOURCE_SAVED, i);
            TDownloadUtil_SetActorVisible(wk, T_DOWNLOAD_ACTOR_OBJ, i + 6, TRUE);
        }
    }
    if (!(wk->flags & T_DOWNLOAD_FLAG_NO_SAVED)) {
        TDownloadUtil_SetActorVisible(wk, T_DOWNLOAD_ACTOR_OBJ, 2, TRUE);
        TDownloadUtil_MoveCursor(wk, T_DOWNLOAD_CURSOR_SLOTS, wk->slotCursor);
        if (!(wk->flags & T_DOWNLOAD_FLAG_SAVE_TO_FREE_SLOT)) {
            TDownloadUtil_PrintSlotInfo(wk, T_DOWNLOAD_SOURCE_SAVED, wk->slotCursor);
        }
    }
    TDownloadUtil_UpdateCursorMode(wk, FALSE, FALSE, FALSE);
    wk->seq = T_DOWNLOAD_SAVED_INPUT;
    if (!(wk->flags & T_DOWNLOAD_FLAG_RESUMING_SAVED)) {
        if (!(wk->flags & T_DOWNLOAD_FLAG_SAVE_TO_FREE_SLOT)) {
            TDownloadUtil_PrintMessage(wk, T_DOWNLOAD_WINDOW_MESSAGE, T_DOWNLOAD_MESSAGE_SLOTS_FULL, TRUE);
            TDownloadUtil_DimScreenUpload(wk, TRUE);
            TDownloadUtil_PauseActors(wk, TRUE);
            wk->seq = T_DOWNLOAD_SAVED_WAIT_INTRO;
        } else {
            TDownloadUtil_PrintMessage(wk, T_DOWNLOAD_WINDOW_MESSAGE, T_DOWNLOAD_MESSAGE_SAVING, FALSE);
            TDownloadUtil_PauseActors(wk, TRUE);
            wk->seq = T_DOWNLOAD_SAVED_START_FREE_SAVE;
            TDownloadUtil_SetActorVisible(wk, T_DOWNLOAD_ACTOR_OBJ, 2, FALSE);
        }
    }
    TDownloadUtil_PrintTitle(wk, wk->mode, T_DOWNLOAD_TAB_BANNED_POKEMON);
    wk->flags &= ~T_DOWNLOAD_FLAG_RESUMING_SAVED;
}

static void TDownload_SavedMain(TDownloadWork *wk) {
    if (PrintQueue_IsEmpty(wk->printQueue)) {
        if (TDownload_SavedTouch(wk) == FALSE) {
            TDownload_SavedKeys(wk);
        }
        if (wk->flags & T_DOWNLOAD_FLAG_SAVED_MOVED) {
            TDownloadUtil_MoveCursor(wk, T_DOWNLOAD_CURSOR_SLOTS, wk->slotCursor);
            TDownloadUtil_PrintSlotInfo(wk, T_DOWNLOAD_SOURCE_SAVED, wk->slotCursor);
            wk->flags &= ~T_DOWNLOAD_FLAG_SAVED_MOVED;
        }
    }
}

static BOOL TDownload_SavedTouch(TDownloadWork *wk) {
    int touched;
    s16 slot;
    u16 input = 0;
    BOOL moved = FALSE;
    BOOL result = FALSE;

    touched = TDownloadUtil_GetTouch(wk, FALSE, wk->mode);
    switch (touched) {
    case 3:
    case 4:
    case 5:
        slot = touched - 3;
        if (wk->saveFlags & (1 << (slot + T_DOWNLOAD_SAVE_FLAG_SLOT_SHIFT))) {
            wk->slotCursor = slot;
            moved = TRUE;
            GCTX_HIDSetUsingTouch(TRUE);
        }
        break;
    }
    if (moved == FALSE && touched == 0) {
        TDownloadUtil_PressButton(wk, T_DOWNLOAD_BUTTON_X, T_DOWNLOAD_BUTTON_STATE_PRESSED);
        input = T_DOWNLOAD_INPUT_TOUCH;
        GCTX_HIDSetUsingTouch(TRUE);
    }
    if (moved == TRUE) {
        wk->flags |= T_DOWNLOAD_FLAG_SAVED_MOVED;
        TDownloadUtil_SetCursorKeys(wk, TRUE);
        wk->seq = T_DOWNLOAD_SAVED_WAIT_PRINT;
        GFL_SndSEPlay(SEQ_SE_DECIDE1);
        GCTX_HIDSetUsingTouch(TRUE);
    }
    if (input != 0) {
        result = TRUE;
        wk->seq = T_DOWNLOAD_SAVED_WAIT_CLOSE_BUTTON;
        GFL_SndSEPlay(SEQ_SE_CANCEL1);
        TDownloadUtil_UpdateCursorMode(wk, FALSE, TRUE, FALSE);
    }
    return result;
}

static BOOL TDownload_SavedKeys(TDownloadWork *wk) {
    int input = 0;
    BOOL moved = FALSE;
    BOOL done = FALSE;
    BOOL result = FALSE;
    int pos;

    if (GCTX_HIDIsUsingTouch() == TRUE) {
        if (GCTX_HIDGetPressedKeys()) {
            TDownloadUtil_UpdateCursorMode(wk, TRUE, input, input);
            GFL_SndSEPlay(SEQ_SE_SELECT1);
        }
        done = TRUE;
    }
    if (done == FALSE) {
        if (GCTX_HIDGetTypedKeys() & PAD_KEY_UP) {
            pos = TDownloadSave_NextSlot(wk, FALSE, wk->slotCursor);
            if (pos != wk->slotCursor) {
                moved = TRUE;
                GFL_SndSEPlay(SEQ_SE_SELECT1);
            }
            wk->slotCursor = pos;
        } else if (GCTX_HIDGetTypedKeys() & PAD_KEY_DOWN) {
            pos = TDownloadSave_NextSlot(wk, TRUE, wk->slotCursor);
            if (pos != wk->slotCursor) {
                moved = TRUE;
                GFL_SndSEPlay(SEQ_SE_SELECT1);
            }
            wk->slotCursor = pos;
        } else if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_A) {
            TDownloadUtil_SetCursorKeys(wk, TRUE);
            wk->seq = T_DOWNLOAD_SAVED_WAIT_PRINT;
            GFL_SndSEPlay(SEQ_SE_DECIDE1);
            GCTX_HIDSetUsingTouch(FALSE);
        } else if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_B) {
            TDownloadUtil_PressButton(wk, T_DOWNLOAD_BUTTON_X, T_DOWNLOAD_BUTTON_STATE_PRESSED);
            input = T_DOWNLOAD_INPUT_KEY;
        }
    }
    if (moved == TRUE) {
        wk->flags |= T_DOWNLOAD_FLAG_SAVED_MOVED;
        TDownloadUtil_UpdateCursorMode(wk, TRUE, FALSE, FALSE);
    }
    if (input == T_DOWNLOAD_INPUT_KEY) {
        result = TRUE;
        wk->seq = T_DOWNLOAD_SAVED_WAIT_CLOSE_BUTTON;
        GFL_SndSEPlay(SEQ_SE_CANCEL1);
        TDownloadUtil_UpdateCursorMode(wk, TRUE, FALSE, FALSE);
    }
    return result;
}

static void TDownload_Saved(TDownloadWork *wk) {
    int result;
    int i;

    switch (wk->seq) {
    case T_DOWNLOAD_SAVED_INIT:
        wk->seq = T_DOWNLOAD_SAVED_INPUT;
    case T_DOWNLOAD_SAVED_WAIT_INTRO:
        if (TDownloadUtil_UpdateMessage(wk) == FALSE) {
            TDownloadUtil_ClearMessage(wk, TRUE);
            TDownloadUtil_DimScreen(wk, FALSE);
            TDownloadUtil_PauseActors(wk, FALSE);
            TDownloadUtil_PrintTitle(wk, wk->mode, T_DOWNLOAD_TAB_BANNED_POKEMON);
            wk->seq = T_DOWNLOAD_SAVED_INPUT;
            TDownloadUtil_UpdateCursorMode(wk, FALSE, FALSE, FALSE);
        }
        break;
    case T_DOWNLOAD_SAVED_INPUT:
        TDownload_SavedMain(wk);
        break;
    case T_DOWNLOAD_SAVED_WAIT_CLOSE_BUTTON:
        if (TDownloadUtil_IsButtonDone(wk, 0) == TRUE) {
            if (wk->flags & T_DOWNLOAD_FLAG_SAVED) {
                wk->seq = T_DOWNLOAD_SAVED_RETURN_RECEIVED;
                TDownloadUtil_SetActorVisible(wk, T_DOWNLOAD_ACTOR_OBJ, 2, FALSE);
                for (i = 0; i < 3; i++) {
                    TDownloadUtil_SetActorVisible(wk, T_DOWNLOAD_ACTOR_OBJ, i + 6, FALSE);
                }
            } else {
                TDownloadUtil_PrintMessage(wk, 7, T_DOWNLOAD_MESSAGE_QUIT_DELETING, FALSE);
                TDownloadUtil_InitTaskMenu(wk, T_DOWNLOAD_MENU_YES_NO);
                TDownloadUtil_DimScreen(wk, TRUE);
                TDownloadUtil_PauseActors(wk, TRUE);
                wk->seq = T_DOWNLOAD_SAVED_WAIT_CLOSE_MENU;
            }
        }
        break;
    case T_DOWNLOAD_SAVED_WAIT_CLOSE_MENU:
        result = TDownloadUtil_UpdateTaskMenu(wk);
        if (result != T_DOWNLOAD_MENU_PENDING) {
            TDownloadUtil_FreeTaskMenu(wk);
            TDownloadUtil_DimScreen(wk, FALSE);
            TDownloadUtil_PauseActors(wk, FALSE);
            if (result == 0) {
                TDownloadUtil_ClearMessage(wk, TRUE);
                if (wk->returnMode == -1) {
                    wk->seq = T_DOWNLOAD_SEQ_END;
                } else {
                    wk->seq = T_DOWNLOAD_SAVED_RETURN_RECEIVED;
                    TDownloadUtil_SetActorVisible(wk, T_DOWNLOAD_ACTOR_OBJ, 2, FALSE);
                    for (i = 0; i < 3; i++) {
                        TDownloadUtil_SetActorVisible(wk, T_DOWNLOAD_ACTOR_OBJ, i + 6, FALSE);
                    }
                }
                wk->flags &= ~(T_DOWNLOAD_FLAG_SAVE_TO_FREE_SLOT | T_DOWNLOAD_FLAG_SAVED);
            } else {
                TDownloadUtil_ClearMessage(wk, TRUE);
                wk->seq = T_DOWNLOAD_SAVED_INPUT;
                TDownloadUtil_PrintTitle(wk, wk->mode, T_DOWNLOAD_TAB_BANNED_POKEMON);
                TDownloadUtil_SetCursorKeys(wk, FALSE);
                wk->objFlags &= ~T_DOWNLOAD_OBJ_FLAG_RESULT;
                TDownloadUtil_UpdateCursorMode(wk, FALSE, FALSE, FALSE);
            }
        }
        break;
    case T_DOWNLOAD_SAVED_WAIT_BUTTON:
        if (TDownloadUtil_IsButtonDone(wk, 1) == TRUE) {
            wk->objFlags |= T_DOWNLOAD_OBJ_FLAG_LIST_MOVED;
            wk->seq = T_DOWNLOAD_SAVED_INPUT;
        }
        break;
    case T_DOWNLOAD_SAVED_WAIT_PRINT:
        if (PrintQueue_IsEmpty(wk->printQueue) == TRUE) {
            TDownloadUtil_UpdateCursorMode(wk, FALSE, FALSE, TRUE);
            wk->seq = T_DOWNLOAD_SAVED_OPEN_ACTION_MENU;
        }
        break;
    case T_DOWNLOAD_SAVED_OPEN_ACTION_MENU:
        if (TDownloadUtil_IsActorAnimating(wk, T_DOWNLOAD_ACTOR_OBJ, 2) == FALSE) {
            if (!(wk->flags & T_DOWNLOAD_FLAG_SAVED)) {
                TDownloadUtil_PrintMessage(wk, 7, T_DOWNLOAD_MESSAGE_DELETE_PROMPT, FALSE);
                TDownloadUtil_InitTaskMenu(wk, T_DOWNLOAD_MENU_YES_NO);
                TDownloadUtil_DimScreen(wk, TRUE);
                TDownloadUtil_PauseActors(wk, TRUE);
                wk->seq = T_DOWNLOAD_SAVED_WAIT_DELETE_MENU;
            } else {
                TDownloadUtil_PrintMessage(wk, 7, T_DOWNLOAD_MESSAGE_ACTIONS_PROMPT, FALSE);
                TDownloadUtil_InitTaskMenu(wk, T_DOWNLOAD_MENU_DETAILS);
                TDownloadUtil_DimScreen(wk, TRUE);
                TDownloadUtil_PauseActors(wk, TRUE);
                wk->seq = T_DOWNLOAD_SAVED_WAIT_DETAILS_MENU;
            }
        }
        break;
    case T_DOWNLOAD_SAVED_WAIT_DELETE_MENU:
        result = TDownloadUtil_UpdateTaskMenu(wk);
        if (result != T_DOWNLOAD_MENU_PENDING) {
            TDownloadUtil_FreeTaskMenu(wk);
            if (result == 0) {
                TDownloadUtil_PrintMessage(wk, 7, T_DOWNLOAD_MESSAGE_DELETE_CONFIRM, FALSE);
                TDownloadUtil_InitTaskMenu(wk, T_DOWNLOAD_MENU_YES_NO);
                wk->seq = T_DOWNLOAD_SAVED_WAIT_DELETE_CONFIRM;
            } else {
                TDownloadUtil_DimScreen(wk, FALSE);
                TDownloadUtil_PauseActors(wk, FALSE);
                TDownloadUtil_ClearMessage(wk, TRUE);
                wk->seq = T_DOWNLOAD_SAVED_INPUT;
                TDownloadUtil_PrintTitle(wk, wk->mode, T_DOWNLOAD_TAB_BANNED_POKEMON);
                TDownloadUtil_SetCursorKeys(wk, FALSE);
                TDownloadUtil_UpdateCursorMode(wk, FALSE, FALSE, FALSE);
            }
        }
        break;
    case T_DOWNLOAD_SAVED_WAIT_DETAILS_MENU:
        result = TDownloadUtil_UpdateTaskMenu(wk);
        if (result != T_DOWNLOAD_MENU_PENDING) {
            TDownloadUtil_FreeTaskMenu(wk);
            if (result == 0) {
                TDownloadUtil_ClearMessage(wk, TRUE);
                TDownloadUtil_DimScreen(wk, FALSE);
                TDownloadUtil_PauseActors(wk, FALSE);
                wk->seq = T_DOWNLOAD_SAVED_OPEN_DETAILS;
                wk->flags |= T_DOWNLOAD_FLAG_RESUMING_SAVED;
                TDownloadUtil_SetActorVisible(wk, T_DOWNLOAD_ACTOR_OBJ, 2, FALSE);
                for (i = 0; i < 3; i++) {
                    TDownloadUtil_SetActorVisible(wk, T_DOWNLOAD_ACTOR_OBJ, i + 6, FALSE);
                }
            } else {
                TDownloadUtil_DimScreen(wk, FALSE);
                TDownloadUtil_PauseActors(wk, FALSE);
                TDownloadUtil_ClearMessage(wk, TRUE);
                wk->seq = T_DOWNLOAD_SAVED_INPUT;
                TDownloadUtil_PrintTitle(wk, wk->mode, T_DOWNLOAD_TAB_BANNED_POKEMON);
                TDownloadUtil_SetCursorKeys(wk, FALSE);
                TDownloadUtil_UpdateCursorMode(wk, FALSE, FALSE, FALSE);
            }
        }
        break;
    case T_DOWNLOAD_SAVED_WAIT_DELETE_CONFIRM:
        result = TDownloadUtil_UpdateTaskMenu(wk);
        if (result != T_DOWNLOAD_MENU_PENDING) {
            TDownloadUtil_FreeTaskMenu(wk);
            if (result == 0) {
                for (i = 0; i < 6; i++) {
                    TDownloadUtil_ClearWindow(wk, i);
                }
                TDownloadUtil_ClearMessage(wk, TRUE);
                TDownloadUtil_PrintTitle(wk, wk->mode, T_DOWNLOAD_TAB_BANNED_POKEMON);
                TDownloadUtil_PrintMessage(wk, T_DOWNLOAD_WINDOW_MESSAGE, T_DOWNLOAD_MESSAGE_DELETED, TRUE);
                TDownloadUtil_PauseActors(wk, TRUE);
                TDownloadUtil_ShowSlot(wk, 1, wk->slotCursor);
                wk->seq = T_DOWNLOAD_SAVED_WAIT_DELETED_MESSAGE;
            } else {
                TDownloadUtil_DimScreen(wk, FALSE);
                TDownloadUtil_PauseActors(wk, FALSE);
                TDownloadUtil_ClearMessage(wk, TRUE);
                wk->seq = T_DOWNLOAD_SAVED_INPUT;
                TDownloadUtil_PrintTitle(wk, wk->mode, T_DOWNLOAD_TAB_BANNED_POKEMON);
                TDownloadUtil_SetCursorKeys(wk, FALSE);
                TDownloadUtil_UpdateCursorMode(wk, FALSE, FALSE, FALSE);
            }
        }
        break;
    case T_DOWNLOAD_SAVED_RETURN_RECEIVED:
        TDownloadUtil_ClearMessage(wk, FALSE);
        wk->returnMode = wk->mode;
        TDownload_ExitSaved(wk);
        wk->seq = T_DOWNLOAD_RECEIVED_INIT;
        wk->mode = T_DOWNLOAD_MODE_RECEIVED;
        TDownload_InitMode(wk);
        wk->flags &= ~(T_DOWNLOAD_FLAG_SAVE_TO_FREE_SLOT | T_DOWNLOAD_FLAG_SAVED);
        break;
    case T_DOWNLOAD_SAVED_OPEN_DETAILS:
        TDownloadUtil_ClearMessage(wk, FALSE);
        wk->returnMode = wk->mode;
        TDownload_ExitSaved(wk);
        wk->seq = T_DOWNLOAD_DETAIL_INIT;
        wk->mode = T_DOWNLOAD_MODE_DETAIL;
        TDownload_InitMode(wk);
        wk->flags &= ~T_DOWNLOAD_FLAG_SAVE_TO_FREE_SLOT;
        break;
    case T_DOWNLOAD_SAVED_WAIT_DELETED_MESSAGE:
        if (TDownloadUtil_UpdateMessage(wk) == FALSE) {
            TDownloadUtil_PrintMessage(wk, T_DOWNLOAD_WINDOW_MESSAGE, T_DOWNLOAD_MESSAGE_SAVING, FALSE);
            wk->seq = T_DOWNLOAD_SAVED_START_SELECTED_SAVE;
        }
        break;
    case T_DOWNLOAD_SAVED_START_FREE_SAVE:
        if (PrintQueue_IsEmpty(wk->printQueue)) {
            TDownloadSave_StartSave(wk, wk->listPos[2], TDownloadSave_FindFreeSlot(wk));
            TDownloadSave_CreateWaitIcon(wk);
            wk->seq = T_DOWNLOAD_SAVED_WAIT_SAVE;
        }
        break;
    case T_DOWNLOAD_SAVED_START_SELECTED_SAVE:
        if (PrintQueue_IsEmpty(wk->printQueue)) {
            TDownloadSave_StartSave(wk, wk->listPos[2], wk->slotCursor);
            TDownloadSave_CreateWaitIcon(wk);
            wk->seq = T_DOWNLOAD_SAVED_WAIT_SAVE;
        }
        break;
    case T_DOWNLOAD_SAVED_WAIT_SAVE:
        if (TDownloadSave_UpdateSave(wk) == FALSE) {
            wk->listCount = wk->lastSlot + 1;
            wk->slotCursor = wk->copyDest;
            TDownloadSave_FreeWaitIcon(wk);
            TDownloadUtil_PrintMessage(wk, T_DOWNLOAD_WINDOW_MESSAGE, T_DOWNLOAD_MESSAGE_SAVED, TRUE);
            wk->seq = T_DOWNLOAD_SAVED_WAIT_SAVED_MESSAGE;
            GFL_SndSEPlay(SEQ_SE_DECIDE1);
            TDownloadUtil_ShowSlot(wk, 0, wk->slotCursor);
            for (i = 0; i < wk->listCount; i++) {
                if (wk->saveFlags & (1 << (i + T_DOWNLOAD_SAVE_FLAG_SLOT_SHIFT))) {
                    TDownloadUtil_PrintSlotName(wk, T_DOWNLOAD_SOURCE_SAVED, i);
                    TDownloadUtil_SetActorVisible(wk, T_DOWNLOAD_ACTOR_OBJ, i + 6, TRUE);
                }
            }
            TDownloadUtil_MoveCursor(wk, T_DOWNLOAD_CURSOR_SLOTS, wk->slotCursor);
            TDownloadUtil_PauseActors(wk, TRUE);
            TDownloadUtil_PrintSlotInfo(wk, T_DOWNLOAD_SOURCE_SAVED, wk->slotCursor);
        }
        break;
    case T_DOWNLOAD_SAVED_WAIT_SAVED_MESSAGE:
        if (TDownloadUtil_UpdateMessage(wk) == FALSE) {
            TDownloadUtil_ClearMessage(wk, TRUE);
            TDownloadUtil_DimScreen(wk, FALSE);
            TDownloadUtil_PauseActors(wk, FALSE);
            TDownloadUtil_PrintTitle(wk, wk->mode, T_DOWNLOAD_TAB_BANNED_POKEMON);
            TDownloadUtil_SetCursorKeys(wk, FALSE);
            wk->seq = T_DOWNLOAD_SAVED_INPUT;
            wk->flags |= T_DOWNLOAD_FLAG_SAVED;
            TDownloadUtil_UpdateCursorMode(wk, FALSE, FALSE, FALSE);
        }
        break;
    case T_DOWNLOAD_SEQ_END:
        break;
    }
}

static void TDownload_ExitSaved(TDownloadWork *wk) {
    int i;

    for (i = 0; i < 3; i++) {
        TDownloadUtil_SetActorVisible(wk, T_DOWNLOAD_ACTOR_OBJ, i + 6, FALSE);
    }
    TDownloadUtil_ExitModeWindows(wk, wk->mode);
}
