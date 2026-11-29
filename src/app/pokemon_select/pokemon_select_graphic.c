// The ROM names this file psel_graphic.c.
#include "types.h"
#include "app/pokemon_select/pokemon_select_graphic.h"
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

// The BGs, cell actors and 3D system of the starter Pokémon choice, named after the ROM's "psel_graphic.c"

typedef struct {
    u32 unk0;
} PokemonSelectBG;

typedef struct {
    CellActorUnit *unit;
} PokemonSelectCellActor;

typedef struct {
    G3DCamera *camera;
} PokemonSelectG3dSystem;

struct PokemonSelectGraphic {
    PokemonSelectBG bg;
    PokemonSelectCellActor cellActor;
    PokemonSelectG3dSystem g3d;
    TCB *vblankTask;
};

typedef struct {
    u32 bg;
    BGSetup setup;
    u32 mode;
    u32 enabled;
} PokemonSelectBGSetup;

static void PokemonSelectGraphic_VBlank(TCB *tcb, void *data);
static void PokemonSelectBG_Init(PokemonSelectBG *bg, HeapID heapId);
static void PokemonSelectBG_Free(PokemonSelectBG *bg);
static void PokemonSelectBG_Update(PokemonSelectBG *bg);
static void PokemonSelectBG_VBlank(PokemonSelectBG *bg);
static void PokemonSelectCellActor_Init(PokemonSelectCellActor *cellActor, const BGSystemVRAMConfig *vramConfig,
                                        HeapID heapId);
static void PokemonSelectCellActor_Free(PokemonSelectCellActor *cellActor);
static void PokemonSelectCellActor_Update(PokemonSelectCellActor *cellActor);
static void PokemonSelectCellActor_VBlank(PokemonSelectCellActor *cellActor);
static CellActorUnit *PokemonSelectCellActor_GetUnit(PokemonSelectCellActor *cellActor);
static void PokemonSelectG3dSystem_Init(PokemonSelectG3dSystem *g3d, HeapID heapId);
static void PokemonSelectG3dSystem_Free(PokemonSelectG3dSystem *g3d);
static void PokemonSelectG3dSystem_Begin(PokemonSelectG3dSystem *g3d);
static void PokemonSelectG3dSystem_End(PokemonSelectG3dSystem *g3d);
static G3DCamera *PokemonSelectG3dSystem_GetCamera(PokemonSelectG3dSystem *g3d);

static const VecFx32 sPokemonSelectCameraTarget = { 0, 0, 0 };
static const VecFx32 sPokemonSelectCameraPosition = { FX32_CONST(6.7), FX32_CONST(6.7), FX32_CONST(17.3) };
static const VecFx32 sPokemonSelectCameraUpVector = { 0, FX32_CONST(2.6), 0 };

static const BGSystemLCDConfig sPokemonSelectLCDConfig = { GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BGMODE_0,
                                                           GX_BG0_AS_3D };
static const CellActorSystemSetup sPokemonSelectCellActorSetup = { 0, 0,  0,  512, 4,  124, 4, 124,
                                                                   0, 32, 32, 32,  32, 16,  16 };

static const Light sPokemonSelectLights[] = {
    { { 0, -FX16_ONE, 0 }, GX_RGB(16, 16, 16) },
    { { 0, FX16_ONE, 0 }, GX_RGB(16, 16, 16) },
    { { 0, -FX16_ONE, 0 }, GX_RGB(16, 16, 16) },
    { { 0, -FX16_ONE, 0 }, GX_RGB(16, 16, 16) },
};

static const BGSystemVRAMConfig sPokemonSelectVRAMConfig = {
    GX_VRAM_BG_64_E,   GX_VRAM_BGEXTPLTT_NONE,  GX_VRAM_SUB_BG_128_C,       GX_VRAM_SUB_BGEXTPLTT_NONE,
    GX_VRAM_OBJ_16_F,  GX_VRAM_OBJEXTPLTT_NONE, GX_VRAM_SUB_OBJ_128_D,      GX_VRAM_SUB_OBJEXTPLTT_NONE,
    GX_VRAM_TEX_01_AB, GX_VRAM_TEXPLTT_0_G,     GX_OBJVRAMMODE_CHAR_1D_32K, GX_OBJVRAMMODE_CHAR_1D_32K,
};

