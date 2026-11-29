#include "types.h"
#include "app/pokedex/pokedex_list_bmp.h"
#include "app/pokedex/pokedex_list_main.h"
#include "app/ui/ui_frame_list.h"
#include "app/ui/ui_print_message.h"
#include "constants/arc.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/heap/heap.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nnsys/g2d.h"
#include "system/save_data/save_data_pokedex.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_word_set.h"
#include "text/system/pokedex_list.h"

// The windows and text of the Pokédex's list. The ROM doesn't name this file; pokedex_list_bmp.c is a guess after the
// search screen's pokedex_search_bmp.c

#define COLOR_ITEM PRINT_COLOR(14, 15, 0)
#define COLOR_BUTTON PRINT_COLOR(15, 2, 1)
#define COLOR_COUNT PRINT_COLOR(12, 13, 0)

// A window to create, as BmpWindow_CreateDynamic takes it
typedef struct {
    u8 bg;
    u8 x;
    u8 y;
    u8 width;
    u8 height;
    u8 palette;
} PokedexListWindowData;

static void PokedexListBmp_Print(PokedexListWork *work, u32 window, u32 msg, u32 x, u32 y, u16 color, u32 align);
static void PokedexListBmp_PrintFormat(PokedexListWork *work, u32 window, u32 msg, u32 x, u32 y, u16 color, u32 align);
static void PokedexListBmp_PutWindow(PrintWindow *window);
static void PokedexListBmp_LoadWindowBG(PokedexListWork *work, u32 window);
static void PokedexListBmp_PutTitle(PokedexListWork *work);
static void PokedexListBmp_PutModes(PokedexListWork *work);

static const PokedexListWindowData sPokedexListWindows[POKEDEX_LIST_WIN_COUNT] = {
    { 5, 1, 0, 17, 3, 4 },  { 5, 2, 3, 13, 3, 4 },  { 5, 16, 3, 15, 3, 4 },
    { 0, 0, 12, 7, 3, 15 }, { 0, 0, 15, 7, 3, 15 }, { 0, 0, 18, 7, 3, 15 },
};

void PokedexListBmp_Init(PokedexListWork *work) {
    u32 i;

    BmpWindow_InitAllocator(HEAPID_POKEDEX_LIST);
    for (i = 0; i < POKEDEX_LIST_WIN_COUNT; i++) {
        work->windows[i].window = BmpWindow_CreateDynamic(
            sPokedexListWindows[i].bg, sPokedexListWindows[i].x, sPokedexListWindows[i].y, sPokedexListWindows[i].width,
            sPokedexListWindows[i].height, sPokedexListWindows[i].palette, TRUE);
    }
    PokedexListBmp_PutTitle(work);
    PokedexListBmp_PutModes(work);
}

void PokedexListBmp_Exit(PokedexListWork *work) {
    u32 i;

    for (i = 0; i < POKEDEX_LIST_WIN_COUNT; i++) {
        BmpWindow_Free(work->windows[i].window);
    }
    BmpWindow_FreeAllocator();
}

void PokedexListBmp_Update(PokedexListWork *work) {
    u32 i;

    PrintQueue_Main(work->printQueue);
    for (i = 0; i < POKEDEX_LIST_WIN_COUNT; i++) {
        PrintWindow_Flush(&work->windows[i], work->printQueue);
    }
}

static void PokedexListBmp_Print(PokedexListWork *work, u32 window, u32 msg, u32 x, u32 y, u16 color, u32 align) {
    StringBuf *stringBuffer = GFL_MessageDataLoadStringBufferNew(work->messageData, msg);

    PrintStringAligned(&work->windows[window], work->printQueue, x, y, stringBuffer, work->font, color, align);
    GFL_StringBufFree(stringBuffer);
}

// Prints a message with the word set's words
static void PokedexListBmp_PrintFormat(PokedexListWork *work, u32 window, u32 msg, u32 x, u32 y, u16 color, u32 align) {
    StringBuf *stringBuffer = GFL_MessageDataLoadStringBufferNew(work->messageData, msg);

    GFL_WordSetFormatStringBuffer(work->wordSet, work->stringBuffer, stringBuffer);
    PrintStringAligned(&work->windows[window], work->printQueue, x, y, work->stringBuffer, work->font, color, align);
    GFL_StringBufFree(stringBuffer);
}

static void PokedexListBmp_PutWindow(PrintWindow *window) {
    BmpWindow_FlushMap(window->window);
    GFL_BGSystemQueueScriptLoad(BmpWindow_GetBGIndex(window->window));
}

