#include "types.h"
#include "app/trainer_card/trainer_card.h"
#include "constants/arc.h"
#include "constants/text_banks.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "system/easy_chat/easy_chat_draw.h"
#include "system/game/game_data.h"
#include "system/game/game_playtime.h"
#include "system/net/net_union_view.h"
#include "system/save_data/save_data_time_signature.h"
#include "system/ui/ui_bmp_window_frame.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_string_tool.h"
#include "system/ui/ui_word_set.h"

// The trainer card screen's windows and what is printed in them: the front's fields and the rows of the back's list.
// The ROM has no name for this file; trcard_bmp.c is a guess

// The rows of the back's list
enum {
    TRAINER_CARD_ROW_TRAINER_ID,
    TRAINER_CARD_ROW_PLAY_TIME,
    TRAINER_CARD_ROW_START_LABEL,
    TRAINER_CARD_ROW_START_DATE,
    TRAINER_CARD_ROW_CLEAR_LABEL,
    TRAINER_CARD_ROW_CLEAR_DATE,
    TRAINER_CARD_ROW_TIMES_LINKED,
    TRAINER_CARD_ROW_LINK_BATTLES,
    TRAINER_CARD_ROW_LINK_BATTLE_WINS,
    TRAINER_CARD_ROW_LINK_BATTLE_LOSSES,
    TRAINER_CARD_ROW_LINK_TRADES,
    TRAINER_CARD_ROW_WILD_ENCOUNTERS,
    TRAINER_CARD_ROW_TRAINERS_BATTLED,
    TRAINER_CARD_ROW_PASSERBY_COUNT,
    TRAINER_CARD_ROW_FEELING_CHECKS,
    TRAINER_CARD_ROW_PASS_POWERS,
    TRAINER_CARD_ROW_FUNFEST_MISSIONS,
    TRAINER_CARD_ROW_MOVIE_SHOOTS,
    TRAINER_CARD_ROW_MUSICAL_PERFORMANCES,
    TRAINER_CARD_ROW_PWT_WINS,
    TRAINER_CARD_ROW_AVENUE_NAME,
    TRAINER_CARD_ROW_AVENUE,
    TRAINER_CARD_ROW_PALETTE_PARK,
    TRAINER_CARD_ROW_BATTLE_TEST,
};

typedef struct {
    u8 bg;
    u8 x;
    u8 y;
    u8 width;
    u8 height;
    u8 palette;
} TrainerCardBmpWindowDef;

static void TrainerCardBmp_Print(BmpWin *win, TrainerCardWork *wk, int x, int y, StrBuf *stringBuffer, int color);
static void TrainerCardBmp_FormatAvenueLabel(TrainerCardWork *wk, StrBuf *dest, int label);
static void TrainerCardBmp_DrawRow(TrainerCardWork *wk, BmpWin *win, u32 row, int y, int color);
static void TrainerCardBmp_AddRow(TrainerCardWork *wk, int row);
static void TrainerCardBmp_PrintNumber(TrainerCardWork *wk, BmpWin *win, int x, int margin, int y, StrBuf *tmp,
                                       u32 value, u8 digits, u32 pad, int color);
static void TrainerCardBmp_PrintMoney(TrainerCardWork *wk, BmpWin *win, int x, int margin, int y, StrBuf *tmp,
                                      u32 value, u8 digits, u32 pad, int format, int color);
static void TrainerCardBmp_PrintStartDate(TrainerCardWork *wk, BmpWin *win, int x, int margin, int y, StrBuf *tmp,
                                          u32 pad, int color);
static void TrainerCardBmp_PrintClearDate(TrainerCardWork *wk, BmpWin *win, int x, int margin, int y, StrBuf *tmp,
                                          u32 pad, int color);
static void TrainerCardBmp_PrintSeenCount(TrainerCardWork *wk, BmpWin *win, int x, int margin, int y, StrBuf *tmp,
                                          u32 value, u32 pad, int color);
static void TrainerCardBmp_PrintTimeNumber(TrainerCardWork *wk, BmpWin *win, int x, int margin, int y, StrBuf *tmp,
                                           u32 value, u8 digits, u32 pad, int unused1, int unused2, int color);
static void TrainerCardBmp_PrintRight(TrainerCardWork *wk, BmpWin *win, int x, int margin, int y, StrBuf *stringBuffer);
static void TrainerCardBmp_PrintPlayTime(TrainerCardWork *wk, BmpWin *win, int y, const TrainerCardData *data,
                                         StrBuf *tmp, int color);

