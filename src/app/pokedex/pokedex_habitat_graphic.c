#include "types.h"
#include "app/pokedex/pokedex_common.h"
#include "app/pokedex/pokedex_habitat.h"
#include "app/pokedex/pokedex_habitat_graphic.h"
#include "app/town_map/town_map.h"
#include "app/town_map/town_map_data.h"
#include "app/town_map/town_map_util.h"
#include "app/ui/ui_scene.h"
#include "constants/arc.h"
#include "field/player/player_state.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_graphics.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "gfl/heap/heap.h"
#include "gfl/task/task_gf_overlay.h"
#include "gfl/task/task_tcb.h"
#include "gfl/task/task_tcb_list.h"
#include "nitro/gx.h"
#include "nitro/hw.h"
#include "pml/pml_pokemon_party.h"
#include "system/game/game_data.h"
#include "system/ui/ui_app_key_cursor.h"
#include "system/ui/ui_app_menu_common.h"
#include "system/ui/ui_app_print_system_common.h"
#include "system/ui/ui_blink_palette_anim.h"
#include "system/ui/ui_bmp_window_frame.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_palette_anim.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_text_speed.h"

// What the Pokédex's Habitat List draws. The ROM has no name for this file; pokedex_habitat_graphic.c is a guess after
// the graphic files of the other screens. The main screen has the list of an area's Pokémon, with the tabs of the
// kinds of habitat and the touch bar, and the sub screen the map of the region with the area on it

// Not in constants/arc.h
#define ARCID_POKEICON 7

#define OVERLAY_UI OVERLAY_ID(139)

// The places of the map
enum {
    PLACE_NONE,
    PLACE_HIDDEN,
    PLACE_SHOWN,
};

static void PokedexHabitatGraphic_UpdateMessage(PokedexHabitatGraphic *graphic);
static void PokedexHabitatGraphic_SetVRAMBanks(void);
static void PokedexHabitatGraphic_InitBG(void);
static void PokedexHabitatGraphic_InitObj(PokedexHabitatGraphic *graphic);
static void PokedexHabitatGraphic_InitWindows(PokedexHabitatGraphic *graphic);
static void PokedexHabitatGraphic_InitCellActorSystem(void);
static void PokedexHabitatGraphic_LoadBG(void);
static void PokedexHabitatGraphic_CreateActors(PokedexHabitatGraphic *graphic);
static CellActor *PokedexHabitatGraphic_CreateIcon(PokedexHabitatGraphic *graphic, u32 species, u32 form, u32 sex,
                                                   u8 cell);
static void PokedexHabitatGraphic_InitPaletteFade(PokedexHabitatGraphic *graphic);
static void PokedexHabitatGraphic_HideWindows(void);
static void PokedexHabitatGraphic_FreeBG(void);
static void PokedexHabitatGraphic_FreeObj(PokedexHabitatGraphic *graphic);
static void PokedexHabitatGraphic_FreePaletteFade(PokedexHabitatGraphic *graphic);
static void PokedexHabitatGraphic_FreeBlink(PokedexHabitatGraphic *graphic);
static void PokedexHabitatGraphic_FreeWindows(PokedexHabitatGraphic *graphic);
static void PokedexHabitatGraphic_InitScroll(PokedexHabitatGraphic *graphic);
static void PokedexHabitatGraphic_InitBlink(PokedexHabitatGraphic *graphic);
static void PokedexHabitatGraphic_UpdatePrints(PokedexHabitatGraphic *graphic);
static void PokedexHabitatGraphic_UpdateBlink(PokedexHabitatGraphic *graphic);
static void PokedexHabitatGraphic_LoadIcon(PokedexHabitatGraphic *graphic, u8 cell);
static void PokedexHabitatGraphic_GetCellPosition(u8 cell, CellActorPosition *pos);
static void PokedexHabitatGraphic_UpdateGlow(PokedexHabitatGraphic *graphic);
static void PokedexHabitatGraphic_StartGlow(PokedexHabitatGraphic *graphic);
static BmpWindow *PokedexHabitatGraphic_GetWindow(PokedexHabitatGraphic *graphic, u8 window);
static void PokedexHabitatGraphic_ReloadBlink(PokedexHabitatGraphic *graphic, u32 type);
static void PokedexHabitatGraphic_CreatePlaces(PokedexHabitatGraphic *graphic);

static const BGSystemVRAMConfig sPokedexHabitatVRAMConfig = {
    GX_VRAM_BG_128_A,  GX_VRAM_BGEXTPLTT_NONE,  GX_VRAM_SUB_BG_128_C,        GX_VRAM_SUB_BGEXTPLTT_0123_H,
    GX_VRAM_OBJ_128_B, GX_VRAM_OBJEXTPLTT_NONE, GX_VRAM_SUB_OBJ_128_D,       GX_VRAM_SUB_OBJEXTPLTT_NONE,
    GX_VRAM_TEX_NONE,  GX_VRAM_TEXPLTT_NONE,    GX_OBJVRAMMODE_CHAR_1D_128K, GX_OBJVRAMMODE_CHAR_1D_128K,
};

void PokedexHabitatGraphic_Init(PokedexHabitatGraphic *graphic, GameData *gameData) {
    GFL_OvlLoad(OVERLAY_UI);
    GFL_OvlLoad(OVERLAY_TOWNMAP);
    GFL_BGSystemSetEnabledBGsA(0);
    GFL_BGSystemSetEnabledBGsB(0);
    G2_BlendNone();
    G2S_BlendNone();
    GX_SetMasterBrightness(-16);
    GXS_SetMasterBrightness(-16);
    GFL_BGSystemSetDisplayLayout(0);
    graphic->townmap = TownMapData_Load(HEAPID_POKEDEX_HABITAT);
    graphic->iconArc = GFL_ArcSystemCreateFileHandle(ARCID_POKEICON, HEAPID_POKEDEX_HABITAT);
    graphic->gameData = gameData;
    graphic->blinkStopped = FALSE;
    PokedexHabitatGraphic_SetVRAMBanks();
    PokedexHabitatGraphic_InitBG();
    PokedexHabitatGraphic_InitObj(graphic);
    PokedexHabitatGraphic_InitWindows(graphic);
    PokedexHabitatGraphic_CreateActors(graphic);
    PokedexHabitatGraphic_LoadBG();
    PokedexHabitatGraphic_InitPaletteFade(graphic);
    PokedexHabitatGraphic_InitBlink(graphic);
    PokedexHabitatGraphic_InitScroll(graphic);
    PokedexHabitatGraphic_CreatePlaces(graphic);
}

void PokedexHabitatGraphic_Exit(PokedexHabitatGraphic *graphic) {
    PokedexHabitatGraphic_HideWindows();
    TownMapData_Free(graphic->townmap);
    GFL_ArcToolFree(graphic->iconArc);
    PokedexHabitatGraphic_FreeWindows(graphic);
    PokedexHabitatGraphic_FreeObj(graphic);
    PokedexHabitatGraphic_FreeBG();
    PokedexHabitatGraphic_FreeBlink(graphic);
    PokedexHabitatGraphic_FreePaletteFade(graphic);
    GX_SetMasterBrightness(-16);
    GXS_SetMasterBrightness(-16);
    G2_BlendNone();
    G2S_BlendNone();
    GFL_BGSystemSetEnabledBGsA(0);
    GFL_BGSystemSetEnabledBGsB(0);
    GFL_OvlUnload(OVERLAY_TOWNMAP);
    GFL_OvlUnload(OVERLAY_UI);
}

