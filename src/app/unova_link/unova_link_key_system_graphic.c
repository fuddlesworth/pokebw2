// The ROM names this file key_system_graphic.c.
#include "types.h"
#include "app/unova_link/unova_link.h"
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

// Unova Link's BGs, cell actors and 3D system, which it turns on for the key animations

typedef struct {
    u32 padding0;
} KeySystemGraphicBG;

typedef struct {
    CellActorUnit *unit;
    CellActorRenderer *renderer;
} KeySystemGraphicCellActor;

typedef struct {
    G3DCamera *camera;
    BOOL active;
} KeySystemG3dSystem;

struct KeySystemGraphic {
    KeySystemGraphicBG bg;
    KeySystemGraphicCellActor cellActor;
    KeySystemG3dSystem g3d;
    TCB *vblankTask;
    u16 heapId;
};

typedef struct {
    u32 bg;
    BGSetup setup;
    u32 mode;
    u32 enabled;
} KeySystemBGSetup;

static void KeySystemGraphic_G3DInit(void);
static void KeySystemGraphic_VBlank(TCB *tcb, void *data);
static void KeySystemGraphicBG_Init(KeySystemGraphicBG *bg, HeapID heapId);
static void KeySystemGraphicBG_Free(KeySystemGraphicBG *bg);
static void KeySystemGraphicBG_Update(KeySystemGraphicBG *bg);
static void KeySystemGraphicBG_VBlank(KeySystemGraphicBG *bg);
static void KeySystemGraphicCellActor_Init(KeySystemGraphicCellActor *cellActor, const BGSystemVRAMConfig *vramConfig,
                                           HeapID heapId);
static void KeySystemGraphicCellActor_Free(KeySystemGraphicCellActor *cellActor);
static void KeySystemGraphicCellActor_Update(KeySystemGraphicCellActor *cellActor);
static void KeySystemGraphicCellActor_VBlank(KeySystemGraphicCellActor *cellActor);
static CellActorUnit *KeySystemGraphicCellActor_GetUnit(KeySystemGraphicCellActor *cellActor);
static void KeySystemG3dSystem_Init(KeySystemG3dSystem *g3d, HeapID heapId);
static void KeySystemG3dSystem_Free(KeySystemG3dSystem *g3d);
static void KeySystemG3dSystem_Begin(KeySystemG3dSystem *g3d);
static void KeySystemG3dSystem_End(KeySystemG3dSystem *g3d);

static const VecFx32 sCameraTarget = { 0, 0, 0 };
static const VecFx32 sCameraUpVector = { 0, FX32_ONE, 0 };
static const VecFx32 sCameraPosition = { 0, 0, FX32_CONST(70) };

static const BGSystemLCDConfig sLCDConfig = { GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BGMODE_0, GX_BG0_AS_2D };
static const CellActorSystemSetup sCellActorSetup = { 0, 0, 0, 512, 4, 124, 4, 124, 0, 32, 32, 32, 32, 16, 16 };

static const CellActorSurfaceSetup sSurfaceSetups[] = {
    { 0, 0, 256, 192, 0, 0 },
    { 0, 0, 256, 192, 1, 0 },
};

static const Light sLights[] = {
    { { 0, -FX16_ONE, 0 }, GX_RGB(16, 16, 16) },
    { { 0, FX16_ONE, 0 }, GX_RGB(16, 16, 16) },
    { { 0, -FX16_ONE, 0 }, GX_RGB(16, 16, 16) },
    { { 0, -FX16_ONE, 0 }, GX_RGB(16, 16, 16) },
};

static const BGSystemVRAMConfig sVRAMConfig = {
    GX_VRAM_BG_128_A,  GX_VRAM_BGEXTPLTT_NONE,  GX_VRAM_SUB_BG_128_C,        GX_VRAM_SUB_BGEXTPLTT_NONE,
    GX_VRAM_OBJ_128_B, GX_VRAM_OBJEXTPLTT_NONE, GX_VRAM_SUB_OBJ_16_I,        GX_VRAM_SUB_OBJEXTPLTT_NONE,
    GX_VRAM_TEX_0_D,   GX_VRAM_TEXPLTT_0_F,     GX_OBJVRAMMODE_CHAR_1D_128K, GX_OBJVRAMMODE_CHAR_1D_128K,
};

