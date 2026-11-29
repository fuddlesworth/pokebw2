// The ROM names this file un_select_graphic.c.
#include "types.h"
#include "app/unity_tower/unity_tower_floor_select_graphic.h"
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

// The BGs, cell actors and 3D system of the Unity Tower's floor select, named after the ROM's "un_select_graphic.c".
// The names are ours

typedef struct {
    u32 unk0;
} UnityTowerFloorSelectBG;

typedef struct {
    CellActorUnit *unit;
} UnityTowerFloorSelectCellActor;

typedef struct {
    G3DCamera *camera;
} UnityTowerFloorSelectG3dSystem;

struct UnityTowerFloorSelectGraphic {
    UnityTowerFloorSelectBG bg;
    UnityTowerFloorSelectCellActor cellActor;
    UnityTowerFloorSelectG3dSystem g3d;
    TCB *vblankTask;
};

typedef struct {
    u32 bg;
    BGSetup setup;
    u32 mode;
    u32 enabled;
} UnityTowerFloorSelectBGSetup;

static void UnityTowerFloorSelectGraphic_VBlank(TCB *tcb, void *data);
static void UnityTowerFloorSelectBG_Init(UnityTowerFloorSelectBG *bg, HeapID heapId);
static void UnityTowerFloorSelectBG_Free(UnityTowerFloorSelectBG *bg);
static void UnityTowerFloorSelectBG_Update(UnityTowerFloorSelectBG *bg);
static void UnityTowerFloorSelectBG_VBlank(UnityTowerFloorSelectBG *bg);
static void UnityTowerFloorSelectCellActor_Init(UnityTowerFloorSelectCellActor *cellActor,
                                                const BGSystemVRAMConfig *vramConfig, HeapID heapId);
static void UnityTowerFloorSelectCellActor_Free(UnityTowerFloorSelectCellActor *cellActor);
static void UnityTowerFloorSelectCellActor_Update(UnityTowerFloorSelectCellActor *cellActor);
static void UnityTowerFloorSelectCellActor_VBlank(UnityTowerFloorSelectCellActor *cellActor);
static CellActorUnit *UnityTowerFloorSelectCellActor_GetUnit(UnityTowerFloorSelectCellActor *cellActor);
static void UnityTowerFloorSelectG3dSystem_Init(UnityTowerFloorSelectG3dSystem *g3d, HeapID heapId);
static void UnityTowerFloorSelectG3dSystem_Free(UnityTowerFloorSelectG3dSystem *g3d);

static const VecFx32 sUnityTowerFloorSelectCameraUpVector = { 0, FX32_CONST(2.6), 0 };
static const VecFx32 sUnityTowerFloorSelectCameraPosition = { FX32_CONST(6.7), FX32_CONST(6.7), FX32_CONST(17.3) };
static const VecFx32 sUnityTowerFloorSelectCameraTarget = { 0, FX32_ONE, 0 };

static const CellActorSystemSetup sUnityTowerFloorSelectCellActorSetup = { 0, 192, 0,  0,  4,  124, 4, 124,
                                                                           0, 32,  32, 32, 32, 16,  16 };
static const BGSystemLCDConfig sUnityTowerFloorSelectLCDConfig = { GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BGMODE_0,
                                                                   GX_BG0_AS_2D };

static const Light sUnityTowerFloorSelectLights[] = {
    { { 0, -FX16_ONE, 0 }, GX_RGB(16, 16, 16) },
    { { 0, FX16_ONE, 0 }, GX_RGB(16, 16, 16) },
    { { 0, -FX16_ONE, 0 }, GX_RGB(16, 16, 16) },
    { { 0, -FX16_ONE, 0 }, GX_RGB(16, 16, 16) },
};

static const BGSystemVRAMConfig sUnityTowerFloorSelectVRAMConfig = {
    GX_VRAM_BG_128_A,  GX_VRAM_BGEXTPLTT_NONE,  GX_VRAM_SUB_BG_128_C,       GX_VRAM_SUB_BGEXTPLTT_NONE,
    GX_VRAM_OBJ_128_B, GX_VRAM_OBJEXTPLTT_NONE, GX_VRAM_SUB_OBJ_16_I,       GX_VRAM_SUB_OBJEXTPLTT_NONE,
    GX_VRAM_TEX_0_D,   GX_VRAM_TEXPLTT_0_F,     GX_OBJVRAMMODE_CHAR_1D_32K, GX_OBJVRAMMODE_CHAR_1D_32K,
};

