#include "types.h"
#include "app/manual/manual_graphic.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_graphics.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "gfl/heap/heap.h"
#include "gfl/task/task_tcb.h"
#include "nitro/gx.h"
#include "system/ui/ui_gf_font.h"

// The BGs and cell actors of the manual, named after the ROM's "manual_graphic.c". Only the sub engine's BGs are
// created here: the main engine shows a picture on a bitmap BG, which manual_common.c sets up

#define BG_COUNT 4

typedef struct {
    u32 unk0;
} ManualBG;

typedef struct {
    CellActorUnit *unit;
} ManualCellActor;

struct ManualGraphic {
    ManualBG bg;
    ManualCellActor cellActor;
    u32 unk8;
    TCB *vblankTask;
};

typedef struct {
    u32 bg;
    BGSetup setup;
    u32 mode;
    u32 enabled;
} ManualBGSetup;

static void ManualGraphic_VBlank(TCB *tcb, void *data);
static void ManualBG_Init(ManualBG *bg, HeapID heapId);
static void ManualBG_Free(ManualBG *bg);
static void ManualBG_Update(ManualBG *bg);
static void ManualBG_VBlank(ManualBG *bg);
static void ManualCellActor_Init(ManualCellActor *cellActor, const BGSystemVRAMConfig *vramConfig, HeapID heapId);
static void ManualCellActor_Free(ManualCellActor *cellActor);
static void ManualCellActor_Update(ManualCellActor *cellActor);
static void ManualCellActor_VBlank(ManualCellActor *cellActor);
static CellActorUnit *ManualCellActor_GetUnit(ManualCellActor *cellActor);

static const BGSystemLCDConfig sManualLCDConfig = { GX_DISPMODE_GRAPHICS, GX_BGMODE_5, GX_BGMODE_0, GX_BG0_AS_2D };
static const CellActorSystemSetup sManualCellActorSetup = { 0, 0, 0, 512, 4, 124, 4, 124, 0, 32, 32, 32, 32, 16, 16 };

static const BGSystemVRAMConfig sManualVRAMConfig = {
    GX_VRAM_BG_128_A,  GX_VRAM_BGEXTPLTT_NONE,  GX_VRAM_SUB_BG_128_C,        GX_VRAM_SUB_BGEXTPLTT_NONE,
    GX_VRAM_OBJ_128_B, GX_VRAM_OBJEXTPLTT_NONE, GX_VRAM_SUB_OBJ_16_I,        GX_VRAM_SUB_OBJEXTPLTT_NONE,
    GX_VRAM_TEX_0_D,   GX_VRAM_TEXPLTT_0_F,     GX_OBJVRAMMODE_CHAR_1D_128K, GX_OBJVRAMMODE_CHAR_1D_32K,
};

static const ManualBGSetup sManualBGSetups[BG_COUNT] = {
    { 4,
      { 0, 0, 0x1000, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x0000), GX_BG_CHARBASE(0x4000), 0x4000,
        GX_BG_EXTPLTT_01, 0, GX_BG_AREAOVER_XLU, 0 },
      BGMODE_TEXT,
      TRUE },
    { 5,
      { 0, 0, 0x1000, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x1000), GX_BG_CHARBASE(0x8000), 0x8000,
        GX_BG_EXTPLTT_01, 1, GX_BG_AREAOVER_XLU, 0 },
      BGMODE_TEXT,
      TRUE },
    { 6,
      { 0, 0, 0x1000, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x2000), GX_BG_CHARBASE(0x10000), 0x8000,
        GX_BG_EXTPLTT_01, 2, GX_BG_AREAOVER_XLU, 0 },
      BGMODE_TEXT,
      TRUE },
    { 7,
      { 0, 0, 0x1000, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x3000), GX_BG_CHARBASE(0x18000), 0x8000,
        GX_BG_EXTPLTT_01, 3, GX_BG_AREAOVER_XLU, 0 },
      BGMODE_TEXT,
      TRUE }
};

