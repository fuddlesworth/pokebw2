#include "types.h"
#include "battle/select/select_app_tool.h"
#include "battle/select/select_bag_bmp.h"
#include "battle/select/select_bag_main.h"
#include "constants/items.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "pml/pml_item.h"
#include "system/ui/ui_bmp_window_frame.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_string_tool.h"
#include "system/ui/ui_text_speed.h"
#include "system/ui/ui_word_set.h"
#include "text/system/battle_bag.h"

// The battle bag's windows and text (overlay 286). The ROM doesn't name this file: b_bag_bmp.c is a guess after the
// ROM's b_bag_main.c and the b_bag_bmp.c of Diamond and Pearl. The names are ours.

#define BATTLE_BAG_COLOR PRINT_COLOR(15, 2, 0)

typedef struct {
    u8 bg;
    u8 x;
    u8 y;
    u8 width;
    u8 height;
    u8 palette;
} BattleBagWindowData;

static void BattleBagBmp_CreateWindows(BattleBagWork *work, u8 page);
static void BattleBagBmp_FreeWindows(BattleBagWork *work);
static void BattleBagBmp_PrintCentered(BattleBagWork *work, u32 windowIdx, u32 messageId, u32 y, u16 color);
static void BattleBagBmp_DrawPocketPage(BattleBagWork *work);
static void BattleBagBmp_PrintSlotName(BattleBagWork *work, u32 index, u32 slot, u32 windowIdx, u32 x, u32 y);
static void BattleBagBmp_PrintSlotCount(BattleBagWork *work, u32 index, u32 slot, u32 windowIdx, u32 x, u32 y,
                                        u32 unused);
static void BattleBagBmp_DrawSlot(BattleBagWork *work, u32 slot);
static void BattleBagBmp_PrintPocketName(BattleBagWork *work);
static void BattleBagBmp_DrawItemPage(BattleBagWork *work);
static void BattleBagBmp_PrintChosenName(BattleBagWork *work, u32 index);
static void BattleBagBmp_PrintDescription(BattleBagWork *work, u32 index);
static void BattleBagBmp_DrawChosenItemPage(BattleBagWork *work);
static void BattleBagBmp_StartMessageStream(BattleBagWork *work);

static const u8 sBattleBagUsePageWindows[] = { BATTLE_BAG_WINDOW_ITEM_NAME, BATTLE_BAG_WINDOW_ITEM_COUNT,
                                               BATTLE_BAG_WINDOW_ITEM_DESCRIPTION, BATTLE_BAG_WINDOW_USE,
                                               BATTLE_BAG_WINDOW_LIST_END };
static const u8 sBattleBagPocketPageWindows[] = {
    BATTLE_BAG_WINDOW_POCKET_HP_PP,        BATTLE_BAG_WINDOW_POCKET_STATUS,   BATTLE_BAG_WINDOW_POCKET_BALLS,
    BATTLE_BAG_WINDOW_POCKET_BATTLE_ITEMS, BATTLE_BAG_WINDOW_LAST_ITEM_LABEL, BATTLE_BAG_WINDOW_LIST_END
};
static const u8 sBattleBagSecondListWindows[] = {
    BATTLE_BAG_WINDOW_LIST_SECOND,     BATTLE_BAG_WINDOW_LIST_SECOND + 1,  BATTLE_BAG_WINDOW_LIST_SECOND + 2,
    BATTLE_BAG_WINDOW_LIST_SECOND + 3, BATTLE_BAG_WINDOW_LIST_SECOND + 4,  BATTLE_BAG_WINDOW_LIST_SECOND + 5,
    BATTLE_BAG_WINDOW_LIST_SECOND + 6, BATTLE_BAG_WINDOW_LIST_SECOND + 7,  BATTLE_BAG_WINDOW_LIST_SECOND + 8,
    BATTLE_BAG_WINDOW_LIST_SECOND + 9, BATTLE_BAG_WINDOW_LIST_SECOND + 10, BATTLE_BAG_WINDOW_LIST_SECOND + 11,
    BATTLE_BAG_WINDOW_POCKET_NAME,     BATTLE_BAG_WINDOW_PAGE_NUMBER,      BATTLE_BAG_WINDOW_LIST_END
};
static const u8 sBattleBagFirstListWindows[] = {
    BATTLE_BAG_WINDOW_LIST_FIRST,     BATTLE_BAG_WINDOW_LIST_FIRST + 1,  BATTLE_BAG_WINDOW_LIST_FIRST + 2,
    BATTLE_BAG_WINDOW_LIST_FIRST + 3, BATTLE_BAG_WINDOW_LIST_FIRST + 4,  BATTLE_BAG_WINDOW_LIST_FIRST + 5,
    BATTLE_BAG_WINDOW_LIST_FIRST + 6, BATTLE_BAG_WINDOW_LIST_FIRST + 7,  BATTLE_BAG_WINDOW_LIST_FIRST + 8,
    BATTLE_BAG_WINDOW_LIST_FIRST + 9, BATTLE_BAG_WINDOW_LIST_FIRST + 10, BATTLE_BAG_WINDOW_LIST_FIRST + 11,
    BATTLE_BAG_WINDOW_POCKET_NAME,    BATTLE_BAG_WINDOW_PAGE_NUMBER,     BATTLE_BAG_WINDOW_LIST_END
};

