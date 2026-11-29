// The ROM names this file comm_btl_demo_graphic.c.
#include "types.h"
#include "demo/comm_battle/comm_battle_graphic.h"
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

// The BGs, cell actors and 3D system of the link battle's introduction and result screen, named after the ROM's
// "comm_btl_demo_graphic.c". The file starts at the 3D system's set-up callback, as its siblings of the same template
// do (btl_rec_sel_graphic.c, psel_graphic.c)

#define BG_COUNT 6

typedef struct {
    u32 unk0;
} CommBattleDemoBG;

typedef struct {
    CellActorUnit *unit;
} CommBattleDemoCellActor;

typedef struct {
    G3DCamera *camera;
} CommBattleDemoG3dSystem;

struct CommBattleDemoGraphic {
    CommBattleDemoBG bg;
    CommBattleDemoCellActor cellActor;
    CommBattleDemoG3dSystem g3d;
    TCB *vblankTask;
};

typedef struct {
    u32 bg;
    BGSetup setup;
    u32 mode;
    u32 enabled;
} CommBattleDemoBGSetup;

static void CommBattleDemoGraphic_VBlank(TCB *tcb, void *data);
static void CommBattleDemoBG_Init(CommBattleDemoBG *bg, HeapID heapId);
static void CommBattleDemoBG_Free(CommBattleDemoBG *bg);
static void CommBattleDemoBG_Update(CommBattleDemoBG *bg);
static void CommBattleDemoBG_VBlank(CommBattleDemoBG *bg);
static void CommBattleDemoCellActor_Init(CommBattleDemoCellActor *cellActor, const BGSystemVRAMConfig *vramConfig,
                                         HeapID heapId);
static void CommBattleDemoCellActor_Free(CommBattleDemoCellActor *cellActor);
static void CommBattleDemoCellActor_Update(CommBattleDemoCellActor *cellActor);
static void CommBattleDemoCellActor_VBlank(CommBattleDemoCellActor *cellActor);
static CellActorUnit *CommBattleDemoCellActor_GetUnit(CommBattleDemoCellActor *cellActor);
static void CommBattleDemoG3dSystem_Init(CommBattleDemoG3dSystem *g3d, HeapID heapId);
static void CommBattleDemoG3dSystem_Free(CommBattleDemoG3dSystem *g3d);
static void CommBattleDemoG3dSystem_Begin(CommBattleDemoG3dSystem *g3d);
static void CommBattleDemoG3dSystem_End(CommBattleDemoG3dSystem *g3d);

static const VecFx32 sCommBattleDemoCameraTarget = { 0, 0, 0 };
static const VecFx32 sCommBattleDemoCameraPosition = { 0, 0, FX32_CONST(128) };

// clang-format off
static const BGSystemVRAMConfig sCommBattleDemoVRAMConfig = {
    GX_VRAM_BG_128_A, GX_VRAM_BGEXTPLTT_NONE,  GX_VRAM_SUB_BG_128_C,       GX_VRAM_SUB_BGEXTPLTT_NONE,
    GX_VRAM_OBJ_64_E, GX_VRAM_OBJEXTPLTT_NONE, GX_VRAM_SUB_OBJ_16_I,       GX_VRAM_SUB_OBJEXTPLTT_NONE,
    GX_VRAM_TEX_01_BD, GX_VRAM_TEXPLTT_0_F,    GX_OBJVRAMMODE_CHAR_1D_64K, GX_OBJVRAMMODE_CHAR_1D_64K,
};

// clang-format on

// BG1 to BG3 of the main screen and BG0 to BG2 of the sub screen
static const CommBattleDemoBGSetup sCommBattleDemoBGSetups[BG_COUNT] = {
    { 1,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x1000), GX_BG_CHARBASE(0x8000), 0x8000,
        GX_BG_EXTPLTT_01, 0, GX_BG_AREAOVER_XLU, FALSE },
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
    { 4,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x0000), GX_BG_CHARBASE(0x4000), 0x8000,
        GX_BG_EXTPLTT_01, 0, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT,
      TRUE },
    { 5,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x1000), GX_BG_CHARBASE(0x8000), 0x8000,
        GX_BG_EXTPLTT_01, 1, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT,
      TRUE },
    { 6,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x2000), GX_BG_CHARBASE(0x10000), 0x8000,
        GX_BG_EXTPLTT_01, 2, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT,
      TRUE },
};

