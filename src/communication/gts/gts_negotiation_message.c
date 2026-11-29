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
    ButtonManager *buttons;
    MessageData *messageData;
    WordSet *wordSet;
    Font *font;
    StringBuf *stringBuffer;
    StringBuf *messageStringBuffer;
    StringBuf *formatStringBuffer;
    // The labels of the search's settings
    int levelLabel;
    int myKindLabel;
    int wantKindLabel;
    BmpWindow *messageWindow;
    BmpWindow *unk34;
    BmpWindow *labels[GTS_NEGOTIATION_LABEL_COUNT];
    BmpWindow *titleWindow;
    BmpWindow *friendWins[GTS_NEGOTIATION_LIST_ROWS];
    // The partner's windows
    BmpWindow *locationWindow;
    BmpWindow *phraseWindow;
    BmpWindow *tradesLabelWindow;
    BmpWindow *tradesWindow;
    BmpWindow *headingWindow;
    BmpWindow *nameWindow;
    PrintStream *stream;
    TCBExManager *tcbManager;
    PrintQueue *printQueue;
    AppTaskMenuItem items[2];
    AppTaskMenuResource *menuResource;
    AppTaskMenuWindow *cancelButton;
    HeapID heapId;
    EasyChatDraw *easyChatDraw;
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
    BmpWindow_InitAllocator(msg->heapId);
    GFL_TextRndInitColorIndexLUT();
    msg->tcbManager = GFL_TCBExManagerCreate(msg->heapId, msg->heapId, 1, 0);
    msg->printQueue = PrintQueue_CreateDefault(msg->heapId);
    msg->messageStringBuffer = GFL_StringBufCreate(240, msg->heapId);
    msg->stringBuffer = GFL_StringBufCreate(240, msg->heapId);
    msg->formatStringBuffer = GFL_StringBufCreate(240, msg->heapId);
    msg->font = GFL_FontCreate(ARCID_FONT, 0, 0, FALSE, msg->heapId);
    msg->messageData = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, bank, msg->heapId);
    msg->wordSet = GFL_WordSetSystemCreate(6, 64, msg->heapId);
    msg->menuResource = AppTaskMenuResource_Create(5, 9, msg->font, msg->printQueue, msg->heapId);
    msg->mainFrameChars = LoadCursorImageEndOfHeap(1, 12, 0, msg->heapId);
    msg->subFrameChars = LoadCursorImageEndOfHeap(6, 12, 0, msg->heapId);
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, PALTYPE_SUB_BG, 0x160, 0x20, msg->heapId);
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, PALTYPE_MAIN_BG, 0x160, 0x20, msg->heapId);
    return msg;
}

void GtsNegotiationMessage_Update(GtsNegotiationMessage *msg) {
    GFL_TextRndUpdateColorIndexLUT(1, 2, 15);
    GFL_TCBExManagerUpdate(msg->tcbManager);
    PrintQueue_Main(msg->printQueue);
    if (msg->cancelButton != NULL) {
        AppTaskMenuWindow_Update(msg->cancelButton);
    }
    if (msg->easyChatDraw != NULL) {
        EasyChatDraw_Main(msg->easyChatDraw);
    }
}

