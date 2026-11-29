// The ROM names this file pkwd_book_graphic.c.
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
#include "pokestar/pokestar_book_graphic.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_palette_anim.h"

// The BGs and cell actors of Pokéstar Studios' scenario book, named after the ROM's
// "pkwd_book_graphic.c"

#define BG_COUNT 8

typedef struct {
    u32 unk0;
} PokestarBookBG;

typedef struct {
    CellActorUnit *unit;
} PokestarBookCellActor;

struct PokestarBookGraphic {
    PokestarBookBG bg;
    PokestarBookCellActor cellActor;
    u32 unk8;
    TCB *vblankTask;
    PaletteFade *paletteFade;
};

typedef struct {
    u32 bg;
    BGSetup setup;
    u32 mode;
    u32 enabled;
} PokestarBookBGSetup;

static void PokestarBookGraphic_VBlank(TCB *tcb, void *data);
static void PokestarBookBG_Init(PokestarBookBG *bg, HeapID heapId);
static void PokestarBookBG_Free(PokestarBookBG *bg);
static void PokestarBookBG_Update(PokestarBookBG *bg);
static void PokestarBookBG_VBlank(PokestarBookBG *bg);
static void PokestarBookCellActor_Init(PokestarBookCellActor *cellActor, const BGSystemVRAMConfig *vramConfig,
                                       HeapID heapId);
static void PokestarBookCellActor_Free(PokestarBookCellActor *cellActor);
static void PokestarBookCellActor_Update(PokestarBookCellActor *cellActor);
static void PokestarBookCellActor_VBlank(PokestarBookCellActor *cellActor);
static CellActorUnit *PokestarBookCellActor_GetUnit(PokestarBookCellActor *cellActor);

static const BGSystemLCDConfig sPokestarBookLCDConfig = { GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BGMODE_0,
                                                          GX_BG0_AS_2D };
static const CellActorSystemSetup sPokestarBookCellActorSetup = { 0, 0,  0,  512, 4,  124, 4, 124,
                                                                  0, 32, 32, 32,  32, 16,  16 };

static const BGSystemVRAMConfig sPokestarBookVRAMConfig = {
    GX_VRAM_BG_128_A,  GX_VRAM_BGEXTPLTT_NONE,  GX_VRAM_SUB_BG_128_C,        GX_VRAM_SUB_BGEXTPLTT_NONE,
    GX_VRAM_OBJ_128_B, GX_VRAM_OBJEXTPLTT_NONE, GX_VRAM_SUB_OBJ_128_D,       GX_VRAM_SUB_OBJEXTPLTT_NONE,
    GX_VRAM_TEX_NONE,  GX_VRAM_TEXPLTT_NONE,    GX_OBJVRAMMODE_CHAR_1D_128K, GX_OBJVRAMMODE_CHAR_1D_128K,
};

static const PokestarBookBGSetup sPokestarBookBGSetups[BG_COUNT] = {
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
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x1000), GX_BG_CHARBASE(0x10000), 0x8000,
        GX_BG_EXTPLTT_01, 2, GX_BG_AREAOVER_XLU, 0 },
      BGMODE_TEXT,
      TRUE },
    { 3,
      { 0, 0, 0x2000, 0, BGRES_512x512, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x2000), GX_BG_CHARBASE(0x18000), 0x8000,
        GX_BG_EXTPLTT_01, 3, GX_BG_AREAOVER_XLU, 0 },
      BGMODE_TEXT,
      TRUE },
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

PokestarBookGraphic *PokestarBookGraphic_Create(u32 layout, HeapID heapId) {
    PokestarBookGraphic *graphic =
        GFL_HeapAllocate(heapId, sizeof(PokestarBookGraphic), FALSE, "pkwd_book_graphic.c", 454);

    MI_CpuFill8(graphic, 0, sizeof(PokestarBookGraphic));
    G2_BlendNone();
    G2S_BlendNone();
    GX_SetVisibleWnd(GX_WNDMASK_NONE);
    GXS_SetVisibleWnd(GX_WNDMASK_NONE);
    GFL_BGSystemInitVRAM(GX_VRAM_NONE);
    GFL_BGSystemSetVRAMBanks(&sPokestarBookVRAMConfig);
    GFL_BGSystemSetDisplayLayout(layout);
    GFL_BGSystemEnableEngines();
    GFL_BGSystemDisableAllA();
    GFL_BGSystemDisableAllB();
    GFL_TextRndInitColorIndexLUT();
    PokestarBookBG_Init(&graphic->bg, heapId);
    PokestarBookCellActor_Init(&graphic->cellActor, &sPokestarBookVRAMConfig, heapId);
    graphic->paletteFade = PaletteFade_Create(heapId);
    graphic->vblankTask = GFL_VBlankTCBAdd(PokestarBookGraphic_VBlank, graphic, 0);
    return graphic;
}