void PokedexHabitatGraphic_VBlank(PokedexHabitatGraphic *graphic) {
    int i;

    CellActorSystem_VBlank();
    for (i = 0; i < POKEDEX_HABITAT_ICON_COUNT; i++) {
        if (graphic->iconRequests[i].requested == TRUE) {
            PokedexHabitatGraphic_LoadIcon(graphic, i);
            graphic->iconRequests[i].requested = FALSE;
        }
    }
    if (graphic->paletteRequested == TRUE) {
        switch (graphic->paletteType) {
        case POKEDEX_HABITAT_KIND_LAND:
            GFL_G2DIOLoadNCLR(ARCID_POKEDEX_GRA, 49, PALTYPE_MAIN_BG, 0x120, 0x120, 0x60, HEAPID_POKEDEX_HABITAT);
            break;
        case POKEDEX_HABITAT_KIND_WATER:
            GFL_G2DIOLoadNCLR(ARCID_POKEDEX_GRA, 50, PALTYPE_MAIN_BG, 0, 0x120, 0x60, HEAPID_POKEDEX_HABITAT);
            break;
        case POKEDEX_HABITAT_KIND_FISHING:
            GFL_G2DIOLoadNCLR(ARCID_POKEDEX_GRA, 50, PALTYPE_MAIN_BG, 0x60, 0x120, 0x60, HEAPID_POKEDEX_HABITAT);
            break;
        }
        PokedexHabitatGraphic_ReloadBlink(graphic, graphic->paletteType);
        PaletteFade_LoadFromVRAM(graphic->paletteFade, PALFADE_BUFFER_MAIN_BG, 0, 0x200);
        PaletteFade_LoadFromVRAM(graphic->paletteFade, PALFADE_BUFFER_SUB_BG, 0, 0x200);
        PaletteFade_LoadFromVRAM(graphic->paletteFade, PALFADE_BUFFER_MAIN_OBJ, 0, 0x200);
        PaletteFade_LoadFromVRAM(graphic->paletteFade, PALFADE_BUFFER_SUB_OBJ, 0, 0x200);
        graphic->paletteRequested = FALSE;
    }
    PaletteFade_Transfer(graphic->paletteFade);
}

BOOL PokedexHabitatGraphic_AreIconsLoaded(PokedexHabitatGraphic *graphic) {
    int i;

    for (i = 0; i < POKEDEX_HABITAT_ICON_COUNT; i++) {
        if (graphic->iconRequests[i].requested == TRUE) {
            return FALSE;
        }
    }
    return TRUE;
}

void PokedexHabitatGraphic_Main(PokedexHabitatGraphic *graphic) {
    PokedexHabitatGraphic_UpdatePrints(graphic);
    if (graphic->blinkStopped == FALSE) {
        PokedexHabitatGraphic_UpdateBlink(graphic);
    }
    PokedexHabitatGraphic_UpdateGlow(graphic);
    if (graphic->stream != NULL) {
        PokedexHabitatGraphic_UpdateMessage(graphic);
    }
    graphic->scrollTimer++;
    if (graphic->scrollTimer == 4) {
        GFL_BGSystemMoveBGRequest(3, BG_MOVE_RIGHT, 1);
        graphic->scrollTimer = 0;
    }
    CellActorSystem_Draw();
}

static void PokedexHabitatGraphic_UpdateMessage(PokedexHabitatGraphic *graphic) {
    if (graphic->windows[POKEDEX_HABITAT_WINDOW_MESSAGE] != NULL) {
        GFL_TCBExManagerUpdate(graphic->tcbManager);
        KeyCursor_Update(graphic->keyCursor, graphic->stream, graphic->windows[POKEDEX_HABITAT_WINDOW_MESSAGE]);
        if (AppPrintSystemCommon_Update(&graphic->printCommon, graphic->stream) == TRUE &&
            graphic->messageWaiting == TRUE) {
            KeyCursor_Draw(graphic->keyCursor, BmpWindow_GetBitmap(graphic->windows[POKEDEX_HABITAT_WINDOW_MESSAGE]),
                           15);
            BmpWindow_FlushChar(graphic->windows[POKEDEX_HABITAT_WINDOW_MESSAGE]);
        }
    }
}

static void PokedexHabitatGraphic_SetVRAMBanks(void) {
    GFL_BGSystemSetVRAMBanks(&sPokedexHabitatVRAMConfig);
}

static void PokedexHabitatGraphic_InitBG(void) {
    u16 backdrop = 0;

    GXS_LoadBGPltt(&backdrop, 0, sizeof(backdrop));
    GFL_BGSystemCreate(HEAPID_POKEDEX_HABITAT);
    {
        BGSystemLCDConfig config = { GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BGMODE_0, GX_BG0_AS_2D };

        GFL_BGSystemSetLCDConfig(&config);
    }
    // The main screen's text
    {
        BGSetup setup = { 0,
                          0,
                          0x800,
                          0,
                          BGRES_256x256,
                          GX_BG_COLORMODE_16,
                          GX_BG_SCRBASE(0xf800),
                          GX_BG_CHARBASE(0x00000),
                          0x8000,
                          GX_BG_EXTPLTT_01,
                          0,
                          GX_BG_AREAOVER_XLU,
                          FALSE };

        GFL_BGSystemCreateBG(0, &setup, BGMODE_TEXT);
        GFL_BGSystemClearScript(0);
        GFL_BGSystemClearCharCore(0, 0x20, 0, HEAPID_POKEDEX_HABITAT);
        GFL_BGSystemQueueScriptLoad(0);
        GFL_BGSystemSetBGEnabled(0, TRUE);
    }
    // The message
    {
        BGSetup setup = { 0,
                          0,
                          0x800,
                          0,
                          BGRES_256x256,
                          GX_BG_COLORMODE_16,
                          GX_BG_SCRBASE(0xf000),
                          GX_BG_CHARBASE(0x08000),
                          0x8000,
                          GX_BG_EXTPLTT_01,
                          0,
                          GX_BG_AREAOVER_XLU,
                          FALSE };

        GFL_BGSystemCreateBG(1, &setup, BGMODE_TEXT);
        GFL_BGSystemClearScript(1);
        GFL_BGSystemQueueScriptLoad(1);
        GFL_BGSystemSetBGEnabled(1, TRUE);
        GFL_BGSystemFillChar(1, 0, 1, 0);
    }
    // The list
    {
        BGSetup setup = { 0,
                          0,
                          0x800,
                          0,
                          BGRES_256x256,
                          GX_BG_COLORMODE_16,
                          GX_BG_SCRBASE(0xe800),
                          GX_BG_CHARBASE(0x10000),
                          0x8000,
                          GX_BG_EXTPLTT_01,
                          2,
                          GX_BG_AREAOVER_XLU,
                          FALSE };

        GFL_BGSystemCreateBG(2, &setup, BGMODE_TEXT);
        GFL_BGSystemClearScript(2);
        GFL_BGSystemQueueScriptLoad(2);
        GFL_BGSystemSetBGEnabled(2, TRUE);
    }
    // The pattern behind it
    {
        BGSetup setup = { 0,
                          0,
                          0x800,
                          0,
                          BGRES_256x256,
                          GX_BG_COLORMODE_16,
                          GX_BG_SCRBASE(0xe000),
                          GX_BG_CHARBASE(0x18000),
                          0x8000,
                          GX_BG_EXTPLTT_01,
                          3,
                          GX_BG_AREAOVER_XLU,
                          FALSE };

        GFL_BGSystemCreateBG(3, &setup, BGMODE_TEXT);
        GFL_BGSystemSetBGEnabled(3, TRUE);
    }
    // The sub screen's text
    {
        BGSetup setup = { 0,
                          0,
                          0x800,
                          0,
                          BGRES_256x256,
                          GX_BG_COLORMODE_16,
                          GX_BG_SCRBASE(0x0000),
                          GX_BG_CHARBASE(0x04000),
                          0x8000,
                          GX_BG_EXTPLTT_01,
                          0,
                          GX_BG_AREAOVER_XLU,
                          FALSE };

        GFL_BGSystemCreateBG(4, &setup, BGMODE_TEXT);
        GFL_BGSystemClearScript(4);
        GFL_BGSystemClearCharCore(4, 0x20, 0, HEAPID_POKEDEX_HABITAT);
        GFL_BGSystemQueueScriptLoad(4);
        GFL_BGSystemSetBGEnabled(4, TRUE);
    }
    // The area's name
    {
        BGSetup setup = { 0,
                          0,
                          0x800,
                          0,
                          BGRES_256x256,
                          GX_BG_COLORMODE_16,
                          GX_BG_SCRBASE(0x0800),
                          GX_BG_CHARBASE(0x0c000),
                          0x8000,
                          GX_BG_EXTPLTT_01,
                          1,
                          GX_BG_AREAOVER_XLU,
                          FALSE };

        GFL_BGSystemCreateBG(5, &setup, BGMODE_TEXT);
        GFL_BGSystemClearScript(5);
        GFL_BGSystemQueueScriptLoad(5);
        GFL_BGSystemSetBGEnabled(5, TRUE);
    }
    // The map
    {
        BGSetup setup = { 0,
                          0,
                          0x800,
                          0,
                          BGRES_256x256,
                          GX_BG_COLORMODE_256,
                          GX_BG_SCRBASE(0x1000),
                          GX_BG_CHARBASE(0x10000),
                          0x8000,
                          GX_BG_EXTPLTT_23,
                          3,
                          GX_BG_AREAOVER_XLU,
                          FALSE };

        GFL_BGSystemCreateBG(6, &setup, BGMODE_TEXT);
        GFL_BGSystemClearScript(6);
        GFL_BGSystemQueueScriptLoad(6);
        GFL_BGSystemSetBGEnabled(6, TRUE);
    }
    {
        BGSetup setup = { 0,
                          0,
                          0x800,
                          0,
                          BGRES_256x256,
                          GX_BG_COLORMODE_256,
                          GX_BG_SCRBASE(0x1800),
                          GX_BG_CHARBASE(0x1c000),
                          0x8000,
                          GX_BG_EXTPLTT_23,
                          2,
                          GX_BG_AREAOVER_XLU,
                          FALSE };

        GFL_BGSystemCreateBG(7, &setup, BGMODE_TEXT);
        GFL_BGSystemClearScript(7);
        GFL_BGSystemQueueScriptLoad(7);
        GFL_BGSystemSetBGEnabled(7, TRUE);
    }
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_BG0 | GX_PLANEMASK_BG1, TRUE);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_BG0 | GX_PLANEMASK_BG1 | GX_PLANEMASK_BG2, TRUE);
}

