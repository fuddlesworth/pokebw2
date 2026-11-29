// The ROM names this file t_download_graphic.c.
#include "types.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "gfl/heap/heap.h"
#include "gfl/task/task_tcb.h"
#include "nitro/gx.h"
#include "system/ui/ui_gf_font.h"
#include "tournament/world_tournament/world_tournament_download_graphic.h"

// The BGs and cell actors of the Pokémon World Tournament's downloaded tournaments, named after the ROM's
// "t_download_graphic.c". The names are ours

typedef struct {
    u32 unused;
} WorldTournamentDownloadBG;

typedef struct {
    CellActorUnit *unit;
} WorldTournamentDownloadCellActor;

struct WorldTournamentDownloadGraphic {
    WorldTournamentDownloadBG bg;
    WorldTournamentDownloadCellActor cellActor;
    u32 unused;
    TCB *vblankTask;
};

typedef struct {
    u32 bg;
    BGSetup setup;
    u32 mode;
    u32 enabled;
} WorldTournamentDownloadBGSetup;

static void WorldTournamentDownloadGraphic_VBlank(TCB *tcb, void *data);
static void WorldTournamentDownloadGraphic_BGInit(WorldTournamentDownloadBG *bg, HeapID heapId);
static void WorldTournamentDownloadGraphic_BGExit(WorldTournamentDownloadBG *bg);
static void WorldTournamentDownloadGraphic_BGMain(WorldTournamentDownloadBG *bg);
static void WorldTournamentDownloadGraphic_BGVBlank(WorldTournamentDownloadBG *bg);
static void WorldTournamentDownloadGraphic_CellActorInit(WorldTournamentDownloadCellActor *cellActor,
                                                         const BGSystemVRAMConfig *vramConfig, HeapID heapId);
static void WorldTournamentDownloadGraphic_CellActorExit(WorldTournamentDownloadCellActor *cellActor);
static void WorldTournamentDownloadGraphic_CellActorMain(WorldTournamentDownloadCellActor *cellActor);
static void WorldTournamentDownloadGraphic_CellActorVBlank(WorldTournamentDownloadCellActor *cellActor);
static CellActorUnit *WorldTournamentDownloadGraphic_CellActorGetUnit(WorldTournamentDownloadCellActor *cellActor);

static const BGSystemLCDConfig sWorldTournamentDownloadLCDConfig = { GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BGMODE_0,
                                                                     GX_BG0_AS_2D };

static const CellActorSystemSetup sWorldTournamentDownloadCellActorSetup = { 0, 0,  0,  512, 4,  124, 4, 124,
                                                                             0, 32, 32, 32,  32, 16,  16 };

static const BGSystemVRAMConfig sWorldTournamentDownloadVRAMConfig = {
    GX_VRAM_BG_128_A,  GX_VRAM_BGEXTPLTT_NONE,  GX_VRAM_SUB_BG_128_C,        GX_VRAM_SUB_BGEXTPLTT_NONE,
    GX_VRAM_OBJ_128_B, GX_VRAM_OBJEXTPLTT_NONE, GX_VRAM_SUB_OBJ_128_D,       GX_VRAM_SUB_OBJEXTPLTT_NONE,
    GX_VRAM_TEX_NONE,  GX_VRAM_TEXPLTT_NONE,    GX_OBJVRAMMODE_CHAR_1D_128K, GX_OBJVRAMMODE_CHAR_1D_32K,
};

static const WorldTournamentDownloadBGSetup sWorldTournamentDownloadBGSetups[] = {
    { 0,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x0000), GX_BG_CHARBASE(0x04000), 0x8000,
        GX_BG_EXTPLTT_01, 0, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT,
      TRUE },
    { 1,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x0800), GX_BG_CHARBASE(0x18000), 0x8000,
        GX_BG_EXTPLTT_01, 1, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT,
      TRUE },
    { 2,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x1000), GX_BG_CHARBASE(0x10000), 0x8000,
        GX_BG_EXTPLTT_01, 2, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT,
      TRUE },
    { 3,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x1800), GX_BG_CHARBASE(0x18000), 0x8000,
        GX_BG_EXTPLTT_01, 3, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT,
      TRUE },
    { 4,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x0000), GX_BG_CHARBASE(0x04000), 0x8000,
        GX_BG_EXTPLTT_01, 0, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT,
      TRUE },
    { 5,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x0800), GX_BG_CHARBASE(0x08000), 0x8000,
        GX_BG_EXTPLTT_01, 1, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT,
      TRUE },
    { 6,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x1000), GX_BG_CHARBASE(0x10000), 0x8000,
        GX_BG_EXTPLTT_01, 2, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT,
      TRUE },
    { 7,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x1800), GX_BG_CHARBASE(0x18000), 0x8000,
        GX_BG_EXTPLTT_01, 3, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT,
      TRUE },
};

WorldTournamentDownloadGraphic *WorldTournamentDownloadGraphic_Create(u32 layout, HeapID heapId) {
    WorldTournamentDownloadGraphic *graphic =
        GFL_HeapAllocate(heapId, sizeof(WorldTournamentDownloadGraphic), FALSE, "t_download_graphic.c", 450);

    MI_CpuFill8(graphic, 0, sizeof(WorldTournamentDownloadGraphic));
    G2_BlendNone();
    G2S_BlendNone();
    GX_SetVisibleWnd(GX_WNDMASK_NONE);
    GXS_SetVisibleWnd(GX_WNDMASK_NONE);
    GFL_BGSystemInitVRAM(GX_VRAM_NONE);
    GFL_BGSystemSetVRAMBanks(&sWorldTournamentDownloadVRAMConfig);
    GFL_BGSystemSetDisplayLayout(layout);
    GFL_BGSystemEnableEngines();
    GFL_BGSystemDisableAllA();
    GFL_BGSystemDisableAllB();
    GFL_TextRndInitColorIndexLUT();
    WorldTournamentDownloadGraphic_BGInit(&graphic->bg, heapId);
    WorldTournamentDownloadGraphic_CellActorInit(&graphic->cellActor, &sWorldTournamentDownloadVRAMConfig, heapId);
    graphic->vblankTask = GFL_VBlankTCBAdd(WorldTournamentDownloadGraphic_VBlank, graphic, 0);
    return graphic;
}

