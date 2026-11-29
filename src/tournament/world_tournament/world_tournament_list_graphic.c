// The ROM names this file wbt_list_graphic.c.
#include "types.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_graphics.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "gfl/heap/heap.h"
#include "gfl/task/task_tcb.h"
#include "nitro/gx.h"
#include "system/ui/ui_gf_font.h"
#include "tournament/world_tournament/world_tournament_list_graphic.h"

// The BGs and cell actors of the Pokémon World Tournament's list of Trainers, named after the ROM's
// "wbt_list_graphic.c"

#define BG_COUNT 7

typedef struct {
    u32 unk0;
} WorldTournamentListBG;

typedef struct {
    CellActorUnit *unit;
} WorldTournamentListCellActor;

struct WorldTournamentListGraphic {
    WorldTournamentListBG bg;
    WorldTournamentListCellActor cellActor;
    u32 unk8;
    TCB *vblankTask;
};

typedef struct {
    u32 bg;
    BGSetup setup;
    u32 mode;
    u32 enabled;
} WorldTournamentListBGSetup;

static void WorldTournamentListGraphic_VBlank(TCB *tcb, void *data);
static void WorldTournamentListBG_Init(WorldTournamentListBG *bg, HeapID heapId);
static void WorldTournamentListBG_Free(WorldTournamentListBG *bg);
static void WorldTournamentListBG_Update(WorldTournamentListBG *bg);
static void WorldTournamentListBG_VBlank(WorldTournamentListBG *bg);
static void WorldTournamentListCellActor_Init(WorldTournamentListCellActor *cellActor,
                                              const BGSystemVRAMConfig *vramConfig, HeapID heapId);
static void WorldTournamentListCellActor_Free(WorldTournamentListCellActor *cellActor);
static void WorldTournamentListCellActor_Update(WorldTournamentListCellActor *cellActor);
static void WorldTournamentListCellActor_VBlank(WorldTournamentListCellActor *cellActor);
static CellActorUnit *WorldTournamentListCellActor_GetUnit(WorldTournamentListCellActor *cellActor);

static const BGSystemLCDConfig sWorldTournamentListLCDConfig = { GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BGMODE_0,
                                                                 GX_BG0_AS_2D };
static const CellActorSystemSetup sWorldTournamentListCellActorSetup = { 0, 0,  0,  512, 4,  124, 4, 124,
                                                                         0, 32, 32, 32,  32, 16,  16 };

// clang-format off
static const BGSystemVRAMConfig sWorldTournamentListVRAMConfig = {
    GX_VRAM_BG_128_A,  GX_VRAM_BGEXTPLTT_NONE,  GX_VRAM_SUB_BG_128_C,        GX_VRAM_SUB_BGEXTPLTT_NONE,
    GX_VRAM_OBJ_128_B, GX_VRAM_OBJEXTPLTT_NONE, GX_VRAM_SUB_OBJ_128_D,       GX_VRAM_SUB_OBJEXTPLTT_NONE,
    GX_VRAM_TEX_NONE,  GX_VRAM_TEXPLTT_NONE,    GX_OBJVRAMMODE_CHAR_1D_32K,  GX_OBJVRAMMODE_CHAR_1D_32K,
};

// clang-format on

static const WorldTournamentListBGSetup sWorldTournamentListBGSetups[BG_COUNT] = {
    { 0,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x0000), GX_BG_CHARBASE(0x4000), 0x8000,
        GX_BG_EXTPLTT_01, 0, GX_BG_AREAOVER_XLU, 0 },
      BGMODE_TEXT,
      TRUE },
    { 1,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x1000), GX_BG_CHARBASE(0x8000), 0x8000,
        GX_BG_EXTPLTT_01, 1, GX_BG_AREAOVER_XLU, 0 },
      BGMODE_TEXT,
      TRUE },
    { 2,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x2000), GX_BG_CHARBASE(0x14000), 0x8000,
        GX_BG_EXTPLTT_01, 2, GX_BG_AREAOVER_XLU, 0 },
      BGMODE_TEXT,
      TRUE },
    { 3,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x3000), GX_BG_CHARBASE(0x14000), 0x8000,
        GX_BG_EXTPLTT_01, 3, GX_BG_AREAOVER_XLU, 0 },
      BGMODE_TEXT,
      TRUE },
    { 4,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x0000), GX_BG_CHARBASE(0x4000), 0x8000,
        GX_BG_EXTPLTT_01, 0, GX_BG_AREAOVER_XLU, 0 },
      BGMODE_TEXT,
      TRUE },
    { 5,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x1000), GX_BG_CHARBASE(0x10000), 0x8000,
        GX_BG_EXTPLTT_01, 1, GX_BG_AREAOVER_XLU, 0 },
      BGMODE_TEXT,
      TRUE },
    { 6,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x2000), GX_BG_CHARBASE(0x10000), 0x8000,
        GX_BG_EXTPLTT_01, 2, GX_BG_AREAOVER_XLU, 0 },
      BGMODE_TEXT,
      TRUE }
};

