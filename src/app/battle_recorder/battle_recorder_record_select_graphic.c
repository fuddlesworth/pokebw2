// The ROM names this file btl_rec_sel_graphic.c.
#include "types.h"
#include "app/battle_recorder/battle_recorder_record_select_graphic.h"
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

// The BGs, cell actors and 3D system of the "save this battle video?" screen, named after the ROM's
// "btl_rec_sel_graphic.c". The file starts at the 3D system's set-up callback, as its siblings of the same template do
// (psel_graphic.c, pkwd_selectscreen_graphic.c); the three functions before it use btl_rec_sel.c's work

#define BG_COUNT 3

typedef struct {
    u32 unk0;
} BattleRecordSelectBG;

typedef struct {
    CellActorUnit *unit;
} BattleRecordSelectCellActor;

typedef struct {
    G3DCamera *camera;
} BattleRecordSelectG3dSystem;

struct BattleRecordSelectGraphic {
    BattleRecordSelectBG bg;
    BattleRecordSelectCellActor cellActor;
    BattleRecordSelectG3dSystem g3d;
    TCB *vblankTask;
};

typedef struct {
    u32 bg;
    BGSetup setup;
    u32 mode;
    u32 enabled;
} BattleRecordSelectBGSetup;

static void BattleRecordSelectGraphic_VBlank(TCB *tcb, void *data);
static void BattleRecordSelectBG_Init(BattleRecordSelectBG *bg, HeapID heapId);
static void BattleRecordSelectBG_Free(BattleRecordSelectBG *bg);
static void BattleRecordSelectBG_Update(BattleRecordSelectBG *bg);
static void BattleRecordSelectBG_VBlank(BattleRecordSelectBG *bg);
static void BattleRecordSelectCellActor_Init(BattleRecordSelectCellActor *cellActor,
                                             const BGSystemVRAMConfig *vramConfig, HeapID heapId);
static void BattleRecordSelectCellActor_Free(BattleRecordSelectCellActor *cellActor);
static void BattleRecordSelectCellActor_Update(BattleRecordSelectCellActor *cellActor);
static void BattleRecordSelectCellActor_VBlank(BattleRecordSelectCellActor *cellActor);
static CellActorUnit *BattleRecordSelectCellActor_GetUnit(BattleRecordSelectCellActor *cellActor);
static void BattleRecordSelectG3dSystem_Init(BattleRecordSelectG3dSystem *g3d, HeapID heapId);
static void BattleRecordSelectG3dSystem_Free(BattleRecordSelectG3dSystem *g3d);
static void BattleRecordSelectG3dSystem_Begin(BattleRecordSelectG3dSystem *g3d);
static void BattleRecordSelectG3dSystem_End(BattleRecordSelectG3dSystem *g3d);

static const VecFx32 sBattleRecordSelectCameraTarget = { 0, FX32_ONE, 0 };
static const VecFx32 sBattleRecordSelectCameraPosition = { FX32_CONST(6.7), FX32_CONST(6.7), FX32_CONST(17.3) };
static const VecFx32 sBattleRecordSelectCameraUpVector = { 0, FX32_CONST(2.6), 0 };

static const BGSystemLCDConfig sBattleRecordSelectLCDConfig = { GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BGMODE_0,
                                                                GX_BG0_AS_3D };
static const CellActorSystemSetup sBattleRecordSelectCellActorSetup = { 0, 0,  0,  512, 4,  124, 4, 124,
                                                                        0, 32, 32, 32,  32, 16,  16 };

static const Light sBattleRecordSelectLights[] = {
    { { 0, -FX16_ONE, 0 }, GX_RGB(16, 16, 16) },
    { { 0, FX16_ONE, 0 }, GX_RGB(16, 16, 16) },
    { { 0, -FX16_ONE, 0 }, GX_RGB(16, 16, 16) },
    { { 0, -FX16_ONE, 0 }, GX_RGB(16, 16, 16) },
};

static const BGSystemVRAMConfig sBattleRecordSelectVRAMConfig = {
    GX_VRAM_BG_128_A,  GX_VRAM_BGEXTPLTT_NONE,  GX_VRAM_SUB_BG_128_C,        GX_VRAM_SUB_BGEXTPLTT_NONE,
    GX_VRAM_OBJ_128_B, GX_VRAM_OBJEXTPLTT_NONE, GX_VRAM_SUB_OBJ_16_I,        GX_VRAM_SUB_OBJEXTPLTT_NONE,
    GX_VRAM_TEX_0_D,   GX_VRAM_TEXPLTT_0_F,     GX_OBJVRAMMODE_CHAR_1D_128K, GX_OBJVRAMMODE_CHAR_1D_32K,
};

