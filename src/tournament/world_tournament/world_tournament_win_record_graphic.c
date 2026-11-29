// The ROM names this file win_record_graphic.c.
#include "types.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "gfl/heap/heap.h"
#include "gfl/task/task_tcb.h"
#include "nitro/gx.h"
#include "system/ui/ui_gf_font.h"
#include "tournament/world_tournament/world_tournament_win_record_graphic.h"

// The BGs and cell actors of the Pokémon World Tournament's win record, named after the ROM's "win_record_graphic.c".
// The names are ours

typedef struct {
    u32 unused;
} WinRecordBG;

typedef struct {
    CellActorUnit *unit;
} WinRecordCellActor;

struct WinRecordGraphic {
    WinRecordBG bg;
    WinRecordCellActor cellActor;
    u32 unused;
    TCB *vblankTask;
};

typedef struct {
    u32 bg;
    BGSetup setup;
    u32 mode;
    u32 enabled;
} WinRecordBGSetup;

static void WinRecordGraphic_VBlank(TCB *tcb, void *data);
static void WinRecordGraphic_BGInit(WinRecordBG *bg, HeapID heapId);
static void WinRecordGraphic_BGExit(WinRecordBG *bg);
static void WinRecordGraphic_BGMain(WinRecordBG *bg);
static void WinRecordGraphic_BGVBlank(WinRecordBG *bg);
static void WinRecordGraphic_CellActorInit(WinRecordCellActor *cellActor, const BGSystemVRAMConfig *vramConfig,
                                           HeapID heapId);
static void WinRecordGraphic_CellActorExit(WinRecordCellActor *cellActor);
static void WinRecordGraphic_CellActorMain(WinRecordCellActor *cellActor);
static void WinRecordGraphic_CellActorVBlank(WinRecordCellActor *cellActor);
static CellActorUnit *WinRecordGraphic_CellActorGetUnit(WinRecordCellActor *cellActor);

static const BGSystemLCDConfig sWinRecordLCDConfig = { GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BGMODE_0, GX_BG0_AS_2D };

static const CellActorSystemSetup sWinRecordCellActorSetup = {
    0, 0, 0, 512, 4, 124, 4, 124, 0, 32, 32, 32, 32, 16, 16
};

static const BGSystemVRAMConfig sWinRecordVRAMConfig = {
    GX_VRAM_BG_128_A,  GX_VRAM_BGEXTPLTT_NONE,  GX_VRAM_SUB_BG_128_C,        GX_VRAM_SUB_BGEXTPLTT_NONE,
    GX_VRAM_OBJ_128_B, GX_VRAM_OBJEXTPLTT_NONE, GX_VRAM_SUB_OBJ_128_D,       GX_VRAM_SUB_OBJEXTPLTT_NONE,
    GX_VRAM_TEX_NONE,  GX_VRAM_TEXPLTT_NONE,    GX_OBJVRAMMODE_CHAR_1D_128K, GX_OBJVRAMMODE_CHAR_1D_32K,
};

static const WinRecordBGSetup sWinRecordBGSetups[] = {
    { 0,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x0000), GX_BG_CHARBASE(0x04000), 0x8000,
        GX_BG_EXTPLTT_01, 0, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT,
      TRUE },
    { 1,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x0800), GX_BG_CHARBASE(0x08000), 0x8000,
        GX_BG_EXTPLTT_01, 1, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT,
      TRUE },
    { 2,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x1000), GX_BG_CHARBASE(0x10000), 0x8000,
        GX_BG_EXTPLTT_01, 2, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT,
      TRUE },
    { 3,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x1800), GX_BG_CHARBASE(0x18000), 0x8000,
        GX_BG_EXTPLTT_01, 3, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT,
      TRUE },
    { 4,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x0000), GX_BG_CHARBASE(0x04000), 0x4000,
        GX_BG_EXTPLTT_01, 0, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT,
      TRUE },
    { 5,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x0800), GX_BG_CHARBASE(0x08000), 0x8000,
        GX_BG_EXTPLTT_01, 1, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT,
      TRUE },
    { 6,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x1000), GX_BG_CHARBASE(0x10000), 0x8000,
        GX_BG_EXTPLTT_01, 2, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT,
      TRUE },
    { 7,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x1800), GX_BG_CHARBASE(0x18000), 0x8000,
        GX_BG_EXTPLTT_01, 3, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT,
      TRUE },
};

