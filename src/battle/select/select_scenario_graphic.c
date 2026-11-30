#include "types.h"
#include "app/ui/ui_print_message.h"
#include "battle/select/select_scenario_graphic.h"
#include "battle/select/select_scenario_main.h"
#include "constants/arc.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/text/text_string_buffer.h"
#include "pml/pml_pokemon_icon.h"
#include "pml/pml_pokemon_party.h"
#include "system/ui/ui_app_menu_common.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_string_tool.h"

// What ends a table of setups, in the field that comes first
#define BATTLE_SCENARIO_SETUP_END 0xff

// The scenario screen's graphics (b_scenario_graphic.c, a guessed name; the ROM names only b_scenario_main.c, and
// this file's data is laid out apart from that one's): the BG's files, the windows and their printing, the touch
// rectangles, the actors, and the flash of the choice made.

// The files of the type icons' palette, cells and animations in the menus' archive
#define FILE_TYPE_PALETTE 0x21
#define FILE_TYPE_CELLS 0x3b
#define FILE_TYPE_ANIMS 0x3e
// The files of the cursor's actors
#define FILE_CURSOR_PALETTE 0x1a5
#define FILE_CURSOR_CHARS 0x1a8
#define FILE_CURSOR_CELLS 0x1a9
#define FILE_CURSOR_ANIMS 0x1aa
// The files of the buttons' actors
#define FILE_BUTTON_PALETTE 10
#define FILE_BUTTON_CHARS 26
#define FILE_BUTTON_CELLS 28
#define FILE_BUTTON_ANIMS 40

#define POSITION_COUNT 0x50

#define BG_PAGES 7

#define TEXT_COLOR 0x440
#define PALETTE_KEEP (-1)

#define FLASH_ACTIVE 0x1

typedef struct {
    u8 type;
    u8 fileId;
    u8 offset;
    u8 count;
} BattleScenarioPaletteLoad;

typedef struct {
    u8 bg;
    u8 fileId;
    u8 offset;
    u8 unused;
} BattleScenarioBGLoad;

typedef struct {
    u8 bg;
    u8 x;
    u8 y;
    u8 width;
    u8 height;
    u8 palette;
} BattleScenarioWindowSetup;

typedef struct {
    s16 frame;
    s16 palette;
} BattleScenarioFlashStep;

typedef struct {
    s16 x;
    s16 y;
} BattleScenarioScroll;

typedef struct {
    u8 sequence;
    u8 priority;
    u8 bgPriority;
    u8 visible;
    u8 unused4;
    u8 flags;
    u8 position;
    u8 chars;
} BattleScenarioActorSetup;

static u16 BattleScenarioGraphic_GetAlignOffset(StringBuf *str, Font *font, u32 align);
static void BattleScenarioGraphic_LoadTypeResources(BattleScenarioWork *work);
static void BattleScenarioGraphic_LoadIconResources(BattleScenarioWork *work);
static void BattleScenarioGraphic_LoadCursorResources(BattleScenarioWork *work);
static void BattleScenarioGraphic_LoadButtonResources(BattleScenarioWork *work);
static void BattleScenarioGraphic_CreateActors(BattleScenarioWork *work, u32 surface,
                                               const BattleScenarioActorSetup *setups, const s16 *resources);
static s16 BattleScenarioGraphic_GetPosition(BattleScenarioWork *work, u32 index);
static void BattleScenarioGraphic_SetCursor(BattleScenarioWork *work, BOOL show, int place);
static void BattleScenarioGraphic_SetFlashPalette(BattleScenarioWork *work, int button, int phase);

// The tables are declared in the order that lays them out as the ROM has them: MWCC sorts them by size, and the
// tables of one size by where every table is declared

// The positions of the marker on the script page's two lines
static const s16 sBattleScenarioMarkerPositions[2] = { 38, 39 };

static const BattleScenarioBGLoad sBattleScenarioCharLoads[2] = {
    { 7, 23, 0, 0 },
    { BATTLE_SCENARIO_SETUP_END, 0, 0, 0 },
};

static const BattleScenarioBGLoad sBattleScenarioScreenLoads[2] = {
    { 7, 36, 0, 0 },
    { BATTLE_SCENARIO_SETUP_END, 0, 0, 0 },
};

// The palette, an unused entry, the cells, the number and the group of each kind of actor
static const s16 sBattleScenarioCursorResources[5] = { BATTLE_SCENARIO_RESOURCE_CURSOR, BATTLE_SCENARIO_RESOURCE_CURSOR,
                                                       BATTLE_SCENARIO_RESOURCE_CURSOR, 4,
                                                       BATTLE_SCENARIO_ACTORS_CURSOR };