void WorldTournamentDownloadGraphic_Delete(WorldTournamentDownloadGraphic *graphic) {
    GFL_TCBRemove(graphic->vblankTask);
    WorldTournamentDownloadGraphic_CellActorExit(&graphic->cellActor);
    WorldTournamentDownloadGraphic_BGExit(&graphic->bg);
    GFL_TextRndResetColorIndexLUT();
    G2_BlendNone();
    G2S_BlendNone();
    GX_SetVisibleWnd(GX_WNDMASK_NONE);
    GXS_SetVisibleWnd(GX_WNDMASK_NONE);
    MI_CpuFill8(graphic, 0, sizeof(WorldTournamentDownloadGraphic));
    GFL_HeapFree(graphic);
}

void WorldTournamentDownloadGraphic_Main(WorldTournamentDownloadGraphic *graphic) {
    WorldTournamentDownloadGraphic_CellActorMain(&graphic->cellActor);
    WorldTournamentDownloadGraphic_BGMain(&graphic->bg);
}

void WorldTournamentDownloadGraphic_Begin3D(WorldTournamentDownloadGraphic *graphic) {
}

void WorldTournamentDownloadGraphic_End3D(WorldTournamentDownloadGraphic *graphic) {
}

CellActorUnit *WorldTournamentDownloadGraphic_GetCellActorUnit(WorldTournamentDownloadGraphic *graphic) {
    return WorldTournamentDownloadGraphic_CellActorGetUnit(&graphic->cellActor);
}

static void WorldTournamentDownloadGraphic_VBlank(TCB *tcb, void *data) {
    WorldTournamentDownloadGraphic *graphic = data;

    WorldTournamentDownloadGraphic_BGVBlank(&graphic->bg);
    WorldTournamentDownloadGraphic_CellActorVBlank(&graphic->cellActor);
}

static void WorldTournamentDownloadGraphic_BGInit(WorldTournamentDownloadBG *bg, HeapID heapId) {
    u32 i;

    MI_CpuFill8(bg, 0, sizeof(WorldTournamentDownloadBG));
    GFL_BGSystemCreate(heapId);
    BmpWindow_InitAllocator(heapId);
    GFL_BGSystemSetLCDConfig(&sWorldTournamentDownloadLCDConfig);
    for (i = 0; i < NELEMS(sWorldTournamentDownloadBGSetups); i++) {
        GFL_BGSystemCreateBG(sWorldTournamentDownloadBGSetups[i].bg, &sWorldTournamentDownloadBGSetups[i].setup,
                             sWorldTournamentDownloadBGSetups[i].mode);
        GFL_BGSystemClearBG(sWorldTournamentDownloadBGSetups[i].bg);
        GFL_BGSystemSetBGEnabled(sWorldTournamentDownloadBGSetups[i].bg, sWorldTournamentDownloadBGSetups[i].enabled);
    }
}

static void WorldTournamentDownloadGraphic_BGExit(WorldTournamentDownloadBG *bg) {
    u32 i;

    for (i = 0; i < NELEMS(sWorldTournamentDownloadBGSetups); i++) {
        GFL_BGSystemReleaseBG(sWorldTournamentDownloadBGSetups[i].bg);
    }
    BmpWindow_FreeAllocator();
    GFL_BGSystemFree();
    MI_CpuFill8(bg, 0, sizeof(WorldTournamentDownloadBG));
}

static void WorldTournamentDownloadGraphic_BGMain(WorldTournamentDownloadBG *bg) {
}

static void WorldTournamentDownloadGraphic_BGVBlank(WorldTournamentDownloadBG *bg) {
    GFL_BGSystemUpdate();
}

static void WorldTournamentDownloadGraphic_CellActorInit(WorldTournamentDownloadCellActor *cellActor,
                                                         const BGSystemVRAMConfig *vramConfig, HeapID heapId) {
    MI_CpuFill8(cellActor, 0, sizeof(WorldTournamentDownloadCellActor));
    CellActorSystem_Create(&sWorldTournamentDownloadCellActorSetup, vramConfig, heapId);
    cellActor->unit = CellActorUnit_Create(128, 0, heapId);
    CellActorUnit_UseSystemRenderer(cellActor->unit);
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_OBJ, TRUE);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_OBJ, TRUE);
}

static void WorldTournamentDownloadGraphic_CellActorExit(WorldTournamentDownloadCellActor *cellActor) {
    CellActorUnit_Delete(cellActor->unit);
    CellActorSystem_Delete();
    MI_CpuFill8(cellActor, 0, sizeof(WorldTournamentDownloadCellActor));
}

static void WorldTournamentDownloadGraphic_CellActorMain(WorldTournamentDownloadCellActor *cellActor) {
    CellActorSystem_Draw();
}

static void WorldTournamentDownloadGraphic_CellActorVBlank(WorldTournamentDownloadCellActor *cellActor) {
    CellActorSystem_VBlank();
}

static CellActorUnit *WorldTournamentDownloadGraphic_CellActorGetUnit(WorldTournamentDownloadCellActor *cellActor) {
    return cellActor->unit;
}
