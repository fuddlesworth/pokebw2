#include "types.h"
#include "demo/intro/intro.h"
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

// The intro's BGs, cell actors and 3D system. Once the player or the rival has been named, the intro sets them up
// differently

typedef struct {
    u32 bg;
} IntroBG;

typedef struct {
    CellActorUnit *unit;
} IntroCellActor;

typedef struct {
    G3DCamera *camera;
    G3DLight *light;
} IntroG3dSystem;

struct IntroGraphic {
    IntroBG bg;
    IntroCellActor cellActor;
    IntroG3dSystem g3d;
    TCB *vblankTask;
};

typedef struct {
    u32 bg;
    BGSetup setup;
    u32 mode;
    u32 enabled;
} IntroBGSetup;

static void IntroGraphic_VBlank(TCB *tcb, void *data);
static void IntroBG_Init(IntroBG *bg, HeapID heapId);
static void IntroBG_Free(IntroBG *bg);
static void IntroBG_Update(IntroBG *bg);
static void IntroBG_VBlank(IntroBG *bg);
static void IntroBG_InitNamed(IntroBG *bg, HeapID heapId);
static void IntroCellActor_Init(IntroCellActor *cellActor, const BGSystemVRAMConfig *vramConfig, HeapID heapId);
static void IntroCellActor_Free(IntroCellActor *cellActor);
static void IntroCellActor_Update(IntroCellActor *cellActor);
static void IntroCellActor_VBlank(IntroCellActor *cellActor);
static CellActorUnit *IntroCellActor_GetUnit(IntroCellActor *cellActor);
static void IntroG3dSystem_Init(IntroG3dSystem *g3d, HeapID heapId);
static void IntroG3dSystem_InitNamed(IntroG3dSystem *g3d, HeapID heapId);
static void IntroG3dSystem_Free(IntroG3dSystem *g3d);
static void IntroG3dSystem_Begin(IntroG3dSystem *g3d);
static void IntroG3dSystem_End(IntroG3dSystem *g3d);

// clang-format off
static const BGSystemVRAMConfig sVRAMConfig = {
    GX_VRAM_BG_16_F,       GX_VRAM_BGEXTPLTT_NONE,     GX_VRAM_SUB_BG_32_H,        GX_VRAM_SUB_BGEXTPLTT_NONE,
    GX_VRAM_OBJ_16_G,      GX_VRAM_OBJEXTPLTT_NONE,    GX_VRAM_SUB_OBJ_16_I,       GX_VRAM_SUB_OBJEXTPLTT_NONE,
    GX_VRAM_TEX_0123_ABCD, GX_VRAM_TEXPLTT_0123_E,     GX_OBJVRAMMODE_CHAR_1D_32K, GX_OBJVRAMMODE_CHAR_1D_32K,
};

// clang-format on

// clang-format off
static const BGSystemVRAMConfig sVRAMConfigNamed = {
    GX_VRAM_BG_128_A,  GX_VRAM_BGEXTPLTT_NONE,      GX_VRAM_SUB_BG_32_H,         GX_VRAM_SUB_BGEXTPLTT_NONE,
    GX_VRAM_OBJ_128_B, GX_VRAM_OBJEXTPLTT_NONE,     GX_VRAM_SUB_OBJ_16_I,        GX_VRAM_SUB_OBJEXTPLTT_NONE,
    GX_VRAM_TEX_01_CD, GX_VRAM_TEXPLTT_0123_E,      GX_OBJVRAMMODE_CHAR_1D_128K, GX_OBJVRAMMODE_CHAR_1D_128K,
};

// clang-format on

static const VecFx32 sCameraPosition = { 0, FX32_CONST(0.043), FX32_CONST(70) };
static const VecFx32 sCameraUpVector = { 0, FX32_CONST(2.6), 0 };
static const VecFx32 sCameraTarget = { 0, FX32_ONE, 0 };

static const Light sLights[] = {
    { { 0, -FX16_ONE, 0 }, GX_RGB(16, 16, 16) },
    { { 0, FX16_ONE, 0 }, GX_RGB(16, 16, 16) },
    { { 0, -FX16_ONE, 0 }, GX_RGB(16, 16, 16) },
    { { 0, -FX16_ONE, 0 }, GX_RGB(16, 16, 16) },
};

// clang-format off
static const IntroBGSetup sBGSetups[] = {
    { 1,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x0800), GX_BG_CHARBASE(0x00000), 0x4000,
        GX_BG_EXTPLTT_01, 0, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT, TRUE },
    { 3,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x1000), GX_BG_CHARBASE(0x00000), 0x4000,
        GX_BG_EXTPLTT_01, 3, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT, TRUE },
    { 4,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x7800), GX_BG_CHARBASE(0x00000), 0x8000,
        GX_BG_EXTPLTT_01, 0, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT, TRUE },
    { 6,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x7000), GX_BG_CHARBASE(0x00000), 0x8000,
        GX_BG_EXTPLTT_01, 2, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT, TRUE },
};

