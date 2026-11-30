// The ROM names this file wifibattlematch_util.c.
#include "types.h"
#include "battle/battle_result.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/heap/heap.h"
#include "gfl/task/task_tcb.h"
#include "gfl/task/task_tcb_list.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "system/game/game_data.h"
#include "system/game/game_record.h"
#include "system/save_data/save_data_save_control.h"
#include "system/ui/ui_app_key_cursor.h"
#include "system/ui/ui_app_print_system_common.h"
#include "system/ui/ui_bmp_menu_list.h"
#include "system/ui/ui_bmp_menu_work.h"
#include "system/ui/ui_bmp_window_frame.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_text_speed.h"
#include "system/ui/ui_time_icon.h"
#include "wifi/battle_match/battle_match_util.h"

enum {
    WIFIBATTLEMATCH_MESSAGE_IDLE = 4,
};

// The task runner, message p_work and list menu that the Wi-Fi and live competition screens share, and the match counts
// in the records (the file name is the ROM's own string)

#define MSGBOX_BG_COLOR 15

struct WifiBattleMatchTask {
    WifiBattleMatchTaskFunction func;
    u32 seq;
    void *work;
    u32 returnSequence;
};

struct WifiBattleMatchMessageBox {
    u32 unk0;
    Font *font;
    PrintStream *stream;
    TCBExManager *tcbManager;
    WaitIcon *waitIcon;
    BmpWindow *window;
    StringBuf *stringBuf;
    u16 bgColor;
    u16 heapId;
    PrintWindow printWindow;
    PrintQueue *queue;
    u32 mode;
    BOOL done;
    KeyCursor *p_keyCursor;
    AppPrintSystemCommon printSystem;
};

struct WifiBattleMatchMenu {
    BmpWindow *window;
    PrintQueue *queue;
    PrintWindow printWindow;
    BmpMenuList *list;
    ListMenuOption *options;
    s32 cancelValue;
};

static void WifiBattleMatchUtil_MessageBoxStart(WifiBattleMatchMessageBox *work, u32 mode);
static void WifiBattleMatchUtil_MessageBoxStopWait(WifiBattleMatchMessageBox *work);

static const BmpMenuListHeader sMenuListHeader = {
    NULL, NULL, NULL, 0, 0, 0, 13, 0, 3, 1, 15, 2, 0, 1, 0, 0, 0, NULL, 12, 13, NULL, NULL, NULL, NULL, 20,
};

WifiBattleMatchMessageBox *WifiBattleMatchMessageBox_Create(u32 bg, u32 palette, u16 framePalette, u16 frameChar,
                                                            PrintQueue *printQueue, Font *font, HeapID heapId) {
    WifiBattleMatchMessageBox *work =
        GFL_HeapAllocate(heapId, sizeof(WifiBattleMatchMessageBox), FALSE, "wifibattlematch_util.c", 95);
    BmpWindow *window;

    MI_CpuFill8(work, 0, sizeof(WifiBattleMatchMessageBox));
    work->bgColor = MSGBOX_BG_COLOR;
    work->font = font;
    work->queue = PrintQueue_CreateDefault(heapId);
    work->mode = WIFIBATTLEMATCH_MESSAGE_IDLE;
    work->heapId = heapId;
    work->stringBuf = GFL_StringBufCreate(0x300, heapId);
    work->window = BmpWindow_CreateDynamic(bg, 1, 19, 30, 4, palette, TRUE);
    PrintWindow_Init(&work->printWindow, work->window);
    GFL_BitmapFill(BmpWindow_GetBitmap(work->window), work->bgColor);
    window = work->window;
    BmpWindow_FlushChar(window);
    BmpWindow_FlushMap(window);
    GFL_BGSystemLoadScript(BmpWindow_GetBGIndex(window));
    work->tcbManager = GFL_TCBExManagerCreate(heapId, heapId, 1, 32);
    BmpWindow_DrawFrame(work->window, WINDOW_FRAME_TRANSFER_NOW, frameChar, framePalette);
    return work;
}

