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
static void WorldTournamentDownload_InitWork(WorldTournamentDownloadWork *work);
static void WorldTournamentDownload_Update(WorldTournamentDownloadWork *work);
static void WorldTournamentDownload_ExitWork(WorldTournamentDownloadWork *work);
static void WorldTournamentDownload_InitMode(WorldTournamentDownloadWork *work);
static void WorldTournamentDownload_RunMode(WorldTournamentDownloadWork *work);
static void WorldTournamentDownload_FlushWindows(WorldTournamentDownloadWork *work);
static void WorldTournamentDownload_InitSelect(WorldTournamentDownloadWork *work);
static void WorldTournamentDownload_SelectMain(WorldTournamentDownloadWork *work);
static BOOL WorldTournamentDownload_SelectTouch(WorldTournamentDownloadWork *work);
static BOOL WorldTournamentDownload_SelectKeys(WorldTournamentDownloadWork *work);
static BOOL WorldTournamentDownload_WaitInput(WorldTournamentDownloadWork *work);
static void WorldTournamentDownload_Select(WorldTournamentDownloadWork *work);
static void WorldTournamentDownload_ExitSelect(WorldTournamentDownloadWork *work);
static void WorldTournamentDownload_InitDetail(WorldTournamentDownloadWork *work);
static void WorldTournamentDownload_DetailMain(WorldTournamentDownloadWork *work);
static BOOL WorldTournamentDownload_DetailTouch(WorldTournamentDownloadWork *work);
static BOOL WorldTournamentDownload_DetailKeys(WorldTournamentDownloadWork *work);
static void WorldTournamentDownload_Detail(WorldTournamentDownloadWork *work);
static void WorldTournamentDownload_ExitDetail(WorldTournamentDownloadWork *work);
static void WorldTournamentDownload_InitReceived(WorldTournamentDownloadWork *work);
static void WorldTournamentDownload_ReceivedMain(WorldTournamentDownloadWork *work);
static BOOL WorldTournamentDownload_ReceivedTouch(WorldTournamentDownloadWork *work);
static BOOL WorldTournamentDownload_ReceivedKeys(WorldTournamentDownloadWork *work);
static void WorldTournamentDownload_Received(WorldTournamentDownloadWork *work);
static void WorldTournamentDownload_ExitReceived(WorldTournamentDownloadWork *work);
static void WorldTournamentDownload_InitSaved(WorldTournamentDownloadWork *work);
static void WorldTournamentDownload_SavedMain(WorldTournamentDownloadWork *work);
static BOOL WorldTournamentDownload_SavedTouch(WorldTournamentDownloadWork *work);
static BOOL WorldTournamentDownload_SavedKeys(WorldTournamentDownloadWork *work);
static void WorldTournamentDownload_Saved(WorldTournamentDownloadWork *work);
static void WorldTournamentDownload_ExitSaved(WorldTournamentDownloadWork *work);

const GameProcFunctions WORLD_TOURNAMENT_DOWNLOAD_PROC_FUNCTIONS = {
    WorldTournamentDownload_Init,
    WorldTournamentDownload_Main,
    WorldTournamentDownload_Exit,
};

static void (*sWorldTournamentDownloadModeInits[WORLD_TOURNAMENT_DOWNLOAD_MODE_COUNT])(
    WorldTournamentDownloadWork *work) = {
    WorldTournamentDownload_InitSaved,
    WorldTournamentDownload_InitReceived,
    WorldTournamentDownload_InitSelect,
    WorldTournamentDownload_InitDetail,
};

static void (*sWorldTournamentDownloadModeMains[WORLD_TOURNAMENT_DOWNLOAD_MODE_COUNT])(
    WorldTournamentDownloadWork *work) = {
    WorldTournamentDownload_Saved,
    WorldTournamentDownload_Received,
    WorldTournamentDownload_Select,
    WorldTournamentDownload_Detail,
};

static BOOL WorldTournamentDownload_Init(GameProc *proc, u32 *state, void *param, void *data) {
    WorldTournamentDownloadWork *work;

    GFL_OvlLoad(OVERLAY_APP_UI);
    GFL_HeapCreateChild(HEAPID_USER, HEAPID_WORLD_TOURNAMENT_RECORD, 0x40000);
    work = GFL_ProcInitSubsystem(proc, sizeof(WorldTournamentDownloadWork), HEAPID_WORLD_TOURNAMENT_RECORD);
    MI_CpuFill8(work, 0, sizeof(WorldTournamentDownloadWork));
    work->heapId = HEAPID_WORLD_TOURNAMENT_RECORD;
    work->param = param;
    work->graphic = WorldTournamentDownloadGraphic_Create(0, work->heapId);
    work->font = GFL_FontCreate(ARCID_FONT, 0, 0, FALSE, work->heapId);
    work->wordSet = GFL_WordSetSystemCreate(8, 40, work->heapId);
    work->messageData[0] =
        GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_WORLD_TOURNAMENT_DOWNLOAD, work->heapId);
    work->messageData[1] = NULL;
    work->printQueue = PrintQueue_CreateDefault(work->heapId);
    work->tcbEx = GFL_TCBExManagerCreate(work->heapId, work->heapId, 32, 32);
    work->stream = NULL;
    work->streamString = NULL;
    work->waitIcon = NULL;
    WorldTournamentDownload_InitWork(work);
    GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, 0, 6, 1, work->heapId);
    return TRUE;
}

static BOOL WorldTournamentDownload_Exit(GameProc *proc, u32 *state, void *param, void *data) {
    WorldTournamentDownloadWork *work = data;
    HeapID heapId;
    int i;

    WorldTournamentDownload_ExitWork(work);
    WorldTournamentDownloadSave_FreeSaved(work);
    KeyCursor_Free(work->keyCursor);
    AppTaskMenuResource_Free(work->taskMenuResource);
    for (i = 0; i < 2; i++) {
        if (work->messageData[i] != NULL) {
            GFL_MessageDataFree(work->messageData[i]);
            work->messageData[i] = NULL;
        }
    }
    WorldTournamentDownloadSave_FreeWaitIcon(work);
    PrintQueue_Free(work->printQueue);
    GFL_WordSetSystemFree(work->wordSet);
    GFL_FontFree(work->font);
    GFL_TCBExManagerFree(work->tcbEx);
    WorldTournamentDownloadGraphic_Delete(work->graphic);
    heapId = work->heapId;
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

static BOOL WorldTournamentDownload_Main(GameProc *proc, u32 *state, void *param, void *data) {
    WorldTournamentDownloadWork *work = data;

    switch (*state) {
    case STEP_WAIT_WIPE_IN:
        if (GFL_WipeIsFinished()) {
            (*state)++;
        }
        break;
    case STEP_WAIT_SEQUENCE_END:
        if (work->seq == WORLD_TOURNAMENT_DOWNLOAD_SEQUENCE_END && PrintQueue_IsEmpty(work->printQueue) == TRUE) {
            (*state)++;
        }
        break;
    case STEP_WIPE_OUT:
        GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, 0, 6, 1, work->heapId);
        (*state)++;
        break;
    case STEP_WAIT_WIPE_OUT:
        if (GFL_WipeIsFinished()) {
            return TRUE;
        }
        break;
    }
    WorldTournamentDownload_Update(work);
    GFL_TCBExManagerUpdate(work->tcbEx);
    WorldTournamentDownloadSave_UpdateWaitIcon(work);
    WorldTournamentDownload_FlushWindows(work);
    WorldTournamentDownloadGraphic_Main(work->graphic);
    WorldTournamentDownloadGraphic_Begin3D(work->graphic);
    WorldTournamentDownloadGraphic_End3D(work->graphic);
    return FALSE;
}

static void WorldTournamentDownload_InitWork(WorldTournamentDownloadWork *work) {
    int i;

    work->seq = 0;
    work->mode = work->param->mode;
    work->flags = 0;
    work->objFlags = 0;
    work->bgScroll = 0;
    work->listCount = 0;
    work->mapFlushMask = 0;
    work->saveFlags = 0;
    work->copySrc = 0;
    work->copyDest = 0;
    work->slotPosition = 0;
    work->slotCursor = 0;
    for (i = 0; i < 3; i++) {
        work->listPosition[i] = 0;
        work->listCursor[i] = 0;
        work->listScroll[i] = 0;
    }
    for (i = 0; i < WORLD_TOURNAMENT_DOWNLOAD_TABS; i++) {
        work->itemCount[i] = 0;
        work->pageCount[i] = 0;
        work->page[i] = 0;
    }
    work->lastSlot = -1;
    work->paletteAnimCount = 0;
    work->tab = WORLD_TOURNAMENT_DOWNLOAD_TAB_BANNED_POKEMON;
    work->returnMode = -1;
    work->sequenceAfterList = 0;
    for (i = 0; i < WORLD_TOURNAMENT_DOWNLOAD_WINDOW_COUNT; i++) {
        work->windows[i].window = NULL;
    }
    work->list = NULL;
    work->record = NULL;
    for (i = 0; i < WORLD_TOURNAMENT_DOWNLOAD_SAVE_SLOTS; i++) {
        work->savedData[i] = NULL;
    }
    work->objPosition = GFL_ArcSystemReadHeapNew(ARCID_T_DOWNLOAD, 16, work->heapId);
    work->unk284 = NULL;
    for (i = 0; i < WORLD_TOURNAMENT_DOWNLOAD_RECEIVED_MAX; i++) {
        work->receivedData[i] = NULL;
    }
    work->slotCount = WorldTournamentDownloadSave_LoadSaved(work);
    work->slotPosition = WorldTournamentDownloadSave_FindSlot(work, 0);
    work->receivedCount = 0;
    if (work->mode == WORLD_TOURNAMENT_DOWNLOAD_MODE_RECEIVED) {
        work->receivedCount = WorldTournamentDownloadSave_LoadDownloaded(work);
    }
    WorldTournamentDownloadUtil_Init(work);
    AppPrintSystemCommon_Init(&work->printWait, 6);
    work->keyCursor = KeyCursor_Create(15, TRUE, TRUE, work->heapId);
    WorldTournamentDownload_InitMode(work);
}

static void WorldTournamentDownload_Update(WorldTournamentDownloadWork *work) {
    WorldTournamentDownload_RunMode(work);
    WorldTournamentDownloadUtil_ScrollBG(work);
    WorldTournamentDownloadUtil_Nop(work);
}

static void WorldTournamentDownload_ExitWork(WorldTournamentDownloadWork *work) {
    int i;

    if (work->objFlags & WORLD_TOURNAMENT_DOWNLOAD_OBJ_FLAG_YES) {
        if (work->param->yesVar != NULL) {
            *work->param->yesVar = TRUE;
        }
    } else {
        if (work->param->yesVar != NULL) {
            *work->param->yesVar = FALSE;
        }
    }
    if (work->flags & WORLD_TOURNAMENT_DOWNLOAD_FLAG_SELECTED) {
        if (work->param->slotVar != NULL) {
            *work->param->slotVar = work->slotPosition + 1;
        }
    } else {
        if (work->param->slotVar != NULL) {
            *work->param->slotVar = 0;
        }
    }
    WorldTournamentDownloadUtil_FreeList(work);
    for (i = 0; i < WORLD_TOURNAMENT_DOWNLOAD_RECEIVED_MAX; i++) {
        if (work->receivedData[i] != NULL) {
            GFL_HeapFree(work->receivedData[i]);
            work->receivedData[i] = NULL;
        }
    }
    GFL_HeapFree(work->objPosition);
    if (work->unk284 != NULL) {
        GFL_HeapFree(work->unk284);
    }
    WorldTournamentDownloadUtil_Exit(work);
}

static void WorldTournamentDownload_InitMode(WorldTournamentDownloadWork *work) {
    if (work->mode >= 0 && work->mode < WORLD_TOURNAMENT_DOWNLOAD_MODE_COUNT) {
        sWorldTournamentDownloadModeInits[work->mode](work);
    }
}

static void WorldTournamentDownload_RunMode(WorldTournamentDownloadWork *work) {
    if (work->mode >= 0 && work->mode < WORLD_TOURNAMENT_DOWNLOAD_MODE_COUNT) {
        sWorldTournamentDownloadModeMains[work->mode](work);
    }
}

static void WorldTournamentDownload_FlushWindows(WorldTournamentDownloadWork *work) {
    int i;

    PrintQueue_Main(work->printQueue);
    for (i = 0; i < WORLD_TOURNAMENT_DOWNLOAD_WINDOW_COUNT; i++) {
        if (work->windows[i].window != NULL) {
            PrintWindow_Flush(&work->windows[i], work->printQueue);
            if (work->mapFlushMask & (1 << i)) {
                BmpWindow_FlushMap(work->windows[i].window);
                GFL_BGSystemLoadScript(BmpWindow_GetBGIndex(work->windows[i].window));
                work->mapFlushMask &= ~(1 << i);
            }
        }
    }
}

