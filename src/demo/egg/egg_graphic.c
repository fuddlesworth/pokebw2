// The ROM names this file egg_demo_graphic.c.
#include "types.h"
#include "demo/egg/egg_demo.h"
#include "gfl/g3d/g3d_system.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_graphics.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "gfl/task/task_tcb.h"
#include "gfl/text/text_message_data.h"
#include "nitro/fx.h"
#include "nitro/gx.h"
#include "system/ui/ui_gf_font.h"

// The egg demo's BGs, cell actors and 3D system

#define BG_COUNT 6

typedef struct {
    u32 unk0;
} EggDemoBG;

typedef struct {
    CellActorUnit *unit;
} EggDemoCellActor;

typedef struct {
    G3DCamera *camera;
} EggDemoG3dSystem;

struct EggDemoGraphic {
    EggDemoBG bg;
    EggDemoCellActor cellActor;
    EggDemoG3dSystem g3d;
    TCB *vblankTask;
};

typedef struct {
    u32 bg;
    BGSetup setup;
    u32 mode;
    u32 enabled;
} EggDemoBGSetup;

static void EggDemoGraphic_VBlank(TCB *tcb, void *data);
static void EggDemoBG_Init(EggDemoBG *bg, HeapID heapId);
static void EggDemoBG_Free(EggDemoBG *bg);
static void EggDemoBG_Update(EggDemoBG *bg);
static void EggDemoBG_VBlank(EggDemoBG *bg);
static void EggDemoCellActor_Init(EggDemoCellActor *cellActor, const BGSystemVRAMConfig *vramConfig, HeapID heapId);
static void EggDemoCellActor_Free(EggDemoCellActor *cellActor);
static void EggDemoCellActor_Update(EggDemoCellActor *cellActor);
static void EggDemoCellActor_VBlank(EggDemoCellActor *cellActor);
static CellActorUnit *EggDemoCellActor_GetUnit(EggDemoCellActor *cellActor);
static void EggDemoG3dSystem_Init(EggDemoG3dSystem *g3d, HeapID heapId);
static void EggDemoG3dSystem_Free(EggDemoG3dSystem *g3d);
static void EggDemoG3dSystem_Begin(EggDemoG3dSystem *g3d);
static void EggDemoG3dSystem_End(EggDemoG3dSystem *g3d);

static const BGSystemVRAMConfig sVRAMConfig = {
    GX_VRAM_BG_128_A,  GX_VRAM_BGEXTPLTT_NONE,  GX_VRAM_SUB_BG_128_C,       GX_VRAM_SUB_BGEXTPLTT_NONE,
    GX_VRAM_OBJ_64_E,  GX_VRAM_OBJEXTPLTT_NONE, GX_VRAM_SUB_OBJ_16_I,       GX_VRAM_SUB_OBJEXTPLTT_NONE,
    GX_VRAM_TEX_01_BD, GX_VRAM_TEXPLTT_01_FG,   GX_OBJVRAMMODE_CHAR_1D_64K, GX_OBJVRAMMODE_CHAR_1D_32K,
};

static const VecFx32 sCameraPosition = { 0, FX32_CONST(10), FX32_CONST(100) };
static const VecFx32 sCameraTarget = { 0, 0, 0 };
static const VecFx32 sCameraUpVector = { 0, FX32_ONE, 0 };

// clang-format off
static const EggDemoBGSetup sBGSetups[BG_COUNT] = {
    { 1,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x1000), GX_BG_CHARBASE(0x08000), 0x8000,
        GX_BG_EXTPLTT_01, 1, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT, TRUE },
    { 2,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x2000), GX_BG_CHARBASE(0x10000), 0x8000,
        GX_BG_EXTPLTT_01, 2, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT, TRUE },
    { 3,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x3000), GX_BG_CHARBASE(0x14000), 0x8000,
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
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x2000), GX_BG_CHARBASE(0x10000), 0x8000,
        GX_BG_EXTPLTT_01, 2, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT, TRUE },
};

// clang-format on

static const Light sLights[] = {
    { { 0, -FX16_ONE, 0 }, GX_RGB(16, 16, 16) },
    { { 0, FX16_ONE, 0 }, GX_RGB(16, 16, 16) },
    { { 0, -FX16_ONE, 0 }, GX_RGB(16, 16, 16) },
    { { 0, -FX16_ONE, 0 }, GX_RGB(16, 16, 16) },
};

static const BGSystemLCDConfig sLCDConfig = { GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BGMODE_0, GX_BG0_AS_3D };
static const CellActorSystemSetup sCellActorSetup = { 0, 0, 0, 512, 4, 124, 4, 124, 0, 32, 32, 32, 32, 16, 16 };

// The 3D system calls this once it is set up
static void EggDemoGraphic_G3DInit(void) {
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
    for (i = 0; i < NELEMS(sLights); i++) {
        GFL_G3DSystemLightSet(i, &sLights[i]);
    }
    GFL_G3DSystemSetSwapBufferParams(GX_SORTMODE_AUTO, GX_BUFFERMODE_Z);
}

EggDemoGraphic *EggDemoGraphic_Create(u32 layout, HeapID heapId) {
    EggDemoGraphic *graphic = GFL_HeapAllocate(heapId, sizeof(EggDemoGraphic), FALSE, "egg_demo_graphic.c", 466);

    MI_CpuFill8(graphic, 0, sizeof(EggDemoGraphic));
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
    EggDemoBG_Init(&graphic->bg, heapId);
    EggDemoCellActor_Init(&graphic->cellActor, &sVRAMConfig, heapId);
    EggDemoG3dSystem_Init(&graphic->g3d, heapId);
    graphic->vblankTask = GFL_VBlankTCBAdd(EggDemoGraphic_VBlank, graphic, 0);
    return graphic;
}

