// The ROM names this file zenkoku_zukan_award_graphic.c.
#include "types.h"
#include "app/pokedex/pokedex_national_pokedex_award_graphic.h"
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

// The BGs, cell actors and 3D system of the national Pokédex diploma, named after the ROM's
// "zenkoku_zukan_award_graphic.c"

typedef struct {
    u32 unk0;
} NationalPokedexAwardBG;

typedef struct {
    CellActorUnit *unit;
} NationalPokedexAwardCellActor;

typedef struct {
    G3DCamera *camera;
} NationalPokedexAwardG3dSystem;

struct NationalPokedexAwardGraphic {
    NationalPokedexAwardBG bg;
    NationalPokedexAwardCellActor cellActor;
    NationalPokedexAwardG3dSystem g3d;
    TCB *vblankTask;
};

typedef struct {
    u32 bg;
    BGSetup setup;
    u32 mode;
    u32 enabled;
} NationalPokedexAwardBGSetup;

static void NationalPokedexAwardGraphic_VBlank(TCB *tcb, void *data);
static void NationalPokedexAwardBG_Init(NationalPokedexAwardBG *bg, HeapID heapId);
static void NationalPokedexAwardBG_Free(NationalPokedexAwardBG *bg);
static void NationalPokedexAwardBG_Update(NationalPokedexAwardBG *bg);
static void NationalPokedexAwardBG_VBlank(NationalPokedexAwardBG *bg);
static void NationalPokedexAwardCellActor_Init(NationalPokedexAwardCellActor *cellActor,
                                               const BGSystemVRAMConfig *vramConfig, HeapID heapId);
static void NationalPokedexAwardCellActor_Free(NationalPokedexAwardCellActor *cellActor);
static void NationalPokedexAwardCellActor_Update(NationalPokedexAwardCellActor *cellActor);
static void NationalPokedexAwardCellActor_VBlank(NationalPokedexAwardCellActor *cellActor);
static CellActorUnit *NationalPokedexAwardCellActor_GetUnit(NationalPokedexAwardCellActor *cellActor);
static void NationalPokedexAwardG3dSystem_Init(NationalPokedexAwardG3dSystem *g3d, HeapID heapId);
static void NationalPokedexAwardG3dSystem_Free(NationalPokedexAwardG3dSystem *g3d);

static const VecFx32 sNationalPokedexAwardCameraUpVector = { 0, FX32_CONST(2.6), 0 };
static const VecFx32 sNationalPokedexAwardCameraPosition = { FX32_CONST(6.7), FX32_CONST(6.7), FX32_CONST(17.3) };
static const VecFx32 sNationalPokedexAwardCameraTarget = { 0, FX32_ONE, 0 };

static const CellActorSystemSetup sNationalPokedexAwardCellActorSetup = { 0, 0,  0,  512, 4,  124, 4, 124,
                                                                          0, 32, 32, 32,  32, 16,  16 };
static const BGSystemLCDConfig sNationalPokedexAwardLCDConfig = { GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BGMODE_0,
                                                                  GX_BG0_AS_3D };

static const Light sNationalPokedexAwardLights[] = {
    { { 0, -FX16_ONE, 0 }, GX_RGB(16, 16, 16) },
    { { 0, FX16_ONE, 0 }, GX_RGB(16, 16, 16) },
    { { 0, -FX16_ONE, 0 }, GX_RGB(16, 16, 16) },
    { { 0, -FX16_ONE, 0 }, GX_RGB(16, 16, 16) },
};

static const BGSystemVRAMConfig sNationalPokedexAwardVRAMConfig = {
    GX_VRAM_BG_128_A,  GX_VRAM_BGEXTPLTT_NONE,  GX_VRAM_SUB_BG_128_C,       GX_VRAM_SUB_BGEXTPLTT_NONE,
    GX_VRAM_OBJ_128_B, GX_VRAM_OBJEXTPLTT_NONE, GX_VRAM_SUB_OBJ_16_I,       GX_VRAM_SUB_OBJEXTPLTT_NONE,
    GX_VRAM_TEX_0_D,   GX_VRAM_TEXPLTT_0_F,     GX_OBJVRAMMODE_CHAR_1D_32K, GX_OBJVRAMMODE_CHAR_1D_32K,
};