static const s16 sBattleScenarioTypeResources[5] = { BATTLE_SCENARIO_RESOURCE_TYPE, BATTLE_SCENARIO_RESOURCE_TYPE,
                                                     BATTLE_SCENARIO_RESOURCE_TYPE, 6, BATTLE_SCENARIO_ACTORS_TYPE };

static const s16 sBattleScenarioIconResources[5] = { BATTLE_SCENARIO_RESOURCE_ICON, BATTLE_SCENARIO_RESOURCE_ICON,
                                                     BATTLE_SCENARIO_RESOURCE_ICON, 6, BATTLE_SCENARIO_ACTORS_ICON };

static const s16 sBattleScenarioButtonResources[5] = { BATTLE_SCENARIO_RESOURCE_BUTTON, BATTLE_SCENARIO_RESOURCE_BUTTON,
                                                       BATTLE_SCENARIO_RESOURCE_BUTTON, BATTLE_SCENARIO_BUTTON_COUNT,
                                                       BATTLE_SCENARIO_ACTORS_BUTTON };

// Where the pages' BG shows each page
static const BattleScenarioScroll sBattleScenarioScrolls[3] = {
    { 0, 0 },
    { 256, 0 },
    { 0, 192 },
};

// The frames of the flash of the choice made, and its phase
static const BattleScenarioFlashStep sBattleScenarioFlashSteps[4] = {
    { 1, 1 },
    { 5, 0 },
    { 9, PALETTE_KEEP },
    { -1, -1 },
};

// The palettes of the flash's two phases, by choice
static const s16 sBattleScenarioFlashPalettes[4 * 2] = {
    1, 7, 2, 7, 1, 7, 1, 7,
};

static const TouchRect sBattleScenarioSummaryTouchRects[4] = {
    { 166, 182, 8, 88 },
    { 166, 182, 112, 192 },
    { 160, 184, 216, 248 },
    { TOUCH_RECT_END, 0, 0, 0 },
};

static const TouchRect sBattleScenarioCastTouchRects[5] = {
    { 166, 182, 8, 88 },    { 160, 184, 120, 152 },      { 160, 184, 160, 192 },
    { 160, 184, 216, 248 }, { TOUCH_RECT_END, 0, 0, 0 },
};

// The palette of each series
static const BattleScenarioPaletteLoad sBattleScenarioPaletteLoads[5] = {
    { 4, 11, 0, 8 }, { 4, 12, 0, 8 }, { 4, 13, 0, 8 }, { 4, 14, 0, 8 }, { BATTLE_SCENARIO_SETUP_END, 0, 0, 0 },
};

static const TouchRect sBattleScenarioScriptTouchRects[5] = {
    { 166, 182, 8, 88 },    { 160, 184, 120, 152 },      { 160, 184, 160, 192 },
    { 160, 184, 216, 248 }, { TOUCH_RECT_END, 0, 0, 0 },
};

// Whether each page shows the previous, next and back buttons, -1 for not
static const s16 sBattleScenarioButtonsVisible[3][4] = {
    { -1, -1, 0, -1 },
    { 0, 0, 0, -1 },
    { 0, 0, 0, -1 },
};

// The cursor's place on each of a page's choices, -1 for none
static const s16 sBattleScenarioCursorPlaces[3 * 4] = {
    0, 1, 2, -1, 0, 3, 4, 2, 0, 3, 4, 2,
};

// The choices that flash, in the pages' BG, as x, y, width and height: the summary's two, the script's and the cast's
static const s16 sBattleScenarioFlashRects[4][4] = {
    { 0, 20, 12, 4 },
    { 13, 20, 12, 4 },
    { 32, 20, 12, 4 },
    { 0, 44, 12, 4 },
};

// The positions of the cursor's four corners, by place
static const s16 sBattleScenarioCursorPositions[5 * 4] = {
    7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26,
};

static const BattleScenarioActorSetup sBattleScenarioCursorSetups[5] = {
    { 0, 40, 1, 0, 0, 1, 0, BATTLE_SCENARIO_CHARS_CURSOR }, { 1, 40, 1, 0, 0, 1, 0, BATTLE_SCENARIO_CHARS_CURSOR },
    { 2, 40, 1, 0, 0, 1, 0, BATTLE_SCENARIO_CHARS_CURSOR }, { 3, 40, 1, 0, 0, 1, 0, BATTLE_SCENARIO_CHARS_CURSOR },
    { BATTLE_SCENARIO_SETUP_END, 0, 0, 0, 0, 0, 0, 0 },
};

// The series of each film, which gives the screen its colors
static const u8 sBattleScenarioGraphicSeries[BATTLE_SCENARIO_SCENARIO_COUNT] = {
    0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 2, 2, 2,
    2, 2, 2, 2, 2, 2, 2, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 0, 0,
};

