// The ROM names this file townmap_grh.c.
#include "types.h"
#include "app/town_map/town_map.h"
#include "constants/arc.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "gfl/heap/heap.h"
#include "gfl/task/task_tcb.h"
#include "nitro/gx.h"
#include "system/ui/ui_gf_font.h"

// The BGs and cell actors of the town map. It starts at TownMapGraphic_Create, as its sibling graphic files start at
// theirs and as the first use of its name shows; the empty VBlank task before it is townmap.c's, which adds it with
// its own work

// The resources of the map's actors
enum { TOWNMAP_RESOURCE_CHARS, TOWNMAP_RESOURCE_CELL_ANIMS, TOWNMAP_RESOURCE_PLTT, TOWNMAP_RESOURCE_COUNT };

typedef struct {
    u32 unk0;
} TownMapBG;

typedef struct {
    CellActorUnit *units[TOWNMAP_UNIT_COUNT];
    CellActor *actors[TOWNMAP_ACTOR_COUNT];
    u32 unk14;
    u32 res[TOWNMAP_RESOURCE_COUNT];
} TownMapCellActor;

struct TownMapGraphic {
    TownMapBG bg;
    TownMapCellActor cellActor;
    TCB *vblankTask;
};

typedef struct {
    u32 bg;
    BGSetup setup;
    u32 mode;
} TownMapBGSetup;

static void TownMapGraphic_InitDisplay(void);
static void TownMapGraphic_VBlank(TCB *tcb, void *data);
static void TownMapBG_Init(TownMapBG *bg, HeapID heapId);
static void TownMapBG_Free(TownMapBG *bg);
static void TownMapBG_VBlank(TownMapBG *bg);
static void TownMapCellActor_Init(TownMapCellActor *cellActor, const BGSystemVRAMConfig *vramConfig, HeapID heapId);
static void TownMapCellActor_Free(TownMapCellActor *cellActor);
static void TownMapCellActor_Update(TownMapCellActor *cellActor);
static void TownMapCellActor_VBlank(TownMapCellActor *cellActor);
static CellActor *TownMapCellActor_GetActor(TownMapCellActor *cellActor, u32 index);
static CellActorUnit *TownMapCellActor_GetUnit(TownMapCellActor *cellActor, u32 index);
static u32 TownMapCellActor_GetResource(TownMapCellActor *cellActor, u32 index);

static const BGSystemLCDConfig sTownMapLCDConfig = { GX_DISPMODE_GRAPHICS, GX_BGMODE_5, GX_BGMODE_0, GX_BG0_AS_2D };

// clang-format off
static const BGSystemVRAMConfig sTownMapVRAMConfig = {
    GX_VRAM_A | GX_VRAM_D, GX_VRAM_E,               GX_VRAM_SUB_BG_128_C,        GX_VRAM_SUB_BGEXTPLTT_NONE,
    GX_VRAM_OBJ_128_B,     GX_VRAM_OBJEXTPLTT_NONE, GX_VRAM_SUB_OBJ_16_I,        GX_VRAM_SUB_OBJEXTPLTT_NONE,
    GX_VRAM_TEX_NONE,      GX_VRAM_TEXPLTT_NONE,    GX_OBJVRAMMODE_CHAR_1D_128K, GX_OBJVRAMMODE_CHAR_1D_128K,
};

// clang-format on

// In the order of TOWNMAP_BG_*
static const TownMapBGSetup sTownMapBGSetups[TOWNMAP_BG_COUNT] = {
    { 0,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x0000), GX_BG_CHARBASE(0x4000), 0x8000,
        GX_BG_EXTPLTT_01, 1, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT },
    { 1,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x0800), GX_BG_CHARBASE(0x8000), 0x8000,
        GX_BG_EXTPLTT_01, 0, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT },
    { 2,
      { 0, 0, 0x1000, 0, BGRES_256x256, GX_BG_COLORMODE_256, GX_BG_SCRBASE(0x1000), GX_BG_CHARBASE(0xc000), 0x8000,
        GX_BG_EXTPLTT_01, 2, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_EXTENDED },
    { 3,
      { 0, 0, 0x1000, 0, BGRES_256x256, GX_BG_COLORMODE_256, GX_BG_SCRBASE(0x2000), GX_BG_CHARBASE(0x18000), 0x8000,
        GX_BG_EXTPLTT_01, 3, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_EXTENDED },
    { 6,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x1000), GX_BG_CHARBASE(0x10000), 0x8000,
        GX_BG_EXTPLTT_01, 0, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT },
    { 4,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x0000), GX_BG_CHARBASE(0x4000), 0x8000,
        GX_BG_EXTPLTT_01, 0, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT },
    { 5,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x0800), GX_BG_CHARBASE(0xc000), 0x8000,
        GX_BG_EXTPLTT_01, 1, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT },
};

