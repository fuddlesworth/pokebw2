#include "types.h"
#include "constants/arc.h"
#include "constants/pokemon.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_fade.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_key.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/input/input_ui.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/task/task_proc_system.h"
#include "gfl/task/task_tcb.h"
#include "nitro/gx.h"
#include "system/player/player_my_status.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_print_system.h"
#include "tournament/battle_subway/battle_subway_subway_map.h"

// The process that shows the subway map

#define BG_MAIN_MAP 1
#define BG_MAIN_STATIONS 2
#define BG_SUB_MAP 4

// The steps of the process
enum {
    STEP_START,
    STEP_WAIT_FADE_IN,
    STEP_WAIT_INPUT,
    STEP_WAIT_FADE_OUT,
    STEP_END,
};

typedef struct {
    u32 bg;
    BGSetup setup;
    u32 mode;
    u32 enabled;
} SubwayMapBGSetup;

typedef struct {
    u16 heapId;
    SubwayMapParam *param;
    SubwayMapGraphic *graphic;
    Font *font;
    PrintQueue *printQueue;
    TCB *vblankTask;
} SubwayMapWork;

static BOOL SubwayMap_Init(GameProc *proc, u32 *state, void *param, void *work);
static BOOL SubwayMap_Exit(GameProc *proc, u32 *state, void *param, void *work);
static BOOL SubwayMap_Main(GameProc *proc, u32 *state, void *param, void *work);
static void SubwayMap_VBlank(TCB *tcb, void *data);
static void SubwayMap_LoadGraphics(SubwayMapWork *work);
static void SubwayMap_Unused(SubwayMapWork *work);

const GameProcFunctions SUBWAY_MAP_PROC_FUNCTIONS = { SubwayMap_Init, SubwayMap_Main, SubwayMap_Exit };

static const SubwayMapBGSetup sSubBGSetups[1] = {
    { BG_SUB_MAP,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x8000), GX_BG_CHARBASE(0x0000), 0x8000,
        GX_BG_EXTPLTT_01, 0, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT,
      TRUE },
};

static BOOL SubwayMap_Init(GameProc *proc, u32 *state, void *param, void *data) {
    SubwayMapWork *work;
    ArcTool *arc;
    HeapID heapId;
    u32 palette;
    int i;

    GFL_HeapCreateChild(HEAPID_USER, HEAPID_SUBWAY_MAP, 0x30000);
    work = GFL_ProcInitSubsystem(proc, sizeof(SubwayMapWork), HEAPID_SUBWAY_MAP);
    MI_CpuFill8(work, 0, sizeof(SubwayMapWork));
    work->heapId = HEAPID_SUBWAY_MAP;
    work->param = param;
    work->graphic = SubwayMapGraphic_Create(1, work->heapId);
    work->font = GFL_FontCreate(ARCID_FONT, 0, 0, 0, work->heapId);
    work->printQueue = PrintQueue_CreateDefault(work->heapId);
    GFL_BGSystemSetBGPriority(1, 1);
    GFL_BGSystemSetBGPriority(2, 0);
    work->vblankTask = GFL_VBlankTCBAdd(SubwayMap_VBlank, work, 1);
    SubwayMap_LoadGraphics(work);
    G2S_BlendNone();
    GXS_SetVisibleWnd(GX_WNDMASK_NONE);
    GXS_DispOn();
    GFL_BGSystemDisableAllB();
    GXS_SetGraphicsMode(GX_BGMODE_0);
    GFL_BGSystemDisableBGsB();
    for (i = 0; i < NELEMS(sSubBGSetups); i++) {
        GFL_BGSystemCreateBG(sSubBGSetups[i].bg, &sSubBGSetups[i].setup, sSubBGSetups[i].mode);
        GFL_BGSystemClearBG(sSubBGSetups[i].bg);
        GFL_BGSystemSetBGEnabled(sSubBGSetups[i].bg, sSubBGSetups[i].enabled);
    }
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_OBJ, TRUE);
    heapId = work->heapId;
    palette = TRUE;
    if (work->param->playerInfo->gender != GENDER_FEMALE) {
        palette = FALSE;
    }
    arc = GFL_ArcSystemCreateFileHandle(ARCID_C_GEAR, heapId);
    GFL_G2DIOLoadArcNCLRDefault(arc, palette, PALTYPE_SUB_BG, 0, 0, heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, 2, BG_SUB_MAP, 0, 0, FALSE, heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 3, BG_SUB_MAP, 0, 0, FALSE, heapId);
    GFL_ArcToolFree(arc);
    GFL_BGSystemLoadScript(BG_SUB_MAP);
    GFL_FadeSet(FADE_ENGINE_A_BLACK | FADE_ENGINE_B_BLACK, 16, 0, 0);
    GFL_NetSetIconScreen(FALSE, work->heapId);
    return TRUE;
}

