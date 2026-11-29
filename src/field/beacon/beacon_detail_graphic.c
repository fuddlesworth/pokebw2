// The ROM names this file beacon_detail_gra.c.
#include "types.h"
#include "field/beacon/beacon_detail_graphic.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"
#include "gfl/task/task_tcb.h"
#include "nitro/gx.h"
#include "system/ui/ui_gf_font.h"

// The BGs and cell actors of the screen of a beacon's details, named after the ROM's "beacon_detail_gra.c"

#define BG_COUNT 8

typedef struct {
    u32 unk0;
} BeaconDetailBG;

typedef struct {
    CellActorUnit *unit;
    CellActorRenderer *renderer;
} BeaconDetailCellActor;

struct BeaconDetailGraphic {
    BeaconDetailBG bg;
    BeaconDetailCellActor cellActor;
    TCB *vblankTask;
};

typedef struct {
    u32 bg;
    BGSetup setup;
    u32 mode;
    u32 enabled;
} BeaconDetailBGSetup;

static void BeaconDetailGraphic_VBlank(TCB *tcb, void *data);
static void BeaconDetailBG_Init(BeaconDetailBG *bg, HeapID heapId);
static void BeaconDetailBG_Free(BeaconDetailBG *bg);
static void BeaconDetailBG_Update(BeaconDetailBG *bg);
static void BeaconDetailBG_VBlank(BeaconDetailBG *bg);
static void BeaconDetailCellActor_Init(BeaconDetailCellActor *cellActor, const BGSysVRAMConfig *vramConfig,
                                       HeapID heapId);
static void BeaconDetailCellActor_Free(BeaconDetailCellActor *cellActor);
static void BeaconDetailCellActor_Update(BeaconDetailCellActor *cellActor);
static void BeaconDetailCellActor_VBlank(BeaconDetailCellActor *cellActor);
static CellActorUnit *BeaconDetailCellActor_GetUnit(BeaconDetailCellActor *cellActor);

static const BGSysLCDConfig sBeaconDetailLCDConfig = { GX_DISPMODE_GRAPHICS, GX_BGMODE_5, GX_BGMODE_0, GX_BG0_AS_2D };
static const ClActSysSetup sBeaconDetailCellActorSetup = { 0, 0, 0, 512, 4, 124, 4, 124, 0, 32, 32, 32, 32, 16, 16 };

static const BGSysVRAMConfig sBeaconDetailVRAMConfig = {
    GX_VRAM_A | GX_VRAM_D, GX_VRAM_BGEXTPLTT_NONE,  GX_VRAM_SUB_BG_128_C,       GX_VRAM_SUB_BGEXTPLTT_NONE,
    GX_VRAM_OBJ_128_B,     GX_VRAM_OBJEXTPLTT_NONE, GX_VRAM_SUB_OBJ_16_I,       GX_VRAM_SUB_OBJEXTPLTT_NONE,
    GX_VRAM_TEX_NONE,      GX_VRAM_TEXPLTT_NONE,    GX_OBJVRAMMODE_CHAR_1D_32K, GX_OBJVRAMMODE_CHAR_1D_32K,
};