// BG1 to BG3 of the main screen
static const BattleRecordSelectBGSetup sBattleRecordSelectBGSetups[BG_COUNT] = {
    { 1,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x1000), GX_BG_CHARBASE(0x8000), 0x8000,
        GX_BG_EXTPLTT_01, 1, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT,
      TRUE },
    { 2,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x2000), GX_BG_CHARBASE(0x10000), 0x8000,
        GX_BG_EXTPLTT_01, 2, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT,
      TRUE },
    { 3,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x3000), GX_BG_CHARBASE(0x14000), 0x8000,
        GX_BG_EXTPLTT_01, 3, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT,
      TRUE },
};

// The 3D system calls this once it is set up
static void BattleRecordSelectGraphic_G3DInit(void) {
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
    for (i = 0; i < NELEMS(sBattleRecordSelectLights); i++) {
        GFL_G3DSystemLightSet(i, &sBattleRecordSelectLights[i]);
    }
    GFL_G3DSystemSetSwapBufferParams(GX_SORTMODE_AUTO, GX_BUFFERMODE_Z);
}

BattleRecordSelectGraphic *BattleRecordSelectGraphic_Create(u32 layout, HeapID heapId) {
    BattleRecordSelectGraphic *graphic =
        GFL_HeapAllocate(heapId, sizeof(BattleRecordSelectGraphic), FALSE, "btl_rec_sel_graphic.c", 458);

    MI_CpuFill8(graphic, 0, sizeof(BattleRecordSelectGraphic));
    G2_BlendNone();
    G2S_BlendNone();
    GX_SetVisibleWnd(GX_WNDMASK_NONE);
    GXS_SetVisibleWnd(GX_WNDMASK_NONE);
    GFL_BGSystemInitVRAM(GX_VRAM_NONE);
    GFL_BGSystemSetVRAMBanks(&sBattleRecordSelectVRAMConfig);
    GFL_BGSystemSetDisplayLayout(layout);
    GFL_BGSystemEnableEngines();
    GFL_BGSystemDisableAllA();
    GFL_BGSystemDisableAllB();
    GFL_TextRndInitColorIndexLUT();
    BattleRecordSelectBG_Init(&graphic->bg, heapId);
    BattleRecordSelectCellActor_Init(&graphic->cellActor, &sBattleRecordSelectVRAMConfig, heapId);
    BattleRecordSelectG3dSystem_Init(&graphic->g3d, heapId);
    graphic->vblankTask = GFL_VBlankTCBAdd(BattleRecordSelectGraphic_VBlank, graphic, 0);
    return graphic;
}

void BattleRecordSelectGraphic_Free(BattleRecordSelectGraphic *graphic) {
    GFL_TCBRemove(graphic->vblankTask);
    BattleRecordSelectG3dSystem_Free(&graphic->g3d);
    BattleRecordSelectCellActor_Free(&graphic->cellActor);
    BattleRecordSelectBG_Free(&graphic->bg);
    GFL_TextRndResetColorIndexLUT();
    G2_BlendNone();
    G2S_BlendNone();
    GX_SetVisibleWnd(GX_WNDMASK_NONE);
    GXS_SetVisibleWnd(GX_WNDMASK_NONE);
    MI_CpuFill8(graphic, 0, sizeof(BattleRecordSelectGraphic));
    GFL_HeapFree(graphic);
}

void BattleRecordSelectGraphic_Update(BattleRecordSelectGraphic *graphic) {
    BattleRecordSelectCellActor_Update(&graphic->cellActor);
    BattleRecordSelectBG_Update(&graphic->bg);
}

void BattleRecordSelectGraphic_Begin3D(BattleRecordSelectGraphic *graphic) {
    BattleRecordSelectG3dSystem_Begin(&graphic->g3d);
}

void BattleRecordSelectGraphic_End3D(BattleRecordSelectGraphic *graphic) {
    BattleRecordSelectG3dSystem_End(&graphic->g3d);
}

CellActorUnit *BattleRecordSelectGraphic_GetCellActorUnit(BattleRecordSelectGraphic *graphic) {
    return BattleRecordSelectCellActor_GetUnit(&graphic->cellActor);
}

static void BattleRecordSelectGraphic_VBlank(TCB *tcb, void *data) {
    BattleRecordSelectGraphic *graphic = data;

    BattleRecordSelectBG_VBlank(&graphic->bg);
    BattleRecordSelectCellActor_VBlank(&graphic->cellActor);
}

