// The ROM names this file zknsearch_main.c.
#include "types.h"
#include "app/pokedex/pokedex_search_bmp.h"
#include "app/pokedex/pokedex_search_main.h"
#include "app/pokedex/pokedex_search_obj.h"
#include "constants/arc.h"
#include "constants/text_banks.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_graphics.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "gfl/heap/heap.h"
#include "gfl/task/task_tcb.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/gx.h"
#include "nitro/hw.h"
#include "nitro/math.h"
#include "nitro/mi.h"
#include "nitro/os.h"
#include "nnsys/g2d.h"
#include "system/game/game_data.h"
#include "system/ui/ui_app_menu_common.h"
#include "system/ui/ui_bg_window_frame.h"
#include "system/ui/ui_blink_palette_anim.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_palette_anim.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_word_set.h"
#include "text/system/pokedex_search_main.h"

// The Pokédex's search screen: its BGs and graphics, its fades and the touch bar that slides in

// The frame of the touch bar: where it is in BG 0's screen and how far it slides
#define TOUCHBAR_Y 21
#define TOUCHBAR_HEIGHT 3
#define TOUCHBAR_SLIDE 48

// The screen of the search's progress bar
#define LOADING_Y 17
#define LOADING_HEIGHT 6

static void PokedexSearchMain_VBlankTask(TCB *tcb, void *data);
static void PokedexSearchMain_HBlankTask(TCB *tcb, void *data);

static const BGSystemVRAMConfig sPokedexSearchVRAMConfig = {
    GX_VRAM_BG_128_A,  GX_VRAM_BGEXTPLTT_NONE,  GX_VRAM_SUB_BG_128_C,        GX_VRAM_SUB_BGEXTPLTT_NONE,
    GX_VRAM_OBJ_128_B, GX_VRAM_OBJEXTPLTT_NONE, GX_VRAM_SUB_OBJ_128_D,       GX_VRAM_SUB_OBJEXTPLTT_NONE,
    GX_VRAM_TEX_NONE,  GX_VRAM_TEXPLTT_NONE,    GX_OBJVRAMMODE_CHAR_1D_128K, GX_OBJVRAMMODE_CHAR_1D_128K,
};

// The messages of the types, and of none
static const u16 sPokedexSearchTypeMsgs[POKEDEX_SEARCH_TYPE_COUNT + 1] = {
    PokedexSearchMain_Text_Normal,   PokedexSearchMain_Text_Fighting, PokedexSearchMain_Text_Flying,
    PokedexSearchMain_Text_Poison,   PokedexSearchMain_Text_Ground,   PokedexSearchMain_Text_Rock,
    PokedexSearchMain_Text_Bug,      PokedexSearchMain_Text_Ghost,    PokedexSearchMain_Text_Steel,
    PokedexSearchMain_Text_Fire,     PokedexSearchMain_Text_Water,    PokedexSearchMain_Text_Grass,
    PokedexSearchMain_Text_Electric, PokedexSearchMain_Text_Psychic,  PokedexSearchMain_Text_Ice,
    PokedexSearchMain_Text_Dragon,   PokedexSearchMain_Text_Dark,     PokedexSearchMain_Text_Empty_9,
};

// The shapes in the order of the list
static const u8 sPokedexSearchShapeOrder[POKEDEX_SEARCH_SHAPE_COUNT] = { 0, 13, 1, 7, 5, 12, 8, 4, 6, 3, 2, 9, 11, 10 };

void PokedexSearchMain_InitVBlank(PokedexSearchWork *work) {
    work->vblankTask = GFL_VBlankTCBAdd(PokedexSearchMain_VBlankTask, work, 0);
}

void PokedexSearchMain_ExitVBlank(PokedexSearchWork *work) {
    GFL_TCBRemove(work->vblankTask);
}

