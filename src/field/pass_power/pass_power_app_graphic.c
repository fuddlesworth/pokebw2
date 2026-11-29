// The ROM names this file gpower_app_graphic.c.
#include "types.h"
#include "field/pass_power/pass_power_app_graphic.h"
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

// The BGs and cell actors of the Pass Power screen, named after the ROM's "gpower_app_graphic.c"

#define BG_COUNT 8

typedef struct {
    u32 unk0;
} PassPowerAppBG;

typedef struct {
    CellActorUnit *unit;
} PassPowerAppCellActor;

struct PassPowerAppGraphic {
    PassPowerAppBG bg;
    PassPowerAppCellActor cellActor;
    u32 unk8;
    TCB *vblankTask;
};

typedef struct {
    u32 bg;
    BGSetup setup;
    u32 mode;
    u32 enabled;
} PassPowerAppBGSetup;

static void PassPowerAppGraphic_VBlank(TCB *tcb, void *data);
static void PassPowerAppBG_Init(PassPowerAppBG *bg, HeapID heapId);
static void PassPowerAppBG_Free(PassPowerAppBG *bg);
static void PassPowerAppBG_Update(PassPowerAppBG *bg);
static void PassPowerAppBG_VBlank(PassPowerAppBG *bg);
static void PassPowerAppCellActor_Init(PassPowerAppCellActor *cellActor, const BGSystemVRAMConfig *vramConfig,
                                       HeapID heapId);
static void PassPowerAppCellActor_Free(PassPowerAppCellActor *cellActor);
static void PassPowerAppCellActor_Update(PassPowerAppCellActor *cellActor);
static void PassPowerAppCellActor_VBlank(PassPowerAppCellActor *cellActor);
static CellActorUnit *PassPowerAppCellActor_GetUnit(PassPowerAppCellActor *cellActor);

static const BGSystemLCDConfig sPassPowerAppLCDConfig = { GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BGMODE_0,
                                                          GX_BG0_AS_2D };
static const CellActorSystemSetup sPassPowerAppCellActorSetup = { 0, 0,  0,  512, 4,  124, 4, 124,
                                                                  0, 32, 32, 32,  32, 16,  16 };

static const BGSystemVRAMConfig sPassPowerAppVRAMConfig = {
    GX_VRAM_BG_128_A,  GX_VRAM_BGEXTPLTT_NONE,  GX_VRAM_SUB_BG_128_C,        GX_VRAM_SUB_BGEXTPLTT_NONE,
    GX_VRAM_OBJ_128_B, GX_VRAM_OBJEXTPLTT_NONE, GX_VRAM_SUB_OBJ_128_D,       GX_VRAM_SUB_OBJEXTPLTT_NONE,
    GX_VRAM_TEX_NONE,  GX_VRAM_TEXPLTT_NONE,    GX_OBJVRAMMODE_CHAR_1D_128K, GX_OBJVRAMMODE_CHAR_1D_32K,
};

static const PassPowerAppBGSetup sPassPowerAppBGSetups[BG_COUNT] = {
    { 0,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x0000), GX_BG_CHARBASE(0x4000), 0x8000,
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
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x1800), GX_BG_CHARBASE(0x18000), 0x8000,
        GX_BG_EXTPLTT_01, 3, GX_BG_AREAOVER_XLU, 0 },
      BGMODE_TEXT,
      TRUE },
    { 4,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x0000), GX_BG_CHARBASE(0x4000), 0x8000,
        GX_BG_EXTPLTT_01, 0, GX_BG_AREAOVER_XLU, 0 },
      BGMODE_TEXT,
      TRUE },
    { 5,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x0800), GX_BG_CHARBASE(0x8000), 0x8000,
        GX_BG_EXTPLTT_01, 1, GX_BG_AREAOVER_XLU, 0 },
      BGMODE_TEXT,
      TRUE },
    { 6,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x1000), GX_BG_CHARBASE(0x10000), 0x8000,
        GX_BG_EXTPLTT_01, 2, GX_BG_AREAOVER_XLU, 0 },
      BGMODE_TEXT,
      TRUE },
    { 7,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x1800), GX_BG_CHARBASE(0x18000), 0x8000,
        GX_BG_EXTPLTT_01, 3, GX_BG_AREAOVER_XLU, 0 },
      BGMODE_TEXT,
      TRUE }
};

PassPowerAppGraphic *PassPowerAppGraphic_Create(u32 layout, HeapID heapId) {
    PassPowerAppGraphic *graphic =
        GFL_HeapAllocate(heapId, sizeof(PassPowerAppGraphic), FALSE, "gpower_app_graphic.c", 450);

    MI_CpuFill8(graphic, 0, sizeof(PassPowerAppGraphic));
    G2_BlendNone();
    G2S_BlendNone();
    GX_SetVisibleWnd(GX_WNDMASK_NONE);
    GXS_SetVisibleWnd(GX_WNDMASK_NONE);
    GFL_BGSystemInitVRAM(GX_VRAM_NONE);
    GFL_BGSystemSetVRAMBanks(&sPassPowerAppVRAMConfig);
    GFL_BGSystemSetDisplayLayout(layout);
    GFL_BGSystemEnableEngines();
    GFL_BGSystemDisableAllA();
    GFL_BGSystemDisableAllB();
    GFL_TextRndInitColorIndexLUT();
    PassPowerAppBG_Init(&graphic->bg, heapId);
    PassPowerAppCellActor_Init(&graphic->cellActor, &sPassPowerAppVRAMConfig, heapId);
    graphic->vblankTask = GFL_VBlankTCBAdd(PassPowerAppGraphic_VBlank, graphic, 0);
    return graphic;
}

