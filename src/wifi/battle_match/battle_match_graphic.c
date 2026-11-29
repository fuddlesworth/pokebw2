// The ROM names this file wifibattlematch_graphic.c.
#include "types.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "gfl/task/task_tcb.h"
#include "nitro/gx.h"
#include "system/ui/ui_gf_font.h"
#include "wifi/battle_match/battle_match_graphic.h"

// The BGs and cell actor system that the Wi-Fi and live competition screens of overlay 261 draw on (the file name is
// the ROM's own string)

#define BG_COUNT 8

typedef struct {
    u32 unk0;
} WifiBattleMatchGraphicBG;

typedef struct {
    CellActorUnit *unit;
} WifiBattleMatchGraphicCellActor;

struct WifiBattleMatchGraphic {
    WifiBattleMatchGraphicBG bg;
    WifiBattleMatchGraphicCellActor cellActor;
    u32 unk8;
    TCB *vblankTask;
};

typedef struct {
    u32 bg;
    BGSetup setup;
    u32 mode;
    u32 enabled;
} WifiBattleMatchGraphicBGSetup;

static void WifiBattleMatchGraphic_VBlank(TCB *tcb, void *data);
static void WifiBattleMatchGraphic_BGInit(WifiBattleMatchGraphicBG *bg, HeapID heapId);
static void WifiBattleMatchGraphic_BGFree(WifiBattleMatchGraphicBG *bg);
static void WifiBattleMatchGraphic_BGUpdate(WifiBattleMatchGraphicBG *bg);
static void WifiBattleMatchGraphic_BGVBlank(WifiBattleMatchGraphicBG *bg);
static void WifiBattleMatchGraphic_CellActorInit(WifiBattleMatchGraphicCellActor *cellActor,
                                                 const BGSystemVRAMConfig *vramConfig, HeapID heapId);
static void WifiBattleMatchGraphic_CellActorFree(WifiBattleMatchGraphicCellActor *cellActor);
static void WifiBattleMatchGraphic_CellActorUpdate(WifiBattleMatchGraphicCellActor *cellActor);
static void WifiBattleMatchGraphic_CellActorVBlank(WifiBattleMatchGraphicCellActor *cellActor);
static CellActorUnit *WifiBattleMatchGraphic_CellActorGetUnit(WifiBattleMatchGraphicCellActor *cellActor);

static const BGSystemLCDConfig sLCDConfig = { GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BGMODE_0, GX_BG0_AS_2D };

static const CellActorSystemSetup sCellActorSetup = { 0, 0, 0, 512, 4, 124, 4, 124, 0, 32, 32, 32, 32, 16, 16 };

// clang-format off
static const BGSystemVRAMConfig sVRAMConfig = {
    GX_VRAM_BG_128_A,  GX_VRAM_BGEXTPLTT_NONE,  GX_VRAM_SUB_BG_128_C,       GX_VRAM_SUB_BGEXTPLTT_NONE,
    GX_VRAM_OBJ_128_B, GX_VRAM_OBJEXTPLTT_NONE, GX_VRAM_SUB_OBJ_128_D,      GX_VRAM_SUB_OBJEXTPLTT_NONE,
    GX_VRAM_TEX_NONE,  GX_VRAM_TEXPLTT_NONE,    GX_OBJVRAMMODE_CHAR_1D_128K, GX_OBJVRAMMODE_CHAR_1D_128K,
};

// clang-format on

// clang-format off
static const WifiBattleMatchGraphicBGSetup sBGSetups[BG_COUNT] = {
    { 0,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x0000), GX_BG_CHARBASE(0x04000), 0x8000,
        GX_BG_EXTPLTT_01, 0, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT, TRUE },
    { 1,
      { 0, 0, 0x1000, 0, BGRES_512x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x1000), GX_BG_CHARBASE(0x08000), 0x8000,
        GX_BG_EXTPLTT_01, 1, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT, TRUE },
    { 2,
      { 0, 0, 0x1000, 0, BGRES_512x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x2000), GX_BG_CHARBASE(0x10000), 0x8000,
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
      { 0, 0, 0x1000, 0, BGRES_512x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x1000), GX_BG_CHARBASE(0x08000), 0x8000,
        GX_BG_EXTPLTT_01, 1, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT, TRUE },
    { 6,
      { 0, 0, 0x1000, 0, BGRES_512x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x2000), GX_BG_CHARBASE(0x10000), 0x8000,
        GX_BG_EXTPLTT_01, 2, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT, TRUE },
    { 7,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x3000), GX_BG_CHARBASE(0x10000), 0x8000,
        GX_BG_EXTPLTT_01, 3, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT, TRUE },
};

// clang-format on

