// The ROM names this file gtsnego_disp.c.
// GTS Negotiations' display: the BGs and actors of its screens. The lower screen has the main menu, the search's
// settings with their arrows, or the list of the people of the Pal Pad, which scrolls, with their icons and a scroll
// bar; the top screen shows the search and the partner found. The name is the ROM's string, from GFL_HeapAllocate's
// call. Function names are ours.

#include "types.h"
#include "app/ui/ui_scene.h"
#include "app/ui/ui_touch_bar.h"
#include "communication/gts/gts_negotiation_local.h"
#include "constants/arc.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_graphics.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "gfl/heap/heap.h"
#include "gfl/task/task_gf_overlay.h"
#include "gfl/task/task_tcb.h"
#include "nitro/gx.h"
#include "nitro/hw.h"
#include "nitro/os.h"
#include "nnsys/g2d.h"
#include "nnsys/gfd.h"
#include "system/player/player_my_status.h"
#include "system/ui/ui_app_task_menu.h"
#include "system/ui/ui_blink_palette_anim.h"
#include "system/ui/ui_bmp_window_frame.h"
#include "system/ui/ui_palette_anim.h"

#define GTS_NEGOTIATION_AVATAR_COUNT 16
#define GTS_NEGOTIATION_ARROW_COUNT 12

// The tiles of a row of the list of people, and what the list scrolls by a frame
#define GTS_NEGOTIATION_LIST_ROW_HEIGHT 6
#define GTS_NEGOTIATION_LIST_SCROLL_SPEED 8

// The scroll bar: where its knob starts, and how far it moves
#define GTS_NEGOTIATION_KNOB_TOP 26
#define GTS_NEGOTIATION_KNOB_RANGE 132

// The actors' resources
enum {
    GTS_NEGOTIATION_RESOURCE_PLTT_SUB,
    GTS_NEGOTIATION_RESOURCE_PLTT_MAIN,
    GTS_NEGOTIATION_RESOURCE_PLTT_AVATAR,
    GTS_NEGOTIATION_RESOURCE_PLTT_FOOTER,
    GTS_NEGOTIATION_RESOURCE_CHAR_SUB,
    GTS_NEGOTIATION_RESOURCE_CHAR_MAIN,
    GTS_NEGOTIATION_RESOURCE_CHAR_AVATAR,
    GTS_NEGOTIATION_RESOURCE_CHAR_FOOTER = GTS_NEGOTIATION_RESOURCE_CHAR_AVATAR + GTS_NEGOTIATION_AVATAR_COUNT,
    GTS_NEGOTIATION_RESOURCE_ANIM_SUB,
    GTS_NEGOTIATION_RESOURCE_ANIM_MAIN,
    GTS_NEGOTIATION_RESOURCE_ANIM_AVATAR,
    GTS_NEGOTIATION_RESOURCE_ANIM_FOOTER = GTS_NEGOTIATION_RESOURCE_ANIM_AVATAR + GTS_NEGOTIATION_AVATAR_COUNT,
    GTS_NEGOTIATION_RESOURCE_UNUSED,
    GTS_NEGOTIATION_RESOURCE_COUNT,
};

// The actors of the list of people: the scroll bar's knob and the two that are always there
enum {
    GTS_NEGOTIATION_LIST_ACTOR_KNOB,
    GTS_NEGOTIATION_LIST_ACTOR_BAR,
    GTS_NEGOTIATION_LIST_ACTOR_HEADER,
    GTS_NEGOTIATION_LIST_ACTOR_COUNT,
};

struct GtsNegotiationDisplay {
    // The characters of BG 4, BG 0 and BG 7
    u32 subChars;
    u32 mainChars;
    u32 barChars;
    TouchBar *touchBar;
    CellActorUnit *cellUnit;
    TCB *vblankTask;
    u32 res[GTS_NEGOTIATION_RESOURCE_COUNT];
    CellActor *arrows[GTS_NEGOTIATION_ARROW_COUNT];
    HeapID heapId;
    BlinkPaletteAnim *blinkMain;
    BlinkPaletteAnim *blinkSub;
    // The list of people is scrolled in the V-blank: where it is, the way it goes and where it stops
    BOOL scrollPending;
    int listScroll;
    int listScrollDirection;
    int listScrollTarget;
    // The top screen's BG 2 scrolls while it searches
    int topScroll;
    BOOL topScrolling;
    GameData *gameData;
    // The screen of a row of the list, in its file
    NNSG2dScreenData *listScreen;
    void *listScreenFile;
    // The lower screen's palettes, kept while they are dimmed
    void *objPalette;
    void *bgPalette;
    CellActor *searchActors[2];
    CellActor *cursor;
    CellActor *listFooter;
    u32 padding13C; // Never read or written
    CellActor *listActors[GTS_NEGOTIATION_LIST_ACTOR_COUNT];
    CellActor *friendIcons[GTS_NEGOTIATION_LIST_ROWS];
};

// Where the cursor goes for a GTSNEGO_CURSOR_*, with its animation there and that of a press
typedef struct {
    u8 anim;
    u8 x;
    u8 y;
    u8 pressAnim;
} GtsNegotiationCursorPosition;

static void GtsNegotiationDisplay_CreateBGs(GtsNegotiationDisplay *disp);
static void GtsNegotiationDisplay_DimPalettes(GtsNegotiationDisplay *disp, u32 vram, int *starts, int *counts,
                                              int count);
static void GtsNegotiationDisplay_DimPalettesVBlank(GtsNegotiationDisplay *disp, u32 vram, int *starts, int *counts,
                                                    int count);
static void GtsNegotiationDisplay_VBlank(TCB *tcb, void *work);
static void GtsNegotiationDisplay_LoadGraphics(GtsNegotiationDisplay *disp);
static void GtsNegotiationDisplay_CreateCursor(GtsNegotiationDisplay *disp);
static void GtsNegotiationDisplay_AddArrow(GtsNegotiationDisplay *disp, int x, int y, BOOL right);
static void GtsNegotiationDisplay_DrawListRow(GtsNegotiationDisplay *disp, int row);
static void GtsNegotiationDisplay_ClearListRow(GtsNegotiationDisplay *disp, int row);
static void GtsNegotiationDisplay_CreateListFooter(GtsNegotiationDisplay *disp);
static void GtsNegotiationDisplay_CreateListActors(GtsNegotiationDisplay *disp, BOOL scrollable);
static int GtsNegotiationDisplay_GetKnobY(GtsNegotiationDisplay *disp, int pos, int count);
static int GtsNegotiationDisplay_GetKnobPosition(GtsNegotiationDisplay *disp, int y, int count);
static void GtsNegotiationDisplay_OnSearchAnimEnd(u32 param, fx32 frame);
static void GtsNegotiationDisplay_CreateSearchActors(GtsNegotiationDisplay *disp);
static void GtsNegotiationDisplay_FreeSearchActors(GtsNegotiationDisplay *disp);
static void GtsNegotiationDisplay_UpdateTopScroll(GtsNegotiationDisplay *disp);

static const CellActorSystemSetup sGtsNegotiationDisplayCellActorSetup = { 0, 0,   0,   512, 4,   124, 4, 124,
                                                                           0, 100, 100, 100, 100, 16,  16 };

// The sub screen's OBJ extended palettes are in bank I (the SDK's GX_VRAM_SUB_OBJEXTPLTT_0_I)
static BGSystemVRAMConfig sGtsNegotiationDisplayVRAMConfig = {
    GX_VRAM_BG_128_A,  GX_VRAM_BGEXTPLTT_NONE,  GX_VRAM_SUB_BG_128_C,        GX_VRAM_SUB_BGEXTPLTT_NONE,
    GX_VRAM_OBJ_128_B, GX_VRAM_OBJEXTPLTT_NONE, GX_VRAM_SUB_OBJ_128_D,       GX_VRAM_I,
    GX_VRAM_TEX_NONE,  GX_VRAM_TEXPLTT_NONE,    GX_OBJVRAMMODE_CHAR_1D_128K, GX_OBJVRAMMODE_CHAR_1D_128K,
};

static BGSystemLCDConfig sGtsNegotiationDisplayLCDConfig = { GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BGMODE_0,
                                                             GX_BG0_AS_2D };

