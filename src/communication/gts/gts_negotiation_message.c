// The ROM names this file gtsnego_message.c.
// GTS Negotiations' messages: the top screen's message window, the lower screen's menus with their labels and touch
// buttons, the names of the list of people of the Pal Pad, and the partner's name, trades, place and greeting. The
// name is the ROM's string, from GFL_HeapAllocate's call. Function names are ours.

#include "types.h"
#include "communication/gts/gts_negotiation_local.h"
#include "constants/arc.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_button_manager.h"
#include "gfl/input/input_key.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/input/input_ui.h"
#include "gfl/task/task_tcb_list.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/gx.h"
#include "pml/pml_country_region.h"
#include "system/easy_chat/easy_chat_draw.h"
#include "system/player/player_my_status.h"
#include "system/save_data/save_data_unity_tower.h"
#include "system/ui/ui_app_task_menu.h"
#include "system/ui/ui_bmp_window_frame.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_word_set.h"
#include "text/system/gts_negotiation.h"

#define GTS_NEGOTIATION_LABEL_COUNT 12

// The colors of the buttons' text
#define GTS_NEGOTIATION_MENU_COLOR PRINT_COLOR(14, 15, 0)
#define GTS_NEGOTIATION_BUTTON_COLOR PRINT_COLOR(14, 15, 3)

struct GtsNegotiationMessage {
    // The frame characters, loaded at the end of BG 6 and of BG 1
    u32 subFrameChars;
    u32 mainFrameChars;
    // The touch buttons of the lower screen's menu
    ButtonMan *buttons;
    MsgData *msgData;
    WordSet *wordSet;
    Font *font;
    StrBuf *stringBuffer;
    StrBuf *messageStringBuffer;
    StrBuf *formatStringBuffer;
    // The labels of the search's settings
    int levelLabel;
    int myKindLabel;
    int wantKindLabel;
    BmpWin *messageWin;
    BmpWin *unk34;
    BmpWin *labels[GTS_NEGOTIATION_LABEL_COUNT];
    BmpWin *titleWin;
    BmpWin *friendWins[GTS_NEGOTIATION_LIST_ROWS];
    // The partner's windows
    BmpWin *locationWindow;
    BmpWin *phraseWindow;
    BmpWin *tradesLabelWindow;
    BmpWin *tradesWindow;
    BmpWin *headingWindow;
    BmpWin *nameWin;
    PrintStream *stream;
    TCBExManager *tcbManager;
    PrintQueue *printQueue;
    AppTaskMenuItem items[2];
    AppTaskMenuRes *menuRes;
    AppTaskMenuWin *cancelButton;
    HeapID heapId;
    PMSDraw *pmsDraw;
};

static void GtsNegotiationMessage_FreeButtons(GtsNegotiationMessage *msg);

// The messages of the level ranges and of the kinds of Pokémon
static u16 sGtsNegotiationMessageLevels[] = {
    GtsNegotiation_Text_AnyKind,
    GtsNegotiation_Text_Lv1Through49,
    GtsNegotiation_Text_Lv50,
    GtsNegotiation_Text_Lv51Through100,
};

static u16 sGtsNegotiationMessageKinds[] = {
    GtsNegotiation_Text_AnyKind_2, GtsNegotiation_Text_Cool,    GtsNegotiation_Text_Cute,
    GtsNegotiation_Text_Scary,     GtsNegotiation_Text_Strange,
};

// The main menu's buttons
static const TouchRect sGtsNegotiationMessageMainRects[] = {
    { 56, 80, 64, 192 },
    { 104, 128, 64, 192 },
    { TOUCH_RECT_END, 0, 0, 0 },
};

// The arrows of the search's settings, left then right of each
static const TouchRect sGtsNegotiationMessageSearchRects[] = {
    { 43, 69, 83, 109 },    { 43, 69, 227, 253 },   { 83, 109, 107, 133 },       { 83, 109, 227, 253 },
    { 123, 149, 107, 133 }, { 123, 149, 227, 253 }, { TOUCH_RECT_END, 0, 0, 0 },
};

static void GtsNegotiationMessage_FreeButtons(GtsNegotiationMessage *msg) {
    if (msg->buttons != NULL) {
        GFL_BMN_Delete(msg->buttons);
        msg->buttons = NULL;
    }
}

