#include "types.h"
#include "app/box/box.h"
#include "app/box/box_bmp.h"
#include "app/box/box_main.h"
#include "app/box/box_obj.h"
#include "app/ui/ui_print_message.h"
#include "constants/arc.h"
#include "constants/items.h"
#include "constants/pokemon.h"
#include "constants/text_banks.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/heap/heap.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "pml/pml_item.h"
#include "system/save_data/save_data_box.h"
#include "system/ui/ui_app_menu_common.h"
#include "system/ui/ui_bg_window_frame.h"
#include "system/ui/ui_bmp_oam.h"
#include "system/ui/ui_bmp_window_frame.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_word_set.h"
#include "text/system/box.h"
#include "text/system/box_windows.h"

// The PC box's windows: the Pokémon's data on the upper screen, the buttons of the frames, the box names and counts on
// OAM, and the messages. The ROM doesn't name this file; box2_bmp.c is a guess after box2_main.c. Names are ours

// The colors of the text
#define BOX2_COLOR_NORMAL PRINT_COLOR(1, 2, 0)
#define BOX2_COLOR_MALE PRINT_COLOR(5, 6, 0)
#define BOX2_COLOR_FEMALE PRINT_COLOR(3, 4, 0)
#define BOX2_COLOR_FULL PRINT_COLOR(5, 4, 0)
#define BOX2_COLOR_BUTTON PRINT_COLOR(15, 12, 0)
#define BOX2_COLOR_MESSAGE PRINT_COLOR(1, 2, 15)

typedef struct {
    u8 bg;
    u8 x;
    u8 y;
    u8 width;
    u8 height;
    u8 palette;
} Box2WindowData;

// clang-format off
// Regional dex table sentinel; the table uses999 for species without a number.
#define BOX2_REGIONAL_DEX_NONE 999


static const Box2WindowData sWindowData[BOX2_WIN_MAX] = {
    {4, 1, 0, 30, 3, 15},  {4, 1, 6, 8, 2, 15},   {4, 1, 10, 8, 2, 15},  {4, 11, 10, 6, 2, 15},
    {4, 9, 10, 2, 2, 15},  {4, 1, 4, 7, 2, 15},   {4, 2, 14, 8, 2, 15},  {4, 2, 18, 11, 2, 15},
    {4, 2, 22, 12, 2, 15}, {4, 19, 16, 11, 8, 15}, {4, 19, 14, 11, 2, 15}, {4, 1, 12, 8, 2, 15},
    {4, 1, 16, 11, 2, 15}, {4, 1, 20, 12, 2, 15}, {1, 0, 0, 11, 3, 12},  {1, 0, 0, 11, 3, 12},
    {1, 0, 0, 11, 3, 12},  {1, 0, 0, 11, 3, 12},  {1, 0, 0, 11, 3, 12},  {1, 0, 0, 11, 3, 12},
    {1, 0, 9, 11, 3, 1},   {1, 0, 12, 11, 3, 1},  {0, 0, 0, 12, 3, 12},  {0, 0, 0, 12, 3, 12},
    {0, 1, 21, 30, 2, 11}, {0, 1, 19, 18, 4, 11}, {0, 1, 21, 19, 2, 11}, {0, 1, 19, 30, 4, 11},
};

// clang-format on

void Box2Bmp_CreateWindows(Box2SystemWork *syswk) {
    const Box2WindowData *data;
    u32 i;

    BmpWindow_InitAllocator(HEAPID_BOX2_APP);
    data = sWindowData;
    for (i = 0; i < BOX2_WIN_MAX; i++) {
        syswk->app->windows[i].window =
            BmpWindow_CreateDynamic(data->bg, data->x, data->y, data->width, data->height, data->palette, TRUE);
        data++;
    }
}

void Box2Bmp_FreeWindows(Box2SystemWork *syswk) {
    u32 i;

    for (i = 0; i < BOX2_WIN_MAX; i++) {
        BmpWindow_Free(syswk->app->windows[i].window);
    }
    BmpWindow_FreeAllocator();
}

// Marks a window's characters to be sent to VRAM by Box2Bmp_FlushChars
static void RequestFlushChar(Box2AppWork *app, u32 index) {
    app->flushChar[index / 8] |= 1 << (index % 8);
}

void Box2Bmp_FlushChars(Box2AppWork *app) {
    u32 i;

    for (i = 0; i < BOX2_WIN_MAX; i++) {
        if (app->windows[i].window != NULL) {
            u8 bit = 1 << (i % 8);
            u8 byte = i / 8;

            if (app->flushChar[byte] & bit) {
                BmpWindow_FlushChar(app->windows[i].window);
                app->flushChar[byte] ^= bit;
            }
        }
    }
}

void Box2Bmp_UpdatePrint(Box2AppWork *app) {
    u32 i;

    PrintQueue_Main(app->printQueue);
    for (i = 0; i < BOX2_WIN_MAX; i++) {
        PrintWindow_Flush(&app->windows[i], app->printQueue);
    }
}

static void PushWindowScreen(PrintWindow *window) {
    BmpWindow_FlushMap(window->window);
    GFL_BGSystemQueueScriptLoad(BmpWindow_GetBGIndex(window->window));
}

static void ClearWindowScreen(PrintWindow *window) {
    BmpWindow_ClearScreen(window->window);
    GFL_BGSystemQueueScriptLoad(BmpWindow_GetBGIndex(window->window));
}