void GtsNegotiationMessage_Free(GtsNegotiationMessage *msg) {
    int i;

    GFL_BGSystemFreeCharMemory(1, CHAR_POSITION(msg->mainFrameChars), CHAR_SIZE(msg->mainFrameChars));
    GFL_BGSystemFreeCharMemory(6, CHAR_POSITION(msg->subFrameChars), CHAR_SIZE(msg->subFrameChars));
    GtsNegotiationMessage_FreeButtons(msg);
    GFL_TextRndResetColorIndexLUT();
    GFL_MessageDataFree(msg->messageData);
    GFL_FontFree(msg->font);
    GFL_StringBufFree(msg->stringBuffer);
    GFL_StringBufFree(msg->messageStringBuffer);
    GFL_StringBufFree(msg->formatStringBuffer);
    GtsNegotiationMessage_FreeEasyChatDraw(msg);
    if (msg->stream != NULL) {
        PrintStream_Delete(msg->stream);
        msg->stream = NULL;
    }
    GFL_WordSetSystemFree(msg->wordSet);
    if (msg->cancelButton != NULL) {
        AppTaskMenuWindow_Free(msg->cancelButton);
        msg->cancelButton = NULL;
    }
    AppTaskMenuResource_Free(msg->menuResource);
    GFL_TCBExManagerFree(msg->tcbManager);
    PrintQueue_Clear(msg->printQueue);
    PrintQueue_Free(msg->printQueue);
    if (msg->messageWindow != NULL) {
        BmpWindow_Free(msg->messageWindow);
    }
    if (msg->locationWindow != NULL) {
        BmpWindow_Free(msg->locationWindow);
    }
    if (msg->nameWindow != NULL) {
        BmpWindow_Free(msg->nameWindow);
    }
    if (msg->tradesWindow != NULL) {
        BmpWindow_Free(msg->tradesWindow);
    }
    if (msg->tradesLabelWindow != NULL) {
        BmpWindow_Free(msg->tradesLabelWindow);
    }
    if (msg->headingWindow != NULL) {
        BmpWindow_Free(msg->headingWindow);
    }
    if (msg->phraseWindow != NULL) {
        BmpWindow_Free(msg->phraseWindow);
    }
    if (msg->unk34 != NULL) {
        BmpWindow_Free(msg->unk34);
    }
    if (msg->titleWindow != NULL) {
        BmpWindow_Free(msg->titleWindow);
    }
    for (i = 0; i < GTS_NEGOTIATION_LABEL_COUNT; i++) {
        if (msg->labels[i] != NULL) {
            BmpWindow_Free(msg->labels[i]);
        }
    }
    for (i = 0; i < GTS_NEGOTIATION_LIST_ROWS; i++) {
        if (msg->friendWins[i] != NULL) {
            BmpWindow_Free(msg->friendWins[i]);
        }
    }
    BmpWindow_FreeAllocator();
    GFL_HeapFree(msg);
}

void GtsNegotiationMessage_Print(GtsNegotiationMessage *msg, u32 messageNumber) {
    BmpWindow *window;

    GFL_MessageDataLoadStringBuffer(msg->messageData, messageNumber, msg->messageStringBuffer);
    if (msg->messageWindow == NULL) {
        msg->messageWindow = BmpWindow_CreateDynamic(1, 1, 19, 30, 4, 11, TRUE);
    }
    window = msg->messageWindow;
    GFL_BitmapFill(BmpWindow_GetBitmap(window), 15);
    GFL_TextRndUpdateColorIndexLUT(1, 2, 15);
    GFL_TextRendererDrawToBitmap(BmpWindow_GetBitmap(window), 0, 0, msg->messageStringBuffer, msg->font);
    BmpWindow_DrawFrame(window, WINDOW_FRAME_TRANSFER_VBLANK, msg->mainFrameChars, 12);
    BmpWindow_FlushChar(window);
    BmpWindow_FlushMap(window);
    GFL_BGSystemQueueScriptLoad(1);
}