static const BattleScenarioActorSetup sBattleScenarioButtonSetups[6] = {
    { 3, 40, 1, 0, 0, 1, 34, BATTLE_SCENARIO_CHARS_BUTTON },  { 6, 40, 1, 0, 0, 1, 35, BATTLE_SCENARIO_CHARS_BUTTON },
    { 0, 40, 1, 0, 0, 1, 36, BATTLE_SCENARIO_CHARS_BUTTON },  { 9, 40, 3, 0, 0, 1, 37, BATTLE_SCENARIO_CHARS_BUTTON },
    { 10, 40, 3, 0, 0, 1, 38, BATTLE_SCENARIO_CHARS_BUTTON }, { BATTLE_SCENARIO_SETUP_END, 0, 0, 0, 0, 0, 0, 0 },
};

static const BattleScenarioWindowSetup sBattleScenarioSummaryWindows[9] = {
    { 5, 2, 1, 28, 2, 10 }, { 5, 2, 5, 28, 2, 11 },  { 5, 2, 12, 28, 2, 11 },
    { 5, 2, 3, 28, 2, 12 }, { 5, 3, 7, 28, 4, 12 },  { 5, 3, 14, 28, 4, 12 },
    { 5, 1, 21, 10, 2, 8 }, { 5, 14, 21, 10, 2, 8 }, { BATTLE_SCENARIO_SETUP_END, 0, 0, 0, 0, 0 },
};

static const BattleScenarioActorSetup sBattleScenarioTypeSetups[7] = {
    { 0, 48, 1, 0, 0, 1, 0, 0 },
    { 0, 48, 1, 0, 0, 1, 1, 1 },
    { 0, 48, 1, 0, 0, 1, 2, 2 },
    { 0, 48, 1, 0, 0, 1, 3, 3 },
    { 0, 48, 1, 0, 0, 1, 4, 4 },
    { 0, 48, 1, 0, 0, 1, 5, 5 },
    { BATTLE_SCENARIO_SETUP_END, 0, 0, 0, 0, 0, 0, 0 },
};

static const BattleScenarioActorSetup sBattleScenarioIconSetups[7] = {
    { 1, 40, 1, 0, 0, 0, 6, 6 },
    { 1, 40, 1, 0, 0, 0, 6, 7 },
    { 1, 40, 1, 0, 0, 0, 6, 8 },
    { 1, 40, 1, 0, 0, 0, 6, 9 },
    { 1, 40, 1, 0, 0, 0, 6, 10 },
    { 1, 40, 1, 0, 0, 0, 6, 11 },
    { BATTLE_SCENARIO_SETUP_END, 0, 0, 0, 0, 0, 0, 0 },
};

static const BattleScenarioWindowSetup sBattleScenarioScriptWindows[10] = {
    { 5, 2, 1, 28, 2, 8 },  { 5, 2, 3, 28, 2, 9 },
    { 5, 2, 10, 28, 2, 9 }, { 5, 3, 5, 28, 4, 9 },
    { 5, 3, 12, 28, 4, 9 }, { 5, 1, 21, 10, 2, 8 },
    { 5, 12, 17, 2, 2, 8 }, { 5, 15, 17, 2, 2, 8 },
    { 5, 14, 17, 1, 2, 8 }, { BATTLE_SCENARIO_SETUP_END, 0, 0, 0, 0, 0 },
};

static const BattleScenarioWindowSetup sBattleScenarioCastWindows[13] = {
    { 5, 2, 1, 28, 2, 8 },
    { 5, 1, 6, 10, 2, 9 },
    { 5, 2, 11, 10, 2, 9 },
    { 5, 4, 15, 12, 2, 9 },
    { 5, 13, 15, 12, 2, 9 },
    { 5, 16, 4, 12, 2, 9 },
    { 5, 16, 7, 12, 2, 9 },
    { 5, 16, 10, 12, 2, 9 },
    { 5, 16, 13, 12, 2, 9 },
    { 5, 4, 17, 12, 2, 9 },
    { 5, 13, 17, 12, 2, 9 },
    { 5, 1, 21, 10, 2, 8 },
    { BATTLE_SCENARIO_SETUP_END, 0, 0, 0, 0, 0 },
};

static const BattleScenarioWindowSetup *sBattleScenarioWindowTables[3] = { sBattleScenarioSummaryWindows,
                                                                           sBattleScenarioScriptWindows,
                                                                           sBattleScenarioCastWindows };

static const TouchRect *sBattleScenarioTouchRectTables[3] = { sBattleScenarioSummaryTouchRects,
                                                              sBattleScenarioScriptTouchRects,
                                                              sBattleScenarioCastTouchRects };

