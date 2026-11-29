// The ROM names this file pkwd_record_monitor_graphic.c.
#include "types.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_graphics.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "gfl/heap/heap.h"
#include "gfl/task/task_tcb.h"
#include "nitro/gx.h"
#include "pokestar/pokestar_record_monitor_graphic.h"
#include "system/ui/ui_gf_font.h"

// The BGs and cell actors of Pokéstar Studios' record monitor, named after the ROM's
// "pkwd_record_monitor_graphic.c"

#define BG_COUNT 8

typedef struct {
    u32 unk0;
} PokestarRecordMonitorBG;

typedef struct {
    CellActorUnit *unit;
} PokestarRecordMonitorCellActor;

struct PokestarRecordMonitorGraphic {
    PokestarRecordMonitorBG bg;
    PokestarRecordMonitorCellActor cellActor;
    u32 unk8;
    TCB *vblankTask;
};

typedef struct {
    u32 bg;
    BGSetup setup;
    u32 mode;
    u32 enabled;
} PokestarRecordMonitorBGSetup;

static void PokestarRecordMonitorGraphic_VBlank(TCB *tcb, void *data);
static void PokestarRecordMonitorBG_Init(PokestarRecordMonitorBG *bg, HeapID heapId);
static void PokestarRecordMonitorBG_Free(PokestarRecordMonitorBG *bg);
static void PokestarRecordMonitorBG_Update(PokestarRecordMonitorBG *bg);
static void PokestarRecordMonitorBG_VBlank(PokestarRecordMonitorBG *bg);
static void PokestarRecordMonitorCellActor_Init(PokestarRecordMonitorCellActor *cellActor,
                                                const BGSystemVRAMConfig *vramConfig, HeapID heapId);
static void PokestarRecordMonitorCellActor_Free(PokestarRecordMonitorCellActor *cellActor);
static void PokestarRecordMonitorCellActor_Update(PokestarRecordMonitorCellActor *cellActor);
static void PokestarRecordMonitorCellActor_VBlank(PokestarRecordMonitorCellActor *cellActor);
static CellActorUnit *PokestarRecordMonitorCellActor_GetUnit(PokestarRecordMonitorCellActor *cellActor);

static const BGSystemLCDConfig sPokestarRecordMonitorLCDConfig = { GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BGMODE_0,
                                                                   GX_BG0_AS_2D };
static const CellActorSystemSetup sPokestarRecordMonitorCellActorSetup = { 0, 0,  0,  512, 4,  124, 4, 124,
                                                                           0, 32, 32, 32,  32, 16,  16 };

static const BGSystemVRAMConfig sPokestarRecordMonitorVRAMConfig = {
    GX_VRAM_BG_128_A,  GX_VRAM_BGEXTPLTT_NONE,  GX_VRAM_SUB_BG_128_C,        GX_VRAM_SUB_BGEXTPLTT_NONE,
    GX_VRAM_OBJ_128_B, GX_VRAM_OBJEXTPLTT_NONE, GX_VRAM_SUB_OBJ_128_D,       GX_VRAM_SUB_OBJEXTPLTT_NONE,
    GX_VRAM_TEX_NONE,  GX_VRAM_TEXPLTT_NONE,    GX_OBJVRAMMODE_CHAR_1D_128K, GX_OBJVRAMMODE_CHAR_1D_128K,
};

