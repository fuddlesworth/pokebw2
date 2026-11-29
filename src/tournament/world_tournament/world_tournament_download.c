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
    WORLD_TOURNAMENT_DOWNLOAD_DETAIL_KEY_INPUT_NONE = 0,
    WORLD_TOURNAMENT_DOWNLOAD_DETAIL_KEY_INPUT_TAB = 1,
    WORLD_TOURNAMENT_DOWNLOAD_DETAIL_KEY_INPUT_PAGE = 2,
    WORLD_TOURNAMENT_DOWNLOAD_DETAIL_KEY_INPUT_JUMP = 3,
};

// Touch changes redraw a page, or drag the page scroll bar.
enum {
    WORLD_TOURNAMENT_DOWNLOAD_DETAIL_TOUCH_INPUT_NONE = 0,
    WORLD_TOURNAMENT_DOWNLOAD_DETAIL_TOUCH_INPUT_CHANGED = 1,
    WORLD_TOURNAMENT_DOWNLOAD_DETAIL_TOUCH_INPUT_DRAG = 2,
};

// Buttons processed by either details input handler.
enum {
    WORLD_TOURNAMENT_DOWNLOAD_DETAIL_BUTTON_NONE = 0,
    WORLD_TOURNAMENT_DOWNLOAD_DETAIL_BUTTON_BACK = 1,
    WORLD_TOURNAMENT_DOWNLOAD_DETAIL_BUTTON_PREVIOUS_PAGE = 2,
    WORLD_TOURNAMENT_DOWNLOAD_DETAIL_BUTTON_NEXT_PAGE = 3,
};

// The details screen's touch controls, in its rectangle table order.
enum {
    WORLD_TOURNAMENT_DOWNLOAD_DETAIL_TOUCH_BACK = 1,
    WORLD_TOURNAMENT_DOWNLOAD_DETAIL_TOUCH_NEXT_PAGE = 2,
    WORLD_TOURNAMENT_DOWNLOAD_DETAIL_TOUCH_PREVIOUS_PAGE = 3,
    WORLD_TOURNAMENT_DOWNLOAD_DETAIL_TOUCH_POKEMON_TAB = 4,
    WORLD_TOURNAMENT_DOWNLOAD_DETAIL_TOUCH_ITEMS_TAB = 5,
    WORLD_TOURNAMENT_DOWNLOAD_DETAIL_TOUCH_MOVES_TAB = 6,
    WORLD_TOURNAMENT_DOWNLOAD_DETAIL_TOUCH_SCROLL_BAR = 7,
};

// The saved screen sequence; these values share wk->seq with the other screens.
enum {
    WORLD_TOURNAMENT_DOWNLOAD_SAVED_INIT = 0,
    WORLD_TOURNAMENT_DOWNLOAD_SAVED_WAIT_INTRO = 10,
    WORLD_TOURNAMENT_DOWNLOAD_SAVED_INPUT = 100,
    WORLD_TOURNAMENT_DOWNLOAD_SAVED_WAIT_CLOSE_BUTTON = 110,
    WORLD_TOURNAMENT_DOWNLOAD_SAVED_WAIT_CLOSE_MENU = 115,
    WORLD_TOURNAMENT_DOWNLOAD_SAVED_WAIT_BUTTON = 120,
    WORLD_TOURNAMENT_DOWNLOAD_SAVED_WAIT_PRINT = 130,
    WORLD_TOURNAMENT_DOWNLOAD_SAVED_OPEN_ACTION_MENU = 200,
    WORLD_TOURNAMENT_DOWNLOAD_SAVED_WAIT_DELETE_MENU = 210,
    WORLD_TOURNAMENT_DOWNLOAD_SAVED_WAIT_DETAILS_MENU = 220,
    WORLD_TOURNAMENT_DOWNLOAD_SAVED_WAIT_DELETE_CONFIRM = 240,
    WORLD_TOURNAMENT_DOWNLOAD_SAVED_RETURN_RECEIVED = 300,
    WORLD_TOURNAMENT_DOWNLOAD_SAVED_OPEN_DETAILS = 310,
    WORLD_TOURNAMENT_DOWNLOAD_SAVED_WAIT_DELETED_MESSAGE = 400,
    WORLD_TOURNAMENT_DOWNLOAD_SAVED_START_FREE_SAVE = 405,
    WORLD_TOURNAMENT_DOWNLOAD_SAVED_START_SELECTED_SAVE = 410,
    WORLD_TOURNAMENT_DOWNLOAD_SAVED_WAIT_SAVE = 500,
    WORLD_TOURNAMENT_DOWNLOAD_SAVED_WAIT_SAVED_MESSAGE = 510,
};

// The received screen sequence; these values share wk->seq with the other screens.
enum {
    WORLD_TOURNAMENT_DOWNLOAD_RECEIVED_INIT = 0,
    WORLD_TOURNAMENT_DOWNLOAD_RECEIVED_WAIT_LIST = 5,
    WORLD_TOURNAMENT_DOWNLOAD_RECEIVED_WAIT_INTRO = 10,
    WORLD_TOURNAMENT_DOWNLOAD_RECEIVED_INPUT = 100,
    WORLD_TOURNAMENT_DOWNLOAD_RECEIVED_WAIT_CLOSE_BUTTON = 110,
    WORLD_TOURNAMENT_DOWNLOAD_RECEIVED_WAIT_CLOSE_MENU = 115,
    WORLD_TOURNAMENT_DOWNLOAD_RECEIVED_WAIT_ARROW = 120,
    WORLD_TOURNAMENT_DOWNLOAD_RECEIVED_WAIT_PRINT = 130,
    WORLD_TOURNAMENT_DOWNLOAD_RECEIVED_OPEN_ACTION_MENU = 200,
    WORLD_TOURNAMENT_DOWNLOAD_RECEIVED_WAIT_ACTION_MENU = 210,
    WORLD_TOURNAMENT_DOWNLOAD_RECEIVED_SHOW_ALREADY_SAVED = 230,
    WORLD_TOURNAMENT_DOWNLOAD_RECEIVED_WAIT_ALREADY_SAVED = 240,
    WORLD_TOURNAMENT_DOWNLOAD_RECEIVED_OPEN_DETAILS = 300,
    WORLD_TOURNAMENT_DOWNLOAD_RECEIVED_OPEN_SAVE_SLOTS = 400,
};

// The detail screen sequence; these values share wk->seq with the other screens.
enum {
    WORLD_TOURNAMENT_DOWNLOAD_DETAIL_INIT = 0,
    WORLD_TOURNAMENT_DOWNLOAD_DETAIL_INPUT = 100,
    WORLD_TOURNAMENT_DOWNLOAD_DETAIL_WAIT_BACK_BUTTON = 110,
    WORLD_TOURNAMENT_DOWNLOAD_DETAIL_WAIT_PREVIOUS_BUTTON = 120,
    WORLD_TOURNAMENT_DOWNLOAD_DETAIL_WAIT_NEXT_BUTTON = 130,
    WORLD_TOURNAMENT_DOWNLOAD_DETAIL_RETURN = 300,
};

// The select screen sequence; these values share wk->seq with the other screens.
enum {
    WORLD_TOURNAMENT_DOWNLOAD_SELECT_INIT = 0,
    WORLD_TOURNAMENT_DOWNLOAD_SELECT_WAIT_INTRO = 10,
    WORLD_TOURNAMENT_DOWNLOAD_SELECT_INPUT = 100,
    WORLD_TOURNAMENT_DOWNLOAD_SELECT_WAIT_CLOSE_BUTTON = 110,
    WORLD_TOURNAMENT_DOWNLOAD_SELECT_WAIT_BUTTON = 120,
    WORLD_TOURNAMENT_DOWNLOAD_SELECT_WAIT_PRINT = 130,
    WORLD_TOURNAMENT_DOWNLOAD_SELECT_OPEN_ACTION_MENU = 200,
    WORLD_TOURNAMENT_DOWNLOAD_SELECT_WAIT_ACTION_MENU = 210,
    WORLD_TOURNAMENT_DOWNLOAD_SELECT_OPEN_DETAILS = 300,
    WORLD_TOURNAMENT_DOWNLOAD_SELECT_EMPTY = 500,
};

// The Pokémon World Tournament's downloaded tournaments: the tournaments received over Wi-Fi, which can be saved in one
// of the save's three slots, the tournaments in the slots, and the details of one. The name is ours, after the ROM's
// "t_download_graphic.c" and "t_download_save.c". Each screen steps through its own seq: 0 starts it, 100 is its main
// loop and 10000 ends the process

#define WORLD_TOURNAMENT_DOWNLOAD_SEQUENCE_END 10000

// The bits of the work's flags
// The save has no tournament
#define WORLD_TOURNAMENT_DOWNLOAD_FLAG_NO_SAVED 0x1
// The details are to be printed again
#define WORLD_TOURNAMENT_DOWNLOAD_FLAG_REDRAW 0x200
#define WORLD_TOURNAMENT_DOWNLOAD_FLAG_RECEIVED_SHOWN 0x400
#define WORLD_TOURNAMENT_DOWNLOAD_FLAG_SELECT_SHOWN 0x800
#define WORLD_TOURNAMENT_DOWNLOAD_FLAG_SELECTED 0x4000
#define WORLD_TOURNAMENT_DOWNLOAD_FLAG_PAGE 0x8000
// Entering the saved screen saves directly into the first free slot.
#define WORLD_TOURNAMENT_DOWNLOAD_FLAG_SAVE_TO_FREE_SLOT 0x10000
#define WORLD_TOURNAMENT_DOWNLOAD_FLAG_SAVED 0x20000
// Returning from details resumes the saved screen without its initial prompt.
#define WORLD_TOURNAMENT_DOWNLOAD_FLAG_RESUMING_SAVED 0x40000
#define WORLD_TOURNAMENT_DOWNLOAD_FLAG_SELECT_MOVED 0x100000
#define WORLD_TOURNAMENT_DOWNLOAD_FLAG_SAVED_MOVED 0x200000
// The page of the tab can't change, as it has only one
#define WORLD_TOURNAMENT_DOWNLOAD_FLAG_ONE_PAGE 0x400000
#define WORLD_TOURNAMENT_DOWNLOAD_FLAG_TAB 0x800000
#define WORLD_TOURNAMENT_DOWNLOAD_FLAG_LIST_PRINTED 0x1000000

// How a button was pressed
enum {
    WORLD_TOURNAMENT_DOWNLOAD_INPUT_KEY = 1,
    WORLD_TOURNAMENT_DOWNLOAD_INPUT_TOUCH,
};

static BOOL WorldTournamentDownload_Init(GameProc *proc, u32 *state, void *param, void *work);
static BOOL WorldTournamentDownload_Exit(GameProc *proc, u32 *state, void *param, void *work);
static BOOL WorldTournamentDownload_Main(GameProc *proc, u32 *state, void *param, void *work);
static void WorldTournamentDownload_InitWork(TDownloadWork *wk);
static void WorldTournamentDownload_Update(TDownloadWork *wk);
static void WorldTournamentDownload_ExitWork(TDownloadWork *wk);
static void WorldTournamentDownload_InitMode(TDownloadWork *wk);
static void WorldTournamentDownload_RunMode(TDownloadWork *wk);
static void WorldTournamentDownload_FlushWindows(TDownloadWork *wk);
static void WorldTournamentDownload_InitSelect(TDownloadWork *wk);
static void WorldTournamentDownload_SelectMain(TDownloadWork *wk);
static BOOL WorldTournamentDownload_SelectTouch(TDownloadWork *wk);
static BOOL WorldTournamentDownload_SelectKeys(TDownloadWork *wk);
static BOOL WorldTournamentDownload_WaitInput(TDownloadWork *wk);
static void WorldTournamentDownload_Select(TDownloadWork *wk);
static void WorldTournamentDownload_ExitSelect(TDownloadWork *wk);
static void WorldTournamentDownload_InitDetail(TDownloadWork *wk);
static void WorldTournamentDownload_DetailMain(TDownloadWork *wk);
static BOOL WorldTournamentDownload_DetailTouch(TDownloadWork *wk);
static BOOL WorldTournamentDownload_DetailKeys(TDownloadWork *wk);
static void WorldTournamentDownload_Detail(TDownloadWork *wk);
static void WorldTournamentDownload_ExitDetail(TDownloadWork *wk);
static void WorldTournamentDownload_InitReceived(TDownloadWork *wk);
static void WorldTournamentDownload_ReceivedMain(TDownloadWork *wk);
static BOOL WorldTournamentDownload_ReceivedTouch(TDownloadWork *wk);
static BOOL WorldTournamentDownload_ReceivedKeys(TDownloadWork *wk);
static void WorldTournamentDownload_Received(TDownloadWork *wk);
static void WorldTournamentDownload_ExitReceived(TDownloadWork *wk);
static void WorldTournamentDownload_InitSaved(TDownloadWork *wk);
static void WorldTournamentDownload_SavedMain(TDownloadWork *wk);
static BOOL WorldTournamentDownload_SavedTouch(TDownloadWork *wk);
static BOOL WorldTournamentDownload_SavedKeys(TDownloadWork *wk);
static void WorldTournamentDownload_Saved(TDownloadWork *wk);
static void WorldTournamentDownload_ExitSaved(TDownloadWork *wk);

const GameProcFunctions WORLD_TOURNAMENT_DOWNLOAD_PROC_FUNCTIONS = {
    WorldTournamentDownload_Init,
    WorldTournamentDownload_Main,
    WorldTournamentDownload_Exit,
};

static void (*sWorldTournamentDownloadModeInits[WORLD_TOURNAMENT_DOWNLOAD_MODE_COUNT])(TDownloadWork *wk) = {
    WorldTournamentDownload_InitSaved,
    WorldTournamentDownload_InitReceived,
    WorldTournamentDownload_InitSelect,
    WorldTournamentDownload_InitDetail,
};

static void (*sWorldTournamentDownloadModeMains[WORLD_TOURNAMENT_DOWNLOAD_MODE_COUNT])(TDownloadWork *wk) = {
    WorldTournamentDownload_Saved,
    WorldTournamentDownload_Received,
    WorldTournamentDownload_Select,
    WorldTournamentDownload_Detail,
};

