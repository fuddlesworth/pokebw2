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
static void Monolith_CreatePaletteFade(MonolithWork *wk);
static void Monolith_FreePaletteFade(MonolithWork *wk);
static void Monolith_CreateBGs(void);
static void Monolith_ReleaseBGs(void);
static void Monolith_LoadBGGraphics(MonolithWork *wk, MonolithWork *res);
static void Monolith_FreeBarChar(MonolithWork *wk);
static void Monolith_CreateText(MonolithWork *wk);
static void Monolith_FreeText(MonolithWork *wk);
static void Monolith_CreateActors(MonolithWork *wk);
static void Monolith_FreeActors(MonolithWork *wk);
static void Monolith_LoadActorResources(MonolithWork *wk);
static void Monolith_FreeActorResources(MonolithWork *wk);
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

static BOOL Monolith_Init(GameProc *proc, u32 *state, void *param, void *work) {
    MonolithWork *wk;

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
    wk = GFL_ProcInitSubsystem(proc, sizeof(MonolithWork), HEAPID_MONOLITH);
    MI_CpuFill8(wk, 0, sizeof(MonolithWork));
    wk->state.focusPower = HIGH_LINK_POWER_NONE;
    wk->arc = GFL_ArcSystemCreateFileHandle(ARCID_MONOLITH, HEAPID_MONOLITH);
    Monolith_InitVRAM();
    Monolith_InitBmpWindow();
    Monolith_CreatePaletteFade(wk);
    Monolith_CreateBGs();
    Monolith_LoadBGGraphics(wk, wk);
    Monolith_CreateText(wk);
    Monolith_CreateActors(wk);
    Monolith_LoadActorResources(wk);
    wk->passPowerData = PassPowerData_Create(HEAPID_MONOLITH);
    wk->topProcManager = CreateGameProcManager(HEAPID_MONOLITH);
    wk->bottomProcManager = CreateGameProcManager(HEAPID_MONOLITH);
    AppPrintSystemCommon_Init(&wk->printSystem, APP_PRINT_SYSTEM_COMMON_KEYS | APP_PRINT_SYSTEM_COMMON_TOUCH);
    wk->vblankTask = GFL_VBlankTCBAdd(Monolith_VBlank, wk, 10);
    GFL_NetSetIconScreen(FALSE, HEAPID_MONOLITH);
    wk->screen.param = param;
    wk->screen.work = wk;
    wk->screen.state = &wk->state;
    return TRUE;
}