static const BGSystemLCDConfig sCommBattleDemoLCDConfig = { GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BGMODE_0,
                                                            GX_BG0_AS_3D };
static const CellActorSystemSetup sCommBattleDemoCellActorSetup = { 0, 0,  0,  512, 4,  124, 4, 124,
                                                                    0, 32, 32, 32,  32, 16,  16 };

static const Light sCommBattleDemoLights[] = {
    { { 0, -FX16_ONE, 0 }, GX_RGB(16, 16, 16) },
    { { 0, FX16_ONE, 0 }, GX_RGB(16, 16, 16) },
    { { 0, -FX16_ONE, 0 }, GX_RGB(16, 16, 16) },
    { { 0, -FX16_ONE, 0 }, GX_RGB(16, 16, 16) },
};

// The 3D system calls this once it is set up
static void CommBattleDemoGraphic_G3DInit(void) {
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
    for (i = 0; i < NELEMS(sCommBattleDemoLights); i++) {
        GFL_G3DSystemLightSet(i, &sCommBattleDemoLights[i]);
    }
    GFL_G3DSystemSetSwapBufferParams(GX_SORTMODE_MANUAL, GX_BUFFERMODE_Z);
}

CommBattleDemoGraphic *CommBattleDemoGraphic_Create(u32 layout, HeapID heapId) {
    CommBattleDemoGraphic *graphic =
        GFL_HeapAllocate(heapId, sizeof(CommBattleDemoGraphic), FALSE, "comm_btl_demo_graphic.c", 436);

    MI_CpuFill8(graphic, 0, sizeof(CommBattleDemoGraphic));
    G2_BlendNone();
    G2S_BlendNone();
    GX_SetVisibleWnd(GX_WNDMASK_NONE);
    GXS_SetVisibleWnd(GX_WNDMASK_NONE);
    GFL_BGSystemInitVRAM(GX_VRAM_NONE);
    GFL_BGSystemSetVRAMBanks(&sCommBattleDemoVRAMConfig);
    GFL_BGSystemSetDisplayLayout(layout);
    GFL_BGSystemEnableEngines();
    GFL_BGSystemDisableAllA();
    GFL_BGSystemDisableAllB();
    GFL_TextRndInitColorIndexLUT();
    CommBattleDemoBG_Init(&graphic->bg, heapId);
    CommBattleDemoCellActor_Init(&graphic->cellActor, &sCommBattleDemoVRAMConfig, heapId);
    CommBattleDemoG3dSystem_Init(&graphic->g3d, heapId);
    graphic->vblankTask = GFL_VBlankTCBAdd(CommBattleDemoGraphic_VBlank, graphic, 0);
    return graphic;
}

void CommBattleDemoGraphic_Free(CommBattleDemoGraphic *graphic) {
    GFL_TCBRemove(graphic->vblankTask);
    CommBattleDemoG3dSystem_Free(&graphic->g3d);
    CommBattleDemoCellActor_Free(&graphic->cellActor);
    CommBattleDemoBG_Free(&graphic->bg);
    GFL_TextRndResetColorIndexLUT();
    G2_BlendNone();
    G2S_BlendNone();
    GX_SetVisibleWnd(GX_WNDMASK_NONE);
    GXS_SetVisibleWnd(GX_WNDMASK_NONE);
    MI_CpuFill8(graphic, 0, sizeof(CommBattleDemoGraphic));
    GFL_HeapFree(graphic);
}

void CommBattleDemoGraphic_Update(CommBattleDemoGraphic *graphic) {
    CommBattleDemoCellActor_Update(&graphic->cellActor);
    CommBattleDemoBG_Update(&graphic->bg);
}

void CommBattleDemoGraphic_Begin3D(CommBattleDemoGraphic *graphic) {
    CommBattleDemoG3dSystem_Begin(&graphic->g3d);
}

void CommBattleDemoGraphic_End3D(CommBattleDemoGraphic *graphic) {
    CommBattleDemoG3dSystem_End(&graphic->g3d);
}

CellActorUnit *CommBattleDemoGraphic_GetCellActorUnit(CommBattleDemoGraphic *graphic) {
    return CommBattleDemoCellActor_GetUnit(&graphic->cellActor);
}

static void CommBattleDemoGraphic_VBlank(TCB *tcb, void *data) {
    CommBattleDemoGraphic *graphic = data;

    CommBattleDemoBG_VBlank(&graphic->bg);
    CommBattleDemoCellActor_VBlank(&graphic->cellActor);
}

