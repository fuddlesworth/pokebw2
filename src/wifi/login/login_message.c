// The ROM names this file wifilogin_message.c.
// The Wi-Fi login and logout's messages and menus: a message window printed a character at a time, a title window and
// a yes/no menu. The name is the ROM's string, from GFL_HeapAllocate's call. Function names are ours.

#include "types.h"
#include "constants/arc.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_graphics.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/heap/heap.h"
#include "gfl/task/task_tcb.h"
#include "gfl/task/task_tcb_list.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/hw.h"
#include "system/ui/ui_app_print_system_common.h"
#include "system/ui/ui_app_task_menu.h"
#include "system/ui/ui_bmp_menu.h"
#include "system/ui/ui_bmp_window_frame.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_text_speed.h"
#include "system/ui/ui_time_icon.h"
#include "system/ui/ui_word_set.h"
#include "wifi/login/login_message.h"

#define WIFILOGIN_MESSAGE_TITLE_BG 1

static void WifiLoginMessage_PrintWaitingFrom(WifiLoginMessage *msg, MessageData *messageData, u32 messageNumber);

WifiLoginMessage *WifiLoginMessage_Create(HeapID heapId, u32 bank, u32 style) {
    WifiLoginMessage *msg = GFL_HeapAllocate(heapId, sizeof(WifiLoginMessage), TRUE, "wifilogin_message.c", 135);

    msg->heapId = heapId;
    msg->style = style;
    BmpWindow_InitAllocator(msg->heapId);
    GFL_TextRndInitColorIndexLUT();
    msg->tcbManager = GFL_TCBExManagerCreate(msg->heapId, msg->heapId, 1, 0);
    msg->printQueue = PrintQueue_CreateDefault(msg->heapId);
    msg->stringBuffer = GFL_StringBufCreate(400, msg->heapId);
    msg->font = GFL_FontCreate(ARCID_FONT, 0, 0, FALSE, msg->heapId);
    msg->messageData = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, bank, msg->heapId);
    msg->wordSet = GFL_WordSetSystemCreateDefault(msg->heapId);
    msg->menu.res = AppTaskMenuResource_Create(5, 9, msg->font, msg->printQueue, msg->heapId);
    msg->frameChars = LoadCursorImageEndOfHeap(WifiLoginMessage_GetMessageBG(msg->style), 12, 0, msg->heapId);
    msg->frameCharsOther = LoadCursorImageEndOfHeap(WifiLoginMessage_GetNoticeBG(msg->style), 12, 0, msg->heapId);
    u32 paletteType = PALTYPE_MAIN_BG;

    if (msg->style == WIFILOGIN_MESSAGE_STYLE_PDW_ACCOUNT) {
        paletteType = PALTYPE_SUB_BG;
    }
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, paletteType, 0x160, 0x20, msg->heapId);
    return msg;
}

void WifiLoginMessage_Update(WifiLoginMessage *msg) {
    GFL_TCBExManagerUpdate(msg->tcbManager);
    PrintQueue_Main(msg->printQueue);
}

void WifiLoginMessage_Free(WifiLoginMessage *msg) {
    if (msg->waitIcon != NULL) {
        WaitIcon_Free(msg->waitIcon);
        msg->waitIcon = NULL;
    }
    if (msg->stream != NULL) {
        PrintStream_Delete(msg->stream);
        msg->stream = NULL;
    }
    WifiLoginMessage_ClearTitle(msg);
    GFL_BGSystemFreeCharMemory(WifiLoginMessage_GetMessageBG(msg->style), CHAR_POSITION(msg->frameChars),
                               CHAR_SIZE(msg->frameChars));
    GFL_BGSystemFreeCharMemory(WifiLoginMessage_GetNoticeBG(msg->style), CHAR_POSITION(msg->frameCharsOther),
                               CHAR_SIZE(msg->frameCharsOther));
    GFL_TextRndResetColorIndexLUT();
    GFL_WordSetSystemFree(msg->wordSet);
    GFL_MessageDataFree(msg->messageData);
    GFL_FontFree(msg->font);
    GFL_StringBufFree(msg->stringBuffer);
    AppTaskMenuResource_Free(msg->menu.res);
    GFL_TCBExManagerFree(msg->tcbManager);
    PrintQueue_Clear(msg->printQueue);
    PrintQueue_Free(msg->printQueue);
    if (msg->messageWindow != NULL) {
        BmpWindow_Free(msg->messageWindow);
        msg->messageWindow = NULL;
    }
    if (msg->noticeWindow != NULL) {
        BmpWindow_Free(msg->noticeWindow);
        msg->noticeWindow = NULL;
    }
    BmpWindow_FreeAllocator();
    GFL_HeapFree(msg);
}