WinRecordGraphic *WinRecordGraphic_Create(u32 layout, HeapID heapId) {
    WinRecordGraphic *graphic = GFL_HeapAllocate(heapId, sizeof(WinRecordGraphic), FALSE, "win_record_graphic.c", 450);

    MI_CpuFill8(graphic, 0, sizeof(WinRecordGraphic));
    G2_BlendNone();
    G2S_BlendNone();
    GX_SetVisibleWnd(GX_WNDMASK_NONE);
    GXS_SetVisibleWnd(GX_WNDMASK_NONE);
    GFL_BGSystemInitVRAM(GX_VRAM_NONE);
    GFL_BGSystemSetVRAMBanks(&sWinRecordVRAMConfig);
    GFL_BGSystemSetDisplayLayout(layout);
    GFL_BGSystemEnableEngines();
    GFL_BGSystemDisableAllA();
    GFL_BGSystemDisableAllB();
    GFL_TextRndInitColorIndexLUT();
    WinRecordGraphic_BGInit(&graphic->bg, heapId);
    WinRecordGraphic_CellActorInit(&graphic->cellActor, &sWinRecordVRAMConfig, heapId);
    graphic->vblankTask = GFL_VBlankTCBAdd(WinRecordGraphic_VBlank, graphic, 0);
    return graphic;
}

void WinRecordGraphic_Delete(WinRecordGraphic *graphic) {
    GFL_TCBRemove(graphic->vblankTask);
    WinRecordGraphic_CellActorExit(&graphic->cellActor);
    WinRecordGraphic_BGExit(&graphic->bg);
    GFL_TextRndResetColorIndexLUT();
    G2_BlendNone();
    G2S_BlendNone();
    GX_SetVisibleWnd(GX_WNDMASK_NONE);
    GXS_SetVisibleWnd(GX_WNDMASK_NONE);
    MI_CpuFill8(graphic, 0, sizeof(WinRecordGraphic));
    GFL_HeapFree(graphic);
}

void WinRecordGraphic_Main(WinRecordGraphic *graphic) {
    WinRecordGraphic_CellActorMain(&graphic->cellActor);
    WinRecordGraphic_BGMain(&graphic->bg);
}

void WinRecordGraphic_Begin3D(WinRecordGraphic *graphic) {
}

void WinRecordGraphic_End3D(WinRecordGraphic *graphic) {
}

CellActorUnit *WinRecordGraphic_GetCellActorUnit(WinRecordGraphic *graphic) {
    return WinRecordGraphic_CellActorGetUnit(&graphic->cellActor);
}

static void WinRecordGraphic_VBlank(TCB *tcb, void *data) {
    WinRecordGraphic *graphic = data;

    WinRecordGraphic_BGVBlank(&graphic->bg);
    WinRecordGraphic_CellActorVBlank(&graphic->cellActor);
}

static void WinRecordGraphic_BGInit(WinRecordBG *bg, HeapID heapId) {
    u32 i;

    MI_CpuFill8(bg, 0, sizeof(WinRecordBG));
    GFL_BGSystemCreate(heapId);
    BmpWindow_InitAllocator(heapId);
    GFL_BGSystemSetLCDConfig(&sWinRecordLCDConfig);
    for (i = 0; i < NELEMS(sWinRecordBGSetups); i++) {
        GFL_BGSystemCreateBG(sWinRecordBGSetups[i].bg, &sWinRecordBGSetups[i].setup, sWinRecordBGSetups[i].mode);
        GFL_BGSystemClearBG(sWinRecordBGSetups[i].bg);
        GFL_BGSystemSetBGEnabled(sWinRecordBGSetups[i].bg, sWinRecordBGSetups[i].enabled);
    }
}

static void WinRecordGraphic_BGExit(WinRecordBG *bg) {
    u32 i;

    for (i = 0; i < NELEMS(sWinRecordBGSetups); i++) {
        GFL_BGSystemReleaseBG(sWinRecordBGSetups[i].bg);
    }
    BmpWindow_FreeAllocator();
    GFL_BGSystemFree();
    MI_CpuFill8(bg, 0, sizeof(WinRecordBG));
}

static void WinRecordGraphic_BGMain(WinRecordBG *bg) {
}

static void WinRecordGraphic_BGVBlank(WinRecordBG *bg) {
    GFL_BGSystemUpdate();
}

static void WinRecordGraphic_CellActorInit(WinRecordCellActor *cellActor, const BGSystemVRAMConfig *vramConfig,
                                           HeapID heapId) {
    MI_CpuFill8(cellActor, 0, sizeof(WinRecordCellActor));
    CellActorSystem_Create(&sWinRecordCellActorSetup, vramConfig, heapId);
    cellActor->unit = CellActorUnit_Create(128, 0, heapId);
    CellActorUnit_UseSystemRenderer(cellActor->unit);
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_OBJ, TRUE);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_OBJ, TRUE);
}

static void WinRecordGraphic_CellActorExit(WinRecordCellActor *cellActor) {
    CellActorUnit_Delete(cellActor->unit);
    CellActorSystem_Delete();
    MI_CpuFill8(cellActor, 0, sizeof(WinRecordCellActor));
}

static void WinRecordGraphic_CellActorMain(WinRecordCellActor *cellActor) {
    CellActorSystem_Draw();
}

static void WinRecordGraphic_CellActorVBlank(WinRecordCellActor *cellActor) {
    CellActorSystem_VBlank();
}

static CellActorUnit *WinRecordGraphic_CellActorGetUnit(WinRecordCellActor *cellActor) {
    return cellActor->unit;
}