// Prints a message into a window
static void PrintMessage(Box2AppWork *app, u32 index, MessageData *messageData, u32 messageId, u32 x, u32 y, Font *font,
                         u16 color) {
    StringBuf *str = GFL_MessageDataLoadStringBufferNew(messageData, messageId);

    PrintWindow_Print(&app->windows[index], app->printQueue, x, y, str, font, color);
    GFL_StringBufFree(str);
}

// Prints a message into a window, with the words of the word set
static void PrintFormattedMessage(Box2AppWork *app, u32 index, MessageData *messageData, u32 messageId, u32 x, u32 y,
                                  Font *font, u16 color) {
    StringBuf *str = GFL_MessageDataLoadStringBufferNew(messageData, messageId);

    GFL_WordSetFormatStringBuffer(app->wordSet, app->expandBuf, str);
    PrintWindow_Print(&app->windows[index], app->printQueue, x, y, app->expandBuf, font, color);
    GFL_StringBufFree(str);
}

static MessageData *LoadBoxMessageData(void) {
    return GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_BOX_WINDOWS, HEAPID_BOX2_APP);
}

void Box2Bmp_PrintTitle(Box2SystemWork *syswk) {
    Box2AppWork *app = syswk->app;
    MessageData *messageData;

    GFL_BitmapFill(BmpWindow_GetBitmap(app->windows[BOX2_WINDOW_TITLE].window), 0);
    messageData = LoadBoxMessageData();
    // The titles follow the modes, from Deposit Pokémon on
    PrintMessage(app, BOX2_WINDOW_TITLE, messageData, syswk->param->mode + BoxWindows_Text_DepositPokemon, 0, 8,
                 app->font, BOX2_COLOR_NORMAL);
    GFL_MessageDataFree(messageData);
    PushWindowScreen(&syswk->app->windows[BOX2_WINDOW_TITLE]);
}

void Box2Bmp_PrintInfoLabels(Box2SystemWork *syswk) {
    Box2AppWork *app = syswk->app;

    GFL_BitmapFill(BmpWindow_GetBitmap(app->windows[BOX2_WINDOW_MOVES_LABEL].window), 0);
    GFL_BitmapFill(BmpWindow_GetBitmap(app->windows[BOX2_WINDOW_NATURE_LABEL].window), 0);
    GFL_BitmapFill(BmpWindow_GetBitmap(app->windows[BOX2_WINDOW_ABILITY_LABEL].window), 0);
    GFL_BitmapFill(BmpWindow_GetBitmap(app->windows[BOX2_WINDOW_ITEM_LABEL].window), 0);
    PrintMessage(app, BOX2_WINDOW_MOVES_LABEL, app->messageData, Box_Text_MovesLearned, 0, 0, app->font,
                 BOX2_COLOR_NORMAL);
    PrintMessage(app, BOX2_WINDOW_NATURE_LABEL, app->messageData, Box_Text_Nature, 0, 0, app->font, BOX2_COLOR_NORMAL);
    PrintMessage(app, BOX2_WINDOW_ABILITY_LABEL, app->messageData, Box_Text_Ability, 0, 0, app->font,
                 BOX2_COLOR_NORMAL);
    PrintMessage(app, BOX2_WINDOW_ITEM_LABEL, app->messageData, Box_Text_Item, 0, 0, app->font, BOX2_COLOR_NORMAL);
}

// The species
static void PrintInfoSpecies(Box2AppWork *app, Box2PokemonInfo *info, u32 index) {
    GFL_BitmapFill(BmpWindow_GetBitmap(app->windows[index].window), 0);
    if (info->egg == FALSE) {
        setBoxPokemonSpeciesNameToStringBuffer(app->wordSet, 0, info->pkm);
        PrintFormattedMessage(app, index, app->messageData, Box_Text_Empty, 0, 0, app->font, BOX2_COLOR_NORMAL);
    } else {
        RequestFlushChar(app, index);
        return;
    }
    PushWindowScreen(&app->windows[index]);
}

// The nickname
static void PrintInfoNickname(Box2AppWork *app, Box2PokemonInfo *info, u32 index) {
    GFL_BitmapFill(BmpWindow_GetBitmap(app->windows[index].window), 0);
    loadBoxPokemonNameToStringBuffer(app->wordSet, 0, info->pkm);
    PrintFormattedMessage(app, index, app->messageData, Box_Text_Empty_2, 0, 0, app->font, BOX2_COLOR_NORMAL);
    PushWindowScreen(&app->windows[index]);
}

// The level
static void PrintInfoLevel(Box2AppWork *app, Box2PokemonInfo *info, u32 index) {
    u32 width;

    GFL_BitmapFill(BmpWindow_GetBitmap(app->windows[index].window), 0);
    if (info->egg == FALSE) {
        PrintFormattedMessage(app, index, app->messageData, Box_Text_Lv, 0, 0, app->font, BOX2_COLOR_NORMAL);
        width = GFL_FontGetBlockWidth(app->expandBuf, app->font, 0);
        WordSetNumber(app->wordSet, 0, info->level, 3, 0, TRUE);
        PrintFormattedMessage(app, index, app->messageData, Box_Text_Empty_23, width, 0, app->font, BOX2_COLOR_NORMAL);
    } else {
        RequestFlushChar(app, index);
        return;
    }
    PushWindowScreen(&app->windows[index]);
}