void WifiLoginMessage_Print(WifiLoginMessage *msg, u32 messageNumber) {
    WifiLoginMessage_PrintFrom(msg, msg->messageData, messageNumber);
}

// The BG of the message window of a message. The const pointer matters: the style read through it is not shared with
// the plain read that picks y, so it is loaded again before the call, as in the original
static inline u8 WifiLoginMessage_GetMessageBGOf(const WifiLoginMessage *msg) {
    return WifiLoginMessage_GetMessageBG(msg->style);
}

void WifiLoginMessage_PrintFrom(WifiLoginMessage *msg, MessageData *messageData, u32 messageNumber) {
    BmpWindow *window;
    u32 flags;
    u8 y;

    GFL_MessageDataLoadStringBuffer(messageData, messageNumber, msg->stringBuffer);
    y = 1;
    if (msg->style != WIFILOGIN_MESSAGE_STYLE_PDW_ACCOUNT) {
        y = 19;
    }
    if (msg->messageWindow == NULL) {
        msg->messageWindow = BmpWindow_CreateDynamic(WifiLoginMessage_GetMessageBGOf(msg), 1, y, 30, 4, 11, TRUE);
    }
    window = msg->messageWindow;
    GFL_BitmapFill(BmpWindow_GetBitmap(window), 15);
    GFL_TextRndUpdateColorIndexLUT(1, 2, 15);
    flags = APP_PRINT_SYSTEM_COMMON_KEYS;
    if (msg->style == WIFILOGIN_MESSAGE_STYLE_PDW_ACCOUNT) {
        flags = APP_PRINT_SYSTEM_COMMON_KEYS | APP_PRINT_SYSTEM_COMMON_TOUCH;
    }
    AppPrintSystemCommon_Init(&msg->printSystem, flags);
    if (msg->stream != NULL) {
        PrintStream_Delete(msg->stream);
    }
    msg->stream = PrintStream_Create(window, 0, 0, msg->stringBuffer, msg->font, TextSpeed_GetCurrentWait(),
                                     msg->tcbManager, 2, msg->heapId, 15);
    BmpWindow_DrawFrame(window, WINDOW_FRAME_TRANSFER_VBLANK, msg->frameChars, 12);
    BmpWindow_FlushChar(window);
    BmpWindow_FlushMap(window);
    GFL_BGSystemQueueScriptLoad(WifiLoginMessage_GetMessageBGOf(msg));
}

void WifiLoginMessage_PrintWaiting(WifiLoginMessage *msg, u32 messageNumber) {
    WifiLoginMessage_PrintWaitingFrom(msg, msg->messageData, messageNumber);
}

// Prints a message and shows the wait icon on its window
static void WifiLoginMessage_PrintWaitingFrom(WifiLoginMessage *msg, MessageData *messageData, u32 messageNumber) {
    WifiLoginMessage_PrintFrom(msg, messageData, messageNumber);
    if (msg->waitIcon != NULL) {
        WaitIcon_Free(msg->waitIcon);
        msg->waitIcon = NULL;
    }
    msg->waitIcon = WaitIcon_Create(GFL_VBlankGetTCBManager(), msg->messageWindow, 15, 16, msg->heapId);
}

// Whether the message is printed and was continued
BOOL WifiLoginMessage_IsDone(WifiLoginMessage *msg) {
    BOOL done = TRUE;

    if (msg->stream != NULL) {
        done = AppPrintSystemCommon_Update(&msg->printSystem, msg->stream);
        if (done) {
            PrintStream_Delete(msg->stream);
            msg->stream = NULL;
        }
    }
    return done;
}

void WifiLoginMessage_ClearWindow(WifiLoginMessage *msg) {
    if (msg->waitIcon != NULL) {
        WaitIcon_Free(msg->waitIcon);
        msg->waitIcon = NULL;
    }
    if (msg->messageWindow != NULL) {
        BmpWindow_ClearFrame(msg->messageWindow, WINDOW_FRAME_TRANSFER_NONE);
        BmpWindow_ClearScreen(msg->messageWindow);
        GFL_BGSystemQueueScriptLoad(WifiLoginMessage_GetMessageBG(msg->style));
    }
}