// The upper screen's panels scroll in from above and below, so their BGs are two screens tall
static const BeaconDetailBGSetup sBeaconDetailBGSetups[BG_COUNT] = {
    { 0,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x0000), GX_BG_CHARBASE(0x4000), 0x4000,
        GX_BG_EXTPLTT_01, 0, GX_BG_AREAOVER_XLU, 0 },
      BGMODE_TEXT,
      TRUE },
    { 1,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x1000), GX_BG_CHARBASE(0x8000), 0x8000,
        GX_BG_EXTPLTT_01, 1, GX_BG_AREAOVER_XLU, 0 },
      BGMODE_TEXT,
      TRUE },
    { 2,
      { 0, 0, 0x1000, 0, BGRES_256x256, GX_BG_COLORMODE_256, GX_BG_SCRBASE(0x2000), GX_BG_CHARBASE(0x20000), 0x8000,
        GX_BG_EXTPLTT_01, 2, GX_BG_AREAOVER_XLU, 0 },
      BGMODE_EXTENDED,
      TRUE },
    { 3,
      { 0, 0, 0x1000, 0, BGRES_256x256, GX_BG_COLORMODE_256, GX_BG_SCRBASE(0x3000), GX_BG_CHARBASE(0x30000), 0x8000,
        GX_BG_EXTPLTT_01, 3, GX_BG_AREAOVER_XLU, 0 },
      BGMODE_EXTENDED,
      TRUE },
    { 4,
      { 0, 0, 0x1000, 0, BGRES_256x512, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x0000), GX_BG_CHARBASE(0x10000), 0x8000,
        GX_BG_EXTPLTT_01, 0, GX_BG_AREAOVER_XLU, 0 },
      BGMODE_TEXT,
      TRUE },
    { 5,
      { 0, 0, 0x1000, 0, BGRES_256x512, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x1000), GX_BG_CHARBASE(0x18000), 0x8000,
        GX_BG_EXTPLTT_01, 1, GX_BG_AREAOVER_XLU, 0 },
      BGMODE_TEXT,
      TRUE },
    { 6,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x2000), GX_BG_CHARBASE(0x4000), 0x8000,
        GX_BG_EXTPLTT_01, 2, GX_BG_AREAOVER_XLU, 0 },
      BGMODE_TEXT,
      TRUE },
    { 7,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x3000), GX_BG_CHARBASE(0x4000), 0x8000,
        GX_BG_EXTPLTT_01, 3, GX_BG_AREAOVER_XLU, 0 },
      BGMODE_TEXT,
      TRUE }
};

BeaconDetailGraphic *BeaconDetailGraphic_Create(u32 layout, HeapID heapId) {
    BeaconDetailGraphic *graphic =
        GFL_HeapAllocate(heapId, sizeof(BeaconDetailGraphic), FALSE, "beacon_detail_gra.c", 317);

    MI_CpuFill8(graphic, 0, sizeof(BeaconDetailGraphic));
    G2_BlendNone();
    G2S_BlendNone();
    GX_SetVisibleWnd(GX_WNDMASK_NONE);
    GXS_SetVisibleWnd(GX_WNDMASK_NONE);
    GFL_BGSysInitVRAM(GX_VRAM_NONE);
    GFL_BGSysSetVRAMBanks(&sBeaconDetailVRAMConfig);
    GFL_BGSysSetDisplayLayout(layout);
    GFL_BGSysEnableEngines();
    GFL_BGSysDisableAllA();
    GFL_BGSysDisableAllB();
    GFL_TextRndInitColorIndexLUT();
    BeaconDetailBG_Init(&graphic->bg, heapId);
    BeaconDetailCellActor_Init(&graphic->cellActor, &sBeaconDetailVRAMConfig, heapId);
    graphic->vblankTask = GFL_VBlankTCBAdd(BeaconDetailGraphic_VBlank, graphic, 0);
    return graphic;
}

void BeaconDetailGraphic_Free(BeaconDetailGraphic *graphic) {
    GFL_TCBRemove(graphic->vblankTask);
    BeaconDetailCellActor_Free(&graphic->cellActor);
    BeaconDetailBG_Free(&graphic->bg);
    GFL_TextRndResetColorIndexLUT();
    G2_BlendNone();
    G2S_BlendNone();
    GX_SetVisibleWnd(GX_WNDMASK_NONE);
    GXS_SetVisibleWnd(GX_WNDMASK_NONE);
    MI_CpuFill8(graphic, 0, sizeof(BeaconDetailGraphic));
    GFL_HeapFree(graphic);
}

void BeaconDetailGraphic_Update(BeaconDetailGraphic *graphic) {
    BeaconDetailCellActor_Update(&graphic->cellActor);
    BeaconDetailBG_Update(&graphic->bg);
}

