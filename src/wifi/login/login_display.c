// The ROM names this file wifilogin_disp.c.
// The Wi-Fi login's display: its BGs, and either a palette that cycles through blends of 15 palettes with a
// scrolling BG, in the style of the Dream World account screens, or a waving BG with two actors, in the style of
// Game Sync. The name is the ROM's string, from GFL_HeapAllocate's call. Function names are ours.

#include "types.h"
#include "constants/arc.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_graphics.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "gfl/heap/heap.h"
#include "gfl/task/task_tcb.h"
#include "nitro/gx.h"
#include "nitro/hw.h"
#include "nitro/os.h"
#include "nnsys/g2d.h"
#include "system/system_sine_wave_table.h"
#include "system/ui/ui_palette_anim.h"
#include "wifi/login/login_display.h"

#define WIFILOGIN_DISPLAY_ACTOR_COUNT 5

// The palettes the cycle blends between, and the 4 steps of each blend
#define WIFILOGIN_PALETTE_COUNT 15
#define WIFILOGIN_BLEND_STEPS 4

#define WIFILOGIN_WAVE_COUNT 192

// Palette 1's colors 4 to 10 cycle through blends of the file's palettes, a step every other frame
typedef struct {
    TCB *task;
    BOOL active;
    u16 palettes[WIFILOGIN_PALETTE_COUNT][16];
    u16 blended[WIFILOGIN_PALETTE_COUNT * WIFILOGIN_BLEND_STEPS][16];
    s16 frame;
    u8 padding96A;
    u8 skip;
    // The BG that scrolls with the cycle
    u8 scrollBg;
    u8 padding96D[3];
} WifiLoginPaletteCycle;

struct WifiLoginDisplay {
    // The characters of the Game Sync style's BG 4 and BG 0
    u32 subChars;
    u32 mainChars;
    u32 style;
    HeapID heapId;
    WifiLoginPaletteCycle cycle;
    CellActorUnit *cellUnit;
    TCB *vblankTask;
    TCB *hblankTask;
    u32 palette;
    u32 chars;
    u32 cellAnims;
    u32 padding998;
    CellActor *actors[WIFILOGIN_DISPLAY_ACTOR_COUNT];
    u8 padding9B0[0x14];
    // The palette fade-in flag, set once the net session starts
    u32 paletteFlag;
    s16 waveOffset;
    s16 wave[WIFILOGIN_WAVE_COUNT];
    // The Game Sync style's scroll of BGs 7 and 2, 0 for none
    s16 scrollX;
    u8 paddingB4C[0x970];
};

static void WifiLoginDisplay_CreatePdwAccMainBGs(WifiLoginDisplay *disp, u32 bg);
static void WifiLoginDisplay_CreateGameSyncMainBGs(WifiLoginDisplay *disp, u32 bg);
static void WifiLoginDisplay_CreatePdwAccSubBGs(WifiLoginDisplay *disp, u32 bg);
static void WifiLoginDisplay_CreateGameSyncSubBGs(WifiLoginDisplay *disp, u32 bg);
static void WifiLoginDisplay_LoadPdwAccGraphics(WifiLoginDisplay *disp);
static void WifiLoginDisplay_CyclePalette(TCB *task, void *work);
static void WifiLoginDisplay_LoadGameSyncGraphics(WifiLoginDisplay *disp);
static void WifiLoginDisplay_InitCellActor(WifiLoginDisplay *disp);
static void WifiLoginDisplay_UpdateWave(WifiLoginDisplay *disp);
static void WifiLoginDisplay_FreeCellActor(WifiLoginDisplay *disp);
static void WifiLoginDisplay_HBlank(TCB *task, void *work);
static void WifiLoginDisplay_VBlank(TCB *task, void *work);

static BGSystemVRAMConfig sWifiLoginDisplayVRAMConfig = {
    GX_VRAM_BG_128_A,  GX_VRAM_BGEXTPLTT_NONE,  GX_VRAM_SUB_BG_128_C,        GX_VRAM_SUB_BGEXTPLTT_NONE,
    GX_VRAM_OBJ_128_B, GX_VRAM_OBJEXTPLTT_NONE, GX_VRAM_SUB_OBJ_128_D,       GX_VRAM_SUB_OBJEXTPLTT_NONE,
    GX_VRAM_TEX_NONE,  GX_VRAM_TEXPLTT_NONE,    GX_OBJVRAMMODE_CHAR_1D_128K, GX_OBJVRAMMODE_CHAR_1D_128K,
};

