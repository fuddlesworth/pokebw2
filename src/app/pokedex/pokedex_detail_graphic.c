// The ROM names this file zukan_detail_graphic.c.
#include "types.h"
#include "app/pokedex/pokedex_detail.h"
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

// The detail screen's BGs, cell actors and 3D system. The 3D system is only created for the pages that use it

typedef struct {
    u32 padding0;
} PokedexDetailBG;

typedef struct {
    CellActorUnit *unit;
} PokedexDetailCellActor;

typedef struct {
    G3DCamera *camera;
} PokedexDetailG3dSystem;

struct PokedexDetailGraphic {
    PokedexDetailBG bg;
    PokedexDetailCellActor cellActor;
    PokedexDetailG3dSystem g3d;
    TCB *vblankTask;
    BOOL g3dCreated;
};

static void PokedexDetailGraphic_VBlank(TCB *tcb, void *data);
static void PokedexDetailBG_Init(PokedexDetailBG *bg, HeapID heapId);
static void PokedexDetailBG_Free(PokedexDetailBG *bg);
static void PokedexDetailBG_Update(PokedexDetailBG *bg);
static void PokedexDetailBG_VBlank(PokedexDetailBG *bg);
static void PokedexDetailCellActor_Init(PokedexDetailCellActor *cellActor, const BGSystemVRAMConfig *vramConfig,
                                        HeapID heapId);
static void PokedexDetailCellActor_Free(PokedexDetailCellActor *cellActor);
static void PokedexDetailCellActor_Update(PokedexDetailCellActor *cellActor);
static void PokedexDetailCellActor_VBlank(PokedexDetailCellActor *cellActor);
static CellActorUnit *PokedexDetailCellActor_GetUnit(PokedexDetailCellActor *cellActor);
static void PokedexDetailG3dSystem_Init(PokedexDetailG3dSystem *g3d, HeapID heapId);
static void PokedexDetailG3dSystem_Free(PokedexDetailG3dSystem *g3d);
static void PokedexDetailG3dSystem_Begin(PokedexDetailG3dSystem *g3d);
static void PokedexDetailG3dSystem_End(PokedexDetailG3dSystem *g3d);

static const BGSystemVRAMConfig sVRAMConfig = {
    GX_VRAM_BG_128_A,  GX_VRAM_BGEXTPLTT_23_G,  GX_VRAM_SUB_BG_128_C,        GX_VRAM_SUB_BGEXTPLTT_NONE,
    GX_VRAM_OBJ_128_B, GX_VRAM_OBJEXTPLTT_NONE, GX_VRAM_SUB_OBJ_16_I,        GX_VRAM_SUB_OBJEXTPLTT_NONE,
    GX_VRAM_TEX_0_D,   GX_VRAM_TEXPLTT_0123_E,  GX_OBJVRAMMODE_CHAR_1D_128K, GX_OBJVRAMMODE_CHAR_1D_128K,
};

static const VecFx32 sCameraPosition = { 0, 0, FX32_CONST(70) };
static const VecFx32 sCameraTarget = { 0, 0, 0 };
static const VecFx32 sCameraUpVector = { 0, FX32_ONE, 0 };

static const PokedexDetailBGSetup sBGSetups[BGSYS_BG_COUNT] = {
    { 0,
      { 0, 0, 0x1000, 0, BGRES_256x512, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x0000), GX_BG_CHARBASE(0x04000), 0x8000,
        GX_BG_EXTPLTT_01, 0, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT,
      TRUE },
    { 1,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x1000), GX_BG_CHARBASE(0x0c000), 0x4000,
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
      { 0, 0, 0x1000, 0, BGRES_256x512, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x0000), GX_BG_CHARBASE(0x04000), 0x8000,
        GX_BG_EXTPLTT_01, 0, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT,
      TRUE },
    { 5,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x1000), GX_BG_CHARBASE(0x0c000), 0x4000,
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