static void CommBattleDemoBG_Init(CommBattleDemoBG *bg, HeapID heapId) {
    u32 i;

    MI_CpuFill8(bg, 0, sizeof(CommBattleDemoBG));
    GFL_BGSystemCreate(heapId);
    BmpWindow_InitAllocator(heapId);
    GFL_BGSystemSetLCDConfig(&sCommBattleDemoLCDConfig);
    for (i = 0; i < NELEMS(sCommBattleDemoBGSetups); i++) {
        GFL_BGSystemCreateBG(sCommBattleDemoBGSetups[i].bg, &sCommBattleDemoBGSetups[i].setup,
                             sCommBattleDemoBGSetups[i].mode);
        GFL_BGSystemClearBG(sCommBattleDemoBGSetups[i].bg);
        GFL_BGSystemSetBGEnabled(sCommBattleDemoBGSetups[i].bg, sCommBattleDemoBGSetups[i].enabled);
    }
}

static void CommBattleDemoBG_Free(CommBattleDemoBG *bg) {
    u32 i;

    for (i = 0; i < NELEMS(sCommBattleDemoBGSetups); i++) {
        GFL_BGSystemReleaseBG(sCommBattleDemoBGSetups[i].bg);
    }
    BmpWindow_FreeAllocator();
    GFL_BGSystemFree();
    MI_CpuFill8(bg, 0, sizeof(CommBattleDemoBG));
}

static void CommBattleDemoBG_Update(CommBattleDemoBG *bg) {
}

static void CommBattleDemoBG_VBlank(CommBattleDemoBG *bg) {
    GFL_BGSystemUpdate();
}

static void CommBattleDemoCellActor_Init(CommBattleDemoCellActor *cellActor, const BGSystemVRAMConfig *vramConfig,
                                         HeapID heapId) {
    MI_CpuFill8(cellActor, 0, sizeof(CommBattleDemoCellActor));
    CellActorSystem_Create(&sCommBattleDemoCellActorSetup, vramConfig, heapId);
    cellActor->unit = CellActorUnit_Create(128, 0, heapId);
    CellActorUnit_UseSystemRenderer(cellActor->unit);
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_OBJ, TRUE);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_OBJ, TRUE);
}

static void CommBattleDemoCellActor_Free(CommBattleDemoCellActor *cellActor) {
    CellActorUnit_Delete(cellActor->unit);
    CellActorSystem_Delete();
    MI_CpuFill8(cellActor, 0, sizeof(CommBattleDemoCellActor));
}

static void CommBattleDemoCellActor_Update(CommBattleDemoCellActor *cellActor) {
    CellActorSystem_Draw();
}

static void CommBattleDemoCellActor_VBlank(CommBattleDemoCellActor *cellActor) {
    CellActorSystem_VBlank();
}

static CellActorUnit *CommBattleDemoCellActor_GetUnit(CommBattleDemoCellActor *cellActor) {
    return cellActor->unit;
}

static void CommBattleDemoG3dSystem_Init(CommBattleDemoG3dSystem *g3d, HeapID heapId) {
    GFL_G3DSystemCreate(FALSE, 1, 0, 1, 0, heapId, CommBattleDemoGraphic_G3DInit);
    {
        VecFx32 upVector = { 0, FX32_ONE, 0 };

        g3d->camera =
            GFL_G3DCameraCreate(G3DCAM_PROJECTION_PERSPECTIVE, FX_SinIdx(DEG_TO_IDX(20)), FX_CosIdx(DEG_TO_IDX(20)),
                                FX32_CONST(4.0 / 3.0), 0, FX32_ONE, FX32_CONST(1024), 0, &sCommBattleDemoCameraPosition,
                                &upVector, &sCommBattleDemoCameraTarget, heapId);
    }
}

static void CommBattleDemoG3dSystem_Free(CommBattleDemoG3dSystem *g3d) {
    GFL_G3DCameraFree(g3d->camera);
    GFL_G3DSystemFree();
}

static void CommBattleDemoG3dSystem_Begin(CommBattleDemoG3dSystem *g3d) {
    GFL_G3DSystemReset();
    GFL_G3DCameraFlush(g3d->camera);
    GFL_G3DSystemMtxViewFlush();
}

static void CommBattleDemoG3dSystem_End(CommBattleDemoG3dSystem *g3d) {
    GFL_G3DSystemRequestSwapBuffers();
}