static void BattleRecordSelectBG_Init(BattleRecordSelectBG *bg, HeapID heapId) {
    u32 i;

    MI_CpuFill8(bg, 0, sizeof(BattleRecordSelectBG));
    GFL_BGSystemCreate(heapId);
    BmpWindow_InitAllocator(heapId);
    GFL_BGSystemSetLCDConfig(&sBattleRecordSelectLCDConfig);
    for (i = 0; i < NELEMS(sBattleRecordSelectBGSetups); i++) {
        GFL_BGSystemCreateBG(sBattleRecordSelectBGSetups[i].bg, &sBattleRecordSelectBGSetups[i].setup,
                             sBattleRecordSelectBGSetups[i].mode);
        GFL_BGSystemClearBG(sBattleRecordSelectBGSetups[i].bg);
        GFL_BGSystemSetBGEnabled(sBattleRecordSelectBGSetups[i].bg, sBattleRecordSelectBGSetups[i].enabled);
    }
}

static void BattleRecordSelectBG_Free(BattleRecordSelectBG *bg) {
    u32 i;

    for (i = 0; i < NELEMS(sBattleRecordSelectBGSetups); i++) {
        GFL_BGSystemReleaseBG(sBattleRecordSelectBGSetups[i].bg);
    }
    BmpWindow_FreeAllocator();
    GFL_BGSystemFree();
    MI_CpuFill8(bg, 0, sizeof(BattleRecordSelectBG));
}

static void BattleRecordSelectBG_Update(BattleRecordSelectBG *bg) {
}

static void BattleRecordSelectBG_VBlank(BattleRecordSelectBG *bg) {
    GFL_BGSystemUpdate();
}

static void BattleRecordSelectCellActor_Init(BattleRecordSelectCellActor *cellActor,
                                             const BGSystemVRAMConfig *vramConfig, HeapID heapId) {
    MI_CpuFill8(cellActor, 0, sizeof(BattleRecordSelectCellActor));
    CellActorSystem_Create(&sBattleRecordSelectCellActorSetup, vramConfig, heapId);
    cellActor->unit = CellActorUnit_Create(128, 0, heapId);
    CellActorUnit_UseSystemRenderer(cellActor->unit);
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_OBJ, TRUE);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_OBJ, TRUE);
}

static void BattleRecordSelectCellActor_Free(BattleRecordSelectCellActor *cellActor) {
    CellActorUnit_Delete(cellActor->unit);
    CellActorSystem_Delete();
    MI_CpuFill8(cellActor, 0, sizeof(BattleRecordSelectCellActor));
}

static void BattleRecordSelectCellActor_Update(BattleRecordSelectCellActor *cellActor) {
    CellActorSystem_Draw();
}

static void BattleRecordSelectCellActor_VBlank(BattleRecordSelectCellActor *cellActor) {
    CellActorSystem_VBlank();
}

static CellActorUnit *BattleRecordSelectCellActor_GetUnit(BattleRecordSelectCellActor *cellActor) {
    return cellActor->unit;
}

static void BattleRecordSelectG3dSystem_Init(BattleRecordSelectG3dSystem *g3d, HeapID heapId) {
    GFL_G3DSystemCreate(FALSE, 1, 0, 1, 0, heapId, BattleRecordSelectGraphic_G3DInit);
    g3d->camera =
        GFL_G3DCameraCreate(G3DCAM_PROJECTION_PERSPECTIVE, FX_SinIdx(DEG_TO_IDX(20)), FX_CosIdx(DEG_TO_IDX(20)),
                            FX32_CONST(4.0 / 3.0), 0, FX32_ONE, FX32_CONST(1024), 0, &sBattleRecordSelectCameraPosition,
                            &sBattleRecordSelectCameraUpVector, &sBattleRecordSelectCameraTarget, heapId);
}

static void BattleRecordSelectG3dSystem_Free(BattleRecordSelectG3dSystem *g3d) {
    GFL_G3DCameraFree(g3d->camera);
    GFL_G3DSystemFree();
}

static void BattleRecordSelectG3dSystem_Begin(BattleRecordSelectG3dSystem *g3d) {
    GFL_G3DSystemReset();
    GFL_G3DCameraFlush(g3d->camera);
    GFL_G3DSystemMtxViewFlush();
}

static void BattleRecordSelectG3dSystem_End(BattleRecordSelectG3dSystem *g3d) {
    GFL_G3DSystemRequestSwapBuffers();
}
