// The ROM names this file fmission_app_gra.c.
#include "types.h"
#include "entralink/funfest_mission/funfest_mission_app_graphic.h"
#include "gfl/g3d/g3d_system.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_graphics.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "gfl/heap/heap.h"
#include "gfl/task/task_tcb.h"
#include "nitro/fx.h"
#include "nitro/gx.h"
#include "system/ui/ui_gf_font.h"

// The BGs, cell actors and 3D system of the Funfest mission screen, named after the ROM's "fmission_app_gra.c". The
// file starts at the 3D system's set-up callback, as its siblings of the same template do (comm_btl_demo_graphic.c,
// btl_rec_sel_graphic.c)

#define BG_COUNT 8

typedef struct {
    u32 unk0;
} FMissionAppBG;

typedef struct {
    CellActorUnit *unit;
} FMissionAppCellActor;

typedef struct {
    G3DCamera *camera;
} FMissionAppG3dSystem;

struct FMissionAppGraphic {
    FMissionAppBG bg;
    FMissionAppCellActor cellActor;
    FMissionAppG3dSystem g3d;
    TCB *vblankTask;
};

typedef struct {
    u32 bg;
    BGSetup setup;
    u32 mode;
    u32 enabled;
} FMissionAppBGSetup;

static void FMissionAppGraphic_VBlank(TCB *tcb, void *data);
static void FMissionAppBG_Init(FMissionAppBG *bg, HeapID heapId);
static void FMissionAppBG_Free(FMissionAppBG *bg);
static void FMissionAppBG_Update(FMissionAppBG *bg);
static void FMissionAppBG_VBlank(FMissionAppBG *bg);
static void FMissionAppCellActor_Init(FMissionAppCellActor *cellActor, const BGSystemVRAMConfig *vramConfig,
                                      HeapID heapId);
static void FMissionAppCellActor_Free(FMissionAppCellActor *cellActor);
static void FMissionAppCellActor_Update(FMissionAppCellActor *cellActor);
static void FMissionAppCellActor_VBlank(FMissionAppCellActor *cellActor);
static CellActorUnit *FMissionAppCellActor_GetUnit(FMissionAppCellActor *cellActor);
static void FMissionAppG3dSystem_Init(FMissionAppG3dSystem *g3d, HeapID heapId);
static void FMissionAppG3dSystem_Free(FMissionAppG3dSystem *g3d);
static void FMissionAppG3dSystem_Begin(FMissionAppG3dSystem *g3d);
static void FMissionAppG3dSystem_End(FMissionAppG3dSystem *g3d);

static const VecFx32 sFMissionAppCameraTarget = { 0, FX32_ONE, 0 };
static const VecFx32 sFMissionAppCameraPosition = { FX32_CONST(6.7), FX32_CONST(6.7), FX32_CONST(17.3) };
static const VecFx32 sFMissionAppCameraUp = { 0, FX32_CONST(2.6), 0 };
static const BGSystemLCDConfig sFMissionAppLCDConfig = { GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BGMODE_0, GX_BG0_AS_2D };
static const CellActorSystemSetup sFMissionAppCellActorSetup = {
    0, 0, 0, 512, 4, 124, 4, 124, 0, 32, 32, 32, 32, 16, 16
};

static const Light sFMissionAppLights[] = {
    { { 0, -FX16_ONE, 0 }, GX_RGB(16, 16, 16) },
    { { 0, FX16_ONE, 0 }, GX_RGB(16, 16, 16) },
    { { 0, -FX16_ONE, 0 }, GX_RGB(16, 16, 16) },
    { { 0, -FX16_ONE, 0 }, GX_RGB(16, 16, 16) },
};

static const BGSystemVRAMConfig sFMissionAppVRAMConfig = {
    GX_VRAM_BG_128_A,  GX_VRAM_BGEXTPLTT_NONE,  GX_VRAM_SUB_BG_128_C,        GX_VRAM_SUB_BGEXTPLTT_NONE,
    GX_VRAM_OBJ_128_B, GX_VRAM_OBJEXTPLTT_NONE, GX_VRAM_SUB_OBJ_128_D,       GX_VRAM_SUB_OBJEXTPLTT_NONE,
    GX_VRAM_TEX_NONE,  GX_VRAM_TEXPLTT_NONE,    GX_OBJVRAMMODE_CHAR_1D_128K, GX_OBJVRAMMODE_CHAR_1D_128K,
};

