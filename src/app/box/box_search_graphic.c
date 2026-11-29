#include "types.h"
#include "app/box/box_search_graphic.h"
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

// The BGs and cell actors of the PC box's Pokémon search, named after the ROM's "box_search_graphic.c"

#define BG_COUNT 7

typedef struct {
    u32 unused;
} BoxSearchBG;

typedef struct {
    CellActorUnit *unit;
} BoxSearchCellActor;

struct BoxSearchGraphic {
    BoxSearchBG bg;
    BoxSearchCellActor cellActor;
    u32 unused;
    TCB *vblankTask;
};

typedef struct {
    u32 bg;
    BGSetup setup;
    u32 mode;
    u32 enabled;
} BoxSearchBGSetup;

static void BoxSearchGraphic_VBlank(TCB *tcb, void *data);
static void BoxSearchBG_Create(BoxSearchBG *bg, HeapID heapId);
static void BoxSearchBG_Delete(BoxSearchBG *bg);
static void BoxSearchBG_Update(BoxSearchBG *bg);
static void BoxSearchBG_VBlank(BoxSearchBG *bg);
static void BoxSearchCellActor_Create(BoxSearchCellActor *cellActor, const BGSystemVRAMConfig *vramConfig,
                                      HeapID heapId);
static void BoxSearchCellActor_Delete(BoxSearchCellActor *cellActor);
static void BoxSearchCellActor_Update(BoxSearchCellActor *cellActor);
static void BoxSearchCellActor_VBlank(BoxSearchCellActor *cellActor);
static CellActorUnit *BoxSearchCellActor_GetUnit(BoxSearchCellActor *cellActor);

static const BGSystemLCDConfig sBoxSearchLCDConfig = { GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BGMODE_0, GX_BG0_AS_2D };

static const CellActorSystemSetup sBoxSearchCellActorSetup = {
    0, 0, 0, 512, 4, 124, 4, 124, 0, 32, 32, 32, 32, 16, 16
};

// clang-format off
static const BGSystemVRAMConfig sBoxSearchVRAMConfig = {
    GX_VRAM_BG_128_A,  GX_VRAM_BGEXTPLTT_NONE, GX_VRAM_SUB_BG_128_C,        GX_VRAM_SUB_BGEXTPLTT_NONE,
    GX_VRAM_OBJ_128_B, GX_VRAM_OBJEXTPLTT_NONE, GX_VRAM_SUB_OBJ_16_I,       GX_VRAM_SUB_OBJEXTPLTT_NONE,
    GX_VRAM_TEX_0_D,   GX_VRAM_TEXPLTT_0_F,    GX_OBJVRAMMODE_CHAR_1D_128K, GX_OBJVRAMMODE_CHAR_1D_32K,
};

// clang-format on

// clang-format off
static const BoxSearchBGSetup sBoxSearchBGSetups[BG_COUNT] = {
    { 0,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x0000), GX_BG_CHARBASE(0x04000), 0x4000,
        GX_BG_EXTPLTT_01, 0, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT, TRUE },
    { 1,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x1000), GX_BG_CHARBASE(0x08000), 0x8000,
        GX_BG_EXTPLTT_01, 1, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT, TRUE },
    { 2,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x2000), GX_BG_CHARBASE(0x10000), 0x8000,
        GX_BG_EXTPLTT_01, 2, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT, TRUE },
    { 3,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x3000), GX_BG_CHARBASE(0x10000), 0x8000,
        GX_BG_EXTPLTT_01, 3, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT, TRUE },
    { 4,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x0000), GX_BG_CHARBASE(0x04000), 0x8000,
        GX_BG_EXTPLTT_01, 0, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT, TRUE },
    { 5,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x1000), GX_BG_CHARBASE(0x08000), 0x8000,
        GX_BG_EXTPLTT_01, 1, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT, TRUE },
    { 6,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x2000), GX_BG_CHARBASE(0x08000), 0x8000,
        GX_BG_EXTPLTT_01, 2, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT, TRUE },
};

// clang-format on

BoxSearchGraphic *BoxSearchGraphic_Create(u32 layout, HeapID heapId) {
    BoxSearchGraphic *graphic = GFL_HeapAllocate(heapId, sizeof(BoxSearchGraphic), FALSE, "box_search_graphic.c", 449);

    MI_CpuFill8(graphic, 0, sizeof(BoxSearchGraphic));
    G2_BlendNone();
    G2S_BlendNone();
    GX_SetVisibleWnd(GX_WNDMASK_NONE);
    GXS_SetVisibleWnd(GX_WNDMASK_NONE);
    GFL_BGSystemInitVRAM(GX_VRAM_NONE);
    GFL_BGSystemSetVRAMBanks(&sBoxSearchVRAMConfig);
    GFL_BGSystemSetDisplayLayout(layout);
    GFL_BGSystemEnableEngines();
    GFL_BGSystemDisableAllA();
    GFL_BGSystemDisableAllB();
    GFL_TextRndInitColorIndexLUT();
    BoxSearchBG_Create(&graphic->bg, heapId);
    BoxSearchCellActor_Create(&graphic->cellActor, &sBoxSearchVRAMConfig, heapId);
    graphic->vblankTask = GFL_VBlankTCBAdd(BoxSearchGraphic_VBlank, graphic, 0);
    return graphic;
}