// Loads the palette of the film's series, and the characters and the screen of the pages' BG
void BattleScenarioGraphic_LoadBG(BattleScenarioWork *work) {
    int i;
    u32 heapId = work->param->heapId;
    const BattleScenarioBGLoad *charLoad = sBattleScenarioCharLoads;
    const BattleScenarioBGLoad *screenLoad = sBattleScenarioScreenLoads;
    ArcTool *arc;
    const BattleScenarioPaletteLoad *paletteLoad;

    arc = GFL_ArcSystemCreateFileHandle(ARCID_PKWD, HEAPID_TAIL(heapId));
    paletteLoad = &sBattleScenarioPaletteLoads[(u32)sBattleScenarioGraphicSeries[work->param->scenario] % 4];
    GFL_G2DIOLoadArcNCLRDefault(arc, paletteLoad->fileId, paletteLoad->type, paletteLoad->offset, 0, heapId);
    for (i = 0; i < 8; i++) {
        if (charLoad->bg == BATTLE_SCENARIO_SETUP_END) {
            break;
        }
        GFL_BGSystemLoadArcNCGRStatic(arc, charLoad->fileId, charLoad->bg, charLoad->offset, 0, FALSE, heapId);
        charLoad++;
    }
    for (i = 0; i < 8; i++) {
        if (screenLoad->bg == BATTLE_SCENARIO_SETUP_END) {
            break;
        }
        loadBGScreenToVramByFileNoReserveNegAlign(arc, screenLoad->fileId, screenLoad->bg, screenLoad->offset, 0, FALSE,
                                                  heapId);
        screenLoad++;
    }
    GFL_ArcToolFree(arc);
}

void BattleScenarioGraphic_ScrollBG(BattleScenarioWork *work, int page) {
    GFL_BGSystemMoveBG(BG_PAGES, BG_MOVE_SET_X, sBattleScenarioScrolls[page].x);
    GFL_BGSystemMoveBG(BG_PAGES, BG_MOVE_SET_Y, sBattleScenarioScrolls[page].y);
}

void BattleScenarioGraphic_CreateWindows(BattleScenarioWork *work, int page) {
    int i;
    const BattleScenarioWindowSetup *setup = sBattleScenarioWindowTables[page];

    work->shownWindows = 0;
    BattleScenarioGraphic_FreeWindows(work);
    for (i = 0; i < BATTLE_SCENARIO_WINDOW_MAX; i++) {
        if (setup->bg == BATTLE_SCENARIO_SETUP_END) {
            break;
        }
        work->windows[i].window =
            BmpWindow_CreateDynamic(setup->bg, setup->x, setup->y, setup->width, setup->height, setup->palette, TRUE);
        setup++;
    }
}

void BattleScenarioGraphic_Print(BattleScenarioWork *work, u32 window, int x, int y, StringBuf *str, u32 align,
                                 u16 color, BOOL smallFont, BOOL keep) {
    if (!keep) {
        BattleScenarioGraphic_ClearWindow(work, window);
    }
    if (!smallFont) {
        u16 offset = BattleScenarioGraphic_GetAlignOffset(str, work->param->font, align);
        PrintQueue *printQueue = work->printQueue;

        PrintQueue_PrintColor(printQueue, BmpWindow_GetBitmap(work->windows[window].window), x - offset, y, str,
                              work->param->font, color);
        work->windows[window].dirty = TRUE;
    } else {
        u16 offset = BattleScenarioGraphic_GetAlignOffset(str, work->smallFont, align);
        PrintQueue *printQueue = work->printQueue;

        PrintQueue_PrintColor(printQueue, BmpWindow_GetBitmap(work->windows[window].window), x - offset, y, str,
                              work->smallFont, color);
        work->windows[window].dirty = TRUE;
    }
}

void BattleScenarioGraphic_PrintNumber(BattleScenarioWork *work, u32 window, int x, int y, int number, u32 digits,
                                       u32 align, BOOL smallFont) {
    StringBuf *str = GFL_StringBufCreate(0x80, work->param->heapId);

    GFL_WordSetFormatNumber(str, number, digits, 2, TRUE);
    BattleScenarioGraphic_Print(work, window, x, y, str, align, TEXT_COLOR, smallFont, FALSE);
    GFL_StringBufFree(str);
}

void BattleScenarioGraphic_FreeWindows(BattleScenarioWork *work) {
    int i;

    for (i = 0; i < BATTLE_SCENARIO_WINDOW_MAX; i++) {
        if (work->windows[i].window != NULL) {
            GFL_BitmapFill(BmpWindow_GetBitmap(work->windows[i].window), 0);
            BmpWindow_ClearScreen(work->windows[i].window);
            BmpWindow_Free(work->windows[i].window);
            work->windows[i].window = NULL;
        }
    }
}