static BOOL SubwayMap_Exit(GameProc *proc, u32 *state, void *param, void *data) {
    SubwayMapWork *work = data;
    int i;

    for (i = 0; i < NELEMS(sSubBGSetups); i++) {
        GFL_BGSystemReleaseBG(sSubBGSetups[i].bg);
    }
    G2S_BlendNone();
    GXS_SetVisibleWnd(GX_WNDMASK_NONE);
    SubwayMap_Unused(work);
    GFL_TCBRemove(work->vblankTask);
    PrintQueue_Clear(work->printQueue);
    PrintQueue_Free(work->printQueue);
    GFL_FontFree(work->font);
    SubwayMapGraphic_Free(work->graphic);
    GFL_ProcReleaseSubsystem(proc);
    GFL_HeapDelete(HEAPID_SUBWAY_MAP);
    return TRUE;
}

static BOOL SubwayMap_Main(GameProc *proc, u32 *state, void *param, void *data) {
    SubwayMapWork *work = data;
    BOOL done;
    u32 x;
    u32 y;

    switch (*state) {
    case STEP_START:
        *state = STEP_WAIT_FADE_IN;
        break;
    case STEP_WAIT_FADE_IN:
        if (!GFL_FadeIsRunning()) {
            *state = STEP_WAIT_INPUT;
        }
        break;
    case STEP_WAIT_INPUT:
        done = FALSE;
        if (GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) {
            GCTX_HIDSetUsingTouch(FALSE);
            done = TRUE;
        } else if (GFL_HIDGetTouchPressedPoint(&x, &y)) {
            done = TRUE;
            GCTX_HIDSetUsingTouch(TRUE);
        }
        if (done) {
            *state = STEP_WAIT_FADE_OUT;
            GFL_FadeSet(FADE_ENGINE_A_BLACK | FADE_ENGINE_B_BLACK, 0, 16, 0);
        }
        break;
    case STEP_WAIT_FADE_OUT:
        if (!GFL_FadeIsRunning()) {
            *state = STEP_END;
        }
        break;
    case STEP_END:
        return TRUE;
    }
    PrintQueue_Main(work->printQueue);
    SubwayMapGraphic_Update(work->graphic);
    return FALSE;
}

static void SubwayMap_VBlank(TCB *tcb, void *data) {
}

static void SubwayMap_LoadGraphics(SubwayMapWork *data) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_SUBWAY_MAP, data->heapId);

    GFL_G2DIOLoadArcNCLRDefault(arc, 0, PALTYPE_MAIN_BG, 0, 0, data->heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, 1, BG_MAIN_MAP, 0, 0, FALSE, data->heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 2, BG_MAIN_MAP, 0, 0, FALSE, data->heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 3, BG_MAIN_STATIONS, 0, 0, FALSE, data->heapId);
    GFL_ArcToolFree(arc);
    GFL_BGSystemLoadScript(BG_MAIN_MAP);
    GFL_BGSystemLoadScript(BG_MAIN_STATIONS);
}

static void SubwayMap_Unused(SubwayMapWork *data) {
}
