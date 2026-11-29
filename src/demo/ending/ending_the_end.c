#include "types.h"
#include "constants/arc.h"
#include "constants/version.h"
#include "demo/ending/ending_the_end.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_fade.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_key.h"
#include "gfl/task/task_proc_system.h"
#include "gfl/task/task_tcb.h"
#include "nitro/gx.h"
#include "system/game/game_version.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_print_system.h"

// The process that shows the picture. It releases the BG 4 of its table, which it does not create

#define BG_PICTURE 1
#define BG_UNUSED 2

// Frames before the picture is shown again, which the steps that use it never reach
#define WAIT_FRAMES 900

// The steps of the process
enum {
    STEP_START,
    STEP_WAIT_FADE_IN_A,
    STEP_WAIT_TIME,
    STEP_WAIT_FADE_OUT,
    STEP_WAIT_FADE_IN,
    STEP_WAIT_INPUT,
    STEP_WAIT_FADE_OUT_END,
    STEP_END,
};

typedef struct {
    u32 bg;
    BGSetup setup;
    u32 mode;
    u32 enabled;
} TheEndBGSetup;

typedef struct {
    u16 heapId;
    TheEndGraphic *graphic;
    Font *font;
    PrintQueue *printQueue;
    void *param;
    TCB *vblankTask;
    s32 counter;
} TheEndWork;

static BOOL TheEnd_Init(GameProc *proc, u32 *state, void *param, void *work);
static BOOL TheEnd_Exit(GameProc *proc, u32 *state, void *param, void *work);
static BOOL TheEnd_Main(GameProc *proc, u32 *state, void *param, void *work);
static void TheEnd_VBlank(TCB *tcb, void *data);
static void TheEnd_LoadGraphics(TheEndWork *work);
static void TheEnd_Unused(TheEndWork *work);
static void TheEnd_Fade(int start, int end, int slowness);

const GameProcFunctions THE_END_PROC_FUNCTIONS = { TheEnd_Init, TheEnd_Main, TheEnd_Exit };

static const TheEndBGSetup sUnusedBGSetups[1] = {
    { 4,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x8000), GX_BG_CHARBASE(0x0000), 0x8000,
        GX_BG_EXTPLTT_01, 0, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT,
      TRUE },
};

// Counts a frame, and whether the time to wait is over
static inline BOOL TheEnd_CountFrame(TheEndWork *data) {
    BOOL over = FALSE;

    if (++data->counter > WAIT_FRAMES) {
        over = TRUE;
    }
    return over;
}

static BOOL TheEnd_Init(GameProc *proc, u32 *state, void *param, void *data) {
    u16 color[1] = { 0xffff };
    TheEndWork *work;

    GFL_HeapCreateChild(HEAPID_USER, HEAPID_THE_END, 0x30000);
    work = GFL_ProcInitSubsystem(proc, sizeof(TheEndWork), HEAPID_THE_END);
    MI_CpuFill8(work, 0, sizeof(TheEndWork));
    work->heapId = HEAPID_THE_END;
    work->param = param;
    work->graphic = TheEndGraphic_Create(1, work->heapId);
    work->font = GFL_FontCreate(ARCID_FONT, 0, 0, 0, work->heapId);
    work->printQueue = PrintQueue_CreateDefault(work->heapId);
    GFL_BGSystemSetBGPriority(1, 1);
    GFL_BGSystemSetBGPriority(2, 0);
    work->vblankTask = GFL_VBlankTCBAdd(TheEnd_VBlank, work, 1);
    TheEnd_LoadGraphics(work);
    if (getGameVersion() == VERSION_WHITE2) {
        GXS_LoadBGPltt(color, 0, 2);
    }
    TheEnd_Fade(16, 0, 0);
    return TRUE;
}

static BOOL TheEnd_Exit(GameProc *proc, u32 *state, void *param, void *data) {
    TheEndWork *work = data;
    int i;

    for (i = 0; i < NELEMS(sUnusedBGSetups); i++) {
        GFL_BGSystemReleaseBG(sUnusedBGSetups[i].bg);
    }
    G2S_BlendNone();
    GXS_SetVisibleWnd(GX_WNDMASK_NONE);
    TheEnd_Unused(work);
    GFL_TCBRemove(work->vblankTask);
    PrintQueue_Clear(work->printQueue);
    PrintQueue_Free(work->printQueue);
    GFL_FontFree(work->font);
    TheEndGraphic_Free(work->graphic);
    GFL_ProcReleaseSubsystem(proc);
    GFL_HeapDelete(HEAPID_THE_END);
    return TRUE;
}

static BOOL TheEnd_Main(GameProc *proc, u32 *state, void *param, void *data) {
    TheEndWork *work = data;

    switch (*state) {
    case STEP_START:
        *state = STEP_WAIT_FADE_IN;
        break;
    case STEP_WAIT_FADE_IN_A:
        if (!GFL_FadeIsRunning()) {
            *state = STEP_WAIT_TIME;
        }
        break;
    case STEP_WAIT_TIME:
        if (TheEnd_CountFrame(work)) {
            *state = STEP_WAIT_FADE_OUT;
            TheEnd_Fade(0, 16, 0);
        }
        break;
    case STEP_WAIT_FADE_OUT:
        if (!GFL_FadeIsRunning()) {
            TheEnd_LoadGraphics(work);
            TheEnd_Fade(16, 0, 0);
            *state = STEP_WAIT_FADE_IN;
        }
        break;
    case STEP_WAIT_FADE_IN:
        if (!GFL_FadeIsRunning()) {
            work->counter = 0;
            *state = STEP_WAIT_INPUT;
        }
        break;
    case STEP_WAIT_INPUT:
        if (GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B | PAD_BUTTON_START)) {
            *state = STEP_WAIT_FADE_OUT_END;
            TheEnd_Fade(0, 16, 0);
        }
        break;
    case STEP_WAIT_FADE_OUT_END:
        if (!GFL_FadeIsRunning()) {
            *state = STEP_END;
        }
        break;
    case STEP_END:
        return TRUE;
    }
    PrintQueue_Main(work->printQueue);
    TheEndGraphic_Update(work->graphic);
    return FALSE;
}

static void TheEnd_VBlank(TCB *tcb, void *data) {
}

static void TheEnd_LoadGraphics(TheEndWork *data) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_THE_END, data->heapId);

    GFL_G2DIOLoadArcNCLRDefault(arc, 2, PALTYPE_MAIN_BG, 0, 0, data->heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, 3, BG_PICTURE, 0, 0, FALSE, data->heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 5, BG_PICTURE, 0, 0, FALSE, data->heapId);
    if (getGameVersion() == VERSION_WHITE2) {
        GFL_BGSystemSetScriptPaletteNumber(BG_PICTURE, 0, 0, 32, 24, 1);
    }
    GFL_ArcToolFree(arc);
    GFL_BGSystemLoadScript(BG_PICTURE);
    GFL_BGSystemSetBGEnabled(BG_PICTURE, TRUE);
    GFL_BGSystemSetBGEnabled(BG_UNUSED, FALSE);
}

static void TheEnd_Unused(TheEndWork *data) {
}

// Fades both screens, to black in Black 2 and to white in White 2
static void TheEnd_Fade(int start, int end, int slowness) {
    if (getGameVersion() == VERSION_BLACK2) {
        GFL_FadeSet(FADE_ENGINE_A_BLACK | FADE_ENGINE_B_BLACK, start, end, slowness);
    } else {
        GFL_FadeSet(FADE_ENGINE_A_WHITE | FADE_ENGINE_B_WHITE, start, end, slowness);
    }
}