static BOOL WorldTournamentDownload_Init(GameProc *proc, u32 *state, void *param, void *work) {
    TDownloadWork *wk;

    GFL_OvlLoad(OVERLAY_APP_UI);
    GFL_HeapCreateChild(HEAPID_USER, HEAPID_WORLD_TOURNAMENT_RECORD, 0x40000);
    wk = GFL_ProcInitSubsystem(proc, sizeof(TDownloadWork), HEAPID_WORLD_TOURNAMENT_RECORD);
    MI_CpuFill8(wk, 0, sizeof(TDownloadWork));
    wk->heapId = HEAPID_WORLD_TOURNAMENT_RECORD;
    wk->param = param;
    wk->graphic = WorldTournamentDownloadGraphic_Create(0, wk->heapId);
    wk->font = GFL_FontCreate(ARCID_FONT, 0, 0, FALSE, wk->heapId);
    wk->wordSet = GFL_WordSetSystemCreate(8, 40, wk->heapId);
    wk->msgData[0] =
        GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_WORLD_TOURNAMENT_DOWNLOAD, wk->heapId);
    wk->msgData[1] = NULL;
    wk->printQueue = PrintQueue_CreateDefault(wk->heapId);
    wk->tcbEx = GFL_TCBExManagerCreate(wk->heapId, wk->heapId, 32, 32);
    wk->stream = NULL;
    wk->streamString = NULL;
    wk->waitIcon = NULL;
    WorldTournamentDownload_InitWork(wk);
    GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, 0, 6, 1, wk->heapId);
    return TRUE;
}

static BOOL WorldTournamentDownload_Exit(GameProc *proc, u32 *state, void *param, void *work) {
    TDownloadWork *wk = work;
    HeapID heapId;
    int i;

    WorldTournamentDownload_ExitWork(wk);
    WorldTournamentDownloadSave_FreeSaved(wk);
    KeyCursor_Free(wk->keyCursor);
    AppTaskMenuResource_Free(wk->taskMenuResource);
    for (i = 0; i < 2; i++) {
        if (wk->msgData[i] != NULL) {
            GFL_MessageDataFree(wk->msgData[i]);
            wk->msgData[i] = NULL;
        }
    }
    WorldTournamentDownloadSave_FreeWaitIcon(wk);
    PrintQueue_Free(wk->printQueue);
    GFL_WordSetSystemFree(wk->wordSet);
    GFL_FontFree(wk->font);
    GFL_TCBExManagerFree(wk->tcbEx);
    WorldTournamentDownloadGraphic_Delete(wk->graphic);
    heapId = wk->heapId;
    GFL_ProcReleaseSubsystem(proc);
    GFL_HeapDelete(heapId);
    GFL_OvlUnload(OVERLAY_APP_UI);
    return TRUE;
}

enum {
    STEP_WAIT_WIPE_IN,
    STEP_WAIT_SEQUENCE_END,
    STEP_WIPE_OUT,
    STEP_WAIT_WIPE_OUT,
};

static BOOL WorldTournamentDownload_Main(GameProc *proc, u32 *state, void *param, void *work) {
    TDownloadWork *wk = work;

    switch (*state) {
    case STEP_WAIT_WIPE_IN:
        if (GFL_WipeIsFinished()) {
            (*state)++;
        }
        break;
    case STEP_WAIT_SEQUENCE_END:
        if (wk->seq == WORLD_TOURNAMENT_DOWNLOAD_SEQUENCE_END && PrintQueue_IsEmpty(wk->printQueue) == TRUE) {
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
    WorldTournamentDownload_Update(wk);
    GFL_TCBExManagerUpdate(wk->tcbEx);
    WorldTournamentDownloadSave_UpdateWaitIcon(wk);
    WorldTournamentDownload_FlushWindows(wk);
    WorldTournamentDownloadGraphic_Main(wk->graphic);
    WorldTournamentDownloadGraphic_Begin3D(wk->graphic);
    WorldTournamentDownloadGraphic_End3D(wk->graphic);
    return FALSE;
}

static void WorldTournamentDownload_InitWork(TDownloadWork *wk) {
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
    wk->slotPosition = 0;
    wk->slotCursor = 0;
    for (i = 0; i < 3; i++) {
        wk->listPosition[i] = 0;
        wk->listCursor[i] = 0;
        wk->listScroll[i] = 0;
    }
    for (i = 0; i < WORLD_TOURNAMENT_DOWNLOAD_TABS; i++) {
        wk->itemCount[i] = 0;
        wk->pageCount[i] = 0;
        wk->page[i] = 0;
    }
    wk->lastSlot = -1;
    wk->paletteAnimCount = 0;
    wk->tab = WORLD_TOURNAMENT_DOWNLOAD_TAB_BANNED_POKEMON;
    wk->returnMode = -1;
    wk->sequenceAfterList = 0;
    for (i = 0; i < WORLD_TOURNAMENT_DOWNLOAD_WINDOW_COUNT; i++) {
        wk->windows[i].window = NULL;
    }
    wk->list = NULL;
    wk->record = NULL;
    for (i = 0; i < WORLD_TOURNAMENT_DOWNLOAD_SAVE_SLOTS; i++) {
        wk->savedData[i] = NULL;
    }
    wk->objPosition = GFL_ArcSystemReadHeapNew(ARCID_T_DOWNLOAD, 16, wk->heapId);
    wk->unk284 = NULL;
    for (i = 0; i < WORLD_TOURNAMENT_DOWNLOAD_RECEIVED_MAX; i++) {
        wk->receivedData[i] = NULL;
    }
    wk->slotCount = WorldTournamentDownloadSave_LoadSaved(wk);
    wk->slotPosition = WorldTournamentDownloadSave_FindSlot(wk, 0);
    wk->receivedCount = 0;
    if (wk->mode == WORLD_TOURNAMENT_DOWNLOAD_MODE_RECEIVED) {
        wk->receivedCount = WorldTournamentDownloadSave_LoadDownloaded(wk);
    }
    WorldTournamentDownloadUtil_Init(wk);
    AppPrintSystemCommon_Init(&wk->printWait, 6);
    wk->keyCursor = KeyCursor_Create(15, TRUE, TRUE, wk->heapId);
    WorldTournamentDownload_InitMode(wk);
}

static void WorldTournamentDownload_Update(TDownloadWork *wk) {
    WorldTournamentDownload_RunMode(wk);
    WorldTournamentDownloadUtil_ScrollBG(wk);
    WorldTournamentDownloadUtil_Nop(wk);
}

static void WorldTournamentDownload_ExitWork(TDownloadWork *wk) {
    int i;

    if (wk->objFlags & WORLD_TOURNAMENT_DOWNLOAD_OBJ_FLAG_YES) {
        if (wk->param->yesVar != NULL) {
            *wk->param->yesVar = TRUE;
        }
    } else {
        if (wk->param->yesVar != NULL) {
            *wk->param->yesVar = FALSE;
        }
    }
    if (wk->flags & WORLD_TOURNAMENT_DOWNLOAD_FLAG_SELECTED) {
        if (wk->param->slotVar != NULL) {
            *wk->param->slotVar = wk->slotPosition + 1;
        }
    } else {
        if (wk->param->slotVar != NULL) {
            *wk->param->slotVar = 0;
        }
    }
    WorldTournamentDownloadUtil_FreeList(wk);
    for (i = 0; i < WORLD_TOURNAMENT_DOWNLOAD_RECEIVED_MAX; i++) {
        if (wk->receivedData[i] != NULL) {
            GFL_HeapFree(wk->receivedData[i]);
            wk->receivedData[i] = NULL;
        }
    }
    GFL_HeapFree(wk->objPosition);
    if (wk->unk284 != NULL) {
        GFL_HeapFree(wk->unk284);
    }
    WorldTournamentDownloadUtil_Exit(wk);
}

static void WorldTournamentDownload_InitMode(TDownloadWork *wk) {
    if (wk->mode >= 0 && wk->mode < WORLD_TOURNAMENT_DOWNLOAD_MODE_COUNT) {
        sWorldTournamentDownloadModeInits[wk->mode](wk);
    }
}

static void WorldTournamentDownload_RunMode(TDownloadWork *wk) {
    if (wk->mode >= 0 && wk->mode < WORLD_TOURNAMENT_DOWNLOAD_MODE_COUNT) {
        sWorldTournamentDownloadModeMains[wk->mode](wk);
    }
}

static void WorldTournamentDownload_FlushWindows(TDownloadWork *wk) {
    int i;

    PrintQueue_Main(wk->printQueue);
    for (i = 0; i < WORLD_TOURNAMENT_DOWNLOAD_WINDOW_COUNT; i++) {
        if (wk->windows[i].window != NULL) {
            PrintWindow_Flush(&wk->windows[i], wk->printQueue);
            if (wk->mapFlushMask & (1 << i)) {
                BmpWindow_FlushMap(wk->windows[i].window);
                GFL_BGSystemLoadScript(BmpWindow_GetBGIndex(wk->windows[i].window));
                wk->mapFlushMask &= ~(1 << i);
            }
        }
    }
}

static void WorldTournamentDownload_InitSelect(TDownloadWork *wk) {
    int i;

    GFL_BGSystemMoveBG(2, BG_MOVE_SET_Y, 0);
    wk->listCount = wk->lastSlot + 1;
    wk->flags &= ~WORLD_TOURNAMENT_DOWNLOAD_FLAG_NO_SAVED;
    if (wk->listCount == 0) {
        wk->flags |= WORLD_TOURNAMENT_DOWNLOAD_FLAG_NO_SAVED;
    }
    for (i = 0; i < wk->listCount; i++) {
        if (wk->saveFlags & (1 << (i + WORLD_TOURNAMENT_DOWNLOAD_SAVE_FLAG_SLOT_SHIFT))) {
            WorldTournamentDownloadUtil_SetActorVisible(wk, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_OBJ, i + 6, TRUE);
        }
    }
    WorldTournamentDownloadUtil_SetActorVisible(wk, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_OBJ, 0, FALSE);
    WorldTournamentDownloadUtil_PrintTitle(wk, wk->mode, WORLD_TOURNAMENT_DOWNLOAD_TAB_BANNED_POKEMON);
    if (wk->flags & WORLD_TOURNAMENT_DOWNLOAD_FLAG_NO_SAVED) {
        WorldTournamentDownloadUtil_SetActorVisible(wk, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_OBJ, 2, FALSE);
    } else {
        WorldTournamentDownloadUtil_SetActorVisible(wk, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_OBJ, 2, TRUE);
        WorldTournamentDownloadUtil_MoveCursor(wk, WORLD_TOURNAMENT_DOWNLOAD_CURSOR_SLOTS, wk->slotPosition);
        WorldTournamentDownloadUtil_SetCursorKeys(wk, FALSE);
    }
    WorldTournamentDownloadUtil_SetActorVisible(wk, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_BUTTON, 2, FALSE);
    WorldTournamentDownloadUtil_SetActorVisible(wk, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_BUTTON, 0, FALSE);
    WorldTournamentDownloadUtil_SetActorVisible(wk, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_BUTTON, 1, FALSE);
    WorldTournamentDownloadUtil_InitModeWindows(wk, wk->mode);
    for (i = 0; i < wk->listCount; i++) {
        if (wk->saveFlags & (1 << (i + WORLD_TOURNAMENT_DOWNLOAD_SAVE_FLAG_SLOT_SHIFT))) {
            WorldTournamentDownloadUtil_PrintSlotName(wk, WORLD_TOURNAMENT_DOWNLOAD_SOURCE_SAVED, i);
        }
    }
    if (wk->flags & WORLD_TOURNAMENT_DOWNLOAD_FLAG_NO_SAVED) {
        wk->seq = WORLD_TOURNAMENT_DOWNLOAD_SELECT_EMPTY;
        return;
    }
    if (!(wk->flags & WORLD_TOURNAMENT_DOWNLOAD_FLAG_SELECT_SHOWN)) {
        WorldTournamentDownloadUtil_PrintMessage(wk, WORLD_TOURNAMENT_DOWNLOAD_WINDOW_MESSAGE,
                                                 WORLD_TOURNAMENT_DOWNLOAD_MESSAGE_SELECT_INTRO, TRUE);
        WorldTournamentDownloadUtil_DimScreen(wk, TRUE);
        WorldTournamentDownloadUtil_PauseActors(wk, TRUE);
        wk->seq = WORLD_TOURNAMENT_DOWNLOAD_SELECT_WAIT_INTRO;
        wk->flags |= WORLD_TOURNAMENT_DOWNLOAD_FLAG_SELECT_SHOWN;
    }
    WorldTournamentDownloadUtil_UpdateCursorMode(wk, FALSE, FALSE, FALSE);
    WorldTournamentDownloadUtil_PrintSlotInfo(wk, WORLD_TOURNAMENT_DOWNLOAD_SOURCE_SAVED, wk->slotPosition);
}

static void WorldTournamentDownload_SelectMain(TDownloadWork *wk) {
    if (PrintQueue_IsEmpty(wk->printQueue)) {
        if (WorldTournamentDownload_SelectTouch(wk) == FALSE) {
            WorldTournamentDownload_SelectKeys(wk);
        }
        if (wk->flags & WORLD_TOURNAMENT_DOWNLOAD_FLAG_SELECT_MOVED) {
            WorldTournamentDownloadUtil_MoveCursor(wk, WORLD_TOURNAMENT_DOWNLOAD_CURSOR_SLOTS, wk->slotPosition);
            WorldTournamentDownloadUtil_PrintSlotInfo(wk, WORLD_TOURNAMENT_DOWNLOAD_SOURCE_SAVED, wk->slotPosition);
            wk->flags &= ~WORLD_TOURNAMENT_DOWNLOAD_FLAG_SELECT_MOVED;
        }
    }
}

static BOOL WorldTournamentDownload_SelectTouch(TDownloadWork *wk) {
    int touched;
    s16 slot;
    int input = 0;
    BOOL moved = FALSE;
    BOOL result = FALSE;

    touched = WorldTournamentDownloadUtil_GetTouch(wk, FALSE, wk->mode);
    switch (touched) {
    case 3:
    case 4:
    case 5:
        slot = touched - 3;
        if (wk->saveFlags & (1 << (slot + WORLD_TOURNAMENT_DOWNLOAD_SAVE_FLAG_SLOT_SHIFT))) {
            wk->slotPosition = slot;
            moved = TRUE;
            GCTX_HIDSetUsingTouch(TRUE);
        }
        break;
    }
    if (moved == FALSE && touched == 0) {
        WorldTournamentDownloadUtil_PressButton(wk, WORLD_TOURNAMENT_DOWNLOAD_BUTTON_X,
                                                WORLD_TOURNAMENT_DOWNLOAD_BUTTON_STATE_PRESSED);
        input = WORLD_TOURNAMENT_DOWNLOAD_INPUT_TOUCH;
        GCTX_HIDSetUsingTouch(TRUE);
    }
    if (moved == TRUE) {
        wk->flags |= WORLD_TOURNAMENT_DOWNLOAD_FLAG_SELECT_MOVED;
        WorldTournamentDownloadUtil_SetCursorKeys(wk, TRUE);
        wk->seq = WORLD_TOURNAMENT_DOWNLOAD_SELECT_WAIT_PRINT;
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        GCTX_HIDSetUsingTouch(TRUE);
    }
    if (input != 0) {
        WorldTournamentDownloadUtil_UpdateCursorMode(wk, FALSE, TRUE, FALSE);
        wk->seq = WORLD_TOURNAMENT_DOWNLOAD_SELECT_WAIT_CLOSE_BUTTON;
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        result = TRUE;
    }
    return result;
}

static BOOL WorldTournamentDownload_SelectKeys(TDownloadWork *wk) {
    int input = 0;
    BOOL moved = FALSE;
    BOOL done = FALSE;
    BOOL result = FALSE;
    int pos;

    if (GCTX_HIDIsUsingTouch() == TRUE) {
        if (GCTX_HIDGetPressedKeys()) {
            WorldTournamentDownloadUtil_UpdateCursorMode(wk, TRUE, input, input);
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
        }
        done = TRUE;
    }
    if (done == FALSE) {
        if (GCTX_HIDGetTypedKeys() & PAD_KEY_UP) {
            pos = WorldTournamentDownloadSave_NextSlot(wk, FALSE, wk->slotPosition);
            if (pos != wk->slotPosition) {
                moved = TRUE;
                GFL_SoundSEPlay(SEQ_SE_SELECT1);
            }
            wk->slotPosition = pos;
        } else if (GCTX_HIDGetTypedKeys() & PAD_KEY_DOWN) {
            pos = WorldTournamentDownloadSave_NextSlot(wk, TRUE, wk->slotPosition);
            if (pos != wk->slotPosition) {
                moved = TRUE;
                GFL_SoundSEPlay(SEQ_SE_SELECT1);
            }
            wk->slotPosition = pos;
        } else if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_A) {
            WorldTournamentDownloadUtil_SetCursorKeys(wk, TRUE);
            wk->seq = WORLD_TOURNAMENT_DOWNLOAD_SELECT_WAIT_PRINT;
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            GCTX_HIDSetUsingTouch(FALSE);
        } else if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_B) {
            WorldTournamentDownloadUtil_PressButton(wk, WORLD_TOURNAMENT_DOWNLOAD_BUTTON_X,
                                                    WORLD_TOURNAMENT_DOWNLOAD_BUTTON_STATE_PRESSED);
            input = WORLD_TOURNAMENT_DOWNLOAD_INPUT_KEY;
            WorldTournamentDownloadUtil_UpdateCursorMode(wk, TRUE, FALSE, FALSE);
        }
    }
    if (moved == TRUE) {
        wk->flags |= WORLD_TOURNAMENT_DOWNLOAD_FLAG_SELECT_MOVED;
        WorldTournamentDownloadUtil_UpdateCursorMode(wk, TRUE, FALSE, FALSE);
    }
    if (input == WORLD_TOURNAMENT_DOWNLOAD_INPUT_KEY) {
        result = TRUE;
        wk->seq = WORLD_TOURNAMENT_DOWNLOAD_SELECT_WAIT_CLOSE_BUTTON;
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
    }
    return result;
}