static const KeySystemBGSetup sBGSetups[] = {
    { 0,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x0000), GX_BG_CHARBASE(0x04000), 0x8000,
        GX_BG_EXTPLTT_01, 0, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT,
      TRUE },
    { 1,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x1000), GX_BG_CHARBASE(0x0c000), 0x8000,
        GX_BG_EXTPLTT_01, 2, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT,
      TRUE },
    { 2,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x2000), GX_BG_CHARBASE(0x14000), 0x8000,
        GX_BG_EXTPLTT_01, 1, GX_BG_AREAOVER_XLU, FALSE },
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
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x2000), GX_BG_CHARBASE(0x0c000), 0x8000,
        GX_BG_EXTPLTT_01, 2, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT,
      TRUE },
    { 7,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x3000), GX_BG_CHARBASE(0x14000), 0x8000,
        GX_BG_EXTPLTT_01, 3, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT,
      TRUE },
};

// The 3D system calls this once it is set up
static void KeySystemGraphic_G3DInit(void) {
    u32 i;

    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_BG0, FALSE);
    G2_SetBG0Priority(0);
    G3X_SetShading(GX_SHADING_HIGHLIGHT);
    G3X_AntiAlias(FALSE);
    G3X_AlphaTest(FALSE, 0);
    G3X_AlphaBlend(TRUE);
    G3X_EdgeMarking(FALSE);
    G3X_SetFog(FALSE, 0, 0, 0);
    G3X_SetClearColor(GX_RGB(0, 0, 0), 0, 0x7fff, 63, FALSE);
    G3_ViewPort(0, 0, 255, 191);
    for (i = 0; i < NELEMS(sLights); i++) {
        GFL_G3DSystemLightSet(i, &sLights[i]);
    }
    GFL_G3DSystemSetSwapBufferParams(GX_SORTMODE_AUTO, GX_BUFFERMODE_Z);
}

KeySystemGraphic *KeySystemGraphic_Create(u32 layout, HeapID heapId) {
    KeySystemGraphic *graphic = GFL_HeapAllocate(heapId, sizeof(KeySystemGraphic), FALSE, "key_system_graphic.c", 468);

    MI_CpuFill8(graphic, 0, sizeof(KeySystemGraphic));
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
    KeySystemGraphicBG_Init(&graphic->bg, heapId);
    KeySystemGraphicCellActor_Init(&graphic->cellActor, &sVRAMConfig, heapId);
    graphic->vblankTask = GFL_VBlankTCBAdd(KeySystemGraphic_VBlank, graphic, 0);
    return graphic;
}

void KeySystemGraphic_Free(KeySystemGraphic *graphic) {
    GFL_TCBRemove(graphic->vblankTask);
    KeySystemGraphicCellActor_Free(&graphic->cellActor);
    KeySystemGraphicBG_Free(&graphic->bg);
    GFL_TextRndResetColorIndexLUT();
    G2_BlendNone();
    G2S_BlendNone();
    GX_SetVisibleWnd(GX_WNDMASK_NONE);
    GXS_SetVisibleWnd(GX_WNDMASK_NONE);
    MI_CpuFill8(graphic, 0, sizeof(KeySystemGraphic));
    GFL_HeapFree(graphic);
}

void KeySystemGraphic_Update(KeySystemGraphic *graphic) {
    KeySystemGraphicCellActor_Update(&graphic->cellActor);
    KeySystemGraphicBG_Update(&graphic->bg);
}

void KeySystemGraphic_Begin3D(KeySystemGraphic *graphic) {
    KeySystemG3dSystem_Begin(&graphic->g3d);
}

void KeySystemGraphic_End3D(KeySystemGraphic *graphic) {
    KeySystemG3dSystem_End(&graphic->g3d);
}

CellActorUnit *KeySystemGraphic_GetCellActorUnit(KeySystemGraphic *graphic) {
    return KeySystemGraphicCellActor_GetUnit(&graphic->cellActor);
}

void KeySystemGraphic_Set3D(KeySystemGraphic *graphic, u32 mode) {
    BGSystemLCDConfig lcdConfig;

    switch (mode) {
    case KEY_SYSTEM_GRAPHIC_3D_OFF:
        KeySystemG3dSystem_Free(&graphic->g3d);
        GFL_BGSystemSetLCDConfig(&sLCDConfig);
        break;
    case KEY_SYSTEM_GRAPHIC_3D_ON:
        lcdConfig = sLCDConfig;
        lcdConfig.bg0Is3D = GX_BG0_AS_3D;
        GFL_BGSystemSetLCDConfig(&lcdConfig);
        KeySystemG3dSystem_Init(&graphic->g3d, graphic->heapId);
        break;
    }
}

static void KeySystemGraphic_VBlank(TCB *tcb, void *data) {
    KeySystemGraphic *graphic = data;

    KeySystemGraphicBG_VBlank(&graphic->bg);
    KeySystemGraphicCellActor_VBlank(&graphic->cellActor);
}

