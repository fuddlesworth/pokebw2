// The ROM names this file subway_map_graphic.c.
#include "types.h"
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
#include "tournament/battle_subway/battle_subway_subway_map.h"

// The BGs, cell actors and 3D system of the subway map

typedef struct {
    u32 unk0;
} SubwayMapBG;

typedef struct {
    CellActorUnit *unit;
} SubwayMapCellActor;

typedef struct {
    G3DCamera *camera;
} SubwayMapG3dSystem;

struct SubwayMapGraphic {
    SubwayMapBG bg;
    SubwayMapCellActor cellActor;
    SubwayMapG3dSystem g3d;
    TCB *vblankTask;
};

typedef struct {
    u32 bg;
    BGSetup setup;
    u32 mode;
    u32 enabled;
} SubwayMapBGSetup;

static void SubwayMapGraphic_VBlank(TCB *tcb, void *data);
static void SubwayMapBG_Init(SubwayMapBG *bg, HeapID heapId);
static void SubwayMapBG_Free(SubwayMapBG *bg);
static void SubwayMapBG_Update(SubwayMapBG *bg);
static void SubwayMapBG_VBlank(SubwayMapBG *bg);
static void SubwayMapCellActor_Init(SubwayMapCellActor *cellActor, const BGSystemVRAMConfig *vramConfig, HeapID heapId);
static void SubwayMapCellActor_Free(SubwayMapCellActor *cellActor);
static void SubwayMapCellActor_Update(SubwayMapCellActor *cellActor);
static void SubwayMapCellActor_VBlank(SubwayMapCellActor *cellActor);
static void SubwayMapG3dSystem_Init(SubwayMapG3dSystem *g3d, HeapID heapId);
static void SubwayMapG3dSystem_Free(SubwayMapG3dSystem *g3d);

static const VecFx32 sSubwayMapCameraTarget = { 0, FX32_ONE, 0 };
static const VecFx32 sSubwayMapCameraPosition = { FX32_CONST(6.7), FX32_CONST(6.7), FX32_CONST(17.3) };
static const VecFx32 sSubwayMapCameraUpVector = { 0, FX32_CONST(2.6), 0 };

static const BGSystemLCDConfig sSubwayMapLCDConfig = { GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BGMODE_0, GX_BG0_AS_3D };
static const CellActorSystemSetup sSubwayMapCellActorSetup = {
    0, 0, 0, 512, 4, 124, 4, 124, 0, 32, 32, 32, 32, 16, 16
};

static const Light sSubwayMapLights[] = {
    { { 0, -FX16_ONE, 0 }, GX_RGB(16, 16, 16) },
    { { 0, FX16_ONE, 0 }, GX_RGB(16, 16, 16) },
    { { 0, -FX16_ONE, 0 }, GX_RGB(16, 16, 16) },
    { { 0, -FX16_ONE, 0 }, GX_RGB(16, 16, 16) },
};

static const BGSystemVRAMConfig sSubwayMapVRAMConfig = {
    GX_VRAM_BG_128_A,  GX_VRAM_BGEXTPLTT_NONE,  GX_VRAM_SUB_BG_128_C,        GX_VRAM_SUB_BGEXTPLTT_NONE,
    GX_VRAM_OBJ_128_B, GX_VRAM_OBJEXTPLTT_NONE, GX_VRAM_SUB_OBJ_16_I,        GX_VRAM_SUB_OBJEXTPLTT_NONE,
    GX_VRAM_TEX_0_D,   GX_VRAM_TEXPLTT_0_F,     GX_OBJVRAMMODE_CHAR_1D_128K, GX_OBJVRAMMODE_CHAR_1D_32K,
};

static const SubwayMapBGSetup sSubwayMapBGSetups[2] = {
    { 1,
      { 0, 0, 0x1000, 0, BGRES_256x512, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x1000), GX_BG_CHARBASE(0x4000), 0x8000,
        GX_BG_EXTPLTT_01, 1, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT,
      TRUE },
    { 2,
      { 0, 0, 0x1000, 0, BGRES_256x512, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x2000), GX_BG_CHARBASE(0x4000), 0x8000,
        GX_BG_EXTPLTT_01, 2, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT,
      TRUE },
};

// The 3D system calls this once it is set up
static void SubwayMapGraphic_G3DInit(void) {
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
    for (i = 0; i < NELEMS(sSubwayMapLights); i++) {
        GFL_G3DSystemLightSet(i, &sSubwayMapLights[i]);
    }
    GFL_G3DSystemSetSwapBufferParams(GX_SORTMODE_AUTO, GX_BUFFERMODE_Z);
}

SubwayMapGraphic *SubwayMapGraphic_Create(u32 layout, HeapID heapId) {
    SubwayMapGraphic *graphic = GFL_HeapAllocate(heapId, sizeof(SubwayMapGraphic), FALSE, "subway_map_graphic.c", 460);

    MI_CpuFill8(graphic, 0, sizeof(SubwayMapGraphic));
    G2_BlendNone();
    G2S_BlendNone();
    GX_SetVisibleWnd(GX_WNDMASK_NONE);
    GXS_SetVisibleWnd(GX_WNDMASK_NONE);
    GFL_BGSystemInitVRAM(GX_VRAM_NONE);
    GFL_BGSystemSetVRAMBanks(&sSubwayMapVRAMConfig);
    GFL_BGSystemSetDisplayLayout(layout);
    GFL_BGSystemEnableEngines();
    GFL_BGSystemDisableAllA();
    GFL_BGSystemDisableAllB();
    GFL_TextRndInitColorIndexLUT();
    SubwayMapBG_Init(&graphic->bg, heapId);
    SubwayMapCellActor_Init(&graphic->cellActor, &sSubwayMapVRAMConfig, heapId);
    SubwayMapG3dSystem_Init(&graphic->g3d, heapId);
    graphic->vblankTask = GFL_VBlankTCBAdd(SubwayMapGraphic_VBlank, graphic, 0);
    return graphic;
}

