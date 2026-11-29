// The ROM names this file shinka_demo_graphic.c.
#include "types.h"
#include "demo/evolution/evolution_demo.h"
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

// The evolution demo's BGs, cell actors and 3D system. The BGs of the sub screen are only created on request

#define BG_COUNT 6
// The last BG of the main screen and the first of the sub screen
#define BG_MAIN_LAST 3
#define BG_SUB_FIRST 4

typedef struct {
    u32 mainBg;
} EvolutionDemoBG;

typedef struct {
    CellActorUnit *unit;
} EvolutionDemoCellActor;

typedef struct {
    G3DCamera *camera;
} EvolutionDemoG3dSystem;

struct EvolutionDemoGraphic {
    EvolutionDemoBG bg;
    EvolutionDemoCellActor cellActor;
    EvolutionDemoG3dSystem g3d;
    TCB *vblankTask;
};

typedef struct {
    u32 bg;
    BGSetup setup;
    u32 mode;
    u32 enabled;
} EvolutionDemoBGSetup;

static void EvolutionDemoGraphic_VBlank(TCB *tcb, void *data);
static void EvolutionDemoBG_Init(EvolutionDemoBG *bg, HeapID heapId);
static void EvolutionDemoBG_Free(EvolutionDemoBG *bg);
static void EvolutionDemoBG_Update(EvolutionDemoBG *bg);
static void EvolutionDemoBG_VBlank(EvolutionDemoBG *bg);
static void EvolutionDemoCellActor_Init(EvolutionDemoCellActor *cellActor, const BGSystemVRAMConfig *vramConfig,
                                        HeapID heapId);
static void EvolutionDemoCellActor_Free(EvolutionDemoCellActor *cellActor);
static void EvolutionDemoCellActor_Update(EvolutionDemoCellActor *cellActor);
static void EvolutionDemoCellActor_VBlank(EvolutionDemoCellActor *cellActor);
static CellActorUnit *EvolutionDemoCellActor_GetUnit(EvolutionDemoCellActor *cellActor);
static void EvolutionDemoG3dSystem_Init(EvolutionDemoG3dSystem *g3d, HeapID heapId);
static void EvolutionDemoG3dSystem_Free(EvolutionDemoG3dSystem *g3d);
static void EvolutionDemoG3dSystem_Begin(EvolutionDemoG3dSystem *g3d);
static void EvolutionDemoG3dSystem_End(EvolutionDemoG3dSystem *g3d);

static const BGSystemVRAMConfig sVRAMConfig = {
    GX_VRAM_BG_128_A,  GX_VRAM_BGEXTPLTT_NONE,  GX_VRAM_SUB_BG_128_C,       GX_VRAM_SUB_BGEXTPLTT_NONE,
    GX_VRAM_OBJ_64_E,  GX_VRAM_OBJEXTPLTT_NONE, GX_VRAM_SUB_OBJ_16_I,       GX_VRAM_SUB_OBJEXTPLTT_NONE,
    GX_VRAM_TEX_01_BD, GX_VRAM_TEXPLTT_01_FG,   GX_OBJVRAMMODE_CHAR_1D_64K, GX_OBJVRAMMODE_CHAR_1D_32K,
};

static const VecFx32 sCameraPosition = { 0, FX32_CONST(10), FX32_CONST(100) };
static const VecFx32 sCameraTarget = { 0, 0, 0 };
static const VecFx32 sCameraUpVector = { 0, FX32_ONE, 0 };

