// The ROM names this file gsync_message.c.
// Game Sync's messages: the message window, the info window below it, the yes/no menu and the Game Sync ID's text.
// The name is the ROM's string, from GFL_HeapAllocate's call. Function names are ours.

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
#include "gfl/task/task_tcb_list.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/hw.h"
#include "system/ui/ui_app_key_cursor.h"
#include "system/ui/ui_app_print_system_common.h"
#include "system/ui/ui_app_task_menu.h"
#include "system/ui/ui_bmp_window_frame.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_text_speed.h"
#include "system/ui/ui_time_icon.h"
#include "system/ui/ui_word_set.h"
#include "text/system/game_sync_menu.h"
#include "wifi/game_sync/game_sync_message.h"

#define GAME_SYNC_MESSAGE_WIN_MAX 12

struct GameSyncMessage {
    u32 unk0;
    // The frames of the info window and the message window, as LoadCursorImageEndOfHeap gives them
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
    KeyCursor *keyCursor;
    BmpWindow *messageWindow;
    BmpWindow *infoWindow;
    BmpWindow *wins[GAME_SYNC_MESSAGE_WIN_MAX];
    WaitIcon *waitIcon;
    PrintStream *printStream;
    TCBExManager *tcbManager;
    PrintQueue *printQueue;
    AppTaskMenuItem yesNoItems[2];
    AppTaskMenuResource *menuResource;
    AppPrintSystemCommon printCommon;
    HeapID heapId;
};

static void GameSyncMessage_DeleteButtons(GameSyncMessage *msg);

// The characters of a Game Sync ID, without I, O, 0 and 1
static const u16 sGameSyncIdChars[32] = {
    'A', 'B', 'C', 'D', 'E', 'F', 'G', 'H', 'J', 'K', 'L', 'M', 'N', 'P', 'Q', 'R',
    'S', 'T', 'U', 'V', 'W', 'X', 'Y', 'Z', '2', '3', '4', '5', '6', '7', '8', '9',
};

static void GameSyncMessage_DeleteButtons(GameSyncMessage *msg) {
    if (msg->buttonManager != NULL) {
        GFL_BMN_Delete(msg->buttonManager);
        msg->buttonManager = NULL;
    }
}

GameSyncMessage *GameSyncMessage_Create(HeapID heapId, u32 messageFile) {
    GameSyncMessage *msg = GFL_HeapAllocate(heapId, sizeof(GameSyncMessage), TRUE, "gsync_message.c", 150);

    msg->heapId = heapId;
    msg->wordSet = GFL_WordSetSystemCreateDefault(msg->heapId);
    BmpWindow_InitAllocator(msg->heapId);
    GFL_TextRndInitColorIndexLUT();
    msg->tcbManager = GFL_TCBExManagerCreate(msg->heapId, msg->heapId, 2, 0);
    msg->printQueue = PrintQueue_CreateDefault(msg->heapId);
    msg->stringBuf = GFL_StringBufCreate(400, msg->heapId);
    msg->tmpBuf = GFL_StringBufCreate(400, msg->heapId);
    msg->font = GFL_FontCreate(ARCID_FONT, 0, 0, FALSE, msg->heapId);
    msg->messageData = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, messageFile, msg->heapId);
    msg->keyCursor = KeyCursor_Create(15, TRUE, TRUE, msg->heapId);
    msg->menuResource = AppTaskMenuResource_Create(5, 9, msg->font, msg->printQueue, msg->heapId);
    msg->frameChars = LoadCursorImageEndOfHeap(5, 12, 0, msg->heapId);
    msg->infoFrameChars = LoadCursorImageEndOfHeap(6, 12, 0, msg->heapId);
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, PALTYPE_SUB_BG, 11 * 0x20, 0x20, msg->heapId);
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, PALTYPE_MAIN_BG, 11 * 0x20, 0x20, msg->heapId);
    return msg;
}

void GameSyncMessage_Main(GameSyncMessage *msg) {
    GFL_TCBExManagerUpdate(msg->tcbManager);
    PrintQueue_Main(msg->printQueue);
}