// By slot, the messages of the item's name and of its count
static const u32 sBattleBagSlotMessages[6][2] = {
    { BattleBag_Text_Empty_3, BattleBag_Text_X },   { BattleBag_Text_Empty_4, BattleBag_Text_X_2 },
    { BattleBag_Text_Empty_5, BattleBag_Text_X_3 }, { BattleBag_Text_Empty_6, BattleBag_Text_X_4 },
    { BattleBag_Text_Empty_7, BattleBag_Text_X_5 }, { BattleBag_Text_Empty_8, BattleBag_Text_X_6 },
};

static const BattleBagWindowData sBattleBagWindowLayouts[BATTLE_BAG_WINDOW_MAX] = {
    { 4, 2, 4, 12, 4, 12 },  { 4, 2, 13, 12, 4, 12 },  { 4, 18, 5, 12, 2, 12 }, { 4, 18, 14, 12, 2, 12 },
    { 4, 6, 21, 18, 2, 12 }, { 5, 1, 1, 14, 3, 12 },   { 5, 8, 4, 5, 3, 12 },   { 5, 17, 1, 14, 3, 12 },
    { 5, 24, 4, 5, 3, 12 },  { 5, 1, 7, 14, 3, 12 },   { 5, 8, 10, 5, 3, 12 },  { 5, 17, 7, 14, 3, 12 },
    { 5, 24, 10, 5, 3, 12 }, { 5, 1, 13, 14, 3, 12 },  { 5, 8, 16, 5, 3, 12 },  { 5, 17, 13, 14, 3, 12 },
    { 5, 24, 16, 5, 3, 12 }, { 5, 1, 1, 14, 3, 12 },   { 5, 8, 4, 5, 3, 12 },   { 5, 17, 1, 14, 3, 12 },
    { 5, 24, 4, 5, 3, 12 },  { 5, 1, 7, 14, 3, 12 },   { 5, 8, 10, 5, 3, 12 },  { 5, 17, 7, 14, 3, 12 },
    { 5, 24, 10, 5, 3, 12 }, { 5, 1, 13, 14, 3, 12 },  { 5, 8, 16, 5, 3, 12 },  { 5, 17, 13, 14, 3, 12 },
    { 5, 24, 16, 5, 3, 12 }, { 5, 11, 19, 10, 5, 12 }, { 5, 21, 20, 5, 3, 12 }, { 5, 7, 4, 12, 2, 12 },
    { 5, 20, 4, 5, 2, 12 },  { 5, 2, 9, 28, 6, 12 },   { 5, 8, 21, 11, 2, 12 },
};

// The message window. Declared after the window table for MWCC's sort to lay the data out in the ROM's order
static const BattleBagWindowData sBattleBagMessageWindowLayout = { 4, 1, 19, 30, 4, 12 };

