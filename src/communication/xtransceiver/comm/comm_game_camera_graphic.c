// The ROM names this file ctvt_game_cam_graphic.c.
#include "communication/xtransceiver/comm/comm_game_camera_graphic.h"
#include "types.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_graphics.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "gfl/heap/heap.h"
#include "nitro/gx.h"
#include "system/ui/ui_gf_font.h"

// The BGs and cell actors of the camera game's screens: all eight BGs, created at once

#define BG_COUNT 8

typedef struct {
    u32 unk0;
} XtransceiverCommGameCameraBG;

typedef struct {
    CellActorUnit *unit;
} XtransceiverCommGameCameraCellActor;

struct XtransceiverCommGameCameraGraphic {
    XtransceiverCommGameCameraBG bg;
    XtransceiverCommGameCameraCellActor cellActor;
    u32 unk8;
};

typedef struct {
    u32 bg;
    BGSetup setup;
    u32 mode;
    u32 enabled;
} XtransceiverCommGameCameraBGSetup;

static void XtransceiverCommGameCameraBG_Init(XtransceiverCommGameCameraBG *bg, HeapID heapId);
static void XtransceiverCommGameCameraBG_Free(XtransceiverCommGameCameraBG *bg);
static void XtransceiverCommGameCameraCellActor_Init(XtransceiverCommGameCameraCellActor *cellActor,
                                                     const BGSystemVRAMConfig *vramConfig, HeapID heapId);
static void XtransceiverCommGameCameraCellActor_Free(XtransceiverCommGameCameraCellActor *cellActor);
static CellActorUnit *XtransceiverCommGameCameraCellActor_GetUnit(XtransceiverCommGameCameraCellActor *cellActor);

static const BGSystemLCDConfig sXtransceiverCommGameCameraLCDConfig = { GX_DISPMODE_GRAPHICS, GX_BGMODE_3, GX_BGMODE_3,
                                                                        GX_BG0_AS_2D };
static const CellActorSystemSetup sXtransceiverCommGameCameraCellActorSetup = { 0, 0,  0,  512, 4,  124, 4, 124,
                                                                                0, 32, 32, 32,  32, 16,  16 };

static const BGSystemVRAMConfig sXtransceiverCommGameCameraVRAMConfig = {
    GX_VRAM_BG_256_AB, GX_VRAM_BGEXTPLTT_NONE,  GX_VRAM_SUB_BG_128_C,        GX_VRAM_SUB_BGEXTPLTT_NONE,
    GX_VRAM_OBJ_64_E,  GX_VRAM_OBJEXTPLTT_NONE, GX_VRAM_SUB_OBJ_128_D,       GX_VRAM_SUB_OBJEXTPLTT_NONE,
    GX_VRAM_TEX_NONE,  GX_VRAM_TEXPLTT_NONE,    GX_OBJVRAMMODE_CHAR_1D_128K, GX_OBJVRAMMODE_CHAR_1D_128K,
};

static const XtransceiverCommGameCameraBGSetup sXtransceiverCommGameCameraBGSetups[BG_COUNT] = {
    { 0,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x0800), GX_BG_CHARBASE(0x04000), 0x8000,
        GX_BG_EXTPLTT_01, 3, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT,
      TRUE },
    { 1,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x1000), GX_BG_CHARBASE(0x0c000), 0x8000,
        GX_BG_EXTPLTT_01, 0, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT,
      TRUE },
    { 2,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x1800), GX_BG_CHARBASE(0x10000), 0x8000,
        GX_BG_EXTPLTT_01, 0, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT,
      FALSE },
    { 3,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x2000), GX_BG_CHARBASE(0x00000), 0x8000,
        GX_BG_EXTPLTT_01, 2, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_AFFINE,
      TRUE },
    { 4,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x0000), GX_BG_CHARBASE(0x18000), 0x8000,
        GX_BG_EXTPLTT_01, 3, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT,
      FALSE },
    { 5,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x1000), GX_BG_CHARBASE(0x08000), 0x8000,
        GX_BG_EXTPLTT_01, 0, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT,
      FALSE },
    { 6,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x1800), GX_BG_CHARBASE(0x0c000), 0x8000,
        GX_BG_EXTPLTT_01, 0, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT,
      FALSE },
    { 7,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x0800), GX_BG_CHARBASE(0x00000), 0x8000,
        GX_BG_EXTPLTT_01, 1, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_AFFINE,
      TRUE },
};