GtsNegotiationDisplay *GtsNegotiationDisplay_Create(HeapID heapId, GameData *gameData) {
    GtsNegotiationDisplay *disp = GFL_HeapAllocate(heapId, sizeof(GtsNegotiationDisplay), TRUE, "gtsnego_disp.c", 258);

    disp->heapId = heapId;
    disp->gameData = gameData;
    GFL_OvlLoad(OVERLAY_APP_UI);
    GFL_BGSystemSetEnabledBGsA(0);
    GFL_BGSystemSetEnabledBGsB(0);
    GFL_BGSystemSetDisplayLayout(1);
    GXS_DispOn();
    GX_DispOn();
    GFL_BGSystemCreate(disp->heapId);
    CellActorSystem_Create(&sGtsNegotiationDisplayCellActorSetup, &sGtsNegotiationDisplayVRAMConfig, disp->heapId);
    disp->cellUnit = CellActorUnit_Create(64, 0, disp->heapId);
    GFL_BGSystemSetVRAMBanks(&sGtsNegotiationDisplayVRAMConfig);
    GFL_BGSystemSetLCDConfig(&sGtsNegotiationDisplayLCDConfig);
    GtsNegotiationDisplay_CreateBGs(disp);
    GtsNegotiationDisplay_LoadGraphics(disp);
    disp->vblankTask = GFL_VBlankTCBAdd(GtsNegotiationDisplay_VBlank, disp, 0);
    disp->objPalette = GFL_HeapAllocate(disp->heapId, 0x200, FALSE, "gtsnego_disp.c", 280);
    disp->bgPalette = GFL_HeapAllocate(disp->heapId, 0x200, FALSE, "gtsnego_disp.c", 281);
    GtsNegotiationDisplay_CreateCursor(disp);
    GtsNegotiationDisplay_CreateTouchBar(disp, 0);
    GFL_BGSystemSetEnabledBGsB(GX_PLANEMASK_ALL);
    GFL_BGSystemSetEnabledBGsA(GX_PLANEMASK_ALL);
    return disp;
}

void GtsNegotiationDisplay_Main(GtsNegotiationDisplay *disp) {
    CellActorSystem_Draw();
    if (disp->blinkMain != NULL) {
        BlinkPaletteAnim_Main(disp->blinkMain);
    }
    if (disp->blinkSub != NULL) {
        BlinkPaletteAnim_Main(disp->blinkSub);
    }
    GtsNegotiationDisplay_UpdateTopScroll(disp);
}

void GtsNegotiationDisplay_Free(GtsNegotiationDisplay *disp) {
    int i;

    CellActor_Delete(disp->cursor);
    GtsNegotiationDisplay_FreeTouchBar(disp);
    GtsNegotiationDisplay_FreeListFooter(disp);
    GtsNegotiationDisplay_FreeListScreen(disp);
    GFL_HeapFree(disp->objPalette);
    GFL_HeapFree(disp->bgPalette);
    GtsNegotiationDisplay_FreeArrows(disp);
    CellActorSystem_FreePltt(disp->res[GTS_NEGOTIATION_RESOURCE_PLTT_SUB]);
    CellActorSystem_FreePltt(disp->res[GTS_NEGOTIATION_RESOURCE_PLTT_MAIN]);
    CellActorSystem_FreeChars(disp->res[GTS_NEGOTIATION_RESOURCE_CHAR_SUB]);
    CellActorSystem_FreeChars(disp->res[GTS_NEGOTIATION_RESOURCE_CHAR_MAIN]);
    CellActorSystem_FreeCellAnims(disp->res[GTS_NEGOTIATION_RESOURCE_ANIM_SUB]);
    CellActorSystem_FreeCellAnims(disp->res[GTS_NEGOTIATION_RESOURCE_ANIM_MAIN]);
    CellActorSystem_FreePltt(disp->res[GTS_NEGOTIATION_RESOURCE_PLTT_FOOTER]);
    CellActorSystem_FreeChars(disp->res[GTS_NEGOTIATION_RESOURCE_CHAR_FOOTER]);
    CellActorSystem_FreeCellAnims(disp->res[GTS_NEGOTIATION_RESOURCE_ANIM_FOOTER]);
    CellActorSystem_FreePltt(disp->res[GTS_NEGOTIATION_RESOURCE_PLTT_AVATAR]);
    for (i = 0; i < GTS_NEGOTIATION_AVATAR_COUNT; i++) {
        CellActorSystem_FreeChars(disp->res[GTS_NEGOTIATION_RESOURCE_CHAR_AVATAR + i]);
        CellActorSystem_FreeCellAnims(disp->res[GTS_NEGOTIATION_RESOURCE_ANIM_AVATAR + i]);
    }
    GFL_TCBRemove(disp->vblankTask);
    CellActorUnit_Delete(disp->cellUnit);
    CellActorSystem_Delete();
    BlinkPaletteAnim_Free(disp->blinkMain);
    BlinkPaletteAnim_Free(disp->blinkSub);
    GFL_BGSystemFreeCharMemory(7, CHAR_POSITION(disp->barChars), CHAR_SIZE(disp->barChars));
    GFL_BGSystemFreeCharMemory(4, CHAR_POSITION(disp->subChars), CHAR_SIZE(disp->subChars));
    GFL_BGSystemFreeCharMemory(0, CHAR_POSITION(disp->mainChars), CHAR_SIZE(disp->mainChars));
    GFL_BGSystemFreeFilledChar(1, 1, 0);
    GFL_BGSystemFreeFilledChar(5, 1, 0);
    GFL_BGSystemFreeFilledChar(6, 1, 0);
    GFL_BGSystemSetBGEnabled(5, FALSE);
    for (i = 0; i <= 7; i++) {
        GFL_BGSystemReleaseBG(i);
    }
    GFL_BGSystemFree();
    GFL_HeapFree(disp);
    GFL_OvlUnload(OVERLAY_APP_UI);
}

CellActorUnit *GtsNegotiationDisplay_GetCellActorUnit(GtsNegotiationDisplay *disp) {
    return disp->cellUnit;
}

static void GtsNegotiationDisplay_CreateBGs(GtsNegotiationDisplay *disp) {
    {
        BGSetup setup = {
            0,
            0,
            0x800,
            0,
            BGRES_256x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE(0xe800),
            GX_BG_CHARBASE(0x00000),
            0x8000,
            GX_BG_EXTPLTT_01,
            2,
            GX_BG_AREAOVER_XLU,
            FALSE,
        };
        GFL_BGSystemCreateBG(0, &setup, BGMODE_TEXT);
        GFL_BGSystemClearBG(0);
        GFL_BGSystemLoadScript(0);
        GFL_BGSystemSetBGEnabled(0, TRUE);
    }
    {
        BGSetup setup = {
            0,
            0,
            0x800,
            0,
            BGRES_256x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE(0xf000),
            GX_BG_CHARBASE(0x08000),
            0x8000,
            GX_BG_EXTPLTT_01,
            0,
            GX_BG_AREAOVER_XLU,
            FALSE,
        };
        GFL_BGSystemCreateBG(1, &setup, BGMODE_TEXT);
        GFL_BGSystemSetBGEnabled(1, TRUE);
        GFL_BGSystemFillChar(1, 0, 1, 0);
        GFL_BGSystemFillScriptArea(1, 0, 0, 0, 32, 32, 17);
        GFL_BGSystemLoadScript(1);
    }
    {
        BGSetup setup = {
            0,
            0,
            0x800,
            0,
            BGRES_256x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE(0xf800),
            GX_BG_CHARBASE(0x00000),
            0x8000,
            GX_BG_EXTPLTT_01,
            3,
            GX_BG_AREAOVER_XLU,
            FALSE,
        };
        GFL_BGSystemCreateBG(2, &setup, BGMODE_TEXT);
        GFL_BGSystemSetBGEnabled(2, TRUE);
        GFL_BGSystemFillScriptArea(2, 0, 0, 0, 32, 32, 17);
        GFL_BGSystemLoadScript(2);
    }
    {
        BGSetup setup = {
            0,
            0,
            0x800,
            0,
            BGRES_256x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE(0xe000),
            GX_BG_CHARBASE(0x00000),
            0x8000,
            GX_BG_EXTPLTT_01,
            1,
            GX_BG_AREAOVER_XLU,
            FALSE,
        };
        GFL_BGSystemCreateBG(3, &setup, BGMODE_TEXT);
        GFL_BGSystemSetBGEnabled(3, TRUE);
        GFL_BGSystemFillScriptArea(3, 0, 0, 0, 32, 32, 17);
        GFL_BGSystemLoadScript(3);
    }
    {
        BGSetup setup = {
            0,
            0,
            0x1000,
            0,
            BGRES_256x512,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE(0xd000),
            GX_BG_CHARBASE(0x00000),
            0x8000,
            GX_BG_EXTPLTT_01,
            2,
            GX_BG_AREAOVER_XLU,
            FALSE,
        };
        GFL_BGSystemCreateBG(4, &setup, BGMODE_TEXT);
        GFL_BGSystemSetBGEnabled(4, TRUE);
        GFL_BGSystemLoadScript(4);
    }
    {
        BGSetup setup = {
            0,
            0,
            0x800,
            0,
            BGRES_256x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE(0xf000),
            GX_BG_CHARBASE(0x08000),
            0x8000,
            GX_BG_EXTPLTT_01,
            0,
            GX_BG_AREAOVER_XLU,
            FALSE,
        };
        GFL_BGSystemCreateBG(5, &setup, BGMODE_TEXT);
        GFL_BGSystemSetBGEnabled(5, TRUE);
        GFL_BGSystemFillChar(5, 0, 1, 0);
        GFL_BGSystemFillScriptArea(5, 0, 0, 0, 32, 32, 17);
        GFL_BGSystemLoadScript(5);
    }
    {
        BGSetup setup = {
            0,
            0,
            0x1000,
            0,
            BGRES_256x512,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE(0xe000),
            GX_BG_CHARBASE(0x10000),
            0x8000,
            GX_BG_EXTPLTT_01,
            1,
            GX_BG_AREAOVER_XLU,
            FALSE,
        };
        GFL_BGSystemCreateBG(6, &setup, BGMODE_TEXT);
        GFL_BGSystemSetBGEnabled(6, TRUE);
        GFL_BGSystemFillChar(6, 0, 1, 0);
        GFL_BGSystemFillScriptArea(6, 0, 0, 0, 32, 32, 17);
        GFL_BGSystemLoadScript(6);
    }
    {
        BGSetup setup = {
            0,
            0,
            0x800,
            0,
            BGRES_256x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE(0xf800),
            GX_BG_CHARBASE(0x18000),
            0x8000,
            GX_BG_EXTPLTT_01,
            3,
            GX_BG_AREAOVER_XLU,
            FALSE,
        };
        GFL_BGSystemCreateBG(7, &setup, BGMODE_TEXT);
        GFL_BGSystemSetBGEnabled(7, TRUE);
        GFL_BGSystemLoadScript(7);
    }
}