// clang-format on

static const BGSystemLCDConfig sLCDConfig = { GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BGMODE_0, GX_BG0_AS_3D };
static const CellActorSystemSetup sCellActorSetup = { 0, 0, 0, 512, 4, 124, 4, 124, 0, 32, 32, 32, 32, 16, 16 };

// The 3D system calls this once it is set up
static void IntroGraphic_G3DInit(void) {
    u32 i;

    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_BG0, TRUE);
    G2_SetBG0Priority(1);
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

IntroGraphic *IntroGraphic_Create(u32 layout, u32 mode, HeapID heapId) {
    IntroGraphic *graphic = GFL_HeapAllocate(heapId, sizeof(IntroGraphic), FALSE, "intro_graphic.c", 406);

    MI_CpuFill8(graphic, 0, sizeof(IntroGraphic));
    G2_BlendNone();
    G2S_BlendNone();
    GX_SetVisibleWnd(GX_WNDMASK_NONE);
    GXS_SetVisibleWnd(GX_WNDMASK_NONE);
    GFL_BGSystemInitVRAM(GX_VRAM_NONE);
    GFL_BGSystemSetDisplayLayout(layout);
    GFL_BGSystemEnableEngines();
    GFL_BGSystemDisableAllA();
    GFL_BGSystemDisableAllB();
    if (mode == INTRO_MODE_PLAYER_NAMED || mode == INTRO_MODE_RIVAL_NAMED) {
        GFL_BGSystemSetVRAMBanks(&sVRAMConfigNamed);
        IntroBG_InitNamed(&graphic->bg, heapId);
        IntroCellActor_Init(&graphic->cellActor, &sVRAMConfig, heapId);
        IntroG3dSystem_InitNamed(&graphic->g3d, heapId);
    } else {
        GFL_BGSystemSetVRAMBanks(&sVRAMConfig);
        IntroBG_Init(&graphic->bg, heapId);
        IntroCellActor_Init(&graphic->cellActor, &sVRAMConfig, heapId);
        IntroG3dSystem_Init(&graphic->g3d, heapId);
    }
    GFL_TextRndInitColorIndexLUT();
    graphic->vblankTask = GFL_VBlankTCBAdd(IntroGraphic_VBlank, graphic, 0);
    return graphic;
}

void IntroGraphic_Free(IntroGraphic *graphic) {
    GFL_TCBRemove(graphic->vblankTask);
    IntroG3dSystem_Free(&graphic->g3d);
    IntroCellActor_Free(&graphic->cellActor);
    IntroBG_Free(&graphic->bg);
    GFL_TextRndResetColorIndexLUT();
    G2_BlendNone();
    G2S_BlendNone();
    GX_SetVisibleWnd(GX_WNDMASK_NONE);
    GXS_SetVisibleWnd(GX_WNDMASK_NONE);
    MI_CpuFill8(graphic, 0, sizeof(IntroGraphic));
    GFL_HeapFree(graphic);
}

void IntroGraphic_Update(IntroGraphic *graphic) {
    IntroCellActor_Update(&graphic->cellActor);
    IntroBG_Update(&graphic->bg);
}

void IntroGraphic_Begin3D(IntroGraphic *graphic) {
    IntroG3dSystem_Begin(&graphic->g3d);
}

void IntroGraphic_End3D(IntroGraphic *graphic) {
    IntroG3dSystem_End(&graphic->g3d);
}

CellActorUnit *IntroGraphic_GetCellActorUnit(IntroGraphic *graphic) {
    return IntroCellActor_GetUnit(&graphic->cellActor);
}

static void IntroGraphic_VBlank(TCB *tcb, void *data) {
    IntroGraphic *graphic = data;

    IntroBG_VBlank(&graphic->bg);
    IntroCellActor_VBlank(&graphic->cellActor);
}

static void IntroBG_Init(IntroBG *bg, HeapID heapId) {
    u32 i;

    MI_CpuFill8(bg, 0, sizeof(IntroBG));
    GFL_BGSystemCreate(heapId);
    BmpWindow_InitAllocator(heapId);
    GFL_BGSystemSetLCDConfig(&sLCDConfig);
    for (i = 0; i < NELEMS(sBGSetups); i++) {
        GFL_BGSystemCreateBG(sBGSetups[i].bg, &sBGSetups[i].setup, sBGSetups[i].mode);
        GFL_BGSystemClearBG(sBGSetups[i].bg);
        GFL_BGSystemSetBGEnabled(sBGSetups[i].bg, sBGSetups[i].enabled);
    }
}