static BOOL Monolith_Main(GameProc *proc, u32 *state, void *param, void *work) {
    MonolithParam *monolithParam = param;
    MonolithWork *wk = work;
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
        if (wk->screen.exiting == FALSE) {
            if (wk->topStarted == FALSE) {
                QueueGameProc(wk->topProcManager, OVERLAY_NONE, sMonolithScreens[wk->current].top, &wk->screen);
                wk->topStarted = TRUE;
            }
            if (wk->bottomStarted == FALSE) {
                GFL_TextRndUpdateColorIndexLUT(15, 2, 0);
                QueueGameProc(wk->bottomProcManager, OVERLAY_NONE, sMonolithScreens[wk->current].bottom, &wk->screen);
                wk->bottomStarted = TRUE;
            }
        }
        bottom = GFL_ProcManagerUpdate(wk->bottomProcManager);
        if (wk->screen.next == MONOLITH_SCREEN_EXIT || (bottom != PROCMGR_RUNNING && wk->screen.exiting == TRUE)) {
            wk->screen.endTop = TRUE;
        } else if (wk->current != wk->screen.next &&
                   sMonolithScreens[wk->current].top != sMonolithScreens[wk->screen.next].top) {
            wk->screen.endTop = TRUE;
        }
        top = GFL_ProcManagerUpdate(wk->topProcManager);
        if (top == PROCMGR_RUNNING && bottom == PROCMGR_RUNNING) {
            break;
        }
        if (wk->screen.exiting == TRUE || wk->screen.next == MONOLITH_SCREEN_EXIT) {
            if (top == FALSE && bottom == FALSE) {
                (*state)++;
            }
            break;
        }
        wk->current = wk->screen.next;
        if (top != PROCMGR_RUNNING) {
            wk->topStarted = FALSE;
            wk->screen.endTop = FALSE;
        }
        if (bottom != PROCMGR_RUNNING) {
            wk->bottomStarted = FALSE;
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
    GFL_TCBExManagerUpdate(wk->tcbMgr);
    PrintQueue_Main(wk->printQueue);
    CellActorSystem_Draw();
    return FALSE;
}

static BOOL Monolith_Exit(GameProc *proc, u32 *state, void *param, void *work) {
    MonolithWork *wk = work;

    Monolith_UpdateScene(param);
    FreeGameProcManager(wk->topProcManager);
    FreeGameProcManager(wk->bottomProcManager);
    GFL_TCBRemove(wk->vblankTask);
    PassPowerData_Free(wk->passPowerData);
    Monolith_FreeActorResources(wk);
    Monolith_FreeActors(wk);
    Monolith_FreeText(wk);
    Monolith_FreeBarChar(wk);
    Monolith_ReleaseBGs();
    Monolith_FreePaletteFade(wk);
    Monolith_FreeBmpWindow();
    Monolith_FreeBGSystem();
    GFL_ArcToolFree(wk->arc);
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

static void Monolith_CreatePaletteFade(MonolithWork *wk) {
    wk->fade = PaletteFade_Create(HEAPID_MONOLITH);
    PaletteFade_AllocBuffer(wk->fade, PALFADE_BUFFER_MAIN_OBJ, 14 * 0x20, HEAPID_MONOLITH);
    PaletteFade_AllocBuffer(wk->fade, PALFADE_BUFFER_SUB_OBJ, 14 * 0x20, HEAPID_MONOLITH);
    PaletteFade_AllocBuffer(wk->fade, PALFADE_BUFFER_MAIN_BG, 14 * 0x20, HEAPID_MONOLITH);
    PaletteFade_AllocBuffer(wk->fade, PALFADE_BUFFER_SUB_BG, 14 * 0x20, HEAPID_MONOLITH);
    PaletteFade_SetTransferAll(wk->fade, TRUE);
}

static void Monolith_FreePaletteFade(MonolithWork *wk) {
    PaletteFade_FreeBuffer(wk->fade, PALFADE_BUFFER_MAIN_OBJ);
    PaletteFade_FreeBuffer(wk->fade, PALFADE_BUFFER_SUB_OBJ);
    PaletteFade_FreeBuffer(wk->fade, PALFADE_BUFFER_MAIN_BG);
    PaletteFade_FreeBuffer(wk->fade, PALFADE_BUFFER_SUB_BG);
    PaletteFade_Free(wk->fade);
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

static void Monolith_LoadBGGraphics(MonolithWork *wk, MonolithWork *res) {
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
    wk->barChar = GFL_BGSystemAllocChar(MONOLITH_BG_SUB, 0x80, TRUE);
    GFL_BGSystemLoadArcNCGRStatic(menuArc, 28, MONOLITH_BG_SUB, wk->barChar, 0x80, FALSE, HEAPID_MONOLITH);
    AppMenuCommon_LoadBarScreen(menuArc, MONOLITH_BG_SUB, HEAPID_MONOLITH, wk->barChar, 12);
    PaletteFade_LoadArcNCLR(res->fade, menuArc, 27, HEAPID_MONOLITH, PALFADE_BUFFER_SUB_BG, 0x20, 12 * 0x10);
    GFL_ArcToolFree(menuArc);
    GFL_BGSystemLoadScript(MONOLITH_BG_SUB);
    GFL_BGSystemLoadScript(MONOLITH_BG_MAIN);
    GFL_BGSystemLoadScript(MONOLITH_BG_SUB);
}

static void Monolith_FreeBarChar(MonolithWork *wk) {
    GFL_BGSystemFreeCharMemory(MONOLITH_BG_SUB, wk->barChar, 0x80);
}

static void Monolith_CreateText(MonolithWork *wk) {
    GFL_TextRndUpdateColorIndexLUT(15, 2, 0);
    wk->tcbMgr = GFL_TCBExManagerCreate(HEAPID_MONOLITH, HEAPID_MONOLITH, 4, 0x20);
    wk->font = GFL_FontCreate(ARCID_FONT, 0, 1, FALSE, HEAPID_MONOLITH);
    wk->printQueue = PrintQueue_CreateDefault(HEAPID_MONOLITH);
    wk->wordSet = GFL_WordSetSystemCreate(4, 64, HEAPID_MONOLITH);
    wk->messageBlank =
        GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_MONOLITH_BLANK, HEAPID_MONOLITH);
    wk->messagePowerNames =
        GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_PASS_POWERS, HEAPID_MONOLITH);
    wk->messagePowerInfo =
        GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_MONOLITH_POWER_INFO, HEAPID_MONOLITH);
    wk->messageMonolith =
        GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_MONOLITH_MENU, HEAPID_MONOLITH);
}