void GtsNegotiationMessage_PrintShort(GtsNegotiationMessage *msg, u32 messageNumber) {
    BmpWindow *window;

    GFL_MessageDataLoadStringBuffer(msg->messageData, messageNumber, msg->stringBuffer);
    if (msg->messageWindow == NULL) {
        msg->messageWindow = BmpWindow_CreateDynamic(1, 1, 21, 30, 2, 11, TRUE);
    }
    window = msg->messageWindow;
    GFL_BitmapFill(BmpWindow_GetBitmap(window), 15);
    GFL_TextRndUpdateColorIndexLUT(1, 2, 15);
    GFL_TextRendererDrawToBitmap(BmpWindow_GetBitmap(window), 0, 0, msg->stringBuffer, msg->font);
    BmpWindow_DrawFrame(window, WINDOW_FRAME_TRANSFER_VBLANK, msg->mainFrameChars, 12);
    BmpWindow_FlushChar(window);
    BmpWindow_FlushMap(window);
    GFL_BGSystemQueueScriptLoad(1);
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
    if (msg->messageWindow != NULL) {
        BmpWindow_ClearFrame(msg->messageWindow, WINDOW_FRAME_TRANSFER_NONE);
        BmpWindow_ClearScreen(msg->messageWindow);
        GFL_BGSystemQueueScriptLoad(1);
        BmpWindow_Free(msg->messageWindow);
        msg->messageWindow = NULL;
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
        init.positionType = APP_TASKMENU_POSITION_BOTTOM_RIGHT;
        break;
    case GTS_NEGOTIATION_MENU_LOW:
        init.x = 32;
        init.y = 24;
        init.positionType = APP_TASKMENU_POSITION_BOTTOM_RIGHT;
        break;
    }
    init.width = 13;
    init.height = 3;
    msg->items[0].str = GFL_StringBufCreate(100, msg->heapId);
    GFL_MessageDataLoadStringBuffer(msg->messageData, GtsNegotiation_Text_Yes, msg->items[0].str);
    msg->items[0].color = GTS_NEGOTIATION_MENU_COLOR;
    msg->items[1].str = GFL_StringBufCreate(100, msg->heapId);
    GFL_MessageDataLoadStringBuffer(msg->messageData, GtsNegotiation_Text_No, msg->items[1].str);
    msg->items[1].color = GTS_NEGOTIATION_MENU_COLOR;
    menu = AppTaskMenu_Create(&init, msg->menuResource);
    GFL_StringBufFree(msg->items[0].str);
    GFL_StringBufFree(msg->items[1].str);
    return menu;
}

void GtsNegotiationMessage_UpdateButtons(GtsNegotiationMessage *msg) {
    GFL_BMN_Main(msg->buttons);
}

void GtsNegotiationMessage_FreeLabels(GtsNegotiationMessage *msg) {
    int i;

    for (i = 0; i < GTS_NEGOTIATION_LABEL_COUNT; i++) {
        if (msg->labels[i] != NULL) {
            BmpWindow_Free(msg->labels[i]);
            msg->labels[i] = NULL;
        }
    }
    GFL_TextRndUpdateColorIndexLUT(1, 2, 0);
}

// Adds a label of a line on a BG, returning which it is
int GtsNegotiationMessage_AddLabel(GtsNegotiationMessage *msg, u32 messageNumber, int x, int y, int width, int bg) {
    int i;

    for (i = 0; i < GTS_NEGOTIATION_LABEL_COUNT; i++) {
        if (msg->labels[i] == NULL) {
            BmpWindow *window;

            msg->labels[i] = BmpWindow_CreateDynamic(bg, x, y, width, 2, 11, TRUE);
            window = msg->labels[i];
            GFL_BitmapFill(BmpWindow_GetBitmap(window), 0);
            GFL_MessageDataLoadStringBuffer(msg->messageData, messageNumber, msg->stringBuffer);
            GFL_TextRendererDrawToBitmap(BmpWindow_GetBitmap(window), 2, 2, msg->stringBuffer, msg->font);
            BmpWindow_FlushChar(window);
            BmpWindow_FlushMap(window);
            return i;
        }
    }
    return 0;
}

int GtsNegotiationMessage_AddMenuLabel(GtsNegotiationMessage *msg, u32 messageNumber, int x, int y) {
    return GtsNegotiationMessage_AddLabel(msg, messageNumber, x, y, 20, 6);
}

void GtsNegotiationMessage_SetLabel(GtsNegotiationMessage *msg, u32 messageNumber, int label) {
    BmpWindow *window = msg->labels[label];

    if (window != NULL) {
        GFL_BitmapFill(BmpWindow_GetBitmap(window), 0);
        GFL_MessageDataLoadStringBuffer(msg->messageData, messageNumber, msg->stringBuffer);
        GFL_TextRendererDrawToBitmap(BmpWindow_GetBitmap(window), 2, 2, msg->stringBuffer, msg->font);
        BmpWindow_FlushChar(window);
    }
}