static BOOL WorldTournamentDownload_WaitInput(TDownloadWork *wk) {
    BOOL result = FALSE;

    if (GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) {
        result = TRUE;
        WorldTournamentDownloadUtil_UpdateCursorMode(wk, TRUE, FALSE, FALSE);
    } else if (GFL_HIDIsTouchPressed() == TRUE) {
        result = TRUE;
        WorldTournamentDownloadUtil_UpdateCursorMode(wk, FALSE, TRUE, FALSE);
    }
    return result;
}

static void WorldTournamentDownload_Select(TDownloadWork *wk) {
    int result;
    int i;

    switch (wk->seq) {
    case WORLD_TOURNAMENT_DOWNLOAD_SELECT_INIT:
        wk->seq = WORLD_TOURNAMENT_DOWNLOAD_SELECT_INPUT;
    case WORLD_TOURNAMENT_DOWNLOAD_SELECT_WAIT_INTRO:
        if (WorldTournamentDownloadUtil_UpdateMessage(wk) == FALSE) {
            WorldTournamentDownloadUtil_ClearMessage(wk, TRUE);
            WorldTournamentDownloadUtil_DimScreen(wk, FALSE);
            WorldTournamentDownloadUtil_PauseActors(wk, FALSE);
            WorldTournamentDownloadUtil_PrintTitle(wk, wk->mode, WORLD_TOURNAMENT_DOWNLOAD_TAB_BANNED_POKEMON);
            wk->seq = WORLD_TOURNAMENT_DOWNLOAD_SELECT_INPUT;
            WorldTournamentDownloadUtil_UpdateCursorMode(wk, FALSE, FALSE, FALSE);
        }
        break;
    case WORLD_TOURNAMENT_DOWNLOAD_SELECT_INPUT:
        WorldTournamentDownload_SelectMain(wk);
        break;
    case WORLD_TOURNAMENT_DOWNLOAD_SELECT_WAIT_CLOSE_BUTTON:
        if (WorldTournamentDownloadUtil_IsButtonDone(wk, 0) == TRUE) {
            wk->seq = WORLD_TOURNAMENT_DOWNLOAD_SEQUENCE_END;
        }
        break;
    case WORLD_TOURNAMENT_DOWNLOAD_SELECT_WAIT_BUTTON:
        if (WorldTournamentDownloadUtil_IsButtonDone(wk, 1) == TRUE) {
            wk->objFlags |= WORLD_TOURNAMENT_DOWNLOAD_OBJ_FLAG_LIST_MOVED;
            wk->seq = WORLD_TOURNAMENT_DOWNLOAD_SELECT_INPUT;
        }
        break;
    case WORLD_TOURNAMENT_DOWNLOAD_SELECT_WAIT_PRINT:
        if (PrintQueue_IsEmpty(wk->printQueue) == TRUE) {
            WorldTournamentDownloadUtil_UpdateCursorMode(wk, FALSE, FALSE, TRUE);
            wk->seq = WORLD_TOURNAMENT_DOWNLOAD_SELECT_OPEN_ACTION_MENU;
        }
        break;
    case WORLD_TOURNAMENT_DOWNLOAD_SELECT_OPEN_ACTION_MENU:
        if (WorldTournamentDownloadUtil_IsActorAnimating(wk, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_OBJ, 2) == FALSE) {
            WorldTournamentDownloadUtil_PrintMessage(wk, 7, WORLD_TOURNAMENT_DOWNLOAD_MESSAGE_ENTER_PROMPT, FALSE);
            WorldTournamentDownloadUtil_InitTaskMenu(wk, WORLD_TOURNAMENT_DOWNLOAD_MENU_ENTER);
            WorldTournamentDownloadUtil_DimScreen(wk, TRUE);
            WorldTournamentDownloadUtil_PauseActors(wk, TRUE);
            wk->seq = WORLD_TOURNAMENT_DOWNLOAD_SELECT_WAIT_ACTION_MENU;
        }
        break;
    case WORLD_TOURNAMENT_DOWNLOAD_SELECT_WAIT_ACTION_MENU:
        result = WorldTournamentDownloadUtil_UpdateTaskMenu(wk);
        if (result != WORLD_TOURNAMENT_DOWNLOAD_MENU_PENDING) {
            WorldTournamentDownloadUtil_FreeTaskMenu(wk);
            WorldTournamentDownloadUtil_DimScreen(wk, FALSE);
            WorldTournamentDownloadUtil_PauseActors(wk, FALSE);
            if (result == 0) {
                WorldTournamentDownloadUtil_ClearMessage(wk, TRUE);
                wk->seq = WORLD_TOURNAMENT_DOWNLOAD_SEQUENCE_END;
                wk->flags |= WORLD_TOURNAMENT_DOWNLOAD_FLAG_SELECTED;
            } else if (result == 1) {
                wk->seq = WORLD_TOURNAMENT_DOWNLOAD_SELECT_OPEN_DETAILS;
                WorldTournamentDownloadUtil_SetActorVisible(wk, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_OBJ, 2, FALSE);
                for (i = 0; i < 3; i++) {
                    WorldTournamentDownloadUtil_SetActorVisible(wk, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_OBJ, i + 6, FALSE);
                }
            } else {
                WorldTournamentDownloadUtil_ClearMessage(wk, TRUE);
                wk->seq = WORLD_TOURNAMENT_DOWNLOAD_SELECT_INPUT;
                WorldTournamentDownloadUtil_PrintTitle(wk, wk->mode, WORLD_TOURNAMENT_DOWNLOAD_TAB_BANNED_POKEMON);
                WorldTournamentDownloadUtil_SetCursorKeys(wk, FALSE);
                WorldTournamentDownloadUtil_UpdateCursorMode(wk, FALSE, FALSE, FALSE);
            }
        }
        break;
    case WORLD_TOURNAMENT_DOWNLOAD_SELECT_OPEN_DETAILS:
        WorldTournamentDownloadUtil_ClearMessage(wk, FALSE);
        wk->returnMode = wk->mode;
        WorldTournamentDownload_ExitSelect(wk);
        wk->seq = WORLD_TOURNAMENT_DOWNLOAD_DETAIL_INIT;
        wk->mode = WORLD_TOURNAMENT_DOWNLOAD_MODE_DETAIL;
        WorldTournamentDownload_InitMode(wk);
        break;
    case WORLD_TOURNAMENT_DOWNLOAD_SELECT_EMPTY:
        if (WorldTournamentDownload_WaitInput(wk) == TRUE) {
            WorldTournamentDownloadUtil_PressButton(wk, WORLD_TOURNAMENT_DOWNLOAD_BUTTON_X,
                                                    WORLD_TOURNAMENT_DOWNLOAD_BUTTON_STATE_PRESSED);
            wk->seq = WORLD_TOURNAMENT_DOWNLOAD_SELECT_WAIT_CLOSE_BUTTON;
        }
        break;
    case WORLD_TOURNAMENT_DOWNLOAD_SEQUENCE_END:
        break;
    }
}

static void WorldTournamentDownload_ExitSelect(TDownloadWork *wk) {
    int i;

    for (i = 0; i < 3; i++) {
        WorldTournamentDownloadUtil_SetActorVisible(wk, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_OBJ, i + 6, FALSE);
    }
    WorldTournamentDownloadUtil_ExitModeWindows(wk, wk->mode);
}

static void WorldTournamentDownload_InitDetail(TDownloadWork *wk) {
    int i;

    GFL_BGSystemMoveBG(2, BG_MOVE_SET_Y, 0);
    for (i = 0; i < 3; i++) {
        WorldTournamentDownloadUtil_SetActorVisible(wk, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_OBJ, i + 3, TRUE);
    }
    WorldTournamentDownloadUtil_UpdateCursorMode(wk, FALSE, FALSE, TRUE);
    WorldTournamentDownloadUtil_SetActorVisible(wk, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_OBJ, 2, FALSE);
    WorldTournamentDownloadUtil_SetActorVisible(wk, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_BUTTON, 0, FALSE);
    WorldTournamentDownloadUtil_SetActorVisible(wk, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_BUTTON, 1, FALSE);
    WorldTournamentDownloadUtil_SetActorVisible(wk, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_BUTTON, 2, FALSE);
    WorldTournamentDownloadUtil_LoadModeBG(wk, wk->mode);
    WorldTournamentDownloadUtil_SetPaletteAnim(wk, TRUE);
    WorldTournamentDownloadUtil_InitModeWindows(wk, wk->mode);
    wk->tab = WORLD_TOURNAMENT_DOWNLOAD_TAB_BANNED_POKEMON;
    wk->flags |= WORLD_TOURNAMENT_DOWNLOAD_FLAG_REDRAW;
    wk->flags |= WORLD_TOURNAMENT_DOWNLOAD_FLAG_TAB;
    wk->paletteAnimCount = 0x8000;
    if (wk->returnMode == WORLD_TOURNAMENT_DOWNLOAD_MODE_RECEIVED) {
        WorldTournamentDownloadUtil_CountDetails(wk, WORLD_TOURNAMENT_DOWNLOAD_SOURCE_RECEIVED, wk->listPosition[2]);
        WorldTournamentDownloadUtil_PrintDetails(wk, WORLD_TOURNAMENT_DOWNLOAD_SOURCE_RECEIVED, wk->listPosition[2],
                                                 wk->tab);
    } else if (wk->returnMode == WORLD_TOURNAMENT_DOWNLOAD_MODE_SELECT) {
        WorldTournamentDownloadUtil_CountDetails(wk, WORLD_TOURNAMENT_DOWNLOAD_SOURCE_SAVED, wk->slotPosition);
        WorldTournamentDownloadUtil_PrintDetails(wk, WORLD_TOURNAMENT_DOWNLOAD_SOURCE_SAVED, wk->slotPosition, wk->tab);
    } else {
        WorldTournamentDownloadUtil_CountDetails(wk, WORLD_TOURNAMENT_DOWNLOAD_SOURCE_SAVED, wk->slotCursor);
        WorldTournamentDownloadUtil_PrintDetails(wk, WORLD_TOURNAMENT_DOWNLOAD_SOURCE_SAVED, wk->slotCursor, wk->tab);
    }
    WorldTournamentDownloadUtil_PrintTitle(wk, wk->mode, WORLD_TOURNAMENT_DOWNLOAD_TAB_BANNED_POKEMON);
    WorldTournamentDownloadUtil_UpdateArrows(wk, WORLD_TOURNAMENT_DOWNLOAD_ARROWS_PAGES, 0, wk->pageCount[wk->tab] - 1,
                                             wk->page[wk->tab]);
}