static void PokedexHabitatGraphic_InitObj(PokedexHabitatGraphic *graphic) {
    PokedexHabitatGraphic_InitCellActorSystem();
    graphic->unit = CellActorUnit_Create(94, 0, HEAPID_POKEDEX_HABITAT);
    CellActorUnit_UseSystemRenderer(graphic->unit);
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_OBJ, TRUE);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_OBJ, TRUE);
}

static void PokedexHabitatGraphic_InitWindows(PokedexHabitatGraphic *graphic) {
    BmpWindow_InitAllocator(HEAPID_POKEDEX_HABITAT);
    graphic->printQueue = PrintQueue_CreateDefault(HEAPID_POKEDEX_HABITAT);

    graphic->windows[POKEDEX_HABITAT_WINDOW_MAIN] = BmpWindow_CreateDynamic(0, 0, 0, 32, 24, 15, FALSE);
    BmpWindow_FlushMap(graphic->windows[POKEDEX_HABITAT_WINDOW_MAIN]);
    GFL_BitmapFill(BmpWindow_GetBitmap(graphic->windows[POKEDEX_HABITAT_WINDOW_MAIN]), 0);
    BmpWindow_FlushChar(graphic->windows[POKEDEX_HABITAT_WINDOW_MAIN]);
    GFL_BGSystemQueueScriptLoad(0);
    PrintWindow_Init(&graphic->prints[POKEDEX_HABITAT_WINDOW_MAIN], graphic->windows[POKEDEX_HABITAT_WINDOW_MAIN]);

    graphic->windows[POKEDEX_HABITAT_WINDOW_SUB] = BmpWindow_CreateDynamic(4, 0, 0, 32, 24, 4, FALSE);
    BmpWindow_FlushMap(graphic->windows[POKEDEX_HABITAT_WINDOW_SUB]);
    GFL_BitmapFill(BmpWindow_GetBitmap(graphic->windows[POKEDEX_HABITAT_WINDOW_SUB]), 0);
    BmpWindow_FlushChar(graphic->windows[POKEDEX_HABITAT_WINDOW_SUB]);
    GFL_BGSystemQueueScriptLoad(4);
    PrintWindow_Init(&graphic->prints[POKEDEX_HABITAT_WINDOW_SUB], graphic->windows[POKEDEX_HABITAT_WINDOW_SUB]);

    graphic->windows[POKEDEX_HABITAT_WINDOW_MESSAGE] = NULL;
    graphic->font = GFL_FontCreate(ARCID_FONT, 0, 0, FALSE, HEAPID_POKEDEX_HABITAT);
    AppPrintSystemCommon_Init(&graphic->printCommon, APP_PRINT_SYSTEM_COMMON_KEYS | APP_PRINT_SYSTEM_COMMON_TOUCH);
    graphic->tcbManager = GFL_TCBExManagerCreate(HEAPID_POKEDEX_HABITAT, HEAPID_POKEDEX_HABITAT, 1, 0);
    graphic->keyCursor = KeyCursor_Create(15, TRUE, TRUE, HEAPID_POKEDEX_HABITAT);
}

static void PokedexHabitatGraphic_InitCellActorSystem(void) {
    CellActorSystemSetup setup = { 0, 0, 0, 512, 4, 124, 4, 124, 0, 94, 94, 94, 0, 16, 16 };

    CellActorSystem_Create(&setup, &sPokedexHabitatVRAMConfig, HEAPID_POKEDEX_HABITAT);
}

static void PokedexHabitatGraphic_LoadBG(void) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_POKEDEX_GRA, HEAPID_POKEDEX_HABITAT);

    GFL_G2DIOLoadArcNCLRDefault(arc, 49, PALTYPE_MAIN_BG, 0, 0, HEAPID_POKEDEX_HABITAT);
    GFL_G2DIOLoadArcNCLRDefault(arc, 51, PALTYPE_SUB_BG, 0, 0, HEAPID_POKEDEX_HABITAT);
    GFL_BGSystemLoadArcNCGRStatic(arc, 58, 2, 0, 0, FALSE, HEAPID_POKEDEX_HABITAT);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 128, 2, 0, 0, FALSE, HEAPID_POKEDEX_HABITAT);
    GFL_BGSystemLoadArcNCGRStatic(arc, 58, 3, 0, 0, FALSE, HEAPID_POKEDEX_HABITAT);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 115, 3, 0, 0, FALSE, HEAPID_POKEDEX_HABITAT);
    GFL_BGSystemLoadArcNCGRStatic(arc, 59, 5, 0, 0, FALSE, HEAPID_POKEDEX_HABITAT);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 129, 5, 0, 0, FALSE, HEAPID_POKEDEX_HABITAT);
    GFL_ArcToolFree(arc);

    arc = GFL_ArcSystemCreateFileHandle(ARCID_TOWNMAP_GRA, HEAPID_POKEDEX_HABITAT);
    GFL_G2DIOLoadArcNCLRDefault(arc, 0, PALTYPE_SUB_BG_EX, 0x4000, 0, HEAPID_POKEDEX_HABITAT);
    GFL_G2DIOLoadArcNCLRDefault(arc, 0, PALTYPE_SUB_BG_EX, 0x6000, 0, HEAPID_POKEDEX_HABITAT);
    GFL_BGSystemLoadArcNCGRStatic(arc, 7, 6, 0, 0, FALSE, HEAPID_POKEDEX_HABITAT);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 16, 6, 0, 0, FALSE, HEAPID_POKEDEX_HABITAT);
    GFL_BGSystemLoadArcNCGRStatic(arc, 5, 7, 0, 0, FALSE, HEAPID_POKEDEX_HABITAT);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 17, 7, 0, 0, FALSE, HEAPID_POKEDEX_HABITAT);
    GFL_ArcToolFree(arc);

    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, PALTYPE_MAIN_BG, 0x1e0, 0x20, HEAPID_POKEDEX_HABITAT);
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, PALTYPE_SUB_BG, 0x1e0, 0x20, HEAPID_POKEDEX_HABITAT);
}