static void PokedexSearchMain_VBlankTask(TCB *tcb, void *data) {
    PokedexSearchWork *work = data;

    GFL_BGSystemUpdate();
    CellActorSystem_VBlank();
    PaletteFade_Transfer(work->paletteFade);
    if (work->bgRequest == POKEDEX_SEARCH_BG_REQUEST_ON) {
        GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_BG1 | GX_PLANEMASK_BG3, TRUE);
        GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_BG1, TRUE);
        work->bgRequest = POKEDEX_SEARCH_BG_REQUEST_NONE;
    } else if (work->bgRequest == POKEDEX_SEARCH_BG_REQUEST_OFF) {
        GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_BG1 | GX_PLANEMASK_BG3, FALSE);
        GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_BG1, FALSE);
        work->bgRequest = POKEDEX_SEARCH_BG_REQUEST_NONE;
    }
    OS_SetIrqCheckFlag(OS_IE_V_BLANK);
}

void PokedexSearchMain_InitHBlank(PokedexSearchWork *work) {
    work->hblankTask = GFL_HBlankTCBAdd(PokedexSearchMain_HBlankTask, work, 0);
}

void PokedexSearchMain_ExitHBlank(PokedexSearchWork *work) {
    GFL_TCBRemove(work->hblankTask);
}

// The blend of the top screen's list changes down the screen, by the height of the list's rows
static void PokedexSearchMain_HBlankTask(TCB *tcb, void *data) {
    PokedexSearchWork *work = data;
    s32 vcount = GX_GetVCount();

    if (work->page == POKEDEX_SEARCH_PAGE_SHAPE) {
        if (vcount >= 152) {
            G2S_ChangeBlendAlpha(11, 5);
        } else if (vcount >= 112) {
            G2S_ChangeBlendAlpha(10, 6);
        } else if (vcount >= 72) {
            G2S_ChangeBlendAlpha(9, 7);
        } else if (vcount >= 32) {
            G2S_ChangeBlendAlpha(8, 8);
        } else {
            G2S_ChangeBlendAlpha(6, 10);
        }
    } else {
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
}

void PokedexSearchMain_InitVRAM(void) {
    GFL_BGSystemInitVRAM(0);
    GFL_BGSystemSetVRAMBanks(&sPokedexSearchVRAMConfig);
}

const BGSystemVRAMConfig *PokedexSearchMain_GetVRAMConfig(void) {
    return &sPokedexSearchVRAMConfig;
}

void PokedexSearchMain_InitBG(void) {
    GFL_BGSystemCreate(HEAPID_POKEDEX_SEARCH);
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
            GX_BG_SCRBASE(0xf000),
            GX_BG_CHARBASE(0x00000),
            0x8000,
            GX_BG_EXTPLTT_01,
            1,
            0,
            0,
        };

        GFL_BGSystemCreateBG(0, &setup, BGMODE_TEXT);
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
            0,
            0,
            0,
        };

        GFL_BGSystemCreateBG(1, &setup, BGMODE_TEXT);
        GFL_BGSystemClearScript(1);
        GFL_BGSystemQueueScriptLoad(1);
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
            GX_BG_CHARBASE(0x08000),
            0x4000,
            GX_BG_EXTPLTT_01,
            3,
            0,
            0,
        };

        GFL_BGSystemCreateBG(2, &setup, BGMODE_TEXT);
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
            GX_BG_CHARBASE(0x18000),
            0x8000,
            GX_BG_EXTPLTT_01,
            2,
            0,
            0,
        };

        GFL_BGSystemCreateBG(3, &setup, BGMODE_TEXT);
        GFL_BGSystemClearScript(3);
        GFL_BGSystemQueueScriptLoad(3);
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

        GFL_BGSystemCreateBG(4, &setup, BGMODE_TEXT);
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

        GFL_BGSystemCreateBG(5, &setup, BGMODE_TEXT);
        GFL_BGSystemClearScript(5);
        GFL_BGSystemQueueScriptLoad(5);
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
            GX_BG_CHARBASE(0x00000),
            0x8000,
            GX_BG_EXTPLTT_01,
            3,
            0,
            0,
        };

        GFL_BGSystemCreateBG(6, &setup, BGMODE_TEXT);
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
            GX_BG_CHARBASE(0x10000),
            0x8000,
            GX_BG_EXTPLTT_01,
            0,
            0,
            0,
        };

        GFL_BGSystemCreateBG(7, &setup, BGMODE_TEXT);
        GFL_BGSystemClearScript(7);
        GFL_BGSystemQueueScriptLoad(7);
    }
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_BG0 | GX_PLANEMASK_BG1 | GX_PLANEMASK_BG2 | GX_PLANEMASK_BG3, TRUE);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_BG0 | GX_PLANEMASK_BG1 | GX_PLANEMASK_BG2 | GX_PLANEMASK_BG3, TRUE);
}