void BattleBagBmp_Init(BattleBagWork *work) {
    work->messageWindow =
        BmpWindow_CreateDynamic(sBattleBagMessageWindowLayout.bg, sBattleBagMessageWindowLayout.x,
                                sBattleBagMessageWindowLayout.y, sBattleBagMessageWindowLayout.width,
                                sBattleBagMessageWindowLayout.height, sBattleBagMessageWindowLayout.palette, TRUE);
    BattleBagBmp_CreateWindows(work, work->page);
}

// page isn't used: every window is created at once
static void BattleBagBmp_CreateWindows(BattleBagWork *work, u8 page) {
    const BattleBagWindowData *data = sBattleBagWindowLayouts;
    u32 i;

    for (i = 0; i < BATTLE_BAG_WINDOW_MAX; i++) {
        work->windows[i].window =
            BmpWindow_CreateDynamic(data->bg, data->x, data->y, data->width, data->height, data->palette, TRUE);
        data++;
    }
}

static void BattleBagBmp_FreeWindows(BattleBagWork *work) {
    u32 i;

    for (i = 0; i < BATTLE_BAG_WINDOW_MAX; i++) {
        BmpWindow_Free(work->windows[i].window);
    }
}

void BattleBagBmp_Exit(BattleBagWork *work) {
    BattleBagBmp_FreeWindows(work);
    BmpWindow_Free(work->messageWindow);
}

void BattleBagBmp_DrawPage(BattleBagWork *work, u8 page) {
    switch (page) {
    case BATTLE_BAG_PAGE_POCKETS:
        BattleBagBmp_DrawPocketPage(work);
        break;
    case BATTLE_BAG_PAGE_ITEMS:
        BattleBagBmp_DrawItemPage(work);
        break;
    case BATTLE_BAG_PAGE_USE:
        BattleBagBmp_DrawChosenItemPage(work);
        break;
    }
}

static void BattleBagBmp_PrintCentered(BattleBagWork *work, u32 windowIdx, u32 messageId, u32 y, u16 color) {
    BmpWindow *win = work->windows[windowIdx].window;
    StringBuf *str = GFL_MessageDataLoadStringBufferNew(work->messageData, messageId);
    u32 width = GFL_FontGetBlockWidth(str, work->param->font, 0);
    u32 x = (BmpWindow_GetSizeX(win) * 8 - width) / 2;

    PrintWindow_Print(&work->windows[windowIdx], work->printQueue, x, y, str, work->param->font, color);
    GFL_StringBufFree(str);
}

static void BattleBagBmp_DrawPocketPage(BattleBagWork *work) {
    u32 i;

    for (i = 0; i <= 4; i++) {
        GFL_BitmapFill(BmpWindow_GetBitmap(work->windows[i].window), 0);
    }
    BattleBagBmp_PrintCentered(work, BATTLE_BAG_WINDOW_POCKET_HP_PP, BattleBag_Text_HpPp, 0, BATTLE_BAG_COLOR);
    BattleBagBmp_PrintCentered(work, BATTLE_BAG_WINDOW_POCKET_HP_PP, BattleBag_Text_Restore, 16, BATTLE_BAG_COLOR);
    BattleBagBmp_PrintCentered(work, BATTLE_BAG_WINDOW_POCKET_STATUS, BattleBag_Text_Status, 0, BATTLE_BAG_COLOR);
    BattleBagBmp_PrintCentered(work, BATTLE_BAG_WINDOW_POCKET_STATUS, BattleBag_Text_Restore_2, 16, BATTLE_BAG_COLOR);
    BattleBagBmp_PrintCentered(work, BATTLE_BAG_WINDOW_POCKET_BALLS, BattleBag_Text_PokeBalls, 0, BATTLE_BAG_COLOR);
    BattleBagBmp_PrintCentered(work, BATTLE_BAG_WINDOW_POCKET_BATTLE_ITEMS, BattleBag_Text_BattleItems, 0,
                               BATTLE_BAG_COLOR);

    if (work->lastItem != ITEM_NONE) {
        StringBuf *str = GFL_MessageDataLoadStringBufferNew(work->messageData, BattleBag_Text_LastUsedItem);

        PrintWindow_Print(&work->windows[BATTLE_BAG_WINDOW_LAST_ITEM_LABEL], work->printQueue, 0, 0, str,
                          work->param->font, BATTLE_BAG_COLOR);
        GFL_StringBufFree(str);
    } else {
        BmpWindow_FlushChar(work->windows[BATTLE_BAG_WINDOW_LAST_ITEM_LABEL].window);
    }
    work->flushList = sBattleBagPocketPageWindows;
}

