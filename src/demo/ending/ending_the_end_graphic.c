// The ROM names this file the_end_graphic.c.
#include "types.h"
#include "demo/ending/ending_the_end.h"
#include "gfl/g3d/g3d_system.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_graphics.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "gfl/task/task_tcb.h"
#include "nitro/fx.h"
#include "nitro/gx.h"
#include "system/ui/ui_gf_font.h"

// The BGs, cell actors and 3D system of the "THE END" picture

typedef struct {
    u32 unk0;
} TheEndBG;

typedef struct {
    CellActorUnit *unit;
} TheEndCellActor;

typedef struct {
    G3DCamera *camera;
} TheEndG3dSystem;

struct TheEndGraphic {
    TheEndBG bg;
    TheEndCellActor cellActor;
    TheEndG3dSystem g3d;
    TCB *vblankTask;
};

typedef struct {
    u32 bg;
    BGSetup setup;
    u32 mode;
    u32 enabled;
} TheEndBGSetup;

static void TheEndGraphic_VBlank(TCB *tcb, void *data);
static void TheEndBG_Init(TheEndBG *bg, HeapID heapId);
static void TheEndBG_Free(TheEndBG *bg);
static void TheEndBG_Update(TheEndBG *bg);
static void TheEndBG_VBlank(TheEndBG *bg);
static void TheEndCellActor_Init(TheEndCellActor *cellActor, const BGSystemVRAMConfig *vramConfig, HeapID heapId);
static void TheEndCellActor_Free(TheEndCellActor *cellActor);
static void TheEndCellActor_Update(TheEndCellActor *cellActor);
static void TheEndCellActor_VBlank(TheEndCellActor *cellActor);
static void TheEndG3dSystem_Init(TheEndG3dSystem *g3d, HeapID heapId);
static void TheEndG3dSystem_Free(TheEndG3dSystem *g3d);

static const VecFx32 sTheEndCameraTarget = { 0, FX32_ONE, 0 };
static const VecFx32 sTheEndCameraPosition = { FX32_CONST(6.7), FX32_CONST(6.7), FX32_CONST(17.3) };
static const VecFx32 sTheEndCameraUpVector = { 0, FX32_CONST(2.6), 0 };

static const BGSystemLCDConfig sTheEndLCDConfig = { GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BGMODE_0, GX_BG0_AS_3D };
static const CellActorSystemSetup sTheEndCellActorSetup = { 0, 0, 0, 512, 4, 124, 4, 124, 0, 32, 32, 32, 32, 16, 16 };

static const Light sTheEndLights[] = {
    { { 0, -FX16_ONE, 0 }, GX_RGB(16, 16, 16) },
    { { 0, FX16_ONE, 0 }, GX_RGB(16, 16, 16) },
    { { 0, -FX16_ONE, 0 }, GX_RGB(16, 16, 16) },
    { { 0, -FX16_ONE, 0 }, GX_RGB(16, 16, 16) },
};

static const BGSystemVRAMConfig sTheEndVRAMConfig = {
    GX_VRAM_BG_128_A,  GX_VRAM_BGEXTPLTT_NONE,  GX_VRAM_SUB_BG_128_C,        GX_VRAM_SUB_BGEXTPLTT_NONE,
    GX_VRAM_OBJ_128_B, GX_VRAM_OBJEXTPLTT_NONE, GX_VRAM_SUB_OBJ_16_I,        GX_VRAM_SUB_OBJEXTPLTT_NONE,
    GX_VRAM_TEX_0_D,   GX_VRAM_TEXPLTT_0_F,     GX_OBJVRAMMODE_CHAR_1D_128K, GX_OBJVRAMMODE_CHAR_1D_32K,
};