GtsNegotiationMessage *GtsNegotiationMessage_Create(HeapID heapId, u32 bank) {
    GtsNegotiationMessage *msg =
        GFL_HeapAllocate(heapId, sizeof(GtsNegotiationMessage), TRUE, "gtsnego_message.c", 169);

    msg->heapId = heapId;
    BmpWin_InitAllocator(msg->heapId);
    GFL_TextRndInitColorIndexLUT();
    msg->tcbManager = GFL_TCBExMgrCreate(msg->heapId, msg->heapId, 1, 0);
    msg->printQueue = PrintQueue_CreateDefault(msg->heapId);
    msg->messageStringBuffer = GFL_StrBufCreate(240, msg->heapId);
    msg->stringBuffer = GFL_StrBufCreate(240, msg->heapId);
    msg->formatStringBuffer = GFL_StrBufCreate(240, msg->heapId);
    msg->font = GFL_FontCreate(ARCID_FONT, 0, 0, FALSE, msg->heapId);
    msg->msgData = GFL_MsgSysLoadData(FALSE, ARCID_SYSTEM_MESSAGE, bank, msg->heapId);
    msg->wordSet = GFL_WordSetSystemCreate(6, 64, msg->heapId);
    msg->menuRes = AppTaskMenuRes_Create(5, 9, msg->font, msg->printQueue, msg->heapId);
    msg->mainFrameChars = LoadCursorImageEndOfHeap(1, 12, 0, msg->heapId);
    msg->subFrameChars = LoadCursorImageEndOfHeap(6, 12, 0, msg->heapId);
    GFL_BGSysLoadNCLRDefault(ARCID_FONT, 5, PALTYPE_SUB_BG, 0x160, 0x20, msg->heapId);
    GFL_BGSysLoadNCLRDefault(ARCID_FONT, 5, PALTYPE_MAIN_BG, 0x160, 0x20, msg->heapId);
    return msg;
}

void GtsNegotiationMessage_Update(GtsNegotiationMessage *msg) {
    GFL_TextRndUpdateColorIndexLUT(1, 2, 15);
    GFL_TCBExMgrUpdate(msg->tcbManager);
    PrintQueue_Main(msg->printQueue);
    if (msg->cancelButton != NULL) {
        AppTaskMenuWin_Update(msg->cancelButton);
    }
    if (msg->pmsDraw != NULL) {
        PMSDraw_Main(msg->pmsDraw);
    }
}

void GtsNegotiationMessage_Free(GtsNegotiationMessage *msg) {
    int i;

    GFL_BGSysFreeCharMemory(1, CHAR_POS(msg->mainFrameChars), CHAR_SIZE(msg->mainFrameChars));
    GFL_BGSysFreeCharMemory(6, CHAR_POS(msg->subFrameChars), CHAR_SIZE(msg->subFrameChars));
    GtsNegotiationMessage_FreeButtons(msg);
    GFL_TextRndResetColorIndexLUT();
    GFL_MsgDataFree(msg->msgData);
    GFL_FontFree(msg->font);
    GFL_StrBufFree(msg->stringBuffer);
    GFL_StrBufFree(msg->messageStringBuffer);
    GFL_StrBufFree(msg->formatStringBuffer);
    GtsNegotiationMessage_FreeEasyChatDraw(msg);
    if (msg->stream != NULL) {
        PrintStream_Delete(msg->stream);
        msg->stream = NULL;
    }
    GFL_WordSetSystemFree(msg->wordSet);
    if (msg->cancelButton != NULL) {
        AppTaskMenuWin_Free(msg->cancelButton);
        msg->cancelButton = NULL;
    }
    AppTaskMenuRes_Free(msg->menuRes);
    GFL_TCBExMgrFree(msg->tcbManager);
    PrintQueue_Clear(msg->printQueue);
    PrintQueue_Free(msg->printQueue);
    if (msg->messageWin != NULL) {
        BmpWin_Free(msg->messageWin);
    }
    if (msg->locationWindow != NULL) {
        BmpWin_Free(msg->locationWindow);
    }
    if (msg->nameWin != NULL) {
        BmpWin_Free(msg->nameWin);
    }
    if (msg->tradesWindow != NULL) {
        BmpWin_Free(msg->tradesWindow);
    }
    if (msg->tradesLabelWindow != NULL) {
        BmpWin_Free(msg->tradesLabelWindow);
    }
    if (msg->headingWindow != NULL) {
        BmpWin_Free(msg->headingWindow);
    }
    if (msg->phraseWindow != NULL) {
        BmpWin_Free(msg->phraseWindow);
    }
    if (msg->unk34 != NULL) {
        BmpWin_Free(msg->unk34);
    }
    if (msg->titleWin != NULL) {
        BmpWin_Free(msg->titleWin);
    }
    for (i = 0; i < GTS_NEGOTIATION_LABEL_COUNT; i++) {
        if (msg->labels[i] != NULL) {
            BmpWin_Free(msg->labels[i]);
        }
    }
    for (i = 0; i < GTS_NEGOTIATION_LIST_ROWS; i++) {
        if (msg->friendWins[i] != NULL) {
            BmpWin_Free(msg->friendWins[i]);
        }
    }
    BmpWin_FreeAllocator();
    GFL_HeapFree(msg);
}

void GtsNegotiationMessage_Print(GtsNegotiationMessage *msg, u32 msgNo) {
    BmpWin *window;

    GFL_MsgDataLoadStrbuf(msg->msgData, msgNo, msg->messageStringBuffer);
    if (msg->messageWin == NULL) {
        msg->messageWin = BmpWin_CreateDynamic(1, 1, 19, 30, 4, 11, TRUE);
    }
    window = msg->messageWin;
    GFL_BitmapFill(BmpWin_GetBitmap(window), 15);
    GFL_TextRndUpdateColorIndexLUT(1, 2, 15);
    GFL_TextRendererDrawToBitmap(BmpWin_GetBitmap(window), 0, 0, msg->messageStringBuffer, msg->font);
    BmpWin_DrawFrame(window, WINFRAME_TRANSFER_VBLANK, msg->mainFrameChars, 12);
    BmpWin_FlushChar(window);
    BmpWin_FlushMap(window);
    GFL_BGSysQueueScrLoad(1);
}