static void WorldTournamentDownload_DetailMain(TDownloadWork *wk) {
    if (PrintQueue_IsEmpty(wk->printQueue)) {
        if (WorldTournamentDownload_DetailTouch(wk) == FALSE) {
            WorldTournamentDownload_DetailKeys(wk);
        }
        if (wk->flags & WORLD_TOURNAMENT_DOWNLOAD_FLAG_REDRAW) {
            if (wk->returnMode == WORLD_TOURNAMENT_DOWNLOAD_MODE_RECEIVED) {
                WorldTournamentDownloadUtil_PrintDetails(wk, WORLD_TOURNAMENT_DOWNLOAD_SOURCE_RECEIVED,
                                                         wk->listPosition[2], wk->tab);
            } else if (wk->returnMode == WORLD_TOURNAMENT_DOWNLOAD_MODE_SELECT) {
                WorldTournamentDownloadUtil_PrintDetails(wk, WORLD_TOURNAMENT_DOWNLOAD_SOURCE_SAVED, wk->slotPosition,
                                                         wk->tab);
            } else {
                WorldTournamentDownloadUtil_PrintDetails(wk, WORLD_TOURNAMENT_DOWNLOAD_SOURCE_SAVED, wk->slotCursor,
                                                         wk->tab);
            }
            if (wk->flags & WORLD_TOURNAMENT_DOWNLOAD_FLAG_TAB) {
                WorldTournamentDownloadUtil_SetTab(wk, wk->tab);
                wk->flags &= ~WORLD_TOURNAMENT_DOWNLOAD_FLAG_TAB;
            }
            WorldTournamentDownloadUtil_ShowPageButtons(wk, wk->tab);
            wk->flags &= ~WORLD_TOURNAMENT_DOWNLOAD_FLAG_ONE_PAGE;
            if (wk->pageCount[wk->tab] == 1) {
                wk->flags |= WORLD_TOURNAMENT_DOWNLOAD_FLAG_ONE_PAGE;
            }
            wk->flags &= ~WORLD_TOURNAMENT_DOWNLOAD_FLAG_REDRAW;
        }
        if (wk->flags & WORLD_TOURNAMENT_DOWNLOAD_FLAG_PAGE) {
            WorldTournamentDownloadUtil_PrintTitle(wk, wk->mode, wk->tab);
            wk->flags &= ~WORLD_TOURNAMENT_DOWNLOAD_FLAG_PAGE;
        }
    }
}

static BOOL WorldTournamentDownload_DetailTouch(TDownloadWork *wk) {
    int button = WORLD_TOURNAMENT_DOWNLOAD_DETAIL_BUTTON_NONE;
    int input = WORLD_TOURNAMENT_DOWNLOAD_DETAIL_TOUCH_INPUT_NONE;
    BOOL result = FALSE;
    int page = wk->page[wk->tab];
    int touched = WorldTournamentDownloadUtil_GetTouch(wk, FALSE, wk->mode);
    int held = WorldTournamentDownloadUtil_GetTouch(wk, TRUE, wk->mode);
    int newPage;

    if (touched == WORLD_TOURNAMENT_DOWNLOAD_DETAIL_TOUCH_BACK) {
        WorldTournamentDownloadUtil_PressButton(wk, WORLD_TOURNAMENT_DOWNLOAD_BUTTON_X,
                                                WORLD_TOURNAMENT_DOWNLOAD_BUTTON_STATE_PRESSED);
        button = WORLD_TOURNAMENT_DOWNLOAD_DETAIL_BUTTON_BACK;
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        GCTX_HIDSetUsingTouch(TRUE);
    } else if (touched == WORLD_TOURNAMENT_DOWNLOAD_DETAIL_TOUCH_PREVIOUS_PAGE) {
        if (!(wk->flags & WORLD_TOURNAMENT_DOWNLOAD_FLAG_ONE_PAGE) && wk->page[wk->tab] != 0) {
            wk->page[wk->tab]--;
            if (wk->page[wk->tab] <= 0) {
                wk->page[wk->tab] = 0;
            }
            WorldTournamentDownloadUtil_PressButton(wk, WORLD_TOURNAMENT_DOWNLOAD_BUTTON_TAB_DOWN,
                                                    WORLD_TOURNAMENT_DOWNLOAD_BUTTON_STATE_PRESSED);
            button = WORLD_TOURNAMENT_DOWNLOAD_DETAIL_BUTTON_PREVIOUS_PAGE;
            input = WORLD_TOURNAMENT_DOWNLOAD_DETAIL_TOUCH_INPUT_CHANGED;
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            GCTX_HIDSetUsingTouch(TRUE);
        }
    } else if (touched == WORLD_TOURNAMENT_DOWNLOAD_DETAIL_TOUCH_NEXT_PAGE) {
        if (!(wk->flags & WORLD_TOURNAMENT_DOWNLOAD_FLAG_ONE_PAGE) && wk->page[wk->tab] != wk->pageCount[wk->tab] - 1) {
            wk->page[wk->tab]++;
            if (wk->page[wk->tab] >= wk->pageCount[wk->tab] - 1) {
                wk->page[wk->tab] = wk->pageCount[wk->tab] - 1;
            }
            WorldTournamentDownloadUtil_PressButton(wk, WORLD_TOURNAMENT_DOWNLOAD_BUTTON_TAB_UP,
                                                    WORLD_TOURNAMENT_DOWNLOAD_BUTTON_STATE_PRESSED);
            button = WORLD_TOURNAMENT_DOWNLOAD_DETAIL_BUTTON_NEXT_PAGE;
            input = WORLD_TOURNAMENT_DOWNLOAD_DETAIL_TOUCH_INPUT_CHANGED;
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            GCTX_HIDSetUsingTouch(TRUE);
        }
    } else if (touched == WORLD_TOURNAMENT_DOWNLOAD_DETAIL_TOUCH_POKEMON_TAB) {
        wk->tab = WORLD_TOURNAMENT_DOWNLOAD_TAB_BANNED_POKEMON;
        input = WORLD_TOURNAMENT_DOWNLOAD_DETAIL_TOUCH_INPUT_CHANGED;
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        wk->flags |= WORLD_TOURNAMENT_DOWNLOAD_FLAG_TAB;
        GCTX_HIDSetUsingTouch(TRUE);
    } else if (touched == WORLD_TOURNAMENT_DOWNLOAD_DETAIL_TOUCH_ITEMS_TAB) {
        wk->tab = WORLD_TOURNAMENT_DOWNLOAD_TAB_BANNED_ITEMS;
        input = WORLD_TOURNAMENT_DOWNLOAD_DETAIL_TOUCH_INPUT_CHANGED;
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        wk->flags |= WORLD_TOURNAMENT_DOWNLOAD_FLAG_TAB;
        GCTX_HIDSetUsingTouch(TRUE);
    } else if (touched == WORLD_TOURNAMENT_DOWNLOAD_DETAIL_TOUCH_MOVES_TAB) {
        input = WORLD_TOURNAMENT_DOWNLOAD_DETAIL_TOUCH_INPUT_CHANGED;
        wk->tab = WORLD_TOURNAMENT_DOWNLOAD_TAB_BANNED_MOVES;
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        wk->flags |= WORLD_TOURNAMENT_DOWNLOAD_FLAG_TAB;
        GCTX_HIDSetUsingTouch(TRUE);
    } else if (held == WORLD_TOURNAMENT_DOWNLOAD_DETAIL_TOUCH_SCROLL_BAR) {
        if (wk->pageCount[wk->tab] > 1) {
            input = WORLD_TOURNAMENT_DOWNLOAD_DETAIL_TOUCH_INPUT_DRAG;
            GCTX_HIDSetUsingTouch(TRUE);
        }
    }
    if (input == WORLD_TOURNAMENT_DOWNLOAD_DETAIL_TOUCH_INPUT_CHANGED) {
        WorldTournamentDownloadUtil_UpdatePageBar(wk, wk->tab, wk->page[wk->tab], FALSE);
        wk->flags |= WORLD_TOURNAMENT_DOWNLOAD_FLAG_REDRAW;
        wk->flags |= WORLD_TOURNAMENT_DOWNLOAD_FLAG_PAGE;
        WorldTournamentDownloadUtil_UpdateArrows(wk, WORLD_TOURNAMENT_DOWNLOAD_ARROWS_PAGES, 0,
                                                 wk->pageCount[wk->tab] - 1, wk->page[wk->tab]);
    } else if (input == WORLD_TOURNAMENT_DOWNLOAD_DETAIL_TOUCH_INPUT_DRAG) {
        WorldTournamentDownloadUtil_UpdatePageBar(wk, wk->tab, 0, TRUE);
        newPage = WorldTournamentDownloadUtil_GetTouchedPage(wk, wk->tab);
        if (newPage != -1 && newPage != page) {
            wk->page[wk->tab] = newPage;
            wk->flags |= WORLD_TOURNAMENT_DOWNLOAD_FLAG_REDRAW;
            WorldTournamentDownloadUtil_UpdateArrows(wk, WORLD_TOURNAMENT_DOWNLOAD_ARROWS_PAGES, 0,
                                                     wk->pageCount[wk->tab] - 1, wk->page[wk->tab]);
            GFL_SoundSEPlay(SEQ_SE_SYS_06);
        }
    }
    if (button != WORLD_TOURNAMENT_DOWNLOAD_DETAIL_BUTTON_NONE) {
        result = TRUE;
        if (button == WORLD_TOURNAMENT_DOWNLOAD_DETAIL_BUTTON_BACK) {
            wk->seq = WORLD_TOURNAMENT_DOWNLOAD_DETAIL_WAIT_BACK_BUTTON;
            GCTX_HIDSetUsingTouch(result);
        } else if (button == WORLD_TOURNAMENT_DOWNLOAD_DETAIL_BUTTON_PREVIOUS_PAGE) {
            wk->seq = WORLD_TOURNAMENT_DOWNLOAD_DETAIL_WAIT_PREVIOUS_BUTTON;
        } else if (button == WORLD_TOURNAMENT_DOWNLOAD_DETAIL_BUTTON_NEXT_PAGE) {
            wk->seq = WORLD_TOURNAMENT_DOWNLOAD_DETAIL_WAIT_NEXT_BUTTON;
        }
    }
    return result;
}

static BOOL WorldTournamentDownload_DetailKeys(TDownloadWork *wk) {
    int button = WORLD_TOURNAMENT_DOWNLOAD_DETAIL_BUTTON_NONE;
    int input = WORLD_TOURNAMENT_DOWNLOAD_DETAIL_KEY_INPUT_NONE;
    BOOL result = FALSE;

    if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_B) {
        WorldTournamentDownloadUtil_PressButton(wk, WORLD_TOURNAMENT_DOWNLOAD_BUTTON_X,
                                                WORLD_TOURNAMENT_DOWNLOAD_BUTTON_STATE_PRESSED);
        button = WORLD_TOURNAMENT_DOWNLOAD_DETAIL_BUTTON_BACK;
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
    } else if (GCTX_HIDGetTypedKeys() & PAD_KEY_LEFT) {
        if (--wk->tab < 0) {
            wk->tab = WORLD_TOURNAMENT_DOWNLOAD_TAB_BANNED_MOVES;
        }
        input = WORLD_TOURNAMENT_DOWNLOAD_DETAIL_KEY_INPUT_TAB;
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        wk->flags |= WORLD_TOURNAMENT_DOWNLOAD_FLAG_TAB;
    } else if (GCTX_HIDGetTypedKeys() & PAD_KEY_RIGHT) {
        if (++wk->tab >= WORLD_TOURNAMENT_DOWNLOAD_TABS) {
            wk->tab = WORLD_TOURNAMENT_DOWNLOAD_TAB_BANNED_POKEMON;
        }
        input = WORLD_TOURNAMENT_DOWNLOAD_DETAIL_KEY_INPUT_TAB;
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        wk->flags |= WORLD_TOURNAMENT_DOWNLOAD_FLAG_TAB;
    } else if (GCTX_HIDGetTypedKeys() & PAD_KEY_UP) {
        if (!(wk->flags & WORLD_TOURNAMENT_DOWNLOAD_FLAG_ONE_PAGE) && wk->page[wk->tab] != 0) {
            wk->page[wk->tab]--;
            if (wk->page[wk->tab] <= 0) {
                wk->page[wk->tab] = 0;
            }
            WorldTournamentDownloadUtil_PressButton(wk, WORLD_TOURNAMENT_DOWNLOAD_BUTTON_TAB_DOWN,
                                                    WORLD_TOURNAMENT_DOWNLOAD_BUTTON_STATE_PRESSED);
            button = WORLD_TOURNAMENT_DOWNLOAD_DETAIL_BUTTON_PREVIOUS_PAGE;
            input = WORLD_TOURNAMENT_DOWNLOAD_DETAIL_KEY_INPUT_PAGE;
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
        }
    } else if (GCTX_HIDGetTypedKeys() & PAD_KEY_DOWN) {
        if (!(wk->flags & WORLD_TOURNAMENT_DOWNLOAD_FLAG_ONE_PAGE) && wk->page[wk->tab] != wk->pageCount[wk->tab] - 1) {
            wk->page[wk->tab]++;
            if (wk->page[wk->tab] >= wk->pageCount[wk->tab] - 1) {
                wk->page[wk->tab] = wk->pageCount[wk->tab] - 1;
            }
            WorldTournamentDownloadUtil_PressButton(wk, WORLD_TOURNAMENT_DOWNLOAD_BUTTON_TAB_UP,
                                                    WORLD_TOURNAMENT_DOWNLOAD_BUTTON_STATE_PRESSED);
            button = WORLD_TOURNAMENT_DOWNLOAD_DETAIL_BUTTON_NEXT_PAGE;
            input = WORLD_TOURNAMENT_DOWNLOAD_DETAIL_KEY_INPUT_PAGE;
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
        }
    } else if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_R) {
        if (!(wk->flags & WORLD_TOURNAMENT_DOWNLOAD_FLAG_ONE_PAGE)) {
            wk->page[wk->tab] = wk->pageCount[wk->tab] - 1;
            input = WORLD_TOURNAMENT_DOWNLOAD_DETAIL_KEY_INPUT_JUMP;
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
        }
    } else if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_L) {
        if (!(wk->flags & WORLD_TOURNAMENT_DOWNLOAD_FLAG_ONE_PAGE)) {
            wk->page[wk->tab] = 0;
            input = WORLD_TOURNAMENT_DOWNLOAD_DETAIL_KEY_INPUT_JUMP;
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
        }
    }
    if (input != WORLD_TOURNAMENT_DOWNLOAD_DETAIL_KEY_INPUT_NONE) {
        WorldTournamentDownloadUtil_UpdatePageBar(wk, wk->tab, wk->page[wk->tab], FALSE);
        wk->flags |= WORLD_TOURNAMENT_DOWNLOAD_FLAG_REDRAW;
        if (input == WORLD_TOURNAMENT_DOWNLOAD_DETAIL_KEY_INPUT_TAB) {
            wk->flags |= WORLD_TOURNAMENT_DOWNLOAD_FLAG_PAGE;
        }
        if (input == WORLD_TOURNAMENT_DOWNLOAD_DETAIL_KEY_INPUT_TAB ||
            input == WORLD_TOURNAMENT_DOWNLOAD_DETAIL_KEY_INPUT_JUMP) {
            WorldTournamentDownloadUtil_UpdateArrows(wk, WORLD_TOURNAMENT_DOWNLOAD_ARROWS_PAGES, 0,
                                                     wk->pageCount[wk->tab] - 1, wk->page[wk->tab]);
        }
    }
    if (button != WORLD_TOURNAMENT_DOWNLOAD_DETAIL_BUTTON_NONE) {
        result = TRUE;
        if (button == WORLD_TOURNAMENT_DOWNLOAD_DETAIL_BUTTON_BACK) {
            wk->seq = WORLD_TOURNAMENT_DOWNLOAD_DETAIL_WAIT_BACK_BUTTON;
            GCTX_HIDSetUsingTouch(FALSE);
        } else if (button == WORLD_TOURNAMENT_DOWNLOAD_DETAIL_BUTTON_PREVIOUS_PAGE) {
            wk->seq = WORLD_TOURNAMENT_DOWNLOAD_DETAIL_WAIT_PREVIOUS_BUTTON;
        } else if (button == WORLD_TOURNAMENT_DOWNLOAD_DETAIL_BUTTON_NEXT_PAGE) {
            wk->seq = WORLD_TOURNAMENT_DOWNLOAD_DETAIL_WAIT_NEXT_BUTTON;
        }
    }
    return result;
}

