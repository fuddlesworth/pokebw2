#include "types.h"
#include "app/hall_of_fame_pc/hall_of_fame_pc_bmp.h"
#include "app/hall_of_fame_pc/hall_of_fame_pc_main.h"
#include "app/ui/ui_print_message.h"
#include "constants/species.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "system/ui/ui_bmp_oam.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_word_set.h"
#include "text/system/hall_of_fame_pc.h"

// The Hall of Fame PC's text: the page's title, the page number and the chosen Pokémon's data. The ROM doesn't name
// this file; the name is a guess, after box2_bmp.c

#define HALL_OF_FAME_PC_BMP_COLOR_BLACK PRINT_COLOR(1, 2, 0)
#define HALL_OF_FAME_PC_BMP_COLOR_BLUE PRINT_COLOR(3, 4, 0)
#define HALL_OF_FAME_PC_BMP_COLOR_RED PRINT_COLOR(5, 6, 0)
#define HALL_OF_FAME_PC_BMP_COLOR_PAGE PRINT_COLOR(6, 8, 0)

static void HallOfFamePCBmp_PutWindow(PrintWindow *win);

void HallOfFamePCBmp_Init(HallOfFamePCWork *wk) {
    BmpWindow_InitAllocator(HEAPID_HALL_OF_FAME_PC);
    wk->win[HALL_OF_FAME_PC_BMP_WINDOW_TITLE].window = BmpWindow_CreateDynamic(3, 1, 0, 30, 2, 3, TRUE);
    wk->win[HALL_OF_FAME_PC_BMP_WINDOW_INFO].window = BmpWindow_CreateDynamic(5, 4, 7, 24, 15, 1, TRUE);
}

void HallOfFamePCBmp_Exit(HallOfFamePCWork *wk) {
    BmpWindow_Free(wk->win[HALL_OF_FAME_PC_BMP_WINDOW_TITLE].window);
    BmpWindow_Free(wk->win[HALL_OF_FAME_PC_BMP_WINDOW_INFO].window);
    BmpWindow_FreeAllocator();
}

void HallOfFamePCBmp_PrintUpdate(HallOfFamePCWork *wk) {
    u32 i;

    PrintQueue_Main(wk->printQueue);
    for (i = 0; i < HALL_OF_FAME_PC_BMP_WIN_MAX; i++) {
        PrintWindow_Flush(&wk->win[i], wk->printQueue);
    }
}

static void HallOfFamePCBmp_PutWindow(PrintWindow *win) {
    BmpWindow_FlushMap(win->window);
    GFL_BGSystemQueueScriptLoad(BmpWindow_GetBGIndex(win->window));
}

void HallOfFamePCBmp_PutTitle(HallOfFamePCWork *wk) {
    HallOfFamePCTeam *team = &wk->teams[wk->page];

    GFL_BitmapFill(BmpWindow_GetBitmap(wk->win[HALL_OF_FAME_PC_BMP_WINDOW_TITLE].window), 0);

    if (wk->param->mode == HALL_OF_FAME_PC_MODE_FIRST_CLEAR) {
        StrBuf *str = GFL_MessageDataLoadStringBufferNew(wk->msgData, HallOfFamePc_Text_CompletedFirstAdventure);

        PrintStringAligned(&wk->win[HALL_OF_FAME_PC_BMP_WINDOW_TITLE], wk->printQueue, 0, 0, str, wk->font,
                           HALL_OF_FAME_PC_BMP_COLOR_BLACK, PRINT_ALIGN_LEFT);
        GFL_StringBufFree(str);
    } else {
        StrBuf *str = GFL_MessageDataLoadStringBufferNew(wk->msgData, HallOfFamePc_Text_HallFameNo);

        WordSetNumber(wk->wordSet, 0, team->number, 4, 0, TRUE);
        GFL_WordSetFormatStringBuffer(wk->wordSet, wk->expandBuf, str);
        PrintStringAligned(&wk->win[HALL_OF_FAME_PC_BMP_WINDOW_TITLE], wk->printQueue, 0, 0, wk->expandBuf, wk->font,
                           HALL_OF_FAME_PC_BMP_COLOR_BLACK, PRINT_ALIGN_LEFT);
        GFL_StringBufFree(str);
    }

    {
        StrBuf *str = GFL_MessageDataLoadStringBufferNew(wk->msgData, HallOfFamePc_Text_20);

        WordSetNumber(wk->wordSet, 0, team->date.year, 2, 2, TRUE);
        WordSetNumber(wk->wordSet, 1, team->date.month, 2, 2, TRUE);
        WordSetNumber(wk->wordSet, 2, team->date.day, 2, 2, TRUE);
        GFL_WordSetFormatStringBuffer(wk->wordSet, wk->expandBuf, str);
        PrintStringAligned(&wk->win[HALL_OF_FAME_PC_BMP_WINDOW_TITLE], wk->printQueue,
                           BmpWindow_GetWidth1(wk->win[HALL_OF_FAME_PC_BMP_WINDOW_TITLE].window) * 8, 0, wk->expandBuf,
                           wk->font, HALL_OF_FAME_PC_BMP_COLOR_RED, PRINT_ALIGN_RIGHT);
        GFL_StringBufFree(str);
    }

    HallOfFamePCBmp_PutWindow(&wk->win[HALL_OF_FAME_PC_BMP_WINDOW_TITLE]);
}

