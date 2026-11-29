// The ROM names this file th_award_graphic.c.
#include "types.h"
#include "app/trial_house/trial_house_award_graphic.h"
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

// The BGs and cell actors of the Trial House's results screen, named after the ROM's "th_award_graphic.c"

typedef struct {
    u32 unk0;
} TrialHouseAwardBG;

typedef struct {
    CellActorUnit *unit;
} TrialHouseAwardCellActor;

struct TrialHouseAwardGraphic {
    TrialHouseAwardBG bg;
    TrialHouseAwardCellActor cellActor;
    u32 unk8;
    TCB *vblankTask;
};

typedef struct {
    u32 bg;
    BGSetup setup;
    u32 mode;
    u32 enabled;
} TrialHouseAwardBGSetup;

static void TrialHouseAwardGraphic_VBlank(TCB *tcb, void *data);
static void TrialHouseAwardBG_Init(TrialHouseAwardBG *bg, HeapID heapId);
static void TrialHouseAwardBG_Free(TrialHouseAwardBG *bg);
static void TrialHouseAwardBG_Update(TrialHouseAwardBG *bg);
static void TrialHouseAwardBG_VBlank(TrialHouseAwardBG *bg);
static void TrialHouseAwardCellActor_Init(TrialHouseAwardCellActor *cellActor, const BGSystemVRAMConfig *vramConfig,
                                          HeapID heapId);
static void TrialHouseAwardCellActor_Free(TrialHouseAwardCellActor *cellActor);
static void TrialHouseAwardCellActor_Update(TrialHouseAwardCellActor *cellActor);
static void TrialHouseAwardCellActor_VBlank(TrialHouseAwardCellActor *cellActor);
static CellActorUnit *TrialHouseAwardCellActor_GetUnit(TrialHouseAwardCellActor *cellActor);

static const BGSystemLCDConfig sTrialHouseAwardLCDConfig = { GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BGMODE_0,
                                                             GX_BG0_AS_3D };
static const CellActorSystemSetup sTrialHouseAwardCellActorSetup = { 0, 0,  0,  512, 4,  124, 4, 124,
                                                                     0, 32, 32, 32,  32, 16,  16 };

static const BGSystemVRAMConfig sTrialHouseAwardVRAMConfig = {
    GX_VRAM_BG_128_A,  GX_VRAM_BGEXTPLTT_NONE,  GX_VRAM_SUB_BG_128_C,       GX_VRAM_SUB_BGEXTPLTT_NONE,
    GX_VRAM_OBJ_128_B, GX_VRAM_OBJEXTPLTT_NONE, GX_VRAM_SUB_OBJ_16_I,       GX_VRAM_SUB_OBJEXTPLTT_NONE,
    GX_VRAM_TEX_0_D,   GX_VRAM_TEXPLTT_0_F,     GX_OBJVRAMMODE_CHAR_1D_32K, GX_OBJVRAMMODE_CHAR_1D_32K,
};

static const TrialHouseAwardBGSetup sTrialHouseAwardBGSetups[3] = {
    { 1,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x1000), GX_BG_CHARBASE(0x8000), 0x8000,
        GX_BG_EXTPLTT_01, 1, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT,
      TRUE },
    { 2,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x2000), GX_BG_CHARBASE(0x8000), 0x8000,
        GX_BG_EXTPLTT_01, 2, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT,
      TRUE },
    { 3,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x3000), GX_BG_CHARBASE(0x14000), 0x8000,
        GX_BG_EXTPLTT_01, 3, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT,
      TRUE },
};

TrialHouseAwardGraphic *TrialHouseAwardGraphic_Create(u32 layout, HeapID heapId) {
    TrialHouseAwardGraphic *graphic =
        GFL_HeapAllocate(heapId, sizeof(TrialHouseAwardGraphic), FALSE, "th_award_graphic.c", 458);

    MI_CpuFill8(graphic, 0, sizeof(TrialHouseAwardGraphic));
    G2_BlendNone();
    G2S_BlendNone();
    GX_SetVisibleWnd(GX_WNDMASK_NONE);
    GXS_SetVisibleWnd(GX_WNDMASK_NONE);
    GFL_BGSystemInitVRAM(GX_VRAM_NONE);
    GFL_BGSystemSetVRAMBanks(&sTrialHouseAwardVRAMConfig);
    GFL_BGSystemSetDisplayLayout(layout);
    GFL_BGSystemEnableEngines();
    GFL_BGSystemDisableAllA();
    GFL_BGSystemDisableAllB();
    GFL_TextRndInitColorIndexLUT();
    TrialHouseAwardBG_Init(&graphic->bg, heapId);
    TrialHouseAwardCellActor_Init(&graphic->cellActor, &sTrialHouseAwardVRAMConfig, heapId);
    graphic->vblankTask = GFL_VBlankTCBAdd(TrialHouseAwardGraphic_VBlank, graphic, 0);
    return graphic;
}