// x and y aren't used: the name is centred at y 7
static void BattleBagBmp_PrintSlotName(BattleBagWork *work, u32 index, u32 slot, u32 windowIdx, u32 x, u32 y) {
    BmpWindow *win = work->windows[windowIdx].window;
    StringBuf *tmpl;
    u32 width;
    u32 nameX;

    GFL_BitmapFill(BmpWindow_GetBitmap(win), 0);
    if (work->items[work->pocket][index].item != ITEM_NONE) {
        tmpl = GFL_MessageDataLoadStringBufferNew(work->messageData,
                                                  sBattleBagSlotMessages[slot][BATTLE_BAG_SLOT_MESSAGE_NAME]);
        loadItemNameToStringBuffer(work->wordSet, 0, work->items[work->pocket][index].item);
        GFL_WordSetFormatStringBuffer(work->wordSet, work->stringBuf, tmpl);
        width = GFL_FontGetBlockWidth(work->stringBuf, work->param->font, 0);
        nameX = (BmpWindow_GetSizeX(win) * 8 - width) / 2;
        PrintWindow_Print(&work->windows[windowIdx], work->printQueue, nameX, 7, work->stringBuf, work->param->font,
                          BATTLE_BAG_COLOR);
        GFL_StringBufFree(tmpl);
    } else {
        BmpWindow_FlushChar(win);
    }
}

// x and the last argument aren't used: the count is printed at x 0
static void BattleBagBmp_PrintSlotCount(BattleBagWork *work, u32 index, u32 slot, u32 windowIdx, u32 x, u32 y,
                                        u32 unused) {
    BmpWindow *win = work->windows[windowIdx].window;
    StringBuf *tmpl;

    GFL_BitmapFill(BmpWindow_GetBitmap(win), 0);
    if (work->items[work->pocket][index].count != 0 && work->param->mode != BATTLE_BAG_MODE_SHOOTER) {
        tmpl = GFL_MessageDataLoadStringBufferNew(work->messageData,
                                                  sBattleBagSlotMessages[slot][BATTLE_BAG_SLOT_MESSAGE_COUNT]);
        WordSetNumber(work->wordSet, 0, work->items[work->pocket][index].count, 3, NUMBER_PAD_NONE, TRUE);
        GFL_WordSetFormatStringBuffer(work->wordSet, work->stringBuf, tmpl);
        PrintWindow_Print(&work->windows[windowIdx], work->printQueue, 0, y, work->stringBuf, work->param->font,
                          BATTLE_BAG_COLOR);
        GFL_StringBufFree(tmpl);
    } else {
        BmpWindow_FlushChar(win);
    }
}

static void BattleBagBmp_DrawSlot(BattleBagWork *work, u32 slot) {
    u32 index = work->param->pages[work->pocket] * BATTLE_BAG_ITEMS_PER_PAGE;
    u32 windowIdx = BATTLE_BAG_WINDOW_LIST_FIRST;

    if (work->listBuf != 0) {
        windowIdx = BATTLE_BAG_WINDOW_LIST_SECOND;
    }
    BattleBagBmp_PrintSlotName(work, slot + index, slot, windowIdx + slot * 2, 0, 0);
    BattleBagBmp_PrintSlotCount(work, slot + index, slot, windowIdx + 1 + slot * 2, 0, 4, 0);
}

void BattleBagBmp_DrawSlots(BattleBagWork *work) {
    u16 i;

    GFL_BGSystemFillScriptArea(5, 0, 0, 0, 32, 19, 17);
    for (i = 0; i < 6; i++) {
        BattleBagBmp_DrawSlot(work, i);
    }
    if (work->listBuf == 0) {
        work->flushList = sBattleBagFirstListWindows;
    } else {
        work->flushList = sBattleBagSecondListWindows;
    }
    work->listBuf ^= 1;
}

