#include "types.h"
#include "app/pokedex/pokedex_list_bmp.h"
#include "app/pokedex/pokedex_list_main.h"
#include "app/pokedex/pokedex_list_obj.h"
#include "app/ui/ui_frame_list.h"
#include "constants/arc.h"
#include "constants/text_banks.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_graphics.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/task/task_tcb.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/gx.h"
#include "nitro/hw.h"
#include "nitro/math.h"
#include "nitro/os.h"
#include "pml/pml_pokemon_personal.h"
#include "pml/pml_species_names.h"
#include "system/save_data/save_data_pokedex.h"
#include "system/ui/ui_app_menu_common.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_palette_anim.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_word_set.h"
#include "text/system/pokedex_list.h"

// The Pokédex's list: its BGs and graphics, its fades, the touch bar that slides in and the list of the species. The
// ROM doesn't name this file; pokedex_list_main.c is a guess after the search screen's pokedex_search_main.c

// The frame of the touch bar: where it is in BG 1's screen and how far it slides
#define TOUCHBAR_Y 21
#define TOUCHBAR_HEIGHT 3
#define TOUCHBAR_SLIDE 48

static void PokedexListMain_VBlankTask(TCB *tcb, void *data);
static void PokedexListMain_HBlankTask(TCB *tcb, void *data);
static void PokedexListMain_ListPrint(void *work, u32 index, PrintWindow *window, s16 y, BOOL firstBG);
static void PokedexListMain_ListSelect(void *work, u32 index, BOOL moved);
static void PokedexListMain_ListScroll(void *work, s16 delta);

static const BGSystemVRAMConfig sPokedexListVRAMConfig = {
    GX_VRAM_BG_128_A,  GX_VRAM_BGEXTPLTT_NONE,  GX_VRAM_SUB_BG_128_C,        GX_VRAM_SUB_BGEXTPLTT_NONE,
    GX_VRAM_OBJ_128_B, GX_VRAM_OBJEXTPLTT_NONE, GX_VRAM_SUB_OBJ_128_D,       GX_VRAM_SUB_OBJEXTPLTT_NONE,
    GX_VRAM_TEX_NONE,  GX_VRAM_TEXPLTT_NONE,    GX_OBJVRAMMODE_CHAR_1D_128K, GX_OBJVRAMMODE_CHAR_1D_128K,
};

static const FrameListCallbacks sPokedexListCallbacks = {
    PokedexListMain_ListPrint,
    PokedexListMain_ListSelect,
    PokedexListMain_ListScroll,
};

// The rows, the scroll bar and the page buttons
static const FrameListTouch sPokedexListTouch[] = {
    { { 0, 23, 128, 231 }, FRAMELIST_TOUCH_ITEM },         { { 24, 47, 128, 231 }, FRAMELIST_TOUCH_ITEM },
    { { 48, 71, 128, 231 }, FRAMELIST_TOUCH_ITEM },        { { 72, 95, 128, 231 }, FRAMELIST_TOUCH_ITEM },
    { { 96, 119, 128, 231 }, FRAMELIST_TOUCH_ITEM },       { { 120, 143, 128, 231 }, FRAMELIST_TOUCH_ITEM },
    { { 144, 167, 128, 231 }, FRAMELIST_TOUCH_ITEM },      { { 8, 160, 232, 255 }, FRAMELIST_TOUCH_BAR },
    { { 168, 191, 136, 159 }, FRAMELIST_TOUCH_PAGE_UP },   { { 168, 191, 160, 183 }, FRAMELIST_TOUCH_PAGE_DOWN },
    { { TOUCH_RECT_END, 0, 0, 0 }, FRAMELIST_TOUCH_ITEM },
};

// The list's setup; its count and its work are set when it is created
static const FrameListSetup sPokedexListSetup = {
    { 2, 6, 8, 0, 24, 3, 11, 0, 11, 3, 1, { 24, 12, 8, 6, 4, 3 }, 3, 8, 0 },
    0,
    3,
    0,
    POKEDEX_LIST_ROW_COUNT,
    0,
    sPokedexListTouch,
    &sPokedexListCallbacks,
    NULL,
};

