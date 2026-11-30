// The ROM names this file mb_util_msg.c.
#include "types.h"
#include "app/multiboot_parent/multiboot_parent_multiboot_util_message.h"
#include "constants/arc.h"
#include "constants/script_text_banks.h"
#include "field/menu/menu_talk_message_window.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/heap/heap.h"
#include "gfl/task/task_gf_overlay.h"
#include "gfl/task/task_tcb_list.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "system/ui/ui_app_key_cursor.h"
#include "system/ui/ui_app_print_system_common.h"
#include "system/ui/ui_app_task_menu.h"
#include "system/ui/ui_bmp_menu.h"
#include "system/ui/ui_bmp_window_frame.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_time_icon.h"
#include "system/ui/ui_word_set.h"
#include "text/script/global_common.h"

// The messages, windows and menus of the DS Download Play parent (mb_util_msg.c): one message window that prints
// through a stream or a print queue, the yes/no menus, and the frame of the field's talk window when overlay 36 is
// loaded for it. The names are ours

// The message window's shapes, by place and height
enum {
    MB_UTIL_MSG_WINDOW_NONE,
    MB_UTIL_MSG_WINDOW_MIDDLE,
    MB_UTIL_MSG_WINDOW_TALL,
    MB_UTIL_MSG_WINDOW_TALLER,
    MB_UTIL_MSG_WINDOW_BOTTOM_2,
    MB_UTIL_MSG_WINDOW_BOTTOM_4,
    MB_UTIL_MSG_WINDOW_BOTTOM_6,
    MB_UTIL_MSG_WINDOW_TOP_4,
    // The bottom window with the talk window's frame
    MB_UTIL_MSG_WINDOW_TALK,
};

struct MBUtilMsg {
    HeapID heapId;
    u8 messageBg;
    u8 menuBg;
    u32 windowType;
    // Whether the messages wait for the keys too
    BOOL useKeys;
    TCBExManager *tcbManager;
    BmpWindow *window;
    BmpWindow *subWindow;
    Font *font;
    PrintStream *stream;
    MessageData *messageData;
    StringBuf *stringBuffer;
    WordSet *wordSet;
    AppPrintSystemCommon printCommon;
    PrintQueue *queue;
    BOOL queued;
    BOOL mapShown;
    BmpWindow *queuedSubWindow;
    u8 subQueued;
    AppTaskMenu *menu;
    AppTaskMenuResource *menuResource;
    KeyCursor *cursor;
    ConfirmDialogSetup confirmSetup;
    BmpMenu *confirm;
    TalkMessageWindowSystem *talkWindow;
    // Whether to show the wait icon once the queued message is printed
    BOOL showWaitIcon;
    WaitIcon *waitIcon;
};

static void MBUtilMsg_FreeSubWindow(MBUtilMsg *msg);

MBUtilMsg *MBUtilMsg_Create(HeapID heapId, u8 messageBg, u8 menuBg, u32 fileId, BOOL useTalkWindow, BOOL useKeys) {
    u32 keyCursorUseKeys = useKeys;
    MBUtilMsg *msg = GFL_HeapAllocate(heapId, sizeof(MBUtilMsg), TRUE, "mb_util_msg.c", 104);

    msg->heapId = heapId;
    msg->messageBg = messageBg;
    msg->menuBg = menuBg;
    msg->useKeys = keyCursorUseKeys;
    msg->window = NULL;
    msg->font = GFL_FontCreate(ARCID_FONT, 0, 0, FALSE, msg->heapId);
    msg->messageData = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, fileId, msg->heapId);
    LoadSystemMessageBox(messageBg, 1, 13, 0, msg->heapId);
    if (messageBg < 4) {
        GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, 0, 0x1c0, 0x20, msg->heapId);
    } else {
        GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, 4, 0x1c0, 0x20, msg->heapId);
    }
    GFL_TextRndResetColorIndexLUT();
    msg->tcbManager = GFL_TCBExManagerCreate(msg->heapId, msg->heapId, 3, 0x100);
    msg->stream = NULL;
    msg->stringBuffer = NULL;
    msg->wordSet = NULL;
    msg->queue = PrintQueue_CreateDefault(msg->heapId);
    msg->menuResource = AppTaskMenuResource_Create(msg->menuBg, 10, msg->font, msg->queue, msg->heapId);
    msg->menu = NULL;
    msg->confirm = NULL;
    msg->cursor = KeyCursor_Create(15, keyCursorUseKeys, TRUE, msg->heapId);
    if (useTalkWindow == TRUE) {
        TalkMessageWindowSetup setup;

        GFL_OvlLoad(OVERLAY_ID(36));
        setup.heapId = heapId;
        setup.camera = NULL;
        setup.font = msg->font;
        setup.frameChar = 10;
        setup.bg = messageBg;
        setup.framePalette = 12;
        setup.windowPalette = 14;
        msg->talkWindow = TalkMessageWindowSystem_Create(&setup);
    } else {
        msg->talkWindow = NULL;
    }
    msg->queued = FALSE;
    msg->mapShown = FALSE;
    msg->showWaitIcon = FALSE;
    msg->waitIcon = NULL;
    return msg;
}