void BattleBagBmp_PrintPageNumber(BattleBagWork *work) {
    BmpWindow *win = work->windows[BATTLE_BAG_WINDOW_PAGE_NUMBER].window;
    GFLBitmap *bitmap = BmpWindow_GetBitmap(win);
    StringBuf *str;
    u32 slashWidth;
    u32 x;
    u32 pageWidth;

    GFL_BitmapFill(bitmap, 0);
    str = GFL_MessageDataLoadStringBufferNew(work->messageData, BattleBag_Text_Empty_10);
    slashWidth = GFL_FontGetBlockWidth(str, work->param->font, 0);
    x = (BmpWindow_GetSizeX(win) * 8 - slashWidth) / 2;
    PrintQueue_PrintColor(work->printQueue, bitmap, x, 4, str, work->param->font, BATTLE_BAG_COLOR);
    GFL_StringBufFree(str);

    str = GFL_MessageDataLoadStringBufferNew(work->messageData, BattleBag_Text_Empty_11);
    WordSetNumber(work->wordSet, 0, work->lastPage[work->pocket] + 1, 2, NUMBER_PAD_NONE, TRUE);
    GFL_WordSetFormatStringBuffer(work->wordSet, work->stringBuf, str);
    PrintQueue_PrintColor(work->printQueue, bitmap, x + slashWidth, 4, work->stringBuf, work->param->font,
                          BATTLE_BAG_COLOR);
    GFL_StringBufFree(str);

    str = GFL_MessageDataLoadStringBufferNew(work->messageData, BattleBag_Text_Empty_12);
    WordSetNumber(work->wordSet, 0, work->param->pages[work->pocket] + 1, 2, NUMBER_PAD_NONE, TRUE);
    GFL_WordSetFormatStringBuffer(work->wordSet, work->stringBuf, str);
    pageWidth = GFL_FontGetBlockWidth(work->stringBuf, work->param->font, 0);
    PrintWindow_Print(&work->windows[BATTLE_BAG_WINDOW_PAGE_NUMBER], work->printQueue, x - pageWidth, 4,
                      work->stringBuf, work->param->font, BATTLE_BAG_COLOR);
    GFL_StringBufFree(str);
}

static void BattleBagBmp_PrintPocketName(BattleBagWork *work) {
    GFL_BitmapFill(BmpWindow_GetBitmap(work->windows[BATTLE_BAG_WINDOW_POCKET_NAME].window), 0);
    if (work->param->mode != BATTLE_BAG_MODE_SHOOTER) {
        switch (work->pocket) {
        case BATTLE_BAG_POCKET_HP_PP:
            BattleBagBmp_PrintCentered(work, BATTLE_BAG_WINDOW_POCKET_NAME, BattleBag_Text_HpPp_2, 4, BATTLE_BAG_COLOR);
            BattleBagBmp_PrintCentered(work, BATTLE_BAG_WINDOW_POCKET_NAME, BattleBag_Text_Restore_3, 20,
                                       BATTLE_BAG_COLOR);
            break;
        case BATTLE_BAG_POCKET_STATUS:
            BattleBagBmp_PrintCentered(work, BATTLE_BAG_WINDOW_POCKET_NAME, BattleBag_Text_Status_2, 4,
                                       BATTLE_BAG_COLOR);
            BattleBagBmp_PrintCentered(work, BATTLE_BAG_WINDOW_POCKET_NAME, BattleBag_Text_Restore_4, 20,
                                       BATTLE_BAG_COLOR);
            break;
        case BATTLE_BAG_POCKET_BALLS:
            BattleBagBmp_PrintCentered(work, BATTLE_BAG_WINDOW_POCKET_NAME, BattleBag_Text_PokeBalls_2, 12,
                                       BATTLE_BAG_COLOR);
            break;
        case BATTLE_BAG_POCKET_BATTLE_ITEMS:
            BattleBagBmp_PrintCentered(work, BATTLE_BAG_WINDOW_POCKET_NAME, BattleBag_Text_BattleItems_2, 12,
                                       BATTLE_BAG_COLOR);
            break;
        }
    } else {
        BmpWindow_FlushChar(work->windows[BATTLE_BAG_WINDOW_POCKET_NAME].window);
    }
}