// Dims count runs of palettes of the lower screen's OBJ or BG palettes (PALFADE_VRAM_*), each from a palette of
// starts for as many as in counts
static void GtsNegotiationDisplay_DimPalettes(GtsNegotiationDisplay *disp, u32 vram, int *starts, int *counts,
                                              int count) {
    int i;
    PaletteFade *fade = PaletteFade_Create(disp->heapId);
    u8 *colors;

    PaletteFade_AllocBuffer(fade, vram, 0x200, disp->heapId);
    PaletteFade_LoadFromVRAM(fade, vram, 0, 0x200);
    PaletteFade_BlendBuffer(fade, vram, 0, 0x100, 6, 0);
    colors = (u8 *)PaletteFade_GetFadedBuffer(fade, vram);
    for (i = 0; i < count; i++) {
        switch (vram) {
        case PALFADE_VRAM_SUB_OBJ:
            DC_FlushRange(colors + starts[i] * 32, counts[i] * 32);
            GXS_LoadOBJPltt(colors + starts[i] * 32, starts[i] * 32, counts[i] * 32);
            break;
        case PALFADE_VRAM_SUB_BG:
            DC_FlushRange(colors + starts[i] * 32, counts[i] * 32);
            GXS_LoadBGPltt(colors + starts[i] * 32, starts[i] * 32, counts[i] * 32);
            break;
        }
    }
    PaletteFade_FreeBuffer(fade, vram);
    PaletteFade_Free(fade);
}

// The same, with the palettes copied in the V-blank
static void GtsNegotiationDisplay_DimPalettesVBlank(GtsNegotiationDisplay *disp, u32 vram, int *starts, int *counts,
                                                    int count) {
    PaletteFade *fade = PaletteFade_Create(disp->heapId);
    u8 *colors;
    int i;

    PaletteFade_AllocBuffer(fade, vram, 0x200, disp->heapId);
    PaletteFade_LoadFromVRAM(fade, vram, 0, 0x200);
    PaletteFade_BlendBuffer(fade, vram, 0, 0x100, 6, 0);
    colors = (u8 *)PaletteFade_GetFadedBuffer(fade, vram);
    for (i = 0; i < count; i++) {
        switch (vram) {
        case PALFADE_VRAM_SUB_OBJ:
            NNS_GfdRegisterNewVramTransferTask(NNS_GFD_DST_2D_OBJ_PLTT_SUB, starts[i] * 32, colors + starts[i] * 32,
                                               counts[i] * 32);
            break;
        case PALFADE_VRAM_SUB_BG:
            NNS_GfdRegisterNewVramTransferTask(NNS_GFD_DST_2D_BG_PLTT_SUB, starts[i] * 32, colors + starts[i] * 32,
                                               counts[i] * 32);
            break;
        }
    }
    PaletteFade_FreeBuffer(fade, vram);
    PaletteFade_Free(fade);
}

void GtsNegotiationDisplay_SetDim(GtsNegotiationDisplay *disp, BOOL dim, u32 type) {
    if (dim) {
        MI_CpuCopy8((void *)HW_DB_OBJ_PLTT, disp->objPalette, 0x200);
        MI_CpuCopy8((void *)HW_DB_BG_PLTT, disp->bgPalette, 0x200);
        switch (type) {
        case GTS_NEGOTIATION_DIM_SEARCH: {
            int starts[] = { 0 };
            int counts[] = { 16 };

            GtsNegotiationDisplay_DimPalettes(disp, PALFADE_VRAM_SUB_OBJ, starts, counts, NELEMS(starts));
            break;
        }
        case GTS_NEGOTIATION_DIM_ALL: {
            int starts[] = { 1 };
            int counts[] = { 15 };

            GtsNegotiationDisplay_DimPalettes(disp, PALFADE_VRAM_SUB_OBJ, starts, counts, NELEMS(starts));
            break;
        }
        case GTS_NEGOTIATION_DIM_LIST_MENU: {
            int starts[] = { 0, 11 };
            int counts[] = { 10, 5 };

            GtsNegotiationDisplay_DimPalettes(disp, PALFADE_VRAM_SUB_OBJ, starts, counts, NELEMS(starts));
            break;
        }
        case GTS_NEGOTIATION_DIM_MAIN_MENU: {
            int starts[] = { 1 };
            int counts[] = { 15 };

            GtsNegotiationDisplay_DimPalettesVBlank(disp, PALFADE_VRAM_SUB_OBJ, starts, counts, NELEMS(starts));
            break;
        }
        }
        switch (type) {
        case GTS_NEGOTIATION_DIM_ALL:
        case GTS_NEGOTIATION_DIM_SEARCH: {
            int starts[] = { 0, 11 };
            int counts[] = { 9, 4 };

            GtsNegotiationDisplay_DimPalettes(disp, PALFADE_VRAM_SUB_BG, starts, counts, NELEMS(starts));
            break;
        }
        case GTS_NEGOTIATION_DIM_LIST_MENU: {
            int starts[] = { 0, 11 };
            int counts[] = { 9, 5 };

            GtsNegotiationDisplay_DimPalettes(disp, PALFADE_VRAM_SUB_BG, starts, counts, NELEMS(starts));
            break;
        }
        case GTS_NEGOTIATION_DIM_MAIN_MENU: {
            int starts[] = { 0, 11 };
            int counts[] = { 9, 4 };

            GtsNegotiationDisplay_DimPalettesVBlank(disp, PALFADE_VRAM_SUB_BG, starts, counts, NELEMS(starts));
            break;
        }
        }
    } else {
        DC_FlushRange(disp->objPalette, 0x200);
        GXS_LoadOBJPltt(disp->objPalette, 0, 0x200);
        DC_FlushRange(disp->bgPalette, 0x200);
        GXS_LoadBGPltt(disp->bgPalette, 0, 0x200);
    }
}

