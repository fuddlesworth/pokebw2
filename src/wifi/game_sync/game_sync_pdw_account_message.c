// The ROM names this file pdwacc_message.c.
// The Dream World account screens' messages: the message window, an info window, the yes/no menu and the Game Sync
// ID. The name is the ROM's string, from GFL_HeapAllocate's call. Function names are ours.

#include "types.h"
#include "constants/arc.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_graphics.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_button_manager.h"
#include "gfl/input/input_key.h"
#include "gfl/task/task_tcb_list.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/gx.h"
#include "nitro/hw.h"
#include "system/ui/ui_app_task_menu.h"
#include "system/ui/ui_bmp_window_frame.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_text_speed.h"
#include "system/ui/ui_time_icon.h"
#include "system/ui/ui_word_set.h"
#include "text/system/0107.h"
#include "wifi/game_sync/game_sync_pdw_account_message.h"

#define PDW_ACCOUNT_MESSAGE_WIN_MAX 12

struct PdwAccMessage {
    // The frames of the Game Sync ID's window, the info window and the message window, as LoadCursorImageEndOfHeap
    // gives them
    u32 idFrameChars;
    u32 infoFrameChars;
    u32 frameChars;
    u8 unkC[0x10];
    ButtonManager *buttonManager;
    MessageData *messageData;
    WordSet *wordSet;
    Font *font;
    StringBuf *stringBuf;
    StringBuf *tmpBuf;
    u8 unk34[0xc];
    BmpWindow *idWindow;
    BmpWindow *idLabelWindow;
    BmpWindow *messageWindow;
    BmpWindow *infoWindow;
    BmpWindow *wins[PDW_ACCOUNT_MESSAGE_WIN_MAX];
    PrintStream *printStream;
    u32 unk84;
    TCBExManager *tcbManager;
    PrintQueue *printQueue;
    WaitIcon *waitIcon;
    AppTaskMenuItem yesNoItems[2];
    AppTaskMenuResource *menuResource;
    HeapID heapId;
};

static void PdwAccMessage_DeleteButtons(PdwAccMessage *msg);

// The characters of a Game Sync ID, without I, O, 0 and 1
static const u16 sPdwAccIdChars[32] = {
    'A', 'B', 'C', 'D', 'E', 'F', 'G', 'H', 'J', 'K', 'L', 'M', 'N', 'P', 'Q', 'R',
    'S', 'T', 'U', 'V', 'W', 'X', 'Y', 'Z', '2', '3', '4', '5', '6', '7', '8', '9',
};

static void PdwAccMessage_DeleteButtons(PdwAccMessage *msg) {
    if (msg->buttonManager != NULL) {
        GFL_BMN_Delete(msg->buttonManager);
        msg->buttonManager = NULL;
    }
}

PdwAccMessage *PdwAccMessage_Create(HeapID heapId, u32 messageFile) {
    PdwAccMessage *msg = GFL_HeapAllocate(heapId, sizeof(PdwAccMessage), TRUE, "pdwacc_message.c", 153);

    msg->heapId = heapId;
    BmpWindow_InitAllocator(msg->heapId);
    GFL_TextRndInitColorIndexLUT();
    msg->tcbManager = GFL_TCBExManagerCreate(msg->heapId, msg->heapId, 2, 0);
    msg->printQueue = PrintQueue_CreateDefault(msg->heapId);
    msg->stringBuf = GFL_StringBufCreate(400, msg->heapId);
    msg->tmpBuf = GFL_StringBufCreate(400, msg->heapId);
    msg->font = GFL_FontCreate(ARCID_FONT, 0, 0, FALSE, msg->heapId);
    msg->messageData = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, messageFile, msg->heapId);
    msg->wordSet = GFL_WordSetSystemCreateDefault(msg->heapId);
    msg->menuResource = AppTaskMenuResource_Create(5, 9, msg->font, msg->printQueue, msg->heapId);
    msg->idFrameChars = LoadCursorImageEndOfHeap(1, 12, 0, msg->heapId);
    msg->frameChars = LoadCursorImageEndOfHeap(5, 12, 0, msg->heapId);
    msg->infoFrameChars = LoadCursorImageEndOfHeap(6, 12, 0, msg->heapId);
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, PALTYPE_SUB_BG, 11 * 0x20, 0x20, msg->heapId);
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, PALTYPE_MAIN_BG, 11 * 0x20, 0x20, msg->heapId);
    return msg;
}

void PdwAccMessage_Main(PdwAccMessage *msg) {
    GFL_TCBExManagerUpdate(msg->tcbManager);
    PrintQueue_Main(msg->printQueue);
}