void PokedexSearchMain_ExitBG(void) {
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_BG0 | GX_PLANEMASK_BG1 | GX_PLANEMASK_BG2 | GX_PLANEMASK_BG3, FALSE);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_BG0 | GX_PLANEMASK_BG1 | GX_PLANEMASK_BG2 | GX_PLANEMASK_BG3, FALSE);
    GFL_BGSystemReleaseBG(6);
    GFL_BGSystemReleaseBG(5);
    GFL_BGSystemReleaseBG(4);
    GFL_BGSystemReleaseBG(2);
    GFL_BGSystemReleaseBG(1);
    GFL_BGSystemReleaseBG(0);
    GFL_BGSystemFree();
}

void PokedexSearchMain_SetMainBGPriority(void) {
    GFL_BGSystemSetBGPriority(0, 1);
    GFL_BGSystemSetBGPriority(1, 0);
}

void PokedexSearchMain_SetListBGPriority(void) {
    GFL_BGSystemSetBGPriority(0, 0);
    GFL_BGSystemSetBGPriority(1, 1);
}

void PokedexSearchMain_LoadGraphics(void) {
    ArcTool *arc;
    u32 chars;
    u16 *screen;
    u32 i;

    arc = GFL_ArcSystemCreateFileHandle(ARCID_POKEDEX_GRA, HEAPID_POKEDEX_SEARCH | HEAPID_TAIL_BIT);
    GFL_G2DIOLoadArcNCLRDefault(arc, 75, PALTYPE_MAIN_BG, 0, 0xc0, HEAPID_POKEDEX_SEARCH);
    GFL_G2DIOLoadArcNCLRDefault(arc, 76, PALTYPE_SUB_BG, 0, 0xa0, HEAPID_POKEDEX_SEARCH);
    GFL_BGSystemLoadArcNCGRDynamic(arc, 83, 0, 0, FALSE, HEAPID_POKEDEX_SEARCH);
    GFL_BGSystemLoadArcNCGRStatic(arc, 83, 1, 0, 0, FALSE, HEAPID_POKEDEX_SEARCH);
    GFL_BGSystemLoadArcNCGRStatic(arc, 83, 3, 0, 0, FALSE, HEAPID_POKEDEX_SEARCH);
    GFL_BGSystemLoadArcNCGRStatic(arc, 81, 2, 0, 0, FALSE, HEAPID_POKEDEX_SEARCH);
    GFL_BGSystemLoadArcNCGRStatic(arc, 83, 5, 0, 0, FALSE, HEAPID_POKEDEX_SEARCH);
    GFL_BGSystemLoadArcNCGRStatic(arc, 82, 6, 0, 0, FALSE, HEAPID_POKEDEX_SEARCH);
    GFL_BGSystemLoadArcNCGRStatic(arc, 82, 4, 0, 0, FALSE, HEAPID_POKEDEX_SEARCH);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 97, 2, 0, 0, FALSE, HEAPID_POKEDEX_SEARCH);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 96, 4, 0, 0, FALSE, HEAPID_POKEDEX_SEARCH);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 98, 6, 0, 0, FALSE, HEAPID_POKEDEX_SEARCH);
    GFL_ArcToolFree(arc);

    // The touch bar, at the bottom of BG 0
    arc = GFL_ArcSystemCreateFileHandle(getUINarcIdx(), HEAPID_POKEDEX_SEARCH | HEAPID_TAIL_BIT);
    chars = GFL_BGSystemLoadArcNCGRDynamic(arc, AppMenuCommon_GetBarBgCharFile(), 0, 0, FALSE, HEAPID_POKEDEX_SEARCH);
    GFL_G2DIOLoadArcNCLRDefault(arc, AppMenuCommon_GetBarBgPaletteFile(), PALTYPE_MAIN_BG, 14 * 0x20, 0x20,
                                HEAPID_POKEDEX_SEARCH);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, AppMenuCommon_GetBarScreenFile(), 0, 0, 0, FALSE,
                                              HEAPID_POKEDEX_SEARCH);
    GFL_BGSystemSetScriptPaletteNumber(0, 0, TOUCHBAR_Y, 32, TOUCHBAR_HEIGHT, 14);
    GFL_BGSystemQueueScriptLoad(0);
    GFL_ArcToolFree(arc);
    screen = GFL_BGSystemIsScriptHeapExists(0);
    for (i = 0; i < 32 * TOUCHBAR_HEIGHT; i++) {
        screen[TOUCHBAR_Y * 32 + i] += chars;
    }
    GFL_BGSystemQueueScriptLoad(0);

    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, PALTYPE_MAIN_BG, 15 * 0x20, 0x20, HEAPID_POKEDEX_SEARCH);
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, PALTYPE_SUB_BG, 15 * 0x20, 0x20, HEAPID_POKEDEX_SEARCH);
}