static void GtsNegotiationDisplay_VBlank(TCB *tcb, void *work) {
    GtsNegotiationDisplay *disp = work;

    CellActorSystem_VBlank();
    if (disp->scrollPending) {
        GFL_BGSystemMoveBG(4, BG_MOVE_SET_Y, disp->listScroll + 72);
        GFL_BGSystemMoveBG(6, BG_MOVE_SET_Y, disp->listScroll + 72);
        disp->scrollPending = FALSE;
    }
}

static void GtsNegotiationDisplay_LoadGraphics(GtsNegotiationDisplay *disp) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_GTSNEGO_DISP, disp->heapId);
    int i = 0;

    GFL_G2DIOLoadArcNCLRDefault(arc, 3, PALTYPE_SUB_BG, 0, 0xc0, disp->heapId);
    GFL_G2DIOLoadArcNCLRDefault(arc, 1, PALTYPE_SUB_BG, 0, 0x40, disp->heapId);
    disp->barChars = GFL_BGSystemLoadArcNCGRDynamic(arc, 6, 7, 0, FALSE, disp->heapId);
    GFL_G2DIOLoadNSCRSync(arc, 17, 7, 0, CHAR_POSITION(disp->barChars), 0, FALSE, disp->heapId);
    disp->subChars = GFL_BGSystemLoadArcNCGRDynamic(arc, 8, 4, 0, FALSE, disp->heapId);
    GFL_G2DIOLoadNSCRSync(arc, 18, 4, 0, CHAR_POSITION(disp->subChars), 0, FALSE, disp->heapId);
    GFL_G2DIOLoadArcNCLRDefault(arc, 1, PALTYPE_MAIN_BG, 0, 0, disp->heapId);
    disp->mainChars = GFL_BGSystemLoadArcNCGRDynamic(arc, 6, 0, 0, FALSE, disp->heapId);
    GFL_G2DIOLoadNSCRSync(arc, 12, 0, 0, CHAR_POSITION(disp->mainChars), 0, FALSE, disp->heapId);
    disp->res[GTS_NEGOTIATION_RESOURCE_CHAR_FOOTER] =
        CellActorSystem_LoadChars(arc, 5, FALSE, CELL_ACTOR_VRAM_SUB, disp->heapId);
    disp->res[GTS_NEGOTIATION_RESOURCE_PLTT_FOOTER] =
        CellActorSystem_LoadPlttRange(arc, 0, CELL_ACTOR_VRAM_SUB, 0x140, 0, 1, disp->heapId);
    disp->res[GTS_NEGOTIATION_RESOURCE_ANIM_FOOTER] = CellActorSystem_LoadCellAnims(arc, 10, 22, disp->heapId);
    disp->res[GTS_NEGOTIATION_RESOURCE_CHAR_SUB] =
        CellActorSystem_LoadChars(arc, 7, FALSE, CELL_ACTOR_VRAM_SUB, disp->heapId);
    disp->res[GTS_NEGOTIATION_RESOURCE_PLTT_SUB] =
        CellActorSystem_LoadPlttRange(arc, 2, CELL_ACTOR_VRAM_SUB, 0x100, 0, 8, disp->heapId);
    disp->res[GTS_NEGOTIATION_RESOURCE_ANIM_SUB] = CellActorSystem_LoadCellAnims(arc, 11, 23, disp->heapId);
    disp->res[GTS_NEGOTIATION_RESOURCE_CHAR_MAIN] =
        CellActorSystem_LoadChars(arc, 7, FALSE, CELL_ACTOR_VRAM_MAIN, disp->heapId);
    disp->res[GTS_NEGOTIATION_RESOURCE_PLTT_MAIN] =
        CellActorSystem_LoadPlttRange(arc, 2, CELL_ACTOR_VRAM_MAIN, 0, 0, 8, disp->heapId);
    disp->res[GTS_NEGOTIATION_RESOURCE_ANIM_MAIN] = CellActorSystem_LoadCellAnims(arc, 11, 23, disp->heapId);
    disp->blinkMain = BlinkPaletteAnim_Create(0, 16, 0, disp->heapId);
    BlinkPaletteAnim_SetPaletteBufferArcTool(disp->blinkMain, arc, 1, 0, 16);
    disp->blinkSub = BlinkPaletteAnim_Create(0, 16, 7, disp->heapId);
    BlinkPaletteAnim_SetPaletteBufferArcTool(disp->blinkSub, arc, 1, 0, 16);
    GFL_ArcToolFree(arc);
    arc = GFL_ArcSystemCreateFileHandle(ARCID_WIFI_UNIONCHAR, disp->heapId);
    for (; i < GTS_NEGOTIATION_AVATAR_COUNT; i++) {
        disp->res[GTS_NEGOTIATION_RESOURCE_CHAR_AVATAR + i] =
            CellActorSystem_LoadChars(arc, 1 + i, FALSE, CELL_ACTOR_VRAM_SUB, disp->heapId);
        disp->res[GTS_NEGOTIATION_RESOURCE_ANIM_AVATAR + i] =
            CellActorSystem_LoadCellAnims(arc, 17 + i * 2, 18 + i * 2, disp->heapId);
    }
    disp->res[GTS_NEGOTIATION_RESOURCE_PLTT_AVATAR] =
        CellActorSystem_LoadPlttRange(arc, 0, CELL_ACTOR_VRAM_SUB, 0, 0, 8, disp->heapId);
    GFL_ArcToolFree(arc);
    G2x_SetBlendAlpha_(REG_DB_BLDCNT_ADDR, GX_BLEND_PLANEMASK_BG0 | GX_BLEND_PLANEMASK_BG2,
                       GX_BLEND_PLANEMASK_BG3 | GX_BLEND_PLANEMASK_OBJ, 15, 9);
}

void GtsNegotiationDisplay_Dummy(GtsNegotiationDisplay *disp, BOOL list) {
}

void GtsNegotiationDisplay_ShowSearchMenu(GtsNegotiationDisplay *disp) {
    ArcTool *arc;

    GtsNegotiationDisplay_Dummy(disp, FALSE);
    arc = GFL_ArcSystemCreateFileHandle(ARCID_GTSNEGO_DISP, disp->heapId);
    GFL_G2DIOLoadNSCRSync(arc, 19, 4, 0, CHAR_POSITION(disp->subChars), 0, FALSE, disp->heapId);
    GFL_G2DIOLoadNSCRSync(arc, 20, 4, 0, CHAR_POSITION(disp->subChars), 0xc0, FALSE, disp->heapId);
    GFL_ArcToolFree(arc);
    GtsNegotiationDisplay_AddArrow(disp, 96, 56, FALSE);
    GtsNegotiationDisplay_AddArrow(disp, 240, 56, TRUE);
    GtsNegotiationDisplay_AddArrow(disp, 120, 96, FALSE);
    GtsNegotiationDisplay_AddArrow(disp, 240, 96, TRUE);
    GtsNegotiationDisplay_AddArrow(disp, 120, 136, FALSE);
    GtsNegotiationDisplay_AddArrow(disp, 240, 136, TRUE);
}

void GtsNegotiationDisplay_HideSearchMenu(GtsNegotiationDisplay *disp) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_GTSNEGO_DISP, disp->heapId);

    GtsNegotiationDisplay_FreeArrows(disp);
    GFL_BGSystemFillScriptArea(6, 0, 0, 0, 32, 32, 17);
    GFL_BGSystemQueueScriptLoad(6);
    GFL_G2DIOLoadNSCRSync(arc, 18, 4, 0, CHAR_POSITION(disp->subChars), 0, FALSE, disp->heapId);
    GFL_BGSystemQueueScriptLoad(4);
    GFL_ArcToolFree(arc);
}

// The touch bar with its return button, its icons in an OBJ palette
void GtsNegotiationDisplay_CreateTouchBar(GtsNegotiationDisplay *disp, u32 objPalette) {
    TouchBarItem items[] = {
        { TOUCHBAR_ICON_RETURN, { 232, 168 } },
    };
    TouchBarSetup setup;

    MI_CpuFill8(&setup, 0, sizeof(TouchBarSetup));
    setup.items = items;
    setup.count = NELEMS(items);
    setup.unit = disp->cellUnit;
    setup.bg = 7;
    setup.bgPalette = 15;
    setup.vramType = CELL_ACTOR_VRAM_BOTH;
    setup.noBg = FALSE;
    setup.objPalette = objPalette;
    disp->touchBar = TouchBar_Create(&setup, disp->heapId);
}