void WifiBattleMatchMessageBox_Free(WifiBattleMatchMessageBox *work) {
    if (work->stream != NULL) {
        PrintStream_Delete(work->stream);
        work->stream = NULL;
    }
    if (work->waitIcon != NULL) {
        WaitIcon_Free(work->waitIcon);
        work->waitIcon = NULL;
    }
    if (work->p_keyCursor != NULL) {
        KeyCursor_Free(work->p_keyCursor);
    }
    GFL_TCBExManagerFree(work->tcbManager);
    BmpWindow_ClearFrame(work->window, WINDOW_FRAME_TRANSFER_NOW);
    BmpWindow_Free(work->window);
    GFL_StringBufFree(work->stringBuf);
    PrintQueue_Free(work->queue);
    GFL_HeapFree(work);
}

void WifiBattleMatchMessageBox_Update(WifiBattleMatchMessageBox *work) {
    PrintQueue_Main(work->queue);
    switch (work->mode) {
    case WIFIBATTLEMATCH_MESSAGE_QUEUE_WAIT_ICON:
        PrintWindow_Flush(&work->printWindow, work->queue);
        break;
    case WIFIBATTLEMATCH_MESSAGE_QUEUE:
        PrintWindow_Flush(&work->printWindow, work->queue);
        work->done = PrintWindow_IsPrinted(&work->printWindow);
        break;
    case WIFIBATTLEMATCH_MESSAGE_STREAM_KEY:
        if (work->stream != NULL) {
            if (work->p_keyCursor != NULL) {
                KeyCursor_Update(work->p_keyCursor, work->stream, work->window);
            }
            if (AppPrintSystemCommon_Update(&work->printSystem, work->stream)) {
                work->done = TRUE;
            }
        }
        break;
    case WIFIBATTLEMATCH_MESSAGE_STREAM:
        if (work->stream != NULL) {
            BOOL done = FALSE;

            if (work->p_keyCursor != NULL) {
                KeyCursor_Update(work->p_keyCursor, work->stream, work->window);
                done = AppPrintSystemCommon_Update(&work->printSystem, work->stream);
            }
            if (done) {
                work->done = TRUE;
            }
        }
        break;
    case WIFIBATTLEMATCH_MESSAGE_IDLE:
        break;
    }
    GFL_TCBExManagerUpdate(work->tcbManager);
}

void WifiBattleMatchMessageBox_Print(WifiBattleMatchMessageBox *work, MessageData *messageData, u32 messageId,
                                     u32 mode) {
    GFL_MessageDataLoadStringBuffer(messageData, messageId, work->stringBuf);
    WifiBattleMatchUtil_MessageBoxStart(work, mode);
}

void WifiBattleMatchMessageBox_PrintString(WifiBattleMatchMessageBox *work, StringBuf *text, u32 mode) {
    GFL_StringBufCopy(work->stringBuf, text);
    WifiBattleMatchUtil_MessageBoxStart(work, mode);
}

void WifiBattleMatchMessageBox_EnableKeyCursor(WifiBattleMatchMessageBox *work) {
    if (work->p_keyCursor == NULL) {
        work->p_keyCursor = KeyCursor_Create(work->bgColor, TRUE, FALSE, work->heapId);
    }
}

