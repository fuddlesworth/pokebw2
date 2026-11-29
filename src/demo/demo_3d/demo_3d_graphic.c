// The ROM names this file demo3d_graphic.c.
#include "types.h"
#include "demo/demo_3d/demo_3d_data.h"
#include "demo/demo_3d/demo_3d_graphic.h"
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

// The BGs, cell actors and 3D system of the 3D demos, named after the ROM's "demo3d_graphic.c". The file starts at the
// 3D system's set-up callback, as its siblings of the same template do (btl_rec_sel_graphic.c, psel_graphic.c). A
// demo that draws 3D on both screens has neither BGs nor cell actors

#define BG_COUNT 4
#define LIGHT_COUNT 4

typedef struct {
    // The BG system's state: never read or written
    u32 state;
} Demo3DBG;

typedef struct {
    CellActorUnit *unit;
} Demo3DCellActor;

typedef struct {
    // The G3D system's tag: never read or written
    u32 tag;
    G3DLight *lights;
} Demo3DG3dSystem;

struct Demo3DGraphic {
    Demo3DBG bg;
    Demo3DCellActor cellActor;
    Demo3DG3dSystem g3d;
    TCB *vblankTask;
    BOOL dual3D;
};

typedef struct {
    u32 bg;
    BGSetup setup;
    u32 mode;
    u32 enabled;
} Demo3DBGSetup;

static void Demo3DGraphic_G3DInit(void);
static void Demo3DGraphic_VBlank(TCB *tcb, void *data);
static void Demo3DBG_Init(Demo3DBG *bg, HeapID heapId);
static void Demo3DBG_Free(Demo3DBG *bg);
static void Demo3DBG_Update(Demo3DBG *bg);
static void Demo3DBG_VBlank(Demo3DBG *bg);
static void Demo3DCellActor_Init(Demo3DCellActor *cellActor, const BGSystemVRAMConfig *vramConfig, HeapID heapId);
static void Demo3DCellActor_Free(Demo3DCellActor *cellActor);
static void Demo3DCellActor_Update(Demo3DCellActor *cellActor);
static void Demo3DCellActor_VBlank(Demo3DCellActor *cellActor);
static CellActorUnit *Demo3DCellActor_GetUnit(Demo3DCellActor *cellActor);
static void Demo3DG3dSystem_Init(Demo3DG3dSystem *g3d, HeapID heapId);
static void Demo3DG3dSystem_Free(Demo3DG3dSystem *g3d);
static void Demo3DG3dSystem_Begin(Demo3DG3dSystem *g3d);
static void Demo3DG3dSystem_End(Demo3DG3dSystem *g3d);

static const LightSetup sDemo3DLightSetups[LIGHT_COUNT] = {
    { 0, { { -(FX16_ONE - 1), -(FX16_ONE - 1), -(FX16_ONE - 1) }, GX_RGB(31, 31, 31) } },
    { 1, { { FX16_ONE - 1, -(FX16_ONE - 1), -(FX16_ONE - 1) }, GX_RGB(31, 31, 31) } },
    { 2, { { -(FX16_ONE - 1), -(FX16_ONE - 1), -(FX16_ONE - 1) }, GX_RGB(31, 31, 31) } },
    { 3, { { -(FX16_ONE - 1), -(FX16_ONE - 1), -(FX16_ONE - 1) }, GX_RGB(31, 31, 31) } },
};

static const LightSetupList sDemo3DLightSetupList = { sDemo3DLightSetups, LIGHT_COUNT };

static const BGSystemLCDConfig sDemo3DLCDConfig = { GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BGMODE_0, GX_BG0_AS_3D };
static const CellActorSystemSetup sDemo3DCellActorSetup = { 0, 0, 0, 512, 4, 124, 4, 112, 0, 32, 32, 32, 32, 16, 16 };