static void WorldTournamentDownload_Detail(TDownloadWork *wk) {
    int i;

    switch (wk->seq) {
    case WORLD_TOURNAMENT_DOWNLOAD_DETAIL_INIT:
        wk->seq = WORLD_TOURNAMENT_DOWNLOAD_DETAIL_INPUT;
    case WORLD_TOURNAMENT_DOWNLOAD_DETAIL_INPUT:
        WorldTournamentDownload_DetailMain(wk);
        break;
    case WORLD_TOURNAMENT_DOWNLOAD_DETAIL_WAIT_BACK_BUTTON:
        if (WorldTournamentDownloadUtil_IsButtonDone(wk, 0) == TRUE) {
            if (wk->returnMode == -1) {
                wk->seq = WORLD_TOURNAMENT_DOWNLOAD_SEQUENCE_END;
            } else {
                wk->seq = WORLD_TOURNAMENT_DOWNLOAD_DETAIL_RETURN;
                for (i = 0; i < 3; i++) {
                    WorldTournamentDownloadUtil_SetActorVisible(wk, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_OBJ, i + 3, FALSE);
                }
                WorldTournamentDownloadUtil_SetActorVisible(wk, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_BUTTON, 5, FALSE);
                WorldTournamentDownloadUtil_SetActorVisible(wk, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_BUTTON, 4, FALSE);
            }
        }
        break;
    case WORLD_TOURNAMENT_DOWNLOAD_DETAIL_WAIT_PREVIOUS_BUTTON:
        if (WorldTournamentDownloadUtil_IsButtonDone(wk, 1) == TRUE) {
            wk->seq = WORLD_TOURNAMENT_DOWNLOAD_DETAIL_INPUT;
            WorldTournamentDownloadUtil_UpdateArrows(wk, WORLD_TOURNAMENT_DOWNLOAD_ARROWS_PAGES, 0,
                                                     wk->pageCount[wk->tab] - 1, wk->page[wk->tab]);
        }
        break;
    case WORLD_TOURNAMENT_DOWNLOAD_DETAIL_WAIT_NEXT_BUTTON:
        if (WorldTournamentDownloadUtil_IsButtonDone(wk, 1) == TRUE) {
            wk->seq = WORLD_TOURNAMENT_DOWNLOAD_DETAIL_INPUT;
            WorldTournamentDownloadUtil_UpdateArrows(wk, WORLD_TOURNAMENT_DOWNLOAD_ARROWS_PAGES, 0,
                                                     wk->pageCount[wk->tab] - 1, wk->page[wk->tab]);
        }
        break;
    case WORLD_TOURNAMENT_DOWNLOAD_DETAIL_RETURN:
        WorldTournamentDownloadUtil_UpdateCursorMode(wk, FALSE, FALSE, FALSE);
        WorldTournamentDownload_ExitDetail(wk);
        wk->seq = 0;
        wk->mode = wk->returnMode;
        wk->returnMode = -1;
        WorldTournamentDownload_InitMode(wk);
        break;
    case WORLD_TOURNAMENT_DOWNLOAD_SEQUENCE_END:
        break;
    }
    WorldTournamentDownloadUtil_AnimatePalette(wk);
}

static void WorldTournamentDownload_ExitDetail(TDownloadWork *wk) {
    int i;

    WorldTournamentDownloadUtil_SetPaletteAnim(wk, FALSE);
    for (i = 0; i < 3; i++) {
        WorldTournamentDownloadUtil_SetActorVisible(wk, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_OBJ, i + 3, FALSE);
    }
    WorldTournamentDownloadUtil_ExitModeWindows(wk, wk->mode);
    GFL_BGSystemClearBG(2);
    WorldTournamentDownloadUtil_SetActorVisible(wk, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_BUTTON, 0, TRUE);
    WorldTournamentDownloadUtil_SetActorVisible(wk, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_BUTTON, 1, TRUE);
    WorldTournamentDownloadUtil_SetActorVisible(wk, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_BUTTON, 5, FALSE);
    WorldTournamentDownloadUtil_SetActorVisible(wk, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_BUTTON, 4, FALSE);
}

static void WorldTournamentDownload_InitReceived(TDownloadWork *wk) {
    wk->listCount = wk->receivedCount;
    wk->listPosition[0] = wk->listPosition[2];
    wk->listCursor[0] = wk->listCursor[2];
    wk->listScroll[0] = wk->listScroll[2];
    GFL_BGSystemSetBGEnabled(2, FALSE);
    wk->flags &= ~WORLD_TOURNAMENT_DOWNLOAD_FLAG_LIST_PRINTED;
    WorldTournamentDownloadUtil_InitList(wk, wk->mode);
    if (FrameList_Draw(wk->list) == FALSE) {
        wk->flags |= WORLD_TOURNAMENT_DOWNLOAD_FLAG_LIST_PRINTED;
    }
    FrameList_SetShownRows(wk->list, 7);
    WorldTournamentDownloadUtil_SetActorVisible(wk, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_OBJ, 2, TRUE);
    WorldTournamentDownloadUtil_SetCursorKeys(wk, FALSE);
    if (wk->listCount <= 6) {
        WorldTournamentDownloadUtil_SetActorVisible(wk, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_OBJ, 0, FALSE);
    } else {
        WorldTournamentDownloadUtil_SetActorVisible(wk, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_OBJ, 0, TRUE);
        WorldTournamentDownloadUtil_ClampScrollBar(wk);
    }
    WorldTournamentDownloadUtil_SetActorVisible(wk, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_BUTTON, 0, TRUE);
    WorldTournamentDownloadUtil_SetActorVisible(wk, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_BUTTON, 1, TRUE);
    WorldTournamentDownloadUtil_UpdateArrows(wk, WORLD_TOURNAMENT_DOWNLOAD_ARROWS_LIST, 0, wk->listCount - 1,
                                             wk->listPosition[0]);
    WorldTournamentDownloadUtil_MoveCursor(wk, WORLD_TOURNAMENT_DOWNLOAD_CURSOR_LIST, wk->listCursor[0]);
    WorldTournamentDownloadUtil_PrintTitle(wk, wk->mode, WORLD_TOURNAMENT_DOWNLOAD_TAB_BANNED_POKEMON);
    WorldTournamentDownloadUtil_SetActorVisible(wk, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_BUTTON, 2, FALSE);
    WorldTournamentDownloadUtil_UpdateCursorMode(wk, FALSE, FALSE, FALSE);
    WorldTournamentDownloadUtil_PrintSlotInfo(wk, WORLD_TOURNAMENT_DOWNLOAD_SOURCE_RECEIVED, wk->listPosition[0]);
    wk->seq = WORLD_TOURNAMENT_DOWNLOAD_RECEIVED_WAIT_LIST;
    wk->sequenceAfterList = WORLD_TOURNAMENT_DOWNLOAD_RECEIVED_INPUT;
    if (!(wk->flags & WORLD_TOURNAMENT_DOWNLOAD_FLAG_RECEIVED_SHOWN)) {
        WorldTournamentDownloadUtil_PrintMessage(wk, WORLD_TOURNAMENT_DOWNLOAD_WINDOW_MESSAGE,
                                                 WORLD_TOURNAMENT_DOWNLOAD_MESSAGE_RECEIVED_INTRO, TRUE);
        WorldTournamentDownloadUtil_DimScreen(wk, TRUE);
        WorldTournamentDownloadUtil_PauseActors(wk, TRUE);
        wk->sequenceAfterList = WORLD_TOURNAMENT_DOWNLOAD_RECEIVED_WAIT_INTRO;
        wk->flags |= WORLD_TOURNAMENT_DOWNLOAD_FLAG_RECEIVED_SHOWN;
    }
    WorldTournamentDownloadUtil_SetActorVisible(wk, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_OBJ, 2, FALSE);
    if (wk->flags & WORLD_TOURNAMENT_DOWNLOAD_FLAG_LIST_PRINTED) {
        wk->seq = wk->sequenceAfterList;
        GFL_BGSystemSetBGEnabled(2, TRUE);
        if (GCTX_HIDIsUsingTouch() == FALSE) {
            WorldTournamentDownloadUtil_SetActorVisible(wk, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_OBJ, 2, TRUE);
            WorldTournamentDownloadUtil_MoveCursor(wk, WORLD_TOURNAMENT_DOWNLOAD_CURSOR_LIST, wk->listCursor[0]);
        }
    }
}

static void WorldTournamentDownload_ReceivedMain(TDownloadWork *wk) {
    BOOL handled = FALSE;
    int result;

    if (PrintQueue_IsEmpty(wk->printQueue)) {
        if (GCTX_HIDIsUsingTouch() == TRUE && GCTX_HIDGetPressedKeys()) {
            WorldTournamentDownloadUtil_UpdateCursorMode(wk, FALSE, FALSE, TRUE);
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
        }
        result = WorldTournamentDownloadUtil_ListResult(wk, WorldTournamentDownloadUtil_UpdateList(wk));
        if (result != WORLD_TOURNAMENT_DOWNLOAD_LIST_NONE) {
            handled = TRUE;
            if (result != WORLD_TOURNAMENT_DOWNLOAD_LIST_DECIDED) {
                WorldTournamentDownloadUtil_UpdateCursorMode(wk, FALSE, FALSE, FALSE);
            }
        }
        if (result == WORLD_TOURNAMENT_DOWNLOAD_LIST_DECIDED) {
            handled = TRUE;
            WorldTournamentDownloadUtil_SetCursorKeys(wk, TRUE);
            wk->seq = WORLD_TOURNAMENT_DOWNLOAD_RECEIVED_WAIT_PRINT;
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        } else if (result == WORLD_TOURNAMENT_DOWNLOAD_LIST_ARROW) {
            wk->seq = WORLD_TOURNAMENT_DOWNLOAD_RECEIVED_WAIT_ARROW;
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            handled = TRUE;
        }
        if (handled == FALSE && WorldTournamentDownload_ReceivedTouch(wk) == FALSE) {
            WorldTournamentDownload_ReceivedKeys(wk);
        }
        if (wk->objFlags & WORLD_TOURNAMENT_DOWNLOAD_OBJ_FLAG_LIST_MOVED) {
            WorldTournamentDownloadUtil_PrintSlotInfo(wk, WORLD_TOURNAMENT_DOWNLOAD_SOURCE_RECEIVED,
                                                      wk->listPosition[0]);
            WorldTournamentDownloadUtil_MoveCursor(wk, WORLD_TOURNAMENT_DOWNLOAD_CURSOR_LIST, wk->listCursor[0]);
            WorldTournamentDownloadUtil_UpdateArrows(wk, WORLD_TOURNAMENT_DOWNLOAD_ARROWS_LIST, 0, wk->listCount - 1,
                                                     wk->listPosition[0]);
            wk->objFlags &= ~WORLD_TOURNAMENT_DOWNLOAD_OBJ_FLAG_LIST_MOVED;
        }
        WorldTournamentDownloadUtil_ClampScrollBar(wk);
    }
}

static BOOL WorldTournamentDownload_ReceivedTouch(TDownloadWork *wk) {
    BOOL pressed = FALSE;
    BOOL result = FALSE;

    if (WorldTournamentDownloadUtil_GetTouch(wk, FALSE, wk->mode) == 1) {
        WorldTournamentDownloadUtil_PressButton(wk, WORLD_TOURNAMENT_DOWNLOAD_BUTTON_X,
                                                WORLD_TOURNAMENT_DOWNLOAD_BUTTON_STATE_PRESSED);
        pressed = TRUE;
        GCTX_HIDSetUsingTouch(TRUE);
    }
    if (pressed) {
        wk->seq = WORLD_TOURNAMENT_DOWNLOAD_RECEIVED_WAIT_CLOSE_BUTTON;
        result = TRUE;
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        WorldTournamentDownloadUtil_UpdateCursorMode(wk, FALSE, TRUE, FALSE);
    }
    return result;
}

