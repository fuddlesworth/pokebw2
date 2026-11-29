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

static void TrainerCardBmp_Print(BmpWindow *win, TrainerCardWork *work, int x, int y, StringBuf *stringBuffer,
                                 int color);
static void TrainerCardBmp_FormatAvenueLabel(TrainerCardWork *work, StringBuf *dest, int label);
static void TrainerCardBmp_DrawRow(TrainerCardWork *work, BmpWindow *win, u32 row, int y, int color);
static void TrainerCardBmp_AddRow(TrainerCardWork *work, int row);
static void TrainerCardBmp_PrintNumber(TrainerCardWork *work, BmpWindow *win, int x, int margin, int y, StringBuf *tmp,
                                       u32 value, u8 digits, u32 pad, int color);
static void TrainerCardBmp_PrintMoney(TrainerCardWork *work, BmpWindow *win, int x, int margin, int y, StringBuf *tmp,
                                      u32 value, u8 digits, u32 pad, int format, int color);
static void TrainerCardBmp_PrintStartDate(TrainerCardWork *work, BmpWindow *win, int x, int margin, int y,
                                          StringBuf *tmp, u32 pad, int color);
static void TrainerCardBmp_PrintClearDate(TrainerCardWork *work, BmpWindow *win, int x, int margin, int y,
                                          StringBuf *tmp, u32 pad, int color);
static void TrainerCardBmp_PrintSeenCount(TrainerCardWork *work, BmpWindow *win, int x, int margin, int y,
                                          StringBuf *tmp, u32 value, u32 pad, int color);
static void TrainerCardBmp_PrintTimeNumber(TrainerCardWork *work, BmpWindow *win, int x, int margin, int y,
                                           StringBuf *tmp, u32 value, u8 digits, u32 pad, int unused1, int unused2,
                                           int color);
static void TrainerCardBmp_PrintRight(TrainerCardWork *work, BmpWindow *win, int x, int margin, int y,
                                      StringBuf *stringBuffer);
static void TrainerCardBmp_PrintPlayTime(TrainerCardWork *work, BmpWindow *win, int y, const TrainerCardData *data,
                                         StringBuf *tmp, int color);

// The text's colors: normally, and while the list is dragged
static const u16 sTrainerCardBmpColors[] = { 0x0440, 0x1060 };

// The front's windows that TrainerCardBmp_Flush shows
static const u8 sTrainerCardBmpFrontWins[] = { TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE };

static const TrainerCardBmpWindowDef sTrainerCardBmpWindowDefs[TRAINER_CARD_WIN_COUNT] = {
    { 7, 3, 4, 17, 2, 15 },  { 7, 3, 6, 17, 2, 15 },  { 7, 3, 8, 17, 2, 15 }, { 7, 3, 10, 17, 2, 15 },
    { 7, 3, 13, 27, 2, 15 }, { 7, 3, 15, 25, 4, 15 }, { 7, 2, 2, 28, 8, 15 }, { 4, 2, 1, 27, 4, 14 },
};

void TrainerCardBmp_Init(TrainerCardWork *work) {
    const TrainerCardBmpWindowDef *defs = sTrainerCardBmpWindowDefs;
    u8 i;

    BmpWindow_InitAllocator(work->heapId);
    for (i = 0; i < TRAINER_CARD_WIN_COUNT; i++) {
        work->win[i] = BmpWindow_CreateDynamic(defs[i].bg, defs[i].x, defs[i].y, defs[i].width, defs[i].height,
                                               defs[i].palette, 1);
        GFL_BitmapFill(BmpWindow_GetBitmap(work->win[i]), 0);
    }
    GFL_BGSystemFillChar(7, 0, 1, 0);
    LoadSystemMessageBox(4, 49, 13, work->frameType, work->heapId);
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, 4, 0x1c0, 0x20, work->heapId);
    GFL_BGSystemQueueScriptLoad(7);
    GFL_BGSystemQueueScriptLoad(4);
    work->printQueue = PrintQueue_CreateDefault(work->heapId);
}