void PokedexListMain_InitVBlank(PokedexListWork *work) {
    work->vblankTask = GFL_VBlankTCBAdd(PokedexListMain_VBlankTask, work, 0);
}

void PokedexListMain_ExitVBlank(PokedexListWork *work) {
    GFL_TCBRemove(work->vblankTask);
}

static void PokedexListMain_VBlankTask(TCB *tcb, void *data) {
    PokedexListWork *work = data;

    GFL_BGSystemUpdate();
    CellActorSystem_VBlank();
    PaletteFade_Transfer(work->paletteFade);
    OS_SetIrqCheckFlag(OS_IE_V_BLANK);
}

void PokedexListMain_InitHBlank(PokedexListWork *work) {
    work->hblankTask = GFL_HBlankTCBAdd(PokedexListMain_HBlankTask, work, 0);
}

void PokedexListMain_ExitHBlank(PokedexListWork *work) {
    GFL_TCBRemove(work->hblankTask);
}

// The blend of the top screen's list changes down the screen, by the height of the list's rows
static void PokedexListMain_HBlankTask(TCB *tcb, void *data) {
    s32 vcount = GX_GetVCount();

    if (vcount >= 168) {
        G2S_ChangeBlendAlpha(11, 5);
    } else if (vcount >= 144) {
        G2S_ChangeBlendAlpha(10, 6);
    } else if (vcount >= 120) {
        G2S_ChangeBlendAlpha(9, 7);
    } else if (vcount >= 96) {
        G2S_ChangeBlendAlpha(8, 8);
    } else if (vcount >= 72) {
        G2S_ChangeBlendAlpha(6, 10);
    } else {
        G2S_ChangeBlendAlpha(4, 12);
    }
}

void PokedexListMain_InitVRAM(void) {
    GFL_BGSystemSetVRAMBanks(&sPokedexListVRAMConfig);
}

const BGSystemVRAMConfig *PokedexListMain_GetVRAMConfig(void) {
    return &sPokedexListVRAMConfig;
}

void PokedexListMain_InitBG(void) {
    GFL_BGSystemCreate(HEAPID_POKEDEX_LIST);
    {
        BGSystemLCDConfig config = { GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BGMODE_0, GX_BG0_AS_2D };

        GFL_BGSystemSetLCDConfig(&config);
    }
    {
        BGSetup setup = {
            0,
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
            0,
            0,
        };

        GFL_BGSystemCreateBG(0, &setup, BGMODE_TEXT);
        GFL_BGSystemClearScript(0);
        GFL_BGSystemClearCharCore(0, 0x20, 0, HEAPID_POKEDEX_LIST);
        GFL_BGSystemQueueScriptLoad(0);
    }
    {
        BGSetup setup = {
            0,
            0,
            0x800,
            0,
            BGRES_256x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE(0xf000),
            GX_BG_CHARBASE(0x08000),
            0x4000,
            GX_BG_EXTPLTT_01,
            1,
            0,
            0,
        };

        GFL_BGSystemCreateBG(1, &setup, BGMODE_TEXT);
    }
    {
        BGSetup setup = {
            0,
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
            0,
            0,
        };

        GFL_BGSystemCreateBG(2, &setup, BGMODE_TEXT);
        GFL_BGSystemClearScript(2);
        GFL_BGSystemQueueScriptLoad(2);
    }
    {
        BGSetup setup = {
            0,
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
            0,
            0,
        };

        GFL_BGSystemCreateBG(3, &setup, BGMODE_TEXT);
    }
    {
        BGSetup setup = {
            0,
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
            0,
            0,
        };

        GFL_BGSystemCreateBG(4, &setup, BGMODE_TEXT);
        GFL_BGSystemClearScript(4);
        GFL_BGSystemClearCharCore(4, 0x20, 0, HEAPID_POKEDEX_LIST);
        GFL_BGSystemQueueScriptLoad(4);
    }
    {
        BGSetup setup = {
            0,
            0,
            0x800,
            0,
            BGRES_256x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE(0xf000),
            GX_BG_CHARBASE(0x18000),
            0x8000,
            GX_BG_EXTPLTT_01,
            1,
            0,
            0,
        };

        GFL_BGSystemCreateBG(5, &setup, BGMODE_TEXT);
    }
    {
        BGSetup setup = {
            0,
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
            0,
            0,
        };

        GFL_BGSystemCreateBG(6, &setup, BGMODE_TEXT);
        GFL_BGSystemClearScript(6);
        GFL_BGSystemQueueScriptLoad(6);
    }
    {
        BGSetup setup = {
            0,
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
            0,
            0,
        };

        GFL_BGSystemCreateBG(7, &setup, BGMODE_TEXT);
    }
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_BG0 | GX_PLANEMASK_BG1 | GX_PLANEMASK_BG2 | GX_PLANEMASK_BG3, TRUE);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_BG0 | GX_PLANEMASK_BG1 | GX_PLANEMASK_BG2 | GX_PLANEMASK_BG3, TRUE);
}