void GtsNegotiationMessage_PrintShort(GtsNegotiationMessage *msg, u32 msgNo) {
    BmpWin *window;

    GFL_MsgDataLoadStrbuf(msg->msgData, msgNo, msg->stringBuffer);
    if (msg->messageWin == NULL) {
        msg->messageWin = BmpWin_CreateDynamic(1, 1, 21, 30, 2, 11, TRUE);
    }
    window = msg->messageWin;
    GFL_BitmapFill(BmpWin_GetBitmap(window), 15);
    GFL_TextRndUpdateColorIndexLUT(1, 2, 15);
    GFL_TextRendererDrawToBitmap(BmpWin_GetBitmap(window), 0, 0, msg->stringBuffer, msg->font);
    BmpWin_DrawFrame(window, WINFRAME_TRANSFER_VBLANK, msg->mainFrameChars, 12);
    BmpWin_FlushChar(window);
    BmpWin_FlushMap(window);
    GFL_BGSysQueueScrLoad(1);
}

// Whether no message is being printed a character at a time, which A continues
BOOL GtsNegotiationMessage_IsDone(GtsNegotiationMessage *msg) {
    if (msg->stream != NULL) {
        switch (PrintStream_GetState(msg->stream)) {
        case PRINT_STREAM_DONE:
            PrintStream_Delete(msg->stream);
            msg->stream = NULL;
            break;
        case PRINT_STREAM_PAUSED:
            if (GCTX_HIDGetPressedKeys() == PAD_BUTTON_A) {
                PrintStream_Continue(msg->stream);
            }
            break;
        }
        return FALSE;
    }
    return TRUE;
}

void GtsNegotiationMessage_ClearWindow(GtsNegotiationMessage *msg) {
    if (msg->messageWin != NULL) {
        BmpWin_ClearFrame(msg->messageWin, WINFRAME_TRANSFER_NONE);
        BmpWin_ClearScreen(msg->messageWin);
        GFL_BGSysQueueScrLoad(1);
        BmpWin_Free(msg->messageWin);
        msg->messageWin = NULL;
    }
}

AppTaskMenu *GtsNegotiationMessage_CreateYesNumber(GtsNegotiationMessage *msg, u32 layout) {
    AppTaskMenuInit init;
    AppTaskMenu *menu;

    init.heapId = msg->heapId;
    init.itemCount = NELEMS(msg->items);
    init.items = msg->items;
    switch (layout) {
    case GTS_NEGOTIATION_MENU_HIGH:
        init.x = 32;
        init.y = 14;
        init.posType = APP_TASKMENU_POS_BOTTOM_RIGHT;
        break;
    case GTS_NEGOTIATION_MENU_LOW:
        init.x = 32;
        init.y = 24;
        init.posType = APP_TASKMENU_POS_BOTTOM_RIGHT;
        break;
    }
    init.width = 13;
    init.height = 3;
    msg->items[0].str = GFL_StrBufCreate(100, msg->heapId);
    GFL_MsgDataLoadStrbuf(msg->msgData, GtsNegotiation_Text_Yes, msg->items[0].str);
    msg->items[0].color = GTS_NEGOTIATION_MENU_COLOR;
    msg->items[1].str = GFL_StrBufCreate(100, msg->heapId);
    GFL_MsgDataLoadStrbuf(msg->msgData, GtsNegotiation_Text_No, msg->items[1].str);
    msg->items[1].color = GTS_NEGOTIATION_MENU_COLOR;
    menu = AppTaskMenu_Create(&init, msg->menuRes);
    GFL_StrBufFree(msg->items[0].str);
    GFL_StrBufFree(msg->items[1].str);
    return menu;
}

void GtsNegotiationMessage_UpdateButtons(GtsNegotiationMessage *msg) {
    GFL_BMN_Main(msg->buttons);
}

void GtsNegotiationMessage_FreeLabels(GtsNegotiationMessage *msg) {
    int i;

    for (i = 0; i < GTS_NEGOTIATION_LABEL_COUNT; i++) {
        if (msg->labels[i] != NULL) {
            BmpWin_Free(msg->labels[i]);
            msg->labels[i] = NULL;
        }
    }
    GFL_TextRndUpdateColorIndexLUT(1, 2, 0);
}

// Adds a label of a line on a BG, returning which it is
int GtsNegotiationMessage_AddLabel(GtsNegotiationMessage *msg, u32 msgNo, int x, int y, int width, int bg) {
    int i;

    for (i = 0; i < GTS_NEGOTIATION_LABEL_COUNT; i++) {
        if (msg->labels[i] == NULL) {
            BmpWin *window;

            msg->labels[i] = BmpWin_CreateDynamic(bg, x, y, width, 2, 11, TRUE);
            window = msg->labels[i];
            GFL_BitmapFill(BmpWin_GetBitmap(window), 0);
            GFL_MsgDataLoadStrbuf(msg->msgData, msgNo, msg->stringBuffer);
            GFL_TextRendererDrawToBitmap(BmpWin_GetBitmap(window), 2, 2, msg->stringBuffer, msg->font);
            BmpWin_FlushChar(window);
            BmpWin_FlushMap(window);
            return i;
        }
    }
    return 0;
}