void GtsNegotiationMessage_QueueLabelsLoad(GtsNegotiationMessage *msg) {
    GFL_BGSystemQueueScriptLoad(6);
}

void GtsNegotiationMessage_ClearLabels(GtsNegotiationMessage *msg) {
    int i;

    for (i = 0; i < GTS_NEGOTIATION_LABEL_COUNT; i++) {
        if (msg->labels[i] != NULL) {
            GFL_BGSystemQueueScriptLoad(BmpWindow_GetBGIndex(msg->labels[i]));
            BmpWindow_ClearFrame(msg->labels[i], WINDOW_FRAME_TRANSFER_NONE);
            BmpWindow_ClearScreen(msg->labels[i]);
        }
    }
}

void GtsNegotiationMessage_ShowMainMenu(GtsNegotiationMessage *msg, ButtonManagerCallback callback, void *work) {
    GtsNegotiationMessage_FreeLabels(msg);
    GtsNegotiationMessage_AddLabel(msg, GtsNegotiation_Text_TradeAnyone, 8, 7, 16, 6);
    GtsNegotiationMessage_AddLabel(msg, GtsNegotiation_Text_TradeRendezvous, 8, 13, 16, 6);
    GtsNegotiationMessage_QueueLabelsLoad(msg);
    GtsNegotiationMessage_FreeButtons(msg);
    msg->buttons = GFL_BMN_Create(sGtsNegotiationMessageMainRects, callback, work, msg->heapId);
}