// The sex
static void PrintInfoSex(Box2AppWork *app, Box2PokemonInfo *info, u32 index) {
    GFL_BitmapFill(BmpWindow_GetBitmap(app->windows[index].window), 0);
    if (info->egg == FALSE && info->sexPut == TRUE) {
        if (info->sex == GENDER_MALE) {
            PrintMessage(app, index, app->messageData, Box_Text_Empty_18, 0, 0, app->font, BOX2_COLOR_MALE);
        } else if (info->sex == GENDER_FEMALE) {
            PrintMessage(app, index, app->messageData, Box_Text_Empty_19, 0, 0, app->font, BOX2_COLOR_FEMALE);
        } else {
            RequestFlushChar(app, index);
            return;
        }
    } else {
        RequestFlushChar(app, index);
        return;
    }
    PushWindowScreen(&app->windows[index]);
}

// The Pokédex number, in the national or the regional Pokédex
static void PrintInfoDexNumber(Box2SystemWork *syswk, Box2PokemonInfo *info, u32 index) {
    u32 width;
    u16 number;

    GFL_BitmapFill(BmpWindow_GetBitmap(syswk->app->windows[index].window), 0);
    if (info->egg == FALSE) {
        if (syswk->app->nationalDex == TRUE) {
            number = info->species;
        } else {
            number = syswk->app->regionalDex[info->species];
        }
        if (number != BOX2_REGIONAL_DEX_NONE) {
            PrintFormattedMessage(syswk->app, index, syswk->app->messageData, Box_Text_No, 0, 0, syswk->app->font,
                                  BOX2_COLOR_NORMAL);
            width = GFL_FontGetBlockWidth(syswk->app->expandBuf, syswk->app->font, 0);
            WordSetNumber(syswk->app->wordSet, 0, number, 3, 2, TRUE);
            PrintFormattedMessage(syswk->app, index, syswk->app->messageData, Box_Text_Empty_24, width, 0,
                                  syswk->app->font, BOX2_COLOR_NORMAL);
        } else {
            RequestFlushChar(syswk->app, index);
            return;
        }
    } else {
        RequestFlushChar(syswk->app, index);
        return;
    }
    PushWindowScreen(&syswk->app->windows[index]);
}

// The nature
static void PrintInfoNature(Box2AppWork *app, Box2PokemonInfo *info, u32 index) {
    GFL_BitmapFill(BmpWindow_GetBitmap(app->windows[index].window), 0);
    if (info->egg == FALSE) {
        loadNatureToStringBuffer(app->wordSet, 0, info->nature);
        PrintFormattedMessage(app, index, app->messageData, Box_Text_Empty_21, 0, 0, app->font, BOX2_COLOR_NORMAL);
    } else {
        PrintMessage(app, index, app->messageData, Box_Text_Empty_25, 0, 0, app->font, BOX2_COLOR_NORMAL);
    }
    PushWindowScreen(&app->windows[index]);
}

// The ability
static void PrintInfoAbility(Box2AppWork *app, Box2PokemonInfo *info, u32 index) {
    GFL_BitmapFill(BmpWindow_GetBitmap(app->windows[index].window), 0);
    if (info->egg == FALSE) {
        loadAbilityNameToStringBuffer(app->wordSet, 0, info->ability);
        PrintFormattedMessage(app, index, app->messageData, Box_Text_Empty_20, 0, 0, app->font, BOX2_COLOR_NORMAL);
    } else {
        PrintMessage(app, index, app->messageData, Box_Text_Empty_25, 0, 0, app->font, BOX2_COLOR_NORMAL);
    }
    PushWindowScreen(&app->windows[index]);
}

// The held item
static void PrintInfoItem(Box2AppWork *app, Box2PokemonInfo *info, u32 index) {
    GFL_BitmapFill(BmpWindow_GetBitmap(app->windows[index].window), 0);
    if (info->item != ITEM_NONE) {
        loadItemNameToStringBuffer(app->wordSet, 0, info->item);
        PrintFormattedMessage(app, index, app->messageData, Box_Text_Empty_22, 0, 0, app->font, BOX2_COLOR_NORMAL);
    } else {
        PrintMessage(app, index, app->messageData, Box_Text_None, 0, 0, app->font, BOX2_COLOR_NORMAL);
    }
    PushWindowScreen(&app->windows[index]);
}

// The moves
static void PrintInfoMoves(Box2AppWork *app, Box2PokemonInfo *info, u32 index) {
    MessageData *messageData;
    u32 i;

    GFL_BitmapFill(BmpWindow_GetBitmap(app->windows[index].window), 0);
    messageData =
        GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_MOVE_NAMES, HEAPID_TAIL(HEAPID_BOX2_APP));
    if (info->egg == FALSE) {
        for (i = 0; i < 4; i++) {
            PrintMessage(app, index, messageData, info->moveId[i], 0, i * 16, app->font, BOX2_COLOR_NORMAL);
        }
    } else {
        PrintMessage(app, index, app->messageData, Box_Text_Empty_25, 0, 0, app->font, BOX2_COLOR_NORMAL);
    }
    GFL_MessageDataFree(messageData);
    PushWindowScreen(&app->windows[index]);
}