WifiBattleMatchGraphic *WifiBattleMatchGraphic_Create(u32 layout, HeapID heapId) {
    WifiBattleMatchGraphic *graphic =
        GFL_HeapAllocate(heapId, sizeof(WifiBattleMatchGraphic), FALSE, "wifibattlematch_graphic.c", 443);

    MI_CpuFill8(graphic, 0, sizeof(WifiBattleMatchGraphic));
    G2_BlendNone();
    G2S_BlendNone();
    GX_SetVisibleWnd(GX_WNDMASK_NONE);
    GXS_SetVisibleWnd(GX_WNDMASK_NONE);
    GFL_BGSystemInitVRAM(GX_VRAM_NONE);
    GFL_BGSystemSetVRAMBanks(&sVRAMConfig);
    GFL_BGSystemSetDisplayLayout(layout);
    GFL_BGSystemEnableEngines();
    GFL_BGSystemDisableAllA();
    GFL_BGSystemDisableAllB();
    GFL_TextRndInitColorIndexLUT();
    WifiBattleMatchGraphic_BGInit(&graphic->bg, heapId);
    WifiBattleMatchGraphic_CellActorInit(&graphic->cellActor, &sVRAMConfig, heapId);
    graphic->vblankTask = GFL_VBlankTCBAdd(WifiBattleMatchGraphic_VBlank, graphic, 0);
    return graphic;
}

void WifiBattleMatchGraphic_Free(WifiBattleMatchGraphic *graphic) {
    GFL_TCBRemove(graphic->vblankTask);
    WifiBattleMatchGraphic_CellActorFree(&graphic->cellActor);
    WifiBattleMatchGraphic_BGFree(&graphic->bg);
    GFL_TextRndResetColorIndexLUT();
    G2_BlendNone();
    G2S_BlendNone();
    GX_SetVisibleWnd(GX_WNDMASK_NONE);
    GXS_SetVisibleWnd(GX_WNDMASK_NONE);
    MI_CpuFill8(graphic, 0, sizeof(WifiBattleMatchGraphic));
    GFL_HeapFree(graphic);
}

void WifiBattleMatchGraphic_Update(WifiBattleMatchGraphic *graphic) {
    WifiBattleMatchGraphic_CellActorUpdate(&graphic->cellActor);
    WifiBattleMatchGraphic_BGUpdate(&graphic->bg);
}

CellActorUnit *WifiBattleMatchGraphic_GetCellActorUnit(WifiBattleMatchGraphic *graphic) {
    return WifiBattleMatchGraphic_CellActorGetUnit(&graphic->cellActor);
}

static void WifiBattleMatchGraphic_VBlank(TCB *tcb, void *data) {
    WifiBattleMatchGraphic *graphic = data;

    WifiBattleMatchGraphic_BGVBlank(&graphic->bg);
    WifiBattleMatchGraphic_CellActorVBlank(&graphic->cellActor);
}

static void WifiBattleMatchGraphic_BGInit(WifiBattleMatchGraphicBG *bg, HeapID heapId) {
    u32 i;

    MI_CpuFill8(bg, 0, sizeof(WifiBattleMatchGraphicBG));
    GFL_BGSystemCreate(heapId);
    BmpWindow_InitAllocator(heapId);
    GFL_BGSystemSetLCDConfig(&sLCDConfig);
    for (i = 0; i < NELEMS(sBGSetups); i++) {
        GFL_BGSystemCreateBG(sBGSetups[i].bg, &sBGSetups[i].setup, sBGSetups[i].mode);
        GFL_BGSystemClearBG(sBGSetups[i].bg);
        GFL_BGSystemSetBGEnabled(sBGSetups[i].bg, sBGSetups[i].enabled);
    }
}

static void WifiBattleMatchGraphic_BGFree(WifiBattleMatchGraphicBG *bg) {
    u32 i;

    for (i = 0; i < NELEMS(sBGSetups); i++) {
        GFL_BGSystemReleaseBG(sBGSetups[i].bg);
    }
    BmpWindow_FreeAllocator();
    GFL_BGSystemFree();
    MI_CpuFill8(bg, 0, sizeof(WifiBattleMatchGraphicBG));
}

static void WifiBattleMatchGraphic_BGUpdate(WifiBattleMatchGraphicBG *bg) {
}

static void WifiBattleMatchGraphic_BGVBlank(WifiBattleMatchGraphicBG *bg) {
    GFL_BGSystemUpdate();
}

static void WifiBattleMatchGraphic_CellActorInit(WifiBattleMatchGraphicCellActor *cellActor,
                                                 const BGSystemVRAMConfig *vramConfig, HeapID heapId) {
    MI_CpuFill8(cellActor, 0, sizeof(WifiBattleMatchGraphicCellActor));
    CellActorSystem_Create(&sCellActorSetup, vramConfig, heapId);
    cellActor->unit = CellActorUnit_Create(128, 0, heapId);
    CellActorUnit_UseSystemRenderer(cellActor->unit);
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_OBJ, TRUE);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_OBJ, TRUE);
}

static void WifiBattleMatchGraphic_CellActorFree(WifiBattleMatchGraphicCellActor *cellActor) {
    CellActorUnit_Delete(cellActor->unit);
    CellActorSystem_Delete();
    MI_CpuFill8(cellActor, 0, sizeof(WifiBattleMatchGraphicCellActor));
}

static void WifiBattleMatchGraphic_CellActorUpdate(WifiBattleMatchGraphicCellActor *cellActor) {
    CellActorSystem_Draw();
}

static void WifiBattleMatchGraphic_CellActorVBlank(WifiBattleMatchGraphicCellActor *cellActor) {
    CellActorSystem_VBlank();
}

static CellActorUnit *WifiBattleMatchGraphic_CellActorGetUnit(WifiBattleMatchGraphicCellActor *cellActor) {
    return cellActor->unit;
}