static BGSystemLCDConfig sWifiLoginDisplayLCDConfig = { GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BGMODE_0, GX_BG0_AS_2D };

WifiLoginDisplay *WifiLoginDisplay_Create(HeapID heapId, u32 style, u32 unused) {
    WifiLoginDisplay *disp = GFL_HeapAllocate(heapId, sizeof(WifiLoginDisplay), TRUE, "wifilogin_disp.c", 146);

    disp->heapId = heapId;
    disp->style = style;
    GFL_BGSystemSetEnabledBGsA(0);
    GFL_BGSystemSetEnabledBGsB(0);
    G2_BlendNone();
    GFL_BGSystemSetDisplayLayout(1);
    GXS_DispOn();
    GX_DispOn();
    GFL_BGSystemCreate(disp->heapId);
    GFL_BGSystemSetVRAMBanks(&sWifiLoginDisplayVRAMConfig);
    GFL_BGSystemSetLCDConfig(&sWifiLoginDisplayLCDConfig);
    switch (disp->style) {
    case WIFILOGIN_DISPLAY_STYLE_GAME_SYNC:
        WifiLoginDisplay_CreateGameSyncMainBGs(disp, 0);
        WifiLoginDisplay_CreateGameSyncSubBGs(disp, 4);
        WifiLoginDisplay_InitCellActor(disp);
        WifiLoginDisplay_LoadGameSyncGraphics(disp);
        break;
    case WIFILOGIN_DISPLAY_STYLE_PDW_ACCOUNT:
        WifiLoginDisplay_CreatePdwAccMainBGs(disp, 0);
        WifiLoginDisplay_CreatePdwAccSubBGs(disp, 4);
        WifiLoginDisplay_LoadPdwAccGraphics(disp);
        break;
    }
    GFL_BGSystemSetEnabledBGsB(GX_PLANEMASK_ALL);
    GFL_BGSystemSetEnabledBGsA(GX_PLANEMASK_ALL);
    return disp;
}

void WifiLoginDisplay_Main(WifiLoginDisplay *disp) {
    if (disp->style == WIFILOGIN_DISPLAY_STYLE_GAME_SYNC) {
        WifiLoginDisplay_UpdateWave(disp);
    }
}

void WifiLoginDisplay_Free(WifiLoginDisplay *disp) {
    if (disp->style == WIFILOGIN_DISPLAY_STYLE_GAME_SYNC) {
        WifiLoginDisplay_FreeCellActor(disp);
    } else if (disp->cycle.task != NULL) {
        GFL_TCBRemove(disp->cycle.task);
        disp->cycle.task = NULL;
        disp->cycle.active = FALSE;
    }
    GFL_BGSystemFreeFilledChar(5, 1, 0);
    GFL_BGSystemFreeFilledChar(6, 1, 0);
    GFL_BGSystemReleaseBG(5);
    GFL_BGSystemReleaseBG(4);
    GFL_BGSystemSetBGEnabled(5, FALSE);
    GFL_BGSystemFree();
    GFL_HeapFree(disp);
}

