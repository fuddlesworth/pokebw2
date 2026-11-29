// The ROM names this file pkwd_selectscreen_graphic.c.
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
#include "pokestar/pokestar_select_screen_graphic.h"
#include "system/ui/ui_gf_font.h"

// The BGs and cell actors of Pokéstar Studios' movie select screen, named after the ROM's
// "pkwd_selectscreen_graphic.c"

#define BG_COUNT 8

typedef struct {
    // The BG system's state: never read or written
    u32 state;
} PokestarSelectScreenBG;

typedef struct {
    CellActorUnit *unit;
} PokestarSelectScreenCellActor;

struct PokestarSelectScreenGraphic {
    PokestarSelectScreenBG bg;
    PokestarSelectScreenCellActor cellActor;
    // The 3D system of the template that this is copied from, which this does not use
    u32 unused8;
    TCB *vblankTask;
};

typedef struct {
    u32 bg;
    BGSetup setup;
    u32 mode;
    u32 enabled;
} PokestarSelectScreenBGSetup;

static void PokestarSelectScreenGraphic_VBlank(TCB *tcb, void *data);
static void PokestarSelectScreenBG_Init(PokestarSelectScreenBG *bg, HeapID heapId);
static void PokestarSelectScreenBG_Free(PokestarSelectScreenBG *bg);
static void PokestarSelectScreenBG_Update(PokestarSelectScreenBG *bg);
static void PokestarSelectScreenBG_VBlank(PokestarSelectScreenBG *bg);
static void PokestarSelectScreenCellActor_Init(PokestarSelectScreenCellActor *cellActor,
                                               const BGSystemVRAMConfig *vramConfig, HeapID heapId);
static void PokestarSelectScreenCellActor_Free(PokestarSelectScreenCellActor *cellActor);
static void PokestarSelectScreenCellActor_Update(PokestarSelectScreenCellActor *cellActor);
static void PokestarSelectScreenCellActor_VBlank(PokestarSelectScreenCellActor *cellActor);
static CellActorUnit *PokestarSelectScreenCellActor_GetUnit(PokestarSelectScreenCellActor *cellActor);

static const BGSystemLCDConfig sPokestarSelectScreenLCDConfig = { GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BGMODE_0,
                                                                  GX_BG0_AS_2D };
static const CellActorSystemSetup sPokestarSelectScreenCellActorSetup = { 0, 0,  0,  512, 4,  124, 4, 124,
                                                                          0, 32, 32, 32,  32, 16,  16 };

static const BGSystemVRAMConfig sPokestarSelectScreenVRAMConfig = {
    GX_VRAM_BG_128_A,  GX_VRAM_BGEXTPLTT_NONE,  GX_VRAM_SUB_BG_128_C,        GX_VRAM_SUB_BGEXTPLTT_NONE,
    GX_VRAM_OBJ_128_B, GX_VRAM_OBJEXTPLTT_NONE, GX_VRAM_SUB_OBJ_128_D,       GX_VRAM_SUB_OBJEXTPLTT_NONE,
    GX_VRAM_TEX_NONE,  GX_VRAM_TEXPLTT_NONE,    GX_OBJVRAMMODE_CHAR_1D_128K, GX_OBJVRAMMODE_CHAR_1D_128K,
};

static const PokestarSelectScreenBGSetup sPokestarSelectScreenBGSetups[BG_COUNT] = {
    { 0,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x0000), GX_BG_CHARBASE(0x4000), 0x8000,
        GX_BG_EXTPLTT_01, 0, GX_BG_AREAOVER_XLU, 0 },
      BGMODE_TEXT,
      TRUE },
    { 1,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x1000), GX_BG_CHARBASE(0x8000), 0x8000,
        GX_BG_EXTPLTT_01, 1, GX_BG_AREAOVER_XLU, 0 },
      BGMODE_TEXT,
      TRUE },
    { 2,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x2000), GX_BG_CHARBASE(0x10000), 0x8000,
        GX_BG_EXTPLTT_01, 2, GX_BG_AREAOVER_XLU, 0 },
      BGMODE_TEXT,
      TRUE },
    { 3,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x3000), GX_BG_CHARBASE(0x18000), 0x8000,
        GX_BG_EXTPLTT_01, 3, GX_BG_AREAOVER_XLU, 0 },
      BGMODE_TEXT,
      TRUE },
    { 4,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x0000), GX_BG_CHARBASE(0x4000), 0x8000,
        GX_BG_EXTPLTT_01, 0, GX_BG_AREAOVER_XLU, 0 },
      BGMODE_TEXT,
      TRUE },
    { 5,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x1000), GX_BG_CHARBASE(0x8000), 0x8000,
        GX_BG_EXTPLTT_01, 1, GX_BG_AREAOVER_XLU, 0 },
      BGMODE_TEXT,
      TRUE },
    { 6,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x2000), GX_BG_CHARBASE(0x10000), 0x8000,
        GX_BG_EXTPLTT_01, 2, GX_BG_AREAOVER_XLU, 0 },
      BGMODE_TEXT,
      TRUE },
    { 7,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x3000), GX_BG_CHARBASE(0x14000), 0x8000,
        GX_BG_EXTPLTT_01, 3, GX_BG_AREAOVER_XLU, 0 },
      BGMODE_TEXT,
      TRUE }
};