static void PokedexHabitatGraphic_CreateActors(PokedexHabitatGraphic *graphic) {
    UIObjResourceSetup objSetup;
    UIObjResourceSetup barSetup;
    UIObjResourceSetup areaSetup;
    UIObjResourceSetup mapSetup;
    int i;

    objSetup.vramType = CELL_ACTOR_SURFACE_MAIN;
    objSetup.flags = 0;
    objSetup.arcId = ARCID_POKEDEX_GRA;
    objSetup.paletteFile = 53;
    objSetup.charFile = 57;
    objSetup.cellFile = 63;
    objSetup.animFile = 73;
    objSetup.paletteOffset = 0;
    objSetup.paletteStart = 0;
    objSetup.paletteCount = 8;
    UIObjResource_Load(&graphic->objResource, &objSetup, graphic->unit, HEAPID_POKEDEX_HABITAT);

    barSetup.vramType = CELL_ACTOR_SURFACE_MAIN;
    barSetup.flags = 0;
    barSetup.arcId = getUINarcIdx();
    barSetup.paletteFile = AppMenuCommon_GetTouchBarPaletteFile();
    barSetup.charFile = AppMenuCommon_GetTouchBarCharFile();
    barSetup.cellFile = AppMenuCommon_GetTouchBarCellFile(2);
    barSetup.animFile = AppMenuCommon_GetTouchBarAnimFile(2);
    barSetup.paletteOffset = 8;
    barSetup.paletteCount = 3;
    barSetup.paletteStart = 0;
    UIObjResource_Load(&graphic->barResource, &barSetup, graphic->unit, HEAPID_POKEDEX_HABITAT);

    areaSetup.vramType = CELL_ACTOR_SURFACE_SUB;
    areaSetup.flags = 0;
    areaSetup.arcId = ARCID_POKEDEX_GRA;
    areaSetup.paletteFile = 5;
    areaSetup.charFile = 15;
    areaSetup.cellFile = 29;
    areaSetup.animFile = 46;
    areaSetup.paletteOffset = 0;
    areaSetup.paletteStart = 0;
    areaSetup.paletteCount = 1;
    UIObjResource_Load(&graphic->areaResource, &areaSetup, graphic->unit, HEAPID_POKEDEX_HABITAT);

    mapSetup.vramType = CELL_ACTOR_SURFACE_SUB;
    mapSetup.flags = 0;
    mapSetup.arcId = ARCID_TOWNMAP_GRA;
    mapSetup.paletteFile = 2;
    mapSetup.charFile = 8;
    mapSetup.cellFile = 12;
    mapSetup.animFile = 19;
    mapSetup.paletteOffset = 1;
    mapSetup.paletteCount = 5;
    mapSetup.paletteStart = 0;
    UIObjResource_Load(&graphic->mapResource, &mapSetup, graphic->unit, HEAPID_POKEDEX_HABITAT);

    graphic->actors[POKEDEX_HABITAT_OBJ_SEASON_LEFT] =
        UIObjResource_CreateActor(&graphic->objResource, graphic->unit, 20, 60, 24, HEAPID_POKEDEX_HABITAT);
    CellActor_SetBgPriority(graphic->actors[POKEDEX_HABITAT_OBJ_SEASON_LEFT], 1);
    CellActor_SetAutoAnim(graphic->actors[POKEDEX_HABITAT_OBJ_SEASON_LEFT], TRUE);

    graphic->actors[POKEDEX_HABITAT_OBJ_SEASON_RIGHT] =
        UIObjResource_CreateActor(&graphic->objResource, graphic->unit, 236, 60, 22, HEAPID_POKEDEX_HABITAT);
    CellActor_SetBgPriority(graphic->actors[POKEDEX_HABITAT_OBJ_SEASON_RIGHT], 1);
    CellActor_SetAutoAnim(graphic->actors[POKEDEX_HABITAT_OBJ_SEASON_RIGHT], TRUE);

    graphic->actors[POKEDEX_HABITAT_OBJ_FRAME] =
        UIObjResource_CreateActor(&graphic->objResource, graphic->unit, 128, 96, 31, HEAPID_POKEDEX_HABITAT);
    CellActor_SetBgPriority(graphic->actors[POKEDEX_HABITAT_OBJ_FRAME], 1);
    CellActor_SetPriority(graphic->actors[POKEDEX_HABITAT_OBJ_FRAME], 1);

    graphic->actors[POKEDEX_HABITAT_OBJ_STAMP] =
        UIObjResource_CreateActor(&graphic->objResource, graphic->unit, 224, 20, 27, HEAPID_POKEDEX_HABITAT);
    CellActor_SetAutoAnim(graphic->actors[POKEDEX_HABITAT_OBJ_STAMP], FALSE);
    CellActor_SetVisible(graphic->actors[POKEDEX_HABITAT_OBJ_STAMP], FALSE);
    CellActor_SetAffineMode(graphic->actors[POKEDEX_HABITAT_OBJ_STAMP], 2);

    for (i = POKEDEX_HABITAT_OBJ_NEW; i <= POKEDEX_HABITAT_OBJ_NEW + 2; i++) {
        u8 x = (i - POKEDEX_HABITAT_OBJ_NEW) * 40;

        graphic->actors[i] =
            UIObjResource_CreateActor(&graphic->objResource, graphic->unit, x + 82, 181, 11, HEAPID_POKEDEX_HABITAT);
    }

    graphic->actors[POKEDEX_HABITAT_OBJ_TAB] =
        UIObjResource_CreateActor(&graphic->objResource, graphic->unit, 80, 184, 16, HEAPID_POKEDEX_HABITAT);
    graphic->actors[POKEDEX_HABITAT_OBJ_TAB + 1] =
        UIObjResource_CreateActor(&graphic->objResource, graphic->unit, 120, 184, 17, HEAPID_POKEDEX_HABITAT);
    graphic->actors[POKEDEX_HABITAT_OBJ_TAB + 2] =
        UIObjResource_CreateActor(&graphic->objResource, graphic->unit, 160, 184, 18, HEAPID_POKEDEX_HABITAT);

    for (i = 0; i < POKEDEX_HABITAT_ICON_COUNT; i++) {
        CellActorPosition pos;

        PokedexHabitatGraphic_GetCellPosition(i, &pos);
        graphic->actors[POKEDEX_HABITAT_OBJ_MARK + i] = UIObjResource_CreateActor(
            &graphic->objResource, graphic->unit, pos.x + 10, pos.y - 2, 9, HEAPID_POKEDEX_HABITAT);
        CellActor_SetBgPriority(graphic->actors[POKEDEX_HABITAT_OBJ_MARK + i], 1);
    }

    graphic->actors[POKEDEX_HABITAT_OBJ_INFO] =
        UIObjResource_CreateActor(&graphic->objResource, graphic->unit, 160, 180, 28, HEAPID_POKEDEX_HABITAT);
    CellActor_SetVisible(graphic->actors[POKEDEX_HABITAT_OBJ_INFO], FALSE);
    CellActor_SetBgPriority(graphic->actors[POKEDEX_HABITAT_OBJ_INFO], 1);

    graphic->actors[POKEDEX_HABITAT_OBJ_PLAYER] =
        UIObjResource_CreateActor(&graphic->mapResource, graphic->unit, 0, 0, 6, HEAPID_POKEDEX_HABITAT);
    CellActor_SetVisible(graphic->actors[POKEDEX_HABITAT_OBJ_PLAYER], FALSE);
    CellActor_SetAutoAnim(graphic->actors[POKEDEX_HABITAT_OBJ_PLAYER], TRUE);

    graphic->actors[POKEDEX_HABITAT_OBJ_AREA] =
        UIObjResource_CreateActor(&graphic->areaResource, graphic->unit, 0, 0, 0, HEAPID_POKEDEX_HABITAT);
    CellActor_SetObjMode(graphic->actors[POKEDEX_HABITAT_OBJ_AREA], 1);

    graphic->actors[POKEDEX_HABITAT_OBJ_AREA_UP] =
        UIObjResource_CreateActor(&graphic->barResource, graphic->unit, 0, 168, 3, HEAPID_POKEDEX_HABITAT);
    graphic->actors[POKEDEX_HABITAT_OBJ_AREA_DOWN] =
        UIObjResource_CreateActor(&graphic->barResource, graphic->unit, 24, 168, 2, HEAPID_POKEDEX_HABITAT);
    graphic->actors[POKEDEX_HABITAT_OBJ_SHORTCUT] =
        UIObjResource_CreateActor(&graphic->barResource, graphic->unit, 184, 172, 6, HEAPID_POKEDEX_HABITAT);
    graphic->actors[POKEDEX_HABITAT_OBJ_EXIT] =
        UIObjResource_CreateActor(&graphic->barResource, graphic->unit, 208, 168, 0, HEAPID_POKEDEX_HABITAT);
    graphic->actors[POKEDEX_HABITAT_OBJ_RETURN] =
        UIObjResource_CreateActor(&graphic->barResource, graphic->unit, 232, 168, 1, HEAPID_POKEDEX_HABITAT);

    for (i = 0; i < POKEDEX_HABITAT_ICON_COUNT; i++) {
        CellActorPosition pos;
        CellActor *icon = PokedexHabitatGraphic_CreateIcon(graphic, 0, 0, 0, i);

        PokedexHabitatGraphic_GetCellPosition(i, &pos);
        CellActor_SetSurfacePosition(icon, &pos, CELL_ACTOR_SURFACE_MAIN);
    }
}