// Prints the string that p_work->stringBuf holds, in a WIFIBATTLEMATCH_MSG_* way
static void WifiBattleMatchUtil_MessageBoxStart(WifiBattleMatchMessageBox *work, u32 mode) {
    PrintQueue_Clear(work->queue);
    GFL_BitmapFill(BmpWindow_GetBitmap(work->window), work->bgColor);
    if (work->stream != NULL) {
        PrintStream_Delete(work->stream);
        work->stream = NULL;
    }
    if (work->p_keyCursor != NULL) {
        KeyCursor_Free(work->p_keyCursor);
        work->p_keyCursor = NULL;
    }
    WifiBattleMatchUtil_MessageBoxStopWait(work);
    switch (mode) {
    case WIFIBATTLEMATCH_MESSAGE_QUEUE_WAIT_ICON:
        work->waitIcon = WaitIcon_Create(GFL_VBlankGetTCBManager(), work->window, work->bgColor, 16, work->heapId);
        PrintWindow_PrintNoColor(&work->printWindow, work->queue, 0, 0, work->stringBuf, work->font);
        work->mode = WIFIBATTLEMATCH_MESSAGE_QUEUE;
        break;
    case WIFIBATTLEMATCH_MESSAGE_QUEUE:
        PrintWindow_PrintNoColor(&work->printWindow, work->queue, 0, 0, work->stringBuf, work->font);
        work->mode = WIFIBATTLEMATCH_MESSAGE_QUEUE;
        break;
    case WIFIBATTLEMATCH_MESSAGE_STREAM_KEY:
        // GFL_ASSERT written out: the game prints the names this code had before, for p_keyCursor (p_keycursor), p_work
        // (p_wk)
        if (!(work->p_keyCursor == NULL)) {
            GFL_DebugAssertFail("", 0, "p_wk->p_keycursor == NULL");
        }
        AppPrintSystemCommon_Init(&work->printSystem, APP_PRINT_SYSTEM_COMMON_KEYS);
        work->p_keyCursor = KeyCursor_Create(work->bgColor, TRUE, FALSE, work->heapId);
        work->stream = PrintStream_Create(work->window, 0, 0, work->stringBuf, work->font, TextSpeed_GetCurrentWait(),
                                          work->tcbManager, 0, work->heapId, work->bgColor);
        work->mode = WIFIBATTLEMATCH_MESSAGE_STREAM_KEY;
        break;
    case WIFIBATTLEMATCH_MESSAGE_STREAM:
        // GFL_ASSERT written out: the game prints the names this code had before, for p_keyCursor (p_keycursor), p_work
        // (p_wk)
        if (!(work->p_keyCursor == NULL)) {
            GFL_DebugAssertFail("", 0, "p_wk->p_keycursor == NULL");
        }
        AppPrintSystemCommon_Init(&work->printSystem, APP_PRINT_SYSTEM_COMMON_KEYS);
        work->stream = PrintStream_Create(work->window, 0, 0, work->stringBuf, work->font, TextSpeed_GetCurrentWait(),
                                          work->tcbManager, 0, work->heapId, work->bgColor);
        work->mode = WIFIBATTLEMATCH_MESSAGE_STREAM;
        break;
    }
    work->done = FALSE;
}

BOOL WifiBattleMatchMessageBox_IsDone(WifiBattleMatchMessageBox *work) {
    return work->done;
}

// Ends the wait of a message: it counts as done, and its wait icon goes
static void WifiBattleMatchUtil_MessageBoxStopWait(WifiBattleMatchMessageBox *work) {
    work->done = TRUE;
    if (work->waitIcon != NULL) {
        WaitIcon_Free(work->waitIcon);
        work->waitIcon = NULL;
        BmpWindow_FlushMap(work->window);
        GFL_BGSystemLoadScript(BmpWindow_GetBGIndex(work->window));
    }
}

void WifiBattleMatchMessageBox_Clear(WifiBattleMatchMessageBox *work) {
    GFL_BitmapFill(BmpWindow_GetBitmap(work->window), work->bgColor);
    BmpWindow_FlushChar(work->window);
}

WifiBattleMatchMenu *WifiBattleMatchMenu_CreateBottomRight(const WifiBattleMatchMenuParam *param, HeapID heapId) {
    u8 height = param->count * 2;
    u8 y = 17 - height;

    return WifiBattleMatchMenu_Create(param, 19, y, 12, height, heapId);
}

WifiBattleMatchMenu *WifiBattleMatchMenu_Create(const WifiBattleMatchMenuParam *param, u8 x, u8 y, u8 width, u8 height,
                                                HeapID heapId) {
    WifiBattleMatchMenu *menu =
        GFL_HeapAllocate(heapId, sizeof(WifiBattleMatchMenu), FALSE, "wifibattlematch_util.c", 475);
    BmpMenuListHeader header;
    BmpWindow *window;
    u32 i;

    MI_CpuFill8(menu, 0, sizeof(WifiBattleMatchMenu));
    menu->queue = param->printQueue;
    menu->cancelValue = param->cancelValue;
    menu->window = BmpWindow_CreateDynamic(param->bg, x, y, width, height, param->palette, TRUE);
    BmpWindow_DrawFrame(menu->window, WINDOW_FRAME_TRANSFER_NONE, param->frameChar, param->framePalette);
    window = menu->window;
    BmpWindow_FlushChar(window);
    BmpWindow_FlushMap(window);
    GFL_BGSystemLoadScript(BmpWindow_GetBGIndex(window));
    PrintWindow_Init(&menu->printWindow, menu->window);
    menu->options = ListMenuCore_CreateOptionList(param->count, heapId);
    for (i = 0; i < param->count; i++) {
        ListMenuCore_AppendMessageOption(menu->options, param->messageData, param->messageIds[i], i, heapId);
    }
    header = sMenuListHeader;
    header.options = menu->options;
    header.count = param->count;
    header.maxShown = param->count;
    header.messageData = param->messageData;
    header.printWindow = &menu->printWindow;
    header.queue = param->printQueue;
    header.font = param->font;
    menu->list = BmpMenuList_Create(&header, 0, param->cursorRow, heapId);
    BmpMenuList_LoadCursor(menu->list, heapId);
    if (param->canCancel) {
        BmpMenuList_SetCancelDisabled(menu->list, FALSE);
    } else {
        BmpMenuList_SetCancelDisabled(menu->list, TRUE);
    }
    return menu;
}