static void IntroBG_Free(IntroBG *bg) {
    BmpWindow_FreeAllocator();
    GFL_BGSystemFree();
    MI_CpuFill8(bg, 0, sizeof(IntroBG));
}

// Scrolls BG 2 to the right, one pixel each frame
static void IntroBG_Update(IntroBG *bg) {
    if (GFL_BGSystemGetEnabledBGsA() & GX_PLANEMASK_BG2) {
        GFL_BGSystemMoveBGRequest(2, BG_MOVE_RIGHT, 1);
    }
}

static void IntroBG_VBlank(IntroBG *bg) {
    GFL_BGSystemUpdate();
}

static void IntroBG_InitNamed(IntroBG *bg, HeapID heapId) {
    MI_CpuFill8(bg, 0, sizeof(IntroBG));
    GFL_BGSystemCreate(heapId);
    BmpWindow_InitAllocator(heapId);
    GFL_BGSystemSetLCDConfig(&sLCDConfig);
    {
        BGSetup setup = { 0,
                          0,
                          0x800,
                          0,
                          BGRES_256x256,
                          GX_BG_COLORMODE_16,
                          GX_BG_SCRBASE(0xf800),
                          GX_BG_CHARBASE(0x00000),
                          0x8000,
                          GX_BG_EXTPLTT_01,
                          0,
                          GX_BG_AREAOVER_XLU,
                          FALSE };
        GFL_BGSystemCreateBG(1, &setup, BGMODE_TEXT);
    }
    {
        BGSetup setup = { 0,
                          0,
                          0x1000,
                          0,
                          BGRES_512x256,
                          GX_BG_COLORMODE_16,
                          GX_BG_SCRBASE(0xe800),
                          GX_BG_CHARBASE(0x10000),
                          0x8000,
                          GX_BG_EXTPLTT_01,
                          2,
                          GX_BG_AREAOVER_XLU,
                          FALSE };
        GFL_BGSystemCreateBG(2, &setup, BGMODE_TEXT);
    }
    {
        BGSetup setup = { 0,
                          0,
                          0x800,
                          0,
                          BGRES_256x256,
                          GX_BG_COLORMODE_16,
                          GX_BG_SCRBASE(0xe000),
                          GX_BG_CHARBASE(0x18000),
                          0x8000,
                          GX_BG_EXTPLTT_01,
                          3,
                          GX_BG_AREAOVER_XLU,
                          FALSE };
        GFL_BGSystemCreateBG(3, &setup, BGMODE_TEXT);
    }
    {
        BGSetup setup = { 0,
                          0,
                          0x800,
                          0,
                          BGRES_256x256,
                          GX_BG_COLORMODE_16,
                          GX_BG_SCRBASE(0x7800),
                          GX_BG_CHARBASE(0x00000),
                          0x8000,
                          GX_BG_EXTPLTT_01,
                          0,
                          GX_BG_AREAOVER_XLU,
                          FALSE };
        GFL_BGSystemCreateBG(4, &setup, BGMODE_TEXT);
    }
    {
        BGSetup setup = { 0,
                          0,
                          0x800,
                          0,
                          BGRES_256x256,
                          GX_BG_COLORMODE_16,
                          GX_BG_SCRBASE(0x7000),
                          GX_BG_CHARBASE(0x00000),
                          0x8000,
                          GX_BG_EXTPLTT_01,
                          2,
                          GX_BG_AREAOVER_XLU,
                          FALSE };
        GFL_BGSystemCreateBG(6, &setup, BGMODE_TEXT);
    }
    GFL_BGSystemSetBGEnabled(1, TRUE);
    GFL_BGSystemSetBGEnabled(3, TRUE);
    GFL_BGSystemSetBGEnabled(4, TRUE);
    GFL_BGSystemSetBGEnabled(6, TRUE);
}

static void IntroCellActor_Init(IntroCellActor *cellActor, const BGSystemVRAMConfig *vramConfig, HeapID heapId) {
    MI_CpuFill8(cellActor, 0, sizeof(IntroCellActor));
    CellActorSystem_Create(&sCellActorSetup, vramConfig, heapId);
    cellActor->unit = CellActorUnit_Create(128, 0, heapId);
    CellActorUnit_UseSystemRenderer(cellActor->unit);
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_OBJ, TRUE);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_OBJ, TRUE);
}

static void IntroCellActor_Free(IntroCellActor *cellActor) {
    CellActorUnit_Delete(cellActor->unit);
    CellActorSystem_Delete();
    MI_CpuFill8(cellActor, 0, sizeof(IntroCellActor));
}

static void IntroCellActor_Update(IntroCellActor *cellActor) {
    CellActorSystem_Draw();
}

static void IntroCellActor_VBlank(IntroCellActor *cellActor) {
    CellActorSystem_VBlank();
}