void BattleScenarioGraphic_ClearWindow(BattleScenarioWork *work, u32 window) {
    if (work->windows[window].window != NULL) {
        GFL_BitmapFill(BmpWindow_GetBitmap(work->windows[window].window), 0);
        work->windows[window].dirty = TRUE;
    }
}

static inline BOOL BattleScenarioGraphic_IsWindowPrinted(BattleScenarioWindow *window) {
    if (!window->dirty) {
        return TRUE;
    }
    return FALSE;
}

// Runs the print queue, copies the characters of the windows it has printed, and shows each window once it has
void BattleScenarioGraphic_UpdatePrint(BattleScenarioWork *work) {
    int i;

    PrintQueue_Main(work->printQueue);
    for (i = 0; i < BATTLE_SCENARIO_WINDOW_MAX; i++) {
        if (work->windows[i].window != NULL) {
            PrintQueue *printQueue = work->printQueue;

            if (work->windows[i].dirty) {
                if (!PrintQueue_IsBitmapPending(printQueue, BmpWindow_GetBitmap(work->windows[i].window))) {
                    BmpWindow_FlushChar(work->windows[i].window);
                    work->windows[i].dirty = FALSE;
                }
            }
            if (BattleScenarioGraphic_IsWindowPrinted(&work->windows[i]) == TRUE) {
                if (!(work->shownWindows & (1 << i))) {
                    BmpWindow_FlushMap(work->windows[i].window);
                    GFL_BGSystemLoadScript(BmpWindow_GetBGIndex(work->windows[i].window));
                    work->shownWindows |= 1 << i;
                }
            }
        }
    }
}

static u16 BattleScenarioGraphic_GetAlignOffset(StringBuf *str, Font *font, u32 align) {
    if (align == PRINT_ALIGN_RIGHT) {
        return GFL_FontGetBlockWidth(str, font, 0);
    }
    if (align == PRINT_ALIGN_CENTER) {
        return GFL_FontGetBlockWidth(str, font, 0) >> 1;
    }
    return 0;
}

s32 BattleScenarioGraphic_GetTouched(BattleScenarioWork *work, int page) {
    return GFL_HIDGetTouchPressedRect(sBattleScenarioTouchRectTables[page]);
}

static void BattleScenarioGraphic_LoadTypeResources(BattleScenarioWork *work) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_APP_MENU_COMMON, HEAPID_TAIL(work->param->heapId));
    u32 i;

    work->palettes[BATTLE_SCENARIO_RESOURCE_TYPE] =
        CellActorSystem_LoadPlttRange(arc, FILE_TYPE_PALETTE, 1, 0x80, 0, 3, work->param->heapId);
    work->cells[BATTLE_SCENARIO_RESOURCE_TYPE] =
        CellActorSystem_LoadCellAnims(arc, FILE_TYPE_CELLS, FILE_TYPE_ANIMS, work->param->heapId);
    for (i = 0; i < 6; i++) {
        work->chars[BATTLE_SCENARIO_CHARS_TYPE + i] =
            CellActorSystem_LoadChars(arc, AppMenuCommon_GetTypeIconCharFile(0), FALSE, 1, work->param->heapId);
    }
    GFL_ArcToolFree(arc);
}

static void BattleScenarioGraphic_LoadIconResources(BattleScenarioWork *work) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_POKEICON, HEAPID_TAIL(work->param->heapId));
    u32 i;

    work->palettes[BATTLE_SCENARIO_RESOURCE_ICON] =
        CellActorSystem_LoadPlttEx(arc, PokemonIcon_GetPaletteFile(), 1, 0, work->param->heapId);
    work->cells[BATTLE_SCENARIO_RESOURCE_ICON] = CellActorSystem_LoadCellAnims(
        arc, PokemonIcon_GetCellFile_Sub(), getOBJTileMapping_SubEng(), work->param->heapId);
    for (i = 0; i < PARTY_SIZE; i++) {
        if (i < work->castCount) {
            PokemonParty_GetPkm(work->param->party, i);
            work->chars[BATTLE_SCENARIO_CHARS_ICON + i] = CellActorSystem_LoadChars(
                arc, PokemonParty_GetIconIndex(work->mons[i].species, 1, work->mons[i].sex, FALSE), FALSE, 1,
                work->param->heapId);
        } else {
            work->chars[BATTLE_SCENARIO_CHARS_ICON + i] = CellActorSystem_LoadChars(
                arc, PokemonParty_GetIconIndex(0, 0, 0, FALSE), FALSE, 1, work->param->heapId);
        }
    }
    GFL_ArcToolFree(arc);
}