int GtsNegotiationMessage_AddMenuLabel(GtsNegotiationMessage *msg, u32 msgNo, int x, int y) {
    return GtsNegotiationMessage_AddLabel(msg, msgNo, x, y, 20, 6);
}

void GtsNegotiationMessage_SetLabel(GtsNegotiationMessage *msg, u32 msgNo, int label) {
    BmpWin *window = msg->labels[label];

    if (window != NULL) {
        GFL_BitmapFill(BmpWin_GetBitmap(window), 0);
        GFL_MsgDataLoadStrbuf(msg->msgData, msgNo, msg->stringBuffer);
        GFL_TextRendererDrawToBitmap(BmpWin_GetBitmap(window), 2, 2, msg->stringBuffer, msg->font);
        BmpWin_FlushChar(window);
    }
}

void GtsNegotiationMessage_QueueLabelsLoad(GtsNegotiationMessage *msg) {
    GFL_BGSysQueueScrLoad(6);
}

void GtsNegotiationMessage_ClearLabels(GtsNegotiationMessage *msg) {
    int i;

    for (i = 0; i < GTS_NEGOTIATION_LABEL_COUNT; i++) {
        if (msg->labels[i] != NULL) {
            GFL_BGSysQueueScrLoad(BmpWin_GetBGIndex(msg->labels[i]));
            BmpWin_ClearFrame(msg->labels[i], WINFRAME_TRANSFER_NONE);
            BmpWin_ClearScreen(msg->labels[i]);
        }
    }
}

void GtsNegotiationMessage_ShowMainMenu(GtsNegotiationMessage *msg, ButtonManCallback callback, void *work) {
    GtsNegotiationMessage_FreeLabels(msg);
    GtsNegotiationMessage_AddLabel(msg, GtsNegotiation_Text_TradeAnyone, 8, 7, 16, 6);
    GtsNegotiationMessage_AddLabel(msg, GtsNegotiation_Text_TradeRendezvous, 8, 13, 16, 6);
    GtsNegotiationMessage_QueueLabelsLoad(msg);
    GtsNegotiationMessage_FreeButtons(msg);
    msg->buttons = GFL_BMN_Create(sGtsNegotiationMessageMainRects, callback, work, msg->heapId);
}

void GtsNegotiationMessage_ShowSearchMenu(GtsNegotiationMessage *msg, ButtonManCallback callback, void *work, int level,
                                          int myKind, int wantKind) {
    GtsNegotiationMessage_FreeLabels(msg);
    GFL_TextRndUpdateColorIndexLUT(15, 2, 0);
    GtsNegotiationMessage_AddMenuLabel(msg, GtsNegotiation_Text_TradeWanted, 0, 0);
    GFL_TextRndUpdateColorIndexLUT(15, 2, 0);
    GtsNegotiationMessage_AddMenuLabel(msg, GtsNegotiation_Text_Level, 3, 6);
    GtsNegotiationMessage_AddMenuLabel(msg, GtsNegotiation_Text_Want, 1, 11);
    GtsNegotiationMessage_AddMenuLabel(msg, GtsNegotiation_Text_Have, 1, 16);
    GFL_TextRndUpdateColorIndexLUT(1, 2, 0);
    msg->levelLabel = GtsNegotiationMessage_AddMenuLabel(msg, sGtsNegotiationMessageLevels[level], 13, 6);
    msg->myKindLabel = GtsNegotiationMessage_AddMenuLabel(msg, sGtsNegotiationMessageKinds[myKind], 16, 11);
    msg->wantKindLabel = GtsNegotiationMessage_AddMenuLabel(msg, sGtsNegotiationMessageKinds[wantKind], 16, 16);
    GtsNegotiationMessage_QueueLabelsLoad(msg);
    GtsNegotiationMessage_FreeButtons(msg);
    msg->buttons = GFL_BMN_Create(sGtsNegotiationMessageSearchRects, callback, work, msg->heapId);
}

void GtsNegotiationMessage_SetLevel(GtsNegotiationMessage *msg, int level) {
    GtsNegotiationMessage_SetLabel(msg, sGtsNegotiationMessageLevels[level], msg->levelLabel);
}

void GtsNegotiationMessage_SetMyKind(GtsNegotiationMessage *msg, int kind) {
    GtsNegotiationMessage_SetLabel(msg, sGtsNegotiationMessageKinds[kind], msg->myKindLabel);
}

void GtsNegotiationMessage_SetWantKind(GtsNegotiationMessage *msg, int kind) {
    GtsNegotiationMessage_SetLabel(msg, sGtsNegotiationMessageKinds[kind], msg->wantKindLabel);
}

void GtsNegotiationMessage_HideMenu(GtsNegotiationMessage *msg) {
    GtsNegotiationMessage_FreeButtons(msg);
}