static const UnityTowerFloorSelectBGSetup sUnityTowerFloorSelectBGSetups[] = {
    { 0,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x0000), GX_BG_CHARBASE(0x04000), 0x4000,
        GX_BG_EXTPLTT_01, 0, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT,
      TRUE },
    { 1,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x1000), GX_BG_CHARBASE(0x08000), 0x8000,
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
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x0000), GX_BG_CHARBASE(0x04000), 0x8000,
        GX_BG_EXTPLTT_01, 0, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT,
      TRUE },
    { 6,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x1000), GX_BG_CHARBASE(0x08000), 0x8000,
        GX_BG_EXTPLTT_01, 2, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT,
      TRUE },
    { 7,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x2000), GX_BG_CHARBASE(0x10000), 0x8000,
        GX_BG_EXTPLTT_01, 3, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT,
      TRUE },
};

// The 3D system calls this once it is set up
static void UnityTowerFloorSelectGraphic_G3DInit(void) {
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
    for (i = 0; i < NELEMS(sUnityTowerFloorSelectLights); i++) {
        GFL_G3DSystemLightSet(i, &sUnityTowerFloorSelectLights[i]);
    }
    GFL_G3DSystemSetSwapBufferParams(GX_SORTMODE_AUTO, GX_BUFFERMODE_Z);
}

UnityTowerFloorSelectGraphic *UnityTowerFloorSelectGraphic_Create(u32 layout, HeapID heapId) {
    UnityTowerFloorSelectGraphic *graphic =
        GFL_HeapAllocate(heapId, sizeof(UnityTowerFloorSelectGraphic), FALSE, "un_select_graphic.c", 436);

    MI_CpuFill8(graphic, 0, sizeof(UnityTowerFloorSelectGraphic));
    G2_BlendNone();
    G2S_BlendNone();
    GX_SetVisibleWnd(GX_WNDMASK_NONE);
    GXS_SetVisibleWnd(GX_WNDMASK_NONE);
    GFL_BGSystemInitVRAM(GX_VRAM_NONE);
    GFL_BGSystemSetVRAMBanks(&sUnityTowerFloorSelectVRAMConfig);
    GFL_BGSystemSetDisplayLayout(layout);
    GFL_BGSystemEnableEngines();
    GFL_BGSystemDisableAllA();
    GFL_BGSystemDisableAllB();
    GFL_TextRndInitColorIndexLUT();
    UnityTowerFloorSelectBG_Init(&graphic->bg, heapId);
    UnityTowerFloorSelectCellActor_Init(&graphic->cellActor, &sUnityTowerFloorSelectVRAMConfig, heapId);
    UnityTowerFloorSelectG3dSystem_Init(&graphic->g3d, heapId);
    graphic->vblankTask = GFL_VBlankTCBAdd(UnityTowerFloorSelectGraphic_VBlank, graphic, 0);
    return graphic;
}

void UnityTowerFloorSelectGraphic_Free(UnityTowerFloorSelectGraphic *graphic) {
    GFL_TCBRemove(graphic->vblankTask);
    UnityTowerFloorSelectG3dSystem_Free(&graphic->g3d);
    UnityTowerFloorSelectCellActor_Free(&graphic->cellActor);
    UnityTowerFloorSelectBG_Free(&graphic->bg);
    GFL_TextRndResetColorIndexLUT();
    G2_BlendNone();
    G2S_BlendNone();
    GX_SetVisibleWnd(GX_WNDMASK_NONE);
    GXS_SetVisibleWnd(GX_WNDMASK_NONE);
    MI_CpuFill8(graphic, 0, sizeof(UnityTowerFloorSelectGraphic));
    GFL_HeapFree(graphic);
}

void UnityTowerFloorSelectGraphic_Update(UnityTowerFloorSelectGraphic *graphic) {
    UnityTowerFloorSelectCellActor_Update(&graphic->cellActor);
    UnityTowerFloorSelectBG_Update(&graphic->bg);
}

CellActorUnit *UnityTowerFloorSelectGraphic_GetCellActorUnit(UnityTowerFloorSelectGraphic *graphic) {
    return UnityTowerFloorSelectCellActor_GetUnit(&graphic->cellActor);
}

static void UnityTowerFloorSelectGraphic_VBlank(TCB *tcb, void *data) {
    UnityTowerFloorSelectGraphic *graphic = data;

    UnityTowerFloorSelectBG_VBlank(&graphic->bg);
    UnityTowerFloorSelectCellActor_VBlank(&graphic->cellActor);
}