// The text's colors: normally, and while the list is dragged
static const u16 sTrainerCardBmpColors[] = { 0x0440, 0x1060 };

// The front's windows that TrainerCardBmp_Flush shows
static const u8 sTrainerCardBmpFrontWins[] = { TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE };

static const TrainerCardBmpWindowDef sTrainerCardBmpWindowDefs[TRAINER_CARD_WIN_COUNT] = {
    { 7, 3, 4, 17, 2, 15 },  { 7, 3, 6, 17, 2, 15 },  { 7, 3, 8, 17, 2, 15 }, { 7, 3, 10, 17, 2, 15 },
    { 7, 3, 13, 27, 2, 15 }, { 7, 3, 15, 25, 4, 15 }, { 7, 2, 2, 28, 8, 15 }, { 4, 2, 1, 27, 4, 14 },
};

void TrainerCardBmp_Init(TrainerCardWork *wk) {
    const TrainerCardBmpWindowDef *defs = sTrainerCardBmpWindowDefs;
    u8 i;

    BmpWindow_InitAllocator(wk->heapId);
    for (i = 0; i < TRAINER_CARD_WIN_COUNT; i++) {
        wk->win[i] = BmpWindow_CreateDynamic(defs[i].bg, defs[i].x, defs[i].y, defs[i].width, defs[i].height,
                                             defs[i].palette, 1);
        GFL_BitmapFill(BmpWindow_GetBitmap(wk->win[i]), 0);
    }
    GFL_BGSystemFillChar(7, 0, 1, 0);
    LoadSystemMessageBox(4, 49, 13, wk->frameType, wk->heapId);
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, 4, 0x1c0, 0x20, wk->heapId);
    GFL_BGSystemQueueScriptLoad(7);
    GFL_BGSystemQueueScriptLoad(4);
    wk->printQueue = PrintQueue_CreateDefault(wk->heapId);
}

void TrainerCardBmp_Exit(TrainerCardWork *wk) {
    u16 i;

    PrintQueue_Free(wk->printQueue);
    for (i = 0; i < TRAINER_CARD_WIN_COUNT; i++) {
        BmpWindow_Free(wk->win[i]);
    }
    BmpWindow_FreeAllocator();
}

// The front: the name, the Pokédex count, the union room appearance, the personality, the money and the greeting
void TrainerCardBmp_DrawFront(TrainerCardWork *wk, BmpWin **win, const TrainerCardData *data) {
    u8 i;
    StrBuf *tmp;

    for (i = 0; i < 5; i++) {
        GFL_BitmapFill(BmpWindow_GetBitmap(win[i]), 0);
        if (i != TRAINER_CARD_WINDOW_POKEDEX || (i == TRAINER_CARD_WINDOW_POKEDEX && data->hasPokedex)) {
            GFL_TextRendererDrawToBitmap(BmpWindow_GetBitmap(win[i]), 0, 0, wk->labels[i], wk->font);
        }
    }
    tmp = wk->tmpBuf;
    GFL_StringBufLoadString(wk->nameBuf, data->name);
    TrainerCardBmp_PrintRight(wk, win[TRAINER_CARD_WINDOW_NAME], 136, 8, 0, wk->nameBuf);
    if (data->hasPokedex) {
        TrainerCardBmp_PrintSeenCount(wk, win[TRAINER_CARD_WINDOW_POKEDEX], 136, 8, 0, tmp, data->seenCount, 1,
                                      TRAINER_CARD_LIST_COLOR_NORMAL);
    }
    TrainerCardBmp_DrawUnionView(wk, data->unionView, FALSE);
    TrainerCardBmp_DrawPersonality(wk, data->personality, FALSE);
    TrainerCardBmp_PrintMoney(wk, win[TRAINER_CARD_WINDOW_MONEY], 216, 8, 0, tmp, data->money, 7, 1, 1,
                              TRAINER_CARD_LIST_COLOR_NORMAL);
    EasyChatDraw_SetBackColor(wk->easyChatDraw, 0);
    EasyChatDraw_Print(wk->easyChatDraw, win[TRAINER_CARD_WINDOW_GREETING], &wk->data->greeting, 0);
    if (wk->side != TRAINER_CARD_SIDE_FRONT) {
        EasyChatDraw_SetVisible(wk->easyChatDraw, 0, FALSE);
    }
}