void PokedexListMain_ExitBG(void) {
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

void PokedexListMain_LoadGraphics(void) {
    ArcTool *arc;

    arc = GFL_ArcSystemCreateFileHandle(ARCID_POKEDEX_GRA, HEAPID_POKEDEX_LIST);
    GFL_G2DIOLoadArcNCLRDefault(arc, 49, PALTYPE_MAIN_BG, 0, 0x80, HEAPID_POKEDEX_LIST);
    GFL_G2DIOLoadArcNCLRDefault(arc, 51, PALTYPE_SUB_BG, 0, 0xa0, HEAPID_POKEDEX_LIST);
    GFL_BGSystemLoadArcNCGRStatic(arc, 60, 2, 0, 0, FALSE, HEAPID_POKEDEX_LIST);
    GFL_BGSystemLoadArcNCGRStatic(arc, 58, 3, 0, 0, FALSE, HEAPID_POKEDEX_LIST);
    GFL_BGSystemLoadArcNCGRStatic(arc, 61, 6, 0, 0, FALSE, HEAPID_POKEDEX_LIST);
    GFL_BGSystemLoadArcNCGRStatic(arc, 59, 7, 0, 0, FALSE, HEAPID_POKEDEX_LIST);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 64, 3, 0, 0, FALSE, HEAPID_POKEDEX_LIST);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 71, 5, 0, 0, FALSE, HEAPID_POKEDEX_LIST);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 65, 7, 0, 0, FALSE, HEAPID_POKEDEX_LIST);
    GFL_ArcToolFree(arc);

    // The touch bar, at the bottom of BG 1
    arc = GFL_ArcSystemCreateFileHandle(getUINarcIdx(), HEAPID_POKEDEX_LIST);
    GFL_BGSystemLoadArcNCGRDynamic(arc, AppMenuCommon_GetBarBgCharFile(), 1, 0, FALSE, HEAPID_POKEDEX_LIST);
    GFL_G2DIOLoadArcNCLRDefault(arc, AppMenuCommon_GetBarBgPaletteFile(), PALTYPE_MAIN_BG, 14 * 0x20, 0x20,
                                HEAPID_POKEDEX_LIST);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, AppMenuCommon_GetBarScreenFile(), 1, 0, 0, FALSE,
                                              HEAPID_POKEDEX_LIST);
    GFL_BGSystemSetScriptPaletteNumber(1, 0, TOUCHBAR_Y, 32, TOUCHBAR_HEIGHT, 14);
    GFL_BGSystemQueueScriptLoad(1);
    GFL_ArcToolFree(arc);

    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, PALTYPE_MAIN_BG, 15 * 0x20, 0x20, HEAPID_POKEDEX_LIST);
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, PALTYPE_SUB_BG, 15 * 0x20, 0x20, HEAPID_POKEDEX_LIST);
}