static CellActor *PokedexHabitatGraphic_CreateIcon(PokedexHabitatGraphic *graphic, u32 species, u32 form, u32 sex,
                                                   u8 cell) {
    UIObjResourceSetup setup;

    setup.vramType = CELL_ACTOR_SURFACE_MAIN;
    setup.flags = 1;
    setup.arcId = ARCID_POKEICON;
    setup.paletteFile = PokemonIcon_GetPaletteFile();
    setup.charFile = PokemonParty_GetIconIndex(species, form, sex, FALSE);
    setup.cellFile = PokemonIcon_GetCellFile_Main();
    setup.animFile = getOBJTileMapping_MainEng();
    setup.paletteOffset = 11;
    setup.paletteStart = 0;
    setup.paletteCount = 3;
    UIObjResource_Load(&graphic->iconResource[cell], &setup, graphic->unit, HEAPID_POKEDEX_HABITAT);
    graphic->icons[cell] =
        UIObjResource_CreateActor(&graphic->iconResource[cell], graphic->unit, 0, 0, 1, HEAPID_POKEDEX_HABITAT);
    CellActor_SetPriority(graphic->icons[cell], 2);
    CellActor_SetBgPriority(graphic->icons[cell], 1);
    CellActor_SetAutoAnim(graphic->icons[cell], FALSE);
    CellActor_SetPalette(graphic->icons[cell], PokemonIcon_GetPalette(species, form, sex, FALSE), 0);
    return graphic->icons[cell];
}

static void PokedexHabitatGraphic_InitPaletteFade(PokedexHabitatGraphic *graphic) {
    graphic->paletteFade = PaletteFade_Create(HEAPID_POKEDEX_HABITAT);
    PaletteFade_AllocBuffer(graphic->paletteFade, PALFADE_BUFFER_MAIN_BG, 0x200, HEAPID_POKEDEX_HABITAT);
    PaletteFade_AllocBuffer(graphic->paletteFade, PALFADE_BUFFER_SUB_BG, 0x200, HEAPID_POKEDEX_HABITAT);
    PaletteFade_AllocBuffer(graphic->paletteFade, PALFADE_BUFFER_MAIN_OBJ, 0x200, HEAPID_POKEDEX_HABITAT);
    PaletteFade_AllocBuffer(graphic->paletteFade, PALFADE_BUFFER_SUB_OBJ, 0x200, HEAPID_POKEDEX_HABITAT);
    PaletteFade_LoadFromVRAM(graphic->paletteFade, PALFADE_BUFFER_MAIN_BG, 0, 0x200);
    PaletteFade_LoadFromVRAM(graphic->paletteFade, PALFADE_BUFFER_SUB_BG, 0, 0x200);
    PaletteFade_LoadFromVRAM(graphic->paletteFade, PALFADE_BUFFER_MAIN_OBJ, 0, 0x200);
    PaletteFade_LoadFromVRAM(graphic->paletteFade, PALFADE_BUFFER_SUB_OBJ, 0, 0x200);
}

static void PokedexHabitatGraphic_HideWindows(void) {
    GXS_SetVisibleWnd(GX_WNDMASK_NONE);
}

static void PokedexHabitatGraphic_FreeBG(void) {
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_BG0 | GX_PLANEMASK_BG1 | GX_PLANEMASK_BG2 | GX_PLANEMASK_BG3, FALSE);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_BG0 | GX_PLANEMASK_BG1 | GX_PLANEMASK_BG2 | GX_PLANEMASK_BG3, FALSE);
    GFL_BGSystemReleaseBG(7);
    GFL_BGSystemReleaseBG(6);
    GFL_BGSystemReleaseBG(5);
    GFL_BGSystemReleaseBG(4);
    GFL_BGSystemReleaseBG(3);
    GFL_BGSystemReleaseBG(2);
    GFL_BGSystemReleaseBG(1);
    GFL_BGSystemReleaseBG(0);
    GFL_BGSystemFree();
}

static void PokedexHabitatGraphic_FreeObj(PokedexHabitatGraphic *graphic) {
    int i;

    for (i = 0; i < POKEDEX_HABITAT_ICON_COUNT; i++) {
        if (graphic->icons[i] != NULL) {
            UIObjResource_Free(&graphic->iconResource[i]);
        }
    }
    UIObjResource_Free(&graphic->objResource);
    UIObjResource_Free(&graphic->mapResource);
    CellActorUnit_Delete(graphic->unit);
    CellActorSystem_Delete();
}

static void PokedexHabitatGraphic_FreePaletteFade(PokedexHabitatGraphic *graphic) {
    PaletteFade_FreeBuffer(graphic->paletteFade, PALFADE_BUFFER_MAIN_BG);
    PaletteFade_FreeBuffer(graphic->paletteFade, PALFADE_BUFFER_SUB_BG);
    PaletteFade_FreeBuffer(graphic->paletteFade, PALFADE_BUFFER_MAIN_OBJ);
    PaletteFade_FreeBuffer(graphic->paletteFade, PALFADE_BUFFER_SUB_OBJ);
    PaletteFade_Free(graphic->paletteFade);
}