static void BattleScenarioGraphic_LoadCursorResources(BattleScenarioWork *work) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_BTLV, HEAPID_TAIL(work->param->heapId));

    work->palettes[BATTLE_SCENARIO_RESOURCE_CURSOR] =
        CellActorSystem_LoadPlttRange(arc, FILE_CURSOR_PALETTE, 1, 0xe0, 4, 1, work->param->heapId);
    work->cells[BATTLE_SCENARIO_RESOURCE_CURSOR] =
        CellActorSystem_LoadCellAnims(arc, FILE_CURSOR_CELLS, FILE_CURSOR_ANIMS, work->param->heapId);
    work->chars[BATTLE_SCENARIO_CHARS_CURSOR] =
        CellActorSystem_LoadChars(arc, FILE_CURSOR_CHARS, FALSE, 1, work->param->heapId);
    GFL_ArcToolFree(arc);
}

static void BattleScenarioGraphic_LoadButtonResources(BattleScenarioWork *work) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_PKWD, HEAPID_TAIL(work->param->heapId));

    work->palettes[BATTLE_SCENARIO_RESOURCE_BUTTON] =
        CellActorSystem_LoadPlttRange(arc, FILE_BUTTON_PALETTE, 1, 0x100, 0, 5, work->param->heapId);
    work->cells[BATTLE_SCENARIO_RESOURCE_BUTTON] =
        CellActorSystem_LoadCellAnims(arc, FILE_BUTTON_CELLS, FILE_BUTTON_ANIMS, work->param->heapId);
    work->chars[BATTLE_SCENARIO_CHARS_BUTTON] =
        CellActorSystem_LoadChars(arc, FILE_BUTTON_CHARS, FALSE, 1, work->param->heapId);
    GFL_ArcToolFree(arc);
}

// Loads a type's icon into one of the type actors' characters, and gives the actor the icon's palette
void BattleScenarioGraphic_SetTypeIcon(BattleScenarioWork *work, int index, u32 unused, u32 type) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_APP_MENU_COMMON, HEAPID_TAIL(work->param->heapId));
    NNSG2dCharacterData *character;
    void *file = GFL_G2DIOReadOBJNCGRArc(arc, AppMenuCommon_GetTypeIconCharFile(type), FALSE, &character,
                                         HEAPID_TAIL(work->param->heapId));

    CellActorSystem_ReplaceCharData(work->chars[BATTLE_SCENARIO_CHARS_TYPE + index], character);
    GFL_HeapFree(file);
    GFL_ArcToolFree(arc);
    CellActor_SetPalette(work->typeActors[index], AppMenuCommon_GetTypeIconPaletteIndex(type), 1);
}

void BattleScenarioGraphic_SetIconPalette(BattleScenarioWork *work, int index, u32 species, u32 sex) {
    CellActor_SetPalette(work->iconActors[index], PokemonIcon_GetPalette(species, 0, sex, FALSE), 0);
}

static void BattleScenarioGraphic_CreateActors(BattleScenarioWork *work, u32 surface,
                                               const BattleScenarioActorSetup *setups, const s16 *resources) {
    int i;
    CellActorUnit *unit = work->unit;
    CellActorSetup setup;
    CellActor **actors;

    MI_CpuFill8(&setup, 0, sizeof(CellActorSetup));
    s16 palette = resources[0];
    s16 cells = resources[2];
    s16 count = resources[3];
    s16 group = resources[4];
    if (group == BATTLE_SCENARIO_ACTORS_TYPE) {
        actors = work->typeActors;
    } else if (group == BATTLE_SCENARIO_ACTORS_ICON) {
        actors = work->iconActors;
    } else if (group == BATTLE_SCENARIO_ACTORS_CURSOR) {
        actors = work->cursorActors;
    } else if (group == BATTLE_SCENARIO_ACTORS_BUTTON) {
        actors = work->buttonActors;
    }
    for (i = 0; i < count; i++) {
        if (setups->sequence == BATTLE_SCENARIO_SETUP_END) {
            break;
        }
        u32 position = setups->position * 2;
        s16 x = BattleScenarioGraphic_GetPosition(work, position);
        s16 y = BattleScenarioGraphic_GetPosition(work, position + 1);

        setup.x = x;
        setup.y = y;
        setup.sequence = setups->sequence;
        setup.priority = setups->priority;
        setup.bgPriority = setups->bgPriority;
        actors[i] = CellActor_Create(unit, work->chars[setups->chars], work->palettes[palette], work->cells[cells],
                                     &setup, surface, work->param->heapId);
        BOOL visible = FALSE;
        if (setups->visible == 1) {
            visible = TRUE;
        }
        CellActor_SetVisible(actors[i], visible);
        BOOL animated = FALSE;
        if (setups->flags & 1) {
            animated = TRUE;
        }
        CellActor_SetAutoAnim(actors[i], animated);
        if (setups->flags & 2) {
            CellActor_SetFlip(actors[i], 1, TRUE);
        }
        if (setups->flags & 4) {
            CellActor_SetFlip(actors[i], 0, TRUE);
        }
        setups++;
    }
}