void PokedexListMain_InitPaletteFade(PokedexListWork *work) {
    work->paletteFade = PaletteFade_Create(HEAPID_POKEDEX_LIST);
    PaletteFade_AllocBuffer(work->paletteFade, PALFADE_BUFFER_MAIN_BG, 0x200, HEAPID_POKEDEX_LIST);
    PaletteFade_AllocBuffer(work->paletteFade, PALFADE_BUFFER_SUB_BG, 0x200, HEAPID_POKEDEX_LIST);
    PaletteFade_AllocBuffer(work->paletteFade, PALFADE_BUFFER_MAIN_OBJ, 0x200, HEAPID_POKEDEX_LIST);
    PaletteFade_AllocBuffer(work->paletteFade, PALFADE_BUFFER_SUB_OBJ, 0x200, HEAPID_POKEDEX_LIST);
}

void PokedexListMain_ExitPaletteFade(PokedexListWork *work) {
    PaletteFade_FreeBuffer(work->paletteFade, PALFADE_BUFFER_MAIN_BG);
    PaletteFade_FreeBuffer(work->paletteFade, PALFADE_BUFFER_SUB_BG);
    PaletteFade_FreeBuffer(work->paletteFade, PALFADE_BUFFER_MAIN_OBJ);
    PaletteFade_FreeBuffer(work->paletteFade, PALFADE_BUFFER_SUB_OBJ);
    PaletteFade_Free(work->paletteFade);
}

void PokedexListMain_StartFade(PokedexListWork *work, u8 start, u8 end) {
    PaletteFade_StartFade(work->paletteFade, 1 << PALFADE_BUFFER_MAIN_BG, 0xbfff, -14, start, end, GX_RGB(0, 0, 0),
                          GFL_VBlankGetTCBManager());
    PaletteFade_StartFade(work->paletteFade, 1 << PALFADE_BUFFER_SUB_BG, 0xffef, -14, start, end, GX_RGB(0, 0, 0),
                          GFL_VBlankGetTCBManager());
    PaletteFade_StartFade(work->paletteFade, 1 << PALFADE_BUFFER_MAIN_OBJ, 0xf87f, -14, start, end, GX_RGB(0, 0, 0),
                          GFL_VBlankGetTCBManager());
    PaletteFade_StartFade(work->paletteFade, 1 << PALFADE_BUFFER_SUB_OBJ, 0xbfff, -14, start, end, GX_RGB(0, 0, 0),
                          GFL_VBlankGetTCBManager());
}

void PokedexListMain_SetBlend(void) {
    G2x_SetBlendAlpha_(REG_DB_BLDCNT_ADDR, GX_BLEND_PLANEMASK_BG2, GX_BLEND_PLANEMASK_BG3, 6, 10);
}

// The icons' windows on the top screen show the row under them unblended
void PokedexListMain_InitWindow(void) {
    G2S_SetWndOBJInsidePlane(GX_WND_PLANEMASK_BG0 | GX_WND_PLANEMASK_BG1 | GX_WND_PLANEMASK_BG3 | GX_WND_PLANEMASK_OBJ,
                             TRUE);
    G2S_SetWndOutsidePlane(GX_WND_PLANEMASK_BG0 | GX_WND_PLANEMASK_BG1 | GX_WND_PLANEMASK_BG2 | GX_WND_PLANEMASK_BG3 |
                               GX_WND_PLANEMASK_OBJ,
                           TRUE);
    GXS_SetVisibleWnd(GX_WNDMASK_OW);
}

void PokedexListMain_ExitWindow(void) {
    GXS_SetVisibleWnd(GX_WNDMASK_NONE);
}

