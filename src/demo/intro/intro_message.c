// The ROM names this file intro_msg.c.
#include "types.h"
#include "constants/arc.h"
#include "constants/sound.h"
#include "demo/intro/intro.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_graphics.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/input/input_key.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/task/task_tcb.h"
#include "gfl/task/task_tcb_list.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_app_key_cursor.h"
#include "system/ui/ui_bmp_menu_list.h"
#include "system/ui/ui_bmp_window_frame.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_text_speed.h"
#include "system/ui/ui_time_icon.h"
#include "system/ui/ui_word_set.h"

// The intro's message window and its yes/no menu

typedef struct {
    BmpMenuList *list;
    ListMenuOption *options;
    s32 result;
} IntroMenu;

struct IntroMessage {
    HeapID heapId;
    PrintQueue *printQueue;
    WordSet *wordSet;
    MessageData *messageData;
    Font *font;
    PrintStream *printStream;
    TCBExManager *tcbManager;
    BmpWindow *window;
    KeyCursor *keyCursor;
    IntroMenu menu;
    PrintWindow menuPrint;
    BmpWindow *menuWindow;
    StringBuf *stringBuffer;
    StringBuf *expanded;
    WaitIcon *waitIcon;
};

// The two window frames that IntroMessage_Print draws
#define FRAME_0_CHAR 7
#define FRAME_0_PALETTE 9
#define FRAME_1_CHAR 16
#define FRAME_1_PALETTE 8

#define WINDOW_PALETTE 10
#define STRING_BUFFER_SIZE 1600

IntroMessage *IntroMessage_Create(HeapID heapId) {
    IntroMessage *msg = GFL_HeapAllocate(heapId, sizeof(IntroMessage), TRUE, "intro_msg.c", 129);
    BmpWindow *window;

    msg->heapId = heapId;
    msg->wordSet = GFL_WordSetSystemCreateDefault(heapId);
    msg->printQueue = PrintQueue_CreateDefault(heapId);
    msg->tcbManager = GFL_TCBExManagerCreate(msg->heapId, msg->heapId, 2, 0);
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, 0, WINDOW_PALETTE * 0x20, 0x20, heapId);
    LoadSystemMessageBox(1, FRAME_0_CHAR, FRAME_0_PALETTE, 0, heapId);
    LoadSystemMessageBox(1, FRAME_1_CHAR, FRAME_1_PALETTE, 1, heapId);
    msg->font = GFL_FontCreate(ARCID_FONT, 0, 1, 0, msg->heapId);
    msg->stringBuffer = GFL_StringBufCreate(STRING_BUFFER_SIZE, msg->heapId);
    msg->expanded = GFL_StringBufCreate(STRING_BUFFER_SIZE, msg->heapId);
    msg->menuWindow = BmpWindow_CreateDynamic(1, 22, 13, 9, 4, WINDOW_PALETTE, 1);
    GFL_BitmapFill(BmpWindow_GetBitmap(msg->menuWindow), 0);
    window = msg->menuWindow;
    BmpWindow_FlushChar(window);
    BmpWindow_FlushMap(window);
    GFL_BGSystemQueueScriptLoad(BmpWindow_GetBGIndex(window));
    msg->window = BmpWindow_CreateDynamic(1, 1, 19, 30, 4, WINDOW_PALETTE, 1);
    msg->keyCursor = KeyCursor_Create(15, TRUE, TRUE, msg->heapId);
    msg->waitIcon = WaitIcon_Alloc(msg->heapId);
    return msg;
}

void IntroMessage_Free(IntroMessage *msg) {
    IntroMessage_HideWaitIcon(msg);
    KeyCursor_Free(msg->keyCursor);
    GFL_StringBufFree(msg->stringBuffer);
    GFL_StringBufFree(msg->expanded);
    GFL_FontFree(msg->font);
    if (msg->printStream != NULL) {
        PrintStream_Delete(msg->printStream);
    }
    BmpWindow_Free(msg->window);
    if (msg->menuWindow != NULL) {
        BmpWindow_Free(msg->menuWindow);
    }
    GFL_TCBExManagerFree(msg->tcbManager);
    PrintQueue_Free(msg->printQueue);
    if (msg->messageData != NULL) {
        GFL_MessageDataFree(msg->messageData);
    }
    GFL_WordSetSystemFree(msg->wordSet);
    GFL_HeapFree(msg);
}