// BG1 and BG2 of the main screen, and all four of the sub screen
static const PokemonSelectBGSetup sPokemonSelectBGSetups[6] = {
    { 1,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x0000), GX_BG_CHARBASE(0x4000), 0x4000,
        GX_BG_EXTPLTT_01, 1, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT,
      TRUE },
    { 2,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x0800), GX_BG_CHARBASE(0x8000), 0x4000,
        GX_BG_EXTPLTT_01, 2, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT,
      TRUE },
    { 4,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_256, GX_BG_SCRBASE(0x0000), GX_BG_CHARBASE(0x4000), 0x8000,
        GX_BG_EXTPLTT_01, 0, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT,
      TRUE },
    { 5,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_256, GX_BG_SCRBASE(0x0800), GX_BG_CHARBASE(0x4000), 0x8000,
        GX_BG_EXTPLTT_01, 1, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT,
      TRUE },
    { 6,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x1000), GX_BG_CHARBASE(0xc000), 0x4000,
        GX_BG_EXTPLTT_01, 2, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT,
      TRUE },
    { 7,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x1800), GX_BG_CHARBASE(0x10000), 0x4000,
        GX_BG_EXTPLTT_01, 3, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT,
      TRUE },
};

// The 3D system calls this once it is set up
static void PokemonSelectGraphic_G3DInit(void) {
    u32 i;

    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_BG0, TRUE);
    G2_SetBG0Priority(0);
    G3X_SetShading(GX_SHADING_HIGHLIGHT);
    G3X_AntiAlias(TRUE);
    G3X_AlphaTest(FALSE, 0);
    G3X_AlphaBlend(TRUE);
    G3X_EdgeMarking(TRUE);
    G3X_SetFog(FALSE, GX_FOGBLEND_COLOR_ALPHA, GX_FOGSLOPE_0x8000, 0);
    G3X_SetClearColor(GX_RGB(0, 0, 0), 0, 0x7fff, 63, FALSE);
    G3_ViewPort(0, 0, 255, 191);
    for (i = 0; i < NELEMS(sPokemonSelectLights); i++) {
        GFL_G3DSystemLightSet(i, &sPokemonSelectLights[i]);
    }
    GFL_G3DSystemSetSwapBufferParams(GX_SORTMODE_AUTO, GX_BUFFERMODE_W);
}

PokemonSelectGraphic *PokemonSelectGraphic_Create(u32 layout, HeapID heapId) {
    PokemonSelectGraphic *graphic =
        GFL_HeapAllocate(heapId, sizeof(PokemonSelectGraphic), FALSE, "psel_graphic.c", 465);

    MI_CpuFill8(graphic, 0, sizeof(PokemonSelectGraphic));
    G2_BlendNone();
    G2S_BlendNone();
    GX_SetVisibleWnd(GX_WNDMASK_NONE);
    GXS_SetVisibleWnd(GX_WNDMASK_NONE);
    GFL_BGSystemInitVRAM(GX_VRAM_NONE);
    GFL_BGSystemSetVRAMBanks(&sPokemonSelectVRAMConfig);
    GFL_BGSystemSetDisplayLayout(layout);
    GFL_BGSystemEnableEngines();
    GFL_BGSystemDisableAllA();
    GFL_BGSystemDisableAllB();
    GFL_TextRndInitColorIndexLUT();
    PokemonSelectBG_Init(&graphic->bg, heapId);
    PokemonSelectCellActor_Init(&graphic->cellActor, &sPokemonSelectVRAMConfig, heapId);
    PokemonSelectG3dSystem_Init(&graphic->g3d, heapId);
    graphic->vblankTask = GFL_VBlankTCBAdd(PokemonSelectGraphic_VBlank, graphic, 0);
    return graphic;
}

void PokemonSelectGraphic_Free(PokemonSelectGraphic *graphic) {
    GFL_TCBRemove(graphic->vblankTask);
    PokemonSelectG3dSystem_Free(&graphic->g3d);
    PokemonSelectCellActor_Free(&graphic->cellActor);
    PokemonSelectBG_Free(&graphic->bg);
    GFL_TextRndResetColorIndexLUT();
    G2_BlendNone();
    G2S_BlendNone();
    GX_SetVisibleWnd(GX_WNDMASK_NONE);
    GXS_SetVisibleWnd(GX_WNDMASK_NONE);
    MI_CpuFill8(graphic, 0, sizeof(PokemonSelectGraphic));
    GFL_HeapFree(graphic);
}

void PokemonSelectGraphic_Update(PokemonSelectGraphic *graphic) {
    PokemonSelectCellActor_Update(&graphic->cellActor);
    PokemonSelectBG_Update(&graphic->bg);
}

void PokemonSelectGraphic_Begin3D(PokemonSelectGraphic *graphic) {
    PokemonSelectG3dSystem_Begin(&graphic->g3d);
}

void PokemonSelectGraphic_End3D(PokemonSelectGraphic *graphic) {
    PokemonSelectG3dSystem_End(&graphic->g3d);
}

CellActorUnit *PokemonSelectGraphic_GetCellActorUnit(PokemonSelectGraphic *graphic) {
    return PokemonSelectCellActor_GetUnit(&graphic->cellActor);
}

