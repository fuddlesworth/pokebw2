// The ROM names this file local_tvt_graphic.c.
#include "communication/xtransceiver/local/local_graphic.h"
#include "types.h"
#include "communication/xtransceiver/local/local_common.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "gfl/heap/heap.h"
#include "gfl/task/task_tcb.h"
#include "nitro/gx.h"
#include "system/ui/ui_gf_font.h"

// The BGs and cell actors of the Xtransceiver's calls with the game's characters, named after the ROM's
// "local_tvt_graphic.c". It is the graphic template of the applications without the 3D part

#define BG_COUNT 8

struct LocalXtransceiverGraphicBG {
    u32 unk0;
};

struct LocalXtransceiverGraphicCellActor {
    CellActorUnit *unit;
};

struct LocalXtransceiverGraphic {
    LocalXtransceiverGraphicBG bg;
    LocalXtransceiverGraphicCellActor cellActor;
    u32 unk8;
    TCB *vblankTask;
};

struct LocalXtransceiverBGSetup {
    u32 bg;
    BGSetup setup;
    u32 mode;
    u32 enabled;
};

static void LocalXtransceiverGraphic_VBlank(TCB *tcb, void *data);
static void LocalXtransceiverGraphicBG_Init(LocalXtransceiverGraphicBG *bg, HeapID heapId);
static void LocalXtransceiverGraphicBG_Free(LocalXtransceiverGraphicBG *bg);
static void LocalXtransceiverGraphicBG_Update(LocalXtransceiverGraphicBG *bg);
static void LocalXtransceiverGraphicBG_VBlank(LocalXtransceiverGraphicBG *bg);
static void LocalXtransceiverGraphicCellActor_Init(LocalXtransceiverGraphicCellActor *cellActor,
                                                   const BGSystemVRAMConfig *vramConfig, HeapID heapId);
static void LocalXtransceiverGraphicCellActor_Free(LocalXtransceiverGraphicCellActor *cellActor);
static void LocalXtransceiverGraphicCellActor_Update(LocalXtransceiverGraphicCellActor *cellActor);
static void LocalXtransceiverGraphicCellActor_VBlank(LocalXtransceiverGraphicCellActor *cellActor);
static CellActorUnit *LocalXtransceiverGraphicCellActor_GetUnit(LocalXtransceiverGraphicCellActor *cellActor);

static const BGSystemLCDConfig sLocalXtransceiverLCDConfig = { GX_DISPMODE_GRAPHICS, GX_BGMODE_5, GX_BGMODE_0,
                                                               GX_BG0_AS_2D };
static const CellActorSystemSetup sLocalXtransceiverCellActorSetup = { 0, 0,  0,  512, 4,  124, 4, 124,
                                                                       0, 32, 32, 32,  32, 16,  16 };

static const BGSystemVRAMConfig sLocalXtransceiverVRAMConfig = {
    GX_VRAM_A | GX_VRAM_D, GX_VRAM_BGEXTPLTT_23_G,  GX_VRAM_SUB_BG_128_C,        GX_VRAM_SUB_BGEXTPLTT_NONE,
    GX_VRAM_OBJ_128_B,     GX_VRAM_OBJEXTPLTT_NONE, GX_VRAM_SUB_OBJ_16_I,        GX_VRAM_SUB_OBJEXTPLTT_NONE,
    GX_VRAM_TEX_NONE,      GX_VRAM_TEXPLTT_NONE,    GX_OBJVRAMMODE_CHAR_1D_128K, GX_OBJVRAMMODE_CHAR_1D_128K,
};

// BG0 to BG3 of the upper screen, of which BG2 and BG3 show the faces, then those of the lower screen
static const LocalXtransceiverBGSetup sLocalXtransceiverBGSetups[BG_COUNT] = {
    { 0,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x7800), GX_BG_CHARBASE(0x8000), 0x8000,
        GX_BG_EXTPLTT_01, 0, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT,
      TRUE },
    { 1,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x6000), GX_BG_CHARBASE(0), 0x6000,
        GX_BG_EXTPLTT_01, 3, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT,
      TRUE },
    { 2,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_256, GX_BG_SCRBASE(0x6800), GX_BG_CHARBASE(0x10000), 0xc000,
        GX_BG_EXTPLTT_23, 1, GX_BG_AREAOVER_REPEAT, FALSE },
      BGMODE_EXTENDED,
      TRUE },
    { 3,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_256, GX_BG_SCRBASE(0x7000), GX_BG_CHARBASE(0x28000), 0xc000,
        GX_BG_EXTPLTT_23, 2, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_EXTENDED,
      TRUE },
    { 4,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x5000), GX_BG_CHARBASE(0x18000), 0x8000,
        GX_BG_EXTPLTT_23, 0, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT,
      TRUE },
    { 5,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x6000), GX_BG_CHARBASE(0), 0x5000,
        GX_BG_EXTPLTT_23, 1, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT,
      TRUE },
    { 6,
      { 0, 0, 0x1000, 0, BGRES_256x512, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x6800), GX_BG_CHARBASE(0x10000), 0x8000,
        GX_BG_EXTPLTT_23, 2, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT,
      TRUE },
    { 7,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x7800), GX_BG_CHARBASE(0x8000), 0x8000,
        GX_BG_EXTPLTT_23, 3, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT,
      TRUE },
};