void WifiBattleMatchMenu_Free(WifiBattleMatchMenu *menu) {
    BmpMenuList_Free(menu->list, NULL, NULL);
    ListMenuCore_FreeOptionList(menu->options);
    BmpWindow_ClearFrame(menu->window, WINDOW_FRAME_TRANSFER_NOW);
    BmpWindow_ClearScreen(menu->window);
    BmpWindow_Free(menu->window);
    GFL_HeapFree(menu);
}

s32 WifiBattleMatchMenu_Update(WifiBattleMatchMenu *menu) {
    s32 result;

    PrintWindow_Flush(&menu->printWindow, menu->queue);
    result = BmpMenuList_Update(menu->list);
    if (result == BMP_MENU_LIST_CANCEL) {
        result = menu->cancelValue;
    }
    return result;
}

WifiBattleMatchTask *WifiBattleMatchTask_Create(void *data, WifiBattleMatchTaskFunction func, HeapID heapId) {
    WifiBattleMatchTask *task =
        GFL_HeapAllocate(heapId, sizeof(WifiBattleMatchTask), FALSE, "wifibattlematch_util.c", 638);

    MI_CpuFill8(task, 0, sizeof(WifiBattleMatchTask));
    task->work = data;
    WifiBattleMatchTask_SetFunction(task, func);
    return task;
}

void WifiBattleMatchTask_Free(WifiBattleMatchTask *task) {
    GFL_HeapFree(task);
}

void WifiBattleMatchTask_Run(WifiBattleMatchTask *task) {
    if (task->func != NULL) {
        task->func(task, &task->seq, task->work);
    }
}

BOOL WifiBattleMatchTask_IsEnded(WifiBattleMatchTask *task) {
    return task->func == NULL;
}

void WifiBattleMatchTask_SetFunction(WifiBattleMatchTask *task, WifiBattleMatchTaskFunction func) {
    task->func = func;
    task->seq = 0;
}

void WifiBattleMatchTask_End(WifiBattleMatchTask *task) {
    WifiBattleMatchTask_SetFunction(task, NULL);
}

void WifiBattleMatchTask_SetReturnSequence(WifiBattleMatchTask *task, u32 seq) {
    task->returnSequence = seq;
}

void WifiBattleMatchTask_ReturnToSequence(WifiBattleMatchTask *task) {
    task->seq = task->returnSequence;
}

// Counts a match in the records, by kind
void WifiBattleMatch_RecordResult(GameData *gameData, u32 mode) {
    GameRecords *records = getTrainerCardInfoBlkAddress(GameData_GetSaveControl(gameData));

    switch (mode) {
    case BATTLE_RESULT_VICTORY:
    case BATTLE_RESULT_FLEE_FOE:
        RecordAddOne(records, GAME_RECORD_WIFI_WINS);
        break;
    case BATTLE_RESULT_DEFEAT:
    case BATTLE_RESULT_FLEE:
        RecordAddOne(records, GAME_RECORD_WIFI_LOSSES);
        break;
    case BATTLE_RESULT_DRAW:
        RecordAddOne(records, GAME_RECORD_WIFI_DRAWS);
        break;
    }
    RecordAddOne(records, GAME_RECORD_WIFI_BATTLES);
}

void WifiBattleMatch_RecordBattleTime(GameData *gameData, u32 mode) {
    RecordSave_UpdateMatchSeconds(getRecordBlkAddress(GameData_GetSaveControl(gameData)));
    if (mode != BATTLE_RESULT_FLEE && mode != BATTLE_RESULT_6) {
        GameData_IncCounter(gameData);
    }
}