static void WorldTournamentDownload_InitSelect(WorldTournamentDownloadWork *work) {
    int i;

    GFL_BGSystemMoveBG(2, BG_MOVE_SET_Y, 0);
    work->listCount = work->lastSlot + 1;
    work->flags &= ~WORLD_TOURNAMENT_DOWNLOAD_FLAG_NO_SAVED;
    if (work->listCount == 0) {
        work->flags |= WORLD_TOURNAMENT_DOWNLOAD_FLAG_NO_SAVED;
    }
    for (i = 0; i < work->listCount; i++) {
        if (work->saveFlags & (1 << (i + WORLD_TOURNAMENT_DOWNLOAD_SAVE_FLAG_SLOT_SHIFT))) {
            WorldTournamentDownloadUtil_SetActorVisible(work, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_OBJ, i + 6, TRUE);
        }
    }
    WorldTournamentDownloadUtil_SetActorVisible(work, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_OBJ, 0, FALSE);
    WorldTournamentDownloadUtil_PrintTitle(work, work->mode, WORLD_TOURNAMENT_DOWNLOAD_TAB_BANNED_POKEMON);
    if (work->flags & WORLD_TOURNAMENT_DOWNLOAD_FLAG_NO_SAVED) {
        WorldTournamentDownloadUtil_SetActorVisible(work, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_OBJ, 2, FALSE);
    } else {
        WorldTournamentDownloadUtil_SetActorVisible(work, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_OBJ, 2, TRUE);
        WorldTournamentDownloadUtil_MoveCursor(work, WORLD_TOURNAMENT_DOWNLOAD_CURSOR_SLOTS, work->slotPosition);
        WorldTournamentDownloadUtil_SetCursorKeys(work, FALSE);
    }
    WorldTournamentDownloadUtil_SetActorVisible(work, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_BUTTON, 2, FALSE);
    WorldTournamentDownloadUtil_SetActorVisible(work, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_BUTTON, 0, FALSE);
    WorldTournamentDownloadUtil_SetActorVisible(work, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_BUTTON, 1, FALSE);
    WorldTournamentDownloadUtil_InitModeWindows(work, work->mode);
    for (i = 0; i < work->listCount; i++) {
        if (work->saveFlags & (1 << (i + WORLD_TOURNAMENT_DOWNLOAD_SAVE_FLAG_SLOT_SHIFT))) {
            WorldTournamentDownloadUtil_PrintSlotName(work, WORLD_TOURNAMENT_DOWNLOAD_SOURCE_SAVED, i);
        }
    }
    if (work->flags & WORLD_TOURNAMENT_DOWNLOAD_FLAG_NO_SAVED) {
        work->seq = WORLD_TOURNAMENT_DOWNLOAD_SELECT_EMPTY;
        return;
    }
    if (!(work->flags & WORLD_TOURNAMENT_DOWNLOAD_FLAG_SELECT_SHOWN)) {
        WorldTournamentDownloadUtil_PrintMessage(work, WORLD_TOURNAMENT_DOWNLOAD_WINDOW_MESSAGE,
                                                 WORLD_TOURNAMENT_DOWNLOAD_MESSAGE_SELECT_INTRO, TRUE);
        WorldTournamentDownloadUtil_DimScreen(work, TRUE);
        WorldTournamentDownloadUtil_PauseActors(work, TRUE);
        work->seq = WORLD_TOURNAMENT_DOWNLOAD_SELECT_WAIT_INTRO;
        work->flags |= WORLD_TOURNAMENT_DOWNLOAD_FLAG_SELECT_SHOWN;
    }
    WorldTournamentDownloadUtil_UpdateCursorMode(work, FALSE, FALSE, FALSE);
    WorldTournamentDownloadUtil_PrintSlotInfo(work, WORLD_TOURNAMENT_DOWNLOAD_SOURCE_SAVED, work->slotPosition);
}

static void WorldTournamentDownload_SelectMain(WorldTournamentDownloadWork *work) {
    if (PrintQueue_IsEmpty(work->printQueue)) {
        if (WorldTournamentDownload_SelectTouch(work) == FALSE) {
            WorldTournamentDownload_SelectKeys(work);
        }
        if (work->flags & WORLD_TOURNAMENT_DOWNLOAD_FLAG_SELECT_MOVED) {
            WorldTournamentDownloadUtil_MoveCursor(work, WORLD_TOURNAMENT_DOWNLOAD_CURSOR_SLOTS, work->slotPosition);
            WorldTournamentDownloadUtil_PrintSlotInfo(work, WORLD_TOURNAMENT_DOWNLOAD_SOURCE_SAVED, work->slotPosition);
            work->flags &= ~WORLD_TOURNAMENT_DOWNLOAD_FLAG_SELECT_MOVED;
        }
    }
}

static BOOL WorldTournamentDownload_SelectTouch(WorldTournamentDownloadWork *work) {
    int touched;
    s16 slot;
    int input = 0;
    BOOL moved = FALSE;
    BOOL result = FALSE;

    touched = WorldTournamentDownloadUtil_GetTouch(work, FALSE, work->mode);
    switch (touched) {
    case 3:
    case 4:
    case 5:
        slot = touched - 3;
        if (work->saveFlags & (1 << (slot + WORLD_TOURNAMENT_DOWNLOAD_SAVE_FLAG_SLOT_SHIFT))) {
            work->slotPosition = slot;
            moved = TRUE;
            GCTX_HIDSetUsingTouch(TRUE);
        }
        break;
    }
    if (moved == FALSE && touched == 0) {
        WorldTournamentDownloadUtil_PressButton(work, WORLD_TOURNAMENT_DOWNLOAD_BUTTON_X,
                                                WORLD_TOURNAMENT_DOWNLOAD_BUTTON_STATE_PRESSED);
        input = WORLD_TOURNAMENT_DOWNLOAD_INPUT_TOUCH;
        GCTX_HIDSetUsingTouch(TRUE);
    }
    if (moved == TRUE) {
        work->flags |= WORLD_TOURNAMENT_DOWNLOAD_FLAG_SELECT_MOVED;
        WorldTournamentDownloadUtil_SetCursorKeys(work, TRUE);
        work->seq = WORLD_TOURNAMENT_DOWNLOAD_SELECT_WAIT_PRINT;
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        GCTX_HIDSetUsingTouch(TRUE);
    }
    if (input != 0) {
        WorldTournamentDownloadUtil_UpdateCursorMode(work, FALSE, TRUE, FALSE);
        work->seq = WORLD_TOURNAMENT_DOWNLOAD_SELECT_WAIT_CLOSE_BUTTON;
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        result = TRUE;
    }
    return result;
}

static BOOL WorldTournamentDownload_SelectKeys(WorldTournamentDownloadWork *work) {
    int input = 0;
    BOOL moved = FALSE;
    BOOL done = FALSE;
    BOOL result = FALSE;
    int pos;

    if (GCTX_HIDIsUsingTouch() == TRUE) {
        if (GCTX_HIDGetPressedKeys()) {
            WorldTournamentDownloadUtil_UpdateCursorMode(work, TRUE, input, input);
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
        }
        done = TRUE;
    }
    if (done == FALSE) {
        if (GCTX_HIDGetTypedKeys() & PAD_KEY_UP) {
            pos = WorldTournamentDownloadSave_NextSlot(work, FALSE, work->slotPosition);
            if (pos != work->slotPosition) {
                moved = TRUE;
                GFL_SoundSEPlay(SEQ_SE_SELECT1);
            }
            work->slotPosition = pos;
        } else if (GCTX_HIDGetTypedKeys() & PAD_KEY_DOWN) {
            pos = WorldTournamentDownloadSave_NextSlot(work, TRUE, work->slotPosition);
            if (pos != work->slotPosition) {
                moved = TRUE;
                GFL_SoundSEPlay(SEQ_SE_SELECT1);
            }
            work->slotPosition = pos;
        } else if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_A) {
            WorldTournamentDownloadUtil_SetCursorKeys(work, TRUE);
            work->seq = WORLD_TOURNAMENT_DOWNLOAD_SELECT_WAIT_PRINT;
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            GCTX_HIDSetUsingTouch(FALSE);
        } else if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_B) {
            WorldTournamentDownloadUtil_PressButton(work, WORLD_TOURNAMENT_DOWNLOAD_BUTTON_X,
                                                    WORLD_TOURNAMENT_DOWNLOAD_BUTTON_STATE_PRESSED);
            input = WORLD_TOURNAMENT_DOWNLOAD_INPUT_KEY;
            WorldTournamentDownloadUtil_UpdateCursorMode(work, TRUE, FALSE, FALSE);
        }
    }
    if (moved == TRUE) {
        work->flags |= WORLD_TOURNAMENT_DOWNLOAD_FLAG_SELECT_MOVED;
        WorldTournamentDownloadUtil_UpdateCursorMode(work, TRUE, FALSE, FALSE);
    }
    if (input == WORLD_TOURNAMENT_DOWNLOAD_INPUT_KEY) {
        result = TRUE;
        work->seq = WORLD_TOURNAMENT_DOWNLOAD_SELECT_WAIT_CLOSE_BUTTON;
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
    }
    return result;
}

static BOOL WorldTournamentDownload_WaitInput(WorldTournamentDownloadWork *work) {
    BOOL result = FALSE;

    if (GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) {
        result = TRUE;
        WorldTournamentDownloadUtil_UpdateCursorMode(work, TRUE, FALSE, FALSE);
    } else if (GFL_HIDIsTouchPressed() == TRUE) {
        result = TRUE;
        WorldTournamentDownloadUtil_UpdateCursorMode(work, FALSE, TRUE, FALSE);
    }
    return result;
}

