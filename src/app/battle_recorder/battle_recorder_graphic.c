// The ROM names this file br_graphic.c.
// The Battle Recorder's graphics system: the BG system and its seven BGs, the cell actor system and the VBlank task
// that transfers both. The name is the ROM's string, from GFL_HeapAllocate's asserts

#include "types.h"
#include "app/battle_recorder/battle_recorder_graphic.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "gfl/heap/heap.h"
#include "gfl/task/task_tcb.h"
#include "nitro/gx.h"
#include "system/ui/ui_gf_font.h"

#define BATTLE_RECORDER_GRAPHIC_BG_NUMBER 7

// A BG the Battle Recorder sets up
typedef struct {
    u32 frame;
    BGSetup setup;
    u32 mode;
    BOOL isVisible;
} BattleRecorderGraphicBGData;

typedef struct {
    u32 dummy;
} BattleRecorderGraphicBG;

typedef struct {
    CellActorUnit *unit;
} BattleRecorderGraphicOBJ;

struct BattleRecorderGraphic {
    BattleRecorderGraphicBG bg;
    BattleRecorderGraphicOBJ obj;
    // The slot of a 3D system in the other apps' graphics works; unused here
    u32 unused8;
    TCB *vblankTask;
};

static void BattleRecorderGraphic_VBlankTask(TCB *tcb, void *p_work_adrs);
static void BattleRecorderGraphic_BG_Init(BattleRecorderGraphicBG *p_work, HeapID heapId);
static void BattleRecorderGraphic_BG_Exit(BattleRecorderGraphicBG *p_work);
static void BattleRecorderGraphic_BG_Main(BattleRecorderGraphicBG *p_work);
static void BattleRecorderGraphic_BG_VBlank(BattleRecorderGraphicBG *p_work);
static void BattleRecorderGraphic_OBJ_Init(BattleRecorderGraphicOBJ *p_work, const BGSystemVRAMConfig *cp_vram,
                                           HeapID heapId);
static void BattleRecorderGraphic_OBJ_Exit(BattleRecorderGraphicOBJ *p_work);
static void BattleRecorderGraphic_OBJ_Main(BattleRecorderGraphicOBJ *p_work);
static void BattleRecorderGraphic_OBJ_VBlank(BattleRecorderGraphicOBJ *p_work);
static CellActorUnit *BattleRecorderGraphic_OBJ_GetClunit(const BattleRecorderGraphicOBJ *p_work);

static const BGSystemLCDConfig sc_bgsys_header = { GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BGMODE_0, GX_BG0_AS_2D };
const BGSystemLCDConfig BATTLE_RECORDER_GRAPHIC_LCD_CONFIG_3D = { GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BGMODE_0,
                                                                  GX_BG0_AS_3D };

static const CellActorSystemSetup sc_clsys_init = {
    0, 0, 0, 512, 4, 124, 4, 124, 0, 64, 32, 64, 64, 16, 16,
};

// The VRAM banks of the Battle Recorder, and of its musical photos, which use 3D
static const BGSystemVRAMConfig sc_vram_bank = {
    GX_VRAM_BG_128_A,  GX_VRAM_BGEXTPLTT_NONE,  GX_VRAM_SUB_BG_128_C,       GX_VRAM_SUB_BGEXTPLTT_NONE,
    GX_VRAM_OBJ_128_B, GX_VRAM_OBJEXTPLTT_NONE, GX_VRAM_SUB_OBJ_128_D,      GX_VRAM_SUB_OBJEXTPLTT_NONE,
    GX_VRAM_TEX_NONE,  GX_VRAM_TEXPLTT_NONE,    GX_OBJVRAMMODE_CHAR_1D_32K, GX_OBJVRAMMODE_CHAR_1D_32K,
};
static const BGSystemVRAMConfig sc_vram_bank_musical = {
    GX_VRAM_BG_128_D,  GX_VRAM_BGEXTPLTT_NONE,  GX_VRAM_SUB_BG_128_C,       GX_VRAM_SUB_BGEXTPLTT_NONE,
    GX_VRAM_OBJ_32_FG, GX_VRAM_OBJEXTPLTT_NONE, GX_VRAM_SUB_OBJ_16_I,       GX_VRAM_SUB_OBJEXTPLTT_NONE,
    GX_VRAM_TEX_01_AB, GX_VRAM_TEXPLTT_0123_E,  GX_OBJVRAMMODE_CHAR_1D_32K, GX_OBJVRAMMODE_CHAR_1D_32K,
};