void GameSyncMessage_Free(GameSyncMessage *msg) {
    int i;

    GameSyncMessage_ClearMessage(msg);
    if (msg->messageWindow != NULL) {
        BmpWindow_Free(msg->messageWindow);
    }
    if (msg->infoWindow != NULL) {
        BmpWindow_Free(msg->infoWindow);
    }
    for (i = 0; i < GAME_SYNC_MESSAGE_WIN_MAX; i++) {
        if (msg->wins[i] != NULL) {
            BmpWindow_Free(msg->wins[i]);
        }
    }
    GFL_BGSystemFreeCharMemory(5, CHAR_POSITION(msg->frameChars), CHAR_SIZE(msg->frameChars));
    GFL_BGSystemFreeCharMemory(6, CHAR_POSITION(msg->infoFrameChars), CHAR_SIZE(msg->infoFrameChars));
    GameSyncMessage_DeleteButtons(msg);
    KeyCursor_Free(msg->keyCursor);
    GFL_WordSetSystemFree(msg->wordSet);
    GFL_TextRndResetColorIndexLUT();
    GFL_MessageDataFree(msg->messageData);
    GFL_FontFree(msg->font);
    GFL_StringBufFree(msg->stringBuf);
    GFL_StringBufFree(msg->tmpBuf);
    AppTaskMenuResource_Free(msg->menuResource);
    PrintQueue_Clear(msg->printQueue);
    PrintQueue_Free(msg->printQueue);
    GFL_TCBExManagerFree(msg->tcbManager);
    BmpWindow_FreeAllocator();
    GFL_HeapFree(msg);
}

void GameSyncMessage_PrintLoaded(GameSyncMessage *msg, BOOL now) {
    BmpWindow *win;

    if (msg->messageWindow == NULL) {
        msg->messageWindow = BmpWindow_CreateDynamic(5, 1, 1, 30, 4, 11, TRUE);
    }
    win = msg->messageWindow;
    GFL_BitmapFill(BmpWindow_GetBitmap(win), 15);
    GFL_TextRndUpdateColorIndexLUT(1, 2, 15);
    if (now) {
        GFL_TextRendererDrawToBitmap(BmpWindow_GetBitmap(win), 0, 0, msg->stringBuf, msg->font);
    } else {
        msg->printStream = PrintStream_Create(win, 0, 0, msg->stringBuf, msg->font, TextSpeed_GetCurrentWait(),
                                              msg->tcbManager, 2, msg->heapId, 15);
        AppPrintSystemCommon_Init(&msg->printCommon, APP_PRINT_SYSTEM_COMMON_KEYS | APP_PRINT_SYSTEM_COMMON_TOUCH);
    }
    BmpWindow_DrawFrame(win, TRUE, msg->frameChars, 12);
    BmpWindow_FlushChar(win);
    BmpWindow_FlushMap(win);
    GFL_BGSystemQueueScriptLoad(5);
}

void GameSyncMessage_PrintStream(GameSyncMessage *msg, u32 messageId) {
    GFL_MessageDataLoadStringBuffer(msg->messageData, messageId, msg->stringBuf);
    GameSyncMessage_PrintLoaded(msg, FALSE);
}

void GameSyncMessage_Print(GameSyncMessage *msg, u32 messageId) {
    GFL_MessageDataLoadStringBuffer(msg->messageData, messageId, msg->stringBuf);
    GameSyncMessage_PrintLoaded(msg, TRUE);
}

void GameSyncMessage_FormatPokemonNumber(GameSyncMessage *msg, u32 messageId, s32 number, PartyPkm *pkm) {
    GFL_MessageDataLoadStringBuffer(msg->messageData, messageId, msg->tmpBuf);
    loadPokemonNicknameToStringBuffer(msg->wordSet, 0, pkm);
    WordSetNumber(msg->wordSet, 1, number, 3, 1, TRUE);
    GFL_WordSetFormatStringBuffer(msg->wordSet, msg->stringBuf, msg->tmpBuf);
}

BOOL GameSyncMessage_IsPrintFinished(GameSyncMessage *msg) {
    if (msg->printStream != NULL) {
        KeyCursor_Update(msg->keyCursor, msg->printStream, msg->messageWindow);
        if (!AppPrintSystemCommon_Update(&msg->printCommon, msg->printStream)) {
            return FALSE;
        }
        PrintStream_Delete(msg->printStream);
        msg->printStream = NULL;
    }
    return TRUE;
}

void GameSyncMessage_ClearMessage(GameSyncMessage *msg) {
    if (msg->waitIcon != NULL) {
        WaitIcon_Free(msg->waitIcon);
        msg->waitIcon = NULL;
    }
    if (msg->printStream != NULL) {
        PrintStream_Delete(msg->printStream);
        msg->printStream = NULL;
    }
    if (msg->messageWindow != NULL) {
        BmpWindow_ClearFrame(msg->messageWindow, 2);
        BmpWindow_ClearScreen(msg->messageWindow);
        GFL_BGSystemQueueScriptLoad(5);
    }
}