static const PokestarRecordMonitorBGSetup sPokestarRecordMonitorBGSetups[BG_COUNT] = {
    { 0,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x0000), GX_BG_CHARBASE(0x0000), 0x8000,
        GX_BG_EXTPLTT_01, 1, GX_BG_AREAOVER_XLU, 0 },
      BGMODE_TEXT,
      TRUE },
    { 1,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x1000), GX_BG_CHARBASE(0x8000), 0x8000,
        GX_BG_EXTPLTT_01, 3, GX_BG_AREAOVER_XLU, 0 },
      BGMODE_TEXT,
      TRUE },
    { 2,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x1800), GX_BG_CHARBASE(0x8000), 0x8000,
        GX_BG_EXTPLTT_01, 3, GX_BG_AREAOVER_XLU, 0 },
      BGMODE_TEXT,
      FALSE },
    { 3,
      { 0, 0, 0x2000, 0, BGRES_512x512, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x2000), GX_BG_CHARBASE(0x8000), 0x8000,
        GX_BG_EXTPLTT_01, 2, GX_BG_AREAOVER_XLU, 0 },
      BGMODE_TEXT,
      FALSE },
    { 4,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x0000), GX_BG_CHARBASE(0x4000), 0x8000,
        GX_BG_EXTPLTT_01, 0, GX_BG_AREAOVER_XLU, 0 },
      BGMODE_TEXT,
      TRUE },
    { 5,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x0800), GX_BG_CHARBASE(0xc000), 0x4000,
        GX_BG_EXTPLTT_01, 1, GX_BG_AREAOVER_XLU, 0 },
      BGMODE_TEXT,
      TRUE },
    { 6,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x1000), GX_BG_CHARBASE(0x10000), 0x8000,
        GX_BG_EXTPLTT_01, 2, GX_BG_AREAOVER_XLU, 0 },
      BGMODE_TEXT,
      TRUE },
    { 7,
      { 0, 0, 0x2000, 0, BGRES_512x512, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x2000), GX_BG_CHARBASE(0x18000), 0x8000,
        GX_BG_EXTPLTT_01, 3, GX_BG_AREAOVER_XLU, 0 },
      BGMODE_TEXT,
      TRUE }
};

PokestarRecordMonitorGraphic *PokestarRecordMonitorGraphic_Create(u32 layout, HeapID heapId) {
    PokestarRecordMonitorGraphic *graphic =
        GFL_HeapAllocate(heapId, sizeof(PokestarRecordMonitorGraphic), FALSE, "pkwd_record_monitor_graphic.c", 447);

    MI_CpuFill8(graphic, 0, sizeof(PokestarRecordMonitorGraphic));
    G2_BlendNone();
    G2S_BlendNone();
    GX_SetVisibleWnd(GX_WNDMASK_NONE);
    GXS_SetVisibleWnd(GX_WNDMASK_NONE);
    GFL_BGSystemInitVRAM(GX_VRAM_NONE);
    GFL_BGSystemSetVRAMBanks(&sPokestarRecordMonitorVRAMConfig);
    GFL_BGSystemSetDisplayLayout(layout);
    GFL_BGSystemEnableEngines();
    GFL_BGSystemDisableAllA();
    GFL_BGSystemDisableAllB();
    GFL_TextRndInitColorIndexLUT();
    PokestarRecordMonitorBG_Init(&graphic->bg, heapId);
    PokestarRecordMonitorCellActor_Init(&graphic->cellActor, &sPokestarRecordMonitorVRAMConfig, heapId);
    graphic->vblankTask = GFL_VBlankTCBAdd(PokestarRecordMonitorGraphic_VBlank, graphic, 0);
    return graphic;
}

void PokestarRecordMonitorGraphic_Free(PokestarRecordMonitorGraphic *graphic) {
    GFL_TCBRemove(graphic->vblankTask);
    PokestarRecordMonitorCellActor_Free(&graphic->cellActor);
    PokestarRecordMonitorBG_Free(&graphic->bg);
    GFL_TextRndResetColorIndexLUT();
    G2_BlendNone();
    G2S_BlendNone();
    GX_SetVisibleWnd(GX_WNDMASK_NONE);
    GXS_SetVisibleWnd(GX_WNDMASK_NONE);
    MI_CpuFill8(graphic, 0, sizeof(PokestarRecordMonitorGraphic));
    GFL_HeapFree(graphic);
}

void PokestarRecordMonitorGraphic_Update(PokestarRecordMonitorGraphic *graphic) {
    PokestarRecordMonitorCellActor_Update(&graphic->cellActor);
    PokestarRecordMonitorBG_Update(&graphic->bg);
}