// The name of the union room appearance's trainer class
void TrainerCardBmp_DrawUnionView(TrainerCardWork *wk, u32 view, BOOL flush) {
    MsgData *msgData =
        GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_TRAINER_CLASS_NAMES, wk->heapId);
    StrBuf *stringBuffer;
    u32 width;

    if (TimeSigSave_IsUnionViewChanged(getTimeSigSaveBlock(wk->param->gameData))) {
        stringBuffer = GFL_MessageDataLoadStringBufferNew(msgData, UnionView_GetClassNameId(view));
    } else {
        stringBuffer = GFL_MessageDataLoadStringBufferNew(msgData, 0);
    }
    width = GFL_FontGetBlockWidth(stringBuffer, wk->font, 0);
    GFL_BitmapFill(BmpWindow_GetBitmap(wk->win[TRAINER_CARD_WINDOW_UNION]), 0);
    GFL_TextRendererDrawToBitmap(BmpWindow_GetBitmap(wk->win[TRAINER_CARD_WINDOW_UNION]), 128 - width, 0, stringBuffer,
                                 wk->font);
    GFL_StringBufFree(stringBuffer);
    GFL_MessageDataFree(msgData);
    if (flush) {
        BmpWindow_FlushMap(wk->win[TRAINER_CARD_WINDOW_UNION]);
        BmpWindow_FlushChar(wk->win[TRAINER_CARD_WINDOW_UNION]);
        GFL_BGSystemQueueScriptLoad(7);
    }
}

void TrainerCardBmp_DrawPersonality(TrainerCardWork *wk, u32 personality, BOOL flush) {
    StrBuf *stringBuffer = GFL_MessageDataLoadStringBufferNew(wk->msgData, personality + 35);
    u32 width = GFL_FontGetBlockWidth(stringBuffer, wk->font, 0);

    GFL_BitmapFill(BmpWindow_GetBitmap(wk->win[TRAINER_CARD_WINDOW_PERSONALITY]), 0);
    GFL_TextRendererDrawToBitmap(BmpWindow_GetBitmap(wk->win[TRAINER_CARD_WINDOW_PERSONALITY]), 0, 0,
                                 wk->labels[TRAINER_CARD_WINDOW_PERSONALITY], wk->font);
    GFL_TextRendererDrawToBitmap(BmpWindow_GetBitmap(wk->win[TRAINER_CARD_WINDOW_PERSONALITY]), 128 - width, 0,
                                 stringBuffer, wk->font);
    GFL_StringBufFree(stringBuffer);
    if (flush) {
        BmpWindow_FlushMap(wk->win[TRAINER_CARD_WINDOW_PERSONALITY]);
        BmpWindow_FlushChar(wk->win[TRAINER_CARD_WINDOW_PERSONALITY]);
        GFL_BGSystemQueueScriptLoad(7);
    }
}

// Shows the windows of the side shown
void TrainerCardBmp_Flush(TrainerCardWork *wk, BmpWin **win) {
    int i;

    if (wk->side != TRAINER_CARD_SIDE_FRONT) {
        BmpWindow_FlushMap(win[TRAINER_CARD_WINDOW_LIST]);
        BmpWindow_FlushChar(win[TRAINER_CARD_WINDOW_LIST]);
    } else {
        for (i = 0; i <= TRAINER_CARD_WINDOW_GREETING; i++) {
            if (sTrainerCardBmpFrontWins[i]) {
                BmpWindow_FlushMap(win[i]);
                BmpWindow_FlushChar(win[i]);
            }
        }
    }
    GFL_BGSystemQueueScriptLoad(7);
    GFL_BGSystemQueueScriptLoad(4);
}

void TrainerCardBmp_DrawBack(TrainerCardWork *wk, BmpWin **win, TrainerCardData *data) {
    TrainerCardBmp_DrawList(wk, wk->scroll, FALSE, TRAINER_CARD_LIST_COLOR_NORMAL);
}

static void TrainerCardBmp_Print(BmpWin *win, TrainerCardWork *wk, int x, int y, StrBuf *stringBuffer, int color) {
    GFL_TextRendererDrawToBitmapEx(BmpWindow_GetBitmap(win), x, y, stringBuffer, wk->font,
                                   sTrainerCardBmpColors[color]);
}