void PokedexSearchMain_InitPaletteFade(PokedexSearchWork *work) {
    work->paletteFade = PaletteFade_Create(HEAPID_POKEDEX_SEARCH);
    PaletteFade_AllocBuffer(work->paletteFade, PALFADE_BUFFER_MAIN_BG, 0x200, HEAPID_POKEDEX_SEARCH);
    PaletteFade_AllocBuffer(work->paletteFade, PALFADE_BUFFER_SUB_BG, 0x200, HEAPID_POKEDEX_SEARCH);
    PaletteFade_AllocBuffer(work->paletteFade, PALFADE_BUFFER_MAIN_OBJ, 0x200, HEAPID_POKEDEX_SEARCH);
    PaletteFade_AllocBuffer(work->paletteFade, PALFADE_BUFFER_SUB_OBJ, 0x200, HEAPID_POKEDEX_SEARCH);
    PaletteFade_LoadFromVRAM(work->paletteFade, PALFADE_BUFFER_MAIN_BG, 0, 0x200);
    PaletteFade_LoadFromVRAM(work->paletteFade, PALFADE_BUFFER_SUB_BG, 0, 0x200);
    PaletteFade_LoadFromVRAM(work->paletteFade, PALFADE_BUFFER_MAIN_OBJ, 0, 0x200);
    PaletteFade_LoadFromVRAM(work->paletteFade, PALFADE_BUFFER_SUB_OBJ, 0, 0x200);
}

void PokedexSearchMain_ExitPaletteFade(PokedexSearchWork *work) {
    PaletteFade_FreeBuffer(work->paletteFade, PALFADE_BUFFER_MAIN_BG);
    PaletteFade_FreeBuffer(work->paletteFade, PALFADE_BUFFER_SUB_BG);
    PaletteFade_FreeBuffer(work->paletteFade, PALFADE_BUFFER_MAIN_OBJ);
    PaletteFade_FreeBuffer(work->paletteFade, PALFADE_BUFFER_SUB_OBJ);
    PaletteFade_Free(work->paletteFade);
}

// Fades everything but the touch bar and its buttons, which slide instead
void PokedexSearchMain_StartFade(PokedexSearchWork *work, u8 start, u8 end) {
    PaletteFade_StartFade(work->paletteFade, 1 << PALFADE_BUFFER_MAIN_BG, 0xbfff, -14, start, end, GX_RGB(0, 0, 0),
                          GFL_VBlankGetTCBManager());
    PaletteFade_StartFade(work->paletteFade, 1 << PALFADE_BUFFER_SUB_BG, 0x7fef, -14, start, end, GX_RGB(0, 0, 0),
                          GFL_VBlankGetTCBManager());
    PaletteFade_StartFade(work->paletteFade, 1 << PALFADE_BUFFER_MAIN_OBJ, 0xfe1f, -14, start, end, GX_RGB(0, 0, 0),
                          GFL_VBlankGetTCBManager());
    PaletteFade_StartFade(work->paletteFade, 1 << PALFADE_BUFFER_SUB_OBJ, 0xbfff, -14, start, end, GX_RGB(0, 0, 0),
                          GFL_VBlankGetTCBManager());
}

