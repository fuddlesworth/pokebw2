// The Entralink's monolith: the proc that overlay 12's script command starts, which sets up the graphics, text and
// actors that its screens share and runs them, a top-screen and a bottom-screen proc for each of its menus. The ROM
// gives no name for this file, so monolith_main.c is a guess, after monolith_tool.c, whose name it does give

#include "types.h"
#include "app/monolith/monolith.h"
#include "app/monolith/monolith_main.h"
#include "app/monolith/monolith_mission_info.h"
#include "app/monolith/monolith_mission_select.h"
#include "app/monolith/monolith_power_info.h"
#include "app/monolith/monolith_power_select.h"
#include "app/monolith/monolith_record.h"
#include "app/monolith/monolith_status.h"
#include "app/monolith/monolith_top.h"
#include "constants/arc.h"
#include "constants/text_banks.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_graphics.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "gfl/heap/heap.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/task/task_proc_system.h"
#include "gfl/task/task_tcb.h"
#include "gfl/task/task_tcb_list.h"
#include "gfl/text/text_message_data.h"
#include "nitro/gx.h"
#include "nitro/hw.h"
#include "system/game/game_data.h"
#include "system/game/game_event_work.h"
#include "system/game/game_system.h"
#include "system/save_data/save_data_high_link.h"
#include "system/save_data/save_data_save_control.h"
#include "system/system_actor_tool.h"
#include "system/ui/ui_app_menu_common.h"
#include "system/ui/ui_app_print_system_common.h"
#include "system/ui/ui_bmp_oam.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_palette_anim.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_wipe.h"
#include "system/ui/ui_word_set.h"

// The steps of the proc
enum {
    MONOLITH_SEQUENCE_FADE_IN,
    MONOLITH_SEQUENCE_FADE_IN_NEXT,
    MONOLITH_SEQUENCE_FADE_IN_WAIT,
    MONOLITH_SEQUENCE_MAIN,
    MONOLITH_SEQUENCE_FADE_OUT,
    MONOLITH_SEQUENCE_FADE_OUT_NEXT,
    MONOLITH_SEQUENCE_FADE_OUT_WAIT,
    MONOLITH_SEQUENCE_END,
};

// What GFL_ProcManagerUpdate returns while a proc runs
#define PROCMGR_RUNNING 1

typedef struct {
    const GameProcFunctions *top;
    const GameProcFunctions *bottom;
} MonolithScreenProcs;

static BOOL Monolith_Init(GameProc *proc, u32 *state, void *param, void *work);
static BOOL Monolith_Main(GameProc *proc, u32 *state, void *param, void *work);
static BOOL Monolith_Exit(GameProc *proc, u32 *state, void *param, void *work);
static void Monolith_InitVRAM(void);
static void Monolith_FreeBGSystem(void);
static void Monolith_InitBmpWindow(void);
static void Monolith_FreeBmpWindow(void);
static void Monolith_CreatePaletteFade(MonolithWork *work);
static void Monolith_FreePaletteFade(MonolithWork *work);
static void Monolith_CreateBGs(void);
static void Monolith_ReleaseBGs(void);
static void Monolith_LoadBGGraphics(MonolithWork *work, MonolithWork *res);
static void Monolith_FreeBarChar(MonolithWork *work);
static void Monolith_CreateText(MonolithWork *work);
static void Monolith_FreeText(MonolithWork *work);
static void Monolith_CreateActors(MonolithWork *work);
static void Monolith_FreeActors(MonolithWork *work);
static void Monolith_LoadActorResources(MonolithWork *work);
static void Monolith_FreeActorResources(MonolithWork *work);
static void Monolith_VBlank(TCB *tcb, void *data);
static void Monolith_UpdateScene(MonolithParam *param);

const GameProcFunctions MONOLITH_PROC_FUNCTIONS = { Monolith_Init, Monolith_Main, Monolith_Exit };

static const BGSystemLCDConfig sMonolithLCDConfig = { GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BGMODE_0, GX_BG0_AS_2D };