void PokestarBookGraphic_Free(PokestarBookGraphic *graphic) {
    GFL_TCBRemove(graphic->vblankTask);
    PokestarBookCellActor_Free(&graphic->cellActor);
    PokestarBookBG_Free(&graphic->bg);
    PaletteFade_Free(graphic->paletteFade);
    GFL_TextRndResetColorIndexLUT();
    G2_BlendNone();
    G2S_BlendNone();
    GX_SetVisibleWnd(GX_WNDMASK_NONE);
    GXS_SetVisibleWnd(GX_WNDMASK_NONE);
    MI_CpuFill8(graphic, 0, sizeof(PokestarBookGraphic));
    GFL_HeapFree(graphic);
}

void PokestarBookGraphic_Update(PokestarBookGraphic *graphic) {
    PokestarBookCellActor_Update(&graphic->cellActor);
    PokestarBookBG_Update(&graphic->bg);
}

void PokestarBookGraphic_Begin3D(PokestarBookGraphic *graphic) {
}

void PokestarBookGraphic_End3D(PokestarBookGraphic *graphic) {
}

CellActorUnit *PokestarBookGraphic_GetCellActorUnit(PokestarBookGraphic *graphic) {
    return PokestarBookCellActor_GetUnit(&graphic->cellActor);
}

static void PokestarBookGraphic_VBlank(TCB *tcb, void *data) {
    PokestarBookGraphic *graphic = data;

    PokestarBookBG_VBlank(&graphic->bg);
    PokestarBookCellActor_VBlank(&graphic->cellActor);
    PaletteFade_Transfer(graphic->paletteFade);
}

static void PokestarBookBG_Init(PokestarBookBG *bg, HeapID heapId) {
    u32 i;

    MI_CpuFill8(bg, 0, sizeof(PokestarBookBG));
    GFL_BGSystemCreate(heapId);
    BmpWindow_InitAllocator(heapId);
    GFL_BGSystemSetLCDConfig(&sPokestarBookLCDConfig);
    for (i = 0; i < NELEMS(sPokestarBookBGSetups); i++) {
        GFL_BGSystemCreateBG(sPokestarBookBGSetups[i].bg, &sPokestarBookBGSetups[i].setup,
                             sPokestarBookBGSetups[i].mode);
        GFL_BGSystemClearBG(sPokestarBookBGSetups[i].bg);
        GFL_BGSystemSetBGEnabled(sPokestarBookBGSetups[i].bg, sPokestarBookBGSetups[i].enabled);
    }
}

static void PokestarBookBG_Free(PokestarBookBG *bg) {
    u32 i;

    for (i = 0; i < NELEMS(sPokestarBookBGSetups); i++) {
        GFL_BGSystemReleaseBG(sPokestarBookBGSetups[i].bg);
    }
    BmpWindow_FreeAllocator();
    GFL_BGSystemFree();
    MI_CpuFill8(bg, 0, sizeof(PokestarBookBG));
}

static void PokestarBookBG_Update(PokestarBookBG *bg) {
}

static void PokestarBookBG_VBlank(PokestarBookBG *bg) {
    GFL_BGSystemUpdate();
}

static void PokestarBookCellActor_Init(PokestarBookCellActor *cellActor, const BGSystemVRAMConfig *vramConfig,
                                       HeapID heapId) {
    MI_CpuFill8(cellActor, 0, sizeof(PokestarBookCellActor));
    CellActorSystem_Create(&sPokestarBookCellActorSetup, vramConfig, heapId);
    cellActor->unit = CellActorUnit_Create(128, 0, heapId);
    CellActorUnit_UseSystemRenderer(cellActor->unit);
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_OBJ, TRUE);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_OBJ, TRUE);
}

static void PokestarBookCellActor_Free(PokestarBookCellActor *cellActor) {
    CellActorUnit_Delete(cellActor->unit);
    CellActorSystem_Delete();
    MI_CpuFill8(cellActor, 0, sizeof(PokestarBookCellActor));
}

static void PokestarBookCellActor_Update(PokestarBookCellActor *cellActor) {
    CellActorSystem_Draw();
}

static void PokestarBookCellActor_VBlank(PokestarBookCellActor *cellActor) {
    CellActorSystem_VBlank();
}

static CellActorUnit *PokestarBookCellActor_GetUnit(PokestarBookCellActor *cellActor) {
    return cellActor->unit;
}