void Box2Bmp_PrintPokemonInfo(Box2SystemWork *syswk, Box2PokemonInfo *info) {
    PrintInfoSpecies(syswk->app, info, BOX2_WINDOW_SPECIES);
    PrintInfoNickname(syswk->app, info, BOX2_WINDOW_NICKNAME);
    PrintInfoLevel(syswk->app, info, BOX2_WINDOW_LEVEL);
    PrintInfoSex(syswk->app, info, BOX2_WINDOW_GENDER);
    PrintInfoDexNumber(syswk, info, BOX2_WIN_DEX_NUMBER);
    PrintInfoNature(syswk->app, info, BOX2_WINDOW_NATURE);
    PrintInfoAbility(syswk->app, info, BOX2_WINDOW_ABILITY);
    PrintInfoItem(syswk->app, info, BOX2_WINDOW_ITEM);
    PrintInfoMoves(syswk->app, info, BOX2_WINDOW_MOVES);
    PushWindowScreen(&syswk->app->windows[BOX2_WINDOW_MOVES_LABEL]);
    PushWindowScreen(&syswk->app->windows[BOX2_WINDOW_NATURE_LABEL]);
    PushWindowScreen(&syswk->app->windows[BOX2_WINDOW_ABILITY_LABEL]);
    PushWindowScreen(&syswk->app->windows[BOX2_WINDOW_ITEM_LABEL]);
}

void Box2Bmp_ClearPokemonInfo(Box2AppWork *app) {
    u32 i;

    for (i = 1; i <= 9; i++) {
        ClearWindowScreen(&app->windows[i]);
        GFL_BitmapFill(BmpWindow_GetBitmap(app->windows[i].window), 0);
        RequestFlushChar(app, i);
    }
    ClearWindowScreen(&app->windows[BOX2_WINDOW_MOVES_LABEL]);
    ClearWindowScreen(&app->windows[BOX2_WINDOW_NATURE_LABEL]);
    ClearWindowScreen(&app->windows[BOX2_WINDOW_ABILITY_LABEL]);
    ClearWindowScreen(&app->windows[BOX2_WINDOW_ITEM_LABEL]);
}

// Draws a button into a window: its frame from the tiles of the box's graphics, an arrow if asked, and the message
// centered on it
static void DrawButton(Box2SystemWork *syswk, u32 index, u32 messageId, u16 frame, u16 color, u32 arrow) {
    BmpWindow *window = syswk->app->windows[index].window;
    GFLBitmap *bitmap = BmpWindow_GetBitmap(window);
    u8 bg = BmpWindow_GetBGIndex(window);
    u8 x = BmpWindow_GetPositionX(window);
    u8 y = BmpWindow_GetPositionY(window);
    u8 width = BmpWindow_GetSizeX(window);
    u8 height = BmpWindow_GetSizeY(window);
    NNSG2dCharacterData *chars;
    void *buf;
    GFLBitmap *tile;
    u8 *pixels;
    u8 i;
    StringBuf *str;

    GFL_BitmapFill(bitmap, 4);

    buf = GFL_G2DIOReadBGNCGR(ARCID_BOX2, 62, TRUE, &chars, HEAPID_TAIL(HEAPID_BOX2_APP));
    pixels = chars->pRawData;
    frame *= 0x20;

    tile = GFL_BitmapWrap(&pixels[frame], 8, 8, 0x20, HEAPID_TAIL(HEAPID_BOX2_APP));
    GFL_BitmapCopyArea(tile, bitmap, 0, 0, 0, 0, 8, 8, 0xffff);
    GFL_BitmapFree(tile);

    tile = GFL_BitmapWrap(&pixels[frame + 0x40], 8, 8, 0x20, HEAPID_TAIL(HEAPID_BOX2_APP));
    GFL_BitmapCopyArea(tile, bitmap, 0, 0, (width - 1) * 8, 0, 8, 8, 0xffff);
    GFL_BitmapFree(tile);

    tile = GFL_BitmapWrap(&pixels[frame + 0xc0], 8, 8, 0x20, HEAPID_TAIL(HEAPID_BOX2_APP));
    GFL_BitmapCopyArea(tile, bitmap, 0, 0, 0, (height - 1) * 8, 8, 8, 0xffff);
    GFL_BitmapFree(tile);

    tile = GFL_BitmapWrap(&pixels[frame + 0x100], 8, 8, 0x20, HEAPID_TAIL(HEAPID_BOX2_APP));
    GFL_BitmapCopyArea(tile, bitmap, 0, 0, (width - 1) * 8, (height - 1) * 8, 8, 8, 0xffff);
    GFL_BitmapFree(tile);

    tile = GFL_BitmapWrap(&pixels[frame + 0x60], 8, 8, 0x20, HEAPID_TAIL(HEAPID_BOX2_APP));
    for (i = 1; i < height - 1; i++) {
        GFL_BitmapCopyArea(tile, bitmap, 0, 0, 0, i * 8, 8, 8, 0xffff);
    }
    GFL_BitmapFree(tile);

    tile = GFL_BitmapWrap(&pixels[frame + 0xa0], 8, 8, 0x20, HEAPID_TAIL(HEAPID_BOX2_APP));
    for (i = 1; i < height - 1; i++) {
        GFL_BitmapCopyArea(tile, bitmap, 0, 0, (width - 1) * 8, i * 8, 8, 8, 0xffff);
    }
    GFL_BitmapFree(tile);

    tile = GFL_BitmapWrap(&pixels[frame + 0x20], 8, 8, 0x20, HEAPID_TAIL(HEAPID_BOX2_APP));
    for (i = 1; i < width - 1; i++) {
        GFL_BitmapCopyArea(tile, bitmap, 0, 0, i * 8, 0, 8, 8, 0xffff);
    }
    GFL_BitmapFree(tile);

    tile = GFL_BitmapWrap(&pixels[frame + 0xe0], 8, 8, 0x20, HEAPID_TAIL(HEAPID_BOX2_APP));
    for (i = 1; i < width - 1; i++) {
        GFL_BitmapCopyArea(tile, bitmap, 0, 0, i * 8, (height - 1) * 8, 8, 8, 0xffff);
    }
    GFL_BitmapFree(tile);

    GFL_HeapFree(buf);

    if (arrow == TRUE) {
        buf = GFL_G2DIOReadBGNCGR(getUINarcIdx(), 32, FALSE, &chars, HEAPID_TAIL(HEAPID_BOX2_APP));
        tile = GFL_BitmapWrap((u8 *)chars->pRawData + 0x120, 16, 8, 0x20, HEAPID_TAIL(HEAPID_BOX2_APP));
        GFL_BitmapCopyArea(tile, bitmap, 0, 0, (width - 3) * 8, 8, 16, 8, 5);
        GFL_BitmapFree(tile);
        GFL_HeapFree(buf);
    }

    str = GFL_MessageDataLoadStringBufferNew(syswk->app->messageData, messageId);
    PrintStringAligned(&syswk->app->windows[index], syswk->app->printQueue, width * 8 / 2, 4, str, syswk->app->font,
                       color, PRINT_ALIGN_CENTER);
    GFL_StringBufFree(str);
}