void MBUtilMsg_Delete(MBUtilMsg *msg) {
    if (msg->talkWindow != NULL) {
        TalkMessageWindowSystem_Free(msg->talkWindow);
        GFL_OvlUnload(OVERLAY_ID(36));
    }
    if (msg->menu != NULL) {
        AppTaskMenu_Free(msg->menu);
    }
    if (msg->confirm != NULL) {
        ConfirmDialog_Free(msg->confirm);
    }
    if (msg->waitIcon != NULL) {
        WaitIcon_Free(msg->waitIcon);
        msg->waitIcon = NULL;
    }
    KeyCursor_Free(msg->cursor);
    AppTaskMenuResource_Free(msg->menuResource);
    PrintQueue_Free(msg->queue);
    if (msg->stream != NULL) {
        PrintStream_Delete(msg->stream);
    }
    if (msg->stringBuffer != NULL) {
        GFL_StringBufFree(msg->stringBuffer);
    }
    if (msg->wordSet != NULL) {
        MBUtilMsg_FreeWordSet(msg);
    }
    GFL_MessageDataFree(msg->messageData);
    if (msg->window != NULL) {
        BmpWindow_Free(msg->window);
    }
    MBUtilMsg_FreeSubWindow(msg);
    GFL_FontFree(msg->font);
    GFL_TCBExManagerFree(msg->tcbManager);
    GFL_HeapFree(msg);
}

void MBUtilMsg_Update(MBUtilMsg *msg) {
    GFL_TCBExManagerUpdate(msg->tcbManager);
    if (msg->stream != NULL) {
        BOOL done = AppPrintSystemCommon_Update(&msg->printCommon, msg->stream);

        KeyCursor_Update(msg->cursor, msg->stream, msg->window);
        if (done == TRUE) {
            PrintStream_Delete(msg->stream);
            msg->stream = NULL;
        }
    }
    PrintQueue_Main(msg->queue);
    if (msg->queuedSubWindow != NULL) {
        PrintQueue *queue = msg->queue;

        if (msg->subQueued && !PrintQueue_IsBitmapPending(queue, BmpWindow_GetBitmap(msg->queuedSubWindow))) {
            BmpWindow_FlushChar(msg->queuedSubWindow);
            msg->subQueued = FALSE;
        }
    }
    if (msg->queued == TRUE && !PrintQueue_IsBitmapPending(msg->queue, BmpWindow_GetBitmap(msg->window))) {
        BmpWindow_FlushChar(msg->window);
        msg->queued = FALSE;
        if (msg->showWaitIcon == TRUE) {
            msg->showWaitIcon = FALSE;
            msg->waitIcon = WaitIcon_CreateTCBEx(msg->tcbManager, msg->window, 15, 16, msg->heapId);
        }
    }
    if (msg->menu != NULL) {
        AppTaskMenu_Update(msg->menu);
    }
}