static void WorldTournamentDownload_Select(WorldTournamentDownloadWork *work) {
    int result;
    int i;

    switch (work->seq) {
    case WORLD_TOURNAMENT_DOWNLOAD_SELECT_INIT:
        work->seq = WORLD_TOURNAMENT_DOWNLOAD_SELECT_INPUT;
    case WORLD_TOURNAMENT_DOWNLOAD_SELECT_WAIT_INTRO:
        if (WorldTournamentDownloadUtil_UpdateMessage(work) == FALSE) {
            WorldTournamentDownloadUtil_ClearMessage(work, TRUE);
            WorldTournamentDownloadUtil_DimScreen(work, FALSE);
            WorldTournamentDownloadUtil_PauseActors(work, FALSE);
            WorldTournamentDownloadUtil_PrintTitle(work, work->mode, WORLD_TOURNAMENT_DOWNLOAD_TAB_BANNED_POKEMON);
            work->seq = WORLD_TOURNAMENT_DOWNLOAD_SELECT_INPUT;
            WorldTournamentDownloadUtil_UpdateCursorMode(work, FALSE, FALSE, FALSE);
        }
        break;
    case WORLD_TOURNAMENT_DOWNLOAD_SELECT_INPUT:
        WorldTournamentDownload_SelectMain(work);
        break;
    case WORLD_TOURNAMENT_DOWNLOAD_SELECT_WAIT_CLOSE_BUTTON:
        if (WorldTournamentDownloadUtil_IsButtonDone(work, 0) == TRUE) {
            work->seq = WORLD_TOURNAMENT_DOWNLOAD_SEQUENCE_END;
        }
        break;
    case WORLD_TOURNAMENT_DOWNLOAD_SELECT_WAIT_BUTTON:
        if (WorldTournamentDownloadUtil_IsButtonDone(work, 1) == TRUE) {
            work->objFlags |= WORLD_TOURNAMENT_DOWNLOAD_OBJ_FLAG_LIST_MOVED;
            work->seq = WORLD_TOURNAMENT_DOWNLOAD_SELECT_INPUT;
        }
        break;
    case WORLD_TOURNAMENT_DOWNLOAD_SELECT_WAIT_PRINT:
        if (PrintQueue_IsEmpty(work->printQueue) == TRUE) {
            WorldTournamentDownloadUtil_UpdateCursorMode(work, FALSE, FALSE, TRUE);
            work->seq = WORLD_TOURNAMENT_DOWNLOAD_SELECT_OPEN_ACTION_MENU;
        }
        break;
    case WORLD_TOURNAMENT_DOWNLOAD_SELECT_OPEN_ACTION_MENU:
        if (WorldTournamentDownloadUtil_IsActorAnimating(work, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_OBJ, 2) == FALSE) {
            WorldTournamentDownloadUtil_PrintMessage(work, 7, WORLD_TOURNAMENT_DOWNLOAD_MESSAGE_ENTER_PROMPT, FALSE);
            WorldTournamentDownloadUtil_InitTaskMenu(work, WORLD_TOURNAMENT_DOWNLOAD_MENU_ENTER);
            WorldTournamentDownloadUtil_DimScreen(work, TRUE);
            WorldTournamentDownloadUtil_PauseActors(work, TRUE);
            work->seq = WORLD_TOURNAMENT_DOWNLOAD_SELECT_WAIT_ACTION_MENU;
        }
        break;
    case WORLD_TOURNAMENT_DOWNLOAD_SELECT_WAIT_ACTION_MENU:
        result = WorldTournamentDownloadUtil_UpdateTaskMenu(work);
        if (result != WORLD_TOURNAMENT_DOWNLOAD_MENU_PENDING) {
            WorldTournamentDownloadUtil_FreeTaskMenu(work);
            WorldTournamentDownloadUtil_DimScreen(work, FALSE);
            WorldTournamentDownloadUtil_PauseActors(work, FALSE);
            if (result == 0) {
                WorldTournamentDownloadUtil_ClearMessage(work, TRUE);
                work->seq = WORLD_TOURNAMENT_DOWNLOAD_SEQUENCE_END;
                work->flags |= WORLD_TOURNAMENT_DOWNLOAD_FLAG_SELECTED;
            } else if (result == 1) {
                work->seq = WORLD_TOURNAMENT_DOWNLOAD_SELECT_OPEN_DETAILS;
                WorldTournamentDownloadUtil_SetActorVisible(work, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_OBJ, 2, FALSE);
                for (i = 0; i < 3; i++) {
                    WorldTournamentDownloadUtil_SetActorVisible(work, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_OBJ, i + 6,
                                                                FALSE);
                }
            } else {
                WorldTournamentDownloadUtil_ClearMessage(work, TRUE);
                work->seq = WORLD_TOURNAMENT_DOWNLOAD_SELECT_INPUT;
                WorldTournamentDownloadUtil_PrintTitle(work, work->mode, WORLD_TOURNAMENT_DOWNLOAD_TAB_BANNED_POKEMON);
                WorldTournamentDownloadUtil_SetCursorKeys(work, FALSE);
                WorldTournamentDownloadUtil_UpdateCursorMode(work, FALSE, FALSE, FALSE);
            }
        }
        break;
    case WORLD_TOURNAMENT_DOWNLOAD_SELECT_OPEN_DETAILS:
        WorldTournamentDownloadUtil_ClearMessage(work, FALSE);
        work->returnMode = work->mode;
        WorldTournamentDownload_ExitSelect(work);
        work->seq = WORLD_TOURNAMENT_DOWNLOAD_DETAIL_INIT;
        work->mode = WORLD_TOURNAMENT_DOWNLOAD_MODE_DETAIL;
        WorldTournamentDownload_InitMode(work);
        break;
    case WORLD_TOURNAMENT_DOWNLOAD_SELECT_EMPTY:
        if (WorldTournamentDownload_WaitInput(work) == TRUE) {
            WorldTournamentDownloadUtil_PressButton(work, WORLD_TOURNAMENT_DOWNLOAD_BUTTON_X,
                                                    WORLD_TOURNAMENT_DOWNLOAD_BUTTON_STATE_PRESSED);
            work->seq = WORLD_TOURNAMENT_DOWNLOAD_SELECT_WAIT_CLOSE_BUTTON;
        }
        break;
    case WORLD_TOURNAMENT_DOWNLOAD_SEQUENCE_END:
        break;
    }
}

static void WorldTournamentDownload_ExitSelect(WorldTournamentDownloadWork *work) {
    int i;

    for (i = 0; i < 3; i++) {
        WorldTournamentDownloadUtil_SetActorVisible(work, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_OBJ, i + 6, FALSE);
    }
    WorldTournamentDownloadUtil_ExitModeWindows(work, work->mode);
}

static void WorldTournamentDownload_InitDetail(WorldTournamentDownloadWork *work) {
    int i;

    GFL_BGSystemMoveBG(2, BG_MOVE_SET_Y, 0);
    for (i = 0; i < 3; i++) {
        WorldTournamentDownloadUtil_SetActorVisible(work, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_OBJ, i + 3, TRUE);
    }
    WorldTournamentDownloadUtil_UpdateCursorMode(work, FALSE, FALSE, TRUE);
    WorldTournamentDownloadUtil_SetActorVisible(work, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_OBJ, 2, FALSE);
    WorldTournamentDownloadUtil_SetActorVisible(work, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_BUTTON, 0, FALSE);
    WorldTournamentDownloadUtil_SetActorVisible(work, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_BUTTON, 1, FALSE);
    WorldTournamentDownloadUtil_SetActorVisible(work, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_BUTTON, 2, FALSE);
    WorldTournamentDownloadUtil_LoadModeBG(work, work->mode);
    WorldTournamentDownloadUtil_SetPaletteAnim(work, TRUE);
    WorldTournamentDownloadUtil_InitModeWindows(work, work->mode);
    work->tab = WORLD_TOURNAMENT_DOWNLOAD_TAB_BANNED_POKEMON;
    work->flags |= WORLD_TOURNAMENT_DOWNLOAD_FLAG_REDRAW;
    work->flags |= WORLD_TOURNAMENT_DOWNLOAD_FLAG_TAB;
    work->paletteAnimCount = 0x8000;
    if (work->returnMode == WORLD_TOURNAMENT_DOWNLOAD_MODE_RECEIVED) {
        WorldTournamentDownloadUtil_CountDetails(work, WORLD_TOURNAMENT_DOWNLOAD_SOURCE_RECEIVED,
                                                 work->listPosition[2]);
        WorldTournamentDownloadUtil_PrintDetails(work, WORLD_TOURNAMENT_DOWNLOAD_SOURCE_RECEIVED, work->listPosition[2],
                                                 work->tab);
    } else if (work->returnMode == WORLD_TOURNAMENT_DOWNLOAD_MODE_SELECT) {
        WorldTournamentDownloadUtil_CountDetails(work, WORLD_TOURNAMENT_DOWNLOAD_SOURCE_SAVED, work->slotPosition);
        WorldTournamentDownloadUtil_PrintDetails(work, WORLD_TOURNAMENT_DOWNLOAD_SOURCE_SAVED, work->slotPosition,
                                                 work->tab);
    } else {
        WorldTournamentDownloadUtil_CountDetails(work, WORLD_TOURNAMENT_DOWNLOAD_SOURCE_SAVED, work->slotCursor);
        WorldTournamentDownloadUtil_PrintDetails(work, WORLD_TOURNAMENT_DOWNLOAD_SOURCE_SAVED, work->slotCursor,
                                                 work->tab);
    }
    WorldTournamentDownloadUtil_PrintTitle(work, work->mode, WORLD_TOURNAMENT_DOWNLOAD_TAB_BANNED_POKEMON);
    WorldTournamentDownloadUtil_UpdateArrows(work, WORLD_TOURNAMENT_DOWNLOAD_ARROWS_PAGES, 0,
                                             work->pageCount[work->tab] - 1, work->page[work->tab]);
}

static void WorldTournamentDownload_DetailMain(WorldTournamentDownloadWork *work) {
    if (PrintQueue_IsEmpty(work->printQueue)) {
        if (WorldTournamentDownload_DetailTouch(work) == FALSE) {
            WorldTournamentDownload_DetailKeys(work);
        }
        if (work->flags & WORLD_TOURNAMENT_DOWNLOAD_FLAG_REDRAW) {
            if (work->returnMode == WORLD_TOURNAMENT_DOWNLOAD_MODE_RECEIVED) {
                WorldTournamentDownloadUtil_PrintDetails(work, WORLD_TOURNAMENT_DOWNLOAD_SOURCE_RECEIVED,
                                                         work->listPosition[2], work->tab);
            } else if (work->returnMode == WORLD_TOURNAMENT_DOWNLOAD_MODE_SELECT) {
                WorldTournamentDownloadUtil_PrintDetails(work, WORLD_TOURNAMENT_DOWNLOAD_SOURCE_SAVED,
                                                         work->slotPosition, work->tab);
            } else {
                WorldTournamentDownloadUtil_PrintDetails(work, WORLD_TOURNAMENT_DOWNLOAD_SOURCE_SAVED, work->slotCursor,
                                                         work->tab);
            }
            if (work->flags & WORLD_TOURNAMENT_DOWNLOAD_FLAG_TAB) {
                WorldTournamentDownloadUtil_SetTab(work, work->tab);
                work->flags &= ~WORLD_TOURNAMENT_DOWNLOAD_FLAG_TAB;
            }
            WorldTournamentDownloadUtil_ShowPageButtons(work, work->tab);
            work->flags &= ~WORLD_TOURNAMENT_DOWNLOAD_FLAG_ONE_PAGE;
            if (work->pageCount[work->tab] == 1) {
                work->flags |= WORLD_TOURNAMENT_DOWNLOAD_FLAG_ONE_PAGE;
            }
            work->flags &= ~WORLD_TOURNAMENT_DOWNLOAD_FLAG_REDRAW;
        }
        if (work->flags & WORLD_TOURNAMENT_DOWNLOAD_FLAG_PAGE) {
            WorldTournamentDownloadUtil_PrintTitle(work, work->mode, work->tab);
            work->flags &= ~WORLD_TOURNAMENT_DOWNLOAD_FLAG_PAGE;
        }
    }
}