WorldTournamentListGraphic *WorldTournamentListGraphic_Create(u32 layout, HeapID heapId) {
    WorldTournamentListGraphic *graphic =
        GFL_HeapAllocate(heapId, sizeof(WorldTournamentListGraphic), FALSE, "wbt_list_graphic.c", 455);

    MI_CpuFill8(graphic, 0, sizeof(WorldTournamentListGraphic));
    G2_BlendNone();
    G2S_BlendNone();
    GX_SetVisibleWnd(GX_WNDMASK_NONE);
    GXS_SetVisibleWnd(GX_WNDMASK_NONE);
    GFL_BGSystemInitVRAM(GX_VRAM_NONE);
    GFL_BGSystemSetVRAMBanks(&sWorldTournamentListVRAMConfig);
    GFL_BGSystemSetDisplayLayout(layout);
    GFL_BGSystemEnableEngines();
    GFL_BGSystemDisableAllA();
    GFL_BGSystemDisableAllB();
    GFL_TextRndInitColorIndexLUT();
    WorldTournamentListBG_Init(&graphic->bg, heapId);
    WorldTournamentListCellActor_Init(&graphic->cellActor, &sWorldTournamentListVRAMConfig, heapId);
    graphic->vblankTask = GFL_VBlankTCBAdd(WorldTournamentListGraphic_VBlank, graphic, 0);
    return graphic;
}

void WorldTournamentListGraphic_Free(WorldTournamentListGraphic *graphic) {
    GFL_TCBRemove(graphic->vblankTask);
    WorldTournamentListCellActor_Free(&graphic->cellActor);
    WorldTournamentListBG_Free(&graphic->bg);
    GFL_TextRndResetColorIndexLUT();
    G2_BlendNone();
    G2S_BlendNone();
    GX_SetVisibleWnd(GX_WNDMASK_NONE);
    GXS_SetVisibleWnd(GX_WNDMASK_NONE);
    MI_CpuFill8(graphic, 0, sizeof(WorldTournamentListGraphic));
    GFL_HeapFree(graphic);
}

void WorldTournamentListGraphic_Update(WorldTournamentListGraphic *graphic) {
    WorldTournamentListCellActor_Update(&graphic->cellActor);
    WorldTournamentListBG_Update(&graphic->bg);
}

void WorldTournamentListGraphic_Begin3D(WorldTournamentListGraphic *graphic) {
}

void WorldTournamentListGraphic_End3D(WorldTournamentListGraphic *graphic) {
}

CellActorUnit *WorldTournamentListGraphic_GetCellActorUnit(WorldTournamentListGraphic *graphic) {
    return WorldTournamentListCellActor_GetUnit(&graphic->cellActor);
}

static void WorldTournamentListGraphic_VBlank(TCB *tcb, void *data) {
    WorldTournamentListGraphic *graphic = data;

    WorldTournamentListBG_VBlank(&graphic->bg);
    WorldTournamentListCellActor_VBlank(&graphic->cellActor);
}

static void WorldTournamentListBG_Init(WorldTournamentListBG *bg, HeapID heapId) {
    u32 i;

    MI_CpuFill8(bg, 0, sizeof(WorldTournamentListBG));
    GFL_BGSystemCreate(heapId);
    BmpWindow_InitAllocator(heapId);
    GFL_BGSystemSetLCDConfig(&sWorldTournamentListLCDConfig);
    for (i = 0; i < NELEMS(sWorldTournamentListBGSetups); i++) {
        GFL_BGSystemCreateBG(sWorldTournamentListBGSetups[i].bg, &sWorldTournamentListBGSetups[i].setup,
                             sWorldTournamentListBGSetups[i].mode);
        GFL_BGSystemClearBG(sWorldTournamentListBGSetups[i].bg);
        GFL_BGSystemSetBGEnabled(sWorldTournamentListBGSetups[i].bg, sWorldTournamentListBGSetups[i].enabled);
    }
}

static void WorldTournamentListBG_Free(WorldTournamentListBG *bg) {
    u32 i;

    for (i = 0; i < NELEMS(sWorldTournamentListBGSetups); i++) {
        GFL_BGSystemReleaseBG(sWorldTournamentListBGSetups[i].bg);
    }
    BmpWindow_FreeAllocator();
    GFL_BGSystemFree();
    MI_CpuFill8(bg, 0, sizeof(WorldTournamentListBG));
}

static void WorldTournamentListBG_Update(WorldTournamentListBG *bg) {
}

static void WorldTournamentListBG_VBlank(WorldTournamentListBG *bg) {
    GFL_BGSystemUpdate();
}

static void WorldTournamentListCellActor_Init(WorldTournamentListCellActor *cellActor,
                                              const BGSystemVRAMConfig *vramConfig, HeapID heapId) {
    MI_CpuFill8(cellActor, 0, sizeof(WorldTournamentListCellActor));
    CellActorSystem_Create(&sWorldTournamentListCellActorSetup, vramConfig, heapId);
    cellActor->unit = CellActorUnit_Create(128, 0, heapId);
    CellActorUnit_UseSystemRenderer(cellActor->unit);
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_OBJ, TRUE);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_OBJ, TRUE);
}

static void WorldTournamentListCellActor_Free(WorldTournamentListCellActor *cellActor) {
    CellActorUnit_Delete(cellActor->unit);
    CellActorSystem_Delete();
    MI_CpuFill8(cellActor, 0, sizeof(WorldTournamentListCellActor));
}

static void WorldTournamentListCellActor_Update(WorldTournamentListCellActor *cellActor) {
    CellActorSystem_Draw();
}

static void WorldTournamentListCellActor_VBlank(WorldTournamentListCellActor *cellActor) {
    CellActorSystem_VBlank();
}

static CellActorUnit *WorldTournamentListCellActor_GetUnit(WorldTournamentListCellActor *cellActor) {
    return cellActor->unit;
}