void HallOfFamePCBmp_PutPage(HallOfFamePCWork *wk) {
    StrBuf *str;
    u8 slashWidth;
    u8 x;

    if (wk->pageMax == 1) {
        return;
    }

    GFL_BitmapFill(wk->pageBitmap, 0);

    // The slash in the middle, the page before it and the number of pages after it
    str = GFL_MessageDataLoadStringBufferNew(wk->msgData, HallOfFamePc_Text_Empty);
    slashWidth = GFL_FontGetBlockWidth(str, wk->font, 0);
    x = (40 - slashWidth) / 2;
    GFL_TextRendererDrawToBitmapEx(wk->pageBitmap, x, 4, str, wk->font, HALL_OF_FAME_PC_BMP_COLOR_PAGE);
    GFL_StringBufFree(str);

    str = GFL_MessageDataLoadStringBufferNew(wk->msgData, HallOfFamePc_Text_Empty_2);
    WordSetNumber(wk->wordSet, 0, wk->page + 1, 2, 0, TRUE);
    GFL_WordSetFormatStringBuffer(wk->wordSet, wk->expandBuf, str);
    GFL_TextRendererDrawToBitmapEx(wk->pageBitmap, x - GFL_FontGetBlockWidth(wk->expandBuf, wk->font, 0), 4,
                                   wk->expandBuf, wk->font, HALL_OF_FAME_PC_BMP_COLOR_PAGE);
    WordSetNumber(wk->wordSet, 0, wk->pageMax, 2, 0, TRUE);
    GFL_WordSetFormatStringBuffer(wk->wordSet, wk->expandBuf, str);
    GFL_TextRendererDrawToBitmapEx(wk->pageBitmap, x + slashWidth, 4, wk->expandBuf, wk->font,
                                   HALL_OF_FAME_PC_BMP_COLOR_PAGE);
    GFL_StringBufFree(str);

    BmpOam_ActorBmpTrans(wk->pageActor);
}