AppTaskMenu *GameSyncMessage_CreateYesNumber(GameSyncMessage *msg, int pos) {
    AppTaskMenuInit init;
    AppTaskMenu *menu;

    init.heapId = msg->heapId;
    init.itemCount = 2;
    init.items = msg->yesNoItems;
    switch (pos) {
    case GAME_SYNC_YESNO_POSITION_UPPER:
        init.x = 32;
        init.y = 12;
        init.positionType = APP_TASKMENU_POSITION_BOTTOM_RIGHT;
        break;
    case GAME_SYNC_YESNO_POSITION_LOWER:
        init.x = 32;
        init.y = 24;
        init.positionType = APP_TASKMENU_POSITION_BOTTOM_RIGHT;
        break;
    }
    init.width = 13;
    init.height = 3;
    msg->yesNoItems[0].str = GFL_StringBufCreate(100, msg->heapId);
    GFL_MessageDataLoadStringBuffer(msg->messageData, GameSyncMenu_Text_Yes, msg->yesNoItems[0].str);
    msg->yesNoItems[0].color = PRINT_COLOR(14, 15, 0);
    msg->yesNoItems[1].str = GFL_StringBufCreate(100, msg->heapId);
    GFL_MessageDataLoadStringBuffer(msg->messageData, GameSyncMenu_Text_No, msg->yesNoItems[1].str);
    msg->yesNoItems[1].color = PRINT_COLOR(14, 15, 0);
    menu = AppTaskMenu_Create(&init, msg->menuResource);
    GFL_StringBufFree(msg->yesNoItems[0].str);
    GFL_StringBufFree(msg->yesNoItems[1].str);
    G2x_SetBlendBrightness_(REG_DB_BLDCNT_ADDR, GX_BLEND_PLANEMASK_BG0 | GX_BLEND_PLANEMASK_BG3, -8);
    return menu;
}

void GameSyncMessage_LoadString(GameSyncMessage *msg, u32 messageId) {
    GFL_MessageDataLoadStringBuffer(msg->messageData, messageId, msg->stringBuf);
}

void GameSyncMessage_PrintInfoAt(GameSyncMessage *msg, int y, int height) {
    BmpWindow *win;

    if (msg->infoWindow != NULL) {
        BmpWindow_Free(msg->infoWindow);
    }
    win = BmpWindow_CreateDynamic(6, 1, y, 30, height, 11, TRUE);
    msg->infoWindow = win;
    GFL_BitmapFill(BmpWindow_GetBitmap(win), 15);
    GFL_TextRndUpdateColorIndexLUT(1, 2, 15);
    GFL_TextRendererDrawToBitmap(BmpWindow_GetBitmap(win), 0, 0, msg->stringBuf, msg->font);
    BmpWindow_DrawFrame(win, TRUE, msg->infoFrameChars, 12);
    BmpWindow_FlushChar(win);
    BmpWindow_FlushMap(win);
    GFL_BGSystemQueueScriptLoad(6);
}

void GameSyncMessage_PrintInfo(GameSyncMessage *msg) {
    BmpWindow *win;

    if (msg->infoWindow != NULL) {
        BmpWindow_Free(msg->infoWindow);
    }
    win = BmpWindow_CreateDynamic(6, 1, 9, 30, 6, 11, TRUE);
    msg->infoWindow = win;
    GFL_BitmapFill(BmpWindow_GetBitmap(win), 15);
    GFL_TextRndUpdateColorIndexLUT(1, 2, 15);
    GFL_TextRendererDrawToBitmap(BmpWindow_GetBitmap(win), 0, 0, msg->stringBuf, msg->font);
    BmpWindow_DrawFrame(win, TRUE, msg->infoFrameChars, 12);
    BmpWindow_FlushChar(win);
    BmpWindow_FlushMap(win);
    GFL_BGSystemQueueScriptLoad(6);
}

void GameSyncMessage_ClearInfo(GameSyncMessage *msg) {
    BmpWindow_ClearFrame(msg->infoWindow, 2);
    BmpWindow_ClearScreen(msg->infoWindow);
    GFL_BGSystemQueueScriptLoad(6);
}

void GameSyncMessage_StartWaitIcon(GameSyncMessage *msg) {
    if (msg->waitIcon != NULL) {
        WaitIcon_Free(msg->waitIcon);
        msg->waitIcon = NULL;
    }
    msg->waitIcon = WaitIcon_CreateTCBEx(msg->tcbManager, msg->messageWindow, 15, 16, msg->heapId);
}

void GameSyncMessage_FormatGameSyncId(GameSyncMessage *msg, u32 id) {
    StringBuf *stringBuf = msg->stringBuf;
    // The ID as a signed value, which the code extends to 64 bits
    int value = id;
    u16 crc = getCRC16(&value, 4);
    u16 params[] = { 1 };
    u64 code = value + ((u64)crc << 32);
    int i;

    GFL_StringBufClear(stringBuf);
    for (i = 0; i < 10; i++) {
        u16 index = code & 0x1f;

        code >>= 5;
        GFL_StringBufAppend(stringBuf, sGameSyncIdChars[index]);
        GFL_StringCommandBuild(stringBuf, STRCMD_CATEGORY_LAYOUT, STRCMD_LAYOUT_MOVE_X, 1, params);
    }
}