static const BGSystemVRAMConfig sMonolithVRAMConfig = {
    GX_VRAM_BG_128_A,  GX_VRAM_BGEXTPLTT_NONE, GX_VRAM_SUB_BG_128_C,        GX_VRAM_SUB_BGEXTPLTT_NONE,
    GX_VRAM_OBJ_128_B, GX_VRAM_OBJEXTPLTT_0_F, GX_VRAM_SUB_OBJ_128_D,       GX_VRAM_SUB_OBJEXTPLTT_NONE,
    GX_VRAM_TEX_NONE,  GX_VRAM_TEXPLTT_NONE,   GX_OBJVRAMMODE_CHAR_1D_128K, GX_OBJVRAMMODE_CHAR_1D_128K,
};

// The procs of each screen, by MONOLITH_SCREEN_*
static const MonolithScreenProcs sMonolithScreens[MONOLITH_SCREEN_COUNT] = {
    { &MONOLITH_STATUS_PROC_FUNCTIONS, &MONOLITH_TOP_PROC_FUNCTIONS },
    { &MONOLITH_POWER_INFO_PROC_FUNCTIONS, &MONOLITH_POWER_SELECT_PROC_FUNCTIONS },
    { &MONOLITH_STATUS_PROC_FUNCTIONS, &MONOLITH_RECORD_PROC_FUNCTIONS },
    { &MONOLITH_MISSION_INFO_PROC_FUNCTIONS, &MONOLITH_MISSION_SELECT_PROC_FUNCTIONS },
};

static const BGSetup sMonolithBGSetupMain = {
    0,
    0,
    0x800,
    0,
    BGRES_256x256,
    GX_BG_COLORMODE_16,
    GX_BG_SCRBASE(0x0000),
    GX_BG_CHARBASE(0x04000),
    0x8000,
    GX_BG_EXTPLTT_01,
    3,
    GX_BG_AREAOVER_XLU,
    FALSE,
};

static const BGSetup sMonolithBGSetupSub = {
    0,
    0,
    0x800,
    0,
    BGRES_256x256,
    GX_BG_COLORMODE_16,
    GX_BG_SCRBASE(0x0000),
    GX_BG_CHARBASE(0x04000),
    0x8000,
    GX_BG_EXTPLTT_01,
    3,
    GX_BG_AREAOVER_XLU,
    FALSE,
};

static BOOL Monolith_Init(GameProc *proc, u32 *state, void *param, void *data) {
    MonolithWork *work;

    GX_SetMasterBrightness(-16);
    GXS_SetMasterBrightness(-16);
    GFL_BGSystemSetEnabledBGsA(0);
    GFL_BGSystemSetEnabledBGsB(0);
    GX_SetVisiblePlane(0);
    GXS_SetVisiblePlane(0);
    GX_SetVisibleWnd(GX_WNDMASK_NONE);
    GXS_SetVisibleWnd(GX_WNDMASK_NONE);
    G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, GX_BLEND_PLANEMASK_BG2, GX_BLEND_PLANEMASK_BG3, 15, 15);
    G2x_SetBlendAlpha_(REG_DB_BLDCNT_ADDR, GX_BLEND_PLANEMASK_BG2, GX_BLEND_PLANEMASK_BG3, 15, 15);
    GFL_BGSystemSetDisplayLayout(1);
    GFL_HeapCreateChild(HEAPID_USER, HEAPID_MONOLITH, 0x100000);
    work = GFL_ProcInitSubsystem(proc, sizeof(MonolithWork), HEAPID_MONOLITH);
    MI_CpuFill8(work, 0, sizeof(MonolithWork));
    work->state.focusPower = HIGH_LINK_POWER_NONE;
    work->arc = GFL_ArcSystemCreateFileHandle(ARCID_MONOLITH, HEAPID_MONOLITH);
    Monolith_InitVRAM();
    Monolith_InitBmpWindow();
    Monolith_CreatePaletteFade(work);
    Monolith_CreateBGs();
    Monolith_LoadBGGraphics(work, work);
    Monolith_CreateText(work);
    Monolith_CreateActors(work);
    Monolith_LoadActorResources(work);
    work->passPowerData = PassPowerData_Create(HEAPID_MONOLITH);
    work->topProcManager = CreateGameProcManager(HEAPID_MONOLITH);
    work->bottomProcManager = CreateGameProcManager(HEAPID_MONOLITH);
    AppPrintSystemCommon_Init(&work->printSystem, APP_PRINT_SYSTEM_COMMON_KEYS | APP_PRINT_SYSTEM_COMMON_TOUCH);
    work->vblankTask = GFL_VBlankTCBAdd(Monolith_VBlank, work, 10);
    GFL_NetSetIconScreen(FALSE, HEAPID_MONOLITH);
    work->screen.param = param;
    work->screen.work = work;
    work->screen.state = &work->state;
    return TRUE;
}