void MBUtilMsg_SetWindow(MBUtilMsg *msg, u32 type) {
    if (msg->windowType != type) {
        if (msg->window != NULL) {
            BmpWindow_Free(msg->window);
            msg->window = NULL;
        }
        switch (type) {
        case MB_UTIL_MSG_WINDOW_NONE:
            break;
        case MB_UTIL_MSG_WINDOW_MIDDLE:
            msg->window = BmpWindow_CreateDynamic(msg->messageBg, 3, 8, 26, 8, 14, TRUE);
            break;
        case MB_UTIL_MSG_WINDOW_TALL:
            msg->window = BmpWindow_CreateDynamic(msg->messageBg, 3, 2, 26, 18, 14, TRUE);
            break;
        case MB_UTIL_MSG_WINDOW_TALLER:
            msg->window = BmpWindow_CreateDynamic(msg->messageBg, 3, 2, 26, 20, 14, TRUE);
            break;
        case MB_UTIL_MSG_WINDOW_BOTTOM_2:
            msg->window = BmpWindow_CreateDynamic(msg->messageBg, 1, 21, 30, 2, 14, TRUE);
            break;
        case MB_UTIL_MSG_WINDOW_BOTTOM_4:
        case MB_UTIL_MSG_WINDOW_TALK:
            msg->window = BmpWindow_CreateDynamic(msg->messageBg, 1, 19, 30, 4, 14, TRUE);
            break;
        case MB_UTIL_MSG_WINDOW_BOTTOM_6:
            msg->window = BmpWindow_CreateDynamic(msg->messageBg, 1, 17, 30, 6, 14, TRUE);
            break;
        case MB_UTIL_MSG_WINDOW_TOP_4:
            msg->window = BmpWindow_CreateDynamic(msg->messageBg, 1, 1, 30, 4, 14, TRUE);
            break;
        }
        msg->windowType = type;
    }
    GFL_BitmapFill(BmpWindow_GetBitmap(msg->window), 0);
    BmpWindow_FlushChar(msg->window);
    BmpWindow_FlushMap(msg->window);
    GFL_BGSystemLoadScript(msg->messageBg);
}

void MBUtilMsg_Print(MBUtilMsg *msg, u32 messageId, s32 wait) {
    if (msg->stream != NULL) {
        PrintStream_Delete(msg->stream);
        msg->stream = NULL;
    }
    if (msg->waitIcon != NULL) {
        WaitIcon_Free(msg->waitIcon);
        msg->waitIcon = NULL;
    }
    msg->mapShown = FALSE;
    msg->showWaitIcon = FALSE;
    if (msg->stringBuffer != NULL) {
        GFL_StringBufFree(msg->stringBuffer);
        msg->stringBuffer = NULL;
    }
    GFL_BitmapFill(BmpWindow_GetBitmap(msg->window), 15);
    msg->stringBuffer = GFL_MessageDataLoadStringBufferNew(msg->messageData, messageId);
    if (msg->wordSet != NULL) {
        StringBuf *stringBuffer = GFL_StringBufCreate(379, msg->heapId);

        GFL_WordSetFormatStringBuffer(msg->wordSet, stringBuffer, msg->stringBuffer);
        GFL_StringBufFree(msg->stringBuffer);
        msg->stringBuffer = stringBuffer;
    }
    msg->stream =
        PrintStream_Create(msg->window, 0, 0, msg->stringBuffer, msg->font, wait, msg->tcbManager, 2, msg->heapId, 15);
    if (msg->windowType == MB_UTIL_MSG_WINDOW_TALK) {
        TalkMessageWindow_DrawWindowFrame(msg->talkWindow, msg->window, TALKMSG_WINDOW_FRAME_NORMAL);
    } else {
        BmpWindow_DrawFrame(msg->window, TRUE, 1, 13);
    }
    if (msg->useKeys == TRUE) {
        AppPrintSystemCommon_Init(&msg->printCommon, APP_PRINT_SYSTEM_COMMON_KEYS | APP_PRINT_SYSTEM_COMMON_TOUCH);
    } else {
        AppPrintSystemCommon_Init(&msg->printCommon, APP_PRINT_SYSTEM_COMMON_TOUCH);
    }
}