LocalXtransceiverGraphic *LocalXtransceiverGraphic_Create(u32 layout, HeapID heapId) {
    LocalXtransceiverGraphic *graphic =
        GFL_HeapAllocate(heapId, sizeof(LocalXtransceiverGraphic), FALSE, "local_tvt_graphic.c", 443);

    MI_CpuFill8(graphic, 0, sizeof(LocalXtransceiverGraphic));
    G2_BlendNone();
    G2S_BlendNone();
    GX_SetVisibleWnd(GX_WNDMASK_NONE);
    GXS_SetVisibleWnd(GX_WNDMASK_NONE);
    GFL_BGSystemInitVRAM(GX_VRAM_NONE);
    GFL_BGSystemSetVRAMBanks(&sLocalXtransceiverVRAMConfig);
    GFL_BGSystemSetDisplayLayout(layout);
    GFL_BGSystemEnableEngines();
    GFL_BGSystemDisableAllA();
    GFL_BGSystemDisableAllB();
    GFL_TextRndInitColorIndexLUT();
    LocalXtransceiverGraphicBG_Init(&graphic->bg, heapId);
    LocalXtransceiverGraphicCellActor_Init(&graphic->cellActor, &sLocalXtransceiverVRAMConfig, heapId);
    graphic->vblankTask = GFL_VBlankTCBAdd(LocalXtransceiverGraphic_VBlank, graphic, 0);
    return graphic;
}

void LocalXtransceiverGraphic_Free(LocalXtransceiverGraphic *graphic) {
    GFL_TCBRemove(graphic->vblankTask);
    LocalXtransceiverGraphicCellActor_Free(&graphic->cellActor);
    LocalXtransceiverGraphicBG_Free(&graphic->bg);
    GFL_TextRndResetColorIndexLUT();
    G2_BlendNone();
    G2S_BlendNone();
    GX_SetVisibleWnd(GX_WNDMASK_NONE);
    GXS_SetVisibleWnd(GX_WNDMASK_NONE);
    MI_CpuFill8(graphic, 0, sizeof(LocalXtransceiverGraphic));
    GFL_HeapFree(graphic);
}

void LocalXtransceiverGraphic_Update(LocalXtransceiverGraphic *graphic) {
    LocalXtransceiverGraphicCellActor_Update(&graphic->cellActor);
    LocalXtransceiverGraphicBG_Update(&graphic->bg);
}

CellActorUnit *LocalXtransceiverGraphic_GetCellActorUnit(LocalXtransceiverGraphic *graphic) {
    return LocalXtransceiverGraphicCellActor_GetUnit(&graphic->cellActor);
}

static void LocalXtransceiverGraphic_VBlank(TCB *tcb, void *data) {
    LocalXtransceiverGraphic *graphic = data;

    LocalXtransceiverGraphicBG_VBlank(&graphic->bg);
    LocalXtransceiverGraphicCellActor_VBlank(&graphic->cellActor);
}

static void LocalXtransceiverGraphicBG_Init(LocalXtransceiverGraphicBG *bg, HeapID heapId) {
    u32 i;

    MI_CpuFill8(bg, 0, sizeof(LocalXtransceiverGraphicBG));
    GFL_BGSystemCreate(heapId);
    BmpWindow_InitAllocator(heapId);
    GFL_BGSystemSetLCDConfig(&sLocalXtransceiverLCDConfig);
    for (i = 0; i < NELEMS(sLocalXtransceiverBGSetups); i++) {
        GFL_BGSystemCreateBG(sLocalXtransceiverBGSetups[i].bg, &sLocalXtransceiverBGSetups[i].setup,
                             sLocalXtransceiverBGSetups[i].mode);
        GFL_BGSystemClearBG(sLocalXtransceiverBGSetups[i].bg);
        GFL_BGSystemSetBGEnabled(sLocalXtransceiverBGSetups[i].bg, sLocalXtransceiverBGSetups[i].enabled);
    }
}

static void LocalXtransceiverGraphicBG_Free(LocalXtransceiverGraphicBG *bg) {
    u32 i;

    for (i = 0; i < NELEMS(sLocalXtransceiverBGSetups); i++) {
        GFL_BGSystemReleaseBG(sLocalXtransceiverBGSetups[i].bg);
    }
    BmpWindow_FreeAllocator();
    GFL_BGSystemFree();
    MI_CpuFill8(bg, 0, sizeof(LocalXtransceiverGraphicBG));
}

static void LocalXtransceiverGraphicBG_Update(LocalXtransceiverGraphicBG *bg) {
}

static void LocalXtransceiverGraphicBG_VBlank(LocalXtransceiverGraphicBG *bg) {
    GFL_BGSystemUpdate();
}

static void LocalXtransceiverGraphicCellActor_Init(LocalXtransceiverGraphicCellActor *cellActor,
                                                   const BGSystemVRAMConfig *vramConfig, HeapID heapId) {
    MI_CpuFill8(cellActor, 0, sizeof(LocalXtransceiverGraphicCellActor));
    CellActorSystem_Create(&sLocalXtransceiverCellActorSetup, vramConfig, heapId);
    cellActor->unit = CellActorUnit_Create(32, 0, heapId);
    CellActorUnit_UseSystemRenderer(cellActor->unit);
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_OBJ, TRUE);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_OBJ, TRUE);
}

static void LocalXtransceiverGraphicCellActor_Free(LocalXtransceiverGraphicCellActor *cellActor) {
    CellActorUnit_Delete(cellActor->unit);
    CellActorSystem_Delete();
    MI_CpuFill8(cellActor, 0, sizeof(LocalXtransceiverGraphicCellActor));
}

static void LocalXtransceiverGraphicCellActor_Update(LocalXtransceiverGraphicCellActor *cellActor) {
    CellActorSystem_Draw();
}

static void LocalXtransceiverGraphicCellActor_VBlank(LocalXtransceiverGraphicCellActor *cellActor) {
    CellActorSystem_VBlank();
}

static CellActorUnit *LocalXtransceiverGraphicCellActor_GetUnit(LocalXtransceiverGraphicCellActor *cellActor) {
    return cellActor->unit;
}