void GtsNegotiationMessage_ShowSearchMenu(GtsNegotiationMessage *msg, ButtonManagerCallback callback, void *work,
                                          int level, int myKind, int wantKind) {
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
AppTaskMenuWindow *GtsNegotiationMessage_CreateButton(GtsNegotiationMessage *msg, u32 messageNumber) {
    AppTaskMenuWindow *button;
    int width;

    msg->items[0].str = GFL_StringBufCreate(100, msg->heapId);
    GFL_MessageDataLoadStringBuffer(msg->messageData, messageNumber, msg->items[0].str);
    msg->items[0].color = GTS_NEGOTIATION_BUTTON_COLOR;
    msg->items[0].type = 0;
    width = ((int)GFL_FontGetBlockWidth(msg->items[0].str, msg->font, 0) + 32) / 16;
    button = AppTaskMenuWindow_CreateEx(msg->menuResource, &msg->items[0], 16 - width, 21, width * 2, 3, FALSE, TRUE,
                                        msg->heapId);
    GFL_StringBufFree(msg->items[0].str);
    return button;
}

void GtsNegotiationMessage_PrintHeading(GtsNegotiationMessage *msg, u32 messageNumber) {
    BmpWindow *window;

    GFL_MessageDataLoadStringBuffer(msg->messageData, messageNumber, msg->stringBuffer);
    if (msg->headingWindow == NULL) {
        msg->headingWindow = BmpWindow_CreateDynamic(1, 1, 13, 14, 3, 4, TRUE);
    }
    window = msg->headingWindow;
    GFL_BitmapFill(BmpWindow_GetBitmap(window), 0);
    GFL_TextRndUpdateColorIndexLUT(15, 14, 0);
    GFL_TextRendererDrawToBitmap(BmpWindow_GetBitmap(window), 2, 3, msg->stringBuffer, msg->font);
    BmpWindow_FlushChar(window);
    BmpWindow_FlushMap(window);
}

// Prints where the partner lives, or nowhere when the place is not a valid one
void GtsNegotiationMessage_PrintLocation(GtsNegotiationMessage *msg, PlayerInfo *partner) {
    BmpWindow *window;
    u8 country = UnityTowerVisitor_GetCountry(partner);
    u8 province = UnityTowerVisitor_GetProvince(partner);
    u8 validCountry = Country_GetValidCountry(country, province, TrainerInfo_GetRegion(partner));
    u8 validProvince = Country_GetValidRegion(country, province, TrainerInfo_GetRegion(partner));

    if (country == validCountry && province == validProvince) {
        loadCountryToStringBuffer(msg->wordSet, 0, UnityTowerVisitor_GetCountry(partner));
        loadCountryAreaToStringBuffer(msg->wordSet, 1, UnityTowerVisitor_GetCountry(partner),
                                      UnityTowerVisitor_GetProvince(partner));
    } else {
        loadCountryToStringBuffer(msg->wordSet, 0, 0);
        loadCountryAreaToStringBuffer(msg->wordSet, 1, 0, 0);
    }
    GFL_MessageDataLoadStringBuffer(msg->messageData, GtsNegotiation_Text_Empty_3, msg->formatStringBuffer);
    GFL_WordSetFormatStringBuffer(msg->wordSet, msg->stringBuffer, msg->formatStringBuffer);
    if (msg->locationWindow == NULL) {
        msg->locationWindow = BmpWindow_CreateDynamic(1, 1, 15, 30, 5, 11, TRUE);
    }
    window = msg->locationWindow;
    GFL_BitmapFill(BmpWindow_GetBitmap(window), 0);
    GFL_TextRndUpdateColorIndexLUT(15, 2, 0);
    GFL_TextRendererDrawToBitmap(BmpWindow_GetBitmap(window), 5, 5, msg->stringBuffer, msg->font);
    BmpWindow_FlushChar(window);
    BmpWindow_FlushMap(window);
    GFL_BGSystemQueueScriptLoad(1);
}

void GtsNegotiationMessage_ClearLocation(GtsNegotiationMessage *msg) {
    if (msg->locationWindow != NULL) {
        GFL_BitmapFill(BmpWindow_GetBitmap(msg->locationWindow), 0);
        BmpWindow_FlushChar(msg->locationWindow);
        BmpWindow_ClearScreen(msg->locationWindow);
        GFL_BGSystemQueueScriptLoad(1);
        BmpWindow_Free(msg->locationWindow);
        msg->locationWindow = NULL;
    }
}

// Prints a person's name, ID and country in a row of the list
int GtsNegotiationMessage_PrintFriend(GtsNegotiationMessage *msg, PlayerInfo *friend, int row) {
    BmpWindow *window;

    if (msg->friendWins[row] == NULL) {
        msg->friendWins[row] = BmpWindow_CreateDynamic(6, 6, row * 6 + 1, 24, 4, 11, TRUE);
    }
    window = msg->friendWins[row];
    GFL_BitmapFill(BmpWindow_GetBitmap(window), 0);
    GFL_StringBufClear(msg->formatStringBuffer);
    GFL_StringBufClear(msg->stringBuffer);
    copyVarForText(msg->wordSet, 0, friend);
    WordSetNumber(msg->wordSet, 1, getTrainerID(friend), 5, 2, TRUE);
    loadCountryToStringBuffer(msg->wordSet, 2, UnityTowerVisitor_GetCountry(friend));
    GFL_MessageDataLoadStringBuffer(msg->messageData, GtsNegotiation_Text_Id, msg->formatStringBuffer);
    GFL_WordSetFormatStringBuffer(msg->wordSet, msg->stringBuffer, msg->formatStringBuffer);
    GFL_TextRndUpdateColorIndexLUT(15, 2, 0);
    GFL_TextRendererDrawToBitmap(BmpWindow_GetBitmap(window), 0, 0, msg->stringBuffer, msg->font);
    BmpWindow_FlushChar(window);
    BmpWindow_FlushMap(window);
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
    GFL_BGSystemQueueScriptLoad(5);
}

void GtsNegotiationMessage_PrintLastFriend(GtsNegotiationMessage *msg, GameData *gameData, int index) {
    GtsNegotiationMessage_PrintFriend(msg, GtsNegotiation_GetFriend(gameData, index), GTS_NEGOTIATION_LIST_ROWS - 1);
    GFL_BGSystemQueueScriptLoad(6);
}

// Moves the names a row up, the first row's going away
void GtsNegotiationMessage_ShiftFriendsUp(GtsNegotiationMessage *msg) {
    int i;

    if (msg->friendWins[0] != NULL) {
        BmpWindow_Free(msg->friendWins[0]);
        msg->friendWins[0] = NULL;
    }
    for (i = 1; i < GTS_NEGOTIATION_LIST_ROWS; i++) {
        if (msg->friendWins[i] != NULL) {
            BmpWindow_SetPositionY(msg->friendWins[i], BmpWindow_GetPositionY(msg->friendWins[i]) - 6);
            BmpWindow_FlushMap(msg->friendWins[i]);
        }
    }
    GFL_BGSystemQueueScriptLoad(6);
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
    GFL_BGSystemQueueScriptLoad(6);
}

void GtsNegotiationMessage_PrintFirstFriend(GtsNegotiationMessage *msg, GameData *gameData, int index) {
    GtsNegotiationMessage_PrintFriend(msg, GtsNegotiation_GetFriend(gameData, index), 0);
    GFL_BGSystemQueueScriptLoad(6);
}

// Moves the names a row down, the last row's going away
void GtsNegotiationMessage_ShiftFriendsDown(GtsNegotiationMessage *msg) {
    int i;

    if (msg->friendWins[GTS_NEGOTIATION_LIST_ROWS - 1] != NULL) {
        BmpWindow_Free(msg->friendWins[GTS_NEGOTIATION_LIST_ROWS - 1]);
        msg->friendWins[GTS_NEGOTIATION_LIST_ROWS - 1] = NULL;
    }
    for (i = 0; i < GTS_NEGOTIATION_LIST_ROWS; i++) {
        if (msg->friendWins[i] != NULL) {
            BmpWindow_SetPositionY(msg->friendWins[i], BmpWindow_GetPositionY(msg->friendWins[i]) + 6);
            BmpWindow_FlushMap(msg->friendWins[i]);
        }
    }
    GFL_BGSystemQueueScriptLoad(6);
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
        init.positionType = APP_TASKMENU_POSITION_BOTTOM_RIGHT;
        break;
    case GTS_NEGOTIATION_MENU_LOW:
        init.x = 32;
        init.y = 24;
        init.positionType = APP_TASKMENU_POSITION_BOTTOM_RIGHT;
        break;
    }
    init.width = 13;
    init.height = 3;
    msg->items[0].str = GFL_StringBufCreate(100, msg->heapId);
    GFL_MessageDataLoadStringBuffer(msg->messageData, GtsNegotiation_Text_Yes_2, msg->items[0].str);
    msg->items[0].color = GTS_NEGOTIATION_MENU_COLOR;
    msg->items[0].type = 0;
    msg->items[1].str = GFL_StringBufCreate(100, msg->heapId);
    GFL_MessageDataLoadStringBuffer(msg->messageData, GtsNegotiation_Text_Cancel_2, msg->items[1].str);
    msg->items[1].color = GTS_NEGOTIATION_MENU_COLOR;
    msg->items[1].type = 0;
    menu = AppTaskMenu_Create(&init, msg->menuResource);
    GFL_StringBufFree(msg->items[0].str);
    GFL_StringBufFree(msg->items[1].str);
    return menu;
}