static BOOL WorldTournamentDownload_DetailTouch(WorldTournamentDownloadWork *work) {
    int button = WORLD_TOURNAMENT_DOWNLOAD_DETAIL_BUTTON_NONE;
    int input = WORLD_TOURNAMENT_DOWNLOAD_DETAIL_TOUCH_INPUT_NONE;
    BOOL result = FALSE;
    int page = work->page[work->tab];
    int touched = WorldTournamentDownloadUtil_GetTouch(work, FALSE, work->mode);
    int held = WorldTournamentDownloadUtil_GetTouch(work, TRUE, work->mode);
    int newPage;

    if (touched == WORLD_TOURNAMENT_DOWNLOAD_DETAIL_TOUCH_BACK) {
        WorldTournamentDownloadUtil_PressButton(work, WORLD_TOURNAMENT_DOWNLOAD_BUTTON_X,
                                                WORLD_TOURNAMENT_DOWNLOAD_BUTTON_STATE_PRESSED);
        button = WORLD_TOURNAMENT_DOWNLOAD_DETAIL_BUTTON_BACK;
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        GCTX_HIDSetUsingTouch(TRUE);
    } else if (touched == WORLD_TOURNAMENT_DOWNLOAD_DETAIL_TOUCH_PREVIOUS_PAGE) {
        if (!(work->flags & WORLD_TOURNAMENT_DOWNLOAD_FLAG_ONE_PAGE) && work->page[work->tab] != 0) {
            work->page[work->tab]--;
            if (work->page[work->tab] <= 0) {
                work->page[work->tab] = 0;
            }
            WorldTournamentDownloadUtil_PressButton(work, WORLD_TOURNAMENT_DOWNLOAD_BUTTON_TAB_DOWN,
                                                    WORLD_TOURNAMENT_DOWNLOAD_BUTTON_STATE_PRESSED);
            button = WORLD_TOURNAMENT_DOWNLOAD_DETAIL_BUTTON_PREVIOUS_PAGE;
            input = WORLD_TOURNAMENT_DOWNLOAD_DETAIL_TOUCH_INPUT_CHANGED;
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            GCTX_HIDSetUsingTouch(TRUE);
        }
    } else if (touched == WORLD_TOURNAMENT_DOWNLOAD_DETAIL_TOUCH_NEXT_PAGE) {
        if (!(work->flags & WORLD_TOURNAMENT_DOWNLOAD_FLAG_ONE_PAGE) &&
            work->page[work->tab] != work->pageCount[work->tab] - 1) {
            work->page[work->tab]++;
            if (work->page[work->tab] >= work->pageCount[work->tab] - 1) {
                work->page[work->tab] = work->pageCount[work->tab] - 1;
            }
            WorldTournamentDownloadUtil_PressButton(work, WORLD_TOURNAMENT_DOWNLOAD_BUTTON_TAB_UP,
                                                    WORLD_TOURNAMENT_DOWNLOAD_BUTTON_STATE_PRESSED);
            button = WORLD_TOURNAMENT_DOWNLOAD_DETAIL_BUTTON_NEXT_PAGE;
            input = WORLD_TOURNAMENT_DOWNLOAD_DETAIL_TOUCH_INPUT_CHANGED;
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            GCTX_HIDSetUsingTouch(TRUE);
        }
    } else if (touched == WORLD_TOURNAMENT_DOWNLOAD_DETAIL_TOUCH_POKEMON_TAB) {
        work->tab = WORLD_TOURNAMENT_DOWNLOAD_TAB_BANNED_POKEMON;
        input = WORLD_TOURNAMENT_DOWNLOAD_DETAIL_TOUCH_INPUT_CHANGED;
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        work->flags |= WORLD_TOURNAMENT_DOWNLOAD_FLAG_TAB;
        GCTX_HIDSetUsingTouch(TRUE);
    } else if (touched == WORLD_TOURNAMENT_DOWNLOAD_DETAIL_TOUCH_ITEMS_TAB) {
        work->tab = WORLD_TOURNAMENT_DOWNLOAD_TAB_BANNED_ITEMS;
        input = WORLD_TOURNAMENT_DOWNLOAD_DETAIL_TOUCH_INPUT_CHANGED;
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        work->flags |= WORLD_TOURNAMENT_DOWNLOAD_FLAG_TAB;
        GCTX_HIDSetUsingTouch(TRUE);
    } else if (touched == WORLD_TOURNAMENT_DOWNLOAD_DETAIL_TOUCH_MOVES_TAB) {
        input = WORLD_TOURNAMENT_DOWNLOAD_DETAIL_TOUCH_INPUT_CHANGED;
        work->tab = WORLD_TOURNAMENT_DOWNLOAD_TAB_BANNED_MOVES;
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        work->flags |= WORLD_TOURNAMENT_DOWNLOAD_FLAG_TAB;
        GCTX_HIDSetUsingTouch(TRUE);
    } else if (held == WORLD_TOURNAMENT_DOWNLOAD_DETAIL_TOUCH_SCROLL_BAR) {
        if (work->pageCount[work->tab] > 1) {
            input = WORLD_TOURNAMENT_DOWNLOAD_DETAIL_TOUCH_INPUT_DRAG;
            GCTX_HIDSetUsingTouch(TRUE);
        }
    }
    if (input == WORLD_TOURNAMENT_DOWNLOAD_DETAIL_TOUCH_INPUT_CHANGED) {
        WorldTournamentDownloadUtil_UpdatePageBar(work, work->tab, work->page[work->tab], FALSE);
        work->flags |= WORLD_TOURNAMENT_DOWNLOAD_FLAG_REDRAW;
        work->flags |= WORLD_TOURNAMENT_DOWNLOAD_FLAG_PAGE;
        WorldTournamentDownloadUtil_UpdateArrows(work, WORLD_TOURNAMENT_DOWNLOAD_ARROWS_PAGES, 0,
                                                 work->pageCount[work->tab] - 1, work->page[work->tab]);
    } else if (input == WORLD_TOURNAMENT_DOWNLOAD_DETAIL_TOUCH_INPUT_DRAG) {
        WorldTournamentDownloadUtil_UpdatePageBar(work, work->tab, 0, TRUE);
        newPage = WorldTournamentDownloadUtil_GetTouchedPage(work, work->tab);
        if (newPage != -1 && newPage != page) {
            work->page[work->tab] = newPage;
            work->flags |= WORLD_TOURNAMENT_DOWNLOAD_FLAG_REDRAW;
            WorldTournamentDownloadUtil_UpdateArrows(work, WORLD_TOURNAMENT_DOWNLOAD_ARROWS_PAGES, 0,
                                                     work->pageCount[work->tab] - 1, work->page[work->tab]);
            GFL_SoundSEPlay(SEQ_SE_SYS_06);
        }
    }
    if (button != WORLD_TOURNAMENT_DOWNLOAD_DETAIL_BUTTON_NONE) {
        result = TRUE;
        if (button == WORLD_TOURNAMENT_DOWNLOAD_DETAIL_BUTTON_BACK) {
            work->seq = WORLD_TOURNAMENT_DOWNLOAD_DETAIL_WAIT_BACK_BUTTON;
            GCTX_HIDSetUsingTouch(result);
        } else if (button == WORLD_TOURNAMENT_DOWNLOAD_DETAIL_BUTTON_PREVIOUS_PAGE) {
            work->seq = WORLD_TOURNAMENT_DOWNLOAD_DETAIL_WAIT_PREVIOUS_BUTTON;
        } else if (button == WORLD_TOURNAMENT_DOWNLOAD_DETAIL_BUTTON_NEXT_PAGE) {
            work->seq = WORLD_TOURNAMENT_DOWNLOAD_DETAIL_WAIT_NEXT_BUTTON;
        }
    }
    return result;
}

static BOOL WorldTournamentDownload_DetailKeys(WorldTournamentDownloadWork *work) {
    int button = WORLD_TOURNAMENT_DOWNLOAD_DETAIL_BUTTON_NONE;
    int input = WORLD_TOURNAMENT_DOWNLOAD_DETAIL_KEY_INPUT_NONE;
    BOOL result = FALSE;

    if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_B) {
        WorldTournamentDownloadUtil_PressButton(work, WORLD_TOURNAMENT_DOWNLOAD_BUTTON_X,
                                                WORLD_TOURNAMENT_DOWNLOAD_BUTTON_STATE_PRESSED);
        button = WORLD_TOURNAMENT_DOWNLOAD_DETAIL_BUTTON_BACK;
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
    } else if (GCTX_HIDGetTypedKeys() & PAD_KEY_LEFT) {
        if (--work->tab < 0) {
            work->tab = WORLD_TOURNAMENT_DOWNLOAD_TAB_BANNED_MOVES;
        }
        input = WORLD_TOURNAMENT_DOWNLOAD_DETAIL_KEY_INPUT_TAB;
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        work->flags |= WORLD_TOURNAMENT_DOWNLOAD_FLAG_TAB;
    } else if (GCTX_HIDGetTypedKeys() & PAD_KEY_RIGHT) {
        if (++work->tab >= WORLD_TOURNAMENT_DOWNLOAD_TABS) {
            work->tab = WORLD_TOURNAMENT_DOWNLOAD_TAB_BANNED_POKEMON;
        }
        input = WORLD_TOURNAMENT_DOWNLOAD_DETAIL_KEY_INPUT_TAB;
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        work->flags |= WORLD_TOURNAMENT_DOWNLOAD_FLAG_TAB;
    } else if (GCTX_HIDGetTypedKeys() & PAD_KEY_UP) {
        if (!(work->flags & WORLD_TOURNAMENT_DOWNLOAD_FLAG_ONE_PAGE) && work->page[work->tab] != 0) {
            work->page[work->tab]--;
            if (work->page[work->tab] <= 0) {
                work->page[work->tab] = 0;
            }
            WorldTournamentDownloadUtil_PressButton(work, WORLD_TOURNAMENT_DOWNLOAD_BUTTON_TAB_DOWN,
                                                    WORLD_TOURNAMENT_DOWNLOAD_BUTTON_STATE_PRESSED);
            button = WORLD_TOURNAMENT_DOWNLOAD_DETAIL_BUTTON_PREVIOUS_PAGE;
            input = WORLD_TOURNAMENT_DOWNLOAD_DETAIL_KEY_INPUT_PAGE;
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
        }
    } else if (GCTX_HIDGetTypedKeys() & PAD_KEY_DOWN) {
        if (!(work->flags & WORLD_TOURNAMENT_DOWNLOAD_FLAG_ONE_PAGE) &&
            work->page[work->tab] != work->pageCount[work->tab] - 1) {
            work->page[work->tab]++;
            if (work->page[work->tab] >= work->pageCount[work->tab] - 1) {
                work->page[work->tab] = work->pageCount[work->tab] - 1;
            }
            WorldTournamentDownloadUtil_PressButton(work, WORLD_TOURNAMENT_DOWNLOAD_BUTTON_TAB_UP,
                                                    WORLD_TOURNAMENT_DOWNLOAD_BUTTON_STATE_PRESSED);
            button = WORLD_TOURNAMENT_DOWNLOAD_DETAIL_BUTTON_NEXT_PAGE;
            input = WORLD_TOURNAMENT_DOWNLOAD_DETAIL_KEY_INPUT_PAGE;
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
        }
    } else if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_R) {
        if (!(work->flags & WORLD_TOURNAMENT_DOWNLOAD_FLAG_ONE_PAGE)) {
            work->page[work->tab] = work->pageCount[work->tab] - 1;
            input = WORLD_TOURNAMENT_DOWNLOAD_DETAIL_KEY_INPUT_JUMP;
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
        }
    } else if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_L) {
        if (!(work->flags & WORLD_TOURNAMENT_DOWNLOAD_FLAG_ONE_PAGE)) {
            work->page[work->tab] = 0;
            input = WORLD_TOURNAMENT_DOWNLOAD_DETAIL_KEY_INPUT_JUMP;
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
        }
    }
    if (input != WORLD_TOURNAMENT_DOWNLOAD_DETAIL_KEY_INPUT_NONE) {
        WorldTournamentDownloadUtil_UpdatePageBar(work, work->tab, work->page[work->tab], FALSE);
        work->flags |= WORLD_TOURNAMENT_DOWNLOAD_FLAG_REDRAW;
        if (input == WORLD_TOURNAMENT_DOWNLOAD_DETAIL_KEY_INPUT_TAB) {
            work->flags |= WORLD_TOURNAMENT_DOWNLOAD_FLAG_PAGE;
        }
        if (input == WORLD_TOURNAMENT_DOWNLOAD_DETAIL_KEY_INPUT_TAB ||
            input == WORLD_TOURNAMENT_DOWNLOAD_DETAIL_KEY_INPUT_JUMP) {
            WorldTournamentDownloadUtil_UpdateArrows(work, WORLD_TOURNAMENT_DOWNLOAD_ARROWS_PAGES, 0,
                                                     work->pageCount[work->tab] - 1, work->page[work->tab]);
        }
    }
    if (button != WORLD_TOURNAMENT_DOWNLOAD_DETAIL_BUTTON_NONE) {
        result = TRUE;
        if (button == WORLD_TOURNAMENT_DOWNLOAD_DETAIL_BUTTON_BACK) {
            work->seq = WORLD_TOURNAMENT_DOWNLOAD_DETAIL_WAIT_BACK_BUTTON;
            GCTX_HIDSetUsingTouch(FALSE);
        } else if (button == WORLD_TOURNAMENT_DOWNLOAD_DETAIL_BUTTON_PREVIOUS_PAGE) {
            work->seq = WORLD_TOURNAMENT_DOWNLOAD_DETAIL_WAIT_PREVIOUS_BUTTON;
        } else if (button == WORLD_TOURNAMENT_DOWNLOAD_DETAIL_BUTTON_NEXT_PAGE) {
            work->seq = WORLD_TOURNAMENT_DOWNLOAD_DETAIL_WAIT_NEXT_BUTTON;
        }
    }
    return result;
}

static void WorldTournamentDownload_Detail(WorldTournamentDownloadWork *work) {
    int i;

    switch (work->seq) {
    case WORLD_TOURNAMENT_DOWNLOAD_DETAIL_INIT:
        work->seq = WORLD_TOURNAMENT_DOWNLOAD_DETAIL_INPUT;
    case WORLD_TOURNAMENT_DOWNLOAD_DETAIL_INPUT:
        WorldTournamentDownload_DetailMain(work);
        break;
    case WORLD_TOURNAMENT_DOWNLOAD_DETAIL_WAIT_BACK_BUTTON:
        if (WorldTournamentDownloadUtil_IsButtonDone(work, 0) == TRUE) {
            if (work->returnMode == -1) {
                work->seq = WORLD_TOURNAMENT_DOWNLOAD_SEQUENCE_END;
            } else {
                work->seq = WORLD_TOURNAMENT_DOWNLOAD_DETAIL_RETURN;
                for (i = 0; i < 3; i++) {
                    WorldTournamentDownloadUtil_SetActorVisible(work, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_OBJ, i + 3,
                                                                FALSE);
                }
                WorldTournamentDownloadUtil_SetActorVisible(work, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_BUTTON, 5, FALSE);
                WorldTournamentDownloadUtil_SetActorVisible(work, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_BUTTON, 4, FALSE);
            }
        }
        break;
    case WORLD_TOURNAMENT_DOWNLOAD_DETAIL_WAIT_PREVIOUS_BUTTON:
        if (WorldTournamentDownloadUtil_IsButtonDone(work, 1) == TRUE) {
            work->seq = WORLD_TOURNAMENT_DOWNLOAD_DETAIL_INPUT;
            WorldTournamentDownloadUtil_UpdateArrows(work, WORLD_TOURNAMENT_DOWNLOAD_ARROWS_PAGES, 0,
                                                     work->pageCount[work->tab] - 1, work->page[work->tab]);
        }
        break;
    case WORLD_TOURNAMENT_DOWNLOAD_DETAIL_WAIT_NEXT_BUTTON:
        if (WorldTournamentDownloadUtil_IsButtonDone(work, 1) == TRUE) {
            work->seq = WORLD_TOURNAMENT_DOWNLOAD_DETAIL_INPUT;
            WorldTournamentDownloadUtil_UpdateArrows(work, WORLD_TOURNAMENT_DOWNLOAD_ARROWS_PAGES, 0,
                                                     work->pageCount[work->tab] - 1, work->page[work->tab]);
        }
        break;
    case WORLD_TOURNAMENT_DOWNLOAD_DETAIL_RETURN:
        WorldTournamentDownloadUtil_UpdateCursorMode(work, FALSE, FALSE, FALSE);
        WorldTournamentDownload_ExitDetail(work);
        work->seq = 0;
        work->mode = work->returnMode;
        work->returnMode = -1;
        WorldTournamentDownload_InitMode(work);
        break;
    case WORLD_TOURNAMENT_DOWNLOAD_SEQUENCE_END:
        break;
    }
    WorldTournamentDownloadUtil_AnimatePalette(work);
}