static void WifiLoginDisplay_CreatePdwAccMainBGs(WifiLoginDisplay *disp, u32 bg) {
    {
        BGSetup setup = {
            0,
            0,
            0x1000,
            0,
            BGRES_512x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE(0xf800),
            GX_BG_CHARBASE(0x00000),
            0x8000,
            GX_BG_EXTPLTT_01,
            2,
            GX_BG_AREAOVER_XLU,
            FALSE,
        };
        GFL_BGSystemCreateBG(bg, &setup, BGMODE_TEXT);
        GFL_BGSystemSetBGEnabled(bg, TRUE);
        GFL_BGSystemLoadScript(bg);
    }
    {
        u32 bg1 = bg + 1;
        BGSetup setup = {
            0,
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
            FALSE,
        };
        GFL_BGSystemCreateBG(bg1, &setup, BGMODE_TEXT);
        GFL_BGSystemSetBGEnabled(bg1, TRUE);
        GFL_BGSystemFillChar(bg1, 0, 1, 0);
        GFL_BGSystemFillScriptArea(bg1, 0, 0, 0, 32, 32, BGSYS_FILL_TILE_PALETTE);
        GFL_BGSystemLoadScript(bg1);
    }
    {
        u32 bg2 = bg + 2;
        BGSetup setup = {
            0,
            0,
            0x800,
            0,
            BGRES_256x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE(0xe000),
            GX_BG_CHARBASE(0x10000),
            0x8000,
            GX_BG_EXTPLTT_01,
            1,
            GX_BG_AREAOVER_XLU,
            FALSE,
        };
        GFL_BGSystemCreateBG(bg2, &setup, BGMODE_TEXT);
        GFL_BGSystemSetBGEnabled(bg2, TRUE);
        GFL_BGSystemFillScriptArea(bg2, 0, 0, 0, 32, 32, BGSYS_FILL_TILE_PALETTE);
        GFL_BGSystemLoadScript(bg2);
    }
    {
        u32 bg3 = bg + 3;
        BGSetup setup = {
            0,
            0,
            0x800,
            0,
            BGRES_256x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE(0xe800),
            GX_BG_CHARBASE(0x18000),
            0x8000,
            GX_BG_EXTPLTT_01,
            3,
            GX_BG_AREAOVER_XLU,
            FALSE,
        };
        GFL_BGSystemCreateBG(bg3, &setup, BGMODE_TEXT);
        GFL_BGSystemSetBGEnabled(bg3, TRUE);
        GFL_BGSystemFillChar(bg3, 0, 1, 0);
        GFL_BGSystemFillScriptArea(bg3, 0, 0, 0, 32, 32, BGSYS_FILL_TILE_PALETTE);
        GFL_BGSystemLoadScript(bg3);
    }
}

static void WifiLoginDisplay_CreateGameSyncMainBGs(WifiLoginDisplay *disp, u32 bg) {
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
            3,
            GX_BG_AREAOVER_XLU,
            FALSE,
        };
        GFL_BGSystemCreateBG(bg, &setup, BGMODE_TEXT);
        GFL_BGSystemSetBGEnabled(bg, TRUE);
        GFL_BGSystemLoadScript(bg);
    }
    {
        u32 bg1 = bg + 1;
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
            2,
            GX_BG_AREAOVER_XLU,
            FALSE,
        };
        GFL_BGSystemCreateBG(bg1, &setup, BGMODE_TEXT);
        GFL_BGSystemSetBGEnabled(bg1, TRUE);
        GFL_BGSystemLoadScript(bg1);
    }
    {
        u32 bg2 = bg + 2;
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
            1,
            GX_BG_AREAOVER_XLU,
            FALSE,
        };
        GFL_BGSystemCreateBG(bg2, &setup, BGMODE_TEXT);
        GFL_BGSystemSetBGEnabled(bg2, TRUE);
        GFL_BGSystemLoadScript(bg2);
    }
    {
        u32 bg3 = bg + 3;
        BGSetup setup = {
            0,
            0,
            0x800,
            0,
            BGRES_256x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE(0xe800),
            GX_BG_CHARBASE(0x18000),
            0x8000,
            GX_BG_EXTPLTT_01,
            0,
            GX_BG_AREAOVER_XLU,
            FALSE,
        };
        GFL_BGSystemCreateBG(bg3, &setup, BGMODE_TEXT);
        GFL_BGSystemSetBGEnabled(bg3, TRUE);
        GFL_BGSystemFillChar(bg3, 0, 1, 0);
        GFL_BGSystemFillScriptArea(bg3, 0, 0, 0, 32, 32, BGSYS_FILL_TILE_PALETTE);
        GFL_BGSystemLoadScript(bg3);
    }
}