void GtsNegotiationMessage_FreeMenu(AppTaskMenu *menu) {
    if (menu != NULL) {
        G2_BlendNone();
        AppTaskMenu_Free(menu);
    }
}

void GtsNegotiationMessage_CreateEasyChatDraw(GtsNegotiationMessage *msg, GtsNegotiationDisplay *disp) {
    if (msg->easyChatDraw == NULL) {
        msg->easyChatDraw = EasyChatDraw_Create(GtsNegotiationDisplay_GetCellActorUnit(disp), CELL_ACTOR_VRAM_MAIN,
                                                msg->printQueue, msg->font, 8, 4, msg->heapId);
    }
}

void GtsNegotiationMessage_FreeEasyChatDraw(GtsNegotiationMessage *msg) {
    if (msg->easyChatDraw != NULL) {
        EasyChatDraw_Delete(msg->easyChatDraw);
        msg->easyChatDraw = NULL;
    }
}

void GtsNegotiationMessage_PrintPhrase(GtsNegotiationMessage *msg, EasyChatData *phrase) {
    EasyChatDrawPosition pos = { 5, 5 };
    BmpWindow *window;

    if (msg->phraseWindow == NULL) {
        msg->phraseWindow = BmpWindow_CreateDynamic(1, 1, 15, 30, 5, 11, TRUE);
    }
    window = msg->phraseWindow;
    GFL_BitmapFill(BmpWindow_GetBitmap(window), 0);
    GFL_TextRndUpdateColorIndexLUT(15, 2, 0);
    EasyChatDraw_SetBackColor(msg->easyChatDraw, 0);
    EasyChatDraw_SetColor(msg->easyChatDraw, PRINT_COLOR(15, 2, 0));
    EasyChatDraw_PrintEx(msg->easyChatDraw, window, phrase, 0, &pos);
    BmpWindow_FlushChar(window);
    BmpWindow_FlushMap(window);
    GFL_BGSystemQueueScriptLoad(1);
}