void PokedexListMain_InitMessage(PokedexListWork *work) {
    work->messageData =
        GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_POKEDEX_LIST, HEAPID_POKEDEX_LIST);
    work->font = GFL_FontCreate(ARCID_FONT, 0, 0, FALSE, HEAPID_POKEDEX_LIST);
    work->wordSet = GFL_WordSetSystemCreateDefault(HEAPID_POKEDEX_LIST);
    work->printQueue = PrintQueue_CreateDefault(HEAPID_POKEDEX_LIST);
    work->stringBuffer = GFL_StringBufCreate(0x80, HEAPID_POKEDEX_LIST);
}

void PokedexListMain_ExitMessage(PokedexListWork *work) {
    GFL_StringBufFree(work->stringBuffer);
    PrintQueue_Free(work->printQueue);
    GFL_WordSetSystemFree(work->wordSet);
    GFL_FontFree(work->font);
    GFL_MessageDataFree(work->messageData);
}

void PokedexListMain_LoadRegionalNumbers(PokedexListWork *work) {
    work->regionalNumbers = PML_PersonalLoadRegionalDexTable(HEAPID_POKEDEX_LIST, NULL);
}

void PokedexListMain_FreeRegionalNumbers(PokedexListWork *work) {
    GFL_HeapFree(work->regionalNumbers);
}

void PokedexListMain_InitFramePosition(PokedexListWork *work) {
    u32 i;
    s16 x, y;

    GFL_BGSystemMoveBGRequest(5, BG_MOVE_SET_Y, TOUCHBAR_SLIDE);
    GFL_BGSystemMoveBGRequest(1, BG_MOVE_SET_Y, -TOUCHBAR_SLIDE);
    for (i = POKEDEX_LIST_OBJ_RETURN; i <= POKEDEX_LIST_OBJ_START; i++) {
        PokedexListObj_GetPosition(work, i, &x, &y, CELL_ACTOR_SURFACE_MAIN);
        y += TOUCHBAR_SLIDE;
        PokedexListObj_SetPosition(work, i, x, y, CELL_ACTOR_SURFACE_MAIN);
    }
}

void PokedexListMain_StartFrameMove(PokedexListWork *work, s16 speed) {
    work->frameMoveLeft = TOUCHBAR_SLIDE;
    work->frameMoveSpeed = speed;
}

BOOL PokedexListMain_UpdateFrameMove(PokedexListWork *work) {
    u32 i;
    s16 x, y;

    if (work->frameMoveLeft == 0) {
        return FALSE;
    }
    GFL_BGSystemMoveBGRequest(5, BG_MOVE_DOWN, work->frameMoveSpeed);
    GFL_BGSystemMoveBGRequest(1, BG_MOVE_UP, work->frameMoveSpeed);
    for (i = POKEDEX_LIST_OBJ_RETURN; i <= POKEDEX_LIST_OBJ_START; i++) {
        PokedexListObj_GetPosition(work, i, &x, &y, CELL_ACTOR_SURFACE_MAIN);
        y += work->frameMoveSpeed;
        PokedexListObj_SetPosition(work, i, x, y, CELL_ACTOR_SURFACE_MAIN);
    }
    work->frameMoveLeft -= MATH_ABS(work->frameMoveSpeed);
    return TRUE;
}