void TrialHouseAwardGraphic_Free(TrialHouseAwardGraphic *graphic) {
    GFL_TCBRemove(graphic->vblankTask);
    TrialHouseAwardCellActor_Free(&graphic->cellActor);
    TrialHouseAwardBG_Free(&graphic->bg);
    GFL_TextRndResetColorIndexLUT();
    G2_BlendNone();
    G2S_BlendNone();
    GX_SetVisibleWnd(GX_WNDMASK_NONE);
    GXS_SetVisibleWnd(GX_WNDMASK_NONE);
    MI_CpuFill8(graphic, 0, sizeof(TrialHouseAwardGraphic));
    GFL_HeapFree(graphic);
}

void TrialHouseAwardGraphic_Update(TrialHouseAwardGraphic *graphic) {
    TrialHouseAwardCellActor_Update(&graphic->cellActor);
    TrialHouseAwardBG_Update(&graphic->bg);
}

CellActorUnit *TrialHouseAwardGraphic_GetCellActorUnit(TrialHouseAwardGraphic *graphic) {
    return TrialHouseAwardCellActor_GetUnit(&graphic->cellActor);
}

static void TrialHouseAwardGraphic_VBlank(TCB *tcb, void *data) {
    TrialHouseAwardGraphic *graphic = data;

    TrialHouseAwardBG_VBlank(&graphic->bg);
    TrialHouseAwardCellActor_VBlank(&graphic->cellActor);
}

static void TrialHouseAwardBG_Init(TrialHouseAwardBG *bg, HeapID heapId) {
    u32 i;

    MI_CpuFill8(bg, 0, sizeof(TrialHouseAwardBG));
    GFL_BGSystemCreate(heapId);
    BmpWindow_InitAllocator(heapId);
    GFL_BGSystemSetLCDConfig(&sTrialHouseAwardLCDConfig);
    for (i = 0; i < NELEMS(sTrialHouseAwardBGSetups); i++) {
        GFL_BGSystemCreateBG(sTrialHouseAwardBGSetups[i].bg, &sTrialHouseAwardBGSetups[i].setup,
                             sTrialHouseAwardBGSetups[i].mode);
        GFL_BGSystemClearBG(sTrialHouseAwardBGSetups[i].bg);
        GFL_BGSystemSetBGEnabled(sTrialHouseAwardBGSetups[i].bg, sTrialHouseAwardBGSetups[i].enabled);
    }
}

static void TrialHouseAwardBG_Free(TrialHouseAwardBG *bg) {
    u32 i;

    for (i = 0; i < NELEMS(sTrialHouseAwardBGSetups); i++) {
        GFL_BGSystemReleaseBG(sTrialHouseAwardBGSetups[i].bg);
    }
    BmpWindow_FreeAllocator();
    GFL_BGSystemFree();
    MI_CpuFill8(bg, 0, sizeof(TrialHouseAwardBG));
}

static void TrialHouseAwardBG_Update(TrialHouseAwardBG *bg) {
}

static void TrialHouseAwardBG_VBlank(TrialHouseAwardBG *bg) {
    GFL_BGSystemUpdate();
}

static void TrialHouseAwardCellActor_Init(TrialHouseAwardCellActor *cellActor, const BGSystemVRAMConfig *vramConfig,
                                          HeapID heapId) {
    MI_CpuFill8(cellActor, 0, sizeof(TrialHouseAwardCellActor));
    CellActorSystem_Create(&sTrialHouseAwardCellActorSetup, vramConfig, heapId);
    cellActor->unit = CellActorUnit_Create(128, 0, heapId);
    CellActorUnit_UseSystemRenderer(cellActor->unit);
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_OBJ, TRUE);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_OBJ, TRUE);
}

static void TrialHouseAwardCellActor_Free(TrialHouseAwardCellActor *cellActor) {
    CellActorUnit_Delete(cellActor->unit);
    CellActorSystem_Delete();
    MI_CpuFill8(cellActor, 0, sizeof(TrialHouseAwardCellActor));
}

static void TrialHouseAwardCellActor_Update(TrialHouseAwardCellActor *cellActor) {
    CellActorSystem_Draw();
}

static void TrialHouseAwardCellActor_VBlank(TrialHouseAwardCellActor *cellActor) {
    CellActorSystem_VBlank();
}

static CellActorUnit *TrialHouseAwardCellActor_GetUnit(TrialHouseAwardCellActor *cellActor) {
    return cellActor->unit;
}