static const Light sDemo3DLights[LIGHT_COUNT] = {
    { { 0, -FX16_ONE, 0 }, GX_RGB(16, 16, 16) },
    { { 0, FX16_ONE, 0 }, GX_RGB(16, 16, 16) },
    { { 0, -FX16_ONE, 0 }, GX_RGB(16, 16, 16) },
    { { 0, -FX16_ONE, 0 }, GX_RGB(16, 16, 16) },
};

// The VRAM banks of a demo with 3D on the upper screen only, and of one with 3D on both
// clang-format off
static const BGSystemVRAMConfig sDemo3DVRAMConfigs[] = {
    {
        GX_VRAM_BG_16_F, GX_VRAM_BGEXTPLTT_NONE, GX_VRAM_SUB_BG_128_C, GX_VRAM_SUB_BGEXTPLTT_NONE,
        GX_VRAM_OBJ_16_G, GX_VRAM_OBJEXTPLTT_NONE, GX_VRAM_SUB_OBJ_16_I, GX_VRAM_SUB_OBJEXTPLTT_NONE,
        GX_VRAM_TEX_01_AB, GX_VRAM_TEXPLTT_0123_E, GX_OBJVRAMMODE_CHAR_1D_128K, GX_OBJVRAMMODE_CHAR_1D_32K,
    },
    {
        GX_VRAM_BG_16_F, GX_VRAM_BGEXTPLTT_NONE, GX_VRAM_SUB_BG_32_H, GX_VRAM_SUB_BGEXTPLTT_NONE,
        GX_VRAM_OBJ_16_G, GX_VRAM_OBJEXTPLTT_NONE, GX_VRAM_SUB_OBJ_16_I, GX_VRAM_SUB_OBJEXTPLTT_NONE,
        GX_VRAM_TEX_01_AB, GX_VRAM_TEXPLTT_0123_E, GX_OBJVRAMMODE_CHAR_1D_128K, GX_OBJVRAMMODE_CHAR_1D_32K,
    },
};

// clang-format on

// BG1 of the main screen and BG0 to BG2 of the sub screen, all hidden until a command or the demo's own code shows
// one
static const Demo3DBGSetup sDemo3DBGSetups[BG_COUNT] = {
    { 1,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x3800), GX_BG_CHARBASE(0), 0x8000,
        GX_BG_EXTPLTT_01, 0, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT,
      FALSE },
    { 4,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0), GX_BG_CHARBASE(0x4000), 0x8000,
        GX_BG_EXTPLTT_01, 0, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT,
      FALSE },
    { 5,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x1000), GX_BG_CHARBASE(0x8000), 0x8000,
        GX_BG_EXTPLTT_01, 1, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT,
      FALSE },
    { 6,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_256, GX_BG_SCRBASE(0x2000), GX_BG_CHARBASE(0x10000), 0x10000,
        GX_BG_EXTPLTT_01, 2, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT,
      FALSE },
};

// The 3D system calls this once it is set up
static void Demo3DGraphic_G3DInit(void) {
    u32 i;

    GFL_BGSystemSet3DBGPriority(0);
    G3X_SetShading(GX_SHADING_HIGHLIGHT);
    G3X_AntiAlias(FALSE);
    G3X_AlphaTest(FALSE, 0);
    G3X_AlphaBlend(TRUE);
    G3X_EdgeMarking(FALSE);
    G3X_SetFog(FALSE, GX_FOGBLEND_COLOR_ALPHA, GX_FOGSLOPE_0x8000, 0);
    G3X_SetClearColor(GX_RGB(0, 0, 0), 0, 0x7fff, 63, FALSE);
    G3_ViewPort(0, 0, 255, 191);
    for (i = 0; i < NELEMS(sDemo3DLights); i++) {
        GFL_G3DSystemLightSet(i, &sDemo3DLights[i]);
    }
    GFL_G3DSystemSetSwapBufferParams(GX_SORTMODE_AUTO, GX_BUFFERMODE_Z);
}