void PokedexListMain_InitList(PokedexListWork *work) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_POKEDEX_GRA, HEAPID_POKEDEX_LIST | HEAPID_TAIL_BIT);
    u16 last = PokemonDex_GetLastSpecies(work->param->pokedex);
    FrameListSetup setup = sPokedexListSetup;
    u32 i;

    setup.count = POKEDEX_LIST_SPECIES_COUNT;
    setup.work = work;
    // The cursor goes on the species that the Pokédex was last on
    for (i = 0; i < work->param->count; i++) {
        if (last == work->param->list[i]) {
            if (i > work->param->count - POKEDEX_LIST_ROW_COUNT) {
                setup.cursorPos = i - (work->param->count - POKEDEX_LIST_ROW_COUNT);
                setup.scroll = i - setup.cursorPos;
            } else if (i < POKEDEX_LIST_ROW_COUNT) {
                setup.cursorPos = i;
            } else {
                setup.scroll = i;
            }
            break;
        }
    }
    work->frameList = FrameList_Create(&setup, HEAPID_POKEDEX_LIST);
    if (work->param->count < POKEDEX_LIST_ROW_COUNT) {
        work->listRows = work->param->count;
    } else {
        work->listRows = POKEDEX_LIST_ROW_COUNT;
    }
    FrameList_LoadScreen(work->frameList, arc, 68, FALSE, 0);
    FrameList_LoadScreen(work->frameList, arc, 69, FALSE, 1);
    FrameList_LoadScreen(work->frameList, arc, 70, FALSE, 2);
    FrameList_LoadCursorPalette(work->frameList, arc, 49, 2, 3);
    GFL_ArcToolFree(arc);

    for (i = 0; i < work->param->count; i++) {
        if (PokemonDex_IsCaught(work->param->pokedex, work->param->list[i]) == TRUE) {
            StringBuf *name = GFL_MessageDataLoadStringBufferNew(g_PMLSpeciesNamesResident, work->param->list[i]);

            work->names[i] = GFL_StringBufClone(name, HEAPID_POKEDEX_LIST);
            GFL_StringBufFree(name);
            FrameList_AddItem(work->frameList, 0, work->param->list[i] | POKEDEX_LIST_ITEM_CAUGHT);
        } else if (PokemonDex_IsSeen(work->param->pokedex, work->param->list[i]) == TRUE) {
            StringBuf *name = GFL_MessageDataLoadStringBufferNew(g_PMLSpeciesNamesResident, work->param->list[i]);

            work->names[i] = GFL_StringBufClone(name, HEAPID_POKEDEX_LIST);
            GFL_StringBufFree(name);
            FrameList_AddItem(work->frameList, 1, work->param->list[i] | POKEDEX_LIST_ITEM_SEEN);
        } else {
            work->names[i] = GFL_MessageDataLoadStringBufferNew(work->messageData, PokedexList_Text_Empty_3);
            FrameList_AddItem(work->frameList, 2, work->param->list[i]);
        }
    }
}

void PokedexListMain_ExitList(PokedexListWork *work) {
    u32 i;

    FrameList_Free(work->frameList);
    for (i = 0; i < POKEDEX_LIST_SPECIES_COUNT; i++) {
        if (work->names[i] != NULL) {
            GFL_StringBufFree(work->names[i]);
        }
    }
}

static void PokedexListMain_ListPrint(void *data, u32 index, PrintWindow *window, s16 y, BOOL firstBG) {
    PokedexListWork *work = data;
    u32 value = FrameList_GetValue(work->frameList, index);
    u32 species = value & POKEDEX_LIST_ITEM_SPECIES_MASK;

    PokedexListBmp_PrintItem(work, window, work->names[index], species);
    if ((value & POKEDEX_LIST_ITEM_STATE_MASK) >> POKEDEX_LIST_ITEM_STATE_SHIFT != 0) {
        PokedexListObj_PutIcon(work, species, y, firstBG);
    }
}

static void PokedexListMain_ListSelect(void *data, u32 index, BOOL moved) {
    PokedexListWork *work = data;
    u32 value = FrameList_GetValue(work->frameList, index);

    if ((value & POKEDEX_LIST_ITEM_STATE_MASK) >> POKEDEX_LIST_ITEM_STATE_SHIFT != 0) {
        PokedexListObj_PutMon(work, value & POKEDEX_LIST_ITEM_SPECIES_MASK);
    } else {
        PokedexListObj_PutMon(work, 0);
    }
    PokedexListObj_SelectIcon(work, index - FrameList_GetScroll(work->frameList));
}

static void PokedexListMain_ListScroll(void *data, s16 delta) {
    PokedexListWork *work = data;

    PokedexListObj_ScrollIcons(work, -delta);
    PokedexListObj_SelectIcon(work, FrameList_GetCursor(work->frameList));
    PokedexListObj_SetPageButtons(work, TRUE);
}