PokestarSelectScreenGraphic *PokestarSelectScreenGraphic_Create(u32 layout, HeapID heapId) {
    PokestarSelectScreenGraphic *graphic =
        GFL_HeapAllocate(heapId, sizeof(PokestarSelectScreenGraphic), FALSE, "pkwd_selectscreen_graphic.c", 319);

    MI_CpuFill8(graphic, 0, sizeof(PokestarSelectScreenGraphic));
    G2_BlendNone();
    G2S_BlendNone();
    GX_SetVisibleWnd(GX_WNDMASK_NONE);
    GXS_SetVisibleWnd(GX_WNDMASK_NONE);
    GFL_BGSystemInitVRAM(GX_VRAM_NONE);
    GFL_BGSystemSetVRAMBanks(&sPokestarSelectScreenVRAMConfig);
    GFL_BGSystemSetDisplayLayout(layout);
    GFL_BGSystemEnableEngines();
    GFL_BGSystemDisableAllA();
    GFL_BGSystemDisableAllB();
    GFL_TextRndInitColorIndexLUT();
    PokestarSelectScreenBG_Init(&graphic->bg, heapId);
    PokestarSelectScreenCellActor_Init(&graphic->cellActor, &sPokestarSelectScreenVRAMConfig, heapId);
    graphic->vblankTask = GFL_VBlankTCBAdd(PokestarSelectScreenGraphic_VBlank, graphic, 0);
    return graphic;
}

void PokestarSelectScreenGraphic_Free(PokestarSelectScreenGraphic *graphic) {
    GFL_TCBRemove(graphic->vblankTask);
    PokestarSelectScreenCellActor_Free(&graphic->cellActor);
    PokestarSelectScreenBG_Free(&graphic->bg);
    GFL_TextRndResetColorIndexLUT();
    G2_BlendNone();
    G2S_BlendNone();
    GX_SetVisibleWnd(GX_WNDMASK_NONE);
    GXS_SetVisibleWnd(GX_WNDMASK_NONE);
    MI_CpuFill8(graphic, 0, sizeof(PokestarSelectScreenGraphic));
    GFL_HeapFree(graphic);
}

void PokestarSelectScreenGraphic_Update(PokestarSelectScreenGraphic *graphic) {
    PokestarSelectScreenCellActor_Update(&graphic->cellActor);
    PokestarSelectScreenBG_Update(&graphic->bg);
}

CellActorUnit *PokestarSelectScreenGraphic_GetCellActorUnit(PokestarSelectScreenGraphic *graphic) {
    return PokestarSelectScreenCellActor_GetUnit(&graphic->cellActor);
}

static void PokestarSelectScreenGraphic_VBlank(TCB *tcb, void *data) {
    PokestarSelectScreenGraphic *graphic = data;

    PokestarSelectScreenBG_VBlank(&graphic->bg);
    PokestarSelectScreenCellActor_VBlank(&graphic->cellActor);
}

static void PokestarSelectScreenBG_Init(PokestarSelectScreenBG *bg, HeapID heapId) {
    u32 i;

    MI_CpuFill8(bg, 0, sizeof(PokestarSelectScreenBG));
    GFL_BGSystemCreate(heapId);
    BmpWindow_InitAllocator(heapId);
    GFL_BGSystemSetLCDConfig(&sPokestarSelectScreenLCDConfig);
    for (i = 0; i < NELEMS(sPokestarSelectScreenBGSetups); i++) {
        GFL_BGSystemCreateBG(sPokestarSelectScreenBGSetups[i].bg, &sPokestarSelectScreenBGSetups[i].setup,
                             sPokestarSelectScreenBGSetups[i].mode);
        GFL_BGSystemClearBG(sPokestarSelectScreenBGSetups[i].bg);
        GFL_BGSystemSetBGEnabled(sPokestarSelectScreenBGSetups[i].bg, sPokestarSelectScreenBGSetups[i].enabled);
    }
}

static void PokestarSelectScreenBG_Free(PokestarSelectScreenBG *bg) {
    u32 i;

    for (i = 0; i < NELEMS(sPokestarSelectScreenBGSetups); i++) {
        GFL_BGSystemReleaseBG(sPokestarSelectScreenBGSetups[i].bg);
    }
    BmpWindow_FreeAllocator();
    GFL_BGSystemFree();
    MI_CpuFill8(bg, 0, sizeof(PokestarSelectScreenBG));
}

static void PokestarSelectScreenBG_Update(PokestarSelectScreenBG *bg) {
}

static void PokestarSelectScreenBG_VBlank(PokestarSelectScreenBG *bg) {
    GFL_BGSystemUpdate();
}

static void PokestarSelectScreenCellActor_Init(PokestarSelectScreenCellActor *cellActor,
                                               const BGSystemVRAMConfig *vramConfig, HeapID heapId) {
    MI_CpuFill8(cellActor, 0, sizeof(PokestarSelectScreenCellActor));
    CellActorSystem_Create(&sPokestarSelectScreenCellActorSetup, vramConfig, heapId);
    cellActor->unit = CellActorUnit_Create(128, 0, heapId);
    CellActorUnit_UseSystemRenderer(cellActor->unit);
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_OBJ, TRUE);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_OBJ, TRUE);
}

static void PokestarSelectScreenCellActor_Free(PokestarSelectScreenCellActor *cellActor) {
    CellActorUnit_Delete(cellActor->unit);
    CellActorSystem_Delete();
    MI_CpuFill8(cellActor, 0, sizeof(PokestarSelectScreenCellActor));
}

static void PokestarSelectScreenCellActor_Update(PokestarSelectScreenCellActor *cellActor) {
    CellActorSystem_Draw();
}

static void PokestarSelectScreenCellActor_VBlank(PokestarSelectScreenCellActor *cellActor) {
    CellActorSystem_VBlank();
}

static CellActorUnit *PokestarSelectScreenCellActor_GetUnit(PokestarSelectScreenCellActor *cellActor) {
    return cellActor->unit;
}