void BattleScenarioGraphic_InitActors(BattleScenarioWork *work) {
    int i;

    work->unit = CellActorUnit_Create(21, 0, HEAPID_TAIL(work->param->heapId));
    BattleScenarioGraphic_LoadTypeResources(work);
    BattleScenarioGraphic_LoadIconResources(work);
    BattleScenarioGraphic_LoadCursorResources(work);
    BattleScenarioGraphic_LoadButtonResources(work);
    BattleScenarioGraphic_CreateActors(work, CELL_ACTOR_SURFACE_SUB, sBattleScenarioTypeSetups,
                                       sBattleScenarioTypeResources);
    BattleScenarioGraphic_CreateActors(work, CELL_ACTOR_SURFACE_SUB, sBattleScenarioIconSetups,
                                       sBattleScenarioIconResources);
    BattleScenarioGraphic_CreateActors(work, CELL_ACTOR_SURFACE_SUB, sBattleScenarioCursorSetups,
                                       sBattleScenarioCursorResources);
    BattleScenarioGraphic_CreateActors(work, CELL_ACTOR_SURFACE_SUB, sBattleScenarioButtonSetups,
                                       sBattleScenarioButtonResources);
    for (i = 0; i < 4; i++) {
        CellActor_SetPalette(work->cursorActors[i], 0, TRUE);
    }
    CellActor_SetObjMode(work->buttonActors[BATTLE_SCENARIO_BUTTON_PLATE], 1);
}

void BattleScenarioGraphic_FreeActors(BattleScenarioWork *work) {
    int i;

    for (i = 0; i < 6; i++) {
        CellActor_Delete(work->typeActors[i]);
    }
    for (i = 0; i < 6; i++) {
        CellActor_Delete(work->iconActors[i]);
    }
    for (i = 0; i < 4; i++) {
        CellActor_Delete(work->cursorActors[i]);
    }
    for (i = 0; i < BATTLE_SCENARIO_BUTTON_COUNT; i++) {
        CellActor_Delete(work->buttonActors[i]);
    }
    for (i = 0; i < BATTLE_SCENARIO_RESOURCE_COUNT; i++) {
        if (work->palettes[i] != -1) {
            CellActorSystem_FreePltt(work->palettes[i]);
            work->palettes[i] = -1;
        }
    }
    for (i = 0; i < BATTLE_SCENARIO_CHARS_COUNT; i++) {
        if (work->chars[i] != -1) {
            CellActorSystem_FreeChars(work->chars[i]);
            work->chars[i] = -1;
        }
    }
    for (i = 0; i < BATTLE_SCENARIO_RESOURCE_COUNT; i++) {
        if (work->cells[i] != -1) {
            CellActorSystem_FreeCellAnims(work->cells[i]);
            work->cells[i] = -1;
        }
    }
    CellActorUnit_Delete(work->unit);
}

void BattleScenarioGraphic_SetActorVisible(BattleScenarioWork *work, int group, int index, BOOL visible) {
    if (group == BATTLE_SCENARIO_ACTORS_TYPE) {
        if (index < 6) {
            CellActor_SetVisible(work->typeActors[index], visible);
        }
    } else if (group == BATTLE_SCENARIO_ACTORS_ICON) {
        if (index < 6) {
            CellActor_SetVisible(work->iconActors[index], visible);
        }
    } else if (group == BATTLE_SCENARIO_ACTORS_CURSOR) {
        if (index < 4) {
            CellActor_SetVisible(work->cursorActors[index], visible);
        }
    } else if (group == BATTLE_SCENARIO_ACTORS_BUTTON) {
        if (index < BATTLE_SCENARIO_BUTTON_COUNT) {
            CellActor_SetVisible(work->buttonActors[index], visible);
        }
    }
}

static s16 BattleScenarioGraphic_GetPosition(BattleScenarioWork *work, u32 index) {
    if (index >= POSITION_COUNT) {
        return 0;
    }
    return work->positions[index];
}

static void BattleScenarioGraphic_SetCursor(BattleScenarioWork *work, BOOL show, int place) {
    CellActorPosition pos;
    int i;

    for (i = 0; i < 4; i++) {
        BattleScenarioGraphic_SetActorVisible(work, BATTLE_SCENARIO_ACTORS_CURSOR, i, show);
    }
    if (show == TRUE) {
        for (i = 0; i < 4; i++) {
            u32 corner = place * 4 + i;
            s16 index = sBattleScenarioCursorPositions[corner];

            pos.x = BattleScenarioGraphic_GetPosition(work, index * 2);
            pos.y = BattleScenarioGraphic_GetPosition(work, index * 2 + 1);
            CellActor_SetSurfacePosition(work->cursorActors[i], &pos, CELL_ACTOR_SURFACE_SUB);
        }
    }
}