void HallOfFamePCBmp_PutPokemonInfo(HallOfFamePCWork *wk) {
    HallOfFamePokemon *poke = &wk->teams[wk->page].pokemon[wk->pokemonPosition];
    StrBuf *str;
    u32 i;
    u32 width;

    GFL_BitmapFill(BmpWindow_GetBitmap(wk->win[HALL_OF_FAME_PC_BMP_WINDOW_INFO].window), 0);

    // The species and its sex, which the names of both Nidoran have
    str = GFL_MessageDataLoadStringBufferNew(wk->msgData, HallOfFamePc_Text_Empty_3);
    WordSet_LoadSpeciesName(wk->wordSet, 0, poke->species);
    GFL_WordSetFormatStringBuffer(wk->wordSet, wk->expandBuf, str);
    PrintStringAligned(&wk->win[HALL_OF_FAME_PC_BMP_WINDOW_INFO], wk->printQueue, 0, 0, wk->expandBuf, wk->font,
                       HALL_OF_FAME_PC_BMP_COLOR_BLACK, PRINT_ALIGN_LEFT);
    GFL_StringBufFree(str);

    if (poke->sex == 0) {
        if (poke->species != SPECIES_NIDORAN_M) {
            str = GFL_MessageDataLoadStringBufferNew(wk->msgData, HallOfFamePc_Text_Empty_4);
            PrintStringAligned(&wk->win[HALL_OF_FAME_PC_BMP_WINDOW_INFO], wk->printQueue, 64, 0, str, wk->font,
                               HALL_OF_FAME_PC_BMP_COLOR_BLUE, PRINT_ALIGN_LEFT);
            GFL_StringBufFree(str);
        }
    } else if (poke->sex == 1) {
        if (poke->species != SPECIES_NIDORAN_F) {
            str = GFL_MessageDataLoadStringBufferNew(wk->msgData, HallOfFamePc_Text_Empty_5);
            PrintStringAligned(&wk->win[HALL_OF_FAME_PC_BMP_WINDOW_INFO], wk->printQueue, 64, 0, str, wk->font,
                               HALL_OF_FAME_PC_BMP_COLOR_RED, PRINT_ALIGN_LEFT);
            GFL_StringBufFree(str);
        }
    }

    // The level
    str = GFL_MessageDataLoadStringBufferNew(wk->msgData, HallOfFamePc_Text_L);
    width = GFL_FontGetBlockWidth(str, wk->smallFont, 0);
    PrintStringAligned(&wk->win[HALL_OF_FAME_PC_BMP_WINDOW_INFO], wk->printQueue, 80, 4, str, wk->smallFont,
                       HALL_OF_FAME_PC_BMP_COLOR_BLACK, PRINT_ALIGN_LEFT);
    GFL_StringBufFree(str);

    str = GFL_MessageDataLoadStringBufferNew(wk->msgData, HallOfFamePc_Text_Empty_6);
    WordSetNumber(wk->wordSet, 0, poke->level, 3, 0, TRUE);
    GFL_WordSetFormatStringBuffer(wk->wordSet, wk->expandBuf, str);
    PrintStringAligned(&wk->win[HALL_OF_FAME_PC_BMP_WINDOW_INFO], wk->printQueue, 80 + width, 0, wk->expandBuf,
                       wk->font, HALL_OF_FAME_PC_BMP_COLOR_BLACK, PRINT_ALIGN_LEFT);
    GFL_StringBufFree(str);

    // The nickname and the trainer's name
    str = GFL_MessageDataLoadStringBufferNew(wk->msgData, HallOfFamePc_Text_Name);
    GFL_WordSetSetStringBuffer(wk->wordSet, 0, poke->nickname, 0, 1, 2);
    GFL_WordSetFormatStringBuffer(wk->wordSet, wk->expandBuf, str);
    PrintStringAligned(&wk->win[HALL_OF_FAME_PC_BMP_WINDOW_INFO], wk->printQueue, 0, 24, wk->expandBuf, wk->font,
                       HALL_OF_FAME_PC_BMP_COLOR_BLACK, PRINT_ALIGN_LEFT);
    GFL_StringBufFree(str);

    str = GFL_MessageDataLoadStringBufferNew(wk->msgData, HallOfFamePc_Text_Ot);
    GFL_WordSetSetStringBuffer(wk->wordSet, 0, poke->trainerName, 0, 1, 2);
    GFL_WordSetFormatStringBuffer(wk->wordSet, wk->expandBuf, str);
    PrintStringAligned(&wk->win[HALL_OF_FAME_PC_BMP_WINDOW_INFO], wk->printQueue, 0, 48, wk->expandBuf, wk->font,
                       HALL_OF_FAME_PC_BMP_COLOR_BLACK, PRINT_ALIGN_LEFT);
    GFL_StringBufFree(str);

    // The moves, in two columns
    for (i = 0; i < 4; i++) {
        str = GFL_MessageDataLoadStringBufferNew(wk->msgData, HallOfFamePc_Text_Empty_7 + i);
        loadMoveNameToStringBuffer(wk->wordSet, 0, poke->moves[i]);
        GFL_WordSetFormatStringBuffer(wk->wordSet, wk->expandBuf, str);
        PrintStringAligned(&wk->win[HALL_OF_FAME_PC_BMP_WINDOW_INFO], wk->printQueue, (i & 1) * 96, 88 + (i >> 1) * 16,
                           wk->expandBuf, wk->font, HALL_OF_FAME_PC_BMP_COLOR_BLACK, PRINT_ALIGN_LEFT);
        GFL_StringBufFree(str);
    }

    HallOfFamePCBmp_PutWindow(&wk->win[HALL_OF_FAME_PC_BMP_WINDOW_INFO]);
}

void HallOfFamePCBmp_ClearPokemonInfo(HallOfFamePCWork *wk) {
    BmpWindow_ClearScreen(wk->win[HALL_OF_FAME_PC_BMP_WINDOW_INFO].window);
    GFL_BGSystemQueueScriptLoad(BmpWindow_GetBGIndex(wk->win[HALL_OF_FAME_PC_BMP_WINDOW_INFO].window));
    GFL_BitmapFill(BmpWindow_GetBitmap(wk->win[HALL_OF_FAME_PC_BMP_WINDOW_INFO].window), 0);
    BmpWindow_FlushChar(wk->win[HALL_OF_FAME_PC_BMP_WINDOW_INFO].window);
}