static void WorldTournamentDownload_ExitDetail(WorldTournamentDownloadWork *work) {
    int i;

    WorldTournamentDownloadUtil_SetPaletteAnim(work, FALSE);
    for (i = 0; i < 3; i++) {
        WorldTournamentDownloadUtil_SetActorVisible(work, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_OBJ, i + 3, FALSE);
    }
    WorldTournamentDownloadUtil_ExitModeWindows(work, work->mode);
    GFL_BGSystemClearBG(2);
    WorldTournamentDownloadUtil_SetActorVisible(work, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_BUTTON, 0, TRUE);
    WorldTournamentDownloadUtil_SetActorVisible(work, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_BUTTON, 1, TRUE);
    WorldTournamentDownloadUtil_SetActorVisible(work, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_BUTTON, 5, FALSE);
    WorldTournamentDownloadUtil_SetActorVisible(work, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_BUTTON, 4, FALSE);
}

static void WorldTournamentDownload_InitReceived(WorldTournamentDownloadWork *work) {
    work->listCount = work->receivedCount;
    work->listPosition[0] = work->listPosition[2];
    work->listCursor[0] = work->listCursor[2];
    work->listScroll[0] = work->listScroll[2];
    GFL_BGSystemSetBGEnabled(2, FALSE);
    work->flags &= ~WORLD_TOURNAMENT_DOWNLOAD_FLAG_LIST_PRINTED;
    WorldTournamentDownloadUtil_InitList(work, work->mode);
    if (FrameList_Draw(work->list) == FALSE) {
        work->flags |= WORLD_TOURNAMENT_DOWNLOAD_FLAG_LIST_PRINTED;
    }
    FrameList_SetShownRows(work->list, 7);
    WorldTournamentDownloadUtil_SetActorVisible(work, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_OBJ, 2, TRUE);
    WorldTournamentDownloadUtil_SetCursorKeys(work, FALSE);
    if (work->listCount <= 6) {
        WorldTournamentDownloadUtil_SetActorVisible(work, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_OBJ, 0, FALSE);
    } else {
        WorldTournamentDownloadUtil_SetActorVisible(work, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_OBJ, 0, TRUE);
        WorldTournamentDownloadUtil_ClampScrollBar(work);
    }
    WorldTournamentDownloadUtil_SetActorVisible(work, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_BUTTON, 0, TRUE);
    WorldTournamentDownloadUtil_SetActorVisible(work, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_BUTTON, 1, TRUE);
    WorldTournamentDownloadUtil_UpdateArrows(work, WORLD_TOURNAMENT_DOWNLOAD_ARROWS_LIST, 0, work->listCount - 1,
                                             work->listPosition[0]);
    WorldTournamentDownloadUtil_MoveCursor(work, WORLD_TOURNAMENT_DOWNLOAD_CURSOR_LIST, work->listCursor[0]);
    WorldTournamentDownloadUtil_PrintTitle(work, work->mode, WORLD_TOURNAMENT_DOWNLOAD_TAB_BANNED_POKEMON);
    WorldTournamentDownloadUtil_SetActorVisible(work, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_BUTTON, 2, FALSE);
    WorldTournamentDownloadUtil_UpdateCursorMode(work, FALSE, FALSE, FALSE);
    WorldTournamentDownloadUtil_PrintSlotInfo(work, WORLD_TOURNAMENT_DOWNLOAD_SOURCE_RECEIVED, work->listPosition[0]);
    work->seq = WORLD_TOURNAMENT_DOWNLOAD_RECEIVED_WAIT_LIST;
    work->sequenceAfterList = WORLD_TOURNAMENT_DOWNLOAD_RECEIVED_INPUT;
    if (!(work->flags & WORLD_TOURNAMENT_DOWNLOAD_FLAG_RECEIVED_SHOWN)) {
        WorldTournamentDownloadUtil_PrintMessage(work, WORLD_TOURNAMENT_DOWNLOAD_WINDOW_MESSAGE,
                                                 WORLD_TOURNAMENT_DOWNLOAD_MESSAGE_RECEIVED_INTRO, TRUE);
        WorldTournamentDownloadUtil_DimScreen(work, TRUE);
        WorldTournamentDownloadUtil_PauseActors(work, TRUE);
        work->sequenceAfterList = WORLD_TOURNAMENT_DOWNLOAD_RECEIVED_WAIT_INTRO;
        work->flags |= WORLD_TOURNAMENT_DOWNLOAD_FLAG_RECEIVED_SHOWN;
    }
    WorldTournamentDownloadUtil_SetActorVisible(work, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_OBJ, 2, FALSE);
    if (work->flags & WORLD_TOURNAMENT_DOWNLOAD_FLAG_LIST_PRINTED) {
        work->seq = work->sequenceAfterList;
        GFL_BGSystemSetBGEnabled(2, TRUE);
        if (GCTX_HIDIsUsingTouch() == FALSE) {
            WorldTournamentDownloadUtil_SetActorVisible(work, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_OBJ, 2, TRUE);
            WorldTournamentDownloadUtil_MoveCursor(work, WORLD_TOURNAMENT_DOWNLOAD_CURSOR_LIST, work->listCursor[0]);
        }
    }
}

static void WorldTournamentDownload_ReceivedMain(WorldTournamentDownloadWork *work) {
    BOOL handled = FALSE;
    int result;

    if (PrintQueue_IsEmpty(work->printQueue)) {
        if (GCTX_HIDIsUsingTouch() == TRUE && GCTX_HIDGetPressedKeys()) {
            WorldTournamentDownloadUtil_UpdateCursorMode(work, FALSE, FALSE, TRUE);
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
        }
        result = WorldTournamentDownloadUtil_ListResult(work, WorldTournamentDownloadUtil_UpdateList(work));
        if (result != WORLD_TOURNAMENT_DOWNLOAD_LIST_NONE) {
            handled = TRUE;
            if (result != WORLD_TOURNAMENT_DOWNLOAD_LIST_DECIDED) {
                WorldTournamentDownloadUtil_UpdateCursorMode(work, FALSE, FALSE, FALSE);
            }
        }
        if (result == WORLD_TOURNAMENT_DOWNLOAD_LIST_DECIDED) {
            handled = TRUE;
            WorldTournamentDownloadUtil_SetCursorKeys(work, TRUE);
            work->seq = WORLD_TOURNAMENT_DOWNLOAD_RECEIVED_WAIT_PRINT;
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        } else if (result == WORLD_TOURNAMENT_DOWNLOAD_LIST_ARROW) {
            work->seq = WORLD_TOURNAMENT_DOWNLOAD_RECEIVED_WAIT_ARROW;
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            handled = TRUE;
        }
        if (handled == FALSE && WorldTournamentDownload_ReceivedTouch(work) == FALSE) {
            WorldTournamentDownload_ReceivedKeys(work);
        }
        if (work->objFlags & WORLD_TOURNAMENT_DOWNLOAD_OBJ_FLAG_LIST_MOVED) {
            WorldTournamentDownloadUtil_PrintSlotInfo(work, WORLD_TOURNAMENT_DOWNLOAD_SOURCE_RECEIVED,
                                                      work->listPosition[0]);
            WorldTournamentDownloadUtil_MoveCursor(work, WORLD_TOURNAMENT_DOWNLOAD_CURSOR_LIST, work->listCursor[0]);
            WorldTournamentDownloadUtil_UpdateArrows(work, WORLD_TOURNAMENT_DOWNLOAD_ARROWS_LIST, 0,
                                                     work->listCount - 1, work->listPosition[0]);
            work->objFlags &= ~WORLD_TOURNAMENT_DOWNLOAD_OBJ_FLAG_LIST_MOVED;
        }
        WorldTournamentDownloadUtil_ClampScrollBar(work);
    }
}

static BOOL WorldTournamentDownload_ReceivedTouch(WorldTournamentDownloadWork *work) {
    BOOL pressed = FALSE;
    BOOL result = FALSE;

    if (WorldTournamentDownloadUtil_GetTouch(work, FALSE, work->mode) == 1) {
        WorldTournamentDownloadUtil_PressButton(work, WORLD_TOURNAMENT_DOWNLOAD_BUTTON_X,
                                                WORLD_TOURNAMENT_DOWNLOAD_BUTTON_STATE_PRESSED);
        pressed = TRUE;
        GCTX_HIDSetUsingTouch(TRUE);
    }
    if (pressed) {
        work->seq = WORLD_TOURNAMENT_DOWNLOAD_RECEIVED_WAIT_CLOSE_BUTTON;
        result = TRUE;
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        WorldTournamentDownloadUtil_UpdateCursorMode(work, FALSE, TRUE, FALSE);
    }
    return result;
}

static BOOL WorldTournamentDownload_ReceivedKeys(WorldTournamentDownloadWork *work) {
    int button = 0;
    BOOL result = FALSE;

    if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_B) {
        WorldTournamentDownloadUtil_PressButton(work, WORLD_TOURNAMENT_DOWNLOAD_BUTTON_X,
                                                WORLD_TOURNAMENT_DOWNLOAD_BUTTON_STATE_PRESSED);
        button = 1;
    }
    if (button != 0) {
        result = TRUE;
        WorldTournamentDownloadUtil_UpdateCursorMode(work, TRUE, FALSE, FALSE);
        if (button == 1) {
            work->seq = WORLD_TOURNAMENT_DOWNLOAD_RECEIVED_WAIT_CLOSE_BUTTON;
            GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        } else {
            work->seq = WORLD_TOURNAMENT_DOWNLOAD_RECEIVED_WAIT_ARROW;
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
        }
    }
    return result;
}