// A button as wide as its text, centered
AppTaskMenuWin *GtsNegotiationMessage_CreateButton(GtsNegotiationMessage *msg, u32 msgNo) {
    AppTaskMenuWin *button;
    int width;

    msg->items[0].str = GFL_StrBufCreate(100, msg->heapId);
    GFL_MsgDataLoadStrbuf(msg->msgData, msgNo, msg->items[0].str);
    msg->items[0].color = GTS_NEGOTIATION_BUTTON_COLOR;
    msg->items[0].type = 0;
    width = ((int)GFL_FontGetBlockWidth(msg->items[0].str, msg->font, 0) + 32) / 16;
    button =
        AppTaskMenuWin_CreateEx(msg->menuRes, &msg->items[0], 16 - width, 21, width * 2, 3, FALSE, TRUE, msg->heapId);
    GFL_StrBufFree(msg->items[0].str);
    return button;
}

void GtsNegotiationMessage_PrintHeading(GtsNegotiationMessage *msg, u32 msgNo) {
    BmpWin *window;

    GFL_MsgDataLoadStrbuf(msg->msgData, msgNo, msg->stringBuffer);
    if (msg->headingWindow == NULL) {
        msg->headingWindow = BmpWin_CreateDynamic(1, 1, 13, 14, 3, 4, TRUE);
    }
    window = msg->headingWindow;
    GFL_BitmapFill(BmpWin_GetBitmap(window), 0);
    GFL_TextRndUpdateColorIndexLUT(15, 14, 0);
    GFL_TextRendererDrawToBitmap(BmpWin_GetBitmap(window), 2, 3, msg->stringBuffer, msg->font);
    BmpWin_FlushChar(window);
    BmpWin_FlushMap(window);
}

// Prints where the partner lives, or nowhere when the place is not a valid one
void GtsNegotiationMessage_PrintLocation(GtsNegotiationMessage *msg, PlayerInfo *partner) {
    BmpWin *window;
    u8 country = UnityTowerVisitor_GetCountry(partner);
    u8 province = UnityTowerVisitor_GetProvince(partner);
    u8 validCountry = Country_GetValidCountry(country, province, TrainerInfo_GetRegion(partner));
    u8 validProvince = Country_GetValidRegion(country, province, TrainerInfo_GetRegion(partner));

    if (country == validCountry && province == validProvince) {
        loadCountryToStrbuf(msg->wordSet, 0, UnityTowerVisitor_GetCountry(partner));
        loadCountryAreaToStrbuf(msg->wordSet, 1, UnityTowerVisitor_GetCountry(partner),
                                UnityTowerVisitor_GetProvince(partner));
    } else {
        loadCountryToStrbuf(msg->wordSet, 0, 0);
        loadCountryAreaToStrbuf(msg->wordSet, 1, 0, 0);
    }
    GFL_MsgDataLoadStrbuf(msg->msgData, GtsNegotiation_Text_Empty_3, msg->formatStringBuffer);
    GFL_WordSetFormatStrbuf(msg->wordSet, msg->stringBuffer, msg->formatStringBuffer);
    if (msg->locationWindow == NULL) {
        msg->locationWindow = BmpWin_CreateDynamic(1, 1, 15, 30, 5, 11, TRUE);
    }
    window = msg->locationWindow;
    GFL_BitmapFill(BmpWin_GetBitmap(window), 0);
    GFL_TextRndUpdateColorIndexLUT(15, 2, 0);
    GFL_TextRendererDrawToBitmap(BmpWin_GetBitmap(window), 5, 5, msg->stringBuffer, msg->font);
    BmpWin_FlushChar(window);
    BmpWin_FlushMap(window);
    GFL_BGSysQueueScrLoad(1);
}

void GtsNegotiationMessage_ClearLocation(GtsNegotiationMessage *msg) {
    if (msg->locationWindow != NULL) {
        GFL_BitmapFill(BmpWin_GetBitmap(msg->locationWindow), 0);
        BmpWin_FlushChar(msg->locationWindow);
        BmpWin_ClearScreen(msg->locationWindow);
        GFL_BGSysQueueScrLoad(1);
        BmpWin_Free(msg->locationWindow);
        msg->locationWindow = NULL;
    }
}

// Prints a person's name, ID and country in a row of the list
int GtsNegotiationMessage_PrintFriend(GtsNegotiationMessage *msg, PlayerInfo *friend, int row) {
    BmpWin *window;

    if (msg->friendWins[row] == NULL) {
        msg->friendWins[row] = BmpWin_CreateDynamic(6, 6, row * 6 + 1, 24, 4, 11, TRUE);
    }
    window = msg->friendWins[row];
    GFL_BitmapFill(BmpWin_GetBitmap(window), 0);
    GFL_StrBufClear(msg->formatStringBuffer);
    GFL_StrBufClear(msg->stringBuffer);
    copyVarForText(msg->wordSet, 0, friend);
    WordSetNumber(msg->wordSet, 1, getTrainerID(friend), 5, 2, TRUE);
    loadCountryToStrbuf(msg->wordSet, 2, UnityTowerVisitor_GetCountry(friend));
    GFL_MsgDataLoadStrbuf(msg->msgData, GtsNegotiation_Text_Id, msg->formatStringBuffer);
    GFL_WordSetFormatStrbuf(msg->wordSet, msg->stringBuffer, msg->formatStringBuffer);
    GFL_TextRndUpdateColorIndexLUT(15, 2, 0);
    GFL_TextRendererDrawToBitmap(BmpWin_GetBitmap(window), 0, 0, msg->stringBuffer, msg->font);
    BmpWin_FlushChar(window);
    BmpWin_FlushMap(window);
    return 0;
}