// clang-format off
static const EvolutionDemoBGSetup sBGSetups[BG_COUNT] = {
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
static void EvolutionDemoGraphic_G3DInit(void) {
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
    GFL_G3DSystemSetSwapBufferParams(GX_SORTMODE_MANUAL, GX_BUFFERMODE_Z);
}

EvolutionDemoGraphic *EvolutionDemoGraphic_Create(u32 layout, HeapID heapId) {
    EvolutionDemoGraphic *graphic =
        GFL_HeapAllocate(heapId, sizeof(EvolutionDemoGraphic), FALSE, "shinka_demo_graphic.c", 479);

    MI_CpuFill8(graphic, 0, sizeof(EvolutionDemoGraphic));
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
    EvolutionDemoBG_Init(&graphic->bg, heapId);
    EvolutionDemoCellActor_Init(&graphic->cellActor, &sVRAMConfig, heapId);
    EvolutionDemoG3dSystem_Init(&graphic->g3d, heapId);
    graphic->vblankTask = GFL_VBlankTCBAdd(EvolutionDemoGraphic_VBlank, graphic, 0);
    return graphic;
}

void EvolutionDemoGraphic_Free(EvolutionDemoGraphic *graphic) {
    GFL_TCBRemove(graphic->vblankTask);
    EvolutionDemoG3dSystem_Free(&graphic->g3d);
    EvolutionDemoCellActor_Free(&graphic->cellActor);
    EvolutionDemoBG_Free(&graphic->bg);
    GFL_TextRndResetColorIndexLUT();
    G2_BlendNone();
    G2S_BlendNone();
    GX_SetVisibleWnd(GX_WNDMASK_NONE);
    GXS_SetVisibleWnd(GX_WNDMASK_NONE);
    MI_CpuFill8(graphic, 0, sizeof(EvolutionDemoGraphic));
    GFL_HeapFree(graphic);
}

void EvolutionDemoGraphic_Update(EvolutionDemoGraphic *graphic) {
    EvolutionDemoCellActor_Update(&graphic->cellActor);
    EvolutionDemoBG_Update(&graphic->bg);
}

void EvolutionDemoGraphic_Begin3D(EvolutionDemoGraphic *graphic) {
    EvolutionDemoG3dSystem_Begin(&graphic->g3d);
}

void EvolutionDemoGraphic_End3D(EvolutionDemoGraphic *graphic) {
    EvolutionDemoG3dSystem_End(&graphic->g3d);
}

CellActorUnit *EvolutionDemoGraphic_GetCellActorUnit(EvolutionDemoGraphic *graphic) {
    return EvolutionDemoCellActor_GetUnit(&graphic->cellActor);
}

void EvolutionDemoGraphic_InitSubBG(EvolutionDemoGraphic *graphic) {
    u32 i;

    GFL_BGSystemSetLCDConfigForEngine(&sLCDConfig, BGSYS_ENGINE_SUB);
    for (i = 0; i < NELEMS(sBGSetups); i++) {
        if (sBGSetups[i].bg >= BG_SUB_FIRST) {
            GFL_BGSystemCreateBG(sBGSetups[i].bg, &sBGSetups[i].setup, sBGSetups[i].mode);
            GFL_BGSystemClearBG(sBGSetups[i].bg);
            GFL_BGSystemSetBGEnabled(sBGSetups[i].bg, sBGSetups[i].enabled);
        }
    }
}

void EvolutionDemoGraphic_FreeSubBG(EvolutionDemoGraphic *graphic) {
    u32 i;

    for (i = 0; i < NELEMS(sBGSetups); i++) {
        if (sBGSetups[i].bg >= BG_SUB_FIRST) {
            GFL_BGSystemReleaseBG(sBGSetups[i].bg);
        }
    }
}

static void EvolutionDemoGraphic_VBlank(TCB *tcb, void *data) {
    EvolutionDemoGraphic *graphic = data;

    EvolutionDemoBG_VBlank(&graphic->bg);
    EvolutionDemoCellActor_VBlank(&graphic->cellActor);
}

static void EvolutionDemoBG_Init(EvolutionDemoBG *bg, HeapID heapId) {
    u32 i;

    MI_CpuFill8(bg, 0, sizeof(EvolutionDemoBG));
    GFL_BGSystemCreate(heapId);
    BmpWindow_InitAllocator(heapId);
    GFL_BGSystemSetLCDConfig(&sLCDConfig);
    for (i = 0; i < NELEMS(sBGSetups); i++) {
        if (sBGSetups[i].bg <= BG_MAIN_LAST) {
            GFL_BGSystemCreateBG(sBGSetups[i].bg, &sBGSetups[i].setup, sBGSetups[i].mode);
            GFL_BGSystemClearBG(sBGSetups[i].bg);
            GFL_BGSystemSetBGEnabled(sBGSetups[i].bg, sBGSetups[i].enabled);
        }
    }
}

static void EvolutionDemoBG_Free(EvolutionDemoBG *bg) {
    u32 i;

    for (i = 0; i < NELEMS(sBGSetups); i++) {
        if (sBGSetups[i].bg <= BG_MAIN_LAST) {
            GFL_BGSystemReleaseBG(sBGSetups[i].bg);
        }
    }
    BmpWindow_FreeAllocator();
    GFL_BGSystemFree();
    MI_CpuFill8(bg, 0, sizeof(EvolutionDemoBG));
}

static void EvolutionDemoBG_Update(EvolutionDemoBG *bg) {
}

static void EvolutionDemoBG_VBlank(EvolutionDemoBG *bg) {
    GFL_BGSystemUpdate();
}

static void EvolutionDemoCellActor_Init(EvolutionDemoCellActor *cellActor, const BGSystemVRAMConfig *vramConfig,
                                        HeapID heapId) {
    MI_CpuFill8(cellActor, 0, sizeof(EvolutionDemoCellActor));
    CellActorSystem_Create(&sCellActorSetup, vramConfig, heapId);
    cellActor->unit = CellActorUnit_Create(128, 0, heapId);
    CellActorUnit_UseSystemRenderer(cellActor->unit);
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_OBJ, TRUE);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_OBJ, TRUE);
}

