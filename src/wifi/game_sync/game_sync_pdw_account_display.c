// The ROM names this file pdwacc_disp.c.
// The Dream World account screens' display: their BGs, a palette that cycles through blends of 15 palettes, and a
// scrolling BG 0. The name is the ROM's string, from GFL_HeapAllocate's call. Function names are ours.

#include "types.h"
#include "app/ui/ui_scene.h"
#include "constants/arc.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_graphics.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "gfl/heap/heap.h"
#include "gfl/task/task_gf_overlay.h"
#include "gfl/task/task_tcb.h"
#include "nitro/gx.h"
#include "nitro/hw.h"
#include "nitro/os.h"
#include "nnsys/g2d.h"
#include "system/ui/ui_palette_anim.h"
#include "wifi/game_sync/game_sync_pdw_account_display.h"

#define PDW_ACCOUNT_DISPLAY_ACTOR_COUNT 13
#define PDW_ACCOUNT_DISPLAY_RESOURCE_COUNT 9

// The palettes the cycle blends between, and the 4 steps of each blend
#define PDW_ACCOUNT_PALETTE_COUNT 15
#define PDW_ACCOUNT_BLEND_STEPS 4

// Palette 1's colors 4 to 10 cycle through blends of the file's palettes, a step every other frame
typedef struct {
    TCB *task;
    BOOL active;
    u16 palettes[PDW_ACCOUNT_PALETTE_COUNT][16];
    u16 blended[PDW_ACCOUNT_PALETTE_COUNT * PDW_ACCOUNT_BLEND_STEPS][16];
    s16 frame;
    u8 unk96A;
    u8 skip;
    // The BG that scrolls with the cycle
    u8 scrollBg;
    u8 unk96D[3];
} PdwAccPaletteCycle;

struct PdwAccDisplay {
    u8 unk0[8];
    PdwAccPaletteCycle cycle;
    u32 unk978;
    CellActorUnit *cellUnit;
    TCB *vblankTask;
    TCB *hblankTask;
    u32 res[PDW_ACCOUNT_DISPLAY_RESOURCE_COUNT];
    u32 unk9AC;
    CellActor *actors[PDW_ACCOUNT_DISPLAY_ACTOR_COUNT];
    HeapID heapId;
    u8 unk9E6[0x18a];
};

static void PdwAccDisplay_CreateBGs(PdwAccDisplay *disp);
static inline void PdwAccDisplay_CreateBG7(void);
static inline void PdwAccDisplay_CreateBG6(void);
static void PdwAccDisplay_VBlank(TCB *task, void *work);
static void PdwAccDisplay_LoadGraphics(PdwAccDisplay *disp);
static void PdwAccDisplay_CyclePalette(TCB *task, void *work);
static void PdwAccDisplay_DeleteActors(PdwAccDisplay *disp);

static BGSystemVRAMConfig sPdwAccVRAMConfig = {
    GX_VRAM_BG_128_A,  GX_VRAM_BGEXTPLTT_NONE,  GX_VRAM_SUB_BG_128_C,        GX_VRAM_SUB_BGEXTPLTT_NONE,
    GX_VRAM_OBJ_128_B, GX_VRAM_OBJEXTPLTT_NONE, GX_VRAM_SUB_OBJ_128_D,       GX_VRAM_SUB_OBJEXTPLTT_NONE,
    GX_VRAM_TEX_NONE,  GX_VRAM_TEXPLTT_NONE,    GX_OBJVRAMMODE_CHAR_1D_128K, GX_OBJVRAMMODE_CHAR_1D_128K,
};

static BGSystemLCDConfig sPdwAccLCDConfig = { GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BGMODE_0, GX_BG0_AS_2D };

PdwAccDisplay *PdwAccDisplay_Create(HeapID heapId) {
    PdwAccDisplay *disp = GFL_HeapAllocate(heapId, sizeof(PdwAccDisplay), TRUE, "pdwacc_disp.c", 201);

    disp->heapId = heapId;
    GFL_OvlLoad(OVERLAY_APP_UI);
    GFL_BGSystemSetEnabledBGsA(0);
    GFL_BGSystemSetEnabledBGsB(0);
    GFL_BGSystemSetDisplayLayout(1);
    GXS_DispOn();
    GX_DispOn();
    GFL_BGSystemCreate(disp->heapId);
    CellActorSystem_Create(&gCellActorSystemSetupJoinedScreens, &sPdwAccVRAMConfig, disp->heapId);
    disp->cellUnit = CellActorUnit_Create(40, 0, disp->heapId);
    GFL_BGSystemSetVRAMBanks(&sPdwAccVRAMConfig);
    GFL_BGSystemSetLCDConfig(&sPdwAccLCDConfig);
    PdwAccDisplay_CreateBGs(disp);
    PdwAccDisplay_LoadGraphics(disp);
    disp->vblankTask = GFL_VBlankTCBAdd(PdwAccDisplay_VBlank, disp, 0);
    GFL_BGSystemSetEnabledBGsB(GX_PLANEMASK_ALL);
    GFL_BGSystemSetEnabledBGsA(GX_PLANEMASK_BG0 | GX_PLANEMASK_BG1 | GX_PLANEMASK_BG3 | GX_PLANEMASK_OBJ);
    return disp;
}