static void PokedexHabitatGraphic_FreeBlink(PokedexHabitatGraphic *graphic) {
    BlinkPaletteAnim_Free(graphic->blink[0]);
    BlinkPaletteAnim_Free(graphic->blink[1]);
}

static void PokedexHabitatGraphic_FreeWindows(PokedexHabitatGraphic *graphic) {
    PrintQueue_Clear(graphic->printQueue);
    PrintQueue_Free(graphic->printQueue);
    GFL_FontFree(graphic->font);
    KeyCursor_Free(graphic->keyCursor);
    GFL_TCBExManagerFree(graphic->tcbManager);
    BmpWindow_FreeAllocator();
    BmpWindow_Free(graphic->windows[POKEDEX_HABITAT_WINDOW_MAIN]);
    BmpWindow_Free(graphic->windows[POKEDEX_HABITAT_WINDOW_SUB]);
}

void PokedexHabitatGraphic_StartFade(PokedexHabitatGraphic *graphic, u8 start, u8 end) {
    PaletteFade_StartFade(graphic->paletteFade, 1 << PALFADE_BUFFER_MAIN_BG, 0xbfff, -14, start, end, 0,
                          GFL_VBlankGetTCBManager());
    PaletteFade_StartFade(graphic->paletteFade, 1 << PALFADE_BUFFER_SUB_BG, 0xffef, -14, start, end, 0,
                          GFL_VBlankGetTCBManager());
    PaletteFade_StartFade(graphic->paletteFade, 1 << PALFADE_BUFFER_MAIN_OBJ, 0x38b8, -14, start, end, 0,
                          GFL_VBlankGetTCBManager());
    PaletteFade_StartFade(graphic->paletteFade, 1 << PALFADE_BUFFER_SUB_OBJ, 0x3fff, -14, start, end, 0,
                          GFL_VBlankGetTCBManager());
}

u16 PokedexHabitatGraphic_IsFading(PokedexHabitatGraphic *graphic) {
    return PaletteFade_GetActiveMask(graphic->paletteFade);
}

static void PokedexHabitatGraphic_InitScroll(PokedexHabitatGraphic *graphic) {
    graphic->scrollTimer = 0;
    GFL_BGSystemMoveBGRequest(6, BG_MOVE_SET_Y, -24);
    GFL_BGSystemMoveBGRequest(7, BG_MOVE_SET_Y, -24);
}

static void PokedexHabitatGraphic_InitBlink(PokedexHabitatGraphic *graphic) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_POKEDEX_GRA, HEAPID_POKEDEX_HABITAT);

    graphic->blink[0] = BlinkPaletteAnim_Create(0xa0, 5, 2, HEAPID_POKEDEX_HABITAT);
    BlinkPaletteAnim_SetPaletteBufferArcTool(graphic->blink[0], arc, 49, 0x90, 0xa0);
    graphic->blink[1] = BlinkPaletteAnim_Create(0x10, 5, 0xfffe, HEAPID_POKEDEX_HABITAT);
    BlinkPaletteAnim_SetPaletteBufferArcTool(graphic->blink[1], arc, 53, 0x10, 0x20);
    GFL_ArcToolFree(arc);
}

static void PokedexHabitatGraphic_UpdatePrints(PokedexHabitatGraphic *graphic) {
    int i;

    graphic->printed = TRUE;
    PrintQueue_Main(graphic->printQueue);
    for (i = 0; i < POKEDEX_HABITAT_WIN_COUNT; i++) {
        PrintWindow_Flush(&graphic->prints[i], graphic->printQueue);
        if (PrintWindow_IsPrinted(&graphic->prints[i]) == FALSE) {
            graphic->printed = FALSE;
            return;
        }
    }
}

BOOL PokedexHabitatGraphic_IsPrinted(PokedexHabitatGraphic *graphic) {
    return graphic->printed;
}

void PokedexHabitatGraphic_Print(u8 window, StringBuf *stringBuffer, PokedexHabitatGraphic *graphic, s16 x, s16 y,
                                 u16 width, u16 height, u16 color) {
    GFL_BitmapFillArea(BmpWindow_GetBitmap(PokedexHabitatGraphic_GetWindow(graphic, window)), x, y, width, height, 0);
    PrintWindow_Print(&graphic->prints[window], graphic->printQueue, x, y, stringBuffer, graphic->font, color);
}

void PokedexHabitatGraphic_ClearArea(u8 window, PokedexHabitatGraphic *graphic, s16 x, s16 y, u16 width, u16 height) {
    BmpWindow *win = PokedexHabitatGraphic_GetWindow(graphic, window);

    GFL_BitmapFillArea(BmpWindow_GetBitmap(win), x, y, width, height, 0);
    BmpWindow_FlushChar(win);
}

static void PokedexHabitatGraphic_UpdateBlink(PokedexHabitatGraphic *graphic) {
    BlinkPaletteAnim_Main(graphic->blink[0]);
    BlinkPaletteAnim_Main(graphic->blink[1]);
}

void PokedexHabitatGraphic_FillWindow(u8 window, u8 color, PokedexHabitatGraphic *graphic) {
    GFL_BitmapFill(BmpWindow_GetBitmap(PokedexHabitatGraphic_GetWindow(graphic, window)), color);
}

CellActor *PokedexHabitatGraphic_GetActor(PokedexHabitatGraphic *graphic, u32 actor) {
    return graphic->actors[actor];
}

void PokedexHabitatGraphic_SetTab(PokedexHabitatGraphic *graphic, u32 tab, u32 state) {
    BOOL visible[] = { TRUE, TRUE, FALSE };
    u32 anims[][3] = {
        { 19, 16, 16 },
        { 20, 17, 17 },
        { 21, 18, 18 },
    };
    CellActor *actor;

    switch (tab) {
    case POKEDEX_HABITAT_KIND_LAND:
        actor = PokedexHabitatGraphic_GetActor(graphic, POKEDEX_HABITAT_OBJ_TAB);
        CellActor_SetVisible(actor, visible[state]);
        CellActor_SetSequence(actor, anims[0][state]);
        CellActor_SetAnimTime(actor, 0);
        break;
    case POKEDEX_HABITAT_KIND_WATER:
        actor = PokedexHabitatGraphic_GetActor(graphic, POKEDEX_HABITAT_OBJ_TAB + 1);
        CellActor_SetVisible(actor, visible[state]);
        CellActor_SetSequence(actor, anims[1][state]);
        CellActor_SetAnimTime(actor, 0);
        break;
    case POKEDEX_HABITAT_KIND_FISHING:
        actor = PokedexHabitatGraphic_GetActor(graphic, POKEDEX_HABITAT_OBJ_TAB + 2);
        CellActor_SetVisible(actor, visible[state]);
        CellActor_SetSequence(actor, anims[2][state]);
        CellActor_SetAnimTime(actor, 0);
        break;
    }
    GFL_BGSystemQueueScriptLoad(2);
}

void PokedexHabitatGraphic_RequestIcon(PokedexHabitatGraphic *graphic, u16 species, u32 form, u32 sex, u8 cell) {
    graphic->iconRequests[cell].requested = TRUE;
    graphic->iconRequests[cell].species = species;
    graphic->iconRequests[cell].form = form;
    graphic->iconRequests[cell].sex = sex;
}