Demo3DGraphic *Demo3DGraphic_Create(u32 layout, u32 demoId, HeapID heapId) {
    Demo3DGraphic *graphic = GFL_HeapAllocate(heapId, sizeof(Demo3DGraphic), FALSE, "demo3d_graphic.c", 346);

    MI_CpuFill8(graphic, 0, sizeof(Demo3DGraphic));
    graphic->dual3D = Demo3DData_IsDual3D(demoId);
    G2_BlendNone();
    G2S_BlendNone();
    GX_SetVisibleWnd(GX_WNDMASK_NONE);
    GXS_SetVisibleWnd(GX_WNDMASK_NONE);
    GFL_BGSystemInitVRAM(GX_VRAM_NONE);
    GFL_BGSystemSetVRAMBanks(&sDemo3DVRAMConfigs[graphic->dual3D]);
    GFL_BGSystemSetDisplayLayout(layout);
    GFL_BGSystemEnableEngines();
    GFL_BGSystemDisableAllA();
    GFL_BGSystemDisableAllB();
    GFL_TextRndInitColorIndexLUT();
    if (!graphic->dual3D) {
        Demo3DBG_Init(&graphic->bg, heapId);
        Demo3DCellActor_Init(&graphic->cellActor, &sDemo3DVRAMConfigs[0], heapId);
        graphic->vblankTask = GFL_VBlankTCBAdd(Demo3DGraphic_VBlank, graphic, 0);
    }
    Demo3DG3dSystem_Init(&graphic->g3d, heapId);
    return graphic;
}

void Demo3DGraphic_Free(Demo3DGraphic *graphic) {
    if (!graphic->dual3D) {
        GFL_TCBRemove(graphic->vblankTask);
    }
    Demo3DG3dSystem_Free(&graphic->g3d);
    if (!graphic->dual3D) {
        Demo3DCellActor_Free(&graphic->cellActor);
        Demo3DBG_Free(&graphic->bg);
    }
    GFL_TextRndResetColorIndexLUT();
    G2_BlendNone();
    G2S_BlendNone();
    GX_SetVisibleWnd(GX_WNDMASK_NONE);
    GXS_SetVisibleWnd(GX_WNDMASK_NONE);
    MI_CpuFill8(graphic, 0, sizeof(Demo3DGraphic));
    GFL_HeapFree(graphic);
}

void Demo3DGraphic_Update(Demo3DGraphic *graphic) {
    if (!graphic->dual3D) {
        Demo3DCellActor_Update(&graphic->cellActor);
        Demo3DBG_Update(&graphic->bg);
    }
}

void Demo3DGraphic_Begin3D(Demo3DGraphic *graphic) {
    Demo3DG3dSystem_Begin(&graphic->g3d);
}

void Demo3DGraphic_End3D(Demo3DGraphic *graphic) {
    Demo3DG3dSystem_End(&graphic->g3d);
}

CellActorUnit *Demo3DGraphic_GetCellActorUnit(Demo3DGraphic *graphic) {
    return Demo3DCellActor_GetUnit(&graphic->cellActor);
}

void Demo3DGraphic_SetLightColors(Demo3DGraphic *graphic, const GXRgb *colors, u32 unused) {
    Demo3DG3dSystem *g3d = &graphic->g3d;

    GFL_G3DLightSetColor(g3d->lights, 0, &colors[0]);
    GFL_G3DLightSetColor(g3d->lights, 1, &colors[1]);
    GFL_G3DLightSetColor(g3d->lights, 2, &colors[2]);
    GFL_G3DLightSetColor(g3d->lights, 3, &colors[3]);
    GFL_G3DLightFlush(g3d->lights);
}

void Demo3DGraphic_SetLightColor(Demo3DGraphic *graphic, u8 light, GXRgb color) {
    GFL_G3DLightSetColor(graphic->g3d.lights, light, &color);
}

void Demo3DGraphic_SetLightVector(Demo3DGraphic *graphic, u8 light, const VecFx16 *direction) {
    VecFx16 normal;

    VEC_Fx16Normalize(direction, &normal);
    GFL_G3DLightSetDirectionVector(graphic->g3d.lights, light, &normal);
}