// The list's title, and the first people in the rows on the screen
void GtsNegotiationMessage_ShowFriendList(GtsNegotiationMessage *msg, GameData *gameData) {
    int i = 0;

    GFL_TextRndUpdateColorIndexLUT(15, 2, 0);
    GtsNegotiationMessage_AddLabel(msg, GtsNegotiation_Text_SelectRendezvous, 0, 0, 20, 5);
    for (; i < GTS_NEGOTIATION_LIST_SHOWN; i++) {
        PlayerInfo *friend = GtsNegotiation_GetFriend(gameData, i);

        if (friend != NULL) {
            GtsNegotiationMessage_PrintFriend(msg, friend, i + 2);
        }
    }
    GFL_BGSysQueueScrLoad(5);
}

void GtsNegotiationMessage_PrintLastFriend(GtsNegotiationMessage *msg, GameData *gameData, int index) {
    GtsNegotiationMessage_PrintFriend(msg, GtsNegotiation_GetFriend(gameData, index), GTS_NEGOTIATION_LIST_ROWS - 1);
    GFL_BGSysQueueScrLoad(6);
}

// Moves the names a row up, the first row's going away
void GtsNegotiationMessage_ShiftFriendsUp(GtsNegotiationMessage *msg) {
    int i;

    if (msg->friendWins[0] != NULL) {
        BmpWin_Free(msg->friendWins[0]);
        msg->friendWins[0] = NULL;
    }
    for (i = 1; i < GTS_NEGOTIATION_LIST_ROWS; i++) {
        if (msg->friendWins[i] != NULL) {
            BmpWin_SetPosY(msg->friendWins[i], BmpWin_GetPosY(msg->friendWins[i]) - 6);
            BmpWin_FlushMap(msg->friendWins[i]);
        }
    }
    GFL_BGSysQueueScrLoad(6);
    for (i = 0; i < GTS_NEGOTIATION_LIST_ROWS - 1; i++) {
        msg->friendWins[i] = msg->friendWins[i + 1];
    }
    msg->friendWins[GTS_NEGOTIATION_LIST_ROWS - 1] = NULL;
}

void GtsNegotiationMessage_PrintFriends(GtsNegotiationMessage *msg, GameData *gameData, int top) {
    int i;

    for (i = 0; i < GTS_NEGOTIATION_LIST_ROWS; i++) {
        if (i + top >= 0) {
            PlayerInfo *friend = GtsNegotiation_GetFriend(gameData, i + top);

            if (friend != NULL) {
                GtsNegotiationMessage_PrintFriend(msg, friend, i);
            }
        }
    }
    GFL_BGSysQueueScrLoad(6);
}

void GtsNegotiationMessage_PrintFirstFriend(GtsNegotiationMessage *msg, GameData *gameData, int index) {
    GtsNegotiationMessage_PrintFriend(msg, GtsNegotiation_GetFriend(gameData, index), 0);
    GFL_BGSysQueueScrLoad(6);
}

// Moves the names a row down, the last row's going away
void GtsNegotiationMessage_ShiftFriendsDown(GtsNegotiationMessage *msg) {
    int i;

    if (msg->friendWins[GTS_NEGOTIATION_LIST_ROWS - 1] != NULL) {
        BmpWin_Free(msg->friendWins[GTS_NEGOTIATION_LIST_ROWS - 1]);
        msg->friendWins[GTS_NEGOTIATION_LIST_ROWS - 1] = NULL;
    }
    for (i = 0; i < GTS_NEGOTIATION_LIST_ROWS; i++) {
        if (msg->friendWins[i] != NULL) {
            BmpWin_SetPosY(msg->friendWins[i], BmpWin_GetPosY(msg->friendWins[i]) + 6);
            BmpWin_FlushMap(msg->friendWins[i]);
        }
    }
    GFL_BGSysQueueScrLoad(6);
    for (i = GTS_NEGOTIATION_LIST_ROWS - 1; i > 0; i--) {
        msg->friendWins[i] = msg->friendWins[i - 1];
    }
    msg->friendWins[0] = NULL;
}

AppTaskMenu *GtsNegotiationMessage_CreateConfirm(GtsNegotiationMessage *msg, u32 layout) {
    AppTaskMenuInit init;
    AppTaskMenu *menu;

    init.heapId = msg->heapId;
    init.itemCount = NELEMS(msg->items);
    init.items = msg->items;
    switch (layout) {
    case GTS_NEGOTIATION_MENU_HIGH:
        init.x = 32;
        init.y = 14;
        init.posType = APP_TASKMENU_POS_BOTTOM_RIGHT;
        break;
    case GTS_NEGOTIATION_MENU_LOW:
        init.x = 32;
        init.y = 24;
        init.posType = APP_TASKMENU_POS_BOTTOM_RIGHT;
        break;
    }
    init.width = 13;
    init.height = 3;
    msg->items[0].str = GFL_StrBufCreate(100, msg->heapId);
    GFL_MsgDataLoadStrbuf(msg->msgData, GtsNegotiation_Text_Yes_2, msg->items[0].str);
    msg->items[0].color = GTS_NEGOTIATION_MENU_COLOR;
    msg->items[0].type = 0;
    msg->items[1].str = GFL_StrBufCreate(100, msg->heapId);
    GFL_MsgDataLoadStrbuf(msg->msgData, GtsNegotiation_Text_Cancel_2, msg->items[1].str);
    msg->items[1].color = GTS_NEGOTIATION_MENU_COLOR;
    msg->items[1].type = 0;
    menu = AppTaskMenu_Create(&init, msg->menuRes);
    GFL_StrBufFree(msg->items[0].str);
    GFL_StrBufFree(msg->items[1].str);
    return menu;
}

