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

void HallOfFamePCBmp_Init(HallOfFamePCWork *work) {
    BmpWindow_InitAllocator(HEAPID_HALL_OF_FAME_PC);
    work->win[HALL_OF_FAME_PC_BMP_WINDOW_TITLE].window = BmpWindow_CreateDynamic(3, 1, 0, 30, 2, 3, TRUE);
    work->win[HALL_OF_FAME_PC_BMP_WINDOW_INFO].window = BmpWindow_CreateDynamic(5, 4, 7, 24, 15, 1, TRUE);
}

void HallOfFamePCBmp_Exit(HallOfFamePCWork *work) {
    BmpWindow_Free(work->win[HALL_OF_FAME_PC_BMP_WINDOW_TITLE].window);
    BmpWindow_Free(work->win[HALL_OF_FAME_PC_BMP_WINDOW_INFO].window);
    BmpWindow_FreeAllocator();
}

void HallOfFamePCBmp_PrintUpdate(HallOfFamePCWork *work) {
    u32 i;

    PrintQueue_Main(work->printQueue);
    for (i = 0; i < HALL_OF_FAME_PC_BMP_WIN_COUNT; i++) {
        PrintWindow_Flush(&work->win[i], work->printQueue);
    }
}

static void HallOfFamePCBmp_PutWindow(PrintWindow *win) {
    BmpWindow_FlushMap(win->window);
    GFL_BGSystemQueueScriptLoad(BmpWindow_GetBGIndex(win->window));
}

void HallOfFamePCBmp_PutTitle(HallOfFamePCWork *work) {
    HallOfFamePCTeam *team = &work->teams[work->page];

    GFL_BitmapFill(BmpWindow_GetBitmap(work->win[HALL_OF_FAME_PC_BMP_WINDOW_TITLE].window), 0);

    if (work->param->mode == HALL_OF_FAME_PC_MODE_FIRST_CLEAR) {
        StringBuf *str =
            GFL_MessageDataLoadStringBufferNew(work->messageData, HallOfFamePc_Text_CompletedFirstAdventure);

        PrintStringAligned(&work->win[HALL_OF_FAME_PC_BMP_WINDOW_TITLE], work->printQueue, 0, 0, str, work->font,
                           HALL_OF_FAME_PC_BMP_COLOR_BLACK, PRINT_ALIGN_LEFT);
        GFL_StringBufFree(str);
    } else {
        StringBuf *str = GFL_MessageDataLoadStringBufferNew(work->messageData, HallOfFamePc_Text_HallFameNo);

        WordSetNumber(work->wordSet, 0, team->number, 4, 0, TRUE);
        GFL_WordSetFormatStringBuffer(work->wordSet, work->expandBuf, str);
        PrintStringAligned(&work->win[HALL_OF_FAME_PC_BMP_WINDOW_TITLE], work->printQueue, 0, 0, work->expandBuf,
                           work->font, HALL_OF_FAME_PC_BMP_COLOR_BLACK, PRINT_ALIGN_LEFT);
        GFL_StringBufFree(str);
    }

    {
        StringBuf *str = GFL_MessageDataLoadStringBufferNew(work->messageData, HallOfFamePc_Text_20);

        WordSetNumber(work->wordSet, 0, team->date.year, 2, 2, TRUE);
        WordSetNumber(work->wordSet, 1, team->date.month, 2, 2, TRUE);
        WordSetNumber(work->wordSet, 2, team->date.day, 2, 2, TRUE);
        GFL_WordSetFormatStringBuffer(work->wordSet, work->expandBuf, str);
        PrintStringAligned(&work->win[HALL_OF_FAME_PC_BMP_WINDOW_TITLE], work->printQueue,
                           BmpWindow_GetWidth1(work->win[HALL_OF_FAME_PC_BMP_WINDOW_TITLE].window) * 8, 0,
                           work->expandBuf, work->font, HALL_OF_FAME_PC_BMP_COLOR_RED, PRINT_ALIGN_RIGHT);
        GFL_StringBufFree(str);
    }

    HallOfFamePCBmp_PutWindow(&work->win[HALL_OF_FAME_PC_BMP_WINDOW_TITLE]);
}

