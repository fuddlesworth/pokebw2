// The ROM names this file mystery_graphic.c.
#include "types.h"
#include "app/mystery_gift/mystery_gift_mystery_graphic.h"
#include "gfl/g3d/g3d_particle.h"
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

// Mystery Gift's BGs, cell actors and 3D system, which it turns on for the effect of a received gift. Our names; swan
// has none for this overlay

typedef struct {
    u32 unk0;
} MysteryGraphicBG;

typedef struct {
    CellActorUnit *unit;
    CellActorRenderer *renderer;
} MysteryGraphicCellActor;

typedef struct {
    G3DCamera *camera;
    BOOL active;
} MysteryG3dSystem;

struct MysteryGraphic {
    MysteryGraphicBG bg;
    MysteryGraphicCellActor cellActor;
    MysteryG3dSystem g3d;
    TCB *vblankTask;
    u16 heapId;
};

typedef struct {
    u32 bg;
    BGSetup setup;
    u32 mode;
    u32 enabled;
} MysteryBGSetup;

static void MysteryGraphic_G3DInit(void);
static void MysteryGraphic_VBlank(TCB *tcb, void *data);
static void MysteryGraphicBG_Init(MysteryGraphicBG *bg, HeapID heapId);
static void MysteryGraphicBG_Free(MysteryGraphicBG *bg);
static void MysteryGraphicBG_Update(MysteryGraphicBG *bg);
static void MysteryGraphicBG_VBlank(MysteryGraphicBG *bg);
static void MysteryGraphicCellActor_Init(MysteryGraphicCellActor *cellActor, const BGSystemVRAMConfig *vramConfig,
                                         HeapID heapId);
static void MysteryGraphicCellActor_Free(MysteryGraphicCellActor *cellActor);
static void MysteryGraphicCellActor_Update(MysteryGraphicCellActor *cellActor);
static void MysteryGraphicCellActor_VBlank(MysteryGraphicCellActor *cellActor);
static CellActorUnit *MysteryGraphicCellActor_GetUnit(MysteryGraphicCellActor *cellActor);
static void MysteryG3dSystem_Init(MysteryG3dSystem *g3d, HeapID heapId);
static void MysteryG3dSystem_Free(MysteryG3dSystem *g3d);
static void MysteryG3dSystem_Begin(MysteryG3dSystem *g3d);
static void MysteryG3dSystem_End(MysteryG3dSystem *g3d);

static const VecFx32 sCameraUpVector = { 0, FX32_ONE, 0 };
static const VecFx32 sCameraTarget = { 0, 0, 0 };
static const VecFx32 sCameraPosition = { 0, 0, FX32_CONST(70) };

static const BGSystemLCDConfig sLCDConfig = { GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BGMODE_0, GX_BG0_AS_2D };
static const CellActorSystemSetup sCellActorSetup = { 0, 0, 0, 192, 4, 124, 4, 124, 0, 32, 32, 32, 32, 16, 16 };

static const Light sLights[] = {
    { { 0, -FX16_ONE, 0 }, GX_RGB(16, 16, 16) },
    { { 0, FX16_ONE, 0 }, GX_RGB(16, 16, 16) },
    { { 0, -FX16_ONE, 0 }, GX_RGB(16, 16, 16) },
    { { 0, -FX16_ONE, 0 }, GX_RGB(16, 16, 16) },
};

static const CellActorSurfaceSetup sSurfaceSetups[] = {
    { 0, 0, 256, 384, 0, 0 },
    { 0, 512, 256, 192, 1, 0 },
};

static const BGSystemVRAMConfig sVRAMConfig = {
    GX_VRAM_BG_128_A, GX_VRAM_BGEXTPLTT_NONE,  GX_VRAM_SUB_BG_128_C,        GX_VRAM_SUB_BGEXTPLTT_NONE,
    GX_VRAM_OBJ_64_E, GX_VRAM_OBJEXTPLTT_NONE, GX_VRAM_SUB_OBJ_128_D,       GX_VRAM_SUB_OBJEXTPLTT_NONE,
    GX_VRAM_TEX_0_B,  GX_VRAM_TEXPLTT_01_FG,   GX_OBJVRAMMODE_CHAR_1D_128K, GX_OBJVRAMMODE_CHAR_1D_128K,
};