void GtsNegotiationMessage_FreeMenu(AppTaskMenu *menu) {
    if (menu != NULL) {
        G2_BlendNone();
        AppTaskMenu_Free(menu);
    }
}

void GtsNegotiationMessage_CreateEasyChatDraw(GtsNegotiationMessage *msg, GtsNegotiationDisplay *disp) {
    if (msg->pmsDraw == NULL) {
        msg->pmsDraw = PMSDraw_Create(GtsNegotiationDisplay_GetCellActorUnit(disp), CLACT_VRAM_MAIN, msg->printQueue,
                                      msg->font, 8, 4, msg->heapId);
    }
}

void GtsNegotiationMessage_FreeEasyChatDraw(GtsNegotiationMessage *msg) {
    if (msg->pmsDraw != NULL) {
        PMSDraw_Delete(msg->pmsDraw);
        msg->pmsDraw = NULL;
    }
}

void GtsNegotiationMessage_PrintPhrase(GtsNegotiationMessage *msg, PMSData *phrase) {
    PMSDrawPos pos = { 5, 5 };
    BmpWin *window;

    if (msg->phraseWindow == NULL) {
        msg->phraseWindow = BmpWin_CreateDynamic(1, 1, 15, 30, 5, 11, TRUE);
    }
    window = msg->phraseWindow;
    GFL_BitmapFill(BmpWin_GetBitmap(window), 0);
    GFL_TextRndUpdateColorIndexLUT(15, 2, 0);
    PMSDraw_SetBackColor(msg->pmsDraw, 0);
    PMSDraw_SetColor(msg->pmsDraw, PRINT_COLOR(15, 2, 0));
    PMSDraw_PrintEx(msg->pmsDraw, window, phrase, 0, &pos);
    BmpWin_FlushChar(window);
    BmpWin_FlushMap(window);
    GFL_BGSysQueueScrLoad(1);
}

void GtsNegotiationMessage_PrintTitle(GtsNegotiationMessage *msg, u32 msgNo) {
    BmpWin *window;

    GFL_MsgDataLoadStrbuf(msg->msgData, msgNo, msg->stringBuffer);
    if (msg->titleWin == NULL) {
        msg->titleWin = BmpWin_CreateDynamic(1, 0, 0, 14, 2, 11, TRUE);
    }
    window = msg->titleWin;
    GFL_BitmapFill(BmpWin_GetBitmap(window), 0);
    GFL_TextRndUpdateColorIndexLUT(15, 2, 0);
    GFL_TextRendererDrawToBitmap(BmpWin_GetBitmap(window), 2, 2, msg->stringBuffer, msg->font);
    BmpWin_FlushChar(window);
    BmpWin_FlushMap(window);
    GFL_BGSysQueueScrLoad(1);
}

// The search's cancel button
static const TouchRect sGtsNegotiationMessageCancelRect[] = {
    { 160, 192, 80, 176 },
    { TOUCH_RECT_END, 0, 0, 0 },
};

void GtsNegotiationMessage_CreateCancelButton(GtsNegotiationMessage *msg, ButtonManCallback callback, void *work) {
    msg->items[0].str = GFL_StrBufCreate(100, msg->heapId);
    GFL_MsgDataLoadStrbuf(msg->msgData, GtsNegotiation_Text_Cancel, msg->items[0].str);
    msg->items[0].color = GTS_NEGOTIATION_BUTTON_COLOR;
    msg->items[0].type = 0;
    msg->cancelButton = AppTaskMenuWin_CreateEx(msg->menuRes, &msg->items[0], 10, 21, 12, 3, FALSE, TRUE, msg->heapId);
    if (!GCTX_HIDIsUsingTouch()) {
        AppTaskMenuWin_SetActive(msg->cancelButton, TRUE);
    }
    GFL_StrBufFree(msg->items[0].str);
    GtsNegotiationMessage_FreeButtons(msg);
    msg->buttons = GFL_BMN_Create(sGtsNegotiationMessageCancelRect, callback, work, msg->heapId);
}

void GtsNegotiationMessage_PressCancelButton(GtsNegotiationMessage *msg) {
    AppTaskMenuWin_SetFlashing(msg->cancelButton, TRUE);
}

void GtsNegotiationMessage_FreeCancelButton(GtsNegotiationMessage *msg) {
    AppTaskMenuWin_Free(msg->cancelButton);
    GFL_BGSysQueueScrLoad(5);
    msg->cancelButton = NULL;
}