void BoxSearchGraphic_Delete(BoxSearchGraphic *graphic) {
    GFL_TCBRemove(graphic->vblankTask);
    BoxSearchCellActor_Delete(&graphic->cellActor);
    BoxSearchBG_Delete(&graphic->bg);
    GFL_TextRndResetColorIndexLUT();
    G2_BlendNone();
    G2S_BlendNone();
    GX_SetVisibleWnd(GX_WNDMASK_NONE);
    GXS_SetVisibleWnd(GX_WNDMASK_NONE);
    MI_CpuFill8(graphic, 0, sizeof(BoxSearchGraphic));
    GFL_HeapFree(graphic);
}

void BoxSearchGraphic_Update(BoxSearchGraphic *graphic) {
    BoxSearchCellActor_Update(&graphic->cellActor);
    BoxSearchBG_Update(&graphic->bg);
}

void BoxSearchGraphic_Begin3D(BoxSearchGraphic *graphic) {
}

void BoxSearchGraphic_End3D(BoxSearchGraphic *graphic) {
}

CellActorUnit *BoxSearchGraphic_GetCellActorUnit(BoxSearchGraphic *graphic) {
    return BoxSearchCellActor_GetUnit(&graphic->cellActor);
}

static void BoxSearchGraphic_VBlank(TCB *tcb, void *data) {
    BoxSearchGraphic *graphic = data;

    BoxSearchBG_VBlank(&graphic->bg);
    BoxSearchCellActor_VBlank(&graphic->cellActor);
}

static void BoxSearchBG_Create(BoxSearchBG *bg, HeapID heapId) {
    u32 i;

    MI_CpuFill8(bg, 0, sizeof(BoxSearchBG));
    GFL_BGSystemCreate(heapId);
    BmpWindow_InitAllocator(heapId);
    GFL_BGSystemSetLCDConfig(&sBoxSearchLCDConfig);
    for (i = 0; i < NELEMS(sBoxSearchBGSetups); i++) {
        GFL_BGSystemCreateBG(sBoxSearchBGSetups[i].bg, &sBoxSearchBGSetups[i].setup, sBoxSearchBGSetups[i].mode);
        GFL_BGSystemClearBG(sBoxSearchBGSetups[i].bg);
        GFL_BGSystemSetBGEnabled(sBoxSearchBGSetups[i].bg, sBoxSearchBGSetups[i].enabled);
    }
}

static void BoxSearchBG_Delete(BoxSearchBG *bg) {
    u32 i;

    for (i = 0; i < NELEMS(sBoxSearchBGSetups); i++) {
        GFL_BGSystemReleaseBG(sBoxSearchBGSetups[i].bg);
    }
    BmpWindow_FreeAllocator();
    GFL_BGSystemFree();
    MI_CpuFill8(bg, 0, sizeof(BoxSearchBG));
}

static void BoxSearchBG_Update(BoxSearchBG *bg) {
}

static void BoxSearchBG_VBlank(BoxSearchBG *bg) {
    GFL_BGSystemUpdate();
}

static void BoxSearchCellActor_Create(BoxSearchCellActor *cellActor, const BGSystemVRAMConfig *vramConfig,
                                      HeapID heapId) {
    MI_CpuFill8(cellActor, 0, sizeof(BoxSearchCellActor));
    CellActorSystem_Create(&sBoxSearchCellActorSetup, vramConfig, heapId);
    cellActor->unit = CellActorUnit_Create(128, 0, heapId);
    CellActorUnit_UseSystemRenderer(cellActor->unit);
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_OBJ, TRUE);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_OBJ, TRUE);
}

static void BoxSearchCellActor_Delete(BoxSearchCellActor *cellActor) {
    CellActorUnit_Delete(cellActor->unit);
    CellActorSystem_Delete();
    MI_CpuFill8(cellActor, 0, sizeof(BoxSearchCellActor));
}

static void BoxSearchCellActor_Update(BoxSearchCellActor *cellActor) {
    CellActorSystem_Draw();
}

static void BoxSearchCellActor_VBlank(BoxSearchCellActor *cellActor) {
    CellActorSystem_VBlank();
}

static CellActorUnit *BoxSearchCellActor_GetUnit(BoxSearchCellActor *cellActor) {
    return cellActor->unit;
}