static BOOL WorldTournamentDownload_ReceivedKeys(TDownloadWork *wk) {
    int button = 0;
    BOOL result = FALSE;

    if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_B) {
        WorldTournamentDownloadUtil_PressButton(wk, WORLD_TOURNAMENT_DOWNLOAD_BUTTON_X,
                                                WORLD_TOURNAMENT_DOWNLOAD_BUTTON_STATE_PRESSED);
        button = 1;
    }
    if (button != 0) {
        result = TRUE;
        WorldTournamentDownloadUtil_UpdateCursorMode(wk, TRUE, FALSE, FALSE);
        if (button == 1) {
            wk->seq = WORLD_TOURNAMENT_DOWNLOAD_RECEIVED_WAIT_CLOSE_BUTTON;
            GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        } else {
            wk->seq = WORLD_TOURNAMENT_DOWNLOAD_RECEIVED_WAIT_ARROW;
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
        }
    }
    return result;
}

static void WorldTournamentDownload_Received(TDownloadWork *wk) {
    int result;

    switch (wk->seq) {
    case WORLD_TOURNAMENT_DOWNLOAD_RECEIVED_INIT:
        wk->seq = WORLD_TOURNAMENT_DOWNLOAD_RECEIVED_INPUT;
    case WORLD_TOURNAMENT_DOWNLOAD_RECEIVED_WAIT_LIST:
        if (!(wk->flags & WORLD_TOURNAMENT_DOWNLOAD_FLAG_LIST_PRINTED)) {
            if (FrameList_Draw(wk->list) == FALSE) {
                wk->flags |= WORLD_TOURNAMENT_DOWNLOAD_FLAG_LIST_PRINTED;
                wk->seq = wk->sequenceAfterList;
                GFL_BGSystemSetBGEnabled(2, TRUE);
                if (GCTX_HIDIsUsingTouch() == FALSE) {
                    WorldTournamentDownloadUtil_SetActorVisible(wk, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_OBJ, 2, TRUE);
                    WorldTournamentDownloadUtil_MoveCursor(wk, WORLD_TOURNAMENT_DOWNLOAD_CURSOR_LIST,
                                                           wk->listCursor[0]);
                }
            }
        } else {
            wk->seq = wk->sequenceAfterList;
        }
        break;
    case WORLD_TOURNAMENT_DOWNLOAD_RECEIVED_WAIT_INTRO:
        if (WorldTournamentDownloadUtil_UpdateMessage(wk) == FALSE) {
            WorldTournamentDownloadUtil_ClearMessage(wk, TRUE);
            WorldTournamentDownloadUtil_DimScreen(wk, FALSE);
            WorldTournamentDownloadUtil_PauseActors(wk, FALSE);
            WorldTournamentDownloadUtil_PrintTitle(wk, wk->mode, WORLD_TOURNAMENT_DOWNLOAD_TAB_BANNED_POKEMON);
            wk->seq = WORLD_TOURNAMENT_DOWNLOAD_RECEIVED_INPUT;
            WorldTournamentDownloadUtil_UpdateCursorMode(wk, FALSE, FALSE, FALSE);
        }
        break;
    case WORLD_TOURNAMENT_DOWNLOAD_RECEIVED_INPUT:
        WorldTournamentDownload_ReceivedMain(wk);
        break;
    case WORLD_TOURNAMENT_DOWNLOAD_RECEIVED_WAIT_CLOSE_BUTTON:
        if (WorldTournamentDownloadUtil_IsButtonDone(wk, 0) == TRUE) {
            WorldTournamentDownloadUtil_PrintMessage(wk, 7, WORLD_TOURNAMENT_DOWNLOAD_MESSAGE_LEAVE_RECEIVED, FALSE);
            WorldTournamentDownloadUtil_InitTaskMenu(wk, WORLD_TOURNAMENT_DOWNLOAD_MENU_YES_NUMBER);
            WorldTournamentDownloadUtil_DimScreen(wk, TRUE);
            WorldTournamentDownloadUtil_PauseActors(wk, TRUE);
            wk->seq = WORLD_TOURNAMENT_DOWNLOAD_RECEIVED_WAIT_CLOSE_MENU;
        }
        break;
    case WORLD_TOURNAMENT_DOWNLOAD_RECEIVED_WAIT_CLOSE_MENU:
        result = WorldTournamentDownloadUtil_UpdateTaskMenu(wk);
        if (result != WORLD_TOURNAMENT_DOWNLOAD_MENU_PENDING) {
            WorldTournamentDownloadUtil_FreeTaskMenu(wk);
            WorldTournamentDownloadUtil_DimScreen(wk, FALSE);
            WorldTournamentDownloadUtil_PauseActors(wk, FALSE);
            if (result == 0) {
                wk->seq = WORLD_TOURNAMENT_DOWNLOAD_SEQUENCE_END;
            } else {
                WorldTournamentDownloadUtil_ClearMessage(wk, TRUE);
                wk->seq = WORLD_TOURNAMENT_DOWNLOAD_RECEIVED_INPUT;
                WorldTournamentDownloadUtil_PrintTitle(wk, wk->mode, WORLD_TOURNAMENT_DOWNLOAD_TAB_BANNED_POKEMON);
                WorldTournamentDownloadUtil_SetCursorKeys(wk, FALSE);
                wk->objFlags &= ~WORLD_TOURNAMENT_DOWNLOAD_OBJ_FLAG_RESULT;
                WorldTournamentDownloadUtil_UpdateCursorMode(wk, FALSE, FALSE, FALSE);
            }
        }
        break;
    case WORLD_TOURNAMENT_DOWNLOAD_RECEIVED_WAIT_ARROW:
        if (WorldTournamentDownloadUtil_UpdateList(wk) == FRAMELIST_NONE &&
            WorldTournamentDownloadUtil_IsButtonDone(wk, 1) == TRUE) {
            WorldTournamentDownloadUtil_UpdateArrows(wk, WORLD_TOURNAMENT_DOWNLOAD_ARROWS_LIST, 0, wk->listCount - 1,
                                                     wk->listPosition[0]);
            wk->seq = WORLD_TOURNAMENT_DOWNLOAD_RECEIVED_INPUT;
        }
        break;
    case WORLD_TOURNAMENT_DOWNLOAD_RECEIVED_WAIT_PRINT:
        if (PrintQueue_IsEmpty(wk->printQueue) == TRUE) {
            WorldTournamentDownloadUtil_UpdateCursorMode(wk, FALSE, FALSE, TRUE);
            wk->seq = WORLD_TOURNAMENT_DOWNLOAD_RECEIVED_OPEN_ACTION_MENU;
        }
        break;
    case WORLD_TOURNAMENT_DOWNLOAD_RECEIVED_OPEN_ACTION_MENU:
        if (WorldTournamentDownloadUtil_IsActorAnimating(wk, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_OBJ, 2) == FALSE) {
            WorldTournamentDownloadUtil_PrintMessage(wk, 7, WORLD_TOURNAMENT_DOWNLOAD_MESSAGE_ACTIONS_PROMPT, FALSE);
            WorldTournamentDownloadUtil_InitTaskMenu(wk, WORLD_TOURNAMENT_DOWNLOAD_MENU_RECEIVED);
            WorldTournamentDownloadUtil_DimScreen(wk, TRUE);
            WorldTournamentDownloadUtil_PauseActors(wk, TRUE);
            wk->seq = WORLD_TOURNAMENT_DOWNLOAD_RECEIVED_WAIT_ACTION_MENU;
        }
        break;
    case WORLD_TOURNAMENT_DOWNLOAD_RECEIVED_WAIT_ACTION_MENU:
        result = WorldTournamentDownloadUtil_UpdateTaskMenu(wk);
        if (result != WORLD_TOURNAMENT_DOWNLOAD_MENU_PENDING) {
            WorldTournamentDownloadUtil_FreeTaskMenu(wk);
            if (result == 0) {
                if (WorldTournamentDownloadSave_IsSaved(wk, wk->listPosition[0]) == TRUE) {
                    WorldTournamentDownloadUtil_ClearMessage(wk, TRUE);
                    WorldTournamentDownloadUtil_PrintTitle(wk, wk->mode, WORLD_TOURNAMENT_DOWNLOAD_TAB_BANNED_POKEMON);
                    wk->seq = WORLD_TOURNAMENT_DOWNLOAD_RECEIVED_SHOW_ALREADY_SAVED;
                } else if (WorldTournamentDownloadSave_FindFreeSlot(wk) == -1) {
                    WorldTournamentDownloadUtil_DimScreen(wk, FALSE);
                    WorldTournamentDownloadUtil_PauseActors(wk, FALSE);
                    wk->seq = WORLD_TOURNAMENT_DOWNLOAD_RECEIVED_OPEN_SAVE_SLOTS;
                    WorldTournamentDownloadUtil_UpdateCursorMode(wk, FALSE, FALSE, FALSE);
                    WorldTournamentDownloadUtil_SetActorVisible(wk, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_OBJ, 2, FALSE);
                    WorldTournamentDownloadUtil_SetActorVisible(wk, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_OBJ, 0, FALSE);
                    wk->slotCursor = 0;
                } else {
                    WorldTournamentDownloadUtil_PauseActors(wk, FALSE);
                    wk->seq = WORLD_TOURNAMENT_DOWNLOAD_RECEIVED_OPEN_SAVE_SLOTS;
                    WorldTournamentDownloadUtil_SetActorVisible(wk, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_OBJ, 2, FALSE);
                    WorldTournamentDownloadUtil_SetActorVisible(wk, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_OBJ, 0, FALSE);
                    wk->flags |= WORLD_TOURNAMENT_DOWNLOAD_FLAG_SAVE_TO_FREE_SLOT;
                }
            } else if (result == 1) {
                WorldTournamentDownloadUtil_DimScreen(wk, FALSE);
                WorldTournamentDownloadUtil_PauseActors(wk, FALSE);
                wk->seq = WORLD_TOURNAMENT_DOWNLOAD_RECEIVED_OPEN_DETAILS;
                WorldTournamentDownloadUtil_SetActorVisible(wk, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_OBJ, 2, FALSE);
            } else {
                WorldTournamentDownloadUtil_DimScreen(wk, FALSE);
                WorldTournamentDownloadUtil_PauseActors(wk, FALSE);
                WorldTournamentDownloadUtil_ClearMessage(wk, TRUE);
                wk->seq = WORLD_TOURNAMENT_DOWNLOAD_RECEIVED_INPUT;
                WorldTournamentDownloadUtil_PrintTitle(wk, wk->mode, WORLD_TOURNAMENT_DOWNLOAD_TAB_BANNED_POKEMON);
                WorldTournamentDownloadUtil_SetCursorKeys(wk, FALSE);
                WorldTournamentDownloadUtil_UpdateCursorMode(wk, FALSE, FALSE, FALSE);
            }
        }
        break;
    case WORLD_TOURNAMENT_DOWNLOAD_RECEIVED_SHOW_ALREADY_SAVED:
        if (WorldTournamentDownloadUtil_IsActorAnimating(wk, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_OBJ, 2) == FALSE) {
            WorldTournamentDownloadUtil_PrintMessage(wk, WORLD_TOURNAMENT_DOWNLOAD_WINDOW_MESSAGE,
                                                     WORLD_TOURNAMENT_DOWNLOAD_MESSAGE_ALREADY_SAVED, TRUE);
            WorldTournamentDownloadUtil_DimScreen(wk, TRUE);
            WorldTournamentDownloadUtil_PauseActors(wk, TRUE);
            wk->seq = WORLD_TOURNAMENT_DOWNLOAD_RECEIVED_WAIT_ALREADY_SAVED;
        }
        break;
    case WORLD_TOURNAMENT_DOWNLOAD_RECEIVED_WAIT_ALREADY_SAVED:
        if (WorldTournamentDownloadUtil_UpdateMessage(wk) == FALSE) {
            WorldTournamentDownloadUtil_ClearMessage(wk, TRUE);
            WorldTournamentDownloadUtil_DimScreen(wk, FALSE);
            WorldTournamentDownloadUtil_PauseActors(wk, FALSE);
            WorldTournamentDownloadUtil_PrintTitle(wk, wk->mode, WORLD_TOURNAMENT_DOWNLOAD_TAB_BANNED_POKEMON);
            wk->seq = WORLD_TOURNAMENT_DOWNLOAD_RECEIVED_INPUT;
            WorldTournamentDownloadUtil_UpdateCursorMode(wk, FALSE, FALSE, FALSE);
        }
        break;
    case WORLD_TOURNAMENT_DOWNLOAD_RECEIVED_OPEN_DETAILS:
        WorldTournamentDownloadUtil_ClearMessage(wk, FALSE);
        wk->returnMode = wk->mode;
        WorldTournamentDownload_ExitReceived(wk);
        wk->seq = WORLD_TOURNAMENT_DOWNLOAD_DETAIL_INIT;
        wk->mode = WORLD_TOURNAMENT_DOWNLOAD_MODE_DETAIL;
        WorldTournamentDownload_InitMode(wk);
        break;
    case WORLD_TOURNAMENT_DOWNLOAD_RECEIVED_OPEN_SAVE_SLOTS:
        WorldTournamentDownloadUtil_ClearMessage(wk, TRUE);
        wk->returnMode = wk->mode;
        WorldTournamentDownload_ExitReceived(wk);
        wk->seq = WORLD_TOURNAMENT_DOWNLOAD_SAVED_INIT;
        wk->mode = WORLD_TOURNAMENT_DOWNLOAD_MODE_SAVED;
        WorldTournamentDownload_InitMode(wk);
        break;
    case WORLD_TOURNAMENT_DOWNLOAD_SEQUENCE_END:
        break;
    }
}

static void WorldTournamentDownload_ExitReceived(TDownloadWork *wk) {
    WorldTournamentDownloadUtil_FreeList(wk);
    GFL_BGSystemClearBG(2);
    wk->listPosition[2] = wk->listPosition[0];
    wk->listCursor[2] = wk->listCursor[0];
    wk->listScroll[2] = wk->listScroll[0];
}