void IntroMessage_LoadMessages(IntroMessage *msg, BOOL preload, u16 fileId) {
    if (msg->messageData != NULL) {
        GFL_MessageDataFree(msg->messageData);
    }
    msg->messageData = GFL_MessageSystemLoadData(preload, ARCID_SYSTEM_MESSAGE, fileId, msg->heapId);
}

void IntroMessage_Update(IntroMessage *msg) {
    GFL_TCBExManagerUpdate(msg->tcbManager);
    PrintQueue_Main(msg->printQueue);
}

void IntroMessage_Print(IntroMessage *msg, u32 messageId, BOOL frame) {
    s32 wait = TextSpeed_GetCurrentWait();
    BmpWindow *window = msg->window;

    GFL_BitmapFill(BmpWindow_GetBitmap(window), 15);
    GFL_TextRndUpdateColorIndexLUT(1, 2, 15);
    GFL_MessageDataLoadStringBuffer(msg->messageData, messageId, msg->stringBuffer);
    GFL_WordSetFormatStringBuffer(msg->wordSet, msg->expanded, msg->stringBuffer);
    msg->printStream =
        PrintStream_Create(window, 4, 0, msg->expanded, msg->font, wait, msg->tcbManager, 0xffff, msg->heapId, 15);
    if (!frame) {
        BmpWindow_DrawFrame(window, WINDOW_FRAME_TRANSFER_VBLANK, FRAME_0_CHAR, FRAME_0_PALETTE);
    } else {
        BmpWindow_DrawFrame(window, WINDOW_FRAME_TRANSFER_VBLANK, FRAME_1_CHAR, FRAME_1_PALETTE);
    }
    BmpWindow_FlushChar(window);
    BmpWindow_FlushMap(window);
    GFL_BGSystemQueueScriptLoad(BmpWindow_GetBGIndex(window));
}

void IntroMessage_Clear(IntroMessage *msg) {
    BmpWindow_ClearFrame(msg->window, WINDOW_FRAME_TRANSFER_NOW);
}

u32 IntroMessage_GetPrintState(IntroMessage *msg) {
    if (msg->printStream == NULL) {
        return PRINT_STREAM_DONE;
    }
    return PrintStream_GetState(msg->printStream);
}

// Prints the message on, with A, B or a touch hurrying it and going past its pauses. Returns TRUE once it has ended
BOOL IntroMessage_UpdatePrint(IntroMessage *msg) {
    if (msg->printStream != NULL) {
        KeyCursor_Update(msg->keyCursor, msg->printStream, msg->window);
        switch (PrintStream_GetState(msg->printStream)) {
        case PRINT_STREAM_DONE:
            PrintStream_Delete(msg->printStream);
            msg->printStream = NULL;
            return TRUE;
        case PRINT_STREAM_PAUSED:
            if (GCTX_HIDGetPressedKeys() == PAD_BUTTON_A || GCTX_HIDGetPressedKeys() == PAD_BUTTON_B ||
                GFL_HIDIsTouchPressed()) {
                PrintStream_Continue(msg->printStream);
                GFL_SoundSEPlay(SEQ_SE_MESSAGE);
            }
            break;
        case PRINT_STREAM_RUNNING:
            if ((GCTX_HIDGetHeldKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) || GFL_HIDIsTouchHeld()) {
                PrintStream_SkipWait(msg->printStream, 0);
            }
            break;
        }
        return FALSE;
    }
    return FALSE;
}

static PrintWindow *IntroMessage_InitMenuPrint(IntroMessage *msg, BmpWindow *window) {
    msg->menuPrint.window = window;
    msg->menuPrint.flushPending = FALSE;
    return &msg->menuPrint;
}