TownMapGraphic *TownMapGraphic_Create(HeapID heapId) {
    TownMapGraphic *graphic = GFL_HeapAllocate(heapId, sizeof(TownMapGraphic), FALSE, "townmap_grh.c", 236);

    MI_CpuFill8(graphic, 0, sizeof(TownMapGraphic));
    TownMapGraphic_InitDisplay();
    TownMapBG_Init(&graphic->bg, heapId);
    TownMapCellActor_Init(&graphic->cellActor, &sTownMapVRAMConfig, heapId);
    graphic->vblankTask = GFL_VBlankTCBAdd(TownMapGraphic_VBlank, graphic, 1);
    return graphic;
}

void TownMapGraphic_Free(TownMapGraphic *graphic) {
    GFL_TCBRemove(graphic->vblankTask);
    TownMapCellActor_Free(&graphic->cellActor);
    TownMapBG_Free(&graphic->bg);
    GFL_HeapFree(graphic);
}

void TownMapGraphic_Update(TownMapGraphic *graphic) {
    TownMapCellActor_Update(&graphic->cellActor);
}

u8 TownMapGraphic_GetBG(TownMapGraphic *graphic, u32 index) {
    return sTownMapBGSetups[index].bg;
}

CellActorUnit *TownMapGraphic_GetUnit(TownMapGraphic *graphic, u32 index) {
    return TownMapCellActor_GetUnit(&graphic->cellActor, index);
}

CellActor *TownMapGraphic_GetActor(TownMapGraphic *graphic, u32 index) {
    return TownMapCellActor_GetActor(&graphic->cellActor, index);
}

void TownMapGraphic_GetResource(TownMapGraphic *graphic, u32 *chars, u32 *cellAnims, u32 *pltt) {
    *chars = TownMapCellActor_GetResource(&graphic->cellActor, TOWNMAP_RESOURCE_CHARS);
    *cellAnims = TownMapCellActor_GetResource(&graphic->cellActor, TOWNMAP_RESOURCE_CELL_ANIMS);
    *pltt = TownMapCellActor_GetResource(&graphic->cellActor, TOWNMAP_RESOURCE_PLTT);
}

static void TownMapGraphic_InitDisplay(void) {
    G2_BlendNone();
    G2S_BlendNone();
    GX_SetVisibleWnd(GX_WNDMASK_NONE);
    GXS_SetVisibleWnd(GX_WNDMASK_NONE);
    GFL_BGSystemInitVRAM(GX_VRAM_NONE);
    GFL_BGSystemSetVRAMBanks(&sTownMapVRAMConfig);
    GFL_BGSystemSetDisplayLayout(0);
    GFL_BGSystemEnableEngines();
    GFL_BGSystemDisableAllA();
    GFL_TextRndInitColorIndexLUT();
}

static void TownMapGraphic_VBlank(TCB *tcb, void *data) {
    TownMapGraphic *graphic = data;

    TownMapCellActor_VBlank(&graphic->cellActor);
    TownMapBG_VBlank(&graphic->bg);
}

static void TownMapBG_Init(TownMapBG *bg, HeapID heapId) {
    int i;
    ArcTool *arc;

    MI_CpuFill8(bg, 0, sizeof(TownMapBG));
    GFL_BGSystemCreate(heapId);
    BmpWindow_InitAllocator(heapId);
    GFL_BGSystemSetLCDConfig(&sTownMapLCDConfig);
    for (i = 0; i < TOWNMAP_BG_COUNT; i++) {
        GFL_BGSystemCreateBG(sTownMapBGSetups[i].bg, &sTownMapBGSetups[i].setup, sTownMapBGSetups[i].mode);
        GFL_BGSystemSetBGEnabled(sTownMapBGSetups[i].bg, TRUE);
    }
    arc = GFL_ArcSystemCreateFileHandle(ARCID_TOWNMAP_GRA, heapId);
    // The map's 256-color palettes, in the slots of BG3 and BG2
    GFL_G2DIOLoadArcNCLRDefault(arc, 0, 2, 0x6000, 0x2000, heapId);
    GFL_G2DIOLoadArcNCLRDefault(arc, 0, 2, 0x4000, 0x2000, heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, 5, 2, 0, 0x10000, FALSE, heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, 7, 3, 0, 0x10000, FALSE, heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 17, 2, 0, 0x800, FALSE, heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 16, 3, 0, 0x800, FALSE, heapId);
    // The upper screen's background
    GFL_G2DIOLoadArcNCLRDefault(arc, 1, 4, 0, 0, heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, 6, 5, 0, 0, FALSE, heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 15, 5, 0, 0, FALSE, heapId);
    // The font's palette, as palette 14 of both screens
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, 0, 14 * 0x20, 0x20, heapId);
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, 4, 14 * 0x20, 0x20, heapId);
    GFL_BGSystemFillChar(1, 0, 1, 0);
    GFL_ArcToolFree(arc);
}