void TrainerCardBmp_Exit(TrainerCardWork *work) {
    u16 i;

    PrintQueue_Free(work->printQueue);
    for (i = 0; i < TRAINER_CARD_WIN_COUNT; i++) {
        BmpWindow_Free(work->win[i]);
    }
    BmpWindow_FreeAllocator();
}

// The front: the name, the Pokédex count, the union room appearance, the personality, the money and the greeting
void TrainerCardBmp_DrawFront(TrainerCardWork *work, BmpWindow **win, const TrainerCardData *data) {
    u8 i;
    StringBuf *tmp;

    for (i = 0; i < 5; i++) {
        GFL_BitmapFill(BmpWindow_GetBitmap(win[i]), 0);
        if (i != TRAINER_CARD_WINDOW_POKEDEX || (i == TRAINER_CARD_WINDOW_POKEDEX && data->hasPokedex)) {
            GFL_TextRendererDrawToBitmap(BmpWindow_GetBitmap(win[i]), 0, 0, work->labels[i], work->font);
        }
    }
    tmp = work->tmpBuf;
    GFL_StringBufLoadString(work->nameBuf, data->name);
    TrainerCardBmp_PrintRight(work, win[TRAINER_CARD_WINDOW_NAME], 136, 8, 0, work->nameBuf);
    if (data->hasPokedex) {
        TrainerCardBmp_PrintSeenCount(work, win[TRAINER_CARD_WINDOW_POKEDEX], 136, 8, 0, tmp, data->seenCount, 1,
                                      TRAINER_CARD_LIST_COLOR_NORMAL);
    }
    TrainerCardBmp_DrawUnionView(work, data->unionView, FALSE);
    TrainerCardBmp_DrawPersonality(work, data->personality, FALSE);
    TrainerCardBmp_PrintMoney(work, win[TRAINER_CARD_WINDOW_MONEY], 216, 8, 0, tmp, data->money, 7, 1, 1,
                              TRAINER_CARD_LIST_COLOR_NORMAL);
    EasyChatDraw_SetBackColor(work->easyChatDraw, 0);
    EasyChatDraw_Print(work->easyChatDraw, win[TRAINER_CARD_WINDOW_GREETING], &work->data->greeting, 0);
    if (work->side != TRAINER_CARD_SIDE_FRONT) {
        EasyChatDraw_SetVisible(work->easyChatDraw, 0, FALSE);
    }
}

// The name of the union room appearance's trainer class
void TrainerCardBmp_DrawUnionView(TrainerCardWork *work, u32 view, BOOL flush) {
    MessageData *messageData =
        GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_TRAINER_CLASS_NAMES, work->heapId);
    StringBuf *stringBuffer;
    u32 width;

    if (TimeSigSave_IsUnionViewChanged(getTimeSigSaveBlock(work->param->gameData))) {
        stringBuffer = GFL_MessageDataLoadStringBufferNew(messageData, UnionView_GetClassNameId(view));
    } else {
        stringBuffer = GFL_MessageDataLoadStringBufferNew(messageData, 0);
    }
    width = GFL_FontGetBlockWidth(stringBuffer, work->font, 0);
    GFL_BitmapFill(BmpWindow_GetBitmap(work->win[TRAINER_CARD_WINDOW_UNION]), 0);
    GFL_TextRendererDrawToBitmap(BmpWindow_GetBitmap(work->win[TRAINER_CARD_WINDOW_UNION]), 128 - width, 0,
                                 stringBuffer, work->font);
    GFL_StringBufFree(stringBuffer);
    GFL_MessageDataFree(messageData);
    if (flush) {
        BmpWindow_FlushMap(work->win[TRAINER_CARD_WINDOW_UNION]);
        BmpWindow_FlushChar(work->win[TRAINER_CARD_WINDOW_UNION]);
        GFL_BGSystemQueueScriptLoad(7);
    }
}