void PassPowerAppGraphic_Free(PassPowerAppGraphic *graphic) {
    GFL_TCBRemove(graphic->vblankTask);
    PassPowerAppCellActor_Free(&graphic->cellActor);
    PassPowerAppBG_Free(&graphic->bg);
    GFL_TextRndResetColorIndexLUT();
    G2_BlendNone();
    G2S_BlendNone();
    GX_SetVisibleWnd(GX_WNDMASK_NONE);
    GXS_SetVisibleWnd(GX_WNDMASK_NONE);
    MI_CpuFill8(graphic, 0, sizeof(PassPowerAppGraphic));
    GFL_HeapFree(graphic);
}

void PassPowerAppGraphic_Update(PassPowerAppGraphic *graphic) {
    PassPowerAppCellActor_Update(&graphic->cellActor);
    PassPowerAppBG_Update(&graphic->bg);
}

void PassPowerAppGraphic_Begin3D(PassPowerAppGraphic *graphic) {
}

void PassPowerAppGraphic_End3D(PassPowerAppGraphic *graphic) {
}

CellActorUnit *PassPowerAppGraphic_GetCellActorUnit(PassPowerAppGraphic *graphic) {
    return PassPowerAppCellActor_GetUnit(&graphic->cellActor);
}

static void PassPowerAppGraphic_VBlank(TCB *tcb, void *data) {
    PassPowerAppGraphic *graphic = data;

    PassPowerAppBG_VBlank(&graphic->bg);
    PassPowerAppCellActor_VBlank(&graphic->cellActor);
}

static void PassPowerAppBG_Init(PassPowerAppBG *bg, HeapID heapId) {
    u32 i;

    MI_CpuFill8(bg, 0, sizeof(PassPowerAppBG));
    GFL_BGSystemCreate(heapId);
    BmpWindow_InitAllocator(heapId);
    GFL_BGSystemSetLCDConfig(&sPassPowerAppLCDConfig);
    for (i = 0; i < NELEMS(sPassPowerAppBGSetups); i++) {
        GFL_BGSystemCreateBG(sPassPowerAppBGSetups[i].bg, &sPassPowerAppBGSetups[i].setup,
                             sPassPowerAppBGSetups[i].mode);
        GFL_BGSystemClearBG(sPassPowerAppBGSetups[i].bg);
        GFL_BGSystemSetBGEnabled(sPassPowerAppBGSetups[i].bg, sPassPowerAppBGSetups[i].enabled);
    }
}

static void PassPowerAppBG_Free(PassPowerAppBG *bg) {
    u32 i;

    for (i = 0; i < NELEMS(sPassPowerAppBGSetups); i++) {
        GFL_BGSystemReleaseBG(sPassPowerAppBGSetups[i].bg);
    }
    BmpWindow_FreeAllocator();
    GFL_BGSystemFree();
    MI_CpuFill8(bg, 0, sizeof(PassPowerAppBG));
}

static void PassPowerAppBG_Update(PassPowerAppBG *bg) {
}

static void PassPowerAppBG_VBlank(PassPowerAppBG *bg) {
    GFL_BGSystemUpdate();
}

static void PassPowerAppCellActor_Init(PassPowerAppCellActor *cellActor, const BGSystemVRAMConfig *vramConfig,
                                       HeapID heapId) {
    MI_CpuFill8(cellActor, 0, sizeof(PassPowerAppCellActor));
    CellActorSystem_Create(&sPassPowerAppCellActorSetup, vramConfig, heapId);
    cellActor->unit = CellActorUnit_Create(128, 0, heapId);
    CellActorUnit_UseSystemRenderer(cellActor->unit);
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_OBJ, TRUE);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_OBJ, TRUE);
}

static void PassPowerAppCellActor_Free(PassPowerAppCellActor *cellActor) {
    CellActorUnit_Delete(cellActor->unit);
    CellActorSystem_Delete();
    MI_CpuFill8(cellActor, 0, sizeof(PassPowerAppCellActor));
}

static void PassPowerAppCellActor_Update(PassPowerAppCellActor *cellActor) {
    CellActorSystem_Draw();
}

static void PassPowerAppCellActor_VBlank(PassPowerAppCellActor *cellActor) {
    CellActorSystem_VBlank();
}

static CellActorUnit *PassPowerAppCellActor_GetUnit(PassPowerAppCellActor *cellActor) {
    return cellActor->unit;
}