// Copies the BG under a window of the top screen into it, for the text to go over
static void PokedexListBmp_LoadWindowBG(PokedexListWork *work, u32 window) {
    NNSG2dCharacterData *charData;
    NNSG2dScreenData *screenData;
    void *charFile;
    u8 *chars;
    void *screenFile;
    u8 *pixels;
    u16 *screen;
    ArcTool *arc;
    u8 width, height;
    u8 posX, posY;
    u16 x, y;

    width = BmpWindow_GetWidth1(work->windows[window].window);
    height = BmpWindow_GetHeight2(work->windows[window].window);
    posX = BmpWindow_GetPositionX(work->windows[window].window);
    posY = BmpWindow_GetPositionY(work->windows[window].window);
    pixels = GFL_BitmapGetPixelData(BmpWindow_GetBitmap(work->windows[window].window));
    arc = GFL_ArcSystemCreateFileHandle(ARCID_POKEDEX_GRA, HEAPID_POKEDEX_LIST);
    screenFile = GFL_G2DIOReadNSCRArc(arc, 71, FALSE, &screenData, HEAPID_POKEDEX_LIST | HEAPID_TAIL_BIT);
    screen = (u16 *)screenData->rawData;
    charFile = GFL_G2DIOReadBGNCGRArc(arc, 59, FALSE, &charData, HEAPID_POKEDEX_LIST | HEAPID_TAIL_BIT);
    chars = charData->pRawData;
    GFL_ArcToolFree(arc);
    for (y = 0; y < height; y++) {
        for (x = 0; x < width; x++) {
            MIi_CpuCopy32(&chars[(screen[(posY + y) * 32 + posX + x] & 0x3ff) * 0x20], &pixels[(y * width + x) * 0x20],
                          0x20);
        }
    }
    GFL_HeapFree(charFile);
    GFL_HeapFree(screenFile);
}

static void PokedexListBmp_PutTitle(PokedexListWork *work) {
    PokedexListBmp_LoadWindowBG(work, POKEDEX_LIST_WINDOW_TITLE);
    if (PokemonDex_GetMode(work->param->pokedex) == DEX_NATIONAL) {
        PokedexListBmp_Print(work, POKEDEX_LIST_WINDOW_TITLE, PokedexList_Text_NationalPokedex, 0, 4, COLOR_ITEM,
                             PRINT_ALIGN_LEFT);
    } else {
        PokedexListBmp_Print(work, POKEDEX_LIST_WINDOW_TITLE, PokedexList_Text_UnovaPokedex, 0, 4, COLOR_ITEM,
                             PRINT_ALIGN_LEFT);
    }
    PokedexListBmp_PutWindow(&work->windows[POKEDEX_LIST_WINDOW_TITLE]);
}

// The names of the Pokédexes on their buttons: without the National Pokédex, Unova's is on the second
static void PokedexListBmp_PutModes(PokedexListWork *work) {
    BOOL national;
    BOOL habitat;

    if (work->param->searched != FALSE) {
        return;
    }
    national = PokemonDex_IsNationalObtained(work->param->pokedex);
    habitat = PokemonDex_IsHabitatListEnabled(work->param->pokedex);
    if (national == TRUE && habitat == TRUE) {
        PokedexListBmp_Print(work, POKEDEX_LIST_WINDOW_UNOVA, PokedexList_Text_Unova, 2, 7, COLOR_BUTTON,
                             PRINT_ALIGN_LEFT);
        PokedexListBmp_Print(work, POKEDEX_LIST_WINDOW_NATIONAL, PokedexList_Text_National, 2, 6, COLOR_BUTTON,
                             PRINT_ALIGN_LEFT);
        PokedexListBmp_Print(work, POKEDEX_LIST_WINDOW_HABITAT, PokedexList_Text_Habitat, 2, 5, COLOR_BUTTON,
                             PRINT_ALIGN_LEFT);
        PokedexListBmp_PutWindow(&work->windows[POKEDEX_LIST_WINDOW_UNOVA]);
        PokedexListBmp_PutWindow(&work->windows[POKEDEX_LIST_WINDOW_NATIONAL]);
        PokedexListBmp_PutWindow(&work->windows[POKEDEX_LIST_WINDOW_HABITAT]);
    } else if (national == FALSE && habitat == TRUE) {
        PokedexListBmp_Print(work, POKEDEX_LIST_WINDOW_NATIONAL, PokedexList_Text_Unova, 2, 6, COLOR_BUTTON,
                             PRINT_ALIGN_LEFT);
        PokedexListBmp_Print(work, POKEDEX_LIST_WINDOW_HABITAT, PokedexList_Text_Habitat, 2, 5, COLOR_BUTTON,
                             PRINT_ALIGN_LEFT);
        PokedexListBmp_PutWindow(&work->windows[POKEDEX_LIST_WINDOW_NATIONAL]);
        PokedexListBmp_PutWindow(&work->windows[POKEDEX_LIST_WINDOW_HABITAT]);
    }
}