// The BGs: the main engine's four and the sub engine's first three
static const BattleRecorderGraphicBGData sc_bgcnt_data[BATTLE_RECORDER_GRAPHIC_BG_NUMBER] = {
    { 0,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x0000), GX_BG_CHARBASE(0x04000), 0x8000,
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
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x3000), GX_BG_CHARBASE(0x14000), 0x8000,
        GX_BG_EXTPLTT_01, 3, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT,
      TRUE },
    { 4,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x0000), GX_BG_CHARBASE(0x04000), 0x8000,
        GX_BG_EXTPLTT_01, 0, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT,
      TRUE },
    { 5,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x1000), GX_BG_CHARBASE(0x08000), 0x8000,
        GX_BG_EXTPLTT_01, 1, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT,
      TRUE },
    { 6,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x2000), GX_BG_CHARBASE(0x10000), 0x8000,
        GX_BG_EXTPLTT_01, 2, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT,
      TRUE },
};

BattleRecorderGraphic *BattleRecorderGraphic_Init(u32 type, u32 displayLayout, HeapID heapId) {
    BattleRecorderGraphic *p_work = GFL_HeapAllocate(heapId, sizeof(BattleRecorderGraphic), FALSE, "br_graphic.c", 469);
    const BGSystemVRAMConfig *cp_vram;

    MI_CpuFill8(p_work, 0, sizeof(BattleRecorderGraphic));
    switch (type) {
    case BATTLE_RECORDER_GRAPHIC_TYPE_NORMAL:
        cp_vram = &sc_vram_bank;
        break;
    case BATTLE_RECORDER_GRAPHIC_TYPE_MUSICAL:
        cp_vram = &sc_vram_bank_musical;
        break;
    }

    G2_BlendNone();
    G2S_BlendNone();
    GX_SetVisibleWnd(GX_WNDMASK_NONE);
    GXS_SetVisibleWnd(GX_WNDMASK_NONE);
    GFL_BGSystemInitVRAM(0);
    GFL_BGSystemSetVRAMBanks(cp_vram);
    GFL_BGSystemSetDisplayLayout(displayLayout);
    GFL_BGSystemEnableEngines();
    GFL_BGSystemDisableAllA();
    GFL_BGSystemDisableAllB();
    GFL_TextRndInitColorIndexLUT();

    BattleRecorderGraphic_BG_Init(&p_work->bg, heapId);
    BattleRecorderGraphic_OBJ_Init(&p_work->obj, cp_vram, heapId);
    p_work->vblankTask = GFL_VBlankTCBAdd(BattleRecorderGraphic_VBlankTask, p_work, 0);
    return p_work;
}

void BattleRecorderGraphic_Exit(BattleRecorderGraphic *p_work) {
    GFL_TCBRemove(p_work->vblankTask);
    BattleRecorderGraphic_OBJ_Exit(&p_work->obj);
    BattleRecorderGraphic_BG_Exit(&p_work->bg);
    GFL_TextRndResetColorIndexLUT();
    G2_BlendNone();
    G2S_BlendNone();
    GX_SetVisibleWnd(GX_WNDMASK_NONE);
    GXS_SetVisibleWnd(GX_WNDMASK_NONE);
    MI_CpuFill8(p_work, 0, sizeof(BattleRecorderGraphic));
    GFL_HeapFree(p_work);
}

void BattleRecorderGraphic_Main(BattleRecorderGraphic *p_work) {
    BattleRecorderGraphic_OBJ_Main(&p_work->obj);
    BattleRecorderGraphic_BG_Main(&p_work->bg);
}

CellActorUnit *BattleRecorderGraphic_GetClunit(const BattleRecorderGraphic *p_work) {
    return BattleRecorderGraphic_OBJ_GetClunit(&p_work->obj);
}

static void BattleRecorderGraphic_VBlankTask(TCB *tcb, void *p_work_adrs) {
    BattleRecorderGraphic *p_work = p_work_adrs;

    BattleRecorderGraphic_BG_VBlank(&p_work->bg);
    BattleRecorderGraphic_OBJ_VBlank(&p_work->obj);
}