static void PokedexHabitatGraphic_LoadIcon(PokedexHabitatGraphic *graphic, u8 cell) {
    u32 species = graphic->iconRequests[cell].species;
    u8 sex = graphic->iconRequests[cell].sex;
    u8 form = graphic->iconRequests[cell].form;
    NNSG2dCharacterData *character;
    void *file = GFL_G2DIOReadOBJNCGRArc(graphic->iconArc, PokemonParty_GetIconIndex(species, form, sex, FALSE), FALSE,
                                         &character, HEAPID_POKEDEX_HABITAT);

    CellActorSystem_WriteCharData(CellActor_GetCharIdx(graphic->icons[cell]), character->pRawData, 0x400, 0, 0);
    CellActorSystem_ReplaceCharData(CellActor_GetCharIdx(graphic->icons[cell]), character);
    CellActor_SetPalette(graphic->icons[cell], PokemonIcon_GetPalette(species, form, sex, FALSE), 1);
    GFL_HeapFree(file);
    PokedexHabitatGraphic_SetIconVisible(graphic, cell, TRUE);
}

void PokedexHabitatGraphic_AnimateIcon(PokedexHabitatGraphic *graphic, u8 cell, BOOL play) {
    if (graphic->icons[cell] != NULL) {
        CellActor_StartAnim(graphic->icons[cell]);
        CellActor_SetAutoAnim(graphic->icons[cell], play);
    }
}

void PokedexHabitatGraphic_SetIconVisible(PokedexHabitatGraphic *graphic, u8 cell, BOOL visible) {
    CellActor_SetVisible(graphic->icons[cell], visible);
}

void PokedexHabitatGraphic_SetCellPalette(PokedexHabitatGraphic *graphic, u8 cell, u32 state) {
    u8 x = cell % POKEDEX_HABITAT_COLUMNS * 5 + 4;
    u8 y = cell / POKEDEX_HABITAT_COLUMNS * 4 + 6;

    if (state == POKEDEX_HABITAT_CELL_CURSOR) {
        GFL_BGSystemSetScriptPaletteNumber(2, x, y, 5, 4, 10);
    } else if (state == POKEDEX_HABITAT_CELL_FILLED) {
        GFL_BGSystemSetScriptPaletteNumber(2, x, y, 5, 4, 9);
    } else if (state == POKEDEX_HABITAT_CELL_EMPTY) {
        GFL_BGSystemSetScriptPaletteNumber(2, x, y, 5, 4, 11);
    }
    GFL_BGSystemQueueScriptLoad(2);
}

static void PokedexHabitatGraphic_GetCellPosition(u8 cell, CellActorPosition *pos) {
    pos->x = cell % POKEDEX_HABITAT_COLUMNS * 40 + 48;
    pos->y = cell / POKEDEX_HABITAT_COLUMNS * 32 + 56;
}

void PokedexHabitatGraphic_SetArea(PokedexHabitatGraphic *graphic, u16 zone) {
    u16 place = TownMapData_GetPlaceByZone(graphic->townmap, TownMap_GetMapZone(graphic->gameData, zone));
    CellActorPosition pos;

    CellActor_SetSequence(graphic->actors[POKEDEX_HABITAT_OBJ_AREA],
                          TownMapData_GetParam(graphic->townmap, place, TOWNMAP_PARAM_AREA_ANIM));
    MI_CpuFill8(&pos, 0, sizeof(pos));
    pos.x = TownMapData_GetParam(graphic->townmap, place, TOWNMAP_PARAM_AREA_X);
    pos.y = TownMapData_GetParam(graphic->townmap, place, TOWNMAP_PARAM_AREA_Y);
    pos.y += 24;
    CellActor_SetSurfacePosition(graphic->actors[POKEDEX_HABITAT_OBJ_AREA], &pos, CELL_ACTOR_SURFACE_SUB);
    PokedexHabitatGraphic_StartGlow(graphic);
}

static void PokedexHabitatGraphic_UpdateGlow(PokedexHabitatGraphic *graphic) {
    G2x_SetBlendAlpha_(REG_DB_BLDCNT_ADDR, GX_BLEND_PLANEMASK_NONE,
                       GX_BLEND_PLANEMASK_BG0 | GX_BLEND_PLANEMASK_BG1 | GX_BLEND_PLANEMASK_BG2 |
                           GX_BLEND_PLANEMASK_BG3 | GX_BLEND_PLANEMASK_OBJ | GX_BLEND_PLANEMASK_BD,
                       graphic->glowEv, 16 - graphic->glowEv);
    PokedexCommon_StepGlow(&graphic->glowPhase, &graphic->glowEv);
}

static void PokedexHabitatGraphic_StartGlow(PokedexHabitatGraphic *graphic) {
    PokedexCommon_StartGlow(&graphic->glowPhase, &graphic->glowEv);
    G2x_SetBlendAlpha_(REG_DB_BLDCNT_ADDR, GX_BLEND_PLANEMASK_NONE,
                       GX_BLEND_PLANEMASK_BG0 | GX_BLEND_PLANEMASK_BG1 | GX_BLEND_PLANEMASK_BG2 |
                           GX_BLEND_PLANEMASK_BG3 | GX_BLEND_PLANEMASK_OBJ | GX_BLEND_PLANEMASK_BD,
                       graphic->glowEv, 16 - graphic->glowEv);
}

void PokedexHabitatGraphic_SetMark(PokedexHabitatGraphic *graphic, u16 cell, u32 state) {
    CellActor *actor = graphic->actors[POKEDEX_HABITAT_OBJ_MARK + cell];

    switch (state) {
    case POKEDEX_HABITAT_MARK_CAUGHT:
        CellActor_SetVisible(actor, TRUE);
        CellActor_SetSequence(actor, 9);
        break;
    case POKEDEX_HABITAT_MARK_SEEN:
        CellActor_SetVisible(actor, TRUE);
        CellActor_SetSequence(actor, 10);
        break;
    case POKEDEX_HABITAT_MARK_NONE:
        CellActor_SetVisible(actor, FALSE);
        break;
    }
}

void PokedexHabitatGraphic_CreateMessageWindow(PokedexHabitatGraphic *graphic, u8 y, u8 height) {
    graphic->windows[POKEDEX_HABITAT_WINDOW_MESSAGE] = BmpWindow_CreateDynamic(1, 2, y, 28, height, 15, TRUE);
    BmpWindow_FlushMap(graphic->windows[POKEDEX_HABITAT_WINDOW_MESSAGE]);
    GFL_BitmapFill(BmpWindow_GetBitmap(graphic->windows[POKEDEX_HABITAT_WINDOW_MESSAGE]), 0);
    BmpWindow_FlushChar(graphic->windows[POKEDEX_HABITAT_WINDOW_MESSAGE]);
    GFL_BGSystemQueueScriptLoad(1);
    PrintWindow_Init(&graphic->prints[POKEDEX_HABITAT_WINDOW_MESSAGE],
                     graphic->windows[POKEDEX_HABITAT_WINDOW_MESSAGE]);
}

void PokedexHabitatGraphic_StartMessage(StringBuf *stringBuffer, PokedexHabitatGraphic *graphic) {
    BmpWindow *win = PokedexHabitatGraphic_GetWindow(graphic, POKEDEX_HABITAT_WINDOW_MESSAGE);

    GFL_BitmapFill(BmpWindow_GetBitmap(win), 15);
    BmpWindow_FlushMap(win);
    LoadSystemMessageBox(1, 1, 12, 0, HEAPID_POKEDEX_HABITAT);
    BmpWindow_DrawFrame(win, TRUE, 1, 12);
    graphic->stream =
        PrintStream_Create(graphic->windows[POKEDEX_HABITAT_WINDOW_MESSAGE], 0, 0, stringBuffer, graphic->font,
                           TextSpeed_GetCurrentWait(), graphic->tcbManager, 0, HEAPID_POKEDEX_HABITAT, 15);
    graphic->messageWaiting = FALSE;
    GFL_BGSystemQueueScriptLoad(1);
    BmpWindow_FlushChar(win);
}