static void WorldTournamentDownload_InitSaved(TDownloadWork *wk) {
    int i;

    GFL_BGSystemMoveBG(2, BG_MOVE_SET_Y, 0);
    wk->listCount = wk->lastSlot + 1;
    wk->flags &= ~WORLD_TOURNAMENT_DOWNLOAD_FLAG_NO_SAVED;
    if (wk->listCount == 0) {
        wk->flags |= WORLD_TOURNAMENT_DOWNLOAD_FLAG_NO_SAVED;
    }
    WorldTournamentDownloadUtil_SetActorVisible(wk, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_OBJ, 0, FALSE);
    WorldTournamentDownloadUtil_SetActorVisible(wk, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_BUTTON, 2, FALSE);
    WorldTournamentDownloadUtil_SetActorVisible(wk, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_BUTTON, 0, FALSE);
    WorldTournamentDownloadUtil_SetActorVisible(wk, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_BUTTON, 1, FALSE);
    WorldTournamentDownloadUtil_InitModeWindows(wk, wk->mode);
    for (i = 0; i < wk->listCount; i++) {
        if (wk->saveFlags & (1 << (i + WORLD_TOURNAMENT_DOWNLOAD_SAVE_FLAG_SLOT_SHIFT))) {
            WorldTournamentDownloadUtil_PrintSlotName(wk, WORLD_TOURNAMENT_DOWNLOAD_SOURCE_SAVED, i);
            WorldTournamentDownloadUtil_SetActorVisible(wk, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_OBJ, i + 6, TRUE);
        }
    }
    if (!(wk->flags & WORLD_TOURNAMENT_DOWNLOAD_FLAG_NO_SAVED)) {
        WorldTournamentDownloadUtil_SetActorVisible(wk, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_OBJ, 2, TRUE);
        WorldTournamentDownloadUtil_MoveCursor(wk, WORLD_TOURNAMENT_DOWNLOAD_CURSOR_SLOTS, wk->slotCursor);
        if (!(wk->flags & WORLD_TOURNAMENT_DOWNLOAD_FLAG_SAVE_TO_FREE_SLOT)) {
            WorldTournamentDownloadUtil_PrintSlotInfo(wk, WORLD_TOURNAMENT_DOWNLOAD_SOURCE_SAVED, wk->slotCursor);
        }
    }
    WorldTournamentDownloadUtil_UpdateCursorMode(wk, FALSE, FALSE, FALSE);
    wk->seq = WORLD_TOURNAMENT_DOWNLOAD_SAVED_INPUT;
    if (!(wk->flags & WORLD_TOURNAMENT_DOWNLOAD_FLAG_RESUMING_SAVED)) {
        if (!(wk->flags & WORLD_TOURNAMENT_DOWNLOAD_FLAG_SAVE_TO_FREE_SLOT)) {
            WorldTournamentDownloadUtil_PrintMessage(wk, WORLD_TOURNAMENT_DOWNLOAD_WINDOW_MESSAGE,
                                                     WORLD_TOURNAMENT_DOWNLOAD_MESSAGE_SLOTS_FULL, TRUE);
            WorldTournamentDownloadUtil_DimScreenUpload(wk, TRUE);
            WorldTournamentDownloadUtil_PauseActors(wk, TRUE);
            wk->seq = WORLD_TOURNAMENT_DOWNLOAD_SAVED_WAIT_INTRO;
        } else {
            WorldTournamentDownloadUtil_PrintMessage(wk, WORLD_TOURNAMENT_DOWNLOAD_WINDOW_MESSAGE,
                                                     WORLD_TOURNAMENT_DOWNLOAD_MESSAGE_SAVING, FALSE);
            WorldTournamentDownloadUtil_PauseActors(wk, TRUE);
            wk->seq = WORLD_TOURNAMENT_DOWNLOAD_SAVED_START_FREE_SAVE;
            WorldTournamentDownloadUtil_SetActorVisible(wk, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_OBJ, 2, FALSE);
        }
    }
    WorldTournamentDownloadUtil_PrintTitle(wk, wk->mode, WORLD_TOURNAMENT_DOWNLOAD_TAB_BANNED_POKEMON);
    wk->flags &= ~WORLD_TOURNAMENT_DOWNLOAD_FLAG_RESUMING_SAVED;
}

static void WorldTournamentDownload_SavedMain(TDownloadWork *wk) {
    if (PrintQueue_IsEmpty(wk->printQueue)) {
        if (WorldTournamentDownload_SavedTouch(wk) == FALSE) {
            WorldTournamentDownload_SavedKeys(wk);
        }
        if (wk->flags & WORLD_TOURNAMENT_DOWNLOAD_FLAG_SAVED_MOVED) {
            WorldTournamentDownloadUtil_MoveCursor(wk, WORLD_TOURNAMENT_DOWNLOAD_CURSOR_SLOTS, wk->slotCursor);
            WorldTournamentDownloadUtil_PrintSlotInfo(wk, WORLD_TOURNAMENT_DOWNLOAD_SOURCE_SAVED, wk->slotCursor);
            wk->flags &= ~WORLD_TOURNAMENT_DOWNLOAD_FLAG_SAVED_MOVED;
        }
    }
}

static BOOL WorldTournamentDownload_SavedTouch(TDownloadWork *wk) {
    int touched;
    s16 slot;
    u16 input = 0;
    BOOL moved = FALSE;
    BOOL result = FALSE;

    touched = WorldTournamentDownloadUtil_GetTouch(wk, FALSE, wk->mode);
    switch (touched) {
    case 3:
    case 4:
    case 5:
        slot = touched - 3;
        if (wk->saveFlags & (1 << (slot + WORLD_TOURNAMENT_DOWNLOAD_SAVE_FLAG_SLOT_SHIFT))) {
            wk->slotCursor = slot;
            moved = TRUE;
            GCTX_HIDSetUsingTouch(TRUE);
        }
        break;
    }
    if (moved == FALSE && touched == 0) {
        WorldTournamentDownloadUtil_PressButton(wk, WORLD_TOURNAMENT_DOWNLOAD_BUTTON_X,
                                                WORLD_TOURNAMENT_DOWNLOAD_BUTTON_STATE_PRESSED);
        input = WORLD_TOURNAMENT_DOWNLOAD_INPUT_TOUCH;
        GCTX_HIDSetUsingTouch(TRUE);
    }
    if (moved == TRUE) {
        wk->flags |= WORLD_TOURNAMENT_DOWNLOAD_FLAG_SAVED_MOVED;
        WorldTournamentDownloadUtil_SetCursorKeys(wk, TRUE);
        wk->seq = WORLD_TOURNAMENT_DOWNLOAD_SAVED_WAIT_PRINT;
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        GCTX_HIDSetUsingTouch(TRUE);
    }
    if (input != 0) {
        result = TRUE;
        wk->seq = WORLD_TOURNAMENT_DOWNLOAD_SAVED_WAIT_CLOSE_BUTTON;
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        WorldTournamentDownloadUtil_UpdateCursorMode(wk, FALSE, TRUE, FALSE);
    }
    return result;
}

static BOOL WorldTournamentDownload_SavedKeys(TDownloadWork *wk) {
    int input = 0;
    BOOL moved = FALSE;
    BOOL done = FALSE;
    BOOL result = FALSE;
    int pos;

    if (GCTX_HIDIsUsingTouch() == TRUE) {
        if (GCTX_HIDGetPressedKeys()) {
            WorldTournamentDownloadUtil_UpdateCursorMode(wk, TRUE, input, input);
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
        }
        done = TRUE;
    }
    if (done == FALSE) {
        if (GCTX_HIDGetTypedKeys() & PAD_KEY_UP) {
            pos = WorldTournamentDownloadSave_NextSlot(wk, FALSE, wk->slotCursor);
            if (pos != wk->slotCursor) {
                moved = TRUE;
                GFL_SoundSEPlay(SEQ_SE_SELECT1);
            }
            wk->slotCursor = pos;
        } else if (GCTX_HIDGetTypedKeys() & PAD_KEY_DOWN) {
            pos = WorldTournamentDownloadSave_NextSlot(wk, TRUE, wk->slotCursor);
            if (pos != wk->slotCursor) {
                moved = TRUE;
                GFL_SoundSEPlay(SEQ_SE_SELECT1);
            }
            wk->slotCursor = pos;
        } else if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_A) {
            WorldTournamentDownloadUtil_SetCursorKeys(wk, TRUE);
            wk->seq = WORLD_TOURNAMENT_DOWNLOAD_SAVED_WAIT_PRINT;
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            GCTX_HIDSetUsingTouch(FALSE);
        } else if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_B) {
            WorldTournamentDownloadUtil_PressButton(wk, WORLD_TOURNAMENT_DOWNLOAD_BUTTON_X,
                                                    WORLD_TOURNAMENT_DOWNLOAD_BUTTON_STATE_PRESSED);
            input = WORLD_TOURNAMENT_DOWNLOAD_INPUT_KEY;
        }
    }
    if (moved == TRUE) {
        wk->flags |= WORLD_TOURNAMENT_DOWNLOAD_FLAG_SAVED_MOVED;
        WorldTournamentDownloadUtil_UpdateCursorMode(wk, TRUE, FALSE, FALSE);
    }
    if (input == WORLD_TOURNAMENT_DOWNLOAD_INPUT_KEY) {
        result = TRUE;
        wk->seq = WORLD_TOURNAMENT_DOWNLOAD_SAVED_WAIT_CLOSE_BUTTON;
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        WorldTournamentDownloadUtil_UpdateCursorMode(wk, TRUE, FALSE, FALSE);
    }
    return result;
}