// A label that names the player's Join Avenue
static void TrainerCardBmp_FormatAvenueLabel(TrainerCardWork *wk, StrBuf *dest, int label) {
    StrBuf *name = GFL_StringBufCreate(21, wk->heapId);

    GFL_StringBufLoadFixedString(name, wk->ownData->avenueName, 21);
    GFL_WordSetSetStringBuffer(wk->wordSet, 7, name, 0, 0, 0);
    GFL_WordSetFormatStringBuffer(wk->wordSet, dest, wk->labels[label]);
    GFL_StringBufFree(name);
}

static void TrainerCardBmp_DrawRow(TrainerCardWork *wk, BmpWin *win, u32 row, int y, int color) {
    TrainerCardData *data = wk->data;
    TrainerCardData *own = wk->ownData;
    StrBuf *tmp = wk->tmpBuf;

    switch (row) {
    case TRAINER_CARD_ROW_TRAINER_ID:
        TrainerCardBmp_Print(win, wk, 0, y, wk->labels[5], color);
        TrainerCardBmp_PrintNumber(wk, win, 96, 0, y, tmp, data->trainerId, 5, 2, color);
        break;
    case TRAINER_CARD_ROW_PLAY_TIME:
        TrainerCardBmp_Print(win, wk, 0, y, wk->labels[6], color);
        TrainerCardBmp_PrintPlayTime(wk, win, y, wk->data, wk->numberBuf, color);
        break;
    case TRAINER_CARD_ROW_START_LABEL:
        TrainerCardBmp_Print(win, wk, 0, y, wk->labels[7], color);
        break;
    case TRAINER_CARD_ROW_START_DATE:
        TrainerCardBmp_PrintStartDate(wk, win, 216, 0, y, tmp, 0, color);
        break;
    case TRAINER_CARD_ROW_CLEAR_LABEL:
        TrainerCardBmp_Print(win, wk, 0, y, wk->labels[8], color);
        break;
    case TRAINER_CARD_ROW_CLEAR_DATE:
        if (data->clearMonth != 0) {
            TrainerCardBmp_PrintClearDate(wk, win, 216, 0, y, tmp, 0, color);
        } else {
            u32 width = GFL_FontGetBlockWidth(wk->noClearBuf, wk->font, 0);

            TrainerCardBmp_Print(win, wk, 216 - width, y, wk->noClearBuf, color);
        }
        break;
    case TRAINER_CARD_ROW_TIMES_LINKED:
        TrainerCardBmp_Print(win, wk, 0, y, wk->labels[9], color);
        TrainerCardBmp_PrintNumber(wk, win, 216, 8, y, tmp, data->timesLinked, 9, 1, color);
        break;
    case TRAINER_CARD_ROW_LINK_BATTLES:
        TrainerCardBmp_Print(win, wk, 0, y, wk->labels[10], color);
        TrainerCardBmp_PrintNumber(wk, win, 216, 8, y, tmp, data->linkBattles, 9, 1, color);
        break;
    case TRAINER_CARD_ROW_LINK_BATTLE_WINS:
        TrainerCardBmp_Print(win, wk, 0, y, wk->labels[11], color);
        TrainerCardBmp_PrintNumber(wk, win, 216, 8, y, tmp, data->linkBattleWins, 9, 1, color);
        break;
    case TRAINER_CARD_ROW_LINK_BATTLE_LOSSES:
        TrainerCardBmp_Print(win, wk, 0, y, wk->labels[12], color);
        TrainerCardBmp_PrintNumber(wk, win, 216, 8, y, tmp, data->linkBattleLosses, 9, 1, color);
        break;
    case TRAINER_CARD_ROW_LINK_TRADES:
        TrainerCardBmp_Print(win, wk, 0, y, wk->labels[13], color);
        TrainerCardBmp_PrintNumber(wk, win, 216, 8, y, tmp, data->linkTrades, 9, 1, color);
        break;
    case TRAINER_CARD_ROW_WILD_ENCOUNTERS:
        TrainerCardBmp_Print(win, wk, 0, y, wk->labels[14], color);
        TrainerCardBmp_PrintNumber(wk, win, 216, 8, y, tmp, data->wildEncounters, 9, 1, color);
        break;
    case TRAINER_CARD_ROW_TRAINERS_BATTLED:
        TrainerCardBmp_Print(win, wk, 0, y, wk->labels[15], color);
        TrainerCardBmp_PrintNumber(wk, win, 216, 8, y, tmp, data->trainersBattled, 9, 1, color);
        break;
    case TRAINER_CARD_ROW_PASSERBY_COUNT:
        TrainerCardBmp_Print(win, wk, 0, y, wk->labels[16], color);
        TrainerCardBmp_PrintNumber(wk, win, 216, 8, y, tmp, data->passerbyCount, 5, 1, color);
        break;
    case TRAINER_CARD_ROW_FEELING_CHECKS:
        TrainerCardBmp_Print(win, wk, 0, y, wk->labels[17], color);
        TrainerCardBmp_PrintNumber(wk, win, 216, 8, y, tmp, data->feelingChecks, 4, 1, color);
        break;
    case TRAINER_CARD_ROW_PASS_POWERS:
        TrainerCardBmp_Print(win, wk, 0, y, wk->labels[18], color);
        TrainerCardBmp_PrintNumber(wk, win, 216, 8, y, tmp, data->passPowerCount, 2, 1, color);
        break;
    case TRAINER_CARD_ROW_FUNFEST_MISSIONS:
        TrainerCardBmp_Print(win, wk, 0, y, wk->labels[22], color);
        TrainerCardBmp_PrintNumber(wk, win, 216, 8, y, tmp, own->funfestMissions, 5, 1, color);
        break;
    case TRAINER_CARD_ROW_MOVIE_SHOOTS:
        TrainerCardBmp_Print(win, wk, 0, y, wk->labels[23], color);
        TrainerCardBmp_PrintNumber(wk, win, 216, 8, y, tmp, own->movieShoots, 4, 1, color);
        break;
    case TRAINER_CARD_ROW_MUSICAL_PERFORMANCES:
        TrainerCardBmp_Print(win, wk, 0, y, wk->labels[19], color);
        TrainerCardBmp_PrintNumber(wk, win, 216, 8, y, tmp, data->musicalPerformances, 4, 1, color);
        break;
    case TRAINER_CARD_ROW_PWT_WINS:
        TrainerCardBmp_Print(win, wk, 0, y, wk->labels[24], color);
        TrainerCardBmp_PrintNumber(wk, win, 216, 8, y, tmp, own->pwtWins, 5, 1, color);
        break;
    case TRAINER_CARD_ROW_AVENUE_NAME:
        TrainerCardBmp_FormatAvenueLabel(wk, tmp, 25);
        TrainerCardBmp_Print(win, wk, 0, y, tmp, color);
        break;
    case TRAINER_CARD_ROW_AVENUE:
        TrainerCardBmp_FormatAvenueLabel(wk, tmp, 26);
        TrainerCardBmp_Print(win, wk, 0, y, tmp, color);
        TrainerCardBmp_PrintNumber(wk, win, 216, 8, y, tmp, own->recommendedCustomers, 4, 1, color);
        break;
    case TRAINER_CARD_ROW_PALETTE_PARK:
        TrainerCardBmp_Print(win, wk, 0, y, wk->labels[20], color);
        TrainerCardBmp_PrintNumber(wk, win, 216, 8, y, tmp, data->paletteParkHighScore, 3, 1, color);
        break;
    case TRAINER_CARD_ROW_BATTLE_TEST:
        TrainerCardBmp_Print(win, wk, 0, y, wk->labels[21], color);
        TrainerCardBmp_PrintNumber(wk, win, 216, 8, y, tmp, data->battleTestHighScore, 4, 1, color);
        break;
    }
}