void TrainerCardBmp_DrawPersonality(TrainerCardWork *work, u32 personality, BOOL flush) {
    StringBuf *stringBuffer = GFL_MessageDataLoadStringBufferNew(work->messageData, personality + 35);
    u32 width = GFL_FontGetBlockWidth(stringBuffer, work->font, 0);

    GFL_BitmapFill(BmpWindow_GetBitmap(work->win[TRAINER_CARD_WINDOW_PERSONALITY]), 0);
    GFL_TextRendererDrawToBitmap(BmpWindow_GetBitmap(work->win[TRAINER_CARD_WINDOW_PERSONALITY]), 0, 0,
                                 work->labels[TRAINER_CARD_WINDOW_PERSONALITY], work->font);
    GFL_TextRendererDrawToBitmap(BmpWindow_GetBitmap(work->win[TRAINER_CARD_WINDOW_PERSONALITY]), 128 - width, 0,
                                 stringBuffer, work->font);
    GFL_StringBufFree(stringBuffer);
    if (flush) {
        BmpWindow_FlushMap(work->win[TRAINER_CARD_WINDOW_PERSONALITY]);
        BmpWindow_FlushChar(work->win[TRAINER_CARD_WINDOW_PERSONALITY]);
        GFL_BGSystemQueueScriptLoad(7);
    }
}