BOOL GtsNegotiationMessage_IsCancelPressDone(GtsNegotiationMessage *msg) {
    if (AppTaskMenuWin_IsFlashFinished(msg->cancelButton)) {
        GtsNegotiationMessage_FreeCancelButton(msg);
        return TRUE;
    }
    return FALSE;
}

// Prints how many trades the partner has made, under its label. msgNo is not used
void GtsNegotiationMessage_PrintTradeCount(GtsNegotiationMessage *msg, u32 msgNo, int count) {
    BmpWin *window;

    GFL_MsgDataLoadStrbuf(msg->msgData, GtsNegotiation_Text_NoTrades, msg->stringBuffer);
    if (msg->tradesLabelWindow == NULL) {
        msg->tradesLabelWindow = BmpWin_CreateDynamic(1, 21, 4, 10, 2, 4, TRUE);
    }
    window = msg->tradesLabelWindow;
    GFL_BitmapFill(BmpWin_GetBitmap(window), 0);
    GFL_TextRndUpdateColorIndexLUT(15, 14, 0);
    GFL_TextRendererDrawToBitmap(BmpWin_GetBitmap(window), 0, 3, msg->stringBuffer, msg->font);
    BmpWin_FlushChar(window);
    BmpWin_FlushMap(window);
    WordSetNumber(msg->wordSet, 0, count, 5, 1, TRUE);
    GFL_MsgDataLoadStrbuf(msg->msgData, GtsNegotiation_Text_Empty_4, msg->formatStringBuffer);
    GFL_WordSetFormatStrbuf(msg->wordSet, msg->stringBuffer, msg->formatStringBuffer);
    if (msg->tradesWindow == NULL) {
        msg->tradesWindow = BmpWin_CreateDynamic(1, 21, 6, 10, 3, 11, TRUE);
    }
    window = msg->tradesWindow;
    GFL_BitmapFill(BmpWin_GetBitmap(window), 0);
    GFL_TextRndUpdateColorIndexLUT(15, 2, 0);
    GFL_TextRendererDrawToBitmap(BmpWin_GetBitmap(window), 0, 5, msg->stringBuffer, msg->font);
    BmpWin_FlushChar(window);
    BmpWin_FlushMap(window);
}

void GtsNegotiationMessage_PrintPartnerName(GtsNegotiationMessage *msg, PlayerInfo *partner) {
    BmpWin *window;

    copyVarForText(msg->wordSet, 0, partner);
    GFL_MsgDataLoadStrbuf(msg->msgData, GtsNegotiation_Text_Empty_5, msg->formatStringBuffer);
    GFL_WordSetFormatStrbuf(msg->wordSet, msg->stringBuffer, msg->formatStringBuffer);
    if (msg->nameWin == NULL) {
        msg->nameWin = BmpWin_CreateDynamic(1, 11, 10, 10, 3, 11, TRUE);
    }
    window = msg->nameWin;
    GFL_BitmapFill(BmpWin_GetBitmap(window), 0);
    GFL_TextRndUpdateColorIndexLUT(1, 2, 0);
    GFL_TextRendererDrawToBitmap(BmpWin_GetBitmap(window), 0, 0, msg->stringBuffer, msg->font);
    BmpWin_FlushChar(window);
    BmpWin_FlushMap(window);
}

void GtsNegotiationMessage_ShowPartner(GtsNegotiationMessage *msg, PlayerInfo *partner, int count) {
    GtsNegotiationMessage_PrintPartnerName(msg, partner);
    GtsNegotiationMessage_PrintTradeCount(msg, GtsNegotiation_Text_Empty_4, count);
    GtsNegotiationMessage_PrintHeading(msg, GtsNegotiation_Text_Location);
    GtsNegotiationMessage_PrintLocation(msg, partner);
    GtsNegotiationMessage_PrintShort(msg, GtsNegotiation_Text_TradePartnerHasBeen);
}

// Clears the windows but the message's, back for the main menu
void GtsNegotiationMessage_Reset(GtsNegotiationMessage *msg) {
    int i;

    if (msg->titleWin != NULL) {
        BmpWin_ClearFrame(msg->titleWin, WINFRAME_TRANSFER_NONE);
        BmpWin_ClearScreen(msg->titleWin);
        GFL_BGSysQueueScrLoad(1);
        BmpWin_Free(msg->titleWin);
        msg->titleWin = NULL;
    }
    if (msg->cancelButton != NULL) {
        AppTaskMenuWin_Free(msg->cancelButton);
        msg->cancelButton = NULL;
    }
    for (i = 0; i < GTS_NEGOTIATION_LIST_ROWS; i++) {
        if (msg->friendWins[i] != NULL) {
            BmpWin_ClearScreen(msg->friendWins[i]);
            BmpWin_Free(msg->friendWins[i]);
            msg->friendWins[i] = NULL;
        }
    }
    GtsNegotiationMessage_ClearLabels(msg);
    GtsNegotiationMessage_FreeLabels(msg);
    GFL_BGSysLoadNCLRDefault(ARCID_FONT, 5, PALTYPE_SUB_BG, 0x160, 0x20, msg->heapId);
    GFL_BGSysQueueScrLoad(5);
}