void SubwayMapGraphic_Free(SubwayMapGraphic *graphic) {
    GFL_TCBRemove(graphic->vblankTask);
    SubwayMapG3dSystem_Free(&graphic->g3d);
    SubwayMapCellActor_Free(&graphic->cellActor);
    SubwayMapBG_Free(&graphic->bg);
    GFL_TextRndResetColorIndexLUT();
    G2_BlendNone();
    G2S_BlendNone();
    GX_SetVisibleWnd(GX_WNDMASK_NONE);
    GXS_SetVisibleWnd(GX_WNDMASK_NONE);
    MI_CpuFill8(graphic, 0, sizeof(SubwayMapGraphic));
    GFL_HeapFree(graphic);
}

void SubwayMapGraphic_Update(SubwayMapGraphic *graphic) {
    SubwayMapCellActor_Update(&graphic->cellActor);
    SubwayMapBG_Update(&graphic->bg);
}

static void SubwayMapGraphic_VBlank(TCB *tcb, void *data) {
    SubwayMapGraphic *graphic = data;

    SubwayMapBG_VBlank(&graphic->bg);
    SubwayMapCellActor_VBlank(&graphic->cellActor);
}

static void SubwayMapBG_Init(SubwayMapBG *bg, HeapID heapId) {
    u32 i;

    MI_CpuFill8(bg, 0, sizeof(SubwayMapBG));
    GFL_BGSystemCreate(heapId);
    BmpWindow_InitAllocator(heapId);
    GFL_BGSystemSetLCDConfig(&sSubwayMapLCDConfig);
    for (i = 0; i < NELEMS(sSubwayMapBGSetups); i++) {
        GFL_BGSystemCreateBG(sSubwayMapBGSetups[i].bg, &sSubwayMapBGSetups[i].setup, sSubwayMapBGSetups[i].mode);
        GFL_BGSystemClearBG(sSubwayMapBGSetups[i].bg);
        GFL_BGSystemSetBGEnabled(sSubwayMapBGSetups[i].bg, sSubwayMapBGSetups[i].enabled);
    }
}

static void SubwayMapBG_Free(SubwayMapBG *bg) {
    u32 i;

    for (i = 0; i < NELEMS(sSubwayMapBGSetups); i++) {
        GFL_BGSystemReleaseBG(sSubwayMapBGSetups[i].bg);
    }
    BmpWindow_FreeAllocator();
    GFL_BGSystemFree();
    MI_CpuFill8(bg, 0, sizeof(SubwayMapBG));
}

static void SubwayMapBG_Update(SubwayMapBG *bg) {
}

static void SubwayMapBG_VBlank(SubwayMapBG *bg) {
    GFL_BGSystemUpdate();
}

static void SubwayMapCellActor_Init(SubwayMapCellActor *cellActor, const BGSystemVRAMConfig *vramConfig,
                                    HeapID heapId) {
    MI_CpuFill8(cellActor, 0, sizeof(SubwayMapCellActor));
    CellActorSystem_Create(&sSubwayMapCellActorSetup, vramConfig, heapId);
    cellActor->unit = CellActorUnit_Create(128, 0, heapId);
    CellActorUnit_UseSystemRenderer(cellActor->unit);
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_OBJ, TRUE);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_OBJ, TRUE);
}

static void SubwayMapCellActor_Free(SubwayMapCellActor *cellActor) {
    CellActorUnit_Delete(cellActor->unit);
    CellActorSystem_Delete();
    MI_CpuFill8(cellActor, 0, sizeof(SubwayMapCellActor));
}

static void SubwayMapCellActor_Update(SubwayMapCellActor *cellActor) {
    CellActorSystem_Draw();
}

static void SubwayMapCellActor_VBlank(SubwayMapCellActor *cellActor) {
    CellActorSystem_VBlank();
}

static void SubwayMapG3dSystem_Init(SubwayMapG3dSystem *g3d, HeapID heapId) {
    GFL_G3DSystemCreate(FALSE, 1, 0, 1, 0, heapId, SubwayMapGraphic_G3DInit);
    // A 40 degree field of view
    g3d->camera =
        GFL_G3DCameraCreate(G3DCAM_PROJECTION_PERSPECTIVE, FX_SinIdx(DEG_TO_IDX(20)), FX_CosIdx(DEG_TO_IDX(20)),
                            FX32_CONST(4.0 / 3.0), 0, FX32_ONE, FX32_CONST(1024), 0, &sSubwayMapCameraPosition,
                            &sSubwayMapCameraUpVector, &sSubwayMapCameraTarget, heapId);
}

static void SubwayMapG3dSystem_Free(SubwayMapG3dSystem *g3d) {
    GFL_G3DCameraFree(g3d->camera);
    GFL_G3DSystemFree();
}