void MBUtilMsg_PrintAtOnce(MBUtilMsg *msg, u32 messageId) {
    if (msg->stream != NULL) {
        PrintStream_Delete(msg->stream);
        msg->stream = NULL;
    }
    if (msg->waitIcon != NULL) {
        WaitIcon_Free(msg->waitIcon);
        msg->waitIcon = NULL;
    }
    if (msg->stringBuffer != NULL) {
        GFL_StringBufFree(msg->stringBuffer);
        msg->stringBuffer = NULL;
    }
    GFL_BitmapFill(BmpWindow_GetBitmap(msg->window), 15);
    msg->stringBuffer = GFL_MessageDataLoadStringBufferNew(msg->messageData, messageId);
    if (msg->wordSet != NULL) {
        StringBuf *stringBuffer = GFL_StringBufCreate(379, msg->heapId);

        GFL_WordSetFormatStringBuffer(msg->wordSet, stringBuffer, msg->stringBuffer);
        GFL_StringBufFree(msg->stringBuffer);
        msg->stringBuffer = stringBuffer;
    }
    PrintQueue_Print(msg->queue, BmpWindow_GetBitmap(msg->window), 0, 0, msg->stringBuffer, msg->font);
    msg->queued = TRUE;
    if (msg->windowType == MB_UTIL_MSG_WINDOW_TALK) {
        TalkMessageWindow_DrawWindowFrame(msg->talkWindow, msg->window, TALKMSG_WINDOW_FRAME_NORMAL);
        GFL_BGSystemLoadScript(msg->messageBg);
    } else {
        BmpWindow_DrawFrame(msg->window, TRUE, 1, 13);
    }
}

void MBUtilMsg_ClearWindow(MBUtilMsg *msg) {
    GFL_BitmapFill(BmpWindow_GetBitmap(msg->window), 0);
    if (msg->windowType == MB_UTIL_MSG_WINDOW_TALK) {
        TalkMessageWindow_ClearWindowFrame(msg->talkWindow, msg->window);
        GFL_BGSystemLoadScript(msg->messageBg);
    } else {
        BmpWindow_ClearFrame(msg->window, TRUE);
    }
    if (msg->waitIcon != NULL) {
        WaitIcon_Free(msg->waitIcon);
        msg->waitIcon = NULL;
    }
}

void MBUtilMsg_CreateWordSet(MBUtilMsg *msg) {
    if (msg->wordSet == NULL) {
        msg->wordSet = GFL_WordSetSystemCreateDefault(msg->heapId);
    }
}

void MBUtilMsg_FreeWordSet(MBUtilMsg *msg) {
    if (msg->wordSet != NULL) {
        GFL_WordSetSystemFree(msg->wordSet);
        msg->wordSet = NULL;
    }
}

void MBUtilMsg_SetNumber(MBUtilMsg *msg, u32 index, s32 number, u32 digits) {
    WordSetNumber(msg->wordSet, index, number, digits, 0, TRUE);
}

void MBUtilMsg_SetNumberZeroPadded(MBUtilMsg *msg, u32 index, s32 number, u32 digits) {
    WordSetNumber(msg->wordSet, index, number, digits, 2, TRUE);
}

void MBUtilMsg_CreateYesNoMenu(MBUtilMsg *msg, u32 pos) {
    AppTaskMenuItem items[2];
    AppTaskMenuInit init;

    items[0].str = GFL_MessageDataLoadStringBufferNew(msg->messageData, 0x12);
    items[1].str = GFL_MessageDataLoadStringBufferNew(msg->messageData, 0x13);
    items[0].color = 0x39e3;
    items[1].color = 0x39e3;
    items[0].type = 0;
    items[1].type = 0;
    init.heapId = msg->heapId;
    init.itemCount = 2;
    init.items = items;
    init.positionType = 0;
    switch (pos) {
    case 0:
        init.x = 24;
        init.y = 6;
        break;
    case 1:
        init.x = 24;
        init.y = 12;
        break;
    case 2:
        init.x = 24;
        init.y = 18;
        break;
    }
    init.width = 8;
    init.height = 3;
    msg->menu = AppTaskMenu_Create(&init, msg->menuResource);
    GFL_StringBufFree(items[0].str);
    GFL_StringBufFree(items[1].str);
}

void MBUtilMsg_FreeMenu(MBUtilMsg *msg) {
    AppTaskMenu_Free(msg->menu);
    msg->menu = NULL;
}