static void TrainerCardBmp_AddRow(TrainerCardWork *wk, int row) {
    wk->rows[wk->rowCount] = row;
    wk->rowCount++;
}

// The rows of the back's list: the first thirteen always, and the others once the card has something to show there
void TrainerCardBmp_InitRows(TrainerCardWork *wk, TrainerCardData *shown, TrainerCardData *own) {
    int i;

    for (i = 0; i < 13; i++) {
        TrainerCardBmp_AddRow(wk, i);
    }
    if (shown->cgearOn) {
        TrainerCardBmp_AddRow(wk, TRAINER_CARD_ROW_FEELING_CHECKS);
        TrainerCardBmp_AddRow(wk, TRAINER_CARD_ROW_PASSERBY_COUNT);
    }
    if (shown->showPassPowers) {
        TrainerCardBmp_AddRow(wk, TRAINER_CARD_ROW_PASS_POWERS);
    }
    if (shown->showMusicals) {
        TrainerCardBmp_AddRow(wk, TRAINER_CARD_ROW_MUSICAL_PERFORMANCES);
    }
    if (shown->showPalettePark) {
        TrainerCardBmp_AddRow(wk, TRAINER_CARD_ROW_PALETTE_PARK);
    }
    if (shown->showBattleTest) {
        TrainerCardBmp_AddRow(wk, TRAINER_CARD_ROW_BATTLE_TEST);
    }
    if (own->showFunfestMissions) {
        TrainerCardBmp_AddRow(wk, TRAINER_CARD_ROW_FUNFEST_MISSIONS);
    }
    if (own->showMovieShoots) {
        TrainerCardBmp_AddRow(wk, TRAINER_CARD_ROW_MOVIE_SHOOTS);
    }
    if (own->showPwtWins) {
        TrainerCardBmp_AddRow(wk, TRAINER_CARD_ROW_PWT_WINS);
    }
    if (own->showAvenue) {
        TrainerCardBmp_AddRow(wk, TRAINER_CARD_ROW_AVENUE_NAME);
        TrainerCardBmp_AddRow(wk, TRAINER_CARD_ROW_AVENUE);
    }
}