static BOOL Monolith_Main(GameProc *proc, u32 *state, void *param, void *data) {
    MonolithParam *monolithParam = param;
    MonolithWork *work = data;
    u32 bottom;
    u32 top;

    GSYS_GetGameCommSystem(monolithParam->gsys);
    switch (*state) {
    case MONOLITH_SEQUENCE_FADE_IN:
        GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, WIPE_COLOR_BLACK, 6, 1,
                    HEAPID_TAIL(HEAPID_MONOLITH));
        (*state)++;
        break;
    case MONOLITH_SEQUENCE_FADE_IN_NEXT:
        (*state)++;
        break;
    case MONOLITH_SEQUENCE_FADE_IN_WAIT:
        if (GFL_WipeIsFinished() == TRUE) {
            (*state)++;
        }
        break;
    case MONOLITH_SEQUENCE_MAIN:
        if (work->screen.exiting == FALSE) {
            if (work->topStarted == FALSE) {
                QueueGameProc(work->topProcManager, OVERLAY_NONE, sMonolithScreens[work->current].top, &work->screen);
                work->topStarted = TRUE;
            }
            if (work->bottomStarted == FALSE) {
                GFL_TextRndUpdateColorIndexLUT(15, 2, 0);
                QueueGameProc(work->bottomProcManager, OVERLAY_NONE, sMonolithScreens[work->current].bottom,
                              &work->screen);
                work->bottomStarted = TRUE;
            }
        }
        bottom = GFL_ProcManagerUpdate(work->bottomProcManager);
        if (work->screen.next == MONOLITH_SCREEN_EXIT || (bottom != PROCMGR_RUNNING && work->screen.exiting == TRUE)) {
            work->screen.endTop = TRUE;
        } else if (work->current != work->screen.next &&
                   sMonolithScreens[work->current].top != sMonolithScreens[work->screen.next].top) {
            work->screen.endTop = TRUE;
        }
        top = GFL_ProcManagerUpdate(work->topProcManager);
        if (top == PROCMGR_RUNNING && bottom == PROCMGR_RUNNING) {
            break;
        }
        if (work->screen.exiting == TRUE || work->screen.next == MONOLITH_SCREEN_EXIT) {
            if (top == FALSE && bottom == FALSE) {
                (*state)++;
            }
            break;
        }
        work->current = work->screen.next;
        if (top != PROCMGR_RUNNING) {
            work->topStarted = FALSE;
            work->screen.endTop = FALSE;
        }
        if (bottom != PROCMGR_RUNNING) {
            work->bottomStarted = FALSE;
        }
        break;
    case MONOLITH_SEQUENCE_FADE_OUT:
        GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, WIPE_COLOR_BLACK, 6, 1,
                    HEAPID_TAIL(HEAPID_MONOLITH));
        (*state)++;
        break;
    case MONOLITH_SEQUENCE_FADE_OUT_NEXT:
        (*state)++;
        break;
    case MONOLITH_SEQUENCE_FADE_OUT_WAIT:
        if (GFL_WipeIsFinished() == TRUE) {
            (*state)++;
        }
        break;
    case MONOLITH_SEQUENCE_END:
        return TRUE;
    }
    GFL_TCBExManagerUpdate(work->tcbManager);
    PrintQueue_Main(work->printQueue);
    CellActorSystem_Draw();
    return FALSE;
}

static BOOL Monolith_Exit(GameProc *proc, u32 *state, void *param, void *data) {
    MonolithWork *work = data;

    Monolith_UpdateScene(param);
    FreeGameProcManager(work->topProcManager);
    FreeGameProcManager(work->bottomProcManager);
    GFL_TCBRemove(work->vblankTask);
    PassPowerData_Free(work->passPowerData);
    Monolith_FreeActorResources(work);
    Monolith_FreeActors(work);
    Monolith_FreeText(work);
    Monolith_FreeBarChar(work);
    Monolith_ReleaseBGs();
    Monolith_FreePaletteFade(work);
    Monolith_FreeBmpWindow();
    Monolith_FreeBGSystem();
    GFL_ArcToolFree(work->arc);
    G2_BlendNone();
    G2S_BlendNone();
    GFL_ProcReleaseSubsystem(proc);
    GFL_HeapDelete(HEAPID_MONOLITH);
    return TRUE;
}