static void DrawMenuButton(Box2SystemWork *syswk, u32 index, u32 messageId, u32 arrow) {
    DrawButton(syswk, index, messageId, 0, BOX2_COLOR_BUTTON, arrow);
}

static void DrawFrameButton(Box2SystemWork *syswk, u32 index, u32 messageId) {
    DrawButton(syswk, index, messageId, 0, BOX2_COLOR_BUTTON, FALSE);
}

// Makes a frame of a window's size on its BG, which shows the window
static void InitWindowFrame(BGWindowFrame *frames, u32 index, BmpWindow *window) {
    BGWindowFrame_InitFrame(frames, index, BmpWindow_GetBGIndex(window), BmpWindow_GetSizeX(window),
                            BmpWindow_GetSizeY(window));
    BGWindowFrame_WriteBmpWindow(frames, index, window);
}

void Box2Bmp_InitMenuFrames(Box2AppWork *app) {
    InitWindowFrame(app->bgWindowFrame, BOX2_FRAME_MENU_FIRST, app->windows[BOX2_WINDOW_MENU_FIRST].window);
    InitWindowFrame(app->bgWindowFrame, BOX2_FRAME_MENU_SECOND, app->windows[BOX2_WINDOW_MENU_SECOND].window);
    InitWindowFrame(app->bgWindowFrame, BOX2_FRAME_MENU_THIRD, app->windows[BOX2_WINDOW_MENU_THIRD].window);
    InitWindowFrame(app->bgWindowFrame, BOX2_FRAME_MENU_FOURTH, app->windows[BOX2_WINDOW_MENU_FOURTH].window);
    InitWindowFrame(app->bgWindowFrame, BOX2_FRAME_MENU_FIFTH, app->windows[BOX2_WINDOW_MENU_FIFTH].window);
    InitWindowFrame(app->bgWindowFrame, BOX2_FRAME_MENU_LAST, app->windows[BOX2_WINDOW_MENU_LAST].window);
}

void Box2Bmp_InitPartyButton(Box2SystemWork *syswk) {
    if (syswk->param->mode == BOX2_MODE_BATTLE_BOX) {
        DrawFrameButton(syswk, BOX2_WINDOW_PARTY_BUTTON, Box_Text_BattleBox);
    } else {
        DrawFrameButton(syswk, BOX2_WINDOW_PARTY_BUTTON, Box_Text_Party);
    }
    InitWindowFrame(syswk->app->bgWindowFrame, BOX2_FRAME_PARTY_BUTTON,
                    syswk->app->windows[BOX2_WINDOW_PARTY_BUTTON].window);
}

void Box2Bmp_InitBoxListButton(Box2SystemWork *syswk) {
    DrawFrameButton(syswk, BOX2_WINDOW_BOX_LIST_BUTTON, Box_Text_BoxList);
    InitWindowFrame(syswk->app->bgWindowFrame, BOX2_FRAME_BOX_LIST_BUTTON,
                    syswk->app->windows[BOX2_WINDOW_BOX_LIST_BUTTON].window);
}

// Draws a box's name, centered, into a text object
static void DrawTrayName(Box2SystemWork *syswk, u32 tray, u32 index) {
    StringBuf *str = GFL_StringBufCreate(20, HEAPID_TAIL(HEAPID_BOX2_APP));
    u32 x;

    loadBoxNameToStringBuffer(syswk->param->boxes, tray, str);
    GFL_BitmapFill(syswk->app->fontOam[index].bitmap, 0);
    x = (96 - GFL_FontGetBlockWidth(str, syswk->app->font, 0)) >> 1;
    GFL_TextRendererDrawToBitmapEx(syswk->app->fontOam[index].bitmap, x, 0, str, syswk->app->font, BOX2_COLOR_NORMAL);
    GFL_StringBufFree(str);
}

void Box2Bmp_PutTrayName(Box2SystemWork *syswk, u32 tray, u32 index) {
    DrawTrayName(syswk, tray, index);
    BmpOam_ActorBmpTrans(syswk->app->fontOam[index].oam);
}

void Box2Bmp_FlushTrayName(Box2SystemWork *syswk) {
    if (syswk->app->trayNamePending == TRUE) {
        BmpOam_ActorBmpTrans(syswk->app->fontOam[BOX2_FONT_OAM_BOX_NAME].oam);
        syswk->app->trayNamePending = FALSE;
    }
}