void BattleScenarioGraphic_UpdateCursor(BattleScenarioWork *work, BOOL show, int page, int cursor) {
    s16 place = sBattleScenarioCursorPlaces[page * 4 + cursor];

    if (place != -1) {
        BattleScenarioGraphic_SetCursor(work, show, place);
    }
}

void BattleScenarioGraphic_SetButtonsVisible(BattleScenarioWork *work, int page, BOOL unused) {
    int i;

    for (i = 0; i < 3; i++) {
        BOOL show = TRUE;

        if (sBattleScenarioButtonsVisible[page][i] == -1) {
            show = FALSE;
        }
        BattleScenarioGraphic_SetActorVisible(work, BATTLE_SCENARIO_ACTORS_BUTTON, i, show);
    }
}

void BattleScenarioGraphic_SetButtonAnim(BattleScenarioWork *work, int button, u32 sequence) {
    CellActor **actors = work->buttonActors;

    CellActor_SetSequence(actors[button], sequence);
    CellActor_SetAutoAnim(actors[button], TRUE);
}

BOOL BattleScenarioGraphic_IsButtonAnimating(BattleScenarioWork *work, int button) {
    BOOL animating = TRUE;

    if (!CellActor_IsAnimActive(work->buttonActors[button])) {
        animating = FALSE;
    }
    return animating;
}

static void BattleScenarioGraphic_SetFlashPalette(BattleScenarioWork *work, int button, int phase) {
    GFL_BGSystemSetScriptPaletteNumber(BG_PAGES, sBattleScenarioFlashRects[button][0],
                                       sBattleScenarioFlashRects[button][1], sBattleScenarioFlashRects[button][2],
                                       sBattleScenarioFlashRects[button][3],
                                       sBattleScenarioFlashPalettes[button * 2 + phase]);
    GFL_BGSystemLoadScript(BG_PAGES);
}

void BattleScenarioGraphic_StartFlash(BattleScenarioWork *work, int button) {
    work->flashFlags |= FLASH_ACTIVE;
    work->flashFrame[0] = 0;
    work->flashButton = button;
    work->flashStep = 0;
    BattleScenarioGraphic_UpdateFlash(work);
}

void BattleScenarioGraphic_UpdateFlash(BattleScenarioWork *work) {
    if (!(work->flashFlags & FLASH_ACTIVE)) {
        return;
    }
    work->flashFrame[0]++;
    if (work->flashFrame[0] == sBattleScenarioFlashSteps[work->flashStep].frame) {
        if (sBattleScenarioFlashSteps[work->flashStep].palette != PALETTE_KEEP) {
            BattleScenarioGraphic_SetFlashPalette(work, work->flashButton,
                                                  sBattleScenarioFlashSteps[work->flashStep].palette);
        }
        work->flashStep++;
        if (sBattleScenarioFlashSteps[work->flashStep].frame == -1) {
            work->flashFlags &= ~FLASH_ACTIVE;
            work->flashFrame[0] = 0;
        }
    }
}

BOOL BattleScenarioGraphic_IsFlashing(BattleScenarioWork *work) {
    BOOL flashing = FALSE;

    if (work->flashFlags & FLASH_ACTIVE) {
        flashing = TRUE;
    }
    return flashing;
}

// The plate shows on every page but the summary
void BattleScenarioGraphic_SetPlateVisible(BattleScenarioWork *work, int page) {
    BOOL visible = TRUE;

    if (page == 0) {
        visible = FALSE;
    }
    BattleScenarioGraphic_SetActorVisible(work, BATTLE_SCENARIO_ACTORS_BUTTON, BATTLE_SCENARIO_BUTTON_PLATE, visible);
}

void BattleScenarioGraphic_SetMarker(BattleScenarioWork *work, int line, u32 unused, BOOL visible) {
    if (visible == TRUE) {
        CellActorPosition pos;
        s16 index = sBattleScenarioMarkerPositions[line];

        pos.x = BattleScenarioGraphic_GetPosition(work, index * 2);
        pos.y = BattleScenarioGraphic_GetPosition(work, index * 2 + 1);
        CellActor_SetSurfacePosition(work->buttonActors[BATTLE_SCENARIO_BUTTON_MARKER], &pos, CELL_ACTOR_SURFACE_SUB);
        BattleScenarioGraphic_SetButtonAnim(work, BATTLE_SCENARIO_BUTTON_MARKER, 10);
    }
    BattleScenarioGraphic_SetActorVisible(work, BATTLE_SCENARIO_ACTORS_BUTTON, BATTLE_SCENARIO_BUTTON_MARKER, visible);
}