static const Light sLights[] = {
    { { 0, -FX16_ONE, 0 }, GX_RGB(16, 16, 16) },
    { { 0, FX16_ONE, 0 }, GX_RGB(16, 16, 16) },
    { { 0, -FX16_ONE, 0 }, GX_RGB(16, 16, 16) },
    { { 0, -FX16_ONE, 0 }, GX_RGB(16, 16, 16) },
};

static const BGSystemLCDConfig sLCDConfig = { GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BGMODE_0, GX_BG0_AS_2D };
static const CellActorSystemSetup sCellActorSetup = { 0, 0, 0, 512, 4, 124, 4, 124, 0, 32, 32, 32, 32, 16, 16 };

// The 3D system calls this once it is set up
static void PokedexDetailGraphic_G3DInit(void) {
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

PokedexDetailGraphic *PokedexDetailGraphic_Create(u32 layout, HeapID heapId, BOOL with3D) {
    PokedexDetailGraphic *graphic =
        GFL_HeapAllocate(heapId, sizeof(PokedexDetailGraphic), FALSE, "zukan_detail_graphic.c", 475);

    MI_CpuFill8(graphic, 0, sizeof(PokedexDetailGraphic));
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
    graphic->g3dCreated = FALSE;
    PokedexDetailBG_Init(&graphic->bg, heapId);
    PokedexDetailCellActor_Init(&graphic->cellActor, &sVRAMConfig, heapId);
    if (with3D) {
        PokedexDetailGraphic_Create3D(graphic, heapId);
    }
    graphic->vblankTask = GFL_VBlankTCBAdd(PokedexDetailGraphic_VBlank, graphic, 0);
    return graphic;
}

void PokedexDetailGraphic_Free(PokedexDetailGraphic *graphic) {
    GFL_TCBRemove(graphic->vblankTask);
    PokedexDetailGraphic_Free3D(graphic);
    PokedexDetailCellActor_Free(&graphic->cellActor);
    PokedexDetailBG_Free(&graphic->bg);
    GFL_TextRndResetColorIndexLUT();
    G2_BlendNone();
    G2S_BlendNone();
    GX_SetVisibleWnd(GX_WNDMASK_NONE);
    GXS_SetVisibleWnd(GX_WNDMASK_NONE);
    MI_CpuFill8(graphic, 0, sizeof(PokedexDetailGraphic));
    GFL_HeapFree(graphic);
}

void PokedexDetailGraphic_Update(PokedexDetailGraphic *graphic) {
    PokedexDetailCellActor_Update(&graphic->cellActor);
    PokedexDetailBG_Update(&graphic->bg);
}

void PokedexDetailGraphic_Begin3D(PokedexDetailGraphic *graphic) {
    if (graphic->g3dCreated) {
        PokedexDetailG3dSystem_Begin(&graphic->g3d);
    }
}

void PokedexDetailGraphic_End3D(PokedexDetailGraphic *graphic) {
    if (graphic->g3dCreated) {
        PokedexDetailG3dSystem_End(&graphic->g3d);
    }
}

CellActorUnit *PokedexDetailGraphic_GetCellActorUnit(PokedexDetailGraphic *graphic) {
    return PokedexDetailCellActor_GetUnit(&graphic->cellActor);
}

void PokedexDetailGraphic_Create3D(PokedexDetailGraphic *graphic, HeapID heapId) {
    if (!graphic->g3dCreated) {
        graphic->g3dCreated = TRUE;
        PokedexDetailG3dSystem_Init(&graphic->g3d, heapId);
    }
}

void PokedexDetailGraphic_Free3D(PokedexDetailGraphic *graphic) {
    if (graphic->g3dCreated) {
        PokedexDetailG3dSystem_Free(&graphic->g3d);
        graphic->g3dCreated = FALSE;
    }
}

static void PokedexDetailGraphic_VBlank(TCB *tcb, void *data) {
    PokedexDetailGraphic *graphic = data;

    PokedexDetailBG_VBlank(&graphic->bg);
    PokedexDetailCellActor_VBlank(&graphic->cellActor);
}

static void PokedexDetailBG_Init(PokedexDetailBG *bg, HeapID heapId) {
    u32 i;

    MI_CpuFill8(bg, 0, sizeof(PokedexDetailBG));
    GFL_BGSystemCreate(heapId);
    BmpWindow_InitAllocator(heapId);
    GFL_BGSystemSetLCDConfig(&sLCDConfig);
    for (i = 0; i < NELEMS(sBGSetups); i++) {
        GFL_BGSystemCreateBG(sBGSetups[i].bg, &sBGSetups[i].setup, sBGSetups[i].mode);
        GFL_BGSystemClearBG(sBGSetups[i].bg);
        GFL_BGSystemSetBGEnabled(sBGSetups[i].bg, sBGSetups[i].enabled);
    }
}

static void PokedexDetailBG_Free(PokedexDetailBG *bg) {
    u32 i;

    for (i = 0; i < NELEMS(sBGSetups); i++) {
        GFL_BGSystemReleaseBG(sBGSetups[i].bg);
    }
    BmpWindow_FreeAllocator();
    GFL_BGSystemFree();
    MI_CpuFill8(bg, 0, sizeof(PokedexDetailBG));
}

static void PokedexDetailBG_Update(PokedexDetailBG *bg) {
}

static void PokedexDetailBG_VBlank(PokedexDetailBG *bg) {
    GFL_BGSystemUpdate();
}

static void PokedexDetailCellActor_Init(PokedexDetailCellActor *cellActor, const BGSystemVRAMConfig *vramConfig,
                                        HeapID heapId) {
    MI_CpuFill8(cellActor, 0, sizeof(PokedexDetailCellActor));
    CellActorSystem_Create(&sCellActorSetup, vramConfig, heapId);
    cellActor->unit = CellActorUnit_Create(96, 0, heapId);
    CellActorUnit_UseSystemRenderer(cellActor->unit);
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_OBJ, TRUE);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_OBJ, TRUE);
}