// Prints a title in the title window
void WifiLoginMessage_PrintTitle(WifiLoginMessage *msg, u32 messageNumber) {
    BmpWindow *window;

    if (msg->titleWindow == NULL) {
        msg->titleWindow = BmpWindow_CreateDynamic(WIFILOGIN_MESSAGE_TITLE_BG, 4, 7, 24, 2, 11, TRUE);
    }
    window = msg->titleWindow;
    GFL_BitmapFill(BmpWindow_GetBitmap(window), 0);
    GFL_MessageDataLoadStringBuffer(msg->messageData, messageNumber, msg->stringBuffer);
    GFL_TextRendererDrawToBitmapEx(BmpWindow_GetBitmap(window), 0, 0, msg->stringBuffer, msg->font,
                                   PRINT_COLOR(15, 6, 0));
    BmpWindow_FlushChar(window);
    BmpWindow_FlushMap(window);
    GFL_BGSystemQueueScriptLoad(WIFILOGIN_MESSAGE_TITLE_BG);
}

void WifiLoginMessage_ClearTitle(WifiLoginMessage *msg) {
    if (msg->titleWindow != NULL) {
        BmpWindow_ClearScreen(msg->titleWindow);
        BmpWindow_Free(msg->titleWindow);
        msg->titleWindow = NULL;
        GFL_BGSystemQueueScriptLoad(WIFILOGIN_MESSAGE_TITLE_BG);
    }
}

// Creates the yes/no menu: task menu buttons or a confirm dialog, as the style says. layout 0 or 1 puts it higher or
// lower on the screen
WifiLoginMessageMenu *WifiLoginMessage_CreateMenu(WifiLoginMessage *msg, u32 layout, BOOL dimTopScreen, u32 cursorPos) {
    WifiLoginMessageMenu *menu = &msg->menu;

    menu->style = msg->style;
    switch (menu->style) {
    case WIFILOGIN_MESSAGE_STYLE_PDW_ACCOUNT: {
        AppTaskMenuInit init;

        init.heapId = msg->heapId;
        init.itemCount = 2;
        init.items = menu->items;
        switch (layout) {
        case WIFILOGIN_MENU_LAYOUT_HIGH:
            init.x = 32;
            init.y = 13;
            init.positionType = APP_TASKMENU_POSITION_BOTTOM_RIGHT;
            break;
        case WIFILOGIN_MENU_LAYOUT_LOW:
            init.x = 32;
            init.y = 24;
            init.positionType = APP_TASKMENU_POSITION_BOTTOM_RIGHT;
            break;
        }
        init.width = 13;
        init.height = 3;
        menu->items[0].str = GFL_StringBufCreate(100, msg->heapId);
        GFL_MessageDataLoadStringBuffer(msg->messageData, 28, menu->items[0].str);
        menu->items[0].color = PRINT_COLOR(14, 15, 0);
        menu->items[1].str = GFL_StringBufCreate(100, msg->heapId);
        GFL_MessageDataLoadStringBuffer(msg->messageData, 29, menu->items[1].str);
        menu->items[1].color = PRINT_COLOR(14, 15, 0);
        menu->taskMenu = AppTaskMenu_Create(&init, menu->res);
        GFL_StringBufFree(menu->items[0].str);
        GFL_StringBufFree(menu->items[1].str);
        if (dimTopScreen) {
            G2x_SetBlendBrightness_(REG_DB_BLDCNT_ADDR, GX_BLEND_PLANEMASK_BG0 | GX_BLEND_PLANEMASK_OBJ, -8);
        }
        AppTaskMenu_SetCursorPosition(menu->taskMenu, cursorPos);
        break;
    }
    case WIFILOGIN_MESSAGE_STYLE_GAME_SYNC:
        menu->dialog = WifiLoginMessage_CreateConfirmDialog(msg, layout, cursorPos);
        menu->result = BMP_MENU_NULL;
        break;
    }
    return menu;
}

void WifiLoginMessage_FreeMenu(WifiLoginMessageMenu *menu) {
    switch (menu->style) {
    case WIFILOGIN_MESSAGE_STYLE_PDW_ACCOUNT:
        AppTaskMenu_Free(menu->taskMenu);
        break;
    case WIFILOGIN_MESSAGE_STYLE_GAME_SYNC:
        break;
    }
}

void WifiLoginMessage_UpdateMenu(WifiLoginMessageMenu *menu) {
    switch (menu->style) {
    case WIFILOGIN_MESSAGE_STYLE_PDW_ACCOUNT:
        AppTaskMenu_Update(menu->taskMenu);
        break;
    case WIFILOGIN_MESSAGE_STYLE_GAME_SYNC:
        if (!ConfirmDialog_IsPrinted(menu->dialog)) {
            menu->result = BMP_MENU_NULL;
        } else {
            menu->result = ConfirmDialog_Update(menu->dialog);
        }
        break;
    }
}