TouchBar *GtsNegotiationDisplay_GetTouchBar(GtsNegotiationDisplay *disp) {
    return disp->touchBar;
}

void GtsNegotiationDisplay_FreeTouchBar(GtsNegotiationDisplay *disp) {
    if (disp->touchBar != NULL) {
        TouchBar_Free(disp->touchBar);
        disp->touchBar = NULL;
    }
}

static void GtsNegotiationDisplay_CreateCursor(GtsNegotiationDisplay *disp) {
    CellActorSetup setup;

    setup.x = 0;
    setup.y = 0;
    setup.sequence = 0;
    setup.priority = 0;
    setup.bgPriority = 2;
    disp->cursor = CellActor_Create(disp->cellUnit, disp->res[GTS_NEGOTIATION_RESOURCE_CHAR_SUB],
                                    disp->res[GTS_NEGOTIATION_RESOURCE_PLTT_SUB],
                                    disp->res[GTS_NEGOTIATION_RESOURCE_ANIM_SUB], &setup, 1, disp->heapId);
    CellActor_SetAutoAnim(disp->cursor, TRUE);
    CellActor_SetVisible(disp->cursor, FALSE);
    CellActor_SetObjMode(disp->cursor, GX_OAM_MODE_XLU);
}

static GtsNegotiationCursorPosition sGtsNegotiationDisplayCursors[] = {
    { 5, 128, 64, 29 },  // GTS_NEGOTIATION_CURSOR_ANYONE
    { 5, 128, 112, 29 }, // GTS_NEGOTIATION_CURSOR_RENDEZVOUS
    { 6, 168, 56, 30 },  // GTS_NEGOTIATION_CURSOR_LEVEL
    { 7, 168, 96, 31 },  // GTS_NEGOTIATION_CURSOR_MY_KIND
    { 7, 168, 136, 31 }, // GTS_NEGOTIATION_CURSOR_WANT_KIND
    { 0, 0, 0, 0 },      // GTS_NEGOTIATION_CURSOR_SEARCH
    { 8, 128, 48, 32 },  // GTS_NEGOTIATION_CURSOR_FRIEND_1
    { 8, 128, 96, 32 },  // GTS_NEGOTIATION_CURSOR_FRIEND_2
    { 8, 128, 144, 32 }, // GTS_NEGOTIATION_CURSOR_FRIEND_3
    { 0, 0, 0, 0 },      // GTS_NEGOTIATION_CURSOR_NONE
};

void GtsNegotiationDisplay_SetCursor(GtsNegotiationDisplay *disp, AppTaskMenuWindow *button, int cursor) {
    CellActorPosition pos;

    switch (cursor) {
    case GTS_NEGOTIATION_CURSOR_NONE:
        CellActor_SetVisible(disp->cursor, FALSE);
        return;
    case GTS_NEGOTIATION_CURSOR_SEARCH:
        CellActor_SetVisible(disp->cursor, FALSE);
        if (button != NULL) {
            AppTaskMenuWindow_SetActive(button, TRUE);
        }
        return;
    case GTS_NEGOTIATION_CURSOR_LEVEL:
    case GTS_NEGOTIATION_CURSOR_MY_KIND:
    case GTS_NEGOTIATION_CURSOR_WANT_KIND:
    case GTS_NEGOTIATION_CURSOR_FRIEND_1:
    case GTS_NEGOTIATION_CURSOR_FRIEND_2:
    case GTS_NEGOTIATION_CURSOR_FRIEND_3:
        if (button != NULL) {
            AppTaskMenuWindow_SetActive(button, FALSE);
        }
        break;
    }
    pos.x = sGtsNegotiationDisplayCursors[cursor].x;
    pos.y = sGtsNegotiationDisplayCursors[cursor].y;
    CellActor_SetSurfacePosition(disp->cursor, &pos, 1);
    CellActor_SetSequence(disp->cursor, sGtsNegotiationDisplayCursors[cursor].anim);
    CellActor_SetVisible(disp->cursor, TRUE);
}

BOOL GtsNegotiationDisplay_PressCursor(GtsNegotiationDisplay *disp, int cursor) {
    if (disp->cursor == NULL) {
        return FALSE;
    }
    CellActor_SetSequence(disp->cursor, sGtsNegotiationDisplayCursors[cursor].pressAnim);
    return TRUE;
}

BOOL GtsNegotiationDisplay_IsCursorPressDone(GtsNegotiationDisplay *disp) {
    if (disp->cursor == NULL) {
        return FALSE;
    }
    if (CellActor_GetSequence(disp->cursor) >= 29) {
        if (!CellActor_IsAnimActive(disp->cursor)) {
            return TRUE;
        }
        return FALSE;
    }
    return FALSE;
}

// Adds an arrow of the search's settings, pointing left or right
static void GtsNegotiationDisplay_AddArrow(GtsNegotiationDisplay *disp, int x, int y, BOOL right) {
    int i;

    for (i = 0; i < GTS_NEGOTIATION_ARROW_COUNT; i++) {
        if (disp->arrows[i] == NULL) {
            CellActorSetup setup;

            setup.x = x;
            setup.y = y;
            setup.sequence = right ? 2 : 0;
            setup.priority = 0;
            setup.bgPriority = 1;
            disp->arrows[i] = CellActor_Create(disp->cellUnit, disp->res[GTS_NEGOTIATION_RESOURCE_CHAR_SUB],
                                               disp->res[GTS_NEGOTIATION_RESOURCE_PLTT_SUB],
                                               disp->res[GTS_NEGOTIATION_RESOURCE_ANIM_SUB], &setup, 1, disp->heapId);
            CellActor_SetAutoAnim(disp->arrows[i], TRUE);
            CellActor_SetVisible(disp->arrows[i], TRUE);
            return;
        }
    }
}

void GtsNegotiationDisplay_FreeArrows(GtsNegotiationDisplay *disp) {
    int i;

    for (i = 0; i < GTS_NEGOTIATION_ARROW_COUNT; i++) {
        if (disp->arrows[i] != NULL) {
            CellActor_Delete(disp->arrows[i]);
            disp->arrows[i] = NULL;
        }
    }
}

// Plays an arrow's animation of a press: the one after its own
void GtsNegotiationDisplay_PressArrow(GtsNegotiationDisplay *disp, int arrow) {
    int sequence = CellActor_GetSequence(disp->arrows[arrow]);
    int pressed = 1;

    if (sequence >= 2) {
        pressed = 3;
    }
    CellActor_SetSequence(disp->arrows[arrow], pressed);
    CellActor_SetAutoAnim(disp->arrows[arrow], TRUE);
}

void GtsNegotiationDisplay_ShowFriendList(GtsNegotiationDisplay *disp, BOOL scrollable) {
    ArcTool *arc;

    GtsNegotiationDisplay_FreeTouchBar(disp);
    GtsNegotiationDisplay_CreateTouchBar(disp, 8);
    GtsNegotiationDisplay_Dummy(disp, TRUE);
    arc = GFL_ArcSystemCreateFileHandle(ARCID_GTSNEGO_DISP, disp->heapId);
    disp->listScreenFile = GFL_G2DIOReadNSCRArc(arc, 21, FALSE, &disp->listScreen, disp->heapId);
    GFL_G2DIOLoadArcNCLR(arc, 0, PALTYPE_SUB_OBJ, 0, 0x140, 0x20, disp->heapId);
    GFL_ArcToolFree(arc);
    arc = GFL_ArcSystemCreateFileHandle(ARCID_WIFI_UNIONCHAR, disp->heapId);
    GFL_G2DIOLoadArcNCLR(arc, 0, PALTYPE_SUB_OBJ, 0, 0, 0x100, disp->heapId);
    GFL_ArcToolFree(arc);
    GtsNegotiationDisplay_CreateListFooter(disp);
    GtsNegotiationDisplay_CreateListActors(disp, scrollable);
    disp->scrollPending = TRUE;
}

void GtsNegotiationDisplay_FreeListScreen(GtsNegotiationDisplay *disp) {
    if (disp->listScreenFile != NULL) {
        GFL_HeapFree(disp->listScreenFile);
        disp->listScreenFile = NULL;
    }
}