static void WorldTournamentDownload_Received(WorldTournamentDownloadWork *work) {
    int result;

    switch (work->seq) {
    case WORLD_TOURNAMENT_DOWNLOAD_RECEIVED_INIT:
        work->seq = WORLD_TOURNAMENT_DOWNLOAD_RECEIVED_INPUT;
    case WORLD_TOURNAMENT_DOWNLOAD_RECEIVED_WAIT_LIST:
        if (!(work->flags & WORLD_TOURNAMENT_DOWNLOAD_FLAG_LIST_PRINTED)) {
            if (FrameList_Draw(work->list) == FALSE) {
                work->flags |= WORLD_TOURNAMENT_DOWNLOAD_FLAG_LIST_PRINTED;
                work->seq = work->sequenceAfterList;
                GFL_BGSystemSetBGEnabled(2, TRUE);
                if (GCTX_HIDIsUsingTouch() == FALSE) {
                    WorldTournamentDownloadUtil_SetActorVisible(work, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_OBJ, 2, TRUE);
                    WorldTournamentDownloadUtil_MoveCursor(work, WORLD_TOURNAMENT_DOWNLOAD_CURSOR_LIST,
                                                           work->listCursor[0]);
                }
            }
        } else {
            work->seq = work->sequenceAfterList;
        }
        break;
    case WORLD_TOURNAMENT_DOWNLOAD_RECEIVED_WAIT_INTRO:
        if (WorldTournamentDownloadUtil_UpdateMessage(work) == FALSE) {
            WorldTournamentDownloadUtil_ClearMessage(work, TRUE);
            WorldTournamentDownloadUtil_DimScreen(work, FALSE);
            WorldTournamentDownloadUtil_PauseActors(work, FALSE);
            WorldTournamentDownloadUtil_PrintTitle(work, work->mode, WORLD_TOURNAMENT_DOWNLOAD_TAB_BANNED_POKEMON);
            work->seq = WORLD_TOURNAMENT_DOWNLOAD_RECEIVED_INPUT;
            WorldTournamentDownloadUtil_UpdateCursorMode(work, FALSE, FALSE, FALSE);
        }
        break;
    case WORLD_TOURNAMENT_DOWNLOAD_RECEIVED_INPUT:
        WorldTournamentDownload_ReceivedMain(work);
        break;
    case WORLD_TOURNAMENT_DOWNLOAD_RECEIVED_WAIT_CLOSE_BUTTON:
        if (WorldTournamentDownloadUtil_IsButtonDone(work, 0) == TRUE) {
            WorldTournamentDownloadUtil_PrintMessage(work, 7, WORLD_TOURNAMENT_DOWNLOAD_MESSAGE_LEAVE_RECEIVED, FALSE);
            WorldTournamentDownloadUtil_InitTaskMenu(work, WORLD_TOURNAMENT_DOWNLOAD_MENU_YES_NUMBER);
            WorldTournamentDownloadUtil_DimScreen(work, TRUE);
            WorldTournamentDownloadUtil_PauseActors(work, TRUE);
            work->seq = WORLD_TOURNAMENT_DOWNLOAD_RECEIVED_WAIT_CLOSE_MENU;
        }
        break;
    case WORLD_TOURNAMENT_DOWNLOAD_RECEIVED_WAIT_CLOSE_MENU:
        result = WorldTournamentDownloadUtil_UpdateTaskMenu(work);
        if (result != WORLD_TOURNAMENT_DOWNLOAD_MENU_PENDING) {
            WorldTournamentDownloadUtil_FreeTaskMenu(work);
            WorldTournamentDownloadUtil_DimScreen(work, FALSE);
            WorldTournamentDownloadUtil_PauseActors(work, FALSE);
            if (result == 0) {
                work->seq = WORLD_TOURNAMENT_DOWNLOAD_SEQUENCE_END;
            } else {
                WorldTournamentDownloadUtil_ClearMessage(work, TRUE);
                work->seq = WORLD_TOURNAMENT_DOWNLOAD_RECEIVED_INPUT;
                WorldTournamentDownloadUtil_PrintTitle(work, work->mode, WORLD_TOURNAMENT_DOWNLOAD_TAB_BANNED_POKEMON);
                WorldTournamentDownloadUtil_SetCursorKeys(work, FALSE);
                work->objFlags &= ~WORLD_TOURNAMENT_DOWNLOAD_OBJ_FLAG_RESULT;
                WorldTournamentDownloadUtil_UpdateCursorMode(work, FALSE, FALSE, FALSE);
            }
        }
        break;
    case WORLD_TOURNAMENT_DOWNLOAD_RECEIVED_WAIT_ARROW:
        if (WorldTournamentDownloadUtil_UpdateList(work) == FRAMELIST_NONE &&
            WorldTournamentDownloadUtil_IsButtonDone(work, 1) == TRUE) {
            WorldTournamentDownloadUtil_UpdateArrows(work, WORLD_TOURNAMENT_DOWNLOAD_ARROWS_LIST, 0,
                                                     work->listCount - 1, work->listPosition[0]);
            work->seq = WORLD_TOURNAMENT_DOWNLOAD_RECEIVED_INPUT;
        }
        break;
    case WORLD_TOURNAMENT_DOWNLOAD_RECEIVED_WAIT_PRINT:
        if (PrintQueue_IsEmpty(work->printQueue) == TRUE) {
            WorldTournamentDownloadUtil_UpdateCursorMode(work, FALSE, FALSE, TRUE);
            work->seq = WORLD_TOURNAMENT_DOWNLOAD_RECEIVED_OPEN_ACTION_MENU;
        }
        break;
    case WORLD_TOURNAMENT_DOWNLOAD_RECEIVED_OPEN_ACTION_MENU:
        if (WorldTournamentDownloadUtil_IsActorAnimating(work, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_OBJ, 2) == FALSE) {
            WorldTournamentDownloadUtil_PrintMessage(work, 7, WORLD_TOURNAMENT_DOWNLOAD_MESSAGE_ACTIONS_PROMPT, FALSE);
            WorldTournamentDownloadUtil_InitTaskMenu(work, WORLD_TOURNAMENT_DOWNLOAD_MENU_RECEIVED);
            WorldTournamentDownloadUtil_DimScreen(work, TRUE);
            WorldTournamentDownloadUtil_PauseActors(work, TRUE);
            work->seq = WORLD_TOURNAMENT_DOWNLOAD_RECEIVED_WAIT_ACTION_MENU;
        }
        break;
    case WORLD_TOURNAMENT_DOWNLOAD_RECEIVED_WAIT_ACTION_MENU:
        result = WorldTournamentDownloadUtil_UpdateTaskMenu(work);
        if (result != WORLD_TOURNAMENT_DOWNLOAD_MENU_PENDING) {
            WorldTournamentDownloadUtil_FreeTaskMenu(work);
            if (result == 0) {
                if (WorldTournamentDownloadSave_IsSaved(work, work->listPosition[0]) == TRUE) {
                    WorldTournamentDownloadUtil_ClearMessage(work, TRUE);
                    WorldTournamentDownloadUtil_PrintTitle(work, work->mode,
                                                           WORLD_TOURNAMENT_DOWNLOAD_TAB_BANNED_POKEMON);
                    work->seq = WORLD_TOURNAMENT_DOWNLOAD_RECEIVED_SHOW_ALREADY_SAVED;
                } else if (WorldTournamentDownloadSave_FindFreeSlot(work) == -1) {
                    WorldTournamentDownloadUtil_DimScreen(work, FALSE);
                    WorldTournamentDownloadUtil_PauseActors(work, FALSE);
                    work->seq = WORLD_TOURNAMENT_DOWNLOAD_RECEIVED_OPEN_SAVE_SLOTS;
                    WorldTournamentDownloadUtil_UpdateCursorMode(work, FALSE, FALSE, FALSE);
                    WorldTournamentDownloadUtil_SetActorVisible(work, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_OBJ, 2, FALSE);
                    WorldTournamentDownloadUtil_SetActorVisible(work, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_OBJ, 0, FALSE);
                    work->slotCursor = 0;
                } else {
                    WorldTournamentDownloadUtil_PauseActors(work, FALSE);
                    work->seq = WORLD_TOURNAMENT_DOWNLOAD_RECEIVED_OPEN_SAVE_SLOTS;
                    WorldTournamentDownloadUtil_SetActorVisible(work, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_OBJ, 2, FALSE);
                    WorldTournamentDownloadUtil_SetActorVisible(work, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_OBJ, 0, FALSE);
                    work->flags |= WORLD_TOURNAMENT_DOWNLOAD_FLAG_SAVE_TO_FREE_SLOT;
                }
            } else if (result == 1) {
                WorldTournamentDownloadUtil_DimScreen(work, FALSE);
                WorldTournamentDownloadUtil_PauseActors(work, FALSE);
                work->seq = WORLD_TOURNAMENT_DOWNLOAD_RECEIVED_OPEN_DETAILS;
                WorldTournamentDownloadUtil_SetActorVisible(work, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_OBJ, 2, FALSE);
            } else {
                WorldTournamentDownloadUtil_DimScreen(work, FALSE);
                WorldTournamentDownloadUtil_PauseActors(work, FALSE);
                WorldTournamentDownloadUtil_ClearMessage(work, TRUE);
                work->seq = WORLD_TOURNAMENT_DOWNLOAD_RECEIVED_INPUT;
                WorldTournamentDownloadUtil_PrintTitle(work, work->mode, WORLD_TOURNAMENT_DOWNLOAD_TAB_BANNED_POKEMON);
                WorldTournamentDownloadUtil_SetCursorKeys(work, FALSE);
                WorldTournamentDownloadUtil_UpdateCursorMode(work, FALSE, FALSE, FALSE);
            }
        }
        break;
    case WORLD_TOURNAMENT_DOWNLOAD_RECEIVED_SHOW_ALREADY_SAVED:
        if (WorldTournamentDownloadUtil_IsActorAnimating(work, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_OBJ, 2) == FALSE) {
            WorldTournamentDownloadUtil_PrintMessage(work, WORLD_TOURNAMENT_DOWNLOAD_WINDOW_MESSAGE,
                                                     WORLD_TOURNAMENT_DOWNLOAD_MESSAGE_ALREADY_SAVED, TRUE);
            WorldTournamentDownloadUtil_DimScreen(work, TRUE);
            WorldTournamentDownloadUtil_PauseActors(work, TRUE);
            work->seq = WORLD_TOURNAMENT_DOWNLOAD_RECEIVED_WAIT_ALREADY_SAVED;
        }
        break;
    case WORLD_TOURNAMENT_DOWNLOAD_RECEIVED_WAIT_ALREADY_SAVED:
        if (WorldTournamentDownloadUtil_UpdateMessage(work) == FALSE) {
            WorldTournamentDownloadUtil_ClearMessage(work, TRUE);
            WorldTournamentDownloadUtil_DimScreen(work, FALSE);
            WorldTournamentDownloadUtil_PauseActors(work, FALSE);
            WorldTournamentDownloadUtil_PrintTitle(work, work->mode, WORLD_TOURNAMENT_DOWNLOAD_TAB_BANNED_POKEMON);
            work->seq = WORLD_TOURNAMENT_DOWNLOAD_RECEIVED_INPUT;
            WorldTournamentDownloadUtil_UpdateCursorMode(work, FALSE, FALSE, FALSE);
        }
        break;
    case WORLD_TOURNAMENT_DOWNLOAD_RECEIVED_OPEN_DETAILS:
        WorldTournamentDownloadUtil_ClearMessage(work, FALSE);
        work->returnMode = work->mode;
        WorldTournamentDownload_ExitReceived(work);
        work->seq = WORLD_TOURNAMENT_DOWNLOAD_DETAIL_INIT;
        work->mode = WORLD_TOURNAMENT_DOWNLOAD_MODE_DETAIL;
        WorldTournamentDownload_InitMode(work);
        break;
    case WORLD_TOURNAMENT_DOWNLOAD_RECEIVED_OPEN_SAVE_SLOTS:
        WorldTournamentDownloadUtil_ClearMessage(work, TRUE);
        work->returnMode = work->mode;
        WorldTournamentDownload_ExitReceived(work);
        work->seq = WORLD_TOURNAMENT_DOWNLOAD_SAVED_INIT;
        work->mode = WORLD_TOURNAMENT_DOWNLOAD_MODE_SAVED;
        WorldTournamentDownload_InitMode(work);
        break;
    case WORLD_TOURNAMENT_DOWNLOAD_SEQUENCE_END:
        break;
    }
}

static void WorldTournamentDownload_ExitReceived(WorldTournamentDownloadWork *work) {
    WorldTournamentDownloadUtil_FreeList(work);
    GFL_BGSystemClearBG(2);
    work->listPosition[2] = work->listPosition[0];
    work->listCursor[2] = work->listCursor[0];
    work->listScroll[2] = work->listScroll[0];
}

static void WorldTournamentDownload_InitSaved(WorldTournamentDownloadWork *work) {
    int i;

    GFL_BGSystemMoveBG(2, BG_MOVE_SET_Y, 0);
    work->listCount = work->lastSlot + 1;
    work->flags &= ~WORLD_TOURNAMENT_DOWNLOAD_FLAG_NO_SAVED;
    if (work->listCount == 0) {
        work->flags |= WORLD_TOURNAMENT_DOWNLOAD_FLAG_NO_SAVED;
    }
    WorldTournamentDownloadUtil_SetActorVisible(work, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_OBJ, 0, FALSE);
    WorldTournamentDownloadUtil_SetActorVisible(work, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_BUTTON, 2, FALSE);
    WorldTournamentDownloadUtil_SetActorVisible(work, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_BUTTON, 0, FALSE);
    WorldTournamentDownloadUtil_SetActorVisible(work, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_BUTTON, 1, FALSE);
    WorldTournamentDownloadUtil_InitModeWindows(work, work->mode);
    for (i = 0; i < work->listCount; i++) {
        if (work->saveFlags & (1 << (i + WORLD_TOURNAMENT_DOWNLOAD_SAVE_FLAG_SLOT_SHIFT))) {
            WorldTournamentDownloadUtil_PrintSlotName(work, WORLD_TOURNAMENT_DOWNLOAD_SOURCE_SAVED, i);
            WorldTournamentDownloadUtil_SetActorVisible(work, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_OBJ, i + 6, TRUE);
        }
    }
    if (!(work->flags & WORLD_TOURNAMENT_DOWNLOAD_FLAG_NO_SAVED)) {
        WorldTournamentDownloadUtil_SetActorVisible(work, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_OBJ, 2, TRUE);
        WorldTournamentDownloadUtil_MoveCursor(work, WORLD_TOURNAMENT_DOWNLOAD_CURSOR_SLOTS, work->slotCursor);
        if (!(work->flags & WORLD_TOURNAMENT_DOWNLOAD_FLAG_SAVE_TO_FREE_SLOT)) {
            WorldTournamentDownloadUtil_PrintSlotInfo(work, WORLD_TOURNAMENT_DOWNLOAD_SOURCE_SAVED, work->slotCursor);
        }
    }
    WorldTournamentDownloadUtil_UpdateCursorMode(work, FALSE, FALSE, FALSE);
    work->seq = WORLD_TOURNAMENT_DOWNLOAD_SAVED_INPUT;
    if (!(work->flags & WORLD_TOURNAMENT_DOWNLOAD_FLAG_RESUMING_SAVED)) {
        if (!(work->flags & WORLD_TOURNAMENT_DOWNLOAD_FLAG_SAVE_TO_FREE_SLOT)) {
            WorldTournamentDownloadUtil_PrintMessage(work, WORLD_TOURNAMENT_DOWNLOAD_WINDOW_MESSAGE,
                                                     WORLD_TOURNAMENT_DOWNLOAD_MESSAGE_SLOTS_FULL, TRUE);
            WorldTournamentDownloadUtil_DimScreenUpload(work, TRUE);
            WorldTournamentDownloadUtil_PauseActors(work, TRUE);
            work->seq = WORLD_TOURNAMENT_DOWNLOAD_SAVED_WAIT_INTRO;
        } else {
            WorldTournamentDownloadUtil_PrintMessage(work, WORLD_TOURNAMENT_DOWNLOAD_WINDOW_MESSAGE,
                                                     WORLD_TOURNAMENT_DOWNLOAD_MESSAGE_SAVING, FALSE);
            WorldTournamentDownloadUtil_PauseActors(work, TRUE);
            work->seq = WORLD_TOURNAMENT_DOWNLOAD_SAVED_START_FREE_SAVE;
            WorldTournamentDownloadUtil_SetActorVisible(work, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_OBJ, 2, FALSE);
        }
    }
    WorldTournamentDownloadUtil_PrintTitle(work, work->mode, WORLD_TOURNAMENT_DOWNLOAD_TAB_BANNED_POKEMON);
    work->flags &= ~WORLD_TOURNAMENT_DOWNLOAD_FLAG_RESUMING_SAVED;
}