void Box2Bmp_DrawScrolledTrayName(Box2SystemWork *syswk, u32 mv) {
    u32 tray = mv + syswk->trayScroll;

    if (tray >= syswk->trayMax) {
        tray -= syswk->trayMax;
    }
    DrawTrayName(syswk, tray, BOX2_FONT_OAM_BOX_NAME);
    syswk->app->trayNamePending = TRUE;
}

// Draws how many Pokémon a box holds into a text object
void Box2Bmp_PutTrayCount(Box2SystemWork *syswk, u32 tray, u32 index) {
    StringBuf *str = GFL_MessageDataLoadStringBufferNew(syswk->app->messageData, Box_Text_Empty_7);
    u32 count = howManyPokesInGeneralAreInBox(syswk->param->boxes, tray);

    WordSetNumber(syswk->app->wordSet, 0, count, 2, 0, TRUE);
    GFL_WordSetFormatStringBuffer(syswk->app->wordSet, syswk->app->expandBuf, str);
    GFL_BitmapFill(syswk->app->fontOam[index].bitmap, 0);
    if (count == BOX2_TRAY_POKEMON_MAX) {
        GFL_TextRendererDrawToBitmapEx(syswk->app->fontOam[index].bitmap, 0, 0, syswk->app->expandBuf,
                                       syswk->app->smallFont, BOX2_COLOR_FULL);
    } else {
        GFL_TextRendererDrawToBitmapEx(syswk->app->fontOam[index].bitmap, 0, 0, syswk->app->expandBuf,
                                       syswk->app->smallFont, BOX2_COLOR_NORMAL);
    }
    GFL_StringBufFree(str);
    BmpOam_ActorBmpTrans(syswk->app->fontOam[index].oam);
}

static void InitMarkingButtons(Box2SystemWork *syswk) {
    DrawMenuButton(syswk, BOX2_WINDOW_MARK_CONFIRM, Box_Text_Confirm, FALSE);
    DrawMenuButton(syswk, BOX2_WINDOW_MARK_CANCEL, Box_Text_Cancel_3, TRUE);
    BGWindowFrame_SetPalette(syswk->app->bgWindowFrame, BOX2_FRAME_MARKINGS, 0, 9, 11, 3, 12);
    BGWindowFrame_SetPalette(syswk->app->bgWindowFrame, BOX2_FRAME_MARKINGS, 0, 12, 11, 3, 12);
}

void Box2Bmp_InitMarkingFrame(Box2SystemWork *syswk) {
    BGWindowFrame_WriteBmpWindow(syswk->app->bgWindowFrame, BOX2_FRAME_MARKINGS,
                                 syswk->app->windows[BOX2_WINDOW_MARK_CONFIRM].window);
    BGWindowFrame_WriteBmpWindow(syswk->app->bgWindowFrame, BOX2_FRAME_MARKINGS,
                                 syswk->app->windows[BOX2_WINDOW_MARK_CANCEL].window);
    InitMarkingButtons(syswk);
}

void Box2Bmp_OpenMenu(Box2SystemWork *syswk, const Box2MenuItem *items, u32 count) {
    u16 width, height;
    u32 i = 0;

    BGWindowFrame_GetSize(syswk->app->bgWindowFrame, BOX2_FRAME_MENU_FIRST, &width, &height);
    for (; i < count; i++) {
        const Box2MenuItem *item = &items[count - 1 - i];

        if (item->type == BOX2_MENU_ITEM_PLAIN) {
            DrawMenuButton(syswk, 19 - i, item->messageId, FALSE);
        } else {
            DrawMenuButton(syswk, 19 - i, item->messageId, TRUE);
        }
        BGWindowFrame_SetPalette(syswk->app->bgWindowFrame, 5 - i, 0, 0, width, height, 12);
    }
    for (; count < 6; count++) {
        u32 index = 19 - count;

        GFL_BitmapFill(BmpWindow_GetBitmap(syswk->app->windows[index].window), 0);
        RequestFlushChar(syswk->app, index);
    }
}

static void DrawMessageWindowFrame(Box2SystemWork *syswk, BmpWindow *window) {
    GFL_BitmapFill(BmpWindow_GetBitmap(window), 15);
    BmpWindow_DrawFrame(window, 2, syswk->app->cursorChars, 10);
}

void Box2Bmp_ClearMessageWindow(Box2AppWork *app, u32 index) {
    BmpWindow_ClearFrame(app->windows[index].window, 1);
}

void Box2Bmp_ClearMessageWindowNow(Box2AppWork *app, u32 index) {
    BmpWindow_ClearFrame(app->windows[index].window, 0);
}

// Prints a message of the box's messages into a message window
static void PrintBoxMessage(Box2SystemWork *syswk, u32 messageId, u32 index) {
    MessageData *messageData = LoadBoxMessageData();

    DrawMessageWindowFrame(syswk, syswk->app->windows[index].window);
    PrintFormattedMessage(syswk->app, index, messageData, messageId, 0, 0, syswk->app->font, BOX2_COLOR_MESSAGE);
    PushWindowScreen(&syswk->app->windows[index]);
    GFL_MessageDataFree(messageData);
    Box2Obj_HideButtons(syswk);
}