void HallOfFamePCBmp_PutPage(HallOfFamePCWork *work) {
    StringBuf *str;
    u8 slashWidth;
    u8 x;

    if (work->pageMax == 1) {
        return;
    }

    GFL_BitmapFill(work->pageBitmap, 0);

    // The slash in the middle, the page before it and the number of pages after it
    str = GFL_MessageDataLoadStringBufferNew(work->messageData, HallOfFamePc_Text_Empty);
    slashWidth = GFL_FontGetBlockWidth(str, work->font, 0);
    x = (40 - slashWidth) / 2;
    GFL_TextRendererDrawToBitmapEx(work->pageBitmap, x, 4, str, work->font, HALL_OF_FAME_PC_BMP_COLOR_PAGE);
    GFL_StringBufFree(str);

    str = GFL_MessageDataLoadStringBufferNew(work->messageData, HallOfFamePc_Text_Empty_2);
    WordSetNumber(work->wordSet, 0, work->page + 1, 2, 0, TRUE);
    GFL_WordSetFormatStringBuffer(work->wordSet, work->expandBuf, str);
    GFL_TextRendererDrawToBitmapEx(work->pageBitmap, x - GFL_FontGetBlockWidth(work->expandBuf, work->font, 0), 4,
                                   work->expandBuf, work->font, HALL_OF_FAME_PC_BMP_COLOR_PAGE);
    WordSetNumber(work->wordSet, 0, work->pageMax, 2, 0, TRUE);
    GFL_WordSetFormatStringBuffer(work->wordSet, work->expandBuf, str);
    GFL_TextRendererDrawToBitmapEx(work->pageBitmap, x + slashWidth, 4, work->expandBuf, work->font,
                                   HALL_OF_FAME_PC_BMP_COLOR_PAGE);
    GFL_StringBufFree(str);

    BmpOam_ActorBmpTrans(work->pageActor);
}