ManualGraphic *ManualGraphic_Create(u32 layout, HeapID heapId) {
    ManualGraphic *graphic = GFL_HeapAllocate(heapId, sizeof(ManualGraphic), FALSE, "manual_graphic.c", 454);

    MI_CpuFill8(graphic, 0, sizeof(ManualGraphic));
    G2_BlendNone();
    G2S_BlendNone();
    GX_SetVisibleWnd(GX_WNDMASK_NONE);
    GXS_SetVisibleWnd(GX_WNDMASK_NONE);
    GFL_BGSystemInitVRAM(GX_VRAM_NONE);
    GFL_BGSystemSetVRAMBanks(&sManualVRAMConfig);
    GFL_BGSystemSetDisplayLayout(layout);
    GFL_BGSystemEnableEngines();
    GFL_BGSystemDisableAllA();
    GFL_BGSystemDisableAllB();
    GFL_TextRndInitColorIndexLUT();
    ManualBG_Init(&graphic->bg, heapId);
    ManualCellActor_Init(&graphic->cellActor, &sManualVRAMConfig, heapId);
    graphic->vblankTask = GFL_VBlankTCBAdd(ManualGraphic_VBlank, graphic, 0);
    return graphic;
}

void ManualGraphic_Free(ManualGraphic *graphic) {
    GFL_TCBRemove(graphic->vblankTask);
    ManualCellActor_Free(&graphic->cellActor);
    ManualBG_Free(&graphic->bg);
    GFL_TextRndResetColorIndexLUT();
    G2_BlendNone();
    G2S_BlendNone();
    GX_SetVisibleWnd(GX_WNDMASK_NONE);
    GXS_SetVisibleWnd(GX_WNDMASK_NONE);
    MI_CpuFill8(graphic, 0, sizeof(ManualGraphic));
    GFL_HeapFree(graphic);
}

void ManualGraphic_Update(ManualGraphic *graphic) {
    ManualCellActor_Update(&graphic->cellActor);
    ManualBG_Update(&graphic->bg);
}

CellActorUnit *ManualGraphic_GetCellActorUnit(ManualGraphic *graphic) {
    return ManualCellActor_GetUnit(&graphic->cellActor);
}

static void ManualGraphic_VBlank(TCB *tcb, void *data) {
    ManualGraphic *graphic = data;

    ManualBG_VBlank(&graphic->bg);
    ManualCellActor_VBlank(&graphic->cellActor);
}

static void ManualBG_Init(ManualBG *bg, HeapID heapId) {
    u32 i;

    MI_CpuFill8(bg, 0, sizeof(ManualBG));
    GFL_BGSystemCreate(heapId);
    BmpWindow_InitAllocator(heapId);
    GFL_BGSystemSetLCDConfig(&sManualLCDConfig);
    for (i = 0; i < NELEMS(sManualBGSetups); i++) {
        GFL_BGSystemCreateBG(sManualBGSetups[i].bg, &sManualBGSetups[i].setup, sManualBGSetups[i].mode);
        GFL_BGSystemClearBG(sManualBGSetups[i].bg);
        GFL_BGSystemSetBGEnabled(sManualBGSetups[i].bg, sManualBGSetups[i].enabled);
    }
}

static void ManualBG_Free(ManualBG *bg) {
    u32 i;

    for (i = 0; i < NELEMS(sManualBGSetups); i++) {
        GFL_BGSystemReleaseBG(sManualBGSetups[i].bg);
    }
    BmpWindow_FreeAllocator();
    GFL_BGSystemFree();
    MI_CpuFill8(bg, 0, sizeof(ManualBG));
}

static void ManualBG_Update(ManualBG *bg) {
}

static void ManualBG_VBlank(ManualBG *bg) {
    GFL_BGSystemUpdate();
}

static void ManualCellActor_Init(ManualCellActor *cellActor, const BGSystemVRAMConfig *vramConfig, HeapID heapId) {
    MI_CpuFill8(cellActor, 0, sizeof(ManualCellActor));
    CellActorSystem_Create(&sManualCellActorSetup, vramConfig, heapId);
    cellActor->unit = CellActorUnit_Create(128, 0, heapId);
    CellActorUnit_UseSystemRenderer(cellActor->unit);
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_OBJ, TRUE);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_OBJ, TRUE);
}

static void ManualCellActor_Free(ManualCellActor *cellActor) {
    CellActorUnit_Delete(cellActor->unit);
    CellActorSystem_Delete();
    MI_CpuFill8(cellActor, 0, sizeof(ManualCellActor));
}

static void ManualCellActor_Update(ManualCellActor *cellActor) {
    CellActorSystem_Draw();
}

static void ManualCellActor_VBlank(ManualCellActor *cellActor) {
    CellActorSystem_VBlank();
}

static CellActorUnit *ManualCellActor_GetUnit(ManualCellActor *cellActor) {
    return cellActor->unit;
}