static void EvolutionDemoCellActor_Free(EvolutionDemoCellActor *cellActor) {
    CellActorUnit_Delete(cellActor->unit);
    CellActorSystem_Delete();
    MI_CpuFill8(cellActor, 0, sizeof(EvolutionDemoCellActor));
}

static void EvolutionDemoCellActor_Update(EvolutionDemoCellActor *cellActor) {
    CellActorSystem_Draw();
}

static void EvolutionDemoCellActor_VBlank(EvolutionDemoCellActor *cellActor) {
    CellActorSystem_VBlank();
}

static CellActorUnit *EvolutionDemoCellActor_GetUnit(EvolutionDemoCellActor *cellActor) {
    return cellActor->unit;
}

static void EvolutionDemoG3dSystem_Init(EvolutionDemoG3dSystem *g3d, HeapID heapId) {
    GFL_G3DSystemCreate(FALSE, 2, 0, 1, 0, heapId, EvolutionDemoGraphic_G3DInit);
    // A 40 degree field of view
    g3d->camera = GFL_G3DCameraCreate(G3DCAM_PROJECTION_PERSPECTIVE, FX_SinIdx(DEG_TO_IDX(20)),
                                      FX_CosIdx(DEG_TO_IDX(20)), FX32_CONST(4.0 / 3.0), 0, FX32_ONE, FX32_CONST(1024),
                                      0, &sCameraPosition, &sCameraUpVector, &sCameraTarget, heapId);
}

static void EvolutionDemoG3dSystem_Free(EvolutionDemoG3dSystem *g3d) {
    GFL_G3DCameraFree(g3d->camera);
    GFL_G3DSystemFree();
}

static void EvolutionDemoG3dSystem_Begin(EvolutionDemoG3dSystem *g3d) {
    GFL_G3DSystemReset();
    GFL_G3DCameraFlush(g3d->camera);
    GFL_G3DSystemMtxViewFlush();
}

static void EvolutionDemoG3dSystem_End(EvolutionDemoG3dSystem *g3d) {
    GFL_G3DSystemRequestSwapBuffers();
}