static void UnityTowerFloorSelectBG_Init(UnityTowerFloorSelectBG *bg, HeapID heapId) {
    u32 i;

    MI_CpuFill8(bg, 0, sizeof(UnityTowerFloorSelectBG));
    GFL_BGSystemCreate(heapId);
    BmpWindow_InitAllocator(heapId);
    GFL_BGSystemSetLCDConfig(&sUnityTowerFloorSelectLCDConfig);
    for (i = 0; i < NELEMS(sUnityTowerFloorSelectBGSetups); i++) {
        GFL_BGSystemCreateBG(sUnityTowerFloorSelectBGSetups[i].bg, &sUnityTowerFloorSelectBGSetups[i].setup,
                             sUnityTowerFloorSelectBGSetups[i].mode);
        GFL_BGSystemClearBG(sUnityTowerFloorSelectBGSetups[i].bg);
        GFL_BGSystemSetBGEnabled(sUnityTowerFloorSelectBGSetups[i].bg, sUnityTowerFloorSelectBGSetups[i].enabled);
    }
}

static void UnityTowerFloorSelectBG_Free(UnityTowerFloorSelectBG *bg) {
    u32 i;

    for (i = 0; i < NELEMS(sUnityTowerFloorSelectBGSetups); i++) {
        GFL_BGSystemReleaseBG(sUnityTowerFloorSelectBGSetups[i].bg);
    }
    BmpWindow_FreeAllocator();
    GFL_BGSystemFree();
    MI_CpuFill8(bg, 0, sizeof(UnityTowerFloorSelectBG));
}

static void UnityTowerFloorSelectBG_Update(UnityTowerFloorSelectBG *bg) {
}

static void UnityTowerFloorSelectBG_VBlank(UnityTowerFloorSelectBG *bg) {
    GFL_BGSystemUpdate();
}

static void UnityTowerFloorSelectCellActor_Init(UnityTowerFloorSelectCellActor *cellActor,
                                                const BGSystemVRAMConfig *vramConfig, HeapID heapId) {
    MI_CpuFill8(cellActor, 0, sizeof(UnityTowerFloorSelectCellActor));
    CellActorSystem_Create(&sUnityTowerFloorSelectCellActorSetup, vramConfig, heapId);
    cellActor->unit = CellActorUnit_Create(128, 0, heapId);
    CellActorUnit_UseSystemRenderer(cellActor->unit);
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_OBJ, TRUE);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_OBJ, TRUE);
}

static void UnityTowerFloorSelectCellActor_Free(UnityTowerFloorSelectCellActor *cellActor) {
    CellActorUnit_Delete(cellActor->unit);
    CellActorSystem_Delete();
    MI_CpuFill8(cellActor, 0, sizeof(UnityTowerFloorSelectCellActor));
}

static void UnityTowerFloorSelectCellActor_Update(UnityTowerFloorSelectCellActor *cellActor) {
    CellActorSystem_Draw();
}

static void UnityTowerFloorSelectCellActor_VBlank(UnityTowerFloorSelectCellActor *cellActor) {
    CellActorSystem_VBlank();
}

static CellActorUnit *UnityTowerFloorSelectCellActor_GetUnit(UnityTowerFloorSelectCellActor *cellActor) {
    return cellActor->unit;
}

static void UnityTowerFloorSelectG3dSystem_Init(UnityTowerFloorSelectG3dSystem *g3d, HeapID heapId) {
    GFL_G3DSystemCreate(FALSE, 1, 0, 1, 0, heapId, UnityTowerFloorSelectGraphic_G3DInit);
    // A 40 degree field of view
    g3d->camera = GFL_G3DCameraCreate(G3DCAM_PROJECTION_PERSPECTIVE, FX_SinIdx(DEG_TO_IDX(20)),
                                      FX_CosIdx(DEG_TO_IDX(20)), FX32_CONST(4.0 / 3.0), 0, FX32_ONE, FX32_CONST(1024),
                                      0, &sUnityTowerFloorSelectCameraPosition, &sUnityTowerFloorSelectCameraUpVector,
                                      &sUnityTowerFloorSelectCameraTarget, heapId);
}

static void UnityTowerFloorSelectG3dSystem_Free(UnityTowerFloorSelectG3dSystem *g3d) {
    GFL_G3DCameraFree(g3d->camera);
    GFL_G3DSystemFree();
}