void Box2Bmp_PrintContinue(Box2SystemWork *syswk, u32 index) {
    if (syswk->param->mode == BOX2_MODE_DREAM_WORLD) {
        PrintBoxMessage(syswk, BoxWindows_Text_SelectAnotherPokemon, index);
    } else {
        PrintBoxMessage(syswk, BoxWindows_Text_ContinueBoxOperations, index);
    }
}

void Box2Bmp_PrintTakeItem(Box2SystemWork *syswk, u32 item, u32 index) {
    loadItemNameToStringBuffer(syswk->app->wordSet, 0, item);
    PrintBoxMessage(syswk, BoxWindows_Text_Take, index);
}

void Box2Bmp_PrintMailCantTake(Box2SystemWork *syswk, u32 index) {
    PrintBoxMessage(syswk, BoxWindows_Text_MailCantTakenAway, index);
}

void Box2Bmp_PrintMailCantMove(Box2SystemWork *syswk, u32 index) {
    PrintBoxMessage(syswk, BoxWindows_Text_MailCannotMoved, index);
}

void Box2Bmp_PrintTookItem(Box2SystemWork *syswk, u32 item, u32 index) {
    loadItemNameToStringBuffer(syswk->app->wordSet, 0, item);
    PrintBoxMessage(syswk, BoxWindows_Text_Took, index);
}

void Box2Bmp_PrintBagFull(Box2SystemWork *syswk, u32 index) {
    PrintBoxMessage(syswk, BoxWindows_Text_BagFull, index);
}

void Box2Bmp_PrintGiveItem(Box2SystemWork *syswk, u32 item, u32 index) {
    if (item == ITEM_NONE) {
        loadItemNameToStringBuffer(syswk->app->wordSet, 0, ITEM_GRISEOUS_ORB);
        PrintBoxMessage(syswk, BoxWindows_Text_CannotHold, index);
    } else if (PML_ItemIsMail(item) == TRUE) {
        PrintBoxMessage(syswk, BoxWindows_Text_CannotHoldMailHere, index);
    } else {
        loadItemNameToStringBuffer(syswk->app->wordSet, 0, item);
        PrintBoxMessage(syswk, BoxWindows_Text_NowBeingHeld, index);
    }
}

void Box2Bmp_PrintTouchMark(Box2SystemWork *syswk, u32 index) {
    PrintBoxMessage(syswk, BoxWindows_Text_TouchMark, index);
}

void Box2Bmp_PrintReleaseMessage(Box2SystemWork *syswk, u32 type, u32 index) {
    u32 messageId;

    switch (type) {
    case BOX2_RELEASE_MESSAGE_ASK:
        messageId = BoxWindows_Text_ReleasePokemon;
        break;
    case BOX2_RELEASE_MESSAGE_RELEASED:
        messageId = BoxWindows_Text_Released;
        loadBoxPokemonNameToStringBuffer(syswk->app->wordSet, 0, Box2Main_GetBoxPkm(syswk, syswk->tray, syswk->pos));
        break;
    case BOX2_RELEASE_MESSAGE_BYE_BYE:
        messageId = BoxWindows_Text_ByeBye;
        loadBoxPokemonNameToStringBuffer(syswk->app->wordSet, 0, Box2Main_GetBoxPkm(syswk, syswk->tray, syswk->pos));
        break;
    case BOX2_RELEASE_MESSAGE_EGG:
        messageId = BoxWindows_Text_CantReleaseEgg;
        break;
    case BOX2_RELEASE_MESSAGE_FUSED_KYUREM:
        messageId = BoxWindows_Text_CantReleaseFusedKyurem;
        break;
    case BOX2_RELEASE_MESSAGE_CAME_BACK:
        messageId = BoxWindows_Text_CameBack;
        loadBoxPokemonNameToStringBuffer(syswk->app->wordSet, 0, Box2Main_GetBoxPkm(syswk, syswk->tray, syswk->pos));
        break;
    case BOX2_RELEASE_MESSAGE_WORRIED:
        messageId = BoxWindows_Text_WorriedAbout;
        break;
    case BOX2_RELEASE_MESSAGE_LAST_POKEMON:
        messageId = BoxWindows_Text_ThatsLastPokemon;
        break;
    }
    PrintBoxMessage(syswk, messageId, index);
}

void Box2Bmp_PrintPrompt(Box2SystemWork *syswk, u32 type, u32 index) {
    u32 messageId;

    switch (type) {
    case BOX2_PROMPT_WHAT_TO_DO:
        messageId = BoxWindows_Text_WhatWant;
        break;
    case BOX2_PROMPT_JUMP_TO_BOX:
        messageId = BoxWindows_Text_JumpWhichBox;
        break;
    case BOX2_PROMPT_THEME:
        messageId = BoxWindows_Text_PleasePickTheme;
        break;
    case BOX2_PROMPT_WALLPAPER:
        messageId = BoxWindows_Text_PickWallpaper;
        break;
    }
    PrintBoxMessage(syswk, messageId, index);
}