static void Monolith_InitVRAM(void) {
    GFL_BGSystemSetVRAMBanks(&sMonolithVRAMConfig);
    GFL_BGSystemCreate(HEAPID_MONOLITH);
    GFL_BGSystemSetLCDConfig(&sMonolithLCDConfig);
    MIi_CpuClear32(0, (void *)HW_BG_VRAM, HW_BG_VRAM_SIZE);
    MIi_CpuClear32(0, (void *)HW_DB_BG_VRAM, HW_DB_BG_VRAM_SIZE);
    MIi_CpuClear32(0, (void *)HW_OBJ_VRAM, HW_OBJ_VRAM_SIZE);
    MIi_CpuClear32(0, (void *)HW_DB_OBJ_VRAM, HW_DB_OBJ_VRAM_SIZE);
}

static void Monolith_FreeBGSystem(void) {
    GFL_BGSystemFree();
}

static void Monolith_InitBmpWindow(void) {
    BmpWindow_InitAllocator(HEAPID_MONOLITH);
}

static void Monolith_FreeBmpWindow(void) {
    BmpWindow_FreeAllocator();
}

static void Monolith_CreatePaletteFade(MonolithWork *work) {
    work->fade = PaletteFade_Create(HEAPID_MONOLITH);
    PaletteFade_AllocBuffer(work->fade, PALFADE_BUFFER_MAIN_OBJ, 14 * 0x20, HEAPID_MONOLITH);
    PaletteFade_AllocBuffer(work->fade, PALFADE_BUFFER_SUB_OBJ, 14 * 0x20, HEAPID_MONOLITH);
    PaletteFade_AllocBuffer(work->fade, PALFADE_BUFFER_MAIN_BG, 14 * 0x20, HEAPID_MONOLITH);
    PaletteFade_AllocBuffer(work->fade, PALFADE_BUFFER_SUB_BG, 14 * 0x20, HEAPID_MONOLITH);
    PaletteFade_SetTransferAll(work->fade, TRUE);
}

static void Monolith_FreePaletteFade(MonolithWork *work) {
    PaletteFade_FreeBuffer(work->fade, PALFADE_BUFFER_MAIN_OBJ);
    PaletteFade_FreeBuffer(work->fade, PALFADE_BUFFER_SUB_OBJ);
    PaletteFade_FreeBuffer(work->fade, PALFADE_BUFFER_MAIN_BG);
    PaletteFade_FreeBuffer(work->fade, PALFADE_BUFFER_SUB_BG);
    PaletteFade_Free(work->fade);
}

static void Monolith_CreateBGs(void) {
    int i;

    GFL_BGSystemCreateBG(MONOLITH_BG_MAIN, &sMonolithBGSetupMain, BGMODE_TEXT);
    GFL_BGSystemCreateBG(MONOLITH_BG_SUB, &sMonolithBGSetupSub, BGMODE_TEXT);
    GFL_BGSystemFillScriptArea(MONOLITH_BG_MAIN, 0, 0, 0, 32, 32, 17);
    GFL_BGSystemFillScriptArea(MONOLITH_BG_SUB, 0, 0, 0, 32, 32, 17);
    // Every BG of both engines
    for (i = 0; i <= 7; i++) {
        GFL_BGSystemSetBGEnabled(i, FALSE);
    }
    GFL_BGSystemSetBGEnabled(MONOLITH_BG_MAIN, TRUE);
    GFL_BGSystemSetBGEnabled(MONOLITH_BG_SUB, TRUE);
}

static void Monolith_ReleaseBGs(void) {
    GFL_BGSystemSetBGEnabled(MONOLITH_BG_MAIN, FALSE);
    GFL_BGSystemSetBGEnabled(MONOLITH_BG_SUB, FALSE);
    GFL_BGSystemReleaseBG(MONOLITH_BG_MAIN);
    GFL_BGSystemReleaseBG(MONOLITH_BG_SUB);
}