void IntroMessage_OpenMenu(IntroMessage *msg, const IntroMenuItem *items, u32 count, BOOL cancelable) {
    IntroMenu *menu;
    BmpWindow *window;
    const IntroMenuItem *item;
    HeapID heapId;
    u32 i;
    BmpMenuListHeader header;

    menu = &msg->menu;
    heapId = msg->heapId;
    window = msg->menuWindow;
    MI_CpuFill8(menu, 0, sizeof(IntroMenu));
    menu->options = ListMenuCore_CreateOptionList(count, heapId);
    for (i = 0; i < count; i++) {
        item = &items[i];
        GFL_MessageDataLoadStringBuffer(msg->messageData, item->message, msg->stringBuffer);
        ListMenuCore_AppendStringBufOption(&menu->options[i], msg->stringBuffer, item->value, heapId);
    }
    MI_CpuFill8(&header, 0, sizeof(BmpMenuListHeader));
    header.options = menu->options;
    header.count = count;
    header.maxShown = 5;
    header.labelX = 0;
    header.itemX = 16;
    header.cursorX = 0;
    header.y = 2;
    header.fgColor = 1;
    header.bgColor = 15;
    header.shadowColor = 2;
    header.letterSpacing = 0;
    header.lineSpacing = 0;
    header.pageSkip = BMP_MENU_LIST_SKIP_LR_KEY;
    header.fontId = 0;
    header.cursorDisplay = BMP_MENU_LIST_CURSOR_SHOW;
    header.work = NULL;
    header.fontSizeX = 16;
    header.fontSizeY = 16;
    header.messageData = NULL;
    header.printWindow = IntroMessage_InitMenuPrint(msg, window);
    header.queue = msg->printQueue;
    header.font = msg->font;
    header.wait = 20;
    menu->list = BmpMenuList_Create(&header, 0, 0, heapId);
    BmpMenuList_LoadCursor(menu->list, heapId);
    BmpWindow_FlushChar(window);
    BmpWindow_FlushMap(window);
    GFL_BGSystemLoadScript(BmpWindow_GetBGIndex(window));
    BmpWindow_DrawFrame(window, WINDOW_FRAME_TRANSFER_VBLANK, FRAME_0_CHAR, FRAME_0_PALETTE);
    if (cancelable) {
        BmpMenuList_SetCancelDisabled(menu->list, 0);
    } else {
        BmpMenuList_SetCancelDisabled(menu->list, 1);
    }
}

void IntroMessage_CloseMenu(IntroMessage *msg) {
    IntroMenu *menu = &msg->menu;

    BmpWindow_ClearFrame(msg->menuWindow, WINDOW_FRAME_TRANSFER_NOW);
    GFL_BitmapFill(BmpWindow_GetBitmap(msg->menuWindow), 0);
    BmpWindow_FlushChar(msg->menuWindow);
    BmpMenuList_Free(msg->menu.list, NULL, NULL);
    ListMenuCore_FreeOptionList(menu->options);
    MI_CpuFill8(menu, 0, sizeof(IntroMenu));
}

void IntroMessage_UpdateMenu(IntroMessage *msg) {
    IntroMenu *menu = &msg->menu;

    menu->result = BmpMenuList_Update(menu->list);
}

u32 IntroMessage_GetMenuResult(IntroMessage *msg, s32 *value) {
    s32 result = msg->menu.result;

    switch (result) {
    case BMP_MENU_LIST_NULL:
        return INTRO_MENU_NONE;
    case BMP_MENU_LIST_CANCEL:
        return INTRO_MENU_CANCELLED;
    }
    if (value != NULL) {
        *value = result;
    }
    return INTRO_MENU_CHOSEN;
}

WordSet *IntroMessage_GetWordSet(IntroMessage *msg) {
    return msg->wordSet;
}

void IntroMessage_ShowWaitIcon(IntroMessage *msg) {
    WaitIcon_Start(msg->waitIcon, GFL_VBlankGetTCBManager(), msg->window, 15, 16);
}

void IntroMessage_HideWaitIcon(IntroMessage *msg) {
    if (msg->waitIcon != NULL) {
        WaitIcon_Free(msg->waitIcon);
        msg->waitIcon = NULL;
    }
}