static void WorldTournamentDownload_SavedMain(WorldTournamentDownloadWork *work) {
    if (PrintQueue_IsEmpty(work->printQueue)) {
        if (WorldTournamentDownload_SavedTouch(work) == FALSE) {
            WorldTournamentDownload_SavedKeys(work);
        }
        if (work->flags & WORLD_TOURNAMENT_DOWNLOAD_FLAG_SAVED_MOVED) {
            WorldTournamentDownloadUtil_MoveCursor(work, WORLD_TOURNAMENT_DOWNLOAD_CURSOR_SLOTS, work->slotCursor);
            WorldTournamentDownloadUtil_PrintSlotInfo(work, WORLD_TOURNAMENT_DOWNLOAD_SOURCE_SAVED, work->slotCursor);
            work->flags &= ~WORLD_TOURNAMENT_DOWNLOAD_FLAG_SAVED_MOVED;
        }
    }
}

static BOOL WorldTournamentDownload_SavedTouch(WorldTournamentDownloadWork *work) {
    int touched;
    s16 slot;
    u16 input = 0;
    BOOL moved = FALSE;
    BOOL result = FALSE;

    touched = WorldTournamentDownloadUtil_GetTouch(work, FALSE, work->mode);
    switch (touched) {
    case 3:
    case 4:
    case 5:
        slot = touched - 3;
        if (work->saveFlags & (1 << (slot + WORLD_TOURNAMENT_DOWNLOAD_SAVE_FLAG_SLOT_SHIFT))) {
            work->slotCursor = slot;
            moved = TRUE;
            GCTX_HIDSetUsingTouch(TRUE);
        }
        break;
    }
    if (moved == FALSE && touched == 0) {
        WorldTournamentDownloadUtil_PressButton(work, WORLD_TOURNAMENT_DOWNLOAD_BUTTON_X,
                                                WORLD_TOURNAMENT_DOWNLOAD_BUTTON_STATE_PRESSED);
        input = WORLD_TOURNAMENT_DOWNLOAD_INPUT_TOUCH;
        GCTX_HIDSetUsingTouch(TRUE);
    }
    if (moved == TRUE) {
        work->flags |= WORLD_TOURNAMENT_DOWNLOAD_FLAG_SAVED_MOVED;
        WorldTournamentDownloadUtil_SetCursorKeys(work, TRUE);
        work->seq = WORLD_TOURNAMENT_DOWNLOAD_SAVED_WAIT_PRINT;
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        GCTX_HIDSetUsingTouch(TRUE);
    }
    if (input != 0) {
        result = TRUE;
        work->seq = WORLD_TOURNAMENT_DOWNLOAD_SAVED_WAIT_CLOSE_BUTTON;
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        WorldTournamentDownloadUtil_UpdateCursorMode(work, FALSE, TRUE, FALSE);
    }
    return result;
}

static BOOL WorldTournamentDownload_SavedKeys(WorldTournamentDownloadWork *work) {
    int input = 0;
    BOOL moved = FALSE;
    BOOL done = FALSE;
    BOOL result = FALSE;
    int pos;

    if (GCTX_HIDIsUsingTouch() == TRUE) {
        if (GCTX_HIDGetPressedKeys()) {
            WorldTournamentDownloadUtil_UpdateCursorMode(work, TRUE, input, input);
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
        }
        done = TRUE;
    }
    if (done == FALSE) {
        if (GCTX_HIDGetTypedKeys() & PAD_KEY_UP) {
            pos = WorldTournamentDownloadSave_NextSlot(work, FALSE, work->slotCursor);
            if (pos != work->slotCursor) {
                moved = TRUE;
                GFL_SoundSEPlay(SEQ_SE_SELECT1);
            }
            work->slotCursor = pos;
        } else if (GCTX_HIDGetTypedKeys() & PAD_KEY_DOWN) {
            pos = WorldTournamentDownloadSave_NextSlot(work, TRUE, work->slotCursor);
            if (pos != work->slotCursor) {
                moved = TRUE;
                GFL_SoundSEPlay(SEQ_SE_SELECT1);
            }
            work->slotCursor = pos;
        } else if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_A) {
            WorldTournamentDownloadUtil_SetCursorKeys(work, TRUE);
            work->seq = WORLD_TOURNAMENT_DOWNLOAD_SAVED_WAIT_PRINT;
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            GCTX_HIDSetUsingTouch(FALSE);
        } else if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_B) {
            WorldTournamentDownloadUtil_PressButton(work, WORLD_TOURNAMENT_DOWNLOAD_BUTTON_X,
                                                    WORLD_TOURNAMENT_DOWNLOAD_BUTTON_STATE_PRESSED);
            input = WORLD_TOURNAMENT_DOWNLOAD_INPUT_KEY;
        }
    }
    if (moved == TRUE) {
        work->flags |= WORLD_TOURNAMENT_DOWNLOAD_FLAG_SAVED_MOVED;
        WorldTournamentDownloadUtil_UpdateCursorMode(work, TRUE, FALSE, FALSE);
    }
    if (input == WORLD_TOURNAMENT_DOWNLOAD_INPUT_KEY) {
        result = TRUE;
        work->seq = WORLD_TOURNAMENT_DOWNLOAD_SAVED_WAIT_CLOSE_BUTTON;
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        WorldTournamentDownloadUtil_UpdateCursorMode(work, TRUE, FALSE, FALSE);
    }
    return result;
}

