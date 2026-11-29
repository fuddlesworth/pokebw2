// The ROM names this file pkwd_count_graphic.c.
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
#include "pokestar/pokestar_count_graphic.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_palette_anim.h"

// The BGs, cell actors and palette fades of the Pokéstar Studios movie's opening, named after the ROM's
// "pkwd_count_graphic.c"

#define BG_COUNT 8

typedef struct {
    u32 padding0;
} PokestarCountBG;

typedef struct {
    CellActorUnit *unit;
} PokestarCountCellActor;

struct PokestarCountGraphic {
    PokestarCountBG bg;
    PokestarCountCellActor cellActor;
    u32 padding8;
    TCB *vblankTask;
    PaletteFade *paletteFade;
};

typedef struct {
    u32 bg;
    BGSetup setup;
    u32 mode;
    u32 enabled;
} PokestarCountBGSetup;

static void PokestarCountGraphic_VBlank(TCB *tcb, void *data);
static void PokestarCountBG_Init(PokestarCountBG *bg, HeapID heapId);
static void PokestarCountBG_Free(PokestarCountBG *bg);
static void PokestarCountBG_Update(PokestarCountBG *bg);
static void PokestarCountBG_VBlank(PokestarCountBG *bg);
static void PokestarCountCellActor_Init(PokestarCountCellActor *cellActor, const BGSystemVRAMConfig *vramConfig,
                                        HeapID heapId);
static void PokestarCountCellActor_Free(PokestarCountCellActor *cellActor);
static void PokestarCountCellActor_Update(PokestarCountCellActor *cellActor);
static void PokestarCountCellActor_VBlank(PokestarCountCellActor *cellActor);
static CellActorUnit *PokestarCountCellActor_GetUnit(PokestarCountCellActor *cellActor);

static const BGSystemLCDConfig sPokestarCountLCDConfig = { GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BGMODE_0,
                                                           GX_BG0_AS_2D };
static const CellActorSystemSetup sPokestarCountCellActorSetup = { 0, 0,  0,  512, 4,  124, 4, 124,
                                                                   0, 32, 32, 32,  32, 16,  16 };

static const BGSystemVRAMConfig sPokestarCountVRAMConfig = {
    GX_VRAM_BG_128_A,  GX_VRAM_BGEXTPLTT_NONE,  GX_VRAM_SUB_BG_128_C,        GX_VRAM_SUB_BGEXTPLTT_NONE,
    GX_VRAM_OBJ_128_B, GX_VRAM_OBJEXTPLTT_NONE, GX_VRAM_SUB_OBJ_128_D,       GX_VRAM_SUB_OBJEXTPLTT_NONE,
    GX_VRAM_TEX_NONE,  GX_VRAM_TEXPLTT_NONE,    GX_OBJVRAMMODE_CHAR_1D_128K, GX_OBJVRAMMODE_CHAR_1D_32K,
};

static const PokestarCountBGSetup sPokestarCountBGSetups[BG_COUNT] = {
    { 0,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x0000), GX_BG_CHARBASE(0x4000), 0x4000,
        GX_BG_EXTPLTT_01, 0, GX_BG_AREAOVER_XLU, 0 },
      BGMODE_TEXT,
      TRUE },
    { 1,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x0800), GX_BG_CHARBASE(0x8000), 0x8000,
        GX_BG_EXTPLTT_01, 1, GX_BG_AREAOVER_XLU, 0 },
      BGMODE_TEXT,
      TRUE },
    { 2,
      { 0, 0, 0x2000, 0, BGRES_512x512, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x1000), GX_BG_CHARBASE(0x10000), 0x8000,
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
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x1000), GX_BG_CHARBASE(0x10000), 0x8000,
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

PokestarCountGraphic *PokestarCountGraphic_Create(u32 layout, HeapID heapId) {
    PokestarCountGraphic *graphic =
        GFL_HeapAllocate(heapId, sizeof(PokestarCountGraphic), FALSE, "pkwd_count_graphic.c", 454);

    MI_CpuFill8(graphic, 0, sizeof(PokestarCountGraphic));
    G2_BlendNone();
    G2S_BlendNone();
    GX_SetVisibleWnd(GX_WNDMASK_NONE);
    GXS_SetVisibleWnd(GX_WNDMASK_NONE);
    GFL_BGSystemInitVRAM(GX_VRAM_NONE);
    GFL_BGSystemSetVRAMBanks(&sPokestarCountVRAMConfig);
    GFL_BGSystemSetDisplayLayout(layout);
    GFL_BGSystemEnableEngines();
    GFL_BGSystemDisableAllA();
    GFL_BGSystemDisableAllB();
    GFL_TextRndInitColorIndexLUT();
    PokestarCountBG_Init(&graphic->bg, heapId);
    PokestarCountCellActor_Init(&graphic->cellActor, &sPokestarCountVRAMConfig, heapId);
    graphic->paletteFade = PaletteFade_Create(heapId);
    graphic->vblankTask = GFL_VBlankTCBAdd(PokestarCountGraphic_VBlank, graphic, 0);
    return graphic;
}