void PokedexHabitatGraphic_CloseMessage(PokedexHabitatGraphic *graphic) {
    BmpWindow *win = PokedexHabitatGraphic_GetWindow(graphic, POKEDEX_HABITAT_WINDOW_MESSAGE);

    PrintStream_Delete(graphic->stream);
    BmpWindow_ClearFrame(win, TRUE);
    BmpWindow_ClearScreen(win);
    GFL_BGSystemQueueScriptLoad(0);
    graphic->stream = NULL;
    BmpWindow_Free(graphic->windows[POKEDEX_HABITAT_WINDOW_MESSAGE]);
    graphic->windows[POKEDEX_HABITAT_WINDOW_MESSAGE] = NULL;
}

u32 PokedexHabitatGraphic_GetMessageState(PokedexHabitatGraphic *graphic) {
    return PrintStream_GetState(graphic->stream);
}

void PokedexHabitatGraphic_WaitMessage(PokedexHabitatGraphic *graphic) {
    graphic->messageWaiting = TRUE;
}

static BmpWindow *PokedexHabitatGraphic_GetWindow(PokedexHabitatGraphic *graphic, u8 window) {
    switch (window) {
    case POKEDEX_HABITAT_WINDOW_MAIN:
        return graphic->windows[POKEDEX_HABITAT_WINDOW_MAIN];
    case POKEDEX_HABITAT_WINDOW_SUB:
        return graphic->windows[POKEDEX_HABITAT_WINDOW_SUB];
    case POKEDEX_HABITAT_WINDOW_MESSAGE:
        return graphic->windows[POKEDEX_HABITAT_WINDOW_MESSAGE];
    }
    return NULL;
}

void PokedexHabitatGraphic_StartActorAnim(PokedexHabitatGraphic *graphic, u32 actor, u32 anim) {
    CellActor *cellActor = PokedexHabitatGraphic_GetActor(graphic, actor);

    CellActor_SetSequence(cellActor, anim);
    CellActor_SetAnimTime(cellActor, 0);
    CellActor_SetAutoAnim(cellActor, TRUE);
    CellActor_SetVisible(cellActor, TRUE);
}

void PokedexHabitatGraphic_UpdatePlayerMarker(PokedexHabitatGraphic *graphic) {
    CellActor *actor = graphic->actors[POKEDEX_HABITAT_OBJ_PLAYER];
    u16 place = TownMapData_GetPlaceByZone(
        graphic->townmap,
        TownMap_GetMapZone(graphic->gameData, PlayerState_GetZoneID(GameData_GetPlayerState(graphic->gameData))));

    if (place != TOWNMAP_PLACE_NONE) {
        CellActorPosition pos;

        pos.x = TownMapData_GetParam(graphic->townmap, place, TOWNMAP_PARAM_X);
        pos.y = TownMapData_GetParam(graphic->townmap, place, TOWNMAP_PARAM_Y);
        pos.y += 24;
        CellActor_SetSurfacePosition(actor, &pos, CELL_ACTOR_SURFACE_SUB);
        CellActor_SetVisible(actor, TRUE);
    } else {
        CellActor_SetVisible(actor, FALSE);
    }
}

void PokedexHabitatGraphic_Scroll(PokedexHabitatGraphic *graphic, int value, BOOL objects) {
    if (objects) {
        int i;

        for (i = POKEDEX_HABITAT_OBJ_INFO; i <= POKEDEX_HABITAT_OBJ_FRAME; i++) {
            CellActor *actor = graphic->actors[i];
            CellActorPosition pos;

            CellActor_GetSurfacePosition(actor, &pos, CELL_ACTOR_SURFACE_MAIN);
            pos.y += value;
            CellActor_SetSurfacePosition(actor, &pos, CELL_ACTOR_SURFACE_MAIN);
        }
    } else {
        GFL_BGSystemMoveBGRequest(4, BG_MOVE_UP, value);
        GFL_BGSystemMoveBGRequest(5, BG_MOVE_UP, value);
    }
}

void PokedexHabitatGraphic_RequestPalette(PokedexHabitatGraphic *graphic, u32 type) {
    graphic->paletteRequested = TRUE;
    graphic->paletteType = type;
}

static void PokedexHabitatGraphic_ReloadBlink(PokedexHabitatGraphic *graphic, u32 type) {
    BlinkPaletteAnim_Free(graphic->blink[0]);
    graphic->blink[0] = BlinkPaletteAnim_Create(0xa0, 5, 2, HEAPID_POKEDEX_HABITAT);
    switch (type) {
    case POKEDEX_HABITAT_KIND_LAND:
        BlinkPaletteAnim_SetPaletteBufferArc(graphic->blink[0], ARCID_POKEDEX_GRA, 49, 0x90, 0xa0);
        break;
    case POKEDEX_HABITAT_KIND_WATER:
        BlinkPaletteAnim_SetPaletteBufferArc(graphic->blink[0], ARCID_POKEDEX_GRA, 50, 0, 0x10);
        break;
    case POKEDEX_HABITAT_KIND_FISHING:
        BlinkPaletteAnim_SetPaletteBufferArc(graphic->blink[0], ARCID_POKEDEX_GRA, 50, 0x30, 0x40);
        break;
    }
}

BOOL PokedexHabitatGraphic_IsPaletteRequested(PokedexHabitatGraphic *graphic) {
    return graphic->paletteRequested;
}

static inline BOOL PokedexHabitatGraphic_IsPlaceHidden(GameData *gameData, u16 flag) {
    if (TownMap_CheckFlag(gameData, flag) == FALSE) {
        return TRUE;
    }
    return FALSE;
}

static void PokedexHabitatGraphic_CreatePlaces(PokedexHabitatGraphic *graphic) {
    u8 i;

    for (i = 0; i < TOWNMAP_PLACE_COUNT; i++) {
        u16 flag = TownMapData_GetParam(graphic->townmap, i, TOWNMAP_PARAM_FLAG);

        if (flag != TOWNMAP_NO_FLAG) {
            if (PokedexHabitatGraphic_IsPlaceHidden(graphic->gameData, flag)) {
                graphic->places[i].state = PLACE_HIDDEN;
                graphic->places[i].actor = NULL;
            } else {
                u16 type = TownMapData_GetParam(graphic->townmap, i, TOWNMAP_PARAM_TYPE);
                s16 x = TownMapData_GetParam(graphic->townmap, i, TOWNMAP_PARAM_X);
                s16 y = TownMapData_GetParam(graphic->townmap, i, TOWNMAP_PARAM_Y);
                u16 anim = type == TOWNMAP_PLACE_TYPE_TOWN ? 14 : 16;

                y += 24;
                graphic->places[i].state = PLACE_SHOWN;
                graphic->places[i].actor =
                    UIObjResource_CreateActor(&graphic->mapResource, graphic->unit, x, y, anim, HEAPID_POKEDEX_HABITAT);
                CellActor_SetVisible(graphic->places[i].actor, TRUE);
                CellActor_SetAutoAnim(graphic->places[i].actor, TRUE);
                CellActor_SetObjMode(graphic->places[i].actor, 0);
            }
        } else {
            graphic->places[i].state = PLACE_NONE;
            graphic->places[i].actor = NULL;
        }
    }
}

void PokedexHabitatGraphic_SetBlinkStopped(PokedexHabitatGraphic *graphic, BOOL stopped) {
    graphic->blinkStopped = stopped;
}

void PokedexHabitatGraphic_SetNewMarksVisible(PokedexHabitatGraphic *graphic, BOOL visible) {
    CellActor_SetVisible(PokedexHabitatGraphic_GetActor(graphic, POKEDEX_HABITAT_OBJ_NEW), visible);
    CellActor_SetVisible(PokedexHabitatGraphic_GetActor(graphic, POKEDEX_HABITAT_OBJ_NEW + 1), visible);
    CellActor_SetVisible(PokedexHabitatGraphic_GetActor(graphic, POKEDEX_HABITAT_OBJ_NEW + 2), visible);
}