// BG0 to BG3 of the main screen and of the sub screen, whose BG1 is two screens wide for the scrolling log
static const FMissionAppBGSetup sFMissionAppBGSetups[BG_COUNT] = {
    { 0,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x0000), GX_BG_CHARBASE(0x4000), 0x4000,
        GX_BG_EXTPLTT_01, 0, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT,
      TRUE },
    { 1,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x1000), GX_BG_CHARBASE(0x8000), 0x8000,
        GX_BG_EXTPLTT_01, 1, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT,
      TRUE },
    { 2,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x2000), GX_BG_CHARBASE(0x10000), 0x8000,
        GX_BG_EXTPLTT_01, 2, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT,
      TRUE },
    { 3,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x3000), GX_BG_CHARBASE(0x18000), 0x8000,
        GX_BG_EXTPLTT_01, 3, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT,
      TRUE },
    { 4,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x0000), GX_BG_CHARBASE(0x4000), 0x4000,
        GX_BG_EXTPLTT_01, 0, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT,
      TRUE },
    { 5,
      { 0, 0, 0x1000, 0, BGRES_512x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x1000), GX_BG_CHARBASE(0x8000), 0x8000,
        GX_BG_EXTPLTT_01, 1, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT,
      TRUE },
    { 6,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x2000), GX_BG_CHARBASE(0x10000), 0x8000,
        GX_BG_EXTPLTT_01, 2, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT,
      TRUE },
    { 7,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x3000), GX_BG_CHARBASE(0x18000), 0x8000,
        GX_BG_EXTPLTT_01, 3, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT,
      TRUE },
};

// The 3D system calls this once it is set up
static void FMissionAppGraphic_G3DInit(void) {
    u32 i;

    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_BG0, TRUE);
    G2_SetBG0Priority(0);
    G3X_SetShading(GX_SHADING_HIGHLIGHT);
    G3X_AntiAlias(FALSE);
    G3X_AlphaTest(FALSE, 0);
    G3X_AlphaBlend(TRUE);
    G3X_EdgeMarking(FALSE);
    G3X_SetFog(FALSE, GX_FOGBLEND_COLOR_ALPHA, GX_FOGSLOPE_0x8000, 0);
    G3X_SetClearColor(GX_RGB(0, 0, 0), 0, 0x7fff, 63, FALSE);
    G3_ViewPort(0, 0, 255, 191);
    for (i = 0; i < NELEMS(sFMissionAppLights); i++) {
        GFL_G3DSystemLightSet(i, &sFMissionAppLights[i]);
    }
    GFL_G3DSystemSetSwapBufferParams(GX_SORTMODE_AUTO, GX_BUFFERMODE_Z);
}

FMissionAppGraphic *FMissionAppGraphic_Create(u32 layout, HeapID heapId) {
    FMissionAppGraphic *graphic =
        GFL_HeapAllocate(heapId, sizeof(FMissionAppGraphic), FALSE, "fmission_app_gra.c", 446);

    MI_CpuFill8(graphic, 0, sizeof(FMissionAppGraphic));
    G2_BlendNone();
    G2S_BlendNone();
    GX_SetVisibleWnd(GX_WNDMASK_NONE);
    GXS_SetVisibleWnd(GX_WNDMASK_NONE);
    GFL_BGSystemInitVRAM(GX_VRAM_NONE);
    GFL_BGSystemSetVRAMBanks(&sFMissionAppVRAMConfig);
    GFL_BGSystemSetDisplayLayout(layout);
    GFL_BGSystemEnableEngines();
    GFL_BGSystemDisableAllA();
    GFL_BGSystemDisableAllB();
    GFL_TextRndInitColorIndexLUT();
    FMissionAppBG_Init(&graphic->bg, heapId);
    FMissionAppCellActor_Init(&graphic->cellActor, &sFMissionAppVRAMConfig, heapId);
    FMissionAppG3dSystem_Init(&graphic->g3d, heapId);
    graphic->vblankTask = GFL_VBlankTCBAdd(FMissionAppGraphic_VBlank, graphic, 0);
    return graphic;
}

void FMissionAppGraphic_Free(FMissionAppGraphic *graphic) {
    GFL_TCBRemove(graphic->vblankTask);
    FMissionAppG3dSystem_Free(&graphic->g3d);
    FMissionAppCellActor_Free(&graphic->cellActor);
    FMissionAppBG_Free(&graphic->bg);
    GFL_TextRndResetColorIndexLUT();
    G2_BlendNone();
    G2S_BlendNone();
    GX_SetVisibleWnd(GX_WNDMASK_NONE);
    GXS_SetVisibleWnd(GX_WNDMASK_NONE);
    MI_CpuFill8(graphic, 0, sizeof(FMissionAppGraphic));
    GFL_HeapFree(graphic);
}

void FMissionAppGraphic_Update(FMissionAppGraphic *graphic) {
    FMissionAppCellActor_Update(&graphic->cellActor);
    FMissionAppBG_Update(&graphic->bg);
}

void FMissionAppGraphic_Begin3D(FMissionAppGraphic *graphic) {
    FMissionAppG3dSystem_Begin(&graphic->g3d);
}

