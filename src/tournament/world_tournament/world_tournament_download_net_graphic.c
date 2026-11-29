// The ROM names this file wbt_download_net_graphic.c.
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
#include "tournament/world_tournament/world_tournament_download_net_graphic.h"

// The tournament download's BGs and cell actor system. The name is the ROM's string, from GFL_HeapAllocate's call.
// Function names are ours

#define BG_COUNT 8

typedef struct {
    u32 unused;
} WorldTournamentDownloadNetGraphicBG;

typedef struct {
    CellActorUnit *unit;
    CellActorRenderer *renderer;
} WorldTournamentDownloadNetCellActor;

struct WorldTournamentDownloadNetGraphic {
    WorldTournamentDownloadNetGraphicBG bg;
    WorldTournamentDownloadNetCellActor cellActor;
    u32 unusedC;
    TCB *vblankTask;
};

typedef struct {
    u32 bg;
    BGSetup setup;
    u32 mode;
    u32 enabled;
} WorldTournamentDownloadNetBGSetup;

static void WorldTournamentDownloadNetGraphic_VBlank(TCB *tcb, void *data);
static void WorldTournamentDownloadNetBG_Init(WorldTournamentDownloadNetGraphicBG *bg, HeapID heapId);
static void WorldTournamentDownloadNetBG_Free(WorldTournamentDownloadNetGraphicBG *bg);
static void WorldTournamentDownloadNetBG_Update(WorldTournamentDownloadNetGraphicBG *bg);
static void WorldTournamentDownloadNetBG_VBlank(WorldTournamentDownloadNetGraphicBG *bg);
static void WorldTournamentDownloadNetCellActor_Init(WorldTournamentDownloadNetCellActor *cellActor,
                                                     const BGSystemVRAMConfig *vramConfig, HeapID heapId);
static void WorldTournamentDownloadNetCellActor_Free(WorldTournamentDownloadNetCellActor *cellActor);
static void WorldTournamentDownloadNetCellActor_Update(WorldTournamentDownloadNetCellActor *cellActor);
static void WorldTournamentDownloadNetCellActor_VBlank(WorldTournamentDownloadNetCellActor *cellActor);

static const BGSystemLCDConfig sWorldTournamentDownloadNetLCDConfig = { GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BGMODE_0,
                                                                        GX_BG0_AS_2D };
static const CellActorSystemSetup sWorldTournamentDownloadNetCellActorSetup = { 0, 0,  0,  512, 4,  124, 4, 124,
                                                                                0, 32, 32, 32,  32, 16,  16 };
static const CellActorSurfaceSetup sWorldTournamentDownloadNetSurfaceSetups[2] = {
    { 0, 0, 256, 192, CELL_ACTOR_SURFACE_MAIN, 0 },
    { 0, 0, 256, 192, CELL_ACTOR_SURFACE_SUB, 0 },
};

static const BGSystemVRAMConfig sWorldTournamentDownloadNetVRAMConfig = {
    GX_VRAM_BG_128_A,  GX_VRAM_BGEXTPLTT_NONE,  GX_VRAM_SUB_BG_128_C,        GX_VRAM_SUB_BGEXTPLTT_NONE,
    GX_VRAM_OBJ_128_B, GX_VRAM_OBJEXTPLTT_NONE, GX_VRAM_SUB_OBJ_16_I,        GX_VRAM_SUB_OBJEXTPLTT_NONE,
    GX_VRAM_TEX_0_D,   GX_VRAM_TEXPLTT_0_F,     GX_OBJVRAMMODE_CHAR_1D_128K, GX_OBJVRAMMODE_CHAR_1D_128K,
};

static const WorldTournamentDownloadNetBGSetup sWorldTournamentDownloadNetBGSetups[BG_COUNT] = {
    { 0,
      { 0, 0, 0x1000, 0, BGRES_512x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x0000), GX_BG_CHARBASE(0x04000), 0x8000,
        GX_BG_EXTPLTT_01, 0, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT,
      TRUE },
    { 1,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x1000), GX_BG_CHARBASE(0x0c000), 0x8000,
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
      { 0, 0, 0x1000, 0, BGRES_512x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x1000), GX_BG_CHARBASE(0x08000), 0x8000,
        GX_BG_EXTPLTT_01, 1, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT,
      TRUE },
    { 6,
      { 0, 0, 0x1000, 0, BGRES_512x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x2000), GX_BG_CHARBASE(0x0c000), 0x8000,
        GX_BG_EXTPLTT_01, 2, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT,
      TRUE },
    { 7,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x3000), GX_BG_CHARBASE(0x14000), 0x8000,
        GX_BG_EXTPLTT_01, 3, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT,
      TRUE },
};

WorldTournamentDownloadNetGraphic *WorldTournamentDownloadNetGraphic_Create(u32 layout, HeapID heapId) {
    WorldTournamentDownloadNetGraphic *graphic =
        GFL_HeapAllocate(heapId, sizeof(WorldTournamentDownloadNetGraphic), FALSE, "wbt_download_net_graphic.c", 477);

    MI_CpuFill8(graphic, 0, sizeof(WorldTournamentDownloadNetGraphic));
    G2_BlendNone();
    G2S_BlendNone();
    GX_SetVisibleWnd(GX_WNDMASK_NONE);
    GXS_SetVisibleWnd(GX_WNDMASK_NONE);
    GFL_BGSystemInitVRAM(GX_VRAM_NONE);
    GFL_BGSystemSetVRAMBanks(&sWorldTournamentDownloadNetVRAMConfig);
    GFL_BGSystemSetDisplayLayout(layout);
    GFL_BGSystemEnableEngines();
    GFL_BGSystemDisableAllA();
    GFL_BGSystemDisableAllB();
    GFL_TextRndInitColorIndexLUT();
    WorldTournamentDownloadNetBG_Init(&graphic->bg, heapId);
    WorldTournamentDownloadNetCellActor_Init(&graphic->cellActor, &sWorldTournamentDownloadNetVRAMConfig, heapId);
    graphic->vblankTask = GFL_VBlankTCBAdd(WorldTournamentDownloadNetGraphic_VBlank, graphic, 0);
    return graphic;
}