// The five rows of the list that show when it is scrolled by scroll, which is 0 or less
void TrainerCardBmp_DrawList(TrainerCardWork *wk, int scroll, BOOL flush, int color) {
    BmpWin *win = wk->win[TRAINER_CARD_WINDOW_LIST];
    int i;
    int y;
    int top;

    GFL_BitmapFill(BmpWindow_GetBitmap(win), 0);
    y = scroll % TRAINER_CARD_ROW_HEIGHT;
    top = -(scroll / TRAINER_CARD_ROW_HEIGHT);
    for (i = 0; i < 5; i++) {
        TrainerCardBmp_DrawRow(wk, win, wk->rows[top + i], y + i * TRAINER_CARD_ROW_HEIGHT, color);
    }
    if (flush) {
        BmpWindow_FlushChar(win);
        BmpWindow_FlushMap(win);
        GFL_BGSystemQueueScriptLoad(BmpWindow_GetBGIndex(win));
    }
}

// Prints a number that ends margin pixels before x
static void TrainerCardBmp_PrintNumber(TrainerCardWork *wk, BmpWin *win, int x, int margin, int y, StrBuf *tmp,
                                       u32 value, u8 digits, u32 pad, int color) {
    u32 width;

    GFL_WordSetFormatNumber(tmp, value, digits, pad, TRUE);
    width = GFL_FontGetBlockWidth(tmp, wk->font, 0);
    GFL_TextRendererDrawToBitmapEx(BmpWindow_GetBitmap(win), x - (width + margin), y, tmp, wk->font,
                                   sTrainerCardBmpColors[color]);
}

static void TrainerCardBmp_PrintMoney(TrainerCardWork *wk, BmpWin *win, int x, int margin, int y, StrBuf *tmp,
                                      u32 value, u8 digits, u32 pad, int format, int color) {
    u32 width;

    WordSetNumber(wk->wordSet, 0, value, digits, pad, TRUE);
    GFL_WordSetFormatStringBuffer(wk->wordSet, tmp, wk->formats[format]);
    width = GFL_FontGetBlockWidth(tmp, wk->font, 0);
    GFL_TextRendererDrawToBitmapEx(BmpWindow_GetBitmap(win), x - (width + margin), y, tmp, wk->font,
                                   sTrainerCardBmpColors[color]);
}

// The date the adventure started on
static void TrainerCardBmp_PrintStartDate(TrainerCardWork *wk, BmpWin *win, int x, int margin, int y, StrBuf *tmp,
                                          u32 pad, int color) {
    u32 width;

    WordSetNumber(wk->wordSet, 0, wk->data->startYear + 2000, 4, pad, TRUE);
    WordSetNumber(wk->wordSet, 1, wk->data->startMonth, 2, pad, TRUE);
    WordSetNumber(wk->wordSet, 2, wk->data->startDay, 2, pad, TRUE);
    GFL_WordSetFormatStringBuffer(wk->wordSet, tmp, wk->formats[2]);
    width = GFL_FontGetBlockWidth(tmp, wk->font, 0);
    GFL_TextRendererDrawToBitmapEx(BmpWindow_GetBitmap(win), x - (width + margin), y, tmp, wk->font,
                                   sTrainerCardBmpColors[color]);
}