void Box2Bmp_PrintPokemonMoveMessage(Box2SystemWork *syswk, u32 pos, u32 type, u32 index) {
    u32 messageId;

    switch (type) {
    case BOX2_POKEMOVE_MESSAGE_WHICH_TO_TAKE:
        messageId = BoxWindows_Text_WhichOneWillTake;
        break;
    case BOX2_POKEMOVE_MESSAGE_SELECTED:
        messageId = BoxWindows_Text_Selected;
        loadBoxPokemonNameToStringBuffer(syswk->app->wordSet, 0, Box2Main_GetBoxPkm(syswk, syswk->tray, syswk->pos));
        break;
    case BOX2_POKEMOVE_MESSAGE_PARTY_FULL:
        messageId = BoxWindows_Text_PartysFull;
        break;
    case BOX2_POKEMOVE_MESSAGE_WHICH_BOX:
        messageId = BoxWindows_Text_PlaceWhichBox;
        break;
    case BOX2_POKEMOVE_MESSAGE_BOX_FULL:
        messageId = BoxWindows_Text_BoxFull;
        break;
    case BOX2_POKEMOVE_MESSAGE_REMOVE_MAIL:
        messageId = BoxWindows_Text_PleaseRemoveMail;
        break;
    }
    PrintBoxMessage(syswk, messageId, index);
}

void Box2Bmp_PrintItemMessage(Box2SystemWork *syswk, u32 type, u32 index) {
    u32 messageId;

    switch (type) {
    case BOX2_ITEM_MESSAGE_CAN_HOLD:
        messageId = BoxWindows_Text_CanHoldItem;
        break;
    case BOX2_ITEM_MESSAGE_SELECTED:
        messageId = BoxWindows_Text_Selected_2;
        loadItemNameToStringBuffer(syswk->app->wordSet, 0, syswk->app->getItem);
        break;
    case BOX2_ITEM_MESSAGE_PUT_AWAY:
        messageId = BoxWindows_Text_PutAway;
        loadItemNameToStringBuffer(syswk->app->wordSet, 0, syswk->app->getItem);
        break;
    case BOX2_ITEM_MESSAGE_PLACED_IN_BAG:
        messageId = BoxWindows_Text_PlacedBag;
        loadItemNameToStringBuffer(syswk->app->wordSet, 0, syswk->app->getItem);
        break;
    case BOX2_ITEM_MESSAGE_MAIL_CANT_TAKE:
        messageId = BoxWindows_Text_MailCantTakenAway;
        break;
    case BOX2_ITEM_MESSAGE_EGG_CANT_HOLD:
        messageId = BoxWindows_Text_EggCantHoldItem;
        break;
    case BOX2_ITEM_MESSAGE_BAG_FULL:
        messageId = BoxWindows_Text_BagFull;
        break;
    case BOX2_ITEM_MESSAGE_MAIL_CANT_MOVE:
        messageId = BoxWindows_Text_MailCannotMoved_2;
        break;
    }
    PrintBoxMessage(syswk, messageId, index);
}

void Box2Bmp_PrintDenyMessage(Box2SystemWork *syswk, u32 type, u32 index) {
    u32 messageId;

    switch (type) {
    case BOX2_MOVE_ERR_MAIL:
        messageId = BoxWindows_Text_HasMail;
        break;
    case BOX2_MOVE_ERR_LAST_BATTLER:
        messageId = BoxWindows_Text_YoureOutPokemonCan;
        break;
    case BOX2_MOVE_ERR_EGG:
        messageId = BoxWindows_Text_EggsCannotSelected;
        break;
    case BOX2_MOVE_ERR_NOT_SLEEPY:
        messageId = BoxWindows_Text_PokemonDoesntSeemSleepy;
        break;
    }
    PrintBoxMessage(syswk, messageId, index);
}

void Box2Bmp_PrintTuckIn(Box2SystemWork *syswk) {
    loadBoxPokemonNameToStringBuffer(syswk->app->wordSet, 0, Box2Main_GetBoxPkm(syswk, syswk->tray, syswk->pos));
    PrintBoxMessage(syswk, BoxWindows_Text_WillTuckedOk, BOX2_WINDOW_MESSAGE_TALL);
}

void Box2Bmp_PrintBattleBoxLocked(Box2SystemWork *syswk, BOOL items) {
    if (items == FALSE) {
        PrintBoxMessage(syswk, BoxWindows_Text_BattleBoxLockedCannot, BOX2_WINDOW_MESSAGE_TALL);
    } else {
        PrintBoxMessage(syswk, BoxWindows_Text_BattleBoxLockedItems, BOX2_WINDOW_MESSAGE_TALL);
    }
}

// Draws how many Pokémon the picked range holds into a text object
void Box2Bmp_PutRangeCount(Box2SystemWork *syswk) {
    u16 rowWidth = Box2Main_GetRowWidth(syswk, syswk->pos);
    u16 count = 0;
    u16 x, y;
    StringBuf *str;

    for (y = 0; y < syswk->app->rangeHeight; y++) {
        for (x = 0; x < syswk->app->rangeWidth; x++) {
            if (syswk->app->rangeFlags[y * rowWidth + x] != 0) {
                count++;
            }
        }
    }
    str = GFL_MessageDataLoadStringBufferNew(syswk->app->messageData, Box_Text_Empty_7);
    WordSetNumber(syswk->app->wordSet, 0, count, 2, 1, TRUE);
    GFL_WordSetFormatStringBuffer(syswk->app->wordSet, syswk->app->expandBuf, str);
    GFL_BitmapFill(syswk->app->fontOam[BOX2_FONT_OAM_RANGE_COUNT].bitmap, 0);
    GFL_TextRendererDrawToBitmapEx(syswk->app->fontOam[BOX2_FONT_OAM_RANGE_COUNT].bitmap, 0, 0, syswk->app->expandBuf,
                                   syswk->app->smallFont, BOX2_COLOR_NORMAL);
    GFL_StringBufFree(str);
    BmpOam_ActorBmpTrans(syswk->app->fontOam[BOX2_FONT_OAM_RANGE_COUNT].oam);
}