void WorldTournamentDownloadNetGraphic_Free(WorldTournamentDownloadNetGraphic *graphic) {
    GFL_TCBRemove(graphic->vblankTask);
    WorldTournamentDownloadNetCellActor_Free(&graphic->cellActor);
    WorldTournamentDownloadNetBG_Free(&graphic->bg);
    GFL_TextRndResetColorIndexLUT();
    G2_BlendNone();
    G2S_BlendNone();
    GX_SetVisibleWnd(GX_WNDMASK_NONE);
    GXS_SetVisibleWnd(GX_WNDMASK_NONE);
    MI_CpuFill8(graphic, 0, sizeof(WorldTournamentDownloadNetGraphic));
    GFL_HeapFree(graphic);
}

void WorldTournamentDownloadNetGraphic_Update(WorldTournamentDownloadNetGraphic *graphic) {
    WorldTournamentDownloadNetCellActor_Update(&graphic->cellActor);
    WorldTournamentDownloadNetBG_Update(&graphic->bg);
}

static void WorldTournamentDownloadNetGraphic_VBlank(TCB *tcb, void *data) {
    WorldTournamentDownloadNetGraphic *graphic = data;

    WorldTournamentDownloadNetBG_VBlank(&graphic->bg);
    WorldTournamentDownloadNetCellActor_VBlank(&graphic->cellActor);
}

static void WorldTournamentDownloadNetBG_Init(WorldTournamentDownloadNetGraphicBG *bg, HeapID heapId) {
    u32 i;

    MI_CpuFill8(bg, 0, sizeof(WorldTournamentDownloadNetGraphicBG));
    GFL_BGSystemCreate(heapId);
    BmpWindow_InitAllocator(heapId);
    GFL_BGSystemSetLCDConfig(&sWorldTournamentDownloadNetLCDConfig);
    for (i = 0; i < NELEMS(sWorldTournamentDownloadNetBGSetups); i++) {
        GFL_BGSystemCreateBG(sWorldTournamentDownloadNetBGSetups[i].bg, &sWorldTournamentDownloadNetBGSetups[i].setup,
                             sWorldTournamentDownloadNetBGSetups[i].mode);
        GFL_BGSystemClearBG(sWorldTournamentDownloadNetBGSetups[i].bg);
        GFL_BGSystemSetBGEnabled(sWorldTournamentDownloadNetBGSetups[i].bg,
                                 sWorldTournamentDownloadNetBGSetups[i].enabled);
    }
}

static void WorldTournamentDownloadNetBG_Free(WorldTournamentDownloadNetGraphicBG *bg) {
    u32 i;

    for (i = 0; i < NELEMS(sWorldTournamentDownloadNetBGSetups); i++) {
        GFL_BGSystemReleaseBG(sWorldTournamentDownloadNetBGSetups[i].bg);
    }
    BmpWindow_FreeAllocator();
    GFL_BGSystemFree();
    MI_CpuFill8(bg, 0, sizeof(WorldTournamentDownloadNetGraphicBG));
}

static void WorldTournamentDownloadNetBG_Update(WorldTournamentDownloadNetGraphicBG *bg) {
}

static void WorldTournamentDownloadNetBG_VBlank(WorldTournamentDownloadNetGraphicBG *bg) {
    GFL_BGSystemUpdate();
}

static void WorldTournamentDownloadNetCellActor_Init(WorldTournamentDownloadNetCellActor *cellActor,
                                                     const BGSystemVRAMConfig *vramConfig, HeapID heapId) {
    MI_CpuFill8(cellActor, 0, sizeof(WorldTournamentDownloadNetCellActor));
    CellActorSystem_Create(&sWorldTournamentDownloadNetCellActorSetup, vramConfig, heapId);
    cellActor->unit = CellActorUnit_Create(32, 0, heapId);
    cellActor->renderer = CellActorRenderer_Create(sWorldTournamentDownloadNetSurfaceSetups,
                                                   NELEMS(sWorldTournamentDownloadNetSurfaceSetups), heapId);
    CellActorUnit_SetRenderer(cellActor->unit, cellActor->renderer);
    CellActorRenderer_SetCulling(cellActor->renderer, TRUE);
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_OBJ, TRUE);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_OBJ, TRUE);
}

static void WorldTournamentDownloadNetCellActor_Free(WorldTournamentDownloadNetCellActor *cellActor) {
    CellActorRenderer_Delete(cellActor->renderer);
    CellActorUnit_Delete(cellActor->unit);
    CellActorSystem_Delete();
    MI_CpuFill8(cellActor, 0, sizeof(WorldTournamentDownloadNetCellActor));
}

static void WorldTournamentDownloadNetCellActor_Update(WorldTournamentDownloadNetCellActor *cellActor) {
    CellActorSystem_Draw();
}

static void WorldTournamentDownloadNetCellActor_VBlank(WorldTournamentDownloadNetCellActor *cellActor) {
    CellActorSystem_VBlank();
}