// Draws a row of the list of people on BG 4
static void GtsNegotiationDisplay_DrawListRow(GtsNegotiationDisplay *disp, int row) {
    u16 *tiles = (u16 *)disp->listScreen->rawData;
    u16 base = CHAR_POSITION(disp->subChars);
    int i = 0;
    int x;
    int y;

    for (y = 0; y < GTS_NEGOTIATION_LIST_ROW_HEIGHT; y++) {
        for (x = 0; x < 32; x++) {
            GFL_BGSystemSetScriptTile(4, x, y + row * GTS_NEGOTIATION_LIST_ROW_HEIGHT, base + tiles[i]);
            i++;
        }
    }
}

// Clears a row of the list, with the tile at the row's top right corner
static void GtsNegotiationDisplay_ClearListRow(GtsNegotiationDisplay *disp, int row) {
    u16 *tiles = (u16 *)disp->listScreen->rawData;
    u16 base = CHAR_POSITION(disp->subChars);
    int x;
    int y;

    for (y = 0; y < GTS_NEGOTIATION_LIST_ROW_HEIGHT; y++) {
        for (x = 0; x < 32; x++) {
            GFL_BGSystemSetScriptTile(4, x, y + row * GTS_NEGOTIATION_LIST_ROW_HEIGHT, tiles[31] + base);
        }
    }
}

// Draws the rows of the list that have a person, from the person at top
void GtsNegotiationDisplay_DrawListRows(GtsNegotiationDisplay *disp, GameData *gameData, int top) {
    int i;

    for (i = 0; i < GTS_NEGOTIATION_LIST_ROWS; i++) {
        if (GtsNegotiation_GetFriend(gameData, top + i) != NULL) {
            GtsNegotiationDisplay_DrawListRow(disp, i);
        } else {
            GtsNegotiationDisplay_ClearListRow(disp, i);
        }
    }
    GFL_BGSystemQueueScriptLoad(4);
}

void GtsNegotiationDisplay_LeaveFriendList(GtsNegotiationDisplay *disp) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_GTSNEGO_DISP, disp->heapId);
    int i;

    for (i = 0; i < GTS_NEGOTIATION_LIST_ROWS; i++) {
        if (disp->friendIcons[i] != NULL) {
            CellActor_Delete(disp->friendIcons[i]);
            disp->friendIcons[i] = NULL;
        }
    }
    GtsNegotiationDisplay_FreeTouchBar(disp);
    GtsNegotiationDisplay_CreateTouchBar(disp, 0);
    GtsNegotiationDisplay_FreeListFooter(disp);
    GFL_ArcToolFree(arc);
}

void GtsNegotiationDisplay_HideFriendList(GtsNegotiationDisplay *disp) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_GTSNEGO_DISP, disp->heapId);

    GtsNegotiationDisplay_FreeListScreen(disp);
    GtsNegotiationDisplay_FreeListActors(disp);
    GFL_BGSystemFillScriptArea(6, 0, 0, 0, 32, 32, 17);
    GFL_BGSystemQueueScriptLoad(6);
    GFL_G2DIOLoadArcNCLR(arc, 2, PALTYPE_SUB_OBJ, 0, 0x100, 0x100, disp->heapId);
    GFL_G2DIOLoadNSCRSync(arc, 18, 4, 0, CHAR_POSITION(disp->subChars), 0, FALSE, disp->heapId);
    GFL_BGSystemQueueScriptLoad(4);
    GFL_ArcToolFree(arc);
}

int GtsNegotiationDisplay_ScrollDown(GtsNegotiationDisplay *disp, GtsNegotiationScroll *scroll) {
    int result = GTS_NEGOTIATION_SCROLL_NONE;

    if (scroll->cursor < GTS_NEGOTIATION_LIST_SHOWN - 1 && scroll->cursor < scroll->count - 1) {
        scroll->cursor++;
        return GTS_NEGOTIATION_SCROLL_CURSOR;
    }
    if (scroll->cursor == GTS_NEGOTIATION_LIST_SHOWN - 1 && scroll->top + GTS_NEGOTIATION_LIST_SHOWN < scroll->count) {
        scroll->top++;
        result = GTS_NEGOTIATION_SCROLL_LIST;
    }
    return result;
}

int GtsNegotiationDisplay_ScrollUp(GtsNegotiationDisplay *disp, GtsNegotiationScroll *scroll) {
    int result = GTS_NEGOTIATION_SCROLL_NONE;

    if (scroll->cursor > 0) {
        scroll->cursor--;
        return GTS_NEGOTIATION_SCROLL_CURSOR;
    }
    if (scroll->cursor == 0 && scroll->top != 0) {
        scroll->top--;
        result = GTS_NEGOTIATION_SCROLL_LIST;
    }
    return result;
}

// Puts the cursor on a row of the list that has a person
void GtsNegotiationDisplay_SetScrollCursor(GtsNegotiationDisplay *disp, GtsNegotiationScroll *scroll, u32 row) {
    if (row < scroll->count) {
        scroll->cursor = row;
    }
    if (scroll->cursor > GTS_NEGOTIATION_LIST_SHOWN - 1) {
        scroll->cursor = GTS_NEGOTIATION_LIST_SHOWN - 1;
    }
}

static void GtsNegotiationDisplay_CreateListFooter(GtsNegotiationDisplay *disp) {
    CellActorSetup setup;

    setup.x = 128;
    setup.y = 200;
    setup.sequence = 0;
    setup.priority = 1;
    setup.bgPriority = 1;
    disp->listFooter = CellActor_Create(disp->cellUnit, disp->res[GTS_NEGOTIATION_RESOURCE_CHAR_FOOTER],
                                        disp->res[GTS_NEGOTIATION_RESOURCE_PLTT_FOOTER],
                                        disp->res[GTS_NEGOTIATION_RESOURCE_ANIM_FOOTER], &setup, 1, disp->heapId);
    CellActor_SetAutoAnim(disp->listFooter, TRUE);
    CellActor_SetVisible(disp->listFooter, TRUE);
}

void GtsNegotiationDisplay_FreeListFooter(GtsNegotiationDisplay *disp) {
    if (disp->listFooter != NULL) {
        CellActor_Delete(disp->listFooter);
    }
    disp->listFooter = NULL;
}

// The list's actors, without the knob when the list does not scroll
static void GtsNegotiationDisplay_CreateListActors(GtsNegotiationDisplay *disp, BOOL scrollable) {
    CellActorSetup setup;
    u16 xs[] = { 250, 250, 128 };
    u16 ys[] = { 96, 96, 16 };
    u16 sequences[] = { 4, 10, 9 };
    u16 bgPriorities[] = { 1, 1, 1 };
    int i;

    for (i = 0; i < GTS_NEGOTIATION_LIST_ACTOR_COUNT; i++) {
        if (!scrollable && i == GTS_NEGOTIATION_LIST_ACTOR_KNOB) {
            continue;
        }
        setup.x = xs[i];
        setup.y = ys[i];
        setup.sequence = sequences[i];
        setup.priority = i;
        setup.bgPriority = bgPriorities[i];
        disp->listActors[i] = CellActor_Create(disp->cellUnit, disp->res[GTS_NEGOTIATION_RESOURCE_CHAR_SUB],
                                               disp->res[GTS_NEGOTIATION_RESOURCE_PLTT_SUB],
                                               disp->res[GTS_NEGOTIATION_RESOURCE_ANIM_SUB], &setup, 1, disp->heapId);
        CellActor_SetAutoAnim(disp->listActors[i], TRUE);
        CellActor_SetVisible(disp->listActors[i], TRUE);
    }
}

void GtsNegotiationDisplay_FreeListActors(GtsNegotiationDisplay *disp) {
    int i;

    for (i = 0; i < GTS_NEGOTIATION_LIST_ACTOR_COUNT; i++) {
        if (disp->listActors[i] != NULL) {
            CellActor_Delete(disp->listActors[i]);
            disp->listActors[i] = NULL;
        }
    }
}

void GtsNegotiationDisplay_SetKnobAnimating(GtsNegotiationDisplay *disp, BOOL animating) {
    if (disp->listActors[GTS_NEGOTIATION_LIST_ACTOR_KNOB] != NULL) {
        CellActor_RestartAnim(disp->listActors[GTS_NEGOTIATION_LIST_ACTOR_KNOB]);
        CellActor_SetAutoAnim(disp->listActors[GTS_NEGOTIATION_LIST_ACTOR_KNOB], animating);
    }
}