static void WifiLoginDisplay_CreatePdwAccSubBGs(WifiLoginDisplay *disp, u32 bg) {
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
            2,
            GX_BG_AREAOVER_XLU,
            FALSE,
        };
        GFL_BGSystemCreateBG(bg, &setup, BGMODE_TEXT);
        GFL_BGSystemSetBGEnabled(bg, TRUE);
        GFL_BGSystemLoadScript(bg);
    }
    {
        u32 bg1 = bg + 1;
        BGSetup setup = {
            0,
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
            FALSE,
        };
        GFL_BGSystemCreateBG(bg1, &setup, BGMODE_TEXT);
        GFL_BGSystemSetBGEnabled(bg1, TRUE);
        GFL_BGSystemFillChar(bg1, 0, 1, 0);
        GFL_BGSystemFillScriptArea(bg1, 0, 0, 0, 32, 32, BGSYS_FILL_TILE_PALETTE);
        GFL_BGSystemLoadScript(bg1);
    }
    {
        u32 bg2 = bg + 2;
        BGSetup setup = {
            0,
            0,
            0x800,
            0,
            BGRES_256x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE(0xe000),
            GX_BG_CHARBASE(0x10000),
            0x8000,
            GX_BG_EXTPLTT_01,
            1,
            GX_BG_AREAOVER_XLU,
            FALSE,
        };
        GFL_BGSystemCreateBG(bg2, &setup, BGMODE_TEXT);
        GFL_BGSystemSetBGEnabled(bg2, TRUE);
        GFL_BGSystemFillChar(bg2, 0, 1, 0);
        GFL_BGSystemFillScriptArea(bg2, 0, 0, 0, 32, 32, BGSYS_FILL_TILE_PALETTE);
        GFL_BGSystemLoadScript(bg2);
    }
    {
        u32 bg3 = bg + 3;
        BGSetup setup = {
            0,
            0,
            0x800,
            0,
            BGRES_256x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE(0xe800),
            GX_BG_CHARBASE(0x18000),
            0x8000,
            GX_BG_EXTPLTT_01,
            3,
            GX_BG_AREAOVER_XLU,
            FALSE,
        };
        GFL_BGSystemCreateBG(bg3, &setup, BGMODE_TEXT);
        GFL_BGSystemSetBGEnabled(bg3, TRUE);
        GFL_BGSystemFillChar(bg3, 0, 1, 0);
        GFL_BGSystemFillScriptArea(bg3, 0, 0, 0, 32, 32, BGSYS_FILL_TILE_PALETTE);
        GFL_BGSystemLoadScript(bg3);
    }
}

static void WifiLoginDisplay_CreateGameSyncSubBGs(WifiLoginDisplay *disp, u32 bg) {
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
            0x10000,
            GX_BG_EXTPLTT_01,
            3,
            GX_BG_AREAOVER_XLU,
            FALSE,
        };
        GFL_BGSystemCreateBG(bg, &setup, BGMODE_TEXT);
        GFL_BGSystemSetBGEnabled(bg, TRUE);
        GFL_BGSystemLoadScript(bg);
    }
    {
        u32 bg1 = bg + 1;
        BGSetup setup = {
            0,
            0,
            0x800,
            0,
            BGRES_256x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE(0xf000),
            GX_BG_CHARBASE(0x10000),
            0x8000,
            GX_BG_EXTPLTT_01,
            0,
            GX_BG_AREAOVER_XLU,
            FALSE,
        };
        GFL_BGSystemCreateBG(bg1, &setup, BGMODE_TEXT);
        GFL_BGSystemSetBGEnabled(bg1, TRUE);
        GFL_BGSystemFillChar(bg1, 0, 1, 0);
        GFL_BGSystemFillScriptArea(bg1, 0, 0, 0, 32, 32, BGSYS_FILL_TILE_PALETTE);
        GFL_BGSystemLoadScript(bg1);
    }
    {
        u32 bg2 = bg + 2;
        BGSetup setup = {
            0,
            0,
            0x800,
            0,
            BGRES_256x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE(0xe000),
            GX_BG_CHARBASE(0x00000),
            0x10000,
            GX_BG_EXTPLTT_01,
            2,
            GX_BG_AREAOVER_XLU,
            FALSE,
        };
        GFL_BGSystemCreateBG(bg2, &setup, BGMODE_TEXT);
        GFL_BGSystemSetBGEnabled(bg2, TRUE);
        GFL_BGSystemLoadScript(bg2);
    }
    {
        u32 bg3 = bg + 3;
        BGSetup setup = {
            0,
            0,
            0x800,
            0,
            BGRES_256x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE(0xe800),
            GX_BG_CHARBASE(0x00000),
            0x10000,
            GX_BG_EXTPLTT_01,
            1,
            GX_BG_AREAOVER_XLU,
            FALSE,
        };
        GFL_BGSystemCreateBG(bg3, &setup, BGMODE_TEXT);
        GFL_BGSystemSetBGEnabled(bg3, TRUE);
        GFL_BGSystemLoadScript(bg3);
    }
}