static void TownMapBG_Free(TownMapBG *bg) {
    int i;

    GFL_BGSystemFreeFilledChar(1, 1, 0);
    for (i = 0; i < TOWNMAP_BG_COUNT; i++) {
        GFL_BGSystemClearBG(sTownMapBGSetups[i].bg);
        GFL_BGSystemReleaseBG(sTownMapBGSetups[i].bg);
    }
    BmpWindow_FreeAllocator();
    GFL_BGSystemFree();
    MI_CpuFill8(bg, 0, sizeof(TownMapBG));
}

static void TownMapBG_VBlank(TownMapBG *bg) {
    GFL_BGSystemUpdate();
}

static void TownMapCellActor_Init(TownMapCellActor *cellActor, const BGSystemVRAMConfig *vramConfig, HeapID heapId) {
    int i;
    ArcTool *arc;

    MI_CpuFill8(cellActor, 0, sizeof(TownMapCellActor));
    {
        CellActorSystemSetup setup = { 0, 0, 0, 512, 4, 124, 4, 124, 0, 32, 32, 32, 32, 16, 16 };

        CellActorSystem_Create(&setup, vramConfig, heapId);
    }
    cellActor->units[TOWNMAP_UNIT_MAIN] = CellActorUnit_Create(128, 0, heapId);
    CellActorUnit_UseSystemRenderer(cellActor->units[TOWNMAP_UNIT_MAIN]);
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_OBJ, TRUE);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_OBJ, TRUE);
    arc = GFL_ArcSystemCreateFileHandle(ARCID_TOWNMAP_GRA, heapId);
    cellActor->res[TOWNMAP_RESOURCE_PLTT] = CellActorSystem_LoadPltt(arc, 2, CELL_ACTOR_VRAM_MAIN, 0, heapId);
    cellActor->res[TOWNMAP_RESOURCE_CHARS] = CellActorSystem_LoadChars(arc, 8, FALSE, CELL_ACTOR_VRAM_MAIN, heapId);
    cellActor->res[TOWNMAP_RESOURCE_CELL_ANIMS] = CellActorSystem_LoadCellAnims(arc, 12, 19, heapId);
    GFL_ArcToolFree(arc);
    {
        CellActorSetup setup;

        MI_CpuFill8(&setup, 0, sizeof(CellActorSetup));
        for (i = 0; i < TOWNMAP_ACTOR_COUNT; i++) {
            cellActor->actors[i] = CellActor_Create(
                cellActor->units[TOWNMAP_UNIT_MAIN], cellActor->res[TOWNMAP_RESOURCE_CHARS],
                cellActor->res[TOWNMAP_RESOURCE_PLTT], cellActor->res[TOWNMAP_RESOURCE_CELL_ANIMS], &setup, 1, heapId);
        }
    }
    CellActor_SetSequence(cellActor->actors[TOWNMAP_ACTOR_NAME_PLATE], 0);
    CellActor_SetSequence(cellActor->actors[TOWNMAP_ACTOR_CURSOR], 4);
    CellActor_SetSequence(cellActor->actors[TOWNMAP_ACTOR_RING], 5);
    CellActor_SetSequence(cellActor->actors[TOWNMAP_ACTOR_PLAYER], 6);
    for (i = 0; i < TOWNMAP_ACTOR_COUNT; i++) {
        CellActor_SetVisible(cellActor->actors[i], FALSE);
    }
}

static void TownMapCellActor_Free(TownMapCellActor *cellActor) {
    int i;

    for (i = 0; i < TOWNMAP_ACTOR_COUNT; i++) {
        if (cellActor->actors[i] != NULL) {
            CellActor_Delete(cellActor->actors[i]);
        }
    }
    CellActorSystem_FreeCellAnims(cellActor->res[TOWNMAP_RESOURCE_CELL_ANIMS]);
    CellActorSystem_FreeChars(cellActor->res[TOWNMAP_RESOURCE_CHARS]);
    CellActorSystem_FreePltt(cellActor->res[TOWNMAP_RESOURCE_PLTT]);
    if (cellActor->units[TOWNMAP_UNIT_MAIN] != NULL) {
        CellActorUnit_Delete(cellActor->units[TOWNMAP_UNIT_MAIN]);
    }
    CellActorSystem_Delete();
    MI_CpuFill8(cellActor, 0, sizeof(TownMapCellActor));
}

static void TownMapCellActor_Update(TownMapCellActor *cellActor) {
    CellActorSystem_Draw();
}

static void TownMapCellActor_VBlank(TownMapCellActor *cellActor) {
    CellActorSystem_VBlank();
}

static CellActor *TownMapCellActor_GetActor(TownMapCellActor *cellActor, u32 index) {
    return cellActor->actors[index];
}

static CellActorUnit *TownMapCellActor_GetUnit(TownMapCellActor *cellActor, u32 index) {
    return cellActor->units[index];
}

static u32 TownMapCellActor_GetResource(TownMapCellActor *cellActor, u32 index) {
    return cellActor->res[index];
}