static const NationalPokedexAwardBGSetup sNationalPokedexAwardBGSetups[2] = {
    { 1,
      { 0, 0, 0x1000, 0, BGRES_256x512, GX_BG_COLORMODE_256, GX_BG_SCRBASE(0x1000), GX_BG_CHARBASE(0x4000), 0x10000,
        GX_BG_EXTPLTT_01, 1, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT,
      TRUE },
    { 2,
      { 0, 0, 0x1000, 0, BGRES_256x512, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x2000), GX_BG_CHARBASE(0x14000), 0x8000,
        GX_BG_EXTPLTT_01, 2, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT,
      TRUE },
};

// The 3D system calls this once it is set up
static void NationalPokedexAwardGraphic_G3DInit(void) {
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
    for (i = 0; i < NELEMS(sNationalPokedexAwardLights); i++) {
        GFL_G3DSystemLightSet(i, &sNationalPokedexAwardLights[i]);
    }
    GFL_G3DSystemSetSwapBufferParams(GX_SORTMODE_AUTO, GX_BUFFERMODE_Z);
}

NationalPokedexAwardGraphic *NationalPokedexAwardGraphic_Create(u32 layout, HeapID heapId) {
    NationalPokedexAwardGraphic *graphic =
        GFL_HeapAllocate(heapId, sizeof(NationalPokedexAwardGraphic), FALSE, "zenkoku_zukan_award_graphic.c", 460);

    MI_CpuFill8(graphic, 0, sizeof(NationalPokedexAwardGraphic));
    G2_BlendNone();
    G2S_BlendNone();
    GX_SetVisibleWnd(GX_WNDMASK_NONE);
    GXS_SetVisibleWnd(GX_WNDMASK_NONE);
    GFL_BGSystemInitVRAM(GX_VRAM_NONE);
    GFL_BGSystemSetVRAMBanks(&sNationalPokedexAwardVRAMConfig);
    GFL_BGSystemSetDisplayLayout(layout);
    GFL_BGSystemEnableEngines();
    GFL_BGSystemDisableAllA();
    GFL_BGSystemDisableAllB();
    GFL_TextRndInitColorIndexLUT();
    NationalPokedexAwardBG_Init(&graphic->bg, heapId);
    NationalPokedexAwardCellActor_Init(&graphic->cellActor, &sNationalPokedexAwardVRAMConfig, heapId);
    NationalPokedexAwardG3dSystem_Init(&graphic->g3d, heapId);
    graphic->vblankTask = GFL_VBlankTCBAdd(NationalPokedexAwardGraphic_VBlank, graphic, 0);
    return graphic;
}

void NationalPokedexAwardGraphic_Free(NationalPokedexAwardGraphic *graphic) {
    GFL_TCBRemove(graphic->vblankTask);
    NationalPokedexAwardG3dSystem_Free(&graphic->g3d);
    NationalPokedexAwardCellActor_Free(&graphic->cellActor);
    NationalPokedexAwardBG_Free(&graphic->bg);
    GFL_TextRndResetColorIndexLUT();
    G2_BlendNone();
    G2S_BlendNone();
    GX_SetVisibleWnd(GX_WNDMASK_NONE);
    GXS_SetVisibleWnd(GX_WNDMASK_NONE);
    MI_CpuFill8(graphic, 0, sizeof(NationalPokedexAwardGraphic));
    GFL_HeapFree(graphic);
}

void NationalPokedexAwardGraphic_Update(NationalPokedexAwardGraphic *graphic) {
    NationalPokedexAwardCellActor_Update(&graphic->cellActor);
    NationalPokedexAwardBG_Update(&graphic->bg);
}

CellActorUnit *NationalPokedexAwardGraphic_GetCellActorUnit(NationalPokedexAwardGraphic *graphic) {
    return NationalPokedexAwardCellActor_GetUnit(&graphic->cellActor);
}

static void NationalPokedexAwardGraphic_VBlank(TCB *tcb, void *data) {
    NationalPokedexAwardGraphic *graphic = data;

    NationalPokedexAwardBG_VBlank(&graphic->bg);
    NationalPokedexAwardCellActor_VBlank(&graphic->cellActor);
}

static void NationalPokedexAwardBG_Init(NationalPokedexAwardBG *bg, HeapID heapId) {
    u32 i;

    MI_CpuFill8(bg, 0, sizeof(NationalPokedexAwardBG));
    GFL_BGSystemCreate(heapId);
    BmpWindow_InitAllocator(heapId);
    GFL_BGSystemSetLCDConfig(&sNationalPokedexAwardLCDConfig);
    for (i = 0; i < NELEMS(sNationalPokedexAwardBGSetups); i++) {
        GFL_BGSystemCreateBG(sNationalPokedexAwardBGSetups[i].bg, &sNationalPokedexAwardBGSetups[i].setup,
                             sNationalPokedexAwardBGSetups[i].mode);
        GFL_BGSystemClearBG(sNationalPokedexAwardBGSetups[i].bg);
        GFL_BGSystemSetBGEnabled(sNationalPokedexAwardBGSetups[i].bg, sNationalPokedexAwardBGSetups[i].enabled);
    }
}

static void NationalPokedexAwardBG_Free(NationalPokedexAwardBG *bg) {
    u32 i;

    for (i = 0; i < NELEMS(sNationalPokedexAwardBGSetups); i++) {
        GFL_BGSystemReleaseBG(sNationalPokedexAwardBGSetups[i].bg);
    }
    BmpWindow_FreeAllocator();
    GFL_BGSystemFree();
    MI_CpuFill8(bg, 0, sizeof(NationalPokedexAwardBG));
}

static void NationalPokedexAwardBG_Update(NationalPokedexAwardBG *bg) {
}

static void NationalPokedexAwardBG_VBlank(NationalPokedexAwardBG *bg) {
    GFL_BGSystemUpdate();
}

static void NationalPokedexAwardCellActor_Init(NationalPokedexAwardCellActor *cellActor,
                                               const BGSystemVRAMConfig *vramConfig, HeapID heapId) {
    MI_CpuFill8(cellActor, 0, sizeof(NationalPokedexAwardCellActor));
    CellActorSystem_Create(&sNationalPokedexAwardCellActorSetup, vramConfig, heapId);
    cellActor->unit = CellActorUnit_Create(128, 0, heapId);
    CellActorUnit_UseSystemRenderer(cellActor->unit);
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_OBJ, TRUE);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_OBJ, TRUE);
}