static void Monolith_LoadBGGraphics(MonolithWork *work, MonolithWork *res) {
    ArcTool *menuArc;

    PaletteFade_LoadArcNCLREx(res->fade, res->arc, 18, HEAPID_MONOLITH, PALFADE_BUFFER_MAIN_BG, 14 * 0x20, 0, 0);
    PaletteFade_LoadArcNCLREx(res->fade, res->arc, 19, HEAPID_MONOLITH, PALFADE_BUFFER_SUB_BG, 14 * 0x20, 0, 0);
    GFL_BGSystemLoadArcNCGRStatic(res->arc, 17, MONOLITH_BG_MAIN, 0, 0, TRUE, HEAPID_MONOLITH);
    loadBGScreenToVramByFileNoReserveNegAlign(res->arc, 11, MONOLITH_BG_MAIN, 0, 0, TRUE, HEAPID_MONOLITH);
    GFL_BGSystemLoadArcNCGRStatic(res->arc, 16, MONOLITH_BG_SUB, 0, 0, TRUE, HEAPID_MONOLITH);
    loadBGScreenToVramByFileNoReserveNegAlign(res->arc, 4, MONOLITH_BG_SUB, 0, 0, TRUE, HEAPID_MONOLITH);
    PaletteFade_LoadNCLREx(res->fade, ARCID_FONT, 5, HEAPID_MONOLITH, PALFADE_BUFFER_MAIN_BG, 0, 13 * 0x10, 0);
    PaletteFade_LoadNCLREx(res->fade, ARCID_FONT, 5, HEAPID_MONOLITH, PALFADE_BUFFER_SUB_BG, 0, 13 * 0x10, 0);
    menuArc = GFL_ArcSystemCreateFileHandle(ARCID_APP_MENU_COMMON, HEAPID_MONOLITH);
    work->barChar = GFL_BGSystemAllocChar(MONOLITH_BG_SUB, 0x80, TRUE);
    GFL_BGSystemLoadArcNCGRStatic(menuArc, 28, MONOLITH_BG_SUB, work->barChar, 0x80, FALSE, HEAPID_MONOLITH);
    AppMenuCommon_LoadBarScreen(menuArc, MONOLITH_BG_SUB, HEAPID_MONOLITH, work->barChar, 12);
    PaletteFade_LoadArcNCLR(res->fade, menuArc, 27, HEAPID_MONOLITH, PALFADE_BUFFER_SUB_BG, 0x20, 12 * 0x10);
    GFL_ArcToolFree(menuArc);
    GFL_BGSystemLoadScript(MONOLITH_BG_SUB);
    GFL_BGSystemLoadScript(MONOLITH_BG_MAIN);
    GFL_BGSystemLoadScript(MONOLITH_BG_SUB);
}

static void Monolith_FreeBarChar(MonolithWork *work) {
    GFL_BGSystemFreeCharMemory(MONOLITH_BG_SUB, work->barChar, 0x80);
}

static void Monolith_CreateText(MonolithWork *work) {
    GFL_TextRndUpdateColorIndexLUT(15, 2, 0);
    work->tcbManager = GFL_TCBExManagerCreate(HEAPID_MONOLITH, HEAPID_MONOLITH, 4, 0x20);
    work->font = GFL_FontCreate(ARCID_FONT, 0, 1, FALSE, HEAPID_MONOLITH);
    work->printQueue = PrintQueue_CreateDefault(HEAPID_MONOLITH);
    work->wordSet = GFL_WordSetSystemCreate(4, 64, HEAPID_MONOLITH);
    work->messageBlank =
        GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_MONOLITH_BLANK, HEAPID_MONOLITH);
    work->messagePowerNames =
        GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_PASS_POWERS, HEAPID_MONOLITH);
    work->messagePowerInfo =
        GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_MONOLITH_POWER_INFO, HEAPID_MONOLITH);
    work->messageMonolith =
        GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_MONOLITH_MENU, HEAPID_MONOLITH);
}

static void Monolith_FreeText(MonolithWork *work) {
    GFL_MessageDataFree(work->messageBlank);
    GFL_MessageDataFree(work->messagePowerNames);
    GFL_MessageDataFree(work->messagePowerInfo);
    GFL_MessageDataFree(work->messageMonolith);
    GFL_WordSetSystemFree(work->wordSet);
    PrintQueue_Clear(work->printQueue);
    PrintQueue_Free(work->printQueue);
    GFL_FontFree(work->font);
    GFL_TCBExManagerFree(work->tcbManager);
}