// Loads the palettes the cycle blends between, makes the blends and starts the cycle
static inline void WifiLoginDisplay_InitCycle(WifiLoginDisplay *disp, ArcTool *arc, HeapID heapId) {
    int i;
    int count = 0;
    NNSG2dPaletteData *palette;
    void *file;

    MI_CpuFill8(&disp->cycle, 0, sizeof(disp->cycle));
    file = GFL_G2DIOReadNCLRArc(arc, 2, &palette, heapId);
    MI_CpuCopy8(palette->pRawData, disp->cycle.palettes, sizeof(disp->cycle.palettes));
    MI_CpuCopy8(palette->pRawData, disp->cycle.blended, sizeof(disp->cycle.palettes));
    GFL_HeapFree(file);

    // Colors 4 to 10 of each palette, blended into the next in 4 steps
    for (i = 0; i < WIFILOGIN_PALETTE_COUNT; i++) {
        int next = i + 1;
        fx32 fraction;
        BOOL done;

        if (next >= WIFILOGIN_PALETTE_COUNT) {
            next -= WIFILOGIN_PALETTE_COUNT;
        }
        fraction = 0;
        done = FALSE;
        while (TRUE) {
            int j;

            for (j = 4; j < 11; j++) {
                BlendColors(&disp->cycle.palettes[i][j], &disp->cycle.blended[count][j], 1, fraction >> 8,
                            disp->cycle.palettes[next][j]);
            }
            count++;
            if (done == TRUE) {
                break;
            }
            fraction += FX32_ONE * 6 / 16;
            if (fraction >= FX32_ONE) {
                fraction = FX32_ONE;
                done = TRUE;
            }
        }
    }
    DC_FlushRange(disp->cycle.blended, sizeof(disp->cycle.blended));
    disp->cycle.active = TRUE;
    disp->cycle.task = GFL_VBlankTCBAdd(WifiLoginDisplay_CyclePalette, &disp->cycle, 20);
    G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, GX_BLEND_PLANEMASK_BG0, GX_BLEND_PLANEMASK_BG3, 8, 16);
    disp->cycle.scrollBg = 0;
}

static void WifiLoginDisplay_LoadPdwAccGraphics(WifiLoginDisplay *disp) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_PDWACC, disp->heapId);

    GFL_G2DIOLoadArcNCLRDefault(arc, 3, PALTYPE_SUB_BG, 0, 0, disp->heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, 4, 4, 0, 0, FALSE, disp->heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 6, 4, 0, 0, FALSE, disp->heapId);
    GFL_G2DIOLoadArcNCLRDefault(arc, 3, PALTYPE_MAIN_BG, 0, 0, disp->heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, 4, 0, 0, 0, FALSE, disp->heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 5, 0, 0, 0, FALSE, disp->heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, 4, 3, 0, 0, FALSE, disp->heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 7, 3, 0, 0, FALSE, disp->heapId);
    WifiLoginDisplay_InitCycle(disp, arc, disp->heapId);
    GFL_ArcToolFree(arc);
}

static void WifiLoginDisplay_CyclePalette(TCB *task, void *work) {
    WifiLoginPaletteCycle *cycle = work;

    if (cycle->active) {
        cycle->skip ^= 1;
        if (!(cycle->skip & 1)) {
            GX_LoadBGPltt(&cycle->blended[cycle->frame][4], 0x20 + 4 * 2, 7 * 2);
            GXS_LoadBGPltt(&cycle->blended[cycle->frame][4], 0x20 + 4 * 2, 7 * 2);
            cycle->frame++;
            if (cycle->frame >= WIFILOGIN_PALETTE_COUNT * WIFILOGIN_BLEND_STEPS) {
                cycle->frame = 0;
            }
            GFL_BGSystemMoveBG(cycle->scrollBg, BG_MOVE_LEFT, 7);
        }
    }
}