static void Monolith_FreeText(MonolithWork *wk) {
    GFL_MessageDataFree(wk->messageBlank);
    GFL_MessageDataFree(wk->messagePowerNames);
    GFL_MessageDataFree(wk->messagePowerInfo);
    GFL_MessageDataFree(wk->messageMonolith);
    GFL_WordSetSystemFree(wk->wordSet);
    PrintQueue_Clear(wk->printQueue);
    PrintQueue_Free(wk->printQueue);
    GFL_FontFree(wk->font);
    GFL_TCBExManagerFree(wk->tcbMgr);
}

static void Monolith_CreateActors(MonolithWork *wk) {
    CellActorSystemSetup setup = gCellActorSystemSetupSplitScreens;

    setup.oamStartMain = 4;
    setup.oamCountMain = 124;
    setup.oamStartSub = 4;
    setup.oamCountSub = 124;
    setup.charCount = 96;
    setup.cellAnimCount = 64;
    CellActorSystem_Create(&setup, &sMonolithVRAMConfig, HEAPID_MONOLITH);
    wk->cellActorUnit = CellActorUnit_Create(96, 0, HEAPID_MONOLITH);
    CellActorUnit_UseSystemRenderer(wk->cellActorUnit);
    wk->paletteSlots = ActorTool_CreatePaletteSlots(HEAPID_MONOLITH, 16, 16);
    wk->bmpOam = BmpOam_Init(HEAPID_MONOLITH, wk->cellActorUnit);
}

static void Monolith_FreeActors(MonolithWork *wk) {
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_OBJ, FALSE);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_OBJ, FALSE);
    BmpOam_Exit(wk->bmpOam);
    CellActorUnit_Delete(wk->cellActorUnit);
    CellActorSystem_Delete();
    ActorTool_DeletePaletteSlots(wk->paletteSlots);
}

static void Monolith_LoadActorResources(MonolithWork *wk) {
    ArcTool *fontArc = GFL_ArcSystemCreateFileHandle(ARCID_FONT, HEAPID_MONOLITH);
    int i;

    for (i = 0; i < 2; i++) {
        BOOL sub = FALSE;

        if (i != 0) {
            sub = TRUE;
        }
        wk->actorResource[i].palette =
            ActorTool_LoadPalettesFade(wk->fade, wk->paletteSlots, wk->arc, 3, sub, 5, HEAPID_MONOLITH);
        wk->actorResource[i].chars = CellActorSystem_LoadChars(wk->arc, 0, TRUE, sub, HEAPID_MONOLITH);
        wk->actorResource[i].cellAnims = CellActorSystem_LoadCellAnims(wk->arc, 1, 2, HEAPID_MONOLITH);
        wk->actorResource[i].fontPalette =
            ActorTool_LoadPaletteFade(wk->fade, wk->paletteSlots, fontArc, 5, sub, 1, HEAPID_MONOLITH);
    }
    GFL_ArcToolFree(fontArc);
}

static void Monolith_FreeActorResources(MonolithWork *wk) {
    int i;

    for (i = 0; i < 2; i++) {
        BOOL sub = FALSE;

        if (i != 0) {
            sub = TRUE;
        }
        ActorTool_FreePalette(wk->paletteSlots, wk->actorResource[i].palette, sub);
        CellActorSystem_FreeChars(wk->actorResource[i].chars);
        CellActorSystem_FreeCellAnims(wk->actorResource[i].cellAnims);
        ActorTool_FreePalette(wk->paletteSlots, wk->actorResource[i].fontPalette, sub);
    }
}

static void Monolith_VBlank(TCB *tcb, void *data) {
    MonolithWork *wk = data;

    CellActorSystem_VBlank();
    PaletteFade_Transfer(wk->fade);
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