// Shows the windows of the side shown
void TrainerCardBmp_Flush(TrainerCardWork *work, BmpWindow **win) {
    int i;

    if (work->side != TRAINER_CARD_SIDE_FRONT) {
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

void TrainerCardBmp_DrawBack(TrainerCardWork *work, BmpWindow **win, TrainerCardData *data) {
    TrainerCardBmp_DrawList(work, work->scroll, FALSE, TRAINER_CARD_LIST_COLOR_NORMAL);
}

static void TrainerCardBmp_Print(BmpWindow *win, TrainerCardWork *work, int x, int y, StringBuf *stringBuffer,
                                 int color) {
    GFL_TextRendererDrawToBitmapEx(BmpWindow_GetBitmap(win), x, y, stringBuffer, work->font,
                                   sTrainerCardBmpColors[color]);
}

// A label that names the player's Join Avenue
static void TrainerCardBmp_FormatAvenueLabel(TrainerCardWork *work, StringBuf *dest, int label) {
    StringBuf *name = GFL_StringBufCreate(21, work->heapId);

    GFL_StringBufLoadFixedString(name, work->ownData->avenueName, 21);
    GFL_WordSetSetStringBuffer(work->wordSet, 7, name, 0, 0, 0);
    GFL_WordSetFormatStringBuffer(work->wordSet, dest, work->labels[label]);
    GFL_StringBufFree(name);
}

static void TrainerCardBmp_DrawRow(TrainerCardWork *work, BmpWindow *win, u32 row, int y, int color) {
    TrainerCardData *data = work->data;
    TrainerCardData *own = work->ownData;
    StringBuf *tmp = work->tmpBuf;

    switch (row) {
    case TRAINER_CARD_ROW_TRAINER_ID:
        TrainerCardBmp_Print(win, work, 0, y, work->labels[5], color);
        TrainerCardBmp_PrintNumber(work, win, 96, 0, y, tmp, data->trainerId, 5, 2, color);
        break;
    case TRAINER_CARD_ROW_PLAY_TIME:
        TrainerCardBmp_Print(win, work, 0, y, work->labels[6], color);
        TrainerCardBmp_PrintPlayTime(work, win, y, work->data, work->numberBuf, color);
        break;
    case TRAINER_CARD_ROW_START_LABEL:
        TrainerCardBmp_Print(win, work, 0, y, work->labels[7], color);
        break;
    case TRAINER_CARD_ROW_START_DATE:
        TrainerCardBmp_PrintStartDate(work, win, 216, 0, y, tmp, 0, color);
        break;
    case TRAINER_CARD_ROW_CLEAR_LABEL:
        TrainerCardBmp_Print(win, work, 0, y, work->labels[8], color);
        break;
    case TRAINER_CARD_ROW_CLEAR_DATE:
        if (data->clearMonth != 0) {
            TrainerCardBmp_PrintClearDate(work, win, 216, 0, y, tmp, 0, color);
        } else {
            u32 width = GFL_FontGetBlockWidth(work->noClearBuf, work->font, 0);

            TrainerCardBmp_Print(win, work, 216 - width, y, work->noClearBuf, color);
        }
        break;
    case TRAINER_CARD_ROW_TIMES_LINKED:
        TrainerCardBmp_Print(win, work, 0, y, work->labels[9], color);
        TrainerCardBmp_PrintNumber(work, win, 216, 8, y, tmp, data->timesLinked, 9, 1, color);
        break;
    case TRAINER_CARD_ROW_LINK_BATTLES:
        TrainerCardBmp_Print(win, work, 0, y, work->labels[10], color);
        TrainerCardBmp_PrintNumber(work, win, 216, 8, y, tmp, data->linkBattles, 9, 1, color);
        break;
    case TRAINER_CARD_ROW_LINK_BATTLE_WINS:
        TrainerCardBmp_Print(win, work, 0, y, work->labels[11], color);
        TrainerCardBmp_PrintNumber(work, win, 216, 8, y, tmp, data->linkBattleWins, 9, 1, color);
        break;
    case TRAINER_CARD_ROW_LINK_BATTLE_LOSSES:
        TrainerCardBmp_Print(win, work, 0, y, work->labels[12], color);
        TrainerCardBmp_PrintNumber(work, win, 216, 8, y, tmp, data->linkBattleLosses, 9, 1, color);
        break;
    case TRAINER_CARD_ROW_LINK_TRADES:
        TrainerCardBmp_Print(win, work, 0, y, work->labels[13], color);
        TrainerCardBmp_PrintNumber(work, win, 216, 8, y, tmp, data->linkTrades, 9, 1, color);
        break;
    case TRAINER_CARD_ROW_WILD_ENCOUNTERS:
        TrainerCardBmp_Print(win, work, 0, y, work->labels[14], color);
        TrainerCardBmp_PrintNumber(work, win, 216, 8, y, tmp, data->wildEncounters, 9, 1, color);
        break;
    case TRAINER_CARD_ROW_TRAINERS_BATTLED:
        TrainerCardBmp_Print(win, work, 0, y, work->labels[15], color);
        TrainerCardBmp_PrintNumber(work, win, 216, 8, y, tmp, data->trainersBattled, 9, 1, color);
        break;
    case TRAINER_CARD_ROW_PASSERBY_COUNT:
        TrainerCardBmp_Print(win, work, 0, y, work->labels[16], color);
        TrainerCardBmp_PrintNumber(work, win, 216, 8, y, tmp, data->passerbyCount, 5, 1, color);
        break;
    case TRAINER_CARD_ROW_FEELING_CHECKS:
        TrainerCardBmp_Print(win, work, 0, y, work->labels[17], color);
        TrainerCardBmp_PrintNumber(work, win, 216, 8, y, tmp, data->feelingChecks, 4, 1, color);
        break;
    case TRAINER_CARD_ROW_PASS_POWERS:
        TrainerCardBmp_Print(win, work, 0, y, work->labels[18], color);
        TrainerCardBmp_PrintNumber(work, win, 216, 8, y, tmp, data->passPowerCount, 2, 1, color);
        break;
    case TRAINER_CARD_ROW_FUNFEST_MISSIONS:
        TrainerCardBmp_Print(win, work, 0, y, work->labels[22], color);
        TrainerCardBmp_PrintNumber(work, win, 216, 8, y, tmp, own->funfestMissions, 5, 1, color);
        break;
    case TRAINER_CARD_ROW_MOVIE_SHOOTS:
        TrainerCardBmp_Print(win, work, 0, y, work->labels[23], color);
        TrainerCardBmp_PrintNumber(work, win, 216, 8, y, tmp, own->movieShoots, 4, 1, color);
        break;
    case TRAINER_CARD_ROW_MUSICAL_PERFORMANCES:
        TrainerCardBmp_Print(win, work, 0, y, work->labels[19], color);
        TrainerCardBmp_PrintNumber(work, win, 216, 8, y, tmp, data->musicalPerformances, 4, 1, color);
        break;
    case TRAINER_CARD_ROW_PWT_WINS:
        TrainerCardBmp_Print(win, work, 0, y, work->labels[24], color);
        TrainerCardBmp_PrintNumber(work, win, 216, 8, y, tmp, own->pwtWins, 5, 1, color);
        break;
    case TRAINER_CARD_ROW_AVENUE_NAME:
        TrainerCardBmp_FormatAvenueLabel(work, tmp, 25);
        TrainerCardBmp_Print(win, work, 0, y, tmp, color);
        break;
    case TRAINER_CARD_ROW_AVENUE:
        TrainerCardBmp_FormatAvenueLabel(work, tmp, 26);
        TrainerCardBmp_Print(win, work, 0, y, tmp, color);
        TrainerCardBmp_PrintNumber(work, win, 216, 8, y, tmp, own->recommendedCustomers, 4, 1, color);
        break;
    case TRAINER_CARD_ROW_PALETTE_PARK:
        TrainerCardBmp_Print(win, work, 0, y, work->labels[20], color);
        TrainerCardBmp_PrintNumber(work, win, 216, 8, y, tmp, data->paletteParkHighScore, 3, 1, color);
        break;
    case TRAINER_CARD_ROW_BATTLE_TEST:
        TrainerCardBmp_Print(win, work, 0, y, work->labels[21], color);
        TrainerCardBmp_PrintNumber(work, win, 216, 8, y, tmp, data->battleTestHighScore, 4, 1, color);
        break;
    }
}

static void TrainerCardBmp_AddRow(TrainerCardWork *work, int row) {
    work->rows[work->rowCount] = row;
    work->rowCount++;
}

// The rows of the back's list: the first thirteen always, and the others once the card has something to show there
void TrainerCardBmp_InitRows(TrainerCardWork *work, TrainerCardData *shown, TrainerCardData *own) {
    int i;

    for (i = 0; i < 13; i++) {
        TrainerCardBmp_AddRow(work, i);
    }
    if (shown->cgearOn) {
        TrainerCardBmp_AddRow(work, TRAINER_CARD_ROW_FEELING_CHECKS);
        TrainerCardBmp_AddRow(work, TRAINER_CARD_ROW_PASSERBY_COUNT);
    }
    if (shown->showPassPowers) {
        TrainerCardBmp_AddRow(work, TRAINER_CARD_ROW_PASS_POWERS);
    }
    if (shown->showMusicals) {
        TrainerCardBmp_AddRow(work, TRAINER_CARD_ROW_MUSICAL_PERFORMANCES);
    }
    if (shown->showPalettePark) {
        TrainerCardBmp_AddRow(work, TRAINER_CARD_ROW_PALETTE_PARK);
    }
    if (shown->showBattleTest) {
        TrainerCardBmp_AddRow(work, TRAINER_CARD_ROW_BATTLE_TEST);
    }
    if (own->showFunfestMissions) {
        TrainerCardBmp_AddRow(work, TRAINER_CARD_ROW_FUNFEST_MISSIONS);
    }
    if (own->showMovieShoots) {
        TrainerCardBmp_AddRow(work, TRAINER_CARD_ROW_MOVIE_SHOOTS);
    }
    if (own->showPwtWins) {
        TrainerCardBmp_AddRow(work, TRAINER_CARD_ROW_PWT_WINS);
    }
    if (own->showAvenue) {
        TrainerCardBmp_AddRow(work, TRAINER_CARD_ROW_AVENUE_NAME);
        TrainerCardBmp_AddRow(work, TRAINER_CARD_ROW_AVENUE);
    }
}

// The five rows of the list that show when it is scrolled by scroll, which is 0 or less
void TrainerCardBmp_DrawList(TrainerCardWork *work, int scroll, BOOL flush, int color) {
    BmpWindow *win = work->win[TRAINER_CARD_WINDOW_LIST];
    int i;
    int y;
    int top;

    GFL_BitmapFill(BmpWindow_GetBitmap(win), 0);
    y = scroll % TRAINER_CARD_ROW_HEIGHT;
    top = -(scroll / TRAINER_CARD_ROW_HEIGHT);
    for (i = 0; i < 5; i++) {
        TrainerCardBmp_DrawRow(work, win, work->rows[top + i], y + i * TRAINER_CARD_ROW_HEIGHT, color);
    }
    if (flush) {
        BmpWindow_FlushChar(win);
        BmpWindow_FlushMap(win);
        GFL_BGSystemQueueScriptLoad(BmpWindow_GetBGIndex(win));
    }
}

// Prints a number that ends margin pixels before x
static void TrainerCardBmp_PrintNumber(TrainerCardWork *work, BmpWindow *win, int x, int margin, int y, StringBuf *tmp,
                                       u32 value, u8 digits, u32 pad, int color) {
    u32 width;

    GFL_WordSetFormatNumber(tmp, value, digits, pad, TRUE);
    width = GFL_FontGetBlockWidth(tmp, work->font, 0);
    GFL_TextRendererDrawToBitmapEx(BmpWindow_GetBitmap(win), x - (width + margin), y, tmp, work->font,
                                   sTrainerCardBmpColors[color]);
}

static void TrainerCardBmp_PrintMoney(TrainerCardWork *work, BmpWindow *win, int x, int margin, int y, StringBuf *tmp,
                                      u32 value, u8 digits, u32 pad, int format, int color) {
    u32 width;

    WordSetNumber(work->wordSet, 0, value, digits, pad, TRUE);
    GFL_WordSetFormatStringBuffer(work->wordSet, tmp, work->formats[format]);
    width = GFL_FontGetBlockWidth(tmp, work->font, 0);
    GFL_TextRendererDrawToBitmapEx(BmpWindow_GetBitmap(win), x - (width + margin), y, tmp, work->font,
                                   sTrainerCardBmpColors[color]);
}

// The date the adventure started on
static void TrainerCardBmp_PrintStartDate(TrainerCardWork *work, BmpWindow *win, int x, int margin, int y,
                                          StringBuf *tmp, u32 pad, int color) {
    u32 width;

    WordSetNumber(work->wordSet, 0, work->data->startYear + 2000, 4, pad, TRUE);
    WordSetNumber(work->wordSet, 1, work->data->startMonth, 2, pad, TRUE);
    WordSetNumber(work->wordSet, 2, work->data->startDay, 2, pad, TRUE);
    GFL_WordSetFormatStringBuffer(work->wordSet, tmp, work->formats[2]);
    width = GFL_FontGetBlockWidth(tmp, work->font, 0);
    GFL_TextRendererDrawToBitmapEx(BmpWindow_GetBitmap(win), x - (width + margin), y, tmp, work->font,
                                   sTrainerCardBmpColors[color]);
}

// The date and time of the first Hall of Fame entry
static void TrainerCardBmp_PrintClearDate(TrainerCardWork *work, BmpWindow *win, int x, int margin, int y,
                                          StringBuf *tmp, u32 pad, int color) {
    u32 width;

    WordSetNumber(work->wordSet, 0, work->data->clearYear + 2000, 4, pad, TRUE);
    WordSetNumber(work->wordSet, 1, work->data->clearMonth, 2, pad, TRUE);
    WordSetNumber(work->wordSet, 2, work->data->clearDay, 2, pad, TRUE);
    WordSetNumber(work->wordSet, 3, work->data->clearHour, 2, 2, TRUE);
    WordSetNumber(work->wordSet, 4, work->data->clearMinute, 2, 2, TRUE);
    GFL_WordSetFormatStringBuffer(work->wordSet, tmp, work->formats[3]);
    width = GFL_FontGetBlockWidth(tmp, work->font, 0);
    GFL_TextRendererDrawToBitmapEx(BmpWindow_GetBitmap(win), x - (width + margin), y, tmp, work->font,
                                   sTrainerCardBmpColors[color]);
}

static void TrainerCardBmp_PrintSeenCount(TrainerCardWork *work, BmpWindow *win, int x, int margin, int y,
                                          StringBuf *tmp, u32 value, u32 pad, int color) {
    u32 width;

    WordSetNumber(work->wordSet, 0, value, 3, pad, TRUE);
    GFL_WordSetFormatStringBuffer(work->wordSet, tmp, work->formats[4]);
    width = GFL_FontGetBlockWidth(tmp, work->font, 0);
    GFL_TextRendererDrawToBitmapEx(BmpWindow_GetBitmap(win), x - (width + margin), y, tmp, work->font,
                                   sTrainerCardBmpColors[color]);
}

// TrainerCardBmp_PrintNumber with two arguments that nothing reads
static void TrainerCardBmp_PrintTimeNumber(TrainerCardWork *work, BmpWindow *win, int x, int margin, int y,
                                           StringBuf *tmp, u32 value, u8 digits, u32 pad, int unused1, int unused2,
                                           int color) {
    u32 width;

    GFL_WordSetFormatNumber(tmp, value, digits, pad, TRUE);
    width = GFL_FontGetBlockWidth(tmp, work->font, 0);
    GFL_TextRendererDrawToBitmapEx(BmpWindow_GetBitmap(win), x - (width + margin), y, tmp, work->font,
                                   sTrainerCardBmpColors[color]);
}

static void TrainerCardBmp_PrintRight(TrainerCardWork *work, BmpWindow *win, int x, int margin, int y,
                                      StringBuf *stringBuffer) {
    u32 width = GFL_FontGetBlockWidth(stringBuffer, work->font, 0);

    GFL_TextRendererDrawToBitmap(BmpWindow_GetBitmap(win), x - (width + margin), y, stringBuffer, work->font);
}

// The play time, which keeps running on the player's own card
static void TrainerCardBmp_PrintPlayTime(TrainerCardWork *work, BmpWindow *win, int y, const TrainerCardData *data,
                                         StringBuf *tmp, int color) {
    int hours;

    if (data->playTime == NULL) {
        TrainerCardBmp_PrintTimeNumber(work, win, 216, 0, y, tmp, data->playMinutes, 2, 2, 208, 16, color);
        TrainerCardBmp_PrintTimeNumber(work, win, 216, 19, y, tmp, data->playHours, 3, 1, 173, 27, color);
        GFL_TextRendererDrawToBitmapEx(BmpWindow_GetBitmap(win), 198, y, work->colonBuf, work->font,
                                       sTrainerCardBmpColors[color]);
    } else {
        hours = PlayTime_GetHours(data->playTime);
        if (hours > 999) {
            hours = 999;
        }
        TrainerCardBmp_PrintTimeNumber(work, win, 216, 0, y, tmp, PlayTime_GetMinutes(data->playTime), 2, 2, 208, 16,
                                       color);
        TrainerCardBmp_PrintTimeNumber(work, win, 216, 19, y, tmp, hours, 3, 1, 173, 27, color);
        GFL_TextRendererDrawToBitmapEx(BmpWindow_GetBitmap(win), 198, y, work->colonBuf, work->font,
                                       sTrainerCardBmpColors[color]);
    }
}

void TrainerCardBmp_Stub(TrainerCardWork *work, BmpWindow *win, u32 a2, StringBuf *stringBuffer) {
}