// Whether the player has answered the yes/no menu
BOOL WifiLoginMessage_IsMenuAnswered(WifiLoginMessageMenu *menu) {
    switch (menu->style) {
    case WIFILOGIN_MESSAGE_STYLE_PDW_ACCOUNT:
        return AppTaskMenu_IsFlashFinished(menu->taskMenu);
    case WIFILOGIN_MESSAGE_STYLE_GAME_SYNC:
        if (menu->result != BMP_MENU_NULL) {
            return TRUE;
        }
        return FALSE;
    default:
        GFL_ASSERT(0);
        return FALSE;
    }
}

// The answer to the yes/no menu, 0 for yes
u8 WifiLoginMessage_GetMenuAnswer(WifiLoginMessageMenu *menu) {
    switch (menu->style) {
    case WIFILOGIN_MESSAGE_STYLE_PDW_ACCOUNT:
        return AppTaskMenu_GetCursorPosition(menu->taskMenu);
    case WIFILOGIN_MESSAGE_STYLE_GAME_SYNC:
        return menu->result;
    default:
        GFL_ASSERT(0);
        return 0;
    }
}

// Prints a message in the window of the notices, which it creates the first time
void WifiLoginMessage_PrintNotice(WifiLoginMessage *msg, u32 messageNumber) {
    StringBuf *formatted;
    BmpWindow *window;

    GFL_MessageDataLoadStringBuffer(msg->messageData, messageNumber, msg->stringBuffer);
    formatted = GFL_StringBufClone(msg->stringBuffer, msg->heapId);
    GFL_WordSetFormatStringBuffer(msg->wordSet, msg->stringBuffer, formatted);
    if (msg->noticeWindow == NULL) {
        msg->noticeWindow = BmpWindow_CreateDynamic(WifiLoginMessage_GetNoticeBG(msg->style), 1, 1, 30, 16, 11, TRUE);
    }
    window = msg->noticeWindow;
    GFL_BitmapFill(BmpWindow_GetBitmap(window), 15);
    GFL_TextRndUpdateColorIndexLUT(1, 2, 15);
    GFL_TextRendererDrawToBitmap(BmpWindow_GetBitmap(window), 0, 0, msg->stringBuffer, msg->font);
    BmpWindow_DrawFrame(window, WINDOW_FRAME_TRANSFER_VBLANK, msg->frameCharsOther, 12);
    BmpWindow_FlushChar(window);
    BmpWindow_FlushMap(window);
    GFL_BGSystemQueueScriptLoad(WifiLoginMessage_GetNoticeBG(msg->style));
    GFL_StringBufFree(formatted);
}

// Clears the window of the notices
void WifiLoginMessage_ClearNotice(WifiLoginMessage *msg) {
    if (msg->noticeWindow != NULL) {
        BmpWindow_ClearFrame(msg->noticeWindow, WINDOW_FRAME_TRANSFER_NONE);
        BmpWindow_ClearScreen(msg->noticeWindow);
        GFL_BGSystemQueueScriptLoad(WifiLoginMessage_GetNoticeBG(msg->style));
    }
}

// The BG of the message window
u8 WifiLoginMessage_GetMessageBG(u32 style) {
    switch (style) {
    case WIFILOGIN_MESSAGE_STYLE_GAME_SYNC:
        return 1;
    case WIFILOGIN_MESSAGE_STYLE_PDW_ACCOUNT:
        return 5;
    default:
        GFL_ASSERT(0);
        return 0;
    }
}

// The BG of the window of the notices
u8 WifiLoginMessage_GetNoticeBG(u32 style) {
    switch (style) {
    case WIFILOGIN_MESSAGE_STYLE_GAME_SYNC:
        return 2;
    case WIFILOGIN_MESSAGE_STYLE_PDW_ACCOUNT:
        return 5;
    default:
        GFL_ASSERT(0);
        return 0;
    }
}

// The confirm dialog of the GSYNC style, with its place on the screen by layout
BmpMenu *WifiLoginMessage_CreateConfirmDialog(WifiLoginMessage *msg, u32 layout, u32 cursorPos) {
    ConfirmDialogSetup setup = { 1, 0, 0, 11, 0 };

    setup.frameChar = msg->frameChars;
    switch (layout) {
    case WIFILOGIN_MENU_LAYOUT_HIGH:
        setup.x = 24;
        setup.y = 13;
        break;
    case WIFILOGIN_MENU_LAYOUT_LOW:
        setup.x = 24;
        setup.y = 19;
        break;
    }
    return ShopUI_CreateConfirmDialog(&setup, setup.frameChar, 12, cursorPos, msg->heapId);
}