void PokestarCountGraphic_Free(PokestarCountGraphic *graphic) {
    GFL_TCBRemove(graphic->vblankTask);
    PokestarCountCellActor_Free(&graphic->cellActor);
    PokestarCountBG_Free(&graphic->bg);
    PaletteFade_Free(graphic->paletteFade);
    GFL_TextRndResetColorIndexLUT();
    G2_BlendNone();
    G2S_BlendNone();
    GX_SetVisibleWnd(GX_WNDMASK_NONE);
    GXS_SetVisibleWnd(GX_WNDMASK_NONE);
    MI_CpuFill8(graphic, 0, sizeof(PokestarCountGraphic));
    GFL_HeapFree(graphic);
}

void PokestarCountGraphic_Update(PokestarCountGraphic *graphic) {
    PokestarCountCellActor_Update(&graphic->cellActor);
    PokestarCountBG_Update(&graphic->bg);
}

void PokestarCountGraphic_Unused1(PokestarCountGraphic *graphic) {
}

void PokestarCountGraphic_Unused2(PokestarCountGraphic *graphic) {
}

CellActorUnit *PokestarCountGraphic_GetCellActorUnit(PokestarCountGraphic *graphic) {
    return PokestarCountCellActor_GetUnit(&graphic->cellActor);
}

PaletteFade *PokestarCountGraphic_GetPaletteFade(PokestarCountGraphic *graphic) {
    return graphic->paletteFade;
}

static void PokestarCountGraphic_VBlank(TCB *tcb, void *data) {
    PokestarCountGraphic *graphic = data;

    PokestarCountBG_VBlank(&graphic->bg);
    PokestarCountCellActor_VBlank(&graphic->cellActor);
    PaletteFade_Transfer(graphic->paletteFade);
}

static void PokestarCountBG_Init(PokestarCountBG *bg, HeapID heapId) {
    u32 i;

    MI_CpuFill8(bg, 0, sizeof(PokestarCountBG));
    GFL_BGSystemCreate(heapId);
    BmpWindow_InitAllocator(heapId);
    GFL_BGSystemSetLCDConfig(&sPokestarCountLCDConfig);
    for (i = 0; i < NELEMS(sPokestarCountBGSetups); i++) {
        GFL_BGSystemCreateBG(sPokestarCountBGSetups[i].bg, &sPokestarCountBGSetups[i].setup,
                             sPokestarCountBGSetups[i].mode);
        GFL_BGSystemClearBG(sPokestarCountBGSetups[i].bg);
        GFL_BGSystemSetBGEnabled(sPokestarCountBGSetups[i].bg, sPokestarCountBGSetups[i].enabled);
    }
}

static void PokestarCountBG_Free(PokestarCountBG *bg) {
    u32 i;

    for (i = 0; i < NELEMS(sPokestarCountBGSetups); i++) {
        GFL_BGSystemReleaseBG(sPokestarCountBGSetups[i].bg);
    }
    BmpWindow_FreeAllocator();
    GFL_BGSystemFree();
    MI_CpuFill8(bg, 0, sizeof(PokestarCountBG));
}

static void PokestarCountBG_Update(PokestarCountBG *bg) {
}

static void PokestarCountBG_VBlank(PokestarCountBG *bg) {
    GFL_BGSystemUpdate();
}

static void PokestarCountCellActor_Init(PokestarCountCellActor *cellActor, const BGSystemVRAMConfig *vramConfig,
                                        HeapID heapId) {
    MI_CpuFill8(cellActor, 0, sizeof(PokestarCountCellActor));
    CellActorSystem_Create(&sPokestarCountCellActorSetup, vramConfig, heapId);
    cellActor->unit = CellActorUnit_Create(128, 0, heapId);
    CellActorUnit_UseSystemRenderer(cellActor->unit);
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_OBJ, TRUE);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_OBJ, TRUE);
}

static void PokestarCountCellActor_Free(PokestarCountCellActor *cellActor) {
    CellActorUnit_Delete(cellActor->unit);
    CellActorSystem_Delete();
    MI_CpuFill8(cellActor, 0, sizeof(PokestarCountCellActor));
}

static void PokestarCountCellActor_Update(PokestarCountCellActor *cellActor) {
    CellActorSystem_Draw();
}

static void PokestarCountCellActor_VBlank(PokestarCountCellActor *cellActor) {
    CellActorSystem_VBlank();
}

static CellActorUnit *PokestarCountCellActor_GetUnit(PokestarCountCellActor *cellActor) {
    return cellActor->unit;
}