void PokedexSearchMain_SetBlend(BOOL enabled) {
    if (enabled == TRUE) {
        G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, GX_BLEND_PLANEMASK_BG3, GX_BLEND_PLANEMASK_BG2, 16, 6);
        G2x_SetBlendAlpha_(REG_DB_BLDCNT_ADDR, GX_BLEND_PLANEMASK_BG1, GX_BLEND_PLANEMASK_BG1 | GX_BLEND_PLANEMASK_BG2,
                           6, 10);
    } else {
        G2S_BlendNone();
    }
}

// The marks' windows on the top screen show the row under them unblended
void PokedexSearchMain_InitWindow(void) {
    G2S_SetWndOBJInsidePlane(GX_WND_PLANEMASK_BG0 | GX_WND_PLANEMASK_BG2 | GX_WND_PLANEMASK_BG3 | GX_WND_PLANEMASK_OBJ,
                             TRUE);
    G2S_SetWndOutsidePlane(GX_WND_PLANEMASK_BG0 | GX_WND_PLANEMASK_BG1 | GX_WND_PLANEMASK_BG2 | GX_WND_PLANEMASK_BG3 |
                               GX_WND_PLANEMASK_OBJ,
                           TRUE);
    GXS_SetVisibleWnd(GX_WNDMASK_OW);
}

void PokedexSearchMain_ExitWindow(void) {
    GXS_SetVisibleWnd(GX_WNDMASK_NONE);
}

void PokedexSearchMain_InitMessage(PokedexSearchWork *work) {
    work->messageData =
        GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_POKEDEX_SEARCH_MAIN, HEAPID_POKEDEX_SEARCH);
    work->font = GFL_FontCreate(ARCID_FONT, 0, 0, FALSE, HEAPID_POKEDEX_SEARCH);
    work->wordSet = GFL_WordSetSystemCreateDefault(HEAPID_POKEDEX_SEARCH);
    work->printQueue = PrintQueue_CreateDefault(HEAPID_POKEDEX_SEARCH);
    work->stringBuffer = GFL_StringBufCreate(0x80, HEAPID_POKEDEX_SEARCH);
}

void PokedexSearchMain_ExitMessage(PokedexSearchWork *work) {
    GFL_StringBufFree(work->stringBuffer);
    PrintQueue_Free(work->printQueue);
    GFL_WordSetSystemFree(work->wordSet);
    GFL_FontFree(work->font);
    GFL_MessageDataFree(work->messageData);
}

void PokedexSearchMain_InitBlinkAnim(PokedexSearchWork *work) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_POKEDEX_GRA, HEAPID_POKEDEX_SEARCH | HEAPID_TAIL_BIT);

    work->blinkAnim = BlinkPaletteAnim_Create(3 * 0x10, 0x10, 1, HEAPID_POKEDEX_SEARCH);
    BlinkPaletteAnim_SetPaletteBufferArcTool(work->blinkAnim, arc, 75, 2 * 0x10, 3 * 0x10);
    GFL_ArcToolFree(arc);
}

void PokedexSearchMain_ExitBlinkAnim(PokedexSearchWork *work) {
    BlinkPaletteAnim_Free(work->blinkAnim);
}

void PokedexSearchMain_InitBGWindowFrame(PokedexSearchWork *work) {
    u16 *screen = GFL_BGSystemIsScriptHeapExists(0);

    work->bgWindowFrame = BGWindowFrame_Create(2, 1, HEAPID_POKEDEX_SEARCH);
    BGWindowFrame_InitFrame(work->bgWindowFrame, 0, 0, 32, TOUCHBAR_HEIGHT);
    BGWindowFrame_SetScreen(work->bgWindowFrame, 0, &screen[TOUCHBAR_Y * 32]);
    GFL_BGSystemFillScriptArea(0, 0, 0, TOUCHBAR_Y, 32, TOUCHBAR_HEIGHT, 0);
    GFL_BGSystemQueueScriptLoad(0);
}