void FMissionAppGraphic_End3D(FMissionAppGraphic *graphic) {
    FMissionAppG3dSystem_End(&graphic->g3d);
}

CellActorUnit *FMissionAppGraphic_GetCellActorUnit(FMissionAppGraphic *graphic) {
    return FMissionAppCellActor_GetUnit(&graphic->cellActor);
}

static void FMissionAppGraphic_VBlank(TCB *tcb, void *data) {
    FMissionAppGraphic *graphic = data;

    FMissionAppBG_VBlank(&graphic->bg);
    FMissionAppCellActor_VBlank(&graphic->cellActor);
}

static void FMissionAppBG_Init(FMissionAppBG *bg, HeapID heapId) {
    u32 i;

    MI_CpuFill8(bg, 0, sizeof(FMissionAppBG));
    GFL_BGSystemCreate(heapId);
    BmpWindow_InitAllocator(heapId);
    GFL_BGSystemSetLCDConfig(&sFMissionAppLCDConfig);
    for (i = 0; i < NELEMS(sFMissionAppBGSetups); i++) {
        GFL_BGSystemCreateBG(sFMissionAppBGSetups[i].bg, &sFMissionAppBGSetups[i].setup, sFMissionAppBGSetups[i].mode);
        GFL_BGSystemClearBG(sFMissionAppBGSetups[i].bg);
        GFL_BGSystemSetBGEnabled(sFMissionAppBGSetups[i].bg, sFMissionAppBGSetups[i].enabled);
    }
}

static void FMissionAppBG_Free(FMissionAppBG *bg) {
    u32 i;

    for (i = 0; i < NELEMS(sFMissionAppBGSetups); i++) {
        GFL_BGSystemReleaseBG(sFMissionAppBGSetups[i].bg);
    }
    BmpWindow_FreeAllocator();
    GFL_BGSystemFree();
    MI_CpuFill8(bg, 0, sizeof(FMissionAppBG));
}

static void FMissionAppBG_Update(FMissionAppBG *bg) {
}

static void FMissionAppBG_VBlank(FMissionAppBG *bg) {
    GFL_BGSystemUpdate();
}

static void FMissionAppCellActor_Init(FMissionAppCellActor *cellActor, const BGSystemVRAMConfig *vramConfig,
                                      HeapID heapId) {
    MI_CpuFill8(cellActor, 0, sizeof(FMissionAppCellActor));
    CellActorSystem_Create(&sFMissionAppCellActorSetup, vramConfig, heapId);
    cellActor->unit = CellActorUnit_Create(128, 0, heapId);
    CellActorUnit_UseSystemRenderer(cellActor->unit);
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_OBJ, TRUE);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_OBJ, TRUE);
}

static void FMissionAppCellActor_Free(FMissionAppCellActor *cellActor) {
    CellActorUnit_Delete(cellActor->unit);
    CellActorSystem_Delete();
    MI_CpuFill8(cellActor, 0, sizeof(FMissionAppCellActor));
}

static void FMissionAppCellActor_Update(FMissionAppCellActor *cellActor) {
    CellActorSystem_Draw();
}

static void FMissionAppCellActor_VBlank(FMissionAppCellActor *cellActor) {
    CellActorSystem_VBlank();
}

static CellActorUnit *FMissionAppCellActor_GetUnit(FMissionAppCellActor *cellActor) {
    return cellActor->unit;
}

static void FMissionAppG3dSystem_Init(FMissionAppG3dSystem *g3d, HeapID heapId) {
    GFL_G3DSystemCreate(FALSE, 1, 0, 1, 0, heapId, FMissionAppGraphic_G3DInit);
    g3d->camera =
        GFL_G3DCameraCreate(G3DCAM_PROJECTION_PERSPECTIVE, FX_SinIdx(DEG_TO_IDX(20)), FX_CosIdx(DEG_TO_IDX(20)),
                            FX32_CONST(4.0 / 3.0), 0, FX32_ONE, FX32_CONST(1024), 0, &sFMissionAppCameraPosition,
                            &sFMissionAppCameraUp, &sFMissionAppCameraTarget, heapId);
}

static void FMissionAppG3dSystem_Free(FMissionAppG3dSystem *g3d) {
    GFL_G3DCameraFree(g3d->camera);
    GFL_G3DSystemFree();
}

static void FMissionAppG3dSystem_Begin(FMissionAppG3dSystem *g3d) {
    GFL_G3DSystemReset();
    GFL_G3DCameraFlush(g3d->camera);
    GFL_G3DSystemMtxViewFlush();
}

static void FMissionAppG3dSystem_End(FMissionAppG3dSystem *g3d) {
    GFL_G3DSystemRequestSwapBuffers();
}