void PdwAccDisplay_Main(PdwAccDisplay *disp) {
    CellActorSystem_Draw();
}

void PdwAccDisplay_Free(PdwAccDisplay *disp) {
    int i;

    PdwAccDisplay_DeleteActors(disp);
    if (disp->cycle.task != NULL) {
        GFL_TCBRemove(disp->cycle.task);
        disp->cycle.task = NULL;
        disp->cycle.active = FALSE;
    }
    for (i = 0; i < 3; i++) {
        if (disp->res[i] != 0) {
            CellActorSystem_FreePltt(disp->res[i]);
        }
    }
    for (; i < 6; i++) {
        if (disp->res[i] != 0) {
            CellActorSystem_FreeChars(disp->res[i]);
        }
    }
    for (; i < PDW_ACCOUNT_DISPLAY_RESOURCE_COUNT; i++) {
        if (disp->res[i] != 0) {
            CellActorSystem_FreeCellAnims(disp->res[i]);
        }
    }
    if (disp->hblankTask != NULL) {
        GFL_TCBRemove(disp->hblankTask);
    }
    GFL_TCBRemove(disp->vblankTask);
    CellActorUnit_Delete(disp->cellUnit);
    CellActorSystem_Delete();
    GFL_BGSystemFreeFilledChar(1, 1, 0);
    GFL_BGSystemFreeFilledChar(6, 1, 0);
    GFL_BGSystemReleaseBG(5);
    GFL_BGSystemReleaseBG(4);
    GFL_BGSystemSetBGEnabled(5, FALSE);
    GFL_BGSystemFree();
    GFL_HeapFree(disp);
    GFL_OvlUnload(OVERLAY_APP_UI);
}

static void PdwAccDisplay_CreateBGs(PdwAccDisplay *disp) {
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
        GFL_BGSystemCreateBG(0, &setup, BGMODE_TEXT);
        GFL_BGSystemSetBGEnabled(0, TRUE);
        GFL_BGSystemLoadScript(0);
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
            0x8000,
            GX_BG_EXTPLTT_01,
            1,
            GX_BG_AREAOVER_XLU,
            FALSE,
        };
        GFL_BGSystemCreateBG(1, &setup, BGMODE_TEXT);
        GFL_BGSystemSetBGEnabled(1, TRUE);
        GFL_BGSystemFillChar(1, 0, 1, 0);
        GFL_BGSystemFillScriptArea(1, 0, 0, 0, 32, 32, BGSYS_FILL_TILE_PALETTE);
        GFL_BGSystemLoadScript(1);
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
            GX_BG_CHARBASE(0x10000),
            0x8000,
            GX_BG_EXTPLTT_01,
            0,
            GX_BG_AREAOVER_XLU,
            FALSE,
        };
        GFL_BGSystemCreateBG(2, &setup, BGMODE_TEXT);
        GFL_BGSystemSetBGEnabled(2, TRUE);
        GFL_BGSystemFillScriptArea(2, 0, 0, 0, 32, 32, BGSYS_FILL_TILE_PALETTE);
        GFL_BGSystemLoadScript(2);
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
            GX_BG_CHARBASE(0x18000),
            0x8000,
            GX_BG_EXTPLTT_01,
            3,
            GX_BG_AREAOVER_XLU,
            FALSE,
        };
        GFL_BGSystemCreateBG(3, &setup, BGMODE_TEXT);
        GFL_BGSystemSetBGEnabled(3, TRUE);
        GFL_BGSystemFillChar(3, 0, 1, 0);
        GFL_BGSystemFillScriptArea(3, 0, 0, 0, 32, 32, BGSYS_FILL_TILE_PALETTE);
        GFL_BGSystemLoadScript(3);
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
            2,
            GX_BG_AREAOVER_XLU,
            FALSE,
        };
        GFL_BGSystemCreateBG(4, &setup, BGMODE_TEXT);
        GFL_BGSystemSetBGEnabled(4, TRUE);
        GFL_BGSystemLoadScript(4);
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
            0x8000,
            GX_BG_EXTPLTT_01,
            1,
            GX_BG_AREAOVER_XLU,
            FALSE,
        };
        GFL_BGSystemCreateBG(5, &setup, BGMODE_TEXT);
        GFL_BGSystemSetBGEnabled(5, TRUE);
        GFL_BGSystemFillChar(5, 0, 1, 0);
        GFL_BGSystemFillScriptArea(5, 0, 0, 0, 32, 32, BGSYS_FILL_TILE_PALETTE);
        GFL_BGSystemLoadScript(5);
    }
    PdwAccDisplay_CreateBG6();
    PdwAccDisplay_CreateBG7();
}