static void KeySystemGraphicBG_Init(KeySystemGraphicBG *bg, HeapID heapId) {
    u32 i;

    MI_CpuFill8(bg, 0, sizeof(KeySystemGraphicBG));
    GFL_BGSystemCreate(heapId);
    BmpWindow_InitAllocator(heapId);
    GFL_BGSystemSetLCDConfig(&sLCDConfig);
    for (i = 0; i < NELEMS(sBGSetups); i++) {
        GFL_BGSystemCreateBG(sBGSetups[i].bg, &sBGSetups[i].setup, sBGSetups[i].mode);
        GFL_BGSystemClearBG(sBGSetups[i].bg);
        GFL_BGSystemSetBGEnabled(sBGSetups[i].bg, sBGSetups[i].enabled);
    }
}

static void KeySystemGraphicBG_Free(KeySystemGraphicBG *bg) {
    u32 i;

    for (i = 0; i < NELEMS(sBGSetups); i++) {
        GFL_BGSystemReleaseBG(sBGSetups[i].bg);
    }
    BmpWindow_FreeAllocator();
    GFL_BGSystemFree();
    MI_CpuFill8(bg, 0, sizeof(KeySystemGraphicBG));
}

static void KeySystemGraphicBG_Update(KeySystemGraphicBG *bg) {
}

static void KeySystemGraphicBG_VBlank(KeySystemGraphicBG *bg) {
    GFL_BGSystemUpdate();
}

static void KeySystemGraphicCellActor_Init(KeySystemGraphicCellActor *cellActor, const BGSystemVRAMConfig *vramConfig,
                                           HeapID heapId) {
    MI_CpuFill8(cellActor, 0, sizeof(KeySystemGraphicCellActor));
    CellActorSystem_Create(&sCellActorSetup, vramConfig, heapId);
    cellActor->unit = CellActorUnit_Create(32, 0, heapId);
    cellActor->renderer = CellActorRenderer_Create(sSurfaceSetups, NELEMS(sSurfaceSetups), heapId);
    CellActorUnit_SetRenderer(cellActor->unit, cellActor->renderer);
    CellActorRenderer_SetCulling(cellActor->renderer, TRUE);
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_OBJ, TRUE);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_OBJ, TRUE);
}

static void KeySystemGraphicCellActor_Free(KeySystemGraphicCellActor *cellActor) {
    CellActorRenderer_Delete(cellActor->renderer);
    CellActorUnit_Delete(cellActor->unit);
    CellActorSystem_Delete();
    MI_CpuFill8(cellActor, 0, sizeof(KeySystemGraphicCellActor));
}

static void KeySystemGraphicCellActor_Update(KeySystemGraphicCellActor *cellActor) {
    CellActorSystem_Draw();
}

static void KeySystemGraphicCellActor_VBlank(KeySystemGraphicCellActor *cellActor) {
    CellActorSystem_VBlank();
}

static CellActorUnit *KeySystemGraphicCellActor_GetUnit(KeySystemGraphicCellActor *cellActor) {
    return cellActor->unit;
}

static void KeySystemG3dSystem_Init(KeySystemG3dSystem *g3d, HeapID heapId) {
    MI_CpuFill8(g3d, 0, sizeof(KeySystemG3dSystem));
    GFL_G3DSystemCreate(FALSE, 1, 0, 1, 0, heapId, KeySystemGraphic_G3DInit);
    g3d->camera =
        GFL_G3DCameraCreate(G3DCAM_PROJECTION_ORTHO, FX32_CONST(24), -FX32_CONST(24), -FX32_CONST(32), FX32_CONST(32),
                            FX32_ONE, FX32_CONST(1024), 0, &sCameraPosition, &sCameraUpVector, &sCameraTarget, heapId);
    Particle_Init(heapId);
    g3d->active = TRUE;
}

static void KeySystemG3dSystem_Free(KeySystemG3dSystem *g3d) {
    Particle_Free();
    GFL_G3DCameraFree(g3d->camera);
    GFL_G3DSystemFree();
    MI_CpuFill8(g3d, 0, sizeof(KeySystemG3dSystem));
}

static void KeySystemG3dSystem_Begin(KeySystemG3dSystem *g3d) {
    if (g3d->active) {
        GFL_G3DSystemReset();
        GFL_G3DCameraFlush(g3d->camera);
        GFL_G3DSystemMtxViewFlush();
        Particle_DrawAndUpdateAll();
    }
}

static void KeySystemG3dSystem_End(KeySystemG3dSystem *g3d) {
    if (g3d->active) {
        GFL_G3DSystemRequestSwapBuffers();
    }
}