static void PokedexDetailCellActor_Free(PokedexDetailCellActor *cellActor) {
    CellActorUnit_Delete(cellActor->unit);
    CellActorSystem_Delete();
    MI_CpuFill8(cellActor, 0, sizeof(PokedexDetailCellActor));
}

static void PokedexDetailCellActor_Update(PokedexDetailCellActor *cellActor) {
    CellActorSystem_Draw();
}

static void PokedexDetailCellActor_VBlank(PokedexDetailCellActor *cellActor) {
    CellActorSystem_VBlank();
}

static CellActorUnit *PokedexDetailCellActor_GetUnit(PokedexDetailCellActor *cellActor) {
    return cellActor->unit;
}

static void PokedexDetailG3dSystem_Init(PokedexDetailG3dSystem *g3d, HeapID heapId) {
    GFL_G3DSystemCreate(FALSE, 1, 0, 2, 0, heapId, PokedexDetailGraphic_G3DInit);
    // A 40 degree field of view
    g3d->camera = GFL_G3DCameraCreate(G3DCAM_PROJECTION_PERSPECTIVE, FX_SinIdx(DEG_TO_IDX(20)),
                                      FX_CosIdx(DEG_TO_IDX(20)), FX32_CONST(4.0 / 3.0), 0, 0x107c20, FX32_CONST(1024),
                                      0, &sCameraPosition, &sCameraUpVector, &sCameraTarget, heapId);
}

static void PokedexDetailG3dSystem_Free(PokedexDetailG3dSystem *g3d) {
    GFL_G3DCameraFree(g3d->camera);
    GFL_G3DSystemFree();
}

static void PokedexDetailG3dSystem_Begin(PokedexDetailG3dSystem *g3d) {
    GFL_G3DSystemReset();
    GFL_G3DCameraFlush(g3d->camera);
    GFL_G3DSystemMtxViewFlush();
}

static void PokedexDetailG3dSystem_End(PokedexDetailG3dSystem *g3d) {
    GFL_G3DSystemRequestSwapBuffers();
}