// BGs 6 and 7 are set up in helpers defined after PdwAccDisplay_CreateBGs, BG 7's first: a helper's setup takes
// its place in the data where the helper is defined, and this is what lays the eight setups out in the ROM's order.
static inline void PdwAccDisplay_CreateBG7(void) {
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
    GFL_BGSystemCreateBG(7, &setup, BGMODE_TEXT);
    GFL_BGSystemSetBGEnabled(7, TRUE);
    GFL_BGSystemFillChar(7, 0, 1, 0);
    GFL_BGSystemFillScriptArea(7, 0, 0, 0, 32, 32, BGSYS_FILL_TILE_PALETTE);
    GFL_BGSystemLoadScript(7);
}

static inline void PdwAccDisplay_CreateBG6(void) {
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
        0,
        GX_BG_AREAOVER_XLU,
        FALSE,
    };
    GFL_BGSystemCreateBG(6, &setup, BGMODE_TEXT);
    GFL_BGSystemSetBGEnabled(6, TRUE);
    GFL_BGSystemFillChar(6, 0, 1, 0);
    GFL_BGSystemFillScriptArea(6, 0, 0, 0, 32, 32, BGSYS_FILL_TILE_PALETTE);
    GFL_BGSystemLoadScript(6);
}

static void PdwAccDisplay_VBlank(TCB *task, void *work) {
    CellActorSystem_VBlank();
}

// Loads the palettes the cycle blends between, makes the blends and starts the cycle
static inline void PdwAccDisplay_InitCycle(PdwAccPaletteCycle *cycle, ArcTool *arc, HeapID heapId) {
    int i;
    int count = 0;
    NNSG2dPaletteData *palette;
    void *file;

    MI_CpuFill8(cycle, 0, sizeof(*cycle));
    file = GFL_G2DIOReadNCLRArc(arc, 2, &palette, heapId);
    MI_CpuCopy8(palette->pRawData, cycle->palettes, sizeof(cycle->palettes));
    MI_CpuCopy8(palette->pRawData, cycle->blended, sizeof(cycle->palettes));
    GFL_HeapFree(file);

    // Colors 4 to 10 of each palette, blended into the next in 4 steps
    for (i = 0; i < PDW_ACCOUNT_PALETTE_COUNT; i++) {
        int next = i + 1;
        fx32 fraction;
        BOOL done;

        if (next >= PDW_ACCOUNT_PALETTE_COUNT) {
            next -= PDW_ACCOUNT_PALETTE_COUNT;
        }
        fraction = 0;
        done = FALSE;
        while (TRUE) {
            int j;

            for (j = 4; j < 11; j++) {
                BlendColors(&cycle->palettes[i][j], &cycle->blended[count][j], 1, fraction >> 8,
                            cycle->palettes[next][j]);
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
    DC_FlushRange(cycle->blended, sizeof(cycle->blended));
    cycle->active = TRUE;
    cycle->task = GFL_VBlankTCBAdd(PdwAccDisplay_CyclePalette, cycle, 20);
    G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, GX_BLEND_PLANEMASK_BG0, GX_BLEND_PLANEMASK_BG3, 8, 16);
    cycle->scrollBg = 0;
}

static void PdwAccDisplay_LoadGraphics(PdwAccDisplay *disp) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_PDWACC, disp->heapId);

    GFL_G2DIOLoadArcNCLRDefault(arc, 3, PALTYPE_SUB_BG, 0, 0, disp->heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, 4, 4, 0, 0, FALSE, disp->heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 6, 4, 0, 0, FALSE, disp->heapId);
    GFL_G2DIOLoadArcNCLRDefault(arc, 3, PALTYPE_MAIN_BG, 0, 0, disp->heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, 4, 0, 0, 0, FALSE, disp->heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 5, 0, 0, 0, FALSE, disp->heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, 4, 3, 0, 0, FALSE, disp->heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 7, 3, 0, 0, FALSE, disp->heapId);
    PdwAccDisplay_InitCycle(&disp->cycle, arc, disp->heapId);
    GFL_ArcToolFree(arc);
}

static void PdwAccDisplay_CyclePalette(TCB *task, void *work) {
    PdwAccPaletteCycle *cycle = work;

    if (cycle->active) {
        cycle->skip ^= 1;
        if (!(cycle->skip & 1)) {
            GX_LoadBGPltt(&cycle->blended[cycle->frame][4], 0x20 + 4 * 2, 7 * 2);
            GXS_LoadBGPltt(&cycle->blended[cycle->frame][4], 0x20 + 4 * 2, 7 * 2);
            cycle->frame++;
            if (cycle->frame >= PDW_ACCOUNT_PALETTE_COUNT * PDW_ACCOUNT_BLEND_STEPS) {
                cycle->frame = 0;
            }
            GFL_BGSystemMoveBG(cycle->scrollBg, BG_MOVE_LEFT, 7);
        }
    }
}

static void PdwAccDisplay_DeleteActors(PdwAccDisplay *disp) {
    int i;

    for (i = 0; i < PDW_ACCOUNT_DISPLAY_ACTOR_COUNT; i++) {
        if (disp->actors[i] != NULL) {
            CellActor_Delete(disp->actors[i]);
            disp->actors[i] = NULL;
        }
    }
}