static const MysteryBGSetup sBGSetups[] = {
    { 0,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x0000), GX_BG_CHARBASE(0x04000), 0x8000,
        GX_BG_EXTPLTT_01, 0, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT,
      TRUE },
    { 1,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x1000), GX_BG_CHARBASE(0x0c000), 0x8000,
        GX_BG_EXTPLTT_01, 1, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT,
      TRUE },
    { 2,
      { 0, 0, 0x1000, 0, BGRES_512x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x2000), GX_BG_CHARBASE(0x10000), 0x8000,
        GX_BG_EXTPLTT_01, 2, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT,
      TRUE },
    { 3,
      { 0, 0, 0x1000, 0, BGRES_512x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x3000), GX_BG_CHARBASE(0x14000), 0x8000,
        GX_BG_EXTPLTT_01, 3, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT,
      TRUE },
    { 4,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x0000), GX_BG_CHARBASE(0x04000), 0x8000,
        GX_BG_EXTPLTT_01, 0, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT,
      TRUE },
    { 6,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x2000), GX_BG_CHARBASE(0x0c000), 0x8000,
        GX_BG_EXTPLTT_01, 2, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT,
      TRUE },
    { 7,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x3000), GX_BG_CHARBASE(0x10000), 0x8000,
        GX_BG_EXTPLTT_01, 3, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT,
      TRUE },
};

// The 3D system calls this once it is set up
static void MysteryGraphic_G3DInit(void) {
    u32 i;

    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_BG0, FALSE);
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

MysteryGraphic *MysteryGraphic_Create(u32 layout, HeapID heapId) {
    MysteryGraphic *graphic = GFL_HeapAllocate(heapId, sizeof(MysteryGraphic), FALSE, "mystery_graphic.c", 448);

    MI_CpuFill8(graphic, 0, sizeof(MysteryGraphic));
    graphic->heapId = heapId;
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
    MysteryGraphicBG_Init(&graphic->bg, heapId);
    MysteryGraphicCellActor_Init(&graphic->cellActor, &sVRAMConfig, heapId);
    graphic->vblankTask = GFL_VBlankTCBAdd(MysteryGraphic_VBlank, graphic, 0);
    return graphic;
}

void MysteryGraphic_Delete(MysteryGraphic *graphic) {
    GFL_TCBRemove(graphic->vblankTask);
    MysteryGraphicCellActor_Free(&graphic->cellActor);
    MysteryGraphicBG_Free(&graphic->bg);
    GFL_TextRndResetColorIndexLUT();
    G2_BlendNone();
    G2S_BlendNone();
    GX_SetVisibleWnd(GX_WNDMASK_NONE);
    GXS_SetVisibleWnd(GX_WNDMASK_NONE);
    MI_CpuFill8(graphic, 0, sizeof(MysteryGraphic));
    GFL_HeapFree(graphic);
}

void MysteryGraphic_Update(MysteryGraphic *graphic) {
    MysteryGraphicCellActor_Update(&graphic->cellActor);
    MysteryGraphicBG_Update(&graphic->bg);
}

void MysteryGraphic_BeginFrame3D(MysteryGraphic *graphic) {
    MysteryG3dSystem_Begin(&graphic->g3d);
}

void MysteryGraphic_EndFrame3D(MysteryGraphic *graphic) {
    MysteryG3dSystem_End(&graphic->g3d);
}

CellActorUnit *MysteryGraphic_GetCellActorUnit(MysteryGraphic *graphic) {
    return MysteryGraphicCellActor_GetUnit(&graphic->cellActor);
}

void MysteryGraphic_Start3D(MysteryGraphic *graphic) {
    BGSystemLCDConfig lcdConfig;

    GFL_BGSystemSetBGEnabled(0, FALSE);
    lcdConfig = sLCDConfig;
    lcdConfig.bg0Is3D = GX_BG0_AS_3D;
    GFL_BGSystemSetLCDConfig(&lcdConfig);
    MysteryG3dSystem_Init(&graphic->g3d, graphic->heapId);
    Particle_Init(graphic->heapId);
}

void MysteryGraphic_End3D(MysteryGraphic *graphic) {
    GFL_BGSystemSetBGEnabled(0, FALSE);
    Particle_Free();
    MysteryG3dSystem_Free(&graphic->g3d);
    GFL_BGSystemSetLCDConfig(&sLCDConfig);
}

static void MysteryGraphic_VBlank(TCB *tcb, void *data) {
    MysteryGraphic *graphic = data;

    MysteryGraphicBG_VBlank(&graphic->bg);
    MysteryGraphicCellActor_VBlank(&graphic->cellActor);
}