static CellActorUnit *IntroCellActor_GetUnit(IntroCellActor *cellActor) {
    return cellActor->unit;
}

// The compiler lays out data by size, breaking ties in an order that depends on where each object is declared. These
// are declared after IntroBG_InitNamed's BG setups to keep the original layout
static const LightSetup sLightSetups[] = {
    { 0, { { -(FX16_ONE - 1), -(FX16_ONE - 1), -(FX16_ONE - 1) }, GX_RGB(31, 31, 31) } },
    { 1, { { FX16_ONE - 1, -(FX16_ONE - 1), -(FX16_ONE - 1) }, GX_RGB(31, 31, 31) } },
    { 2, { { -(FX16_ONE - 1), -(FX16_ONE - 1), -(FX16_ONE - 1) }, GX_RGB(31, 31, 31) } },
    { 3, { { -(FX16_ONE - 1), -(FX16_ONE - 1), -(FX16_ONE - 1) }, GX_RGB(31, 31, 31) } },
};

static const LightSetupList sLightSetupList = { sLightSetups, NELEMS(sLightSetups) };

static const LightSetup sLightSetupsNamed[] = {
    { 0, { { -(FX16_ONE - 1), -(FX16_ONE - 1), -(FX16_ONE - 1) }, GX_RGB(31, 31, 31) } },
    { 1, { { FX16_ONE - 1, -(FX16_ONE - 1), -(FX16_ONE - 1) }, GX_RGB(31, 31, 31) } },
    { 2, { { -(FX16_ONE - 1), -(FX16_ONE - 1), -(FX16_ONE - 1) }, GX_RGB(31, 31, 31) } },
    { 3, { { -(FX16_ONE - 1), -(FX16_ONE - 1), -(FX16_ONE - 1) }, GX_RGB(31, 31, 31) } },
};

static const LightSetupList sLightSetupListNamed = { sLightSetupsNamed, NELEMS(sLightSetupsNamed) };

static void IntroG3dSystem_Init(IntroG3dSystem *g3d, HeapID heapId) {
    fx32 far;
    fx32 near;

    GFL_G3DSystemCreate(FALSE, 4, 0, 2, 0, heapId, IntroGraphic_G3DInit);
    // A 40 degree field of view
    g3d->camera = GFL_G3DCameraCreate(G3DCAM_PROJECTION_PERSPECTIVE, FX_SinIdx(DEG_TO_IDX(20)),
                                      FX_CosIdx(DEG_TO_IDX(20)), FX32_CONST(4.0 / 3.0), 0, FX32_ONE, FX32_CONST(1024),
                                      0, &sCameraPosition, &sCameraUpVector, &sCameraTarget, heapId);
    far = FX32_CONST(2048);
    near = FX32_CONST(0.1);
    GFL_G3DCameraSetProjectionZFar(g3d->camera, &far);
    GFL_G3DCameraSetProjectionZNear(g3d->camera, &near);
    g3d->light = GFL_G3DLightCreate(&sLightSetupList, heapId);
    GFL_G3DLightFlush(g3d->light);
}

static void IntroG3dSystem_InitNamed(IntroG3dSystem *g3d, HeapID heapId) {
    fx32 far;
    fx32 near;

    GFL_G3DSystemCreate(FALSE, 2, 0, 2, 0, heapId, IntroGraphic_G3DInit);
    g3d->camera = GFL_G3DCameraCreate(G3DCAM_PROJECTION_PERSPECTIVE, FX_SinIdx(DEG_TO_IDX(20)),
                                      FX_CosIdx(DEG_TO_IDX(20)), FX32_CONST(4.0 / 3.0), 0, FX32_ONE, FX32_CONST(1024),
                                      0, &sCameraPosition, &sCameraUpVector, &sCameraTarget, heapId);
    far = FX32_CONST(2048);
    near = FX32_CONST(0.1);
    GFL_G3DCameraSetProjectionZFar(g3d->camera, &far);
    GFL_G3DCameraSetProjectionZNear(g3d->camera, &near);
    g3d->light = GFL_G3DLightCreate(&sLightSetupListNamed, heapId);
    GFL_G3DLightFlush(g3d->light);
}

static void IntroG3dSystem_Free(IntroG3dSystem *g3d) {
    GFL_G3DLightFree(g3d->light);
    GFL_G3DCameraFree(g3d->camera);
    GFL_G3DSystemFree();
}

static void IntroG3dSystem_Begin(IntroG3dSystem *g3d) {
    GFL_G3DCameraFlush(g3d->camera);
    GFL_G3DSystemReset();
    GFL_G3DSystemMtxViewFlush();
}

static void IntroG3dSystem_End(IntroG3dSystem *g3d) {
    GFL_G3DSystemRequestSwapBuffers();
}