void PdwAccMessage_Free(PdwAccMessage *msg) {
    int i;

    GFL_BGSystemFreeCharMemory(1, CHAR_POSITION(msg->idFrameChars), CHAR_SIZE(msg->idFrameChars));
    GFL_BGSystemFreeCharMemory(5, CHAR_POSITION(msg->frameChars), CHAR_SIZE(msg->frameChars));
    GFL_BGSystemFreeCharMemory(6, CHAR_POSITION(msg->infoFrameChars), CHAR_SIZE(msg->infoFrameChars));
    PdwAccMessage_DeleteButtons(msg);
    GFL_TextRndResetColorIndexLUT();
    GFL_MessageDataFree(msg->messageData);
    GFL_FontFree(msg->font);
    GFL_StringBufFree(msg->stringBuf);
    GFL_StringBufFree(msg->tmpBuf);
    GFL_WordSetSystemFree(msg->wordSet);
    AppTaskMenuResource_Free(msg->menuResource);
    PrintQueue_Clear(msg->printQueue);
    PrintQueue_Free(msg->printQueue);
    if (msg->printStream != NULL) {
        PrintStream_Delete(msg->printStream);
    }
    if (msg->waitIcon != NULL) {
        WaitIcon_Free(msg->waitIcon);
        msg->waitIcon = NULL;
    }
    if (msg->idWindow != NULL) {
        BmpWindow_Free(msg->idWindow);
    }
    if (msg->idLabelWindow != NULL) {
        BmpWindow_Free(msg->idLabelWindow);
    }
    if (msg->messageWindow != NULL) {
        BmpWindow_Free(msg->messageWindow);
    }
    if (msg->infoWindow != NULL) {
        BmpWindow_Free(msg->infoWindow);
    }
    for (i = 0; i < PDW_ACCOUNT_MESSAGE_WIN_MAX; i++) {
        if (msg->wins[i] != NULL) {
            BmpWindow_Free(msg->wins[i]);
        }
    }
    GFL_TCBExManagerFree(msg->tcbManager);
    BmpWindow_FreeAllocator();
    GFL_HeapFree(msg);
}

void PdwAccMessage_PrintStream(PdwAccMessage *msg, u32 messageId) {
    BmpWindow *win;

    GFL_MessageDataLoadStringBuffer(msg->messageData, messageId, msg->stringBuf);
    if (msg->messageWindow == NULL) {
        msg->messageWindow = BmpWindow_CreateDynamic(5, 1, 3, 30, 4, 11, TRUE);
    }
    win = msg->messageWindow;
    GFL_BitmapFill(BmpWindow_GetBitmap(win), 15);
    GFL_TextRndUpdateColorIndexLUT(1, 2, 15);
    msg->printStream = PrintStream_Create(win, 0, 0, msg->stringBuf, msg->font, TextSpeed_GetCurrentWait(),
                                          msg->tcbManager, 2, msg->heapId, 15);
    BmpWindow_DrawFrame(win, TRUE, msg->frameChars, 12);
    BmpWindow_FlushChar(win);
    BmpWindow_FlushMap(win);
    GFL_BGSystemQueueScriptLoad(5);
}

void PdwAccMessage_StartWaitIcon(PdwAccMessage *msg) {
    if (msg->waitIcon != NULL) {
        WaitIcon_Free(msg->waitIcon);
        msg->waitIcon = NULL;
    }
    msg->waitIcon = WaitIcon_CreateTCBEx(msg->tcbManager, msg->messageWindow, 15, 16, msg->heapId);
}

// The message goes on only with A
BOOL PdwAccMessage_IsPrintFinished(PdwAccMessage *msg) {
    if (msg->printStream != NULL) {
        switch (PrintStream_GetState(msg->printStream)) {
        case PRINT_STREAM_DONE:
            PrintStream_Delete(msg->printStream);
            msg->printStream = NULL;
            break;
        case PRINT_STREAM_PAUSED:
            if (GCTX_HIDGetPressedKeys() == PAD_BUTTON_A) {
                PrintStream_Continue(msg->printStream);
            }
            break;
        }
        return FALSE;
    }
    return TRUE;
}

void PdwAccMessage_ClearMessage(PdwAccMessage *msg) {
    if (msg->waitIcon != NULL) {
        WaitIcon_Free(msg->waitIcon);
        msg->waitIcon = NULL;
    }
    if (msg->messageWindow != NULL) {
        BmpWindow_ClearFrame(msg->messageWindow, 2);
        BmpWindow_ClearScreen(msg->messageWindow);
        GFL_BGSystemQueueScriptLoad(5);
        BmpWindow_Free(msg->messageWindow);
        msg->messageWindow = NULL;
    }
}