void PokedexSearchMain_ExitBGWindowFrame(PokedexSearchWork *work) {
    BGWindowFrame_Delete(work->bgWindowFrame);
}

void PokedexSearchMain_LoadMainScreen(PokedexSearchWork *work) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_POKEDEX_GRA, HEAPID_POKEDEX_SEARCH | HEAPID_TAIL_BIT);

    loadBGScreenToVramByFileNoReserveNegAlign(arc, 95, 0, 0, 0, FALSE, HEAPID_POKEDEX_SEARCH);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 94, 3, 0, 0, FALSE, HEAPID_POKEDEX_SEARCH);
    GFL_ArcToolFree(arc);
}

void PokedexSearchMain_LoadOrderScreen(PokedexSearchWork *work) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_POKEDEX_GRA, HEAPID_POKEDEX_SEARCH | HEAPID_TAIL_BIT);

    loadBGScreenToVramByFileNoReserveNegAlign(arc, 91, 3, 0, 0, FALSE, HEAPID_POKEDEX_SEARCH);
    GFL_ArcToolFree(arc);
}

void PokedexSearchMain_LoadInitialScreen(PokedexSearchWork *work) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_POKEDEX_GRA, HEAPID_POKEDEX_SEARCH | HEAPID_TAIL_BIT);

    loadBGScreenToVramByFileNoReserveNegAlign(arc, 90, 3, 0, 0, FALSE, HEAPID_POKEDEX_SEARCH);
    GFL_ArcToolFree(arc);
}

void PokedexSearchMain_LoadTypeScreen(PokedexSearchWork *work) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_POKEDEX_GRA, HEAPID_POKEDEX_SEARCH | HEAPID_TAIL_BIT);

    loadBGScreenToVramByFileNoReserveNegAlign(arc, 92, 3, 0, 0, FALSE, HEAPID_POKEDEX_SEARCH);
    GFL_ArcToolFree(arc);
}

void PokedexSearchMain_LoadColorScreen(PokedexSearchWork *work) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_POKEDEX_GRA, HEAPID_POKEDEX_SEARCH | HEAPID_TAIL_BIT);

    loadBGScreenToVramByFileNoReserveNegAlign(arc, 88, 3, 0, 0, FALSE, HEAPID_POKEDEX_SEARCH);
    GFL_ArcToolFree(arc);
}

void PokedexSearchMain_LoadShapeScreen(PokedexSearchWork *work) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_POKEDEX_GRA, HEAPID_POKEDEX_SEARCH | HEAPID_TAIL_BIT);

    loadBGScreenToVramByFileNoReserveNegAlign(arc, 89, 3, 0, 0, FALSE, HEAPID_POKEDEX_SEARCH);
    GFL_ArcToolFree(arc);
}

void PokedexSearchMain_LoadLoadingScreen(PokedexSearchWork *work) {
    ArcTool *arc;
    NNSG2dScreenData *screen;
    void *file;

    work->loadingScreen =
        GFL_HeapAllocate(HEAPID_POKEDEX_SEARCH, 32 * LOADING_HEIGHT * sizeof(u16), FALSE, "zknsearch_main.c", 944);
    arc = GFL_ArcSystemCreateFileHandle(ARCID_POKEDEX_GRA, HEAPID_POKEDEX_SEARCH | HEAPID_TAIL_BIT);
    file = GFL_G2DIOReadNSCRArc(arc, 93, FALSE, &screen, HEAPID_POKEDEX_SEARCH | HEAPID_TAIL_BIT);
    MIi_CpuCopy16(screen->rawData, work->loadingScreen, 32 * LOADING_HEIGHT * sizeof(u16));
    GFL_HeapFree(file);
    GFL_ArcToolFree(arc);
}

void PokedexSearchMain_FreeLoadingScreen(PokedexSearchWork *work) {
    GFL_HeapFree(work->loadingScreen);
}