G3DCamera *PokemonSelectGraphic_GetCamera(PokemonSelectGraphic *graphic) {
    return PokemonSelectG3dSystem_GetCamera(&graphic->g3d);
}

static void PokemonSelectGraphic_VBlank(TCB *tcb, void *data) {
    PokemonSelectGraphic *graphic = data;

    PokemonSelectBG_VBlank(&graphic->bg);
    PokemonSelectCellActor_VBlank(&graphic->cellActor);
}

static void PokemonSelectBG_Init(PokemonSelectBG *bg, HeapID heapId) {
    u32 i;

    MI_CpuFill8(bg, 0, sizeof(PokemonSelectBG));
    GFL_BGSystemCreate(heapId);
    BmpWindow_InitAllocator(heapId);
    GFL_BGSystemSetLCDConfig(&sPokemonSelectLCDConfig);
    for (i = 0; i < NELEMS(sPokemonSelectBGSetups); i++) {
        GFL_BGSystemCreateBG(sPokemonSelectBGSetups[i].bg, &sPokemonSelectBGSetups[i].setup,
                             sPokemonSelectBGSetups[i].mode);
        GFL_BGSystemClearBG(sPokemonSelectBGSetups[i].bg);
        GFL_BGSystemSetBGEnabled(sPokemonSelectBGSetups[i].bg, sPokemonSelectBGSetups[i].enabled);
    }
}

static void PokemonSelectBG_Free(PokemonSelectBG *bg) {
    u32 i;

    for (i = 0; i < NELEMS(sPokemonSelectBGSetups); i++) {
        GFL_BGSystemReleaseBG(sPokemonSelectBGSetups[i].bg);
    }
    BmpWindow_FreeAllocator();
    GFL_BGSystemFree();
    MI_CpuFill8(bg, 0, sizeof(PokemonSelectBG));
}

static void PokemonSelectBG_Update(PokemonSelectBG *bg) {
}

static void PokemonSelectBG_VBlank(PokemonSelectBG *bg) {
    GFL_BGSystemUpdate();
}

static void PokemonSelectCellActor_Init(PokemonSelectCellActor *cellActor, const BGSystemVRAMConfig *vramConfig,
                                        HeapID heapId) {
    MI_CpuFill8(cellActor, 0, sizeof(PokemonSelectCellActor));
    CellActorSystem_Create(&sPokemonSelectCellActorSetup, vramConfig, heapId);
    cellActor->unit = CellActorUnit_Create(128, 0, heapId);
    CellActorUnit_UseSystemRenderer(cellActor->unit);
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_OBJ, TRUE);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_OBJ, TRUE);
}

static void PokemonSelectCellActor_Free(PokemonSelectCellActor *cellActor) {
    CellActorUnit_Delete(cellActor->unit);
    CellActorSystem_Delete();
    MI_CpuFill8(cellActor, 0, sizeof(PokemonSelectCellActor));
}

static void PokemonSelectCellActor_Update(PokemonSelectCellActor *cellActor) {
    CellActorSystem_Draw();
}

static void PokemonSelectCellActor_VBlank(PokemonSelectCellActor *cellActor) {
    CellActorSystem_VBlank();
}

static CellActorUnit *PokemonSelectCellActor_GetUnit(PokemonSelectCellActor *cellActor) {
    return cellActor->unit;
}

static void PokemonSelectG3dSystem_Init(PokemonSelectG3dSystem *g3d, HeapID heapId) {
    GFL_G3DSystemCreate(FALSE, 2, 0, 1, 0x1000, heapId, PokemonSelectGraphic_G3DInit);
    g3d->camera =
        GFL_G3DCameraCreate(G3DCAM_PROJECTION_PERSPECTIVE, FX_SinIdx(DEG_TO_IDX(85)), FX_CosIdx(DEG_TO_IDX(85)),
                            FX32_CONST(4.0 / 3.0), 0, FX32_ONE, FX32_CONST(1024), 0, &sPokemonSelectCameraPosition,
                            &sPokemonSelectCameraUpVector, &sPokemonSelectCameraTarget, heapId);
}

static void PokemonSelectG3dSystem_Free(PokemonSelectG3dSystem *g3d) {
    GFL_G3DCameraFree(g3d->camera);
    GFL_G3DSystemFree();
}

static void PokemonSelectG3dSystem_Begin(PokemonSelectG3dSystem *g3d) {
    GFL_G3DSystemReset();
    GFL_G3DCameraFlush(g3d->camera);
    GFL_G3DSystemMtxViewFlush();
}

static void PokemonSelectG3dSystem_End(PokemonSelectG3dSystem *g3d) {
    GFL_G3DSystemRequestSwapBuffers();
}

static G3DCamera *PokemonSelectG3dSystem_GetCamera(PokemonSelectG3dSystem *g3d) {
    return g3d->camera;
}