void EggDemoGraphic_Free(EggDemoGraphic *graphic) {
    GFL_TCBRemove(graphic->vblankTask);
    EggDemoG3dSystem_Free(&graphic->g3d);
    EggDemoCellActor_Free(&graphic->cellActor);
    EggDemoBG_Free(&graphic->bg);
    GFL_TextRndResetColorIndexLUT();
    G2_BlendNone();
    G2S_BlendNone();
    GX_SetVisibleWnd(GX_WNDMASK_NONE);
    GXS_SetVisibleWnd(GX_WNDMASK_NONE);
    MI_CpuFill8(graphic, 0, sizeof(EggDemoGraphic));
    GFL_HeapFree(graphic);
}

void EggDemoGraphic_Update(EggDemoGraphic *graphic) {
    EggDemoCellActor_Update(&graphic->cellActor);
    EggDemoBG_Update(&graphic->bg);
}

void EggDemoGraphic_Begin3D(EggDemoGraphic *graphic) {
    EggDemoG3dSystem_Begin(&graphic->g3d);
}

void EggDemoGraphic_End3D(EggDemoGraphic *graphic) {
    EggDemoG3dSystem_End(&graphic->g3d);
}

CellActorUnit *EggDemoGraphic_GetCellActorUnit(EggDemoGraphic *graphic) {
    return EggDemoCellActor_GetUnit(&graphic->cellActor);
}

static void EggDemoGraphic_VBlank(TCB *tcb, void *data) {
    EggDemoGraphic *graphic = data;

    EggDemoBG_VBlank(&graphic->bg);
    EggDemoCellActor_VBlank(&graphic->cellActor);
}

static void EggDemoBG_Init(EggDemoBG *bg, HeapID heapId) {
    u32 i;

    MI_CpuFill8(bg, 0, sizeof(EggDemoBG));
    GFL_BGSystemCreate(heapId);
    BmpWindow_InitAllocator(heapId);
    GFL_BGSystemSetLCDConfig(&sLCDConfig);
    for (i = 0; i < NELEMS(sBGSetups); i++) {
        GFL_BGSystemCreateBG(sBGSetups[i].bg, &sBGSetups[i].setup, sBGSetups[i].mode);
        GFL_BGSystemClearBG(sBGSetups[i].bg);
        GFL_BGSystemSetBGEnabled(sBGSetups[i].bg, sBGSetups[i].enabled);
    }
}

static void EggDemoBG_Free(EggDemoBG *bg) {
    u32 i;

    for (i = 0; i < NELEMS(sBGSetups); i++) {
        GFL_BGSystemReleaseBG(sBGSetups[i].bg);
    }
    BmpWindow_FreeAllocator();
    GFL_BGSystemFree();
    MI_CpuFill8(bg, 0, sizeof(EggDemoBG));
}

static void EggDemoBG_Update(EggDemoBG *bg) {
}

static void EggDemoBG_VBlank(EggDemoBG *bg) {
    GFL_BGSystemUpdate();
}

static void EggDemoCellActor_Init(EggDemoCellActor *cellActor, const BGSystemVRAMConfig *vramConfig, HeapID heapId) {
    MI_CpuFill8(cellActor, 0, sizeof(EggDemoCellActor));
    CellActorSystem_Create(&sCellActorSetup, vramConfig, heapId);
    cellActor->unit = CellActorUnit_Create(128, 0, heapId);
    CellActorUnit_UseSystemRenderer(cellActor->unit);
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_OBJ, TRUE);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_OBJ, TRUE);
}

static void EggDemoCellActor_Free(EggDemoCellActor *cellActor) {
    CellActorUnit_Delete(cellActor->unit);
    CellActorSystem_Delete();
    MI_CpuFill8(cellActor, 0, sizeof(EggDemoCellActor));
}

static void EggDemoCellActor_Update(EggDemoCellActor *cellActor) {
    CellActorSystem_Draw();
}

static void EggDemoCellActor_VBlank(EggDemoCellActor *cellActor) {
    CellActorSystem_VBlank();
}

static CellActorUnit *EggDemoCellActor_GetUnit(EggDemoCellActor *cellActor) {
    return cellActor->unit;
}

static void EggDemoG3dSystem_Init(EggDemoG3dSystem *g3d, HeapID heapId) {
    GFL_G3DSystemCreate(FALSE, 2, 0, 1, 0, heapId, EggDemoGraphic_G3DInit);
    // A 40 degree field of view
    g3d->camera = GFL_G3DCameraCreate(G3DCAM_PROJECTION_PERSPECTIVE, FX_SinIdx(DEG_TO_IDX(20)),
                                      FX_CosIdx(DEG_TO_IDX(20)), FX32_CONST(4.0 / 3.0), 0, FX32_ONE, FX32_CONST(1024),
                                      0, &sCameraPosition, &sCameraUpVector, &sCameraTarget, heapId);
}

static void EggDemoG3dSystem_Free(EggDemoG3dSystem *g3d) {
    GFL_G3DCameraFree(g3d->camera);
    GFL_G3DSystemFree();
}

static void EggDemoG3dSystem_Begin(EggDemoG3dSystem *g3d) {
    GFL_G3DSystemReset();
    GFL_G3DCameraFlush(g3d->camera);
    GFL_G3DSystemMtxViewFlush();
}

static void EggDemoG3dSystem_End(EggDemoG3dSystem *g3d) {
    GFL_G3DSystemRequestSwapBuffers();
}