void PokedexSearchMain_ShowLoading(PokedexSearchWork *work) {
    GFL_BGSystemLoadScriptAreaAll(1, work->loadingScreen, 0, LOADING_Y, 32, LOADING_HEIGHT);
    GFL_BGSystemQueueScriptLoad(1);
    PokedexSearchObj_SetAnim(work, POKEDEX_SEARCH_OBJ_RETURN, POKEDEX_SEARCH_TOUCHBAR_ANIM_RETURN_SEARCHING);
    PokedexSearchObj_SetAnim(work, POKEDEX_SEARCH_OBJ_EXIT, POKEDEX_SEARCH_TOUCHBAR_ANIM_EXIT_SEARCHING);
    if (GameData_IsShortcutRegistered(work->param->gameData, SHORTCUT_POKEDEX_SEARCH) == TRUE) {
        PokedexSearchObj_SetAnim(work, POKEDEX_SEARCH_OBJ_SHORTCUT, POKEDEX_SEARCH_TOUCHBAR_ANIM_SHORTCUT_ON_SEARCHING);
    } else {
        PokedexSearchObj_SetAnim(work, POKEDEX_SEARCH_OBJ_SHORTCUT,
                                 POKEDEX_SEARCH_TOUCHBAR_ANIM_SHORTCUT_OFF_SEARCHING);
    }
    PokedexSearchObj_SetBGPriority(work, POKEDEX_SEARCH_OBJ_RETURN, 1);
    PokedexSearchObj_SetBGPriority(work, POKEDEX_SEARCH_OBJ_EXIT, 1);
    PokedexSearchObj_SetBGPriority(work, POKEDEX_SEARCH_OBJ_SHORTCUT, 1);
}

void PokedexSearchMain_HideLoading(PokedexSearchWork *work) {
    PokedexSearchObj_SetVisible(work, POKEDEX_SEARCH_OBJ_LOADING_BAR, FALSE);
    GFL_BGSystemFillScriptArea(1, 0, 0, LOADING_Y, 32, LOADING_HEIGHT, 0);
    GFL_BGSystemQueueScriptLoad(1);
    PokedexSearchObj_SetAnim(work, POKEDEX_SEARCH_OBJ_RETURN, POKEDEX_SEARCH_TOUCHBAR_ANIM_RETURN);
    PokedexSearchObj_SetAnim(work, POKEDEX_SEARCH_OBJ_EXIT, POKEDEX_SEARCH_TOUCHBAR_ANIM_EXIT);
    if (GameData_IsShortcutRegistered(work->param->gameData, SHORTCUT_POKEDEX_SEARCH) == TRUE) {
        PokedexSearchObj_SetAnim(work, POKEDEX_SEARCH_OBJ_SHORTCUT, POKEDEX_SEARCH_TOUCHBAR_ANIM_SHORTCUT_ON);
    } else {
        PokedexSearchObj_SetAnim(work, POKEDEX_SEARCH_OBJ_SHORTCUT, POKEDEX_SEARCH_TOUCHBAR_ANIM_SHORTCUT_OFF);
    }
    PokedexSearchObj_SetBGPriority(work, POKEDEX_SEARCH_OBJ_RETURN, 0);
    PokedexSearchObj_SetBGPriority(work, POKEDEX_SEARCH_OBJ_EXIT, 0);
    PokedexSearchObj_SetBGPriority(work, POKEDEX_SEARCH_OBJ_SHORTCUT, 0);
    PokedexSearchBmp_PutStart(work);
}

void PokedexSearchMain_RequestBGOn(PokedexSearchWork *work) {
    work->bgRequest = POKEDEX_SEARCH_BG_REQUEST_ON;
}

void PokedexSearchMain_ClearPage(PokedexSearchWork *work) {
    work->bgRequest = POKEDEX_SEARCH_BG_REQUEST_OFF;
    GFL_BGSystemClearScript(1);
    GFL_BGSystemClearScript(3);
    GFL_BGSystemClearScript(5);
    GFL_BGSystemQueueScriptLoad(1);
    GFL_BGSystemQueueScriptLoad(3);
    GFL_BGSystemQueueScriptLoad(5);
    GFL_BGSystemFillScriptArea(0, 0, 0, 0, 32, TOUCHBAR_Y, 0);
    GFL_BGSystemQueueScriptLoad(0);
    GFL_BGSystemMoveBGRequest(1, BG_MOVE_SET_Y, 0);
    GFL_BGSystemMoveBGRequest(5, BG_MOVE_SET_Y, 0);
}