static void WorldTournamentDownload_Saved(WorldTournamentDownloadWork *work) {
    int result;
    int i;

    switch (work->seq) {
    case WORLD_TOURNAMENT_DOWNLOAD_SAVED_INIT:
        work->seq = WORLD_TOURNAMENT_DOWNLOAD_SAVED_INPUT;
    case WORLD_TOURNAMENT_DOWNLOAD_SAVED_WAIT_INTRO:
        if (WorldTournamentDownloadUtil_UpdateMessage(work) == FALSE) {
            WorldTournamentDownloadUtil_ClearMessage(work, TRUE);
            WorldTournamentDownloadUtil_DimScreen(work, FALSE);
            WorldTournamentDownloadUtil_PauseActors(work, FALSE);
            WorldTournamentDownloadUtil_PrintTitle(work, work->mode, WORLD_TOURNAMENT_DOWNLOAD_TAB_BANNED_POKEMON);
            work->seq = WORLD_TOURNAMENT_DOWNLOAD_SAVED_INPUT;
            WorldTournamentDownloadUtil_UpdateCursorMode(work, FALSE, FALSE, FALSE);
        }
        break;
    case WORLD_TOURNAMENT_DOWNLOAD_SAVED_INPUT:
        WorldTournamentDownload_SavedMain(work);
        break;
    case WORLD_TOURNAMENT_DOWNLOAD_SAVED_WAIT_CLOSE_BUTTON:
        if (WorldTournamentDownloadUtil_IsButtonDone(work, 0) == TRUE) {
            if (work->flags & WORLD_TOURNAMENT_DOWNLOAD_FLAG_SAVED) {
                work->seq = WORLD_TOURNAMENT_DOWNLOAD_SAVED_RETURN_RECEIVED;
                WorldTournamentDownloadUtil_SetActorVisible(work, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_OBJ, 2, FALSE);
                for (i = 0; i < 3; i++) {
                    WorldTournamentDownloadUtil_SetActorVisible(work, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_OBJ, i + 6,
                                                                FALSE);
                }
            } else {
                WorldTournamentDownloadUtil_PrintMessage(work, 7, WORLD_TOURNAMENT_DOWNLOAD_MESSAGE_QUIT_DELETING,
                                                         FALSE);
                WorldTournamentDownloadUtil_InitTaskMenu(work, WORLD_TOURNAMENT_DOWNLOAD_MENU_YES_NUMBER);
                WorldTournamentDownloadUtil_DimScreen(work, TRUE);
                WorldTournamentDownloadUtil_PauseActors(work, TRUE);
                work->seq = WORLD_TOURNAMENT_DOWNLOAD_SAVED_WAIT_CLOSE_MENU;
            }
        }
        break;
    case WORLD_TOURNAMENT_DOWNLOAD_SAVED_WAIT_CLOSE_MENU:
        result = WorldTournamentDownloadUtil_UpdateTaskMenu(work);
        if (result != WORLD_TOURNAMENT_DOWNLOAD_MENU_PENDING) {
            WorldTournamentDownloadUtil_FreeTaskMenu(work);
            WorldTournamentDownloadUtil_DimScreen(work, FALSE);
            WorldTournamentDownloadUtil_PauseActors(work, FALSE);
            if (result == 0) {
                WorldTournamentDownloadUtil_ClearMessage(work, TRUE);
                if (work->returnMode == -1) {
                    work->seq = WORLD_TOURNAMENT_DOWNLOAD_SEQUENCE_END;
                } else {
                    work->seq = WORLD_TOURNAMENT_DOWNLOAD_SAVED_RETURN_RECEIVED;
                    WorldTournamentDownloadUtil_SetActorVisible(work, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_OBJ, 2, FALSE);
                    for (i = 0; i < 3; i++) {
                        WorldTournamentDownloadUtil_SetActorVisible(work, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_OBJ, i + 6,
                                                                    FALSE);
                    }
                }
                work->flags &=
                    ~(WORLD_TOURNAMENT_DOWNLOAD_FLAG_SAVE_TO_FREE_SLOT | WORLD_TOURNAMENT_DOWNLOAD_FLAG_SAVED);
            } else {
                WorldTournamentDownloadUtil_ClearMessage(work, TRUE);
                work->seq = WORLD_TOURNAMENT_DOWNLOAD_SAVED_INPUT;
                WorldTournamentDownloadUtil_PrintTitle(work, work->mode, WORLD_TOURNAMENT_DOWNLOAD_TAB_BANNED_POKEMON);
                WorldTournamentDownloadUtil_SetCursorKeys(work, FALSE);
                work->objFlags &= ~WORLD_TOURNAMENT_DOWNLOAD_OBJ_FLAG_RESULT;
                WorldTournamentDownloadUtil_UpdateCursorMode(work, FALSE, FALSE, FALSE);
            }
        }
        break;
    case WORLD_TOURNAMENT_DOWNLOAD_SAVED_WAIT_BUTTON:
        if (WorldTournamentDownloadUtil_IsButtonDone(work, 1) == TRUE) {
            work->objFlags |= WORLD_TOURNAMENT_DOWNLOAD_OBJ_FLAG_LIST_MOVED;
            work->seq = WORLD_TOURNAMENT_DOWNLOAD_SAVED_INPUT;
        }
        break;
    case WORLD_TOURNAMENT_DOWNLOAD_SAVED_WAIT_PRINT:
        if (PrintQueue_IsEmpty(work->printQueue) == TRUE) {
            WorldTournamentDownloadUtil_UpdateCursorMode(work, FALSE, FALSE, TRUE);
            work->seq = WORLD_TOURNAMENT_DOWNLOAD_SAVED_OPEN_ACTION_MENU;
        }
        break;
    case WORLD_TOURNAMENT_DOWNLOAD_SAVED_OPEN_ACTION_MENU:
        if (WorldTournamentDownloadUtil_IsActorAnimating(work, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_OBJ, 2) == FALSE) {
            if (!(work->flags & WORLD_TOURNAMENT_DOWNLOAD_FLAG_SAVED)) {
                WorldTournamentDownloadUtil_PrintMessage(work, 7, WORLD_TOURNAMENT_DOWNLOAD_MESSAGE_DELETE_PROMPT,
                                                         FALSE);
                WorldTournamentDownloadUtil_InitTaskMenu(work, WORLD_TOURNAMENT_DOWNLOAD_MENU_YES_NUMBER);
                WorldTournamentDownloadUtil_DimScreen(work, TRUE);
                WorldTournamentDownloadUtil_PauseActors(work, TRUE);
                work->seq = WORLD_TOURNAMENT_DOWNLOAD_SAVED_WAIT_DELETE_MENU;
            } else {
                WorldTournamentDownloadUtil_PrintMessage(work, 7, WORLD_TOURNAMENT_DOWNLOAD_MESSAGE_ACTIONS_PROMPT,
                                                         FALSE);
                WorldTournamentDownloadUtil_InitTaskMenu(work, WORLD_TOURNAMENT_DOWNLOAD_MENU_DETAILS);
                WorldTournamentDownloadUtil_DimScreen(work, TRUE);
                WorldTournamentDownloadUtil_PauseActors(work, TRUE);
                work->seq = WORLD_TOURNAMENT_DOWNLOAD_SAVED_WAIT_DETAILS_MENU;
            }
        }
        break;
    case WORLD_TOURNAMENT_DOWNLOAD_SAVED_WAIT_DELETE_MENU:
        result = WorldTournamentDownloadUtil_UpdateTaskMenu(work);
        if (result != WORLD_TOURNAMENT_DOWNLOAD_MENU_PENDING) {
            WorldTournamentDownloadUtil_FreeTaskMenu(work);
            if (result == 0) {
                WorldTournamentDownloadUtil_PrintMessage(work, 7, WORLD_TOURNAMENT_DOWNLOAD_MESSAGE_DELETE_CONFIRM,
                                                         FALSE);
                WorldTournamentDownloadUtil_InitTaskMenu(work, WORLD_TOURNAMENT_DOWNLOAD_MENU_YES_NUMBER);
                work->seq = WORLD_TOURNAMENT_DOWNLOAD_SAVED_WAIT_DELETE_CONFIRM;
            } else {
                WorldTournamentDownloadUtil_DimScreen(work, FALSE);
                WorldTournamentDownloadUtil_PauseActors(work, FALSE);
                WorldTournamentDownloadUtil_ClearMessage(work, TRUE);
                work->seq = WORLD_TOURNAMENT_DOWNLOAD_SAVED_INPUT;
                WorldTournamentDownloadUtil_PrintTitle(work, work->mode, WORLD_TOURNAMENT_DOWNLOAD_TAB_BANNED_POKEMON);
                WorldTournamentDownloadUtil_SetCursorKeys(work, FALSE);
                WorldTournamentDownloadUtil_UpdateCursorMode(work, FALSE, FALSE, FALSE);
            }
        }
        break;
    case WORLD_TOURNAMENT_DOWNLOAD_SAVED_WAIT_DETAILS_MENU:
        result = WorldTournamentDownloadUtil_UpdateTaskMenu(work);
        if (result != WORLD_TOURNAMENT_DOWNLOAD_MENU_PENDING) {
            WorldTournamentDownloadUtil_FreeTaskMenu(work);
            if (result == 0) {
                WorldTournamentDownloadUtil_ClearMessage(work, TRUE);
                WorldTournamentDownloadUtil_DimScreen(work, FALSE);
                WorldTournamentDownloadUtil_PauseActors(work, FALSE);
                work->seq = WORLD_TOURNAMENT_DOWNLOAD_SAVED_OPEN_DETAILS;
                work->flags |= WORLD_TOURNAMENT_DOWNLOAD_FLAG_RESUMING_SAVED;
                WorldTournamentDownloadUtil_SetActorVisible(work, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_OBJ, 2, FALSE);
                for (i = 0; i < 3; i++) {
                    WorldTournamentDownloadUtil_SetActorVisible(work, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_OBJ, i + 6,
                                                                FALSE);
                }
            } else {
                WorldTournamentDownloadUtil_DimScreen(work, FALSE);
                WorldTournamentDownloadUtil_PauseActors(work, FALSE);
                WorldTournamentDownloadUtil_ClearMessage(work, TRUE);
                work->seq = WORLD_TOURNAMENT_DOWNLOAD_SAVED_INPUT;
                WorldTournamentDownloadUtil_PrintTitle(work, work->mode, WORLD_TOURNAMENT_DOWNLOAD_TAB_BANNED_POKEMON);
                WorldTournamentDownloadUtil_SetCursorKeys(work, FALSE);
                WorldTournamentDownloadUtil_UpdateCursorMode(work, FALSE, FALSE, FALSE);
            }
        }
        break;
    case WORLD_TOURNAMENT_DOWNLOAD_SAVED_WAIT_DELETE_CONFIRM:
        result = WorldTournamentDownloadUtil_UpdateTaskMenu(work);
        if (result != WORLD_TOURNAMENT_DOWNLOAD_MENU_PENDING) {
            WorldTournamentDownloadUtil_FreeTaskMenu(work);
            if (result == 0) {
                for (i = 0; i < 6; i++) {
                    WorldTournamentDownloadUtil_ClearWindow(work, i);
                }
                WorldTournamentDownloadUtil_ClearMessage(work, TRUE);
                WorldTournamentDownloadUtil_PrintTitle(work, work->mode, WORLD_TOURNAMENT_DOWNLOAD_TAB_BANNED_POKEMON);
                WorldTournamentDownloadUtil_PrintMessage(work, WORLD_TOURNAMENT_DOWNLOAD_WINDOW_MESSAGE,
                                                         WORLD_TOURNAMENT_DOWNLOAD_MESSAGE_DELETED, TRUE);
                WorldTournamentDownloadUtil_PauseActors(work, TRUE);
                WorldTournamentDownloadUtil_ShowSlot(work, 1, work->slotCursor);
                work->seq = WORLD_TOURNAMENT_DOWNLOAD_SAVED_WAIT_DELETED_MESSAGE;
            } else {
                WorldTournamentDownloadUtil_DimScreen(work, FALSE);
                WorldTournamentDownloadUtil_PauseActors(work, FALSE);
                WorldTournamentDownloadUtil_ClearMessage(work, TRUE);
                work->seq = WORLD_TOURNAMENT_DOWNLOAD_SAVED_INPUT;
                WorldTournamentDownloadUtil_PrintTitle(work, work->mode, WORLD_TOURNAMENT_DOWNLOAD_TAB_BANNED_POKEMON);
                WorldTournamentDownloadUtil_SetCursorKeys(work, FALSE);
                WorldTournamentDownloadUtil_UpdateCursorMode(work, FALSE, FALSE, FALSE);
            }
        }
        break;
    case WORLD_TOURNAMENT_DOWNLOAD_SAVED_RETURN_RECEIVED:
        WorldTournamentDownloadUtil_ClearMessage(work, FALSE);
        work->returnMode = work->mode;
        WorldTournamentDownload_ExitSaved(work);
        work->seq = WORLD_TOURNAMENT_DOWNLOAD_RECEIVED_INIT;
        work->mode = WORLD_TOURNAMENT_DOWNLOAD_MODE_RECEIVED;
        WorldTournamentDownload_InitMode(work);
        work->flags &= ~(WORLD_TOURNAMENT_DOWNLOAD_FLAG_SAVE_TO_FREE_SLOT | WORLD_TOURNAMENT_DOWNLOAD_FLAG_SAVED);
        break;
    case WORLD_TOURNAMENT_DOWNLOAD_SAVED_OPEN_DETAILS:
        WorldTournamentDownloadUtil_ClearMessage(work, FALSE);
        work->returnMode = work->mode;
        WorldTournamentDownload_ExitSaved(work);
        work->seq = WORLD_TOURNAMENT_DOWNLOAD_DETAIL_INIT;
        work->mode = WORLD_TOURNAMENT_DOWNLOAD_MODE_DETAIL;
        WorldTournamentDownload_InitMode(work);
        work->flags &= ~WORLD_TOURNAMENT_DOWNLOAD_FLAG_SAVE_TO_FREE_SLOT;
        break;
    case WORLD_TOURNAMENT_DOWNLOAD_SAVED_WAIT_DELETED_MESSAGE:
        if (WorldTournamentDownloadUtil_UpdateMessage(work) == FALSE) {
            WorldTournamentDownloadUtil_PrintMessage(work, WORLD_TOURNAMENT_DOWNLOAD_WINDOW_MESSAGE,
                                                     WORLD_TOURNAMENT_DOWNLOAD_MESSAGE_SAVING, FALSE);
            work->seq = WORLD_TOURNAMENT_DOWNLOAD_SAVED_START_SELECTED_SAVE;
        }
        break;
    case WORLD_TOURNAMENT_DOWNLOAD_SAVED_START_FREE_SAVE:
        if (PrintQueue_IsEmpty(work->printQueue)) {
            WorldTournamentDownloadSave_StartSave(work, work->listPosition[2],
                                                  WorldTournamentDownloadSave_FindFreeSlot(work));
            WorldTournamentDownloadSave_CreateWaitIcon(work);
            work->seq = WORLD_TOURNAMENT_DOWNLOAD_SAVED_WAIT_SAVE;
        }
        break;
    case WORLD_TOURNAMENT_DOWNLOAD_SAVED_START_SELECTED_SAVE:
        if (PrintQueue_IsEmpty(work->printQueue)) {
            WorldTournamentDownloadSave_StartSave(work, work->listPosition[2], work->slotCursor);
            WorldTournamentDownloadSave_CreateWaitIcon(work);
            work->seq = WORLD_TOURNAMENT_DOWNLOAD_SAVED_WAIT_SAVE;
        }
        break;
    case WORLD_TOURNAMENT_DOWNLOAD_SAVED_WAIT_SAVE:
        if (WorldTournamentDownloadSave_UpdateSave(work) == FALSE) {
            work->listCount = work->lastSlot + 1;
            work->slotCursor = work->copyDest;
            WorldTournamentDownloadSave_FreeWaitIcon(work);
            WorldTournamentDownloadUtil_PrintMessage(work, WORLD_TOURNAMENT_DOWNLOAD_WINDOW_MESSAGE,
                                                     WORLD_TOURNAMENT_DOWNLOAD_MESSAGE_SAVED, TRUE);
            work->seq = WORLD_TOURNAMENT_DOWNLOAD_SAVED_WAIT_SAVED_MESSAGE;
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            WorldTournamentDownloadUtil_ShowSlot(work, 0, work->slotCursor);
            for (i = 0; i < work->listCount; i++) {
                if (work->saveFlags & (1 << (i + WORLD_TOURNAMENT_DOWNLOAD_SAVE_FLAG_SLOT_SHIFT))) {
                    WorldTournamentDownloadUtil_PrintSlotName(work, WORLD_TOURNAMENT_DOWNLOAD_SOURCE_SAVED, i);
                    WorldTournamentDownloadUtil_SetActorVisible(work, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_OBJ, i + 6, TRUE);
                }
            }
            WorldTournamentDownloadUtil_MoveCursor(work, WORLD_TOURNAMENT_DOWNLOAD_CURSOR_SLOTS, work->slotCursor);
            WorldTournamentDownloadUtil_PauseActors(work, TRUE);
            WorldTournamentDownloadUtil_PrintSlotInfo(work, WORLD_TOURNAMENT_DOWNLOAD_SOURCE_SAVED, work->slotCursor);
        }
        break;
    case WORLD_TOURNAMENT_DOWNLOAD_SAVED_WAIT_SAVED_MESSAGE:
        if (WorldTournamentDownloadUtil_UpdateMessage(work) == FALSE) {
            WorldTournamentDownloadUtil_ClearMessage(work, TRUE);
            WorldTournamentDownloadUtil_DimScreen(work, FALSE);
            WorldTournamentDownloadUtil_PauseActors(work, FALSE);
            WorldTournamentDownloadUtil_PrintTitle(work, work->mode, WORLD_TOURNAMENT_DOWNLOAD_TAB_BANNED_POKEMON);
            WorldTournamentDownloadUtil_SetCursorKeys(work, FALSE);
            work->seq = WORLD_TOURNAMENT_DOWNLOAD_SAVED_INPUT;
            work->flags |= WORLD_TOURNAMENT_DOWNLOAD_FLAG_SAVED;
            WorldTournamentDownloadUtil_UpdateCursorMode(work, FALSE, FALSE, FALSE);
        }
        break;
    case WORLD_TOURNAMENT_DOWNLOAD_SEQUENCE_END:
        break;
    }
}

static void WorldTournamentDownload_ExitSaved(WorldTournamentDownloadWork *work) {
    int i;

    for (i = 0; i < 3; i++) {
        WorldTournamentDownloadUtil_SetActorVisible(work, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_OBJ, i + 6, FALSE);
    }
    WorldTournamentDownloadUtil_ExitModeWindows(work, work->mode);
}