static void MysteryGraphicBG_Init(MysteryGraphicBG *bg, HeapID heapId) {
    u32 i;

    MI_CpuFill8(bg, 0, sizeof(MysteryGraphicBG));
    GFL_BGSystemCreate(heapId);
    BmpWindow_InitAllocator(heapId);
    GFL_BGSystemSetLCDConfig(&sLCDConfig);
    for (i = 0; i < NELEMS(sBGSetups); i++) {
        GFL_BGSystemCreateBG(sBGSetups[i].bg, &sBGSetups[i].setup, sBGSetups[i].mode);
        GFL_BGSystemClearBG(sBGSetups[i].bg);
        GFL_BGSystemSetBGEnabled(sBGSetups[i].bg, sBGSetups[i].enabled);
    }
}

static void MysteryGraphicBG_Free(MysteryGraphicBG *bg) {
    u32 i;

    for (i = 0; i < NELEMS(sBGSetups); i++) {
        GFL_BGSystemReleaseBG(sBGSetups[i].bg);
    }
    BmpWindow_FreeAllocator();
    GFL_BGSystemFree();
    MI_CpuFill8(bg, 0, sizeof(MysteryGraphicBG));
}

static void MysteryGraphicBG_Update(MysteryGraphicBG *bg) {
}

static void MysteryGraphicBG_VBlank(MysteryGraphicBG *bg) {
    GFL_BGSystemUpdate();
}

static void MysteryGraphicCellActor_Init(MysteryGraphicCellActor *cellActor, const BGSystemVRAMConfig *vramConfig,
                                         HeapID heapId) {
    MI_CpuFill8(cellActor, 0, sizeof(MysteryGraphicCellActor));
    CellActorSystem_Create(&sCellActorSetup, vramConfig, heapId);
    cellActor->unit = CellActorUnit_Create(128, 0, heapId);
    cellActor->renderer = CellActorRenderer_Create(sSurfaceSetups, NELEMS(sSurfaceSetups), heapId);
    CellActorUnit_SetRenderer(cellActor->unit, cellActor->renderer);
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_OBJ, TRUE);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_OBJ, TRUE);
}

static void MysteryGraphicCellActor_Free(MysteryGraphicCellActor *cellActor) {
    CellActorRenderer_Delete(cellActor->renderer);
    CellActorUnit_Delete(cellActor->unit);
    CellActorSystem_Delete();
    MI_CpuFill8(cellActor, 0, sizeof(MysteryGraphicCellActor));
}

static void MysteryGraphicCellActor_Update(MysteryGraphicCellActor *cellActor) {
    CellActorSystem_Draw();
}

static void MysteryGraphicCellActor_VBlank(MysteryGraphicCellActor *cellActor) {
    CellActorSystem_VBlank();
}

static CellActorUnit *MysteryGraphicCellActor_GetUnit(MysteryGraphicCellActor *cellActor) {
    return cellActor->unit;
}

static void MysteryG3dSystem_Init(MysteryG3dSystem *g3d, HeapID heapId) {
    GFL_G3DSystemCreate(FALSE, 1, 0, 1, 0, heapId, MysteryGraphic_G3DInit);
    g3d->camera =
        GFL_G3DCameraCreate(G3DCAM_PROJECTION_ORTHO, FX32_CONST(24), -FX32_CONST(24), -FX32_CONST(32), FX32_CONST(32),
                            FX32_ONE, FX32_CONST(1024), 0, &sCameraPosition, &sCameraUpVector, &sCameraTarget, heapId);
    g3d->active = TRUE;
}

static void MysteryG3dSystem_Free(MysteryG3dSystem *g3d) {
    g3d->active = FALSE;
    GFL_G3DCameraFree(g3d->camera);
    GFL_G3DSystemFree();
}

static void MysteryG3dSystem_Begin(MysteryG3dSystem *g3d) {
    if (g3d->active) {
        GFL_G3DSystemReset();
        GFL_G3DCameraFlush(g3d->camera);
        GFL_G3DSystemMtxViewFlush();
        Particle_DrawAndUpdateAll();
    }
}

static void MysteryG3dSystem_End(MysteryG3dSystem *g3d) {
    if (g3d->active) {
        GFL_G3DSystemRequestSwapBuffers();
    }
}