void PokedexListBmp_PutCounts(PokedexListWork *work) {
    u32 seen;
    u32 caught;

    if (PokemonDex_GetMode(work->param->pokedex) == DEX_NATIONAL) {
        seen = PokemonDex_GetSeenNoNational(work->param->pokedex);
        caught = PokemonDex_GetCaughtNoNational(work->param->pokedex);
    } else {
        seen = PokemonDex_GetSeenNoUnova(work->param->pokedex, HEAPID_POKEDEX_LIST | HEAPID_TAIL_BIT);
        caught = PokemonDex_GetCaughtNoUnova(work->param->pokedex, HEAPID_POKEDEX_LIST | HEAPID_TAIL_BIT);
    }
    PokedexListBmp_LoadWindowBG(work, POKEDEX_LIST_WINDOW_SEEN);
    PokedexListBmp_LoadWindowBG(work, POKEDEX_LIST_WINDOW_CAUGHT);
    PokedexListBmp_Print(work, POKEDEX_LIST_WINDOW_SEEN, PokedexList_Text_Seen, 72, 4, COLOR_COUNT, PRINT_ALIGN_RIGHT);
    WordSetNumber(work->wordSet, 0, seen, 3, 0, TRUE);
    PokedexListBmp_PrintFormat(work, POKEDEX_LIST_WINDOW_SEEN, PokedexList_Text_Empty, 104, 4, COLOR_COUNT,
                               PRINT_ALIGN_RIGHT);
    PokedexListBmp_Print(work, POKEDEX_LIST_WINDOW_CAUGHT, PokedexList_Text_Obtained, 88, 4, COLOR_COUNT,
                         PRINT_ALIGN_RIGHT);
    WordSetNumber(work->wordSet, 0, caught, 3, 0, TRUE);
    PokedexListBmp_PrintFormat(work, POKEDEX_LIST_WINDOW_CAUGHT, PokedexList_Text_Empty, 120, 4, COLOR_COUNT,
                               PRINT_ALIGN_RIGHT);
    PokedexListBmp_PutWindow(&work->windows[POKEDEX_LIST_WINDOW_SEEN]);
    PokedexListBmp_PutWindow(&work->windows[POKEDEX_LIST_WINDOW_CAUGHT]);
}

void PokedexListBmp_PutSearchCount(PokedexListWork *work) {
    PokedexListBmp_LoadWindowBG(work, POKEDEX_LIST_WINDOW_CAUGHT);
    PokedexListBmp_Print(work, POKEDEX_LIST_WINDOW_CAUGHT, PokedexList_Text_SearchResults, 88, 4, COLOR_COUNT,
                         PRINT_ALIGN_RIGHT);
    WordSetNumber(work->wordSet, 0, work->param->count, 3, 0, TRUE);
    PokedexListBmp_PrintFormat(work, POKEDEX_LIST_WINDOW_CAUGHT, PokedexList_Text_Empty, 120, 4, COLOR_COUNT,
                               PRINT_ALIGN_RIGHT);
    PokedexListBmp_PutWindow(&work->windows[POKEDEX_LIST_WINDOW_CAUGHT]);
}

void PokedexListBmp_PrintItem(PokedexListWork *work, PrintWindow *window, StringBuf *name, u32 number) {
    PrintQueue *queue = FrameList_GetPrintQueue(work->frameList);
    StringBuf *stringBuffer;

    // The list holds national numbers
    if (PokemonDex_GetMode(work->param->pokedex) != DEX_NATIONAL) {
        number = work->regionalNumbers[number];
    }
    stringBuffer = GFL_MessageDataLoadStringBufferNew(work->messageData, PokedexList_Text_Empty_4);
    WordSetNumber(work->wordSet, 0, number, 3, 2, TRUE);
    GFL_WordSetFormatStringBuffer(work->wordSet, work->stringBuffer, stringBuffer);
    GFL_StringBufFree(stringBuffer);
    PrintStringAligned(window, queue, 0, 4, work->stringBuffer, work->font, COLOR_ITEM, PRINT_ALIGN_LEFT);
    PrintStringAligned(window, queue, 28, 4, name, work->font, COLOR_ITEM, PRINT_ALIGN_LEFT);
}