void GtsNegotiationMessage_PrintTitle(GtsNegotiationMessage *msg, u32 messageNumber) {
    BmpWindow *window;

    GFL_MessageDataLoadStringBuffer(msg->messageData, messageNumber, msg->stringBuffer);
    if (msg->titleWindow == NULL) {
        msg->titleWindow = BmpWindow_CreateDynamic(1, 0, 0, 14, 2, 11, TRUE);
    }
    window = msg->titleWindow;
    GFL_BitmapFill(BmpWindow_GetBitmap(window), 0);
    GFL_TextRndUpdateColorIndexLUT(15, 2, 0);
    GFL_TextRendererDrawToBitmap(BmpWindow_GetBitmap(window), 2, 2, msg->stringBuffer, msg->font);
    BmpWindow_FlushChar(window);
    BmpWindow_FlushMap(window);
    GFL_BGSystemQueueScriptLoad(1);
}

// The search's cancel button
static const TouchRect sGtsNegotiationMessageCancelRect[] = {
    { 160, 192, 80, 176 },
    { TOUCH_RECT_END, 0, 0, 0 },
};

void GtsNegotiationMessage_CreateCancelButton(GtsNegotiationMessage *msg, ButtonManagerCallback callback, void *work) {
    msg->items[0].str = GFL_StringBufCreate(100, msg->heapId);
    GFL_MessageDataLoadStringBuffer(msg->messageData, GtsNegotiation_Text_Cancel, msg->items[0].str);
    msg->items[0].color = GTS_NEGOTIATION_BUTTON_COLOR;
    msg->items[0].type = 0;
    msg->cancelButton =
        AppTaskMenuWindow_CreateEx(msg->menuResource, &msg->items[0], 10, 21, 12, 3, FALSE, TRUE, msg->heapId);
    if (!GCTX_HIDIsUsingTouch()) {
        AppTaskMenuWindow_SetActive(msg->cancelButton, TRUE);
    }
    GFL_StringBufFree(msg->items[0].str);
    GtsNegotiationMessage_FreeButtons(msg);
    msg->buttons = GFL_BMN_Create(sGtsNegotiationMessageCancelRect, callback, work, msg->heapId);
}

void GtsNegotiationMessage_PressCancelButton(GtsNegotiationMessage *msg) {
    AppTaskMenuWindow_SetFlashing(msg->cancelButton, TRUE);
}

void GtsNegotiationMessage_FreeCancelButton(GtsNegotiationMessage *msg) {
    AppTaskMenuWindow_Free(msg->cancelButton);
    GFL_BGSystemQueueScriptLoad(5);
    msg->cancelButton = NULL;
}

BOOL GtsNegotiationMessage_IsCancelPressDone(GtsNegotiationMessage *msg) {
    if (AppTaskMenuWindow_IsFlashFinished(msg->cancelButton)) {
        GtsNegotiationMessage_FreeCancelButton(msg);
        return TRUE;
    }
    return FALSE;
}