CellActorUnit *BeaconDetailGraphic_GetCellActorUnit(BeaconDetailGraphic *graphic) {
    return BeaconDetailCellActor_GetUnit(&graphic->cellActor);
}

static void BeaconDetailGraphic_VBlank(TCB *tcb, void *data) {
    BeaconDetailGraphic *graphic = data;

    BeaconDetailBG_VBlank(&graphic->bg);
    BeaconDetailCellActor_VBlank(&graphic->cellActor);
}

static void BeaconDetailBG_Init(BeaconDetailBG *bg, HeapID heapId) {
    u32 i;

    MI_CpuFill8(bg, 0, sizeof(BeaconDetailBG));
    GFL_BGSysCreate(heapId);
    BmpWin_InitAllocator(heapId);
    GFL_BGSysSetLCDConfig(&sBeaconDetailLCDConfig);
    for (i = 0; i < NELEMS(sBeaconDetailBGSetups); i++) {
        GFL_BGSysCreateBG(sBeaconDetailBGSetups[i].bg, &sBeaconDetailBGSetups[i].setup, sBeaconDetailBGSetups[i].mode);
        GFL_BGSysClearBG(sBeaconDetailBGSetups[i].bg);
        GFL_BGSysSetBGEnabled(sBeaconDetailBGSetups[i].bg, sBeaconDetailBGSetups[i].enabled);
    }
}

static void BeaconDetailBG_Free(BeaconDetailBG *bg) {
    u32 i;

    for (i = 0; i < NELEMS(sBeaconDetailBGSetups); i++) {
        GFL_BGSysReleaseBG(sBeaconDetailBGSetups[i].bg);
    }
    BmpWin_FreeAllocator();
    GFL_BGSysFree();
    MI_CpuFill8(bg, 0, sizeof(BeaconDetailBG));
}

static void BeaconDetailBG_Update(BeaconDetailBG *bg) {
}

static void BeaconDetailBG_VBlank(BeaconDetailBG *bg) {
    GFL_BGSysUpdate();
}

// The unit draws through a renderer of its own, whose sub screen's surface is the default one's: the screens'
// actors are positioned on a surface
static void BeaconDetailCellActor_Init(BeaconDetailCellActor *cellActor, const BGSysVRAMConfig *vramConfig,
                                       HeapID heapId) {
    MI_CpuFill8(cellActor, 0, sizeof(BeaconDetailCellActor));
    ClActSys_Create(&sBeaconDetailCellActorSetup, vramConfig, heapId);
    cellActor->unit = ClActUnit_Create(128, 0, heapId);
    {
        ClActSurfaceSetup surfaces[] = {
            { 0, 0, 256, 192, 0, 0 },
            { 0, 512, 256, 192, 1, 0 },
        };

        cellActor->renderer = ClActRenderer_Create(surfaces, NELEMS(surfaces), heapId);
    }
    ClActRenderer_SetCulling(cellActor->renderer, TRUE);
    ClActUnit_SetRenderer(cellActor->unit, cellActor->renderer);
    GFL_BGSysSetBGEnabledA(GX_PLANEMASK_OBJ, TRUE);
    GFL_BGSysSetBGEnabledB(GX_PLANEMASK_OBJ, TRUE);
}

static void BeaconDetailCellActor_Free(BeaconDetailCellActor *cellActor) {
    ClActRenderer_Delete(cellActor->renderer);
    ClActUnit_Delete(cellActor->unit);
    ClActSys_Delete();
    MI_CpuFill8(cellActor, 0, sizeof(BeaconDetailCellActor));
}

static void BeaconDetailCellActor_Update(BeaconDetailCellActor *cellActor) {
    ClActSys_Draw();
}

static void BeaconDetailCellActor_VBlank(BeaconDetailCellActor *cellActor) {
    ClActSys_VBlank();
}

static CellActorUnit *BeaconDetailCellActor_GetUnit(BeaconDetailCellActor *cellActor) {
    return cellActor->unit;
}