void PokedexSearchMain_InitFramePosition(PokedexSearchWork *work) {
    u32 i;
    s16 x, y;

    GFL_BGSystemMoveBGRequest(4, BG_MOVE_SET_Y, TOUCHBAR_SLIDE);
    GFL_BGSystemMoveBGRequest(7, BG_MOVE_SET_Y, TOUCHBAR_SLIDE);
    BGWindowFrame_Put(work->bgWindowFrame, 0, 0, TOUCHBAR_Y + TOUCHBAR_SLIDE / 8);
    BGWindowFrame_UpdateMoves(work->bgWindowFrame);
    for (i = POKEDEX_SEARCH_OBJ_RETURN; i <= POKEDEX_SEARCH_OBJ_SHORTCUT; i++) {
        PokedexSearchObj_GetPosition(work, i, &x, &y, CELL_ACTOR_SURFACE_MAIN);
        y += TOUCHBAR_SLIDE;
        PokedexSearchObj_SetPosition(work, i, x, y, CELL_ACTOR_SURFACE_MAIN);
    }
}

void PokedexSearchMain_StartFrameMove(PokedexSearchWork *work, s16 speed) {
    work->frameMoveLeft = TOUCHBAR_SLIDE;
    work->frameMoveSpeed = speed;
    BGWindowFrame_StartMove(work->bgWindowFrame, 0, 0, speed / MATH_ABS(speed), TOUCHBAR_SLIDE / MATH_ABS(speed));
}

BOOL PokedexSearchMain_UpdateFrameMove(PokedexSearchWork *work) {
    u32 i;
    s16 x, y;

    if (work->frameMoveLeft == 0) {
        return FALSE;
    }
    BGWindowFrame_UpdateMoves(work->bgWindowFrame);
    GFL_BGSystemMoveBGRequest(4, BG_MOVE_DOWN, work->frameMoveSpeed);
    GFL_BGSystemMoveBGRequest(7, BG_MOVE_DOWN, work->frameMoveSpeed);
    for (i = POKEDEX_SEARCH_OBJ_RETURN; i <= POKEDEX_SEARCH_OBJ_SHORTCUT; i++) {
        PokedexSearchObj_GetPosition(work, i, &x, &y, CELL_ACTOR_SURFACE_MAIN);
        y += work->frameMoveSpeed;
        PokedexSearchObj_SetPosition(work, i, x, y, CELL_ACTOR_SURFACE_MAIN);
    }
    work->frameMoveLeft -= MATH_ABS(work->frameMoveSpeed);
    return TRUE;
}

u32 PokedexSearchMain_ListPositionToType(PokedexSearchWork *work, u32 pos) {
    return pos;
}

u32 PokedexSearchMain_TypeToListPosition(PokedexSearchWork *work, u32 type) {
    return type;
}

u32 PokedexSearchMain_GetListPositionTypeMessage(PokedexSearchWork *work, u32 pos) {
    return sPokedexSearchTypeMsgs[pos];
}

u32 PokedexSearchMain_GetTypeMessage(PokedexSearchWork *work, u32 type) {
    return sPokedexSearchTypeMsgs[type];
}

void PokedexSearchMain_ShapeToListPosition(PokedexSearchWork *work) {
    u32 i;

    if (work->param->criteria->shape != POKEDEX_SEARCH_NONE) {
        for (i = 0; i < POKEDEX_SEARCH_SHAPE_COUNT; i++) {
            if (work->param->criteria->shape == sPokedexSearchShapeOrder[i]) {
                work->param->criteria->shape = i;
                return;
            }
        }
    }
}

void PokedexSearchMain_ListPositionToShape(PokedexSearchWork *work) {
    PokedexSearchCriteria *criteria = work->param->criteria;

    if (criteria->shape != POKEDEX_SEARCH_NONE) {
        criteria->shape = sPokedexSearchShapeOrder[criteria->shape];
    }
}