void GtsNegotiationDisplay_StartListScroll(GtsNegotiationDisplay *disp, int dir) {
    disp->listScrollDirection = dir;
    if (dir == GTS_NEGOTIATION_LIST_UP) {
        disp->listScrollTarget = disp->listScroll + GTS_NEGOTIATION_LIST_ROW_HEIGHT * 8;
    } else if (dir == GTS_NEGOTIATION_LIST_DOWN) {
        disp->listScrollTarget = disp->listScroll - GTS_NEGOTIATION_LIST_ROW_HEIGHT * 8;
    }
}

void GtsNegotiationDisplay_StopListScroll(GtsNegotiationDisplay *disp) {
    disp->listScrollDirection = GTS_NEGOTIATION_LIST_STILL;
}

// Once the list has scrolled a row, the scroll goes back, for the caller to move the rows instead
int GtsNegotiationDisplay_UpdateListScroll(GtsNegotiationDisplay *disp, int *done) {
    int i;

    if (disp->listScrollDirection == GTS_NEGOTIATION_LIST_UP) {
        disp->listScroll += GTS_NEGOTIATION_LIST_SCROLL_SPEED;
        if (disp->listScrollTarget == disp->listScroll) {
            *done = disp->listScrollDirection;
            disp->listScrollDirection = GTS_NEGOTIATION_LIST_STILL;
            disp->listScroll -= GTS_NEGOTIATION_LIST_ROW_HEIGHT * 8;
        }
        for (i = 0; i < GTS_NEGOTIATION_LIST_ROWS; i++) {
            GtsNegotiationDisplay_MoveFriendIcon(disp, i, -GTS_NEGOTIATION_LIST_SCROLL_SPEED);
        }
        disp->scrollPending = TRUE;
    }
    if (disp->listScrollDirection == GTS_NEGOTIATION_LIST_DOWN) {
        disp->listScroll -= GTS_NEGOTIATION_LIST_SCROLL_SPEED;
        if (disp->listScrollTarget == disp->listScroll) {
            *done = disp->listScrollDirection;
            disp->listScrollDirection = GTS_NEGOTIATION_LIST_STILL;
            disp->listScroll += GTS_NEGOTIATION_LIST_ROW_HEIGHT * 8;
        }
        for (i = 0; i < GTS_NEGOTIATION_LIST_ROWS; i++) {
            GtsNegotiationDisplay_MoveFriendIcon(disp, i, GTS_NEGOTIATION_LIST_SCROLL_SPEED);
        }
        disp->scrollPending = TRUE;
    }
    return disp->listScrollDirection;
}

// Moves the people's icons a row up or down
void GtsNegotiationDisplay_MoveFriendIcons(GtsNegotiationDisplay *disp, BOOL up) {
    int dir = 1;
    int i;

    if (up) {
        dir = -1;
    }
    for (i = 0; i < GTS_NEGOTIATION_LIST_ROWS; i++) {
        GtsNegotiationDisplay_MoveFriendIcon(disp, i, dir * (GTS_NEGOTIATION_LIST_ROW_HEIGHT * 8));
    }
}

void GtsNegotiationDisplay_ResetList(GtsNegotiationDisplay *disp) {
    GFL_BGSystemMoveBG(4, BG_MOVE_SET_Y, 0);
    GFL_BGSystemMoveBG(6, BG_MOVE_SET_Y, 0);
    GFL_BGSystemFillScriptArea(1, 0, 0, 0, 32, 32, 17);
    GFL_BGSystemLoadScript(1);
}

// Creates the icon of a row of the list, hidden, with a trainer's look
void GtsNegotiationDisplay_CreateFriendIcon(GtsNegotiationDisplay *disp, int row, int avatar) {
    CellActorSetup setup;

    if (disp->friendIcons[row] != NULL) {
        CellActor_Delete(disp->friendIcons[row]);
    }
    setup.x = 0;
    setup.y = 0;
    setup.sequence = 1;
    setup.priority = 10;
    setup.bgPriority = 2;
    disp->friendIcons[row] =
        CellActor_Create(disp->cellUnit, disp->res[GTS_NEGOTIATION_RESOURCE_CHAR_AVATAR + avatar],
                         disp->res[GTS_NEGOTIATION_RESOURCE_PLTT_AVATAR],
                         disp->res[GTS_NEGOTIATION_RESOURCE_ANIM_AVATAR + avatar], &setup, 1, disp->heapId);
    CellActor_SetAutoAnim(disp->friendIcons[row], TRUE);
    CellActor_SetVisible(disp->friendIcons[row], FALSE);
}

void GtsNegotiationDisplay_ShowFriendIcon(GtsNegotiationDisplay *disp, int row, int x, int y) {
    if (row < GTS_NEGOTIATION_LIST_ROWS) {
        CellActorPosition pos;

        pos.x = x;
        pos.y = y;
        CellActor_SetSurfacePosition(disp->friendIcons[row], &pos, 1);
        CellActor_SetVisible(disp->friendIcons[row], TRUE);
    }
}

// The icon of a person in a row of the list, the second row being the first on the screen
void GtsNegotiationDisplay_SetFriendIcon(GtsNegotiationDisplay *disp, PlayerInfo *friend, int row) {
    if (friend != NULL) {
        GtsNegotiationDisplay_CreateFriendIcon(disp, row, PlayerInfo_GetUnionView(friend));
        GtsNegotiationDisplay_ShowFriendIcon(disp, row, 16, -(GTS_NEGOTIATION_LIST_ROW_HEIGHT * 8) * (1 - row));
    }
}

void GtsNegotiationDisplay_MoveFriendIcon(GtsNegotiationDisplay *disp, int row, int y) {
    if (disp->friendIcons[row] != NULL) {
        CellActorPosition pos;

        CellActor_GetSurfacePosition(disp->friendIcons[row], &pos, 1);
        pos.y += y;
        CellActor_SetSurfacePosition(disp->friendIcons[row], &pos, 1);
    }
}

void GtsNegotiationDisplay_ShiftFriendIconsUp(GtsNegotiationDisplay *disp, PlayerInfo *friend) {
    if (friend != NULL) {
        int i;

        if (disp->friendIcons[0] != NULL) {
            CellActor_Delete(disp->friendIcons[0]);
        }
        for (i = 0; i < GTS_NEGOTIATION_LIST_ROWS - 1; i++) {
            disp->friendIcons[i] = disp->friendIcons[i + 1];
        }
        disp->friendIcons[GTS_NEGOTIATION_LIST_ROWS - 1] = NULL;
        GtsNegotiationDisplay_SetFriendIcon(disp, friend, GTS_NEGOTIATION_LIST_ROWS - 1);
    }
}

void GtsNegotiationDisplay_ShiftFriendIconsDown(GtsNegotiationDisplay *disp, PlayerInfo *friend) {
    if (friend != NULL) {
        int i;

        if (disp->friendIcons[GTS_NEGOTIATION_LIST_ROWS - 1] != NULL) {
            CellActor_Delete(disp->friendIcons[GTS_NEGOTIATION_LIST_ROWS - 1]);
        }
        for (i = GTS_NEGOTIATION_LIST_ROWS - 1; i > 0; i--) {
            disp->friendIcons[i] = disp->friendIcons[i - 1];
        }
        disp->friendIcons[0] = NULL;
        GtsNegotiationDisplay_SetFriendIcon(disp, friend, 0);
    }
}

void GtsNegotiationDisplay_SetFriendIcons(GtsNegotiationDisplay *disp, GameData *gameData, int top) {
    int i;

    for (i = 0; i < GTS_NEGOTIATION_LIST_ROWS; i++) {
        if (i + top >= 0) {
            PlayerInfo *friend = GtsNegotiation_GetFriend(gameData, i + top);

            if (friend != NULL) {
                GtsNegotiationDisplay_SetFriendIcon(disp, friend, i);
            }
        }
    }
}

// How far down the scroll bar the knob is for a position of count
static int GtsNegotiationDisplay_GetKnobY(GtsNegotiationDisplay *disp, int pos, int count) {
    if (pos == 0) {
        return 0;
    }
    if (pos == count - 1) {
        return GTS_NEGOTIATION_KNOB_RANGE;
    }
    return pos * GTS_NEGOTIATION_KNOB_RANGE / (count - 1);
}

// The first row of the list for the knob at y
static int GtsNegotiationDisplay_GetKnobPosition(GtsNegotiationDisplay *disp, int y, int count) {
    float pos = y - GTS_NEGOTIATION_KNOB_TOP;
    float range = GTS_NEGOTIATION_KNOB_RANGE;

    if (count <= GTS_NEGOTIATION_LIST_SHOWN) {
        return 0;
    }
    pos = pos / (range / (count - 2));
    if (pos >= count - 2) {
        pos = count - 3;
    }
    return pos;
}