int MBUtilMsg_GetMenuResult(MBUtilMsg *msg) {
    if (AppTaskMenu_IsFlashFinished(msg->menu) == TRUE) {
        return AppTaskMenu_GetCursorPosition(msg->menu) + 1;
    }
    return MB_UTIL_MSG_WAIT;
}

void MBUtilMsg_CreateConfirm(MBUtilMsg *msg, u32 unused) {
    msg->confirmSetup.bg = msg->menuBg;
    msg->confirmSetup.x = 24;
    msg->confirmSetup.y = 13;
    msg->confirmSetup.palette = 14;
    msg->confirmSetup.frameChar = 0;
    msg->confirm = ShopUI_CreateConfirmDialog(&msg->confirmSetup, 1, 13, 0, msg->heapId);
}

void MBUtilMsg_ForgetConfirm(MBUtilMsg *msg) {
    msg->confirm = NULL;
}

int MBUtilMsg_UpdateConfirm(MBUtilMsg *msg) {
    u32 result = ConfirmDialog_Update(msg->confirm);

    if (result == CONFIRM_DIALOG_RESULT_YES) {
        msg->confirm = NULL;
        return MB_UTIL_MSG_YES;
    }
    if (result == BMP_MENU_CANCEL) {
        msg->confirm = NULL;
        return MB_UTIL_MSG_NO;
    }
    return MB_UTIL_MSG_WAIT;
}

void MBUtilMsg_PrintNoWireless(MBUtilMsg *msg, s32 wait) {
    MessageData *messageData =
        GFL_MessageSystemLoadData(FALSE, ARCID_SCRIPT_MESSAGE, SCRIPT_TEXT_GLOBAL_COMMON, msg->heapId);

    if (msg->stream != NULL) {
        PrintStream_Delete(msg->stream);
        msg->stream = NULL;
    }
    msg->mapShown = FALSE;
    msg->showWaitIcon = FALSE;
    if (msg->stringBuffer != NULL) {
        GFL_StringBufFree(msg->stringBuffer);
        msg->stringBuffer = NULL;
    }
    GFL_BitmapFill(BmpWindow_GetBitmap(msg->window), 15);
    msg->stringBuffer =
        GFL_MessageDataLoadStringBufferNew(messageData, GlobalCommon_Text_WirelessCommunicationsTurnedOff);
    msg->stream =
        PrintStream_Create(msg->window, 0, 0, msg->stringBuffer, msg->font, wait, msg->tcbManager, 2, msg->heapId, 15);
    BmpWindow_DrawFrame(msg->window, TRUE, 1, 13);
    GFL_MessageDataFree(messageData);
    if (msg->useKeys == TRUE) {
        AppPrintSystemCommon_Init(&msg->printCommon, APP_PRINT_SYSTEM_COMMON_KEYS | APP_PRINT_SYSTEM_COMMON_TOUCH);
    } else {
        AppPrintSystemCommon_Init(&msg->printCommon, APP_PRINT_SYSTEM_COMMON_TOUCH);
    }
}

MessageData *MBUtilMsg_GetMsgData(MBUtilMsg *msg) {
    return msg->messageData;
}

WordSet *MBUtilMsg_GetWordSet(MBUtilMsg *msg) {
    return msg->wordSet;
}

Font *MBUtilMsg_GetFont(MBUtilMsg *msg) {
    return msg->font;
}

BOOL MBUtilMsg_IsQueueDone(MBUtilMsg *msg) {
    return PrintQueue_IsEmpty(msg->queue);
}

BOOL MBUtilMsg_IsPrintDone(MBUtilMsg *msg) {
    if (msg->stream == NULL) {
        return TRUE;
    }
    return FALSE;
}

void MBUtilMsg_ShowWindow(MBUtilMsg *msg, BOOL shown) {
    msg->mapShown = shown;
    BmpWindow_FlushMap(msg->window);
    GFL_BGSystemLoadScript(msg->messageBg);
}

void MBUtilMsg_SetShowWaitIcon(MBUtilMsg *msg, BOOL show) {
    msg->showWaitIcon = show;
}

static void MBUtilMsg_FreeSubWindow(MBUtilMsg *msg) {
    if (msg->subWindow != NULL) {
        BmpWindow_Free(msg->subWindow);
        msg->subWindow = NULL;
        msg->queuedSubWindow = NULL;
    }
}