static void WorldTournamentDownload_Saved(TDownloadWork *wk) {
    int result;
    int i;

    switch (wk->seq) {
    case WORLD_TOURNAMENT_DOWNLOAD_SAVED_INIT:
        wk->seq = WORLD_TOURNAMENT_DOWNLOAD_SAVED_INPUT;
    case WORLD_TOURNAMENT_DOWNLOAD_SAVED_WAIT_INTRO:
        if (WorldTournamentDownloadUtil_UpdateMessage(wk) == FALSE) {
            WorldTournamentDownloadUtil_ClearMessage(wk, TRUE);
            WorldTournamentDownloadUtil_DimScreen(wk, FALSE);
            WorldTournamentDownloadUtil_PauseActors(wk, FALSE);
            WorldTournamentDownloadUtil_PrintTitle(wk, wk->mode, WORLD_TOURNAMENT_DOWNLOAD_TAB_BANNED_POKEMON);
            wk->seq = WORLD_TOURNAMENT_DOWNLOAD_SAVED_INPUT;
            WorldTournamentDownloadUtil_UpdateCursorMode(wk, FALSE, FALSE, FALSE);
        }
        break;
    case WORLD_TOURNAMENT_DOWNLOAD_SAVED_INPUT:
        WorldTournamentDownload_SavedMain(wk);
        break;
    case WORLD_TOURNAMENT_DOWNLOAD_SAVED_WAIT_CLOSE_BUTTON:
        if (WorldTournamentDownloadUtil_IsButtonDone(wk, 0) == TRUE) {
            if (wk->flags & WORLD_TOURNAMENT_DOWNLOAD_FLAG_SAVED) {
                wk->seq = WORLD_TOURNAMENT_DOWNLOAD_SAVED_RETURN_RECEIVED;
                WorldTournamentDownloadUtil_SetActorVisible(wk, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_OBJ, 2, FALSE);
                for (i = 0; i < 3; i++) {
                    WorldTournamentDownloadUtil_SetActorVisible(wk, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_OBJ, i + 6, FALSE);
                }
            } else {
                WorldTournamentDownloadUtil_PrintMessage(wk, 7, WORLD_TOURNAMENT_DOWNLOAD_MESSAGE_QUIT_DELETING, FALSE);
                WorldTournamentDownloadUtil_InitTaskMenu(wk, WORLD_TOURNAMENT_DOWNLOAD_MENU_YES_NUMBER);
                WorldTournamentDownloadUtil_DimScreen(wk, TRUE);
                WorldTournamentDownloadUtil_PauseActors(wk, TRUE);
                wk->seq = WORLD_TOURNAMENT_DOWNLOAD_SAVED_WAIT_CLOSE_MENU;
            }
        }
        break;
    case WORLD_TOURNAMENT_DOWNLOAD_SAVED_WAIT_CLOSE_MENU:
        result = WorldTournamentDownloadUtil_UpdateTaskMenu(wk);
        if (result != WORLD_TOURNAMENT_DOWNLOAD_MENU_PENDING) {
            WorldTournamentDownloadUtil_FreeTaskMenu(wk);
            WorldTournamentDownloadUtil_DimScreen(wk, FALSE);
            WorldTournamentDownloadUtil_PauseActors(wk, FALSE);
            if (result == 0) {
                WorldTournamentDownloadUtil_ClearMessage(wk, TRUE);
                if (wk->returnMode == -1) {
                    wk->seq = WORLD_TOURNAMENT_DOWNLOAD_SEQUENCE_END;
                } else {
                    wk->seq = WORLD_TOURNAMENT_DOWNLOAD_SAVED_RETURN_RECEIVED;
                    WorldTournamentDownloadUtil_SetActorVisible(wk, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_OBJ, 2, FALSE);
                    for (i = 0; i < 3; i++) {
                        WorldTournamentDownloadUtil_SetActorVisible(wk, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_OBJ, i + 6,
                                                                    FALSE);
                    }
                }
                wk->flags &= ~(WORLD_TOURNAMENT_DOWNLOAD_FLAG_SAVE_TO_FREE_SLOT | WORLD_TOURNAMENT_DOWNLOAD_FLAG_SAVED);
            } else {
                WorldTournamentDownloadUtil_ClearMessage(wk, TRUE);
                wk->seq = WORLD_TOURNAMENT_DOWNLOAD_SAVED_INPUT;
                WorldTournamentDownloadUtil_PrintTitle(wk, wk->mode, WORLD_TOURNAMENT_DOWNLOAD_TAB_BANNED_POKEMON);
                WorldTournamentDownloadUtil_SetCursorKeys(wk, FALSE);
                wk->objFlags &= ~WORLD_TOURNAMENT_DOWNLOAD_OBJ_FLAG_RESULT;
                WorldTournamentDownloadUtil_UpdateCursorMode(wk, FALSE, FALSE, FALSE);
            }
        }
        break;
    case WORLD_TOURNAMENT_DOWNLOAD_SAVED_WAIT_BUTTON:
        if (WorldTournamentDownloadUtil_IsButtonDone(wk, 1) == TRUE) {
            wk->objFlags |= WORLD_TOURNAMENT_DOWNLOAD_OBJ_FLAG_LIST_MOVED;
            wk->seq = WORLD_TOURNAMENT_DOWNLOAD_SAVED_INPUT;
        }
        break;
    case WORLD_TOURNAMENT_DOWNLOAD_SAVED_WAIT_PRINT:
        if (PrintQueue_IsEmpty(wk->printQueue) == TRUE) {
            WorldTournamentDownloadUtil_UpdateCursorMode(wk, FALSE, FALSE, TRUE);
            wk->seq = WORLD_TOURNAMENT_DOWNLOAD_SAVED_OPEN_ACTION_MENU;
        }
        break;
    case WORLD_TOURNAMENT_DOWNLOAD_SAVED_OPEN_ACTION_MENU:
        if (WorldTournamentDownloadUtil_IsActorAnimating(wk, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_OBJ, 2) == FALSE) {
            if (!(wk->flags & WORLD_TOURNAMENT_DOWNLOAD_FLAG_SAVED)) {
                WorldTournamentDownloadUtil_PrintMessage(wk, 7, WORLD_TOURNAMENT_DOWNLOAD_MESSAGE_DELETE_PROMPT, FALSE);
                WorldTournamentDownloadUtil_InitTaskMenu(wk, WORLD_TOURNAMENT_DOWNLOAD_MENU_YES_NUMBER);
                WorldTournamentDownloadUtil_DimScreen(wk, TRUE);
                WorldTournamentDownloadUtil_PauseActors(wk, TRUE);
                wk->seq = WORLD_TOURNAMENT_DOWNLOAD_SAVED_WAIT_DELETE_MENU;
            } else {
                WorldTournamentDownloadUtil_PrintMessage(wk, 7, WORLD_TOURNAMENT_DOWNLOAD_MESSAGE_ACTIONS_PROMPT,
                                                         FALSE);
                WorldTournamentDownloadUtil_InitTaskMenu(wk, WORLD_TOURNAMENT_DOWNLOAD_MENU_DETAILS);
                WorldTournamentDownloadUtil_DimScreen(wk, TRUE);
                WorldTournamentDownloadUtil_PauseActors(wk, TRUE);
                wk->seq = WORLD_TOURNAMENT_DOWNLOAD_SAVED_WAIT_DETAILS_MENU;
            }
        }
        break;
    case WORLD_TOURNAMENT_DOWNLOAD_SAVED_WAIT_DELETE_MENU:
        result = WorldTournamentDownloadUtil_UpdateTaskMenu(wk);
        if (result != WORLD_TOURNAMENT_DOWNLOAD_MENU_PENDING) {
            WorldTournamentDownloadUtil_FreeTaskMenu(wk);
            if (result == 0) {
                WorldTournamentDownloadUtil_PrintMessage(wk, 7, WORLD_TOURNAMENT_DOWNLOAD_MESSAGE_DELETE_CONFIRM,
                                                         FALSE);
                WorldTournamentDownloadUtil_InitTaskMenu(wk, WORLD_TOURNAMENT_DOWNLOAD_MENU_YES_NUMBER);
                wk->seq = WORLD_TOURNAMENT_DOWNLOAD_SAVED_WAIT_DELETE_CONFIRM;
            } else {
                WorldTournamentDownloadUtil_DimScreen(wk, FALSE);
                WorldTournamentDownloadUtil_PauseActors(wk, FALSE);
                WorldTournamentDownloadUtil_ClearMessage(wk, TRUE);
                wk->seq = WORLD_TOURNAMENT_DOWNLOAD_SAVED_INPUT;
                WorldTournamentDownloadUtil_PrintTitle(wk, wk->mode, WORLD_TOURNAMENT_DOWNLOAD_TAB_BANNED_POKEMON);
                WorldTournamentDownloadUtil_SetCursorKeys(wk, FALSE);
                WorldTournamentDownloadUtil_UpdateCursorMode(wk, FALSE, FALSE, FALSE);
            }
        }
        break;
    case WORLD_TOURNAMENT_DOWNLOAD_SAVED_WAIT_DETAILS_MENU:
        result = WorldTournamentDownloadUtil_UpdateTaskMenu(wk);
        if (result != WORLD_TOURNAMENT_DOWNLOAD_MENU_PENDING) {
            WorldTournamentDownloadUtil_FreeTaskMenu(wk);
            if (result == 0) {
                WorldTournamentDownloadUtil_ClearMessage(wk, TRUE);
                WorldTournamentDownloadUtil_DimScreen(wk, FALSE);
                WorldTournamentDownloadUtil_PauseActors(wk, FALSE);
                wk->seq = WORLD_TOURNAMENT_DOWNLOAD_SAVED_OPEN_DETAILS;
                wk->flags |= WORLD_TOURNAMENT_DOWNLOAD_FLAG_RESUMING_SAVED;
                WorldTournamentDownloadUtil_SetActorVisible(wk, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_OBJ, 2, FALSE);
                for (i = 0; i < 3; i++) {
                    WorldTournamentDownloadUtil_SetActorVisible(wk, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_OBJ, i + 6, FALSE);
                }
            } else {
                WorldTournamentDownloadUtil_DimScreen(wk, FALSE);
                WorldTournamentDownloadUtil_PauseActors(wk, FALSE);
                WorldTournamentDownloadUtil_ClearMessage(wk, TRUE);
                wk->seq = WORLD_TOURNAMENT_DOWNLOAD_SAVED_INPUT;
                WorldTournamentDownloadUtil_PrintTitle(wk, wk->mode, WORLD_TOURNAMENT_DOWNLOAD_TAB_BANNED_POKEMON);
                WorldTournamentDownloadUtil_SetCursorKeys(wk, FALSE);
                WorldTournamentDownloadUtil_UpdateCursorMode(wk, FALSE, FALSE, FALSE);
            }
        }
        break;
    case WORLD_TOURNAMENT_DOWNLOAD_SAVED_WAIT_DELETE_CONFIRM:
        result = WorldTournamentDownloadUtil_UpdateTaskMenu(wk);
        if (result != WORLD_TOURNAMENT_DOWNLOAD_MENU_PENDING) {
            WorldTournamentDownloadUtil_FreeTaskMenu(wk);
            if (result == 0) {
                for (i = 0; i < 6; i++) {
                    WorldTournamentDownloadUtil_ClearWindow(wk, i);
                }
                WorldTournamentDownloadUtil_ClearMessage(wk, TRUE);
                WorldTournamentDownloadUtil_PrintTitle(wk, wk->mode, WORLD_TOURNAMENT_DOWNLOAD_TAB_BANNED_POKEMON);
                WorldTournamentDownloadUtil_PrintMessage(wk, WORLD_TOURNAMENT_DOWNLOAD_WINDOW_MESSAGE,
                                                         WORLD_TOURNAMENT_DOWNLOAD_MESSAGE_DELETED, TRUE);
                WorldTournamentDownloadUtil_PauseActors(wk, TRUE);
                WorldTournamentDownloadUtil_ShowSlot(wk, 1, wk->slotCursor);
                wk->seq = WORLD_TOURNAMENT_DOWNLOAD_SAVED_WAIT_DELETED_MESSAGE;
            } else {
                WorldTournamentDownloadUtil_DimScreen(wk, FALSE);
                WorldTournamentDownloadUtil_PauseActors(wk, FALSE);
                WorldTournamentDownloadUtil_ClearMessage(wk, TRUE);
                wk->seq = WORLD_TOURNAMENT_DOWNLOAD_SAVED_INPUT;
                WorldTournamentDownloadUtil_PrintTitle(wk, wk->mode, WORLD_TOURNAMENT_DOWNLOAD_TAB_BANNED_POKEMON);
                WorldTournamentDownloadUtil_SetCursorKeys(wk, FALSE);
                WorldTournamentDownloadUtil_UpdateCursorMode(wk, FALSE, FALSE, FALSE);
            }
        }
        break;
    case WORLD_TOURNAMENT_DOWNLOAD_SAVED_RETURN_RECEIVED:
        WorldTournamentDownloadUtil_ClearMessage(wk, FALSE);
        wk->returnMode = wk->mode;
        WorldTournamentDownload_ExitSaved(wk);
        wk->seq = WORLD_TOURNAMENT_DOWNLOAD_RECEIVED_INIT;
        wk->mode = WORLD_TOURNAMENT_DOWNLOAD_MODE_RECEIVED;
        WorldTournamentDownload_InitMode(wk);
        wk->flags &= ~(WORLD_TOURNAMENT_DOWNLOAD_FLAG_SAVE_TO_FREE_SLOT | WORLD_TOURNAMENT_DOWNLOAD_FLAG_SAVED);
        break;
    case WORLD_TOURNAMENT_DOWNLOAD_SAVED_OPEN_DETAILS:
        WorldTournamentDownloadUtil_ClearMessage(wk, FALSE);
        wk->returnMode = wk->mode;
        WorldTournamentDownload_ExitSaved(wk);
        wk->seq = WORLD_TOURNAMENT_DOWNLOAD_DETAIL_INIT;
        wk->mode = WORLD_TOURNAMENT_DOWNLOAD_MODE_DETAIL;
        WorldTournamentDownload_InitMode(wk);
        wk->flags &= ~WORLD_TOURNAMENT_DOWNLOAD_FLAG_SAVE_TO_FREE_SLOT;
        break;
    case WORLD_TOURNAMENT_DOWNLOAD_SAVED_WAIT_DELETED_MESSAGE:
        if (WorldTournamentDownloadUtil_UpdateMessage(wk) == FALSE) {
            WorldTournamentDownloadUtil_PrintMessage(wk, WORLD_TOURNAMENT_DOWNLOAD_WINDOW_MESSAGE,
                                                     WORLD_TOURNAMENT_DOWNLOAD_MESSAGE_SAVING, FALSE);
            wk->seq = WORLD_TOURNAMENT_DOWNLOAD_SAVED_START_SELECTED_SAVE;
        }
        break;
    case WORLD_TOURNAMENT_DOWNLOAD_SAVED_START_FREE_SAVE:
        if (PrintQueue_IsEmpty(wk->printQueue)) {
            WorldTournamentDownloadSave_StartSave(wk, wk->listPosition[2],
                                                  WorldTournamentDownloadSave_FindFreeSlot(wk));
            WorldTournamentDownloadSave_CreateWaitIcon(wk);
            wk->seq = WORLD_TOURNAMENT_DOWNLOAD_SAVED_WAIT_SAVE;
        }
        break;
    case WORLD_TOURNAMENT_DOWNLOAD_SAVED_START_SELECTED_SAVE:
        if (PrintQueue_IsEmpty(wk->printQueue)) {
            WorldTournamentDownloadSave_StartSave(wk, wk->listPosition[2], wk->slotCursor);
            WorldTournamentDownloadSave_CreateWaitIcon(wk);
            wk->seq = WORLD_TOURNAMENT_DOWNLOAD_SAVED_WAIT_SAVE;
        }
        break;
    case WORLD_TOURNAMENT_DOWNLOAD_SAVED_WAIT_SAVE:
        if (WorldTournamentDownloadSave_UpdateSave(wk) == FALSE) {
            wk->listCount = wk->lastSlot + 1;
            wk->slotCursor = wk->copyDest;
            WorldTournamentDownloadSave_FreeWaitIcon(wk);
            WorldTournamentDownloadUtil_PrintMessage(wk, WORLD_TOURNAMENT_DOWNLOAD_WINDOW_MESSAGE,
                                                     WORLD_TOURNAMENT_DOWNLOAD_MESSAGE_SAVED, TRUE);
            wk->seq = WORLD_TOURNAMENT_DOWNLOAD_SAVED_WAIT_SAVED_MESSAGE;
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            WorldTournamentDownloadUtil_ShowSlot(wk, 0, wk->slotCursor);
            for (i = 0; i < wk->listCount; i++) {
                if (wk->saveFlags & (1 << (i + WORLD_TOURNAMENT_DOWNLOAD_SAVE_FLAG_SLOT_SHIFT))) {
                    WorldTournamentDownloadUtil_PrintSlotName(wk, WORLD_TOURNAMENT_DOWNLOAD_SOURCE_SAVED, i);
                    WorldTournamentDownloadUtil_SetActorVisible(wk, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_OBJ, i + 6, TRUE);
                }
            }
            WorldTournamentDownloadUtil_MoveCursor(wk, WORLD_TOURNAMENT_DOWNLOAD_CURSOR_SLOTS, wk->slotCursor);
            WorldTournamentDownloadUtil_PauseActors(wk, TRUE);
            WorldTournamentDownloadUtil_PrintSlotInfo(wk, WORLD_TOURNAMENT_DOWNLOAD_SOURCE_SAVED, wk->slotCursor);
        }
        break;
    case WORLD_TOURNAMENT_DOWNLOAD_SAVED_WAIT_SAVED_MESSAGE:
        if (WorldTournamentDownloadUtil_UpdateMessage(wk) == FALSE) {
            WorldTournamentDownloadUtil_ClearMessage(wk, TRUE);
            WorldTournamentDownloadUtil_DimScreen(wk, FALSE);
            WorldTournamentDownloadUtil_PauseActors(wk, FALSE);
            WorldTournamentDownloadUtil_PrintTitle(wk, wk->mode, WORLD_TOURNAMENT_DOWNLOAD_TAB_BANNED_POKEMON);
            WorldTournamentDownloadUtil_SetCursorKeys(wk, FALSE);
            wk->seq = WORLD_TOURNAMENT_DOWNLOAD_SAVED_INPUT;
            wk->flags |= WORLD_TOURNAMENT_DOWNLOAD_FLAG_SAVED;
            WorldTournamentDownloadUtil_UpdateCursorMode(wk, FALSE, FALSE, FALSE);
        }
        break;
    case WORLD_TOURNAMENT_DOWNLOAD_SEQUENCE_END:
        break;
    }
}

static void WorldTournamentDownload_ExitSaved(TDownloadWork *wk) {
    int i;

    for (i = 0; i < 3; i++) {
        WorldTournamentDownloadUtil_SetActorVisible(wk, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_OBJ, i + 6, FALSE);
    }
    WorldTournamentDownloadUtil_ExitModeWindows(wk, wk->mode);
}