static void BattleRecorderGraphic_BG_Init(BattleRecorderGraphicBG *p_work, HeapID heapId) {
    u32 i;

    MI_CpuFill8(p_work, 0, sizeof(BattleRecorderGraphicBG));
    GFL_BGSystemCreate(heapId);
    BmpWindow_InitAllocator(heapId);
    GFL_BGSystemSetLCDConfig(&sc_bgsys_header);
    for (i = 0; i < BATTLE_RECORDER_GRAPHIC_BG_NUMBER; i++) {
        GFL_BGSystemCreateBG(sc_bgcnt_data[i].frame, &sc_bgcnt_data[i].setup, sc_bgcnt_data[i].mode);
        GFL_BGSystemClearBG(sc_bgcnt_data[i].frame);
        GFL_BGSystemSetBGEnabled(sc_bgcnt_data[i].frame, sc_bgcnt_data[i].isVisible);
    }
}

static void BattleRecorderGraphic_BG_Exit(BattleRecorderGraphicBG *p_work) {
    u32 i;

    for (i = 0; i < BATTLE_RECORDER_GRAPHIC_BG_NUMBER; i++) {
        GFL_BGSystemReleaseBG(sc_bgcnt_data[i].frame);
    }
    BmpWindow_FreeAllocator();
    GFL_BGSystemFree();
    MI_CpuFill8(p_work, 0, sizeof(BattleRecorderGraphicBG));
}

static void BattleRecorderGraphic_BG_Main(BattleRecorderGraphicBG *p_work) {
}

static void BattleRecorderGraphic_BG_VBlank(BattleRecorderGraphicBG *p_work) {
    GFL_BGSystemUpdate();
}

static void BattleRecorderGraphic_OBJ_Init(BattleRecorderGraphicOBJ *p_work, const BGSystemVRAMConfig *cp_vram,
                                           HeapID heapId) {
    MI_CpuFill8(p_work, 0, sizeof(BattleRecorderGraphicOBJ));
    CellActorSystem_Create(&sc_clsys_init, cp_vram, heapId);
    p_work->unit = CellActorUnit_Create(128, 0, heapId);
    CellActorUnit_UseSystemRenderer(p_work->unit);
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_OBJ, TRUE);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_OBJ, TRUE);
}

static void BattleRecorderGraphic_OBJ_Exit(BattleRecorderGraphicOBJ *p_work) {
    CellActorUnit_Delete(p_work->unit);
    CellActorSystem_Delete();
    MI_CpuFill8(p_work, 0, sizeof(BattleRecorderGraphicOBJ));
}

static void BattleRecorderGraphic_OBJ_Main(BattleRecorderGraphicOBJ *p_work) {
    CellActorSystem_Draw();
}

static void BattleRecorderGraphic_OBJ_VBlank(BattleRecorderGraphicOBJ *p_work) {
    CellActorSystem_VBlank();
}

static CellActorUnit *BattleRecorderGraphic_OBJ_GetClunit(const BattleRecorderGraphicOBJ *p_work) {
    return p_work->unit;
}

// Releases the main engine's BGs and makes BG0 3D, for the musical photos
void BattleRecorderGraphic_StartMain3D(BattleRecorderGraphic *p_work, HeapID heapId) {
    u32 i;

    for (i = 0; i < BATTLE_RECORDER_GRAPHIC_BG_NUMBER; i++) {
        if (sc_bgcnt_data[i].frame < BGSYS_BG_SUB) {
            GFL_BGSystemReleaseBG(sc_bgcnt_data[i].frame);
        }
    }
    GX_SetGraphicsMode(GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BG0_AS_3D);
}

void BattleRecorderGraphic_EndMain3D(BattleRecorderGraphic *p_work, HeapID heapId) {
    u32 i;

    G2_BlendNone();
    GX_SetVisibleWnd(GX_WNDMASK_NONE);
    GX_SetGraphicsMode(GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BG0_AS_2D);
    for (i = 0; i < BATTLE_RECORDER_GRAPHIC_BG_NUMBER; i++) {
        if (sc_bgcnt_data[i].frame < BGSYS_BG_SUB) {
            GFL_BGSystemCreateBG(sc_bgcnt_data[i].frame, &sc_bgcnt_data[i].setup, sc_bgcnt_data[i].mode);
            GFL_BGSystemClearBG(sc_bgcnt_data[i].frame);
        }
        GFL_BGSystemSetBGEnabled(sc_bgcnt_data[i].frame, sc_bgcnt_data[i].isVisible);
    }
}