// Prints how many trades the partner has made, under its label. messageNumber is not used
void GtsNegotiationMessage_PrintTradeCount(GtsNegotiationMessage *msg, u32 messageNumber, int count) {
    BmpWindow *window;

    GFL_MessageDataLoadStringBuffer(msg->messageData, GtsNegotiation_Text_NoTrades, msg->stringBuffer);
    if (msg->tradesLabelWindow == NULL) {
        msg->tradesLabelWindow = BmpWindow_CreateDynamic(1, 21, 4, 10, 2, 4, TRUE);
    }
    window = msg->tradesLabelWindow;
    GFL_BitmapFill(BmpWindow_GetBitmap(window), 0);
    GFL_TextRndUpdateColorIndexLUT(15, 14, 0);
    GFL_TextRendererDrawToBitmap(BmpWindow_GetBitmap(window), 0, 3, msg->stringBuffer, msg->font);
    BmpWindow_FlushChar(window);
    BmpWindow_FlushMap(window);
    WordSetNumber(msg->wordSet, 0, count, 5, 1, TRUE);
    GFL_MessageDataLoadStringBuffer(msg->messageData, GtsNegotiation_Text_Empty_4, msg->formatStringBuffer);
    GFL_WordSetFormatStringBuffer(msg->wordSet, msg->stringBuffer, msg->formatStringBuffer);
    if (msg->tradesWindow == NULL) {
        msg->tradesWindow = BmpWindow_CreateDynamic(1, 21, 6, 10, 3, 11, TRUE);
    }
    window = msg->tradesWindow;
    GFL_BitmapFill(BmpWindow_GetBitmap(window), 0);
    GFL_TextRndUpdateColorIndexLUT(15, 2, 0);
    GFL_TextRendererDrawToBitmap(BmpWindow_GetBitmap(window), 0, 5, msg->stringBuffer, msg->font);
    BmpWindow_FlushChar(window);
    BmpWindow_FlushMap(window);
}

void GtsNegotiationMessage_PrintPartnerName(GtsNegotiationMessage *msg, PlayerInfo *partner) {
    BmpWindow *window;

    copyVarForText(msg->wordSet, 0, partner);
    GFL_MessageDataLoadStringBuffer(msg->messageData, GtsNegotiation_Text_Empty_5, msg->formatStringBuffer);
    GFL_WordSetFormatStringBuffer(msg->wordSet, msg->stringBuffer, msg->formatStringBuffer);
    if (msg->nameWindow == NULL) {
        msg->nameWindow = BmpWindow_CreateDynamic(1, 11, 10, 10, 3, 11, TRUE);
    }
    window = msg->nameWindow;
    GFL_BitmapFill(BmpWindow_GetBitmap(window), 0);
    GFL_TextRndUpdateColorIndexLUT(1, 2, 0);
    GFL_TextRendererDrawToBitmap(BmpWindow_GetBitmap(window), 0, 0, msg->stringBuffer, msg->font);
    BmpWindow_FlushChar(window);
    BmpWindow_FlushMap(window);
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

    if (msg->titleWindow != NULL) {
        BmpWindow_ClearFrame(msg->titleWindow, WINDOW_FRAME_TRANSFER_NONE);
        BmpWindow_ClearScreen(msg->titleWindow);
        GFL_BGSystemQueueScriptLoad(1);
        BmpWindow_Free(msg->titleWindow);
        msg->titleWindow = NULL;
    }
    if (msg->cancelButton != NULL) {
        AppTaskMenuWindow_Free(msg->cancelButton);
        msg->cancelButton = NULL;
    }
    for (i = 0; i < GTS_NEGOTIATION_LIST_ROWS; i++) {
        if (msg->friendWins[i] != NULL) {
            BmpWindow_ClearScreen(msg->friendWins[i]);
            BmpWindow_Free(msg->friendWins[i]);
            msg->friendWins[i] = NULL;
        }
    }
    GtsNegotiationMessage_ClearLabels(msg);
    GtsNegotiationMessage_FreeLabels(msg);
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, PALTYPE_SUB_BG, 0x160, 0x20, msg->heapId);
    GFL_BGSystemQueueScriptLoad(5);
}