static void Monolith_CreateActors(MonolithWork *work) {
    CellActorSystemSetup setup = gCellActorSystemSetupSplitScreens;

    setup.oamStartMain = 4;
    setup.oamCountMain = 124;
    setup.oamStartSub = 4;
    setup.oamCountSub = 124;
    setup.charCount = 96;
    setup.cellAnimCount = 64;
    CellActorSystem_Create(&setup, &sMonolithVRAMConfig, HEAPID_MONOLITH);
    work->cellActorUnit = CellActorUnit_Create(96, 0, HEAPID_MONOLITH);
    CellActorUnit_UseSystemRenderer(work->cellActorUnit);
    work->paletteSlots = ActorTool_CreatePaletteSlots(HEAPID_MONOLITH, 16, 16);
    work->bmpOam = BmpOam_Init(HEAPID_MONOLITH, work->cellActorUnit);
}

static void Monolith_FreeActors(MonolithWork *work) {
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_OBJ, FALSE);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_OBJ, FALSE);
    BmpOam_Exit(work->bmpOam);
    CellActorUnit_Delete(work->cellActorUnit);
    CellActorSystem_Delete();
    ActorTool_DeletePaletteSlots(work->paletteSlots);
}

static void Monolith_LoadActorResources(MonolithWork *work) {
    ArcTool *fontArc = GFL_ArcSystemCreateFileHandle(ARCID_FONT, HEAPID_MONOLITH);
    int i;

    for (i = 0; i < 2; i++) {
        BOOL sub = FALSE;

        if (i != 0) {
            sub = TRUE;
        }
        work->actorResource[i].palette =
            ActorTool_LoadPalettesFade(work->fade, work->paletteSlots, work->arc, 3, sub, 5, HEAPID_MONOLITH);
        work->actorResource[i].chars = CellActorSystem_LoadChars(work->arc, 0, TRUE, sub, HEAPID_MONOLITH);
        work->actorResource[i].cellAnims = CellActorSystem_LoadCellAnims(work->arc, 1, 2, HEAPID_MONOLITH);
        work->actorResource[i].fontPalette =
            ActorTool_LoadPaletteFade(work->fade, work->paletteSlots, fontArc, 5, sub, 1, HEAPID_MONOLITH);
    }
    GFL_ArcToolFree(fontArc);
}

static void Monolith_FreeActorResources(MonolithWork *work) {
    int i;

    for (i = 0; i < 2; i++) {
        BOOL sub = FALSE;

        if (i != 0) {
            sub = TRUE;
        }
        ActorTool_FreePalette(work->paletteSlots, work->actorResource[i].palette, sub);
        CellActorSystem_FreeChars(work->actorResource[i].chars);
        CellActorSystem_FreeCellAnims(work->actorResource[i].cellAnims);
        ActorTool_FreePalette(work->paletteSlots, work->actorResource[i].fontPalette, sub);
    }
}

static void Monolith_VBlank(TCB *tcb, void *data) {
    MonolithWork *work = data;

    CellActorSystem_VBlank();
    PaletteFade_Transfer(work->fade);
}

// Moves the Entralink's story on once the player has a pass power
static void Monolith_UpdateScene(MonolithParam *param) {
    GameData *gameData = GSYS_GetGameData(param->gsys);
    EventWork *eventWork = GameData_GetEventWork(gameData);
    HighLinkSave *highLink = getHighLinkBlockAddress(GameData_GetSaveControl(gameData));
    BOOL found = FALSE;
    u16 *scene = EventWork_GetWorkPtr(eventWork, MONOLITH_SCENE_WORK);
    int i;

    if (*scene == MONOLITH_SCENE_FIRST_POWER) {
        for (i = 0; i < 3; i++) {
            if (HighLinkSave_GetPassPower(highLink, i) != HIGH_LINK_POWER_NONE) {
                found = TRUE;
                break;
            }
        }
        if (found == TRUE) {
            *scene = MONOLITH_SCENE_GOT_POWER;
        }
    }
}