// The date and time of the first Hall of Fame entry
static void TrainerCardBmp_PrintClearDate(TrainerCardWork *wk, BmpWin *win, int x, int margin, int y, StrBuf *tmp,
                                          u32 pad, int color) {
    u32 width;

    WordSetNumber(wk->wordSet, 0, wk->data->clearYear + 2000, 4, pad, TRUE);
    WordSetNumber(wk->wordSet, 1, wk->data->clearMonth, 2, pad, TRUE);
    WordSetNumber(wk->wordSet, 2, wk->data->clearDay, 2, pad, TRUE);
    WordSetNumber(wk->wordSet, 3, wk->data->clearHour, 2, 2, TRUE);
    WordSetNumber(wk->wordSet, 4, wk->data->clearMinute, 2, 2, TRUE);
    GFL_WordSetFormatStringBuffer(wk->wordSet, tmp, wk->formats[3]);
    width = GFL_FontGetBlockWidth(tmp, wk->font, 0);
    GFL_TextRendererDrawToBitmapEx(BmpWindow_GetBitmap(win), x - (width + margin), y, tmp, wk->font,
                                   sTrainerCardBmpColors[color]);
}

static void TrainerCardBmp_PrintSeenCount(TrainerCardWork *wk, BmpWin *win, int x, int margin, int y, StrBuf *tmp,
                                          u32 value, u32 pad, int color) {
    u32 width;

    WordSetNumber(wk->wordSet, 0, value, 3, pad, TRUE);
    GFL_WordSetFormatStringBuffer(wk->wordSet, tmp, wk->formats[4]);
    width = GFL_FontGetBlockWidth(tmp, wk->font, 0);
    GFL_TextRendererDrawToBitmapEx(BmpWindow_GetBitmap(win), x - (width + margin), y, tmp, wk->font,
                                   sTrainerCardBmpColors[color]);
}

// TrainerCardBmp_PrintNumber with two arguments that nothing reads
static void TrainerCardBmp_PrintTimeNumber(TrainerCardWork *wk, BmpWin *win, int x, int margin, int y, StrBuf *tmp,
                                           u32 value, u8 digits, u32 pad, int unused1, int unused2, int color) {
    u32 width;

    GFL_WordSetFormatNumber(tmp, value, digits, pad, TRUE);
    width = GFL_FontGetBlockWidth(tmp, wk->font, 0);
    GFL_TextRendererDrawToBitmapEx(BmpWindow_GetBitmap(win), x - (width + margin), y, tmp, wk->font,
                                   sTrainerCardBmpColors[color]);
}

static void TrainerCardBmp_PrintRight(TrainerCardWork *wk, BmpWin *win, int x, int margin, int y,
                                      StrBuf *stringBuffer) {
    u32 width = GFL_FontGetBlockWidth(stringBuffer, wk->font, 0);

    GFL_TextRendererDrawToBitmap(BmpWindow_GetBitmap(win), x - (width + margin), y, stringBuffer, wk->font);
}

// The play time, which keeps running on the player's own card
static void TrainerCardBmp_PrintPlayTime(TrainerCardWork *wk, BmpWin *win, int y, const TrainerCardData *data,
                                         StrBuf *tmp, int color) {
    int hours;

    if (data->playTime == NULL) {
        TrainerCardBmp_PrintTimeNumber(wk, win, 216, 0, y, tmp, data->playMinutes, 2, 2, 208, 16, color);
        TrainerCardBmp_PrintTimeNumber(wk, win, 216, 19, y, tmp, data->playHours, 3, 1, 173, 27, color);
        GFL_TextRendererDrawToBitmapEx(BmpWindow_GetBitmap(win), 198, y, wk->colonBuf, wk->font,
                                       sTrainerCardBmpColors[color]);
    } else {
        hours = PlayTime_GetHours(data->playTime);
        if (hours > 999) {
            hours = 999;
        }
        TrainerCardBmp_PrintTimeNumber(wk, win, 216, 0, y, tmp, PlayTime_GetMinutes(data->playTime), 2, 2, 208, 16,
                                       color);
        TrainerCardBmp_PrintTimeNumber(wk, win, 216, 19, y, tmp, hours, 3, 1, 173, 27, color);
        GFL_TextRendererDrawToBitmapEx(BmpWindow_GetBitmap(win), 198, y, wk->colonBuf, wk->font,
                                       sTrainerCardBmpColors[color]);
    }
}

void TrainerCardBmp_Stub(TrainerCardWork *wk, BmpWin *win, u32 a2, StrBuf *stringBuffer) {
}