static void WifiLoginDisplay_LoadGameSyncGraphics(WifiLoginDisplay *disp) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_GSYNC, disp->heapId);
    CellActorSetup setup0;
    CellActorSetup setup1;

    GFL_G2DIOLoadArcNCLRDefault(arc, 0, PALTYPE_SUB_BG, 0, 0, disp->heapId);
    disp->subChars = GFL_BGSystemLoadArcNCGRDynamic(arc, 7, 4, 0, FALSE, disp->heapId);
    GFL_G2DIOLoadNSCRSync(arc, 18, 4, 0, (u16)disp->subChars, 0, FALSE, disp->heapId);
    GFL_G2DIOLoadNSCRSync(arc, 19, 6, 0, (u16)disp->subChars, 0, FALSE, disp->heapId);
    GFL_G2DIOLoadNSCRSync(arc, 20, 7, 0, (u16)disp->subChars, 0, FALSE, disp->heapId);
    GFL_G2DIOLoadArcNCLRDefault(arc, 0, PALTYPE_MAIN_BG, 0, 0, disp->heapId);
    disp->mainChars = GFL_BGSystemLoadArcNCGRDynamic(arc, 6, 0, 0, FALSE, disp->heapId);
    GFL_G2DIOLoadNSCRSync(arc, 15, 0, 0, (u16)disp->mainChars, 0, FALSE, disp->heapId);
    GFL_G2DIOLoadNSCRSync(arc, 16, 1, 0, (u16)disp->mainChars, 0, FALSE, disp->heapId);
    GFL_G2DIOLoadNSCRSync(arc, 17, 2, 0, (u16)disp->mainChars, 0, FALSE, disp->heapId);
    disp->chars = CellActorSystem_LoadChars(arc, 9, FALSE, CELL_ACTOR_VRAM_SUB, disp->heapId);
    disp->palette = CellActorSystem_LoadPlttRange(arc, 3, CELL_ACTOR_VRAM_SUB, 0, 0, 3, disp->heapId);
    disp->cellAnims = CellActorSystem_LoadCellAnims(arc, 12, 25, disp->heapId);
    GFL_ArcToolFree(arc);

    setup0.x = 128;
    setup0.y = 96;
    setup0.sequence = 10;
    setup0.priority = 0;
    setup0.bgPriority = 2;
    disp->actors[0] = CellActor_Create(disp->cellUnit, disp->chars, disp->palette, disp->cellAnims, &setup0,
                                       CELL_ACTOR_SURFACE_SUB, disp->heapId);
    CellActor_SetAutoAnim(disp->actors[0], TRUE);
    CellActor_SetVisible(disp->actors[0], TRUE);

    setup1.x = 128;
    setup1.y = 96;
    setup1.sequence = 11;
    setup1.priority = 1;
    setup1.bgPriority = 2;
    disp->actors[1] = CellActor_Create(disp->cellUnit, disp->chars, disp->palette, disp->cellAnims, &setup1,
                                       CELL_ACTOR_SURFACE_SUB, disp->heapId);
    CellActor_SetAutoAnim(disp->actors[1], TRUE);
    CellActor_SetVisible(disp->actors[1], TRUE);

    G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, GX_BLEND_PLANEMASK_BG2, GX_BLEND_PLANEMASK_BG0 | GX_BLEND_PLANEMASK_BG1, 6, 16);
    G2x_SetBlendAlpha_(REG_DB_BLDCNT_ADDR, GX_BLEND_PLANEMASK_BG3,
                       GX_BLEND_PLANEMASK_BG0 | GX_BLEND_PLANEMASK_BG2 | GX_BLEND_PLANEMASK_OBJ, 6, 16);
    disp->hblankTask = GFL_HBlankTCBAdd(WifiLoginDisplay_HBlank, disp, 0);
    SineWaveTable_Make(disp->wave, WIFILOGIN_WAVE_COUNT, 0x5b0, 0x1800);
    disp->scrollX = 10;
}