void PokestarRecordMonitorGraphic_Begin3D(PokestarRecordMonitorGraphic *graphic) {
}

void PokestarRecordMonitorGraphic_End3D(PokestarRecordMonitorGraphic *graphic) {
}

CellActorUnit *PokestarRecordMonitorGraphic_GetCellActorUnit(PokestarRecordMonitorGraphic *graphic) {
    return PokestarRecordMonitorCellActor_GetUnit(&graphic->cellActor);
}

static void PokestarRecordMonitorGraphic_VBlank(TCB *tcb, void *data) {
    PokestarRecordMonitorGraphic *graphic = data;

    PokestarRecordMonitorBG_VBlank(&graphic->bg);
    PokestarRecordMonitorCellActor_VBlank(&graphic->cellActor);
}

static void PokestarRecordMonitorBG_Init(PokestarRecordMonitorBG *bg, HeapID heapId) {
    u32 i;

    MI_CpuFill8(bg, 0, sizeof(PokestarRecordMonitorBG));
    GFL_BGSystemCreate(heapId);
    BmpWindow_InitAllocator(heapId);
    GFL_BGSystemSetLCDConfig(&sPokestarRecordMonitorLCDConfig);
    for (i = 0; i < NELEMS(sPokestarRecordMonitorBGSetups); i++) {
        GFL_BGSystemCreateBG(sPokestarRecordMonitorBGSetups[i].bg, &sPokestarRecordMonitorBGSetups[i].setup,
                             sPokestarRecordMonitorBGSetups[i].mode);
        GFL_BGSystemClearBG(sPokestarRecordMonitorBGSetups[i].bg);
        GFL_BGSystemSetBGEnabled(sPokestarRecordMonitorBGSetups[i].bg, sPokestarRecordMonitorBGSetups[i].enabled);
    }
}

static void PokestarRecordMonitorBG_Free(PokestarRecordMonitorBG *bg) {
    u32 i;

    for (i = 0; i < NELEMS(sPokestarRecordMonitorBGSetups); i++) {
        GFL_BGSystemReleaseBG(sPokestarRecordMonitorBGSetups[i].bg);
    }
    BmpWindow_FreeAllocator();
    GFL_BGSystemFree();
    MI_CpuFill8(bg, 0, sizeof(PokestarRecordMonitorBG));
}

static void PokestarRecordMonitorBG_Update(PokestarRecordMonitorBG *bg) {
}

static void PokestarRecordMonitorBG_VBlank(PokestarRecordMonitorBG *bg) {
    GFL_BGSystemUpdate();
}

static void PokestarRecordMonitorCellActor_Init(PokestarRecordMonitorCellActor *cellActor,
                                                const BGSystemVRAMConfig *vramConfig, HeapID heapId) {
    MI_CpuFill8(cellActor, 0, sizeof(PokestarRecordMonitorCellActor));
    CellActorSystem_Create(&sPokestarRecordMonitorCellActorSetup, vramConfig, heapId);
    cellActor->unit = CellActorUnit_Create(128, 0, heapId);
    CellActorUnit_UseSystemRenderer(cellActor->unit);
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_OBJ, TRUE);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_OBJ, TRUE);
}

static void PokestarRecordMonitorCellActor_Free(PokestarRecordMonitorCellActor *cellActor) {
    CellActorUnit_Delete(cellActor->unit);
    CellActorSystem_Delete();
    MI_CpuFill8(cellActor, 0, sizeof(PokestarRecordMonitorCellActor));
}

static void PokestarRecordMonitorCellActor_Update(PokestarRecordMonitorCellActor *cellActor) {
    CellActorSystem_Draw();
}

static void PokestarRecordMonitorCellActor_VBlank(PokestarRecordMonitorCellActor *cellActor) {
    CellActorSystem_VBlank();
}

static CellActorUnit *PokestarRecordMonitorCellActor_GetUnit(PokestarRecordMonitorCellActor *cellActor) {
    return cellActor->unit;
}