static void BattleBagBmp_DrawItemPage(BattleBagWork *work) {
    BattleBagBmp_DrawSlots(work);
    BattleBagBmp_PrintPocketName(work);
    BattleBagBmp_PrintPageNumber(work);
}

static void BattleBagBmp_PrintChosenName(BattleBagWork *work, u32 index) {
    BmpWindow *win = work->windows[BATTLE_BAG_WINDOW_ITEM_NAME].window;
    StringBuf *tmpl = GFL_MessageDataLoadStringBufferNew(work->messageData, BattleBag_Text_Empty_3);

    loadItemNameToStringBuffer(work->wordSet, 0, work->items[work->pocket][index].item);
    GFL_WordSetFormatStringBuffer(work->wordSet, work->stringBuf, tmpl);
    GFL_BitmapFill(BmpWindow_GetBitmap(win), 0);
    PrintWindow_Print(&work->windows[BATTLE_BAG_WINDOW_ITEM_NAME], work->printQueue, 0, 0, work->stringBuf,
                      work->param->font, BATTLE_BAG_COLOR);
    GFL_StringBufFree(tmpl);
}

static void BattleBagBmp_PrintDescription(BattleBagWork *work, u32 index) {
    StringBuf *str = GFL_StringBufCreate(130, work->param->heapId);

    setItemDescriptionTextToStringBuffer(str, work->items[work->pocket][index].item, work->param->heapId);
    PrintWindow_Print(&work->windows[BATTLE_BAG_WINDOW_ITEM_DESCRIPTION], work->printQueue, 4, 0, str,
                      work->param->font, BATTLE_BAG_COLOR);
    GFL_StringBufFree(str);
}

static void BattleBagBmp_DrawChosenItemPage(BattleBagWork *work) {
    u32 i;
    s16 row;
    s16 page;

    for (i = 31; i <= 34; i++) {
        GFL_BitmapFill(BmpWindow_GetBitmap(work->windows[i].window), 0);
    }
    row = work->param->rows[work->pocket];
    page = work->param->pages[work->pocket];
    BattleBagBmp_PrintChosenName(work, row + page * BATTLE_BAG_ITEMS_PER_PAGE);
    BattleBagBmp_PrintSlotCount(work, row + page * BATTLE_BAG_ITEMS_PER_PAGE, 0, BATTLE_BAG_WINDOW_ITEM_COUNT, 0, 0, 0);
    BattleBagBmp_PrintDescription(work, row + page * BATTLE_BAG_ITEMS_PER_PAGE);
    BattleBagBmp_PrintCentered(work, BATTLE_BAG_WINDOW_USE, BattleBag_Text_Use, 0, BATTLE_BAG_COLOR);
    work->flushList = sBattleBagUsePageWindows;
}

void BattleBagBmp_OpenMessage(BattleBagWork *work) {
    BmpWindow_DrawFrame(work->messageWindow, WINDOW_FRAME_TRANSFER_NONE, 1, 11);
    GFL_BitmapFill(BmpWindow_GetBitmap(work->messageWindow), 15);
    BattleBagBmp_StartMessageStream(work);
}

static void BattleBagBmp_StartMessageStream(BattleBagWork *work) {
    GFL_TextRndUpdateColorIndexLUT(1, 2, 0);
    work->printStream = PrintStream_Create(work->messageWindow, 0, 0, work->stringBuf, work->param->font,
                                           TextSpeed_GetCurrentWait(), work->tcbExManager, 10, work->param->heapId, 15);
    BmpWindow_Transfer(work->messageWindow);
}

void BattleBagBmp_FlushWindows(BattleBagWork *work) {
    BattleAppTool_FlushPrintWindows(work->windows, work->printQueue, BATTLE_BAG_WINDOW_MAX);
}

void BattleBagBmp_TransferPage(BattleBagWork *work) {
    BattleAppTool_QueueWindowScreens(work->windows, work->flushList);
}