AppTaskMenu *PdwAccMessage_CreateYesNumber(PdwAccMessage *msg, int pos) {
    AppTaskMenuInit init;
    AppTaskMenu *menu;

    init.heapId = msg->heapId;
    init.itemCount = 2;
    init.items = msg->yesNoItems;
    switch (pos) {
    case PDW_ACCOUNT_YESNO_POSITION_UPPER:
        init.x = 32;
        init.y = 14;
        init.positionType = APP_TASKMENU_POSITION_BOTTOM_RIGHT;
        break;
    case PDW_ACCOUNT_YESNO_POSITION_LOWER:
        init.x = 32;
        init.y = 24;
        init.positionType = APP_TASKMENU_POSITION_BOTTOM_RIGHT;
        break;
    }
    init.width = 13;
    init.height = 3;
    msg->yesNoItems[0].str = GFL_StringBufCreate(100, msg->heapId);
    GFL_MessageDataLoadStringBuffer(msg->messageData, Bank0107_Text_Yes, msg->yesNoItems[0].str);
    msg->yesNoItems[0].color = PRINT_COLOR(14, 15, 0);
    msg->yesNoItems[1].str = GFL_StringBufCreate(100, msg->heapId);
    GFL_MessageDataLoadStringBuffer(msg->messageData, Bank0107_Text_No, msg->yesNoItems[1].str);
    msg->yesNoItems[1].color = PRINT_COLOR(14, 15, 0);
    menu = AppTaskMenu_Create(&init, msg->menuResource);
    GFL_StringBufFree(msg->yesNoItems[0].str);
    GFL_StringBufFree(msg->yesNoItems[1].str);
    G2x_SetBlendBrightness_(REG_DB_BLDCNT_ADDR, GX_BLEND_PLANEMASK_BG0 | GX_BLEND_PLANEMASK_OBJ, -8);
    return menu;
}

void PdwAccMessage_PrintInfo(PdwAccMessage *msg, u32 messageId) {
    BmpWindow *win;

    GFL_MessageDataLoadStringBuffer(msg->messageData, messageId, msg->stringBuf);
    if (msg->infoWindow == NULL) {
        msg->infoWindow = BmpWindow_CreateDynamic(6, 1, 3, 30, 16, 11, TRUE);
    }
    win = msg->infoWindow;
    GFL_BitmapFill(BmpWindow_GetBitmap(win), 15);
    GFL_TextRndUpdateColorIndexLUT(1, 2, 15);
    GFL_TextRendererDrawToBitmap(BmpWindow_GetBitmap(win), 0, 0, msg->stringBuf, msg->font);
    BmpWindow_DrawFrame(win, TRUE, msg->infoFrameChars, 12);
    BmpWindow_FlushChar(win);
    BmpWindow_FlushMap(win);
    GFL_BGSystemQueueScriptLoad(6);
}

void PdwAccMessage_ClearInfo(PdwAccMessage *msg) {
    BmpWindow_ClearFrame(msg->infoWindow, 2);
    BmpWindow_ClearScreen(msg->infoWindow);
    GFL_BGSystemQueueScriptLoad(6);
}

void PdwAccMessage_ShowGameSyncId(PdwAccMessage *msg, u32 id, u32 unused) {
    StringBuf *stringBuf = msg->stringBuf;
    // The ID as a signed value, which the code extends to 64 bits
    int value = id;
    u16 crc = getCRC16(&value, 4);
    u16 params[] = { 1 };
    u64 code = value + ((u64)crc << 32);
    int i;
    BmpWindow *win;

    GFL_StringBufClear(stringBuf);
    for (i = 0; i < 10; i++) {
        u16 index = code & 0x1f;

        code >>= 5;
        GFL_StringBufAppend(stringBuf, sPdwAccIdChars[index]);
        GFL_StringCommandBuild(stringBuf, STRCMD_CATEGORY_LAYOUT, STRCMD_LAYOUT_MOVE_X, 1, params);
    }

    if (msg->idWindow == NULL) {
        msg->idWindow = BmpWindow_CreateDynamic(1, 1, 8, 30, 4, 11, TRUE);
    }
    win = msg->idWindow;
    GFL_BitmapFill(BmpWindow_GetBitmap(win), 15);
    GFL_TextRndUpdateColorIndexLUT(1, 2, 15);
    GFL_TextRendererDrawToBitmap(BmpWindow_GetBitmap(win), 0, 0, msg->stringBuf, msg->font);
    BmpWindow_DrawFrame(win, TRUE, msg->idFrameChars, 12);
    BmpWindow_FlushChar(win);
    BmpWindow_FlushMap(win);

    if (msg->idLabelWindow == NULL) {
        msg->idLabelWindow = BmpWindow_CreateDynamic(1, 3, 3, 22, 2, 11, TRUE);
    }
    win = msg->idLabelWindow;
    GFL_TextRndUpdateColorIndexLUT(1, 2, 0);
    GFL_MessageDataLoadStringBuffer(msg->messageData, Bank0107_Text_GameSyncId, msg->stringBuf);
    GFL_TextRendererDrawToBitmap(BmpWindow_GetBitmap(win), 0, 0, msg->stringBuf, msg->font);
    BmpWindow_FlushChar(win);
    BmpWindow_FlushMap(win);
    GFL_BGSystemQueueScriptLoad(5);
}

void PdwAccMessage_ClearGameSyncId(PdwAccMessage *msg) {
    if (msg->idWindow != NULL) {
        BmpWindow_ClearFrame(msg->idWindow, 2);
        BmpWindow_ClearScreen(msg->idWindow);
        BmpWindow_ClearFrame(msg->idLabelWindow, 2);
        BmpWindow_ClearScreen(msg->idLabelWindow);
        BmpWindow_Free(msg->idWindow);
        BmpWindow_Free(msg->idLabelWindow);
        GFL_BGSystemQueueScriptLoad(5);
        msg->idWindow = NULL;
        msg->idLabelWindow = NULL;
    }
}