void HallOfFamePCBmp_PutPokemonInfo(HallOfFamePCWork *work) {
    HallOfFamePokemon *pokemon = &work->teams[work->page].pokemon[work->pokemonPosition];
    StringBuf *str;
    u32 i;
    u32 width;

    GFL_BitmapFill(BmpWindow_GetBitmap(work->win[HALL_OF_FAME_PC_BMP_WINDOW_INFO].window), 0);

    // The species and its sex, which the names of both Nidoran have
    str = GFL_MessageDataLoadStringBufferNew(work->messageData, HallOfFamePc_Text_Empty_3);
    WordSet_LoadSpeciesName(work->wordSet, 0, pokemon->species);
    GFL_WordSetFormatStringBuffer(work->wordSet, work->expandBuf, str);
    PrintStringAligned(&work->win[HALL_OF_FAME_PC_BMP_WINDOW_INFO], work->printQueue, 0, 0, work->expandBuf, work->font,
                       HALL_OF_FAME_PC_BMP_COLOR_BLACK, PRINT_ALIGN_LEFT);
    GFL_StringBufFree(str);

    if (pokemon->sex == 0) {
        if (pokemon->species != SPECIES_NIDORAN_M) {
            str = GFL_MessageDataLoadStringBufferNew(work->messageData, HallOfFamePc_Text_Empty_4);
            PrintStringAligned(&work->win[HALL_OF_FAME_PC_BMP_WINDOW_INFO], work->printQueue, 64, 0, str, work->font,
                               HALL_OF_FAME_PC_BMP_COLOR_BLUE, PRINT_ALIGN_LEFT);
            GFL_StringBufFree(str);
        }
    } else if (pokemon->sex == 1) {
        if (pokemon->species != SPECIES_NIDORAN_F) {
            str = GFL_MessageDataLoadStringBufferNew(work->messageData, HallOfFamePc_Text_Empty_5);
            PrintStringAligned(&work->win[HALL_OF_FAME_PC_BMP_WINDOW_INFO], work->printQueue, 64, 0, str, work->font,
                               HALL_OF_FAME_PC_BMP_COLOR_RED, PRINT_ALIGN_LEFT);
            GFL_StringBufFree(str);
        }
    }

    // The level
    str = GFL_MessageDataLoadStringBufferNew(work->messageData, HallOfFamePc_Text_L);
    width = GFL_FontGetBlockWidth(str, work->smallFont, 0);
    PrintStringAligned(&work->win[HALL_OF_FAME_PC_BMP_WINDOW_INFO], work->printQueue, 80, 4, str, work->smallFont,
                       HALL_OF_FAME_PC_BMP_COLOR_BLACK, PRINT_ALIGN_LEFT);
    GFL_StringBufFree(str);

    str = GFL_MessageDataLoadStringBufferNew(work->messageData, HallOfFamePc_Text_Empty_6);
    WordSetNumber(work->wordSet, 0, pokemon->level, 3, 0, TRUE);
    GFL_WordSetFormatStringBuffer(work->wordSet, work->expandBuf, str);
    PrintStringAligned(&work->win[HALL_OF_FAME_PC_BMP_WINDOW_INFO], work->printQueue, 80 + width, 0, work->expandBuf,
                       work->font, HALL_OF_FAME_PC_BMP_COLOR_BLACK, PRINT_ALIGN_LEFT);
    GFL_StringBufFree(str);

    // The nickname and the trainer's name
    str = GFL_MessageDataLoadStringBufferNew(work->messageData, HallOfFamePc_Text_Name);
    GFL_WordSetSetStringBuffer(work->wordSet, 0, pokemon->nickname, 0, 1, 2);
    GFL_WordSetFormatStringBuffer(work->wordSet, work->expandBuf, str);
    PrintStringAligned(&work->win[HALL_OF_FAME_PC_BMP_WINDOW_INFO], work->printQueue, 0, 24, work->expandBuf,
                       work->font, HALL_OF_FAME_PC_BMP_COLOR_BLACK, PRINT_ALIGN_LEFT);
    GFL_StringBufFree(str);

    str = GFL_MessageDataLoadStringBufferNew(work->messageData, HallOfFamePc_Text_Ot);
    GFL_WordSetSetStringBuffer(work->wordSet, 0, pokemon->trainerName, 0, 1, 2);
    GFL_WordSetFormatStringBuffer(work->wordSet, work->expandBuf, str);
    PrintStringAligned(&work->win[HALL_OF_FAME_PC_BMP_WINDOW_INFO], work->printQueue, 0, 48, work->expandBuf,
                       work->font, HALL_OF_FAME_PC_BMP_COLOR_BLACK, PRINT_ALIGN_LEFT);
    GFL_StringBufFree(str);

    // The moves, in two columns
    for (i = 0; i < 4; i++) {
        str = GFL_MessageDataLoadStringBufferNew(work->messageData, HallOfFamePc_Text_Empty_7 + i);
        loadMoveNameToStringBuffer(work->wordSet, 0, pokemon->moves[i]);
        GFL_WordSetFormatStringBuffer(work->wordSet, work->expandBuf, str);
        PrintStringAligned(&work->win[HALL_OF_FAME_PC_BMP_WINDOW_INFO], work->printQueue, (i & 1) * 96,
                           88 + (i >> 1) * 16, work->expandBuf, work->font, HALL_OF_FAME_PC_BMP_COLOR_BLACK,
                           PRINT_ALIGN_LEFT);
        GFL_StringBufFree(str);
    }

    HallOfFamePCBmp_PutWindow(&work->win[HALL_OF_FAME_PC_BMP_WINDOW_INFO]);
}

void HallOfFamePCBmp_ClearPokemonInfo(HallOfFamePCWork *work) {
    BmpWindow_ClearScreen(work->win[HALL_OF_FAME_PC_BMP_WINDOW_INFO].window);
    GFL_BGSystemQueueScriptLoad(BmpWindow_GetBGIndex(work->win[HALL_OF_FAME_PC_BMP_WINDOW_INFO].window));
    GFL_BitmapFill(BmpWindow_GetBitmap(work->win[HALL_OF_FAME_PC_BMP_WINDOW_INFO].window), 0);
    BmpWindow_FlushChar(work->win[HALL_OF_FAME_PC_BMP_WINDOW_INFO].window);
}