XtransceiverCommGameCameraGraphic *XtransceiverCommGameCameraGraphic_Create(u32 layout, HeapID heapId) {
    XtransceiverCommGameCameraGraphic *graphic =
        GFL_HeapAllocate(heapId, sizeof(XtransceiverCommGameCameraGraphic), FALSE, "ctvt_game_cam_graphic.c", 436);

    MI_CpuFill8(graphic, 0, sizeof(XtransceiverCommGameCameraGraphic));
    GX_SetVisibleWnd(GX_WNDMASK_NONE);
    GXS_SetVisibleWnd(GX_WNDMASK_NONE);
    GFL_BGSystemInitVRAM(GX_VRAM_NONE);
    GFL_BGSystemSetVRAMBanks(&sXtransceiverCommGameCameraVRAMConfig);
    GFL_BGSystemSetDisplayLayout(layout);
    GFL_BGSystemEnableEngines();
    GFL_BGSystemDisableAllA();
    GFL_BGSystemDisableAllB();
    GFL_TextRndInitColorIndexLUT();
    XtransceiverCommGameCameraBG_Init(&graphic->bg, heapId);
    XtransceiverCommGameCameraCellActor_Init(&graphic->cellActor, &sXtransceiverCommGameCameraVRAMConfig, heapId);
    return graphic;
}

void XtransceiverCommGameCameraGraphic_Free(XtransceiverCommGameCameraGraphic *graphic) {
    XtransceiverCommGameCameraCellActor_Free(&graphic->cellActor);
    XtransceiverCommGameCameraBG_Free(&graphic->bg);
    GFL_TextRndResetColorIndexLUT();
    G2_BlendNone();
    G2S_BlendNone();
    GX_SetVisibleWnd(GX_WNDMASK_NONE);
    GXS_SetVisibleWnd(GX_WNDMASK_NONE);
    MI_CpuFill8(graphic, 0, sizeof(XtransceiverCommGameCameraGraphic));
    GFL_HeapFree(graphic);
}

CellActorUnit *XtransceiverCommGameCameraGraphic_GetCellActorUnit(XtransceiverCommGameCameraGraphic *graphic) {
    return XtransceiverCommGameCameraCellActor_GetUnit(&graphic->cellActor);
}

static void XtransceiverCommGameCameraBG_Init(XtransceiverCommGameCameraBG *bg, HeapID heapId) {
    u32 i;

    MI_CpuFill8(bg, 0, sizeof(XtransceiverCommGameCameraBG));
    GFL_BGSystemCreate(heapId);
    BmpWindow_InitAllocator(heapId);
    GFL_BGSystemSetLCDConfig(&sXtransceiverCommGameCameraLCDConfig);
    for (i = 0; i < NELEMS(sXtransceiverCommGameCameraBGSetups); i++) {
        GFL_BGSystemCreateBG(sXtransceiverCommGameCameraBGSetups[i].bg, &sXtransceiverCommGameCameraBGSetups[i].setup,
                             sXtransceiverCommGameCameraBGSetups[i].mode);
        GFL_BGSystemClearBG(sXtransceiverCommGameCameraBGSetups[i].bg);
        GFL_BGSystemSetBGEnabled(sXtransceiverCommGameCameraBGSetups[i].bg,
                                 sXtransceiverCommGameCameraBGSetups[i].enabled);
    }
}

static void XtransceiverCommGameCameraBG_Free(XtransceiverCommGameCameraBG *bg) {
    u32 i;

    for (i = 0; i < NELEMS(sXtransceiverCommGameCameraBGSetups); i++) {
        GFL_BGSystemReleaseBG(sXtransceiverCommGameCameraBGSetups[i].bg);
    }
    BmpWindow_FreeAllocator();
    GFL_BGSystemFree();
    MI_CpuFill8(bg, 0, sizeof(XtransceiverCommGameCameraBG));
}

static void XtransceiverCommGameCameraCellActor_Init(XtransceiverCommGameCameraCellActor *cellActor,
                                                     const BGSystemVRAMConfig *vramConfig, HeapID heapId) {
    MI_CpuFill8(cellActor, 0, sizeof(XtransceiverCommGameCameraCellActor));
    CellActorSystem_Create(&sXtransceiverCommGameCameraCellActorSetup, vramConfig, heapId);
    cellActor->unit = CellActorUnit_Create(16, 0, heapId);
    CellActorUnit_UseSystemRenderer(cellActor->unit);
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_OBJ, TRUE);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_OBJ, TRUE);
}

static void XtransceiverCommGameCameraCellActor_Free(XtransceiverCommGameCameraCellActor *cellActor) {
    CellActorUnit_Delete(cellActor->unit);
    CellActorSystem_Delete();
    MI_CpuFill8(cellActor, 0, sizeof(XtransceiverCommGameCameraCellActor));
}

static CellActorUnit *XtransceiverCommGameCameraCellActor_GetUnit(XtransceiverCommGameCameraCellActor *cellActor) {
    return cellActor->unit;
}