void GtsNegotiationDisplay_SetKnob(GtsNegotiationDisplay *disp, int pos, int count) {
    if (disp->listActors[GTS_NEGOTIATION_LIST_ACTOR_KNOB] != NULL) {
        CellActorPosition knob;

        CellActor_GetSurfacePosition(disp->listActors[GTS_NEGOTIATION_LIST_ACTOR_KNOB], &knob, 1);
        knob.y = GtsNegotiationDisplay_GetKnobY(disp, pos, count) + GTS_NEGOTIATION_KNOB_TOP;
        CellActor_SetSurfacePosition(disp->listActors[GTS_NEGOTIATION_LIST_ACTOR_KNOB], &knob, 1);
    }
}

int GtsNegotiationDisplay_DragKnob(GtsNegotiationDisplay *disp, int y, int count) {
    int pos = 0;

    if (disp->listActors[GTS_NEGOTIATION_LIST_ACTOR_KNOB] != NULL) {
        CellActorPosition knob;

        CellActor_GetSurfacePosition(disp->listActors[GTS_NEGOTIATION_LIST_ACTOR_KNOB], &knob, 1);
        knob.y = y;
        CellActor_SetSurfacePosition(disp->listActors[GTS_NEGOTIATION_LIST_ACTOR_KNOB], &knob, 1);
        pos = GtsNegotiationDisplay_GetKnobPosition(disp, y, count);
    }
    return pos;
}

// The search's trainer cycles through the looks, a sequence each
static void GtsNegotiationDisplay_OnSearchAnimEnd(u32 param, fx32 frame) {
    GtsNegotiationDisplay *disp = (GtsNegotiationDisplay *)param;
    u16 sequence = CellActor_GetSequence(disp->searchActors[1]) + 1;

    if (sequence > 26) {
        sequence = 11;
    }
    CellActor_SetSequence(disp->searchActors[1], sequence);
}

static void GtsNegotiationDisplay_CreateSearchActors(GtsNegotiationDisplay *disp) {
    CellActorSetup setup;
    CellActorCallback callback;

    setup.x = 128;
    setup.y = 52;
    setup.sequence = 27;
    setup.priority = 2;
    setup.bgPriority = 1;
    disp->searchActors[0] = CellActor_Create(disp->cellUnit, disp->res[GTS_NEGOTIATION_RESOURCE_CHAR_MAIN],
                                             disp->res[GTS_NEGOTIATION_RESOURCE_PLTT_MAIN],
                                             disp->res[GTS_NEGOTIATION_RESOURCE_ANIM_MAIN], &setup, 0, disp->heapId);
    CellActor_SetAutoAnim(disp->searchActors[0], TRUE);
    CellActor_SetVisible(disp->searchActors[0], TRUE);
    setup.sequence = 11;
    setup.priority = 1;
    disp->searchActors[1] = CellActor_Create(disp->cellUnit, disp->res[GTS_NEGOTIATION_RESOURCE_CHAR_MAIN],
                                             disp->res[GTS_NEGOTIATION_RESOURCE_PLTT_MAIN],
                                             disp->res[GTS_NEGOTIATION_RESOURCE_ANIM_MAIN], &setup, 0, disp->heapId);
    CellActor_SetAutoAnim(disp->searchActors[1], TRUE);
    CellActor_SetVisible(disp->searchActors[1], TRUE);
    callback.type = CELL_ACTOR_CALLBACK_LAST_FRAME;
    callback.param = (u32)disp;
    callback.func = GtsNegotiationDisplay_OnSearchAnimEnd;
    CellActor_SetAnimCallback(disp->searchActors[1], &callback);
    GFL_BGSystemSetEnabledBGsA(GX_PLANEMASK_ALL);
}

static void GtsNegotiationDisplay_FreeSearchActors(GtsNegotiationDisplay *disp) {
    CellActor_SetVisible(disp->searchActors[0], FALSE);
    CellActor_Delete(disp->searchActors[0]);
    CellActor_SetVisible(disp->searchActors[1], FALSE);
    CellActor_Delete(disp->searchActors[1]);
}

// Stops the search's trainer on the partner's look
void GtsNegotiationDisplay_ShowPartner(GtsNegotiationDisplay *disp, int avatar) {
    int sequences[GTS_NEGOTIATION_AVATAR_COUNT] = { 0, 6, 8, 12, 14, 3, 4, 10, 11, 1, 13, 5, 7, 9, 15, 2 };
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_GTSNEGO_DISP, disp->heapId);

    GFL_G2DIOLoadNSCRSync(arc, 15, 0, 0, CHAR_POSITION(disp->mainChars), 0, FALSE, disp->heapId);
    GFL_ArcToolFree(arc);
    CellActor_SetAutoAnim(disp->searchActors[1], FALSE);
    CellActor_SetSequence(disp->searchActors[1], sequences[avatar] + 11);
    CellActor_SetAnimFrame(disp->searchActors[1], 4);
    CellActor_SetSequence(disp->searchActors[0], 28);
    GFL_BGSystemQueueScriptLoad(0);
    disp->topScroll = 0;
    disp->topScrolling = FALSE;
}

void GtsNegotiationDisplay_ShowSearching(GtsNegotiationDisplay *disp) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_GTSNEGO_DISP, disp->heapId);

    GFL_G2DIOLoadNSCRSync(arc, 14, 2, 0, CHAR_POSITION(disp->mainChars), 0, FALSE, disp->heapId);
    GFL_G2DIOLoadNSCRSync(arc, 13, 0, 0, CHAR_POSITION(disp->mainChars), 0, FALSE, disp->heapId);
    GFL_G2DIOLoadNSCRSync(arc, 16, 3, 0, CHAR_POSITION(disp->mainChars), 0, FALSE, disp->heapId);
    GFL_ArcToolFree(arc);
    GtsNegotiationDisplay_CreateSearchActors(disp);
    GFL_BGSystemQueueScriptLoad(2);
    GFL_BGSystemQueueScriptLoad(0);
    GFL_BGSystemQueueScriptLoad(3);
    disp->topScroll = 0;
    disp->topScrolling = TRUE;
}

static void GtsNegotiationDisplay_UpdateTopScroll(GtsNegotiationDisplay *disp) {
    if (disp->topScrolling) {
        GFL_BGSystemMoveBG(2, BG_MOVE_SET_Y, disp->topScroll);
        disp->topScroll++;
    }
}

void GtsNegotiationDisplay_Reset(GtsNegotiationDisplay *disp) {
    ArcTool *arc;
    int i;

    for (i = 0; i < GTS_NEGOTIATION_LIST_ROWS; i++) {
        if (disp->friendIcons[i] != NULL) {
            CellActor_SetVisible(disp->friendIcons[i], FALSE);
            CellActor_Delete(disp->friendIcons[i]);
            disp->friendIcons[i] = NULL;
        }
    }
    GtsNegotiationDisplay_FreeListFooter(disp);
    GtsNegotiationDisplay_FreeListScreen(disp);
    GtsNegotiationDisplay_FreeSearchActors(disp);
    GtsNegotiationDisplay_FreeListActors(disp);
    GtsNegotiationDisplay_FreeArrows(disp);
    arc = GFL_ArcSystemCreateFileHandle(ARCID_GTSNEGO_DISP, disp->heapId);
    GFL_G2DIOLoadNSCRSync(arc, 12, 0, 0, CHAR_POSITION(disp->mainChars), 0, FALSE, disp->heapId);
    GFL_G2DIOLoadNSCRSync(arc, 18, 4, 0, CHAR_POSITION(disp->subChars), 0, FALSE, disp->heapId);
    GFL_G2DIOLoadArcNCLR(arc, 2, PALTYPE_SUB_OBJ, 0, 0x100, 0x100, disp->heapId);
    GFL_ArcToolFree(arc);
    GtsNegotiationDisplay_FreeTouchBar(disp);
    GtsNegotiationDisplay_CreateTouchBar(disp, 0);
    GFL_BGSystemSetBGEnabled(2, FALSE);
    GFL_BGSystemQueueScriptLoad(0);
    GFL_BGSystemSetBGEnabled(3, FALSE);
    disp->topScroll = 0;
    disp->topScrolling = FALSE;
}