static void Demo3DGraphic_VBlank(TCB *tcb, void *data) {
    Demo3DGraphic *graphic = data;

    if (!graphic->dual3D) {
        Demo3DBG_VBlank(&graphic->bg);
        Demo3DCellActor_VBlank(&graphic->cellActor);
    }
}

static void Demo3DBG_Init(Demo3DBG *bg, HeapID heapId) {
    u32 i;

    MI_CpuFill8(bg, 0, sizeof(Demo3DBG));
    GFL_BGSystemCreate(heapId);
    BmpWindow_InitAllocator(heapId);
    GFL_BGSystemSetLCDConfig(&sDemo3DLCDConfig);
    for (i = 0; i < NELEMS(sDemo3DBGSetups); i++) {
        GFL_BGSystemCreateBG(sDemo3DBGSetups[i].bg, &sDemo3DBGSetups[i].setup, sDemo3DBGSetups[i].mode);
        GFL_BGSystemClearBG(sDemo3DBGSetups[i].bg);
        GFL_BGSystemSetBGEnabled(sDemo3DBGSetups[i].bg, sDemo3DBGSetups[i].enabled);
    }
    GFL_BGSystemFillChar(1, 0, 1, 0);
}

static void Demo3DBG_Free(Demo3DBG *bg) {
    u32 i;

    GFL_BGSystemFreeFilledChar(1, 1, 0);
    for (i = 0; i < NELEMS(sDemo3DBGSetups); i++) {
        GFL_BGSystemSetBGEnabled(sDemo3DBGSetups[i].bg, FALSE);
        GFL_BGSystemReleaseBG(sDemo3DBGSetups[i].bg);
    }
    BmpWindow_FreeAllocator();
    GFL_BGSystemFree();
    MI_CpuFill8(bg, 0, sizeof(Demo3DBG));
}

static void Demo3DBG_Update(Demo3DBG *bg) {
}

static void Demo3DBG_VBlank(Demo3DBG *bg) {
    GFL_BGSystemUpdate();
}

static void Demo3DCellActor_Init(Demo3DCellActor *cellActor, const BGSystemVRAMConfig *vramConfig, HeapID heapId) {
    MI_CpuFill8(cellActor, 0, sizeof(Demo3DCellActor));
    CellActorSystem_Create(&sDemo3DCellActorSetup, vramConfig, heapId);
    cellActor->unit = CellActorUnit_Create(32, 0, heapId);
    CellActorUnit_UseSystemRenderer(cellActor->unit);
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_OBJ, TRUE);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_OBJ, TRUE);
}

static void Demo3DCellActor_Free(Demo3DCellActor *cellActor) {
    CellActorUnit_Delete(cellActor->unit);
    CellActorSystem_Delete();
    MI_CpuFill8(cellActor, 0, sizeof(Demo3DCellActor));
}

static void Demo3DCellActor_Update(Demo3DCellActor *cellActor) {
    CellActorSystem_Draw();
}

static void Demo3DCellActor_VBlank(Demo3DCellActor *cellActor) {
    CellActorSystem_VBlank();
}

static CellActorUnit *Demo3DCellActor_GetUnit(Demo3DCellActor *cellActor) {
    return cellActor->unit;
}

static void Demo3DG3dSystem_Init(Demo3DG3dSystem *g3d, HeapID heapId) {
    GFL_G3DSystemCreate(FALSE, 2, FALSE, 4, 0, heapId, Demo3DGraphic_G3DInit);
    g3d->lights = GFL_G3DLightCreate(&sDemo3DLightSetupList, heapId);
    GFL_G3DLightFlush(g3d->lights);
}

static void Demo3DG3dSystem_Free(Demo3DG3dSystem *g3d) {
    GFL_G3DLightFree(g3d->lights);
    GFL_G3DSystemFree();
}

static void Demo3DG3dSystem_Begin(Demo3DG3dSystem *g3d) {
    GFL_G3DSystemReset();
    GFL_G3DSystemMtxViewFlush();
}

static void Demo3DG3dSystem_End(Demo3DG3dSystem *g3d) {
    GFL_G3DSystemRequestSwapBuffers();
}