static const TheEndBGSetup sTheEndBGSetups[2] = {
    { 1,
      { 0, 0, 0x1000, 0, BGRES_256x512, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x1000), GX_BG_CHARBASE(0x4000), 0x8000,
        GX_BG_EXTPLTT_01, 1, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT,
      TRUE },
    { 2,
      { 0, 0, 0x1000, 0, BGRES_256x256, GX_BG_COLORMODE_256, GX_BG_SCRBASE(0x2000), GX_BG_CHARBASE(0x10000), 0x8000,
        GX_BG_EXTPLTT_01, 2, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT,
      TRUE },
};

// The 3D system calls this once it is set up
static void TheEndGraphic_G3DInit(void) {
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
    for (i = 0; i < NELEMS(sTheEndLights); i++) {
        GFL_G3DSystemLightSet(i, &sTheEndLights[i]);
    }
    GFL_G3DSystemSetSwapBufferParams(GX_SORTMODE_AUTO, GX_BUFFERMODE_Z);
}

TheEndGraphic *TheEndGraphic_Create(u32 layout, HeapID heapId) {
    TheEndGraphic *graphic = GFL_HeapAllocate(heapId, sizeof(TheEndGraphic), FALSE, "the_end_graphic.c", 460);

    MI_CpuFill8(graphic, 0, sizeof(TheEndGraphic));
    G2_BlendNone();
    G2S_BlendNone();
    GX_SetVisibleWnd(GX_WNDMASK_NONE);
    GXS_SetVisibleWnd(GX_WNDMASK_NONE);
    GFL_BGSystemInitVRAM(GX_VRAM_NONE);
    GFL_BGSystemSetVRAMBanks(&sTheEndVRAMConfig);
    GFL_BGSystemSetDisplayLayout(layout);
    GFL_BGSystemEnableEngines();
    GFL_BGSystemDisableAllA();
    GFL_BGSystemDisableAllB();
    GFL_TextRndInitColorIndexLUT();
    TheEndBG_Init(&graphic->bg, heapId);
    TheEndCellActor_Init(&graphic->cellActor, &sTheEndVRAMConfig, heapId);
    TheEndG3dSystem_Init(&graphic->g3d, heapId);
    graphic->vblankTask = GFL_VBlankTCBAdd(TheEndGraphic_VBlank, graphic, 0);
    return graphic;
}

void TheEndGraphic_Free(TheEndGraphic *graphic) {
    GFL_TCBRemove(graphic->vblankTask);
    TheEndG3dSystem_Free(&graphic->g3d);
    TheEndCellActor_Free(&graphic->cellActor);
    TheEndBG_Free(&graphic->bg);
    GFL_TextRndResetColorIndexLUT();
    G2_BlendNone();
    G2S_BlendNone();
    GX_SetVisibleWnd(GX_WNDMASK_NONE);
    GXS_SetVisibleWnd(GX_WNDMASK_NONE);
    MI_CpuFill8(graphic, 0, sizeof(TheEndGraphic));
    GFL_HeapFree(graphic);
}

void TheEndGraphic_Update(TheEndGraphic *graphic) {
    TheEndCellActor_Update(&graphic->cellActor);
    TheEndBG_Update(&graphic->bg);
}

static void TheEndGraphic_VBlank(TCB *tcb, void *data) {
    TheEndGraphic *graphic = data;

    TheEndBG_VBlank(&graphic->bg);
    TheEndCellActor_VBlank(&graphic->cellActor);
}

static void TheEndBG_Init(TheEndBG *bg, HeapID heapId) {
    u32 i;

    MI_CpuFill8(bg, 0, sizeof(TheEndBG));
    GFL_BGSystemCreate(heapId);
    BmpWindow_InitAllocator(heapId);
    GFL_BGSystemSetLCDConfig(&sTheEndLCDConfig);
    for (i = 0; i < NELEMS(sTheEndBGSetups); i++) {
        GFL_BGSystemCreateBG(sTheEndBGSetups[i].bg, &sTheEndBGSetups[i].setup, sTheEndBGSetups[i].mode);
        GFL_BGSystemClearBG(sTheEndBGSetups[i].bg);
        GFL_BGSystemSetBGEnabled(sTheEndBGSetups[i].bg, sTheEndBGSetups[i].enabled);
    }
}

static void TheEndBG_Free(TheEndBG *bg) {
    u32 i;

    for (i = 0; i < NELEMS(sTheEndBGSetups); i++) {
        GFL_BGSystemReleaseBG(sTheEndBGSetups[i].bg);
    }
    BmpWindow_FreeAllocator();
    GFL_BGSystemFree();
    MI_CpuFill8(bg, 0, sizeof(TheEndBG));
}

static void TheEndBG_Update(TheEndBG *bg) {
}

static void TheEndBG_VBlank(TheEndBG *bg) {
    GFL_BGSystemUpdate();
}

static void TheEndCellActor_Init(TheEndCellActor *cellActor, const BGSystemVRAMConfig *vramConfig, HeapID heapId) {
    MI_CpuFill8(cellActor, 0, sizeof(TheEndCellActor));
    CellActorSystem_Create(&sTheEndCellActorSetup, vramConfig, heapId);
    cellActor->unit = CellActorUnit_Create(128, 0, heapId);
    CellActorUnit_UseSystemRenderer(cellActor->unit);
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_OBJ, TRUE);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_OBJ, TRUE);
}

static void TheEndCellActor_Free(TheEndCellActor *cellActor) {
    CellActorUnit_Delete(cellActor->unit);
    CellActorSystem_Delete();
    MI_CpuFill8(cellActor, 0, sizeof(TheEndCellActor));
}

static void TheEndCellActor_Update(TheEndCellActor *cellActor) {
    CellActorSystem_Draw();
}

static void TheEndCellActor_VBlank(TheEndCellActor *cellActor) {
    CellActorSystem_VBlank();
}

static void TheEndG3dSystem_Init(TheEndG3dSystem *g3d, HeapID heapId) {
    GFL_G3DSystemCreate(FALSE, 1, 0, 1, 0, heapId, TheEndGraphic_G3DInit);
    // A 40 degree field of view
    g3d->camera = GFL_G3DCameraCreate(G3DCAM_PROJECTION_PERSPECTIVE, FX_SinIdx(DEG_TO_IDX(20)),
                                      FX_CosIdx(DEG_TO_IDX(20)), FX32_CONST(4.0 / 3.0), 0, FX32_ONE, FX32_CONST(1024),
                                      0, &sTheEndCameraPosition, &sTheEndCameraUpVector, &sTheEndCameraTarget, heapId);
}

static void TheEndG3dSystem_Free(TheEndG3dSystem *g3d) {
    GFL_G3DCameraFree(g3d->camera);
    GFL_G3DSystemFree();
}