static void WifiLoginDisplay_InitCellActor(WifiLoginDisplay *disp) {
    CellActorSystem_Create(&gCellActorSystemSetupSplitScreens, &sWifiLoginDisplayVRAMConfig, disp->heapId);
    disp->cellUnit = CellActorUnit_Create(40, 0, disp->heapId);
    disp->vblankTask = GFL_VBlankTCBAdd(WifiLoginDisplay_VBlank, disp, 0);
}

static void WifiLoginDisplay_UpdateWave(WifiLoginDisplay *disp) {
    disp->waveOffset++;
    if (disp->waveOffset >= WIFILOGIN_WAVE_COUNT) {
        disp->waveOffset = 0;
    }
    if (disp->scrollX != 0) {
        disp->scrollX++;
        if (disp->scrollX >= 0x101) {
            disp->scrollX = 1;
        }
    }
    CellActorSystem_Draw();
}

static void WifiLoginDisplay_FreeCellActor(WifiLoginDisplay *disp) {
    int i;

    for (i = 0; i < WIFILOGIN_DISPLAY_ACTOR_COUNT; i++) {
        if (disp->actors[i] != NULL) {
            CellActor_Delete(disp->actors[i]);
            disp->actors[i] = NULL;
        }
    }
    CellActorSystem_FreePltt(disp->palette);
    CellActorSystem_FreeChars(disp->chars);
    CellActorSystem_FreeCellAnims(disp->cellAnims);
    if (disp->hblankTask != NULL) {
        GFL_TCBRemove(disp->hblankTask);
    }
    GFL_TCBRemove(disp->vblankTask);
    CellActorUnit_Delete(disp->cellUnit);
    CellActorSystem_Delete();
}

// Offsets BG 1 of the main screen and BG 2 of the sub screen by the wave, a line at a time
static void WifiLoginDisplay_HBlank(TCB *task, void *work) {
    WifiLoginDisplay *disp = work;
    int line = (reg_GX_VCOUNT + (disp->waveOffset + 1)) % WIFILOGIN_WAVE_COUNT;

    if (reg_GX_DISPSTAT & REG_GX_DISPSTAT_HBLK_MASK) {
        reg_G2_BG1OFS = disp->wave[line] & REG_G2_BG0OFS_HOFFSET_MASK;
        reg_G2S_DB_BG2OFS = disp->wave[line] & REG_G2_BG0OFS_HOFFSET_MASK;
    }
}

static void WifiLoginDisplay_VBlank(TCB *task, void *work) {
    WifiLoginDisplay *disp = work;

    if (disp->scrollX > 0) {
        GFL_BGSystemMoveBG(7, BG_MOVE_SET_X, disp->scrollX - 1);
        GFL_BGSystemMoveBG(2, BG_MOVE_SET_X, disp->scrollX - 1);
    }
    CellActorSystem_VBlank();
}

void WifiLoginDisplay_SetPaletteFlag(WifiLoginDisplay *disp) {
    disp->paletteFlag = TRUE;
}

void WifiLoginDisplay_ResetBlend(WifiLoginDisplay *disp) {
    switch (disp->style) {
    case WIFILOGIN_DISPLAY_STYLE_GAME_SYNC:
        G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, GX_BLEND_PLANEMASK_BG2, GX_BLEND_PLANEMASK_BG0 | GX_BLEND_PLANEMASK_BG1, 6,
                           16);
        G2x_SetBlendAlpha_(REG_DB_BLDCNT_ADDR, GX_BLEND_PLANEMASK_BG3,
                           GX_BLEND_PLANEMASK_BG0 | GX_BLEND_PLANEMASK_BG2 | GX_BLEND_PLANEMASK_OBJ, 6, 16);
        break;
    case WIFILOGIN_DISPLAY_STYLE_PDW_ACCOUNT:
        G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, GX_BLEND_PLANEMASK_BG0, GX_BLEND_PLANEMASK_BG3, 8, 16);
        break;
    }
}