static void NationalPokedexAwardCellActor_Free(NationalPokedexAwardCellActor *cellActor) {
    CellActorUnit_Delete(cellActor->unit);
    CellActorSystem_Delete();
    MI_CpuFill8(cellActor, 0, sizeof(NationalPokedexAwardCellActor));
}

static void NationalPokedexAwardCellActor_Update(NationalPokedexAwardCellActor *cellActor) {
    CellActorSystem_Draw();
}

static void NationalPokedexAwardCellActor_VBlank(NationalPokedexAwardCellActor *cellActor) {
    CellActorSystem_VBlank();
}

static CellActorUnit *NationalPokedexAwardCellActor_GetUnit(NationalPokedexAwardCellActor *cellActor) {
    return cellActor->unit;
}

static void NationalPokedexAwardG3dSystem_Init(NationalPokedexAwardG3dSystem *g3d, HeapID heapId) {
    GFL_G3DSystemCreate(FALSE, 1, 0, 1, 0, heapId, NationalPokedexAwardGraphic_G3DInit);
    // A 40 degree field of view
    g3d->camera = GFL_G3DCameraCreate(G3DCAM_PROJECTION_PERSPECTIVE, FX_SinIdx(DEG_TO_IDX(20)),
                                      FX_CosIdx(DEG_TO_IDX(20)), FX32_CONST(4.0 / 3.0), 0, FX32_ONE, FX32_CONST(1024),
                                      0, &sNationalPokedexAwardCameraPosition, &sNationalPokedexAwardCameraUpVector,
                                      &sNationalPokedexAwardCameraTarget, heapId);
}

static void NationalPokedexAwardG3dSystem_Free(NationalPokedexAwardG3dSystem *g3d) {
    GFL_G3DCameraFree(g3d->camera);
    GFL_G3DSystemFree();
}
