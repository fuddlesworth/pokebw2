// The ROM names this file worldtrade.c.
#include "types.h"
#include "communication/world_trade/world_trade.h"
#include "communication/world_trade/world_trade_local.h"
#include "constants/arc.h"
#include "constants/text_banks.h"
#include "dpw/dpw_tr.h"
#include "dwc/connectinet.h"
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
#include "gfl/net/net_wm_icon.h"
#include "gfl/task/task_gf_overlay.h"
#include "gfl/task/task_proc_system.h"
#include "gfl/task/task_tcb.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/gx.h"
#include "nitro/os.h"
#include "system/game/game_data.h"
#include "system/game/game_system.h"
#include "system/player/player_my_status.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_app_task_menu.h"
#include "system/ui/ui_text_speed.h"
#include "system/ui/ui_time_icon.h"
#include "system/ui/ui_wipe.h"
#include "system/ui/ui_word_set.h"
#include "text/system/worldtrade.h"

// The Global Trade Station's proc: its work, the screens it switches between, and the graphics, menus and helpers
// they share. The names are ours, guesses but for the asserted ones

typedef int (*WorldTradeSubProcFunction)(WorldTradeWork *work, int seq);

static BOOL WorldTradeProc_Init(GameProc *proc, u32 *state, void *param, void *work);
static BOOL WorldTradeProc_Main(GameProc *proc, u32 *state, void *param, void *work);
static BOOL WorldTradeProc_End(GameProc *proc, u32 *state, void *param, void *work);
static void WorldTrade_VBlankFunction(TCB *tcb, void *data);
static void WorldTrade_VramBankSet(const BGSystemVRAMConfig *config);
static void WorldTrade_InitWork(WorldTradeWork *work, WorldTradeParam *param);
static void WorldTrade_FreeWork(WorldTradeWork *work);
static void WorldTrade_WindowSetting(void);
static void WorldTrade_InitCellActor(WorldTradeWork *work, const BGSystemVRAMConfig *vramConfig);
static void WorldTrade_ShowOBJ(WorldTradeWork *work);
static int WorldTrade_WifiLinkLevel(void);
static void WorldTrade_SetupCellActors(WorldTradeWork *work);
static void WorldTrade_FreeCellActor(WorldTradeWork *work);
static void WorldTrade_ServerWaitTimeFunction(WorldTradeWork *work);
static void WorldTrade_SetPassive(BOOL main);

const GameProcFunctions WORLD_TRADE_PROC_FUNCTIONS = {
    WorldTradeProc_Init,
    WorldTradeProc_Main,
    WorldTradeProc_End,
};

static WorldTradeWork *sWorldTradeWork;

static WorldTradeSubProcFunction sSubProcessTable[][3] = {
    { WorldTrade_Enter_Init, WorldTrade_Enter_Main, WorldTrade_Enter_End },
    { WorldTrade_Title_Init, WorldTrade_Title_Main, WorldTrade_Title_End },
    { WorldTrade_MyPokemon_Init, WorldTrade_MyPokemon_Main, WorldTrade_MyPokemon_End },
    { WorldTrade_Partner_Init, WorldTrade_Partner_Main, WorldTrade_Partner_End },
    { WorldTrade_Search_Init, WorldTrade_Search_Main, WorldTrade_Search_End },
    { WorldTrade_Box_Init, WorldTrade_Box_Main, WorldTrade_Box_End },
    { WorldTrade_Deposit_Init, WorldTrade_Deposit_Main, WorldTrade_Deposit_End },
    { WorldTrade_Upload_Init, WorldTrade_Upload_Main, WorldTrade_Upload_End },
    { WorldTrade_Status_Init, WorldTrade_Status_Main, WorldTrade_Status_End },
    { WorldTrade_Demo_Init, WorldTrade_Demo_Main, WorldTrade_Demo_End },
};

static BOOL WorldTradeProc_Init(GameProc *proc, u32 *state, void *param, void *data) {
    WorldTradeParam *wtParam = param;
    WorldTradeWork *work;

    GFL_OvlLoad(OVERLAY_ID(189));
    GFL_OvlLoad(OVERLAY_ID(139));
    GFL_HeapCreateChild(HEAPID_USER, HEAPID_WORLD_TRADE, 0x30100);
    work = GFL_ProcInitSubsystem(proc, sizeof(WorldTradeWork), HEAPID_WORLD_TRADE);
    MI_CpuFill8(work, 0, sizeof(WorldTradeWork));
    sWorldTradeWork = work;

    work->demoPokemon = WorldTrade_AllocPartyPkm(HEAPID_WORLD_TRADE);
    work->procManager = CreateGameProcManager(HEAPID_WORLD_TRADE);
    work->tcbBuffer =
        GFL_HeapAllocate(HEAPID_WORLD_TRADE, GFL_TCBManagerCalculationAllocSize(8), FALSE, "worldtrade.c", 161);
    work->tcbManager = GFL_TCBManagerCreate(8, work->tcbBuffer);
    WorldTrade_PrintInit(&work->print, wtParam->config);

    work->wordSet = GFL_WordSetSystemCreate(11, 64, HEAPID_WORLD_TRADE);
    work->messageManager =
        GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_WORLDTRADE, HEAPID_WORLD_TRADE);
    work->lobbyMessageManager =
        GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_WIFI_CLUB, HEAPID_WORLD_TRADE);
    work->systemMessageManager =
        GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_WIFI_ERROR, HEAPID_WORLD_TRADE);
    work->monsNameManager =
        GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_SPECIES_NAMES, HEAPID_WORLD_TRADE);
    work->countryNameManager =
        GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_COUNTRY_NAMES, HEAPID_WORLD_TRADE);

    WorldTrade_InitWork(work, wtParam);
    GFL_BGSystemInitVRAM(0);
    WorldTrade_InitGraphics(work);
    GFL_SoundBGMSetPaused(FALSE);
    GFL_SoundBGMStopImmediate();
    return TRUE;
}

static BOOL WorldTradeProc_Main(GameProc *proc, u32 *state, void *param, void *data) {
    WorldTradeWork *work = data;

    if (GFL_NetIsInitialized()) {
        DWC_UpdateConnection();
        WmIcon_SetStrength(WorldTrade_WifiLinkLevel());
    }
    DpwTr_Process();
    work->procResult = GFL_ProcManagerUpdate(work->procManager);
    GFL_TCBManagerUpdate(work->tcbManager);
    WorldTrade_PrintMain(&work->print);

    switch (*state) {
    case WT_SEQUENCE_INIT:
        *state = sSubProcessTable[work->subProcess][0](work, *state);
        WorldTrade_WindowSetting();
        break;
    case WT_SEQUENCE_FADEIN:
        if (GFL_WipeIsFinished()) {
            *state = WT_SEQUENCE_MAIN;
        }
        break;
    case WT_SEQUENCE_MAIN:
        *state = sSubProcessTable[work->subProcess][1](work, *state);
        break;
    case WT_SEQUENCE_FADEOUT:
        if (GFL_WipeIsFinished()) {
            *state = sSubProcessTable[work->subProcess][2](work, *state);
            if (work->subprocFlag) {
                WorldTrade_SubLcdActorAdd(work);
                WorldTrade_SubLcdMatchObjAppear(work, work->searchResult, 0);
                work->subprocFlag = 0;
            }
        }
        break;
    case WT_SEQUENCE_OUT:
        *state = WT_SEQUENCE_END;
        break;
    case WT_SEQUENCE_END:
        return TRUE;
    }

    WorldTrade_ServerWaitTimeFunction(work);
    if (work->cellActorUnit != NULL) {
        CellActorSystem_Draw();
    }
    if (work->searchResultDelay > 0) {
        work->searchResultDelay--;
    }
    return FALSE;
}

static BOOL WorldTradeProc_End(GameProc *proc, u32 *state, void *param, void *data) {
    WorldTradeWork *work = data;

    GFL_SoundBGMStopImmediate();
    WorldTrade_ExitGraphics(work);
    WorldTrade_FreeWork(work);

    GFL_MessageDataFree(work->monsNameManager);
    GFL_MessageDataFree(work->systemMessageManager);
    GFL_MessageDataFree(work->lobbyMessageManager);
    GFL_MessageDataFree(work->messageManager);
    GFL_MessageDataFree(work->countryNameManager);
    GFL_WordSetSystemFree(work->wordSet);

    GFL_TCBManagerDelete(work->tcbManager);
    GFL_HeapFree(work->tcbBuffer);
    FreeGameProcManager(work->procManager);
    GFL_HeapFree(work->demoPokemon);
    WorldTrade_PrintExit(&work->print);

    GFL_ProcReleaseSubsystem(proc);
    GFL_HeapDelete(HEAPID_WORLD_TRADE);
    GFL_OvlUnload(OVERLAY_ID(139));
    GFL_OvlUnload(OVERLAY_ID(189));
    return TRUE;
}

static void WorldTrade_VBlankFunction(TCB *tcb, void *data) {
    WorldTradeWork *work = data;

    GFL_BGSystemUpdate();
    CellActorSystem_VBlank();
    if (work->vfunc != NULL) {
        work->vfunc(work);
        work->vfunc = NULL;
    }
    if (work->vfunc2 != NULL) {
        work->vfunc2(work);
    }
}

static void WorldTrade_VramBankSet(const BGSystemVRAMConfig *config) {
    GFL_BGSystemSetVRAMBanks(config);
}

static void WorldTrade_InitWork(WorldTradeWork *work, WorldTradeParam *param) {
    GFL_ASSERT(param->savedata != NULL);
    // GFL_ASSERT written out: the game prints the names this code had before, for worldTrade_data (worldtrade_data)
    if (!(param->worldTrade_data != NULL)) {
        GFL_DebugAssertFail("", 0, "param->worldtrade_data != NULL");
    }
    GFL_ASSERT(param->systemdata != NULL);
    // GFL_ASSERT written out: the game prints the names this code had before, for myParty (myparty)
    if (!(param->myParty != NULL)) {
        GFL_DebugAssertFail("", 0, "param->myparty != NULL");
    }
    // GFL_ASSERT written out: the game prints the names this code had before, for myBox (mybox)
    if (!(param->myBox != NULL)) {
        GFL_DebugAssertFail("", 0, "param->mybox != NULL");
    }
    GFL_ASSERT(param->wifilist != NULL);
    GFL_ASSERT(param->wifihistory != NULL);
    GFL_ASSERT(param->mystatus != NULL);
    GFL_ASSERT(param->config != NULL);
    GFL_ASSERT(param->record != NULL);

    work->param = param;
    work->subProcess = WORLD_TRADE_ENTER;
    WorldTrade_SubProcessChange(work, WORLD_TRADE_ENTER, WT_MODE_LOGIN);
    work->titleCursorPosition = 0;
    work->search.characterNo = 0;
    work->search.gender = 3;
    work->search.level_min = 0;
    work->search.level_max = 0;
    work->searchBackup.characterNo = 0;
    work->demoEnd = 0;
    work->boxTrayNumber = BOX_TRAY_PARTY;
    work->boxPokemonNumber = 0;
    work->boxSearchFlag = 0;
    work->subLcdTouchOK = 0;
    work->timeWaitWork = NULL;
    work->countryCode = 0;
}

static void WorldTrade_FreeWork(WorldTradeWork *work) {
}

static void WorldTrade_WindowSetting(void) {
    GXS_SetVisibleWnd(GX_WNDMASK_NONE);
    // The wireless strength icon sits in window 0, out of the fades
    GX_SetVisibleWnd(GX_WNDMASK_W0);
    G2_SetWnd0InsidePlane(GX_WND_PLANEMASK_BG0 | GX_WND_PLANEMASK_BG1 | GX_WND_PLANEMASK_BG2 | GX_WND_PLANEMASK_BG3 |
                              GX_WND_PLANEMASK_OBJ,
                          FALSE);
    G2_SetWndOutsidePlane(GX_WND_PLANEMASK_BG0 | GX_WND_PLANEMASK_BG1 | GX_WND_PLANEMASK_BG2 | GX_WND_PLANEMASK_BG3 |
                              GX_WND_PLANEMASK_OBJ,
                          TRUE);
    G2_SetWnd0Position(256 - 16, 0, 255, 16);
}

static const CellActorSystemSetup sCellActorSystemSetup = {
    0, 0, 0, 512, 4, 124, 4, 124, 0, 32, 32, 32, 32, 16, 16,
};

static void WorldTrade_InitCellActor(WorldTradeWork *work, const BGSystemVRAMConfig *vramConfig) {
    void *plttBuf;
    int animFile;
    int cellFile;
    int plttFile;
    int charFile;
    ArcTool *arc;
    NNSG2dPaletteData *pltt;
    u16 *colors;
    int i;

    arc = GFL_ArcSystemCreateFileHandle(ARCID_WORLDTRADE, HEAPID_WORLD_TRADE);
    CellActorSystem_Create(&sCellActorSystemSetup, vramConfig, HEAPID_WORLD_TRADE);
    work->cellActorUnit = CellActorUnit_Create(96, 0, HEAPID_WORLD_TRADE);

    work->cellActorResource[WT_CELL_ACTOR_RESOURCE_MAIN][WT_CELL_ACTOR_RESOURCE_CHAR] =
        CellActorSystem_LoadChars(arc, 0x11, TRUE, CELL_ACTOR_VRAM_MAIN, HEAPID_WORLD_TRADE);
    work->cellActorResource[WT_CELL_ACTOR_RESOURCE_MAIN][WT_CELL_ACTOR_RESOURCE_PLTT] =
        CellActorSystem_LoadPltt(arc, 8, CELL_ACTOR_VRAM_MAIN, 0, HEAPID_WORLD_TRADE);
    work->cellActorResource[WT_CELL_ACTOR_RESOURCE_MAIN][WT_CELL_ACTOR_RESOURCE_CELL] =
        CellActorSystem_LoadCellAnims(arc, 0x12, 0x13, HEAPID_WORLD_TRADE);
    work->cellActorResource[WT_CELL_ACTOR_RESOURCE_MAIN2][WT_CELL_ACTOR_RESOURCE_CHAR] =
        CellActorSystem_LoadChars(arc, 0x27, TRUE, CELL_ACTOR_VRAM_MAIN, HEAPID_WORLD_TRADE);
    work->cellActorResource[WT_CELL_ACTOR_RESOURCE_MAIN2][WT_CELL_ACTOR_RESOURCE_CELL] =
        CellActorSystem_LoadCellAnims(arc, 0x28, 0x29, HEAPID_WORLD_TRADE);
    work->cellActorResource[WT_CELL_ACTOR_RESOURCE_SUB][WT_CELL_ACTOR_RESOURCE_CHAR] =
        CellActorSystem_LoadChars(arc, 0x24, TRUE, CELL_ACTOR_VRAM_SUB, HEAPID_WORLD_TRADE);
    work->cellActorResource[WT_CELL_ACTOR_RESOURCE_SUB][WT_CELL_ACTOR_RESOURCE_PLTT] =
        CellActorSystem_LoadPltt(arc, 7, CELL_ACTOR_VRAM_SUB, 0, HEAPID_WORLD_TRADE);
    work->cellActorResource[WT_CELL_ACTOR_RESOURCE_SUB][WT_CELL_ACTOR_RESOURCE_CELL] =
        CellActorSystem_LoadCellAnims(arc, 0x25, 0x26, HEAPID_WORLD_TRADE);
    GFL_ArcToolFree(arc);

    // The Pokémon icons' palettes, and a copy at half brightness for icons that can't be chosen
    plttBuf = GFL_G2DIOReadNCLR(7, 0, &pltt, HEAPID_WORLD_TRADE);
    DC_FlushRange(pltt->pRawData, 0x60);
    GX_LoadOBJPltt(pltt->pRawData, 0xa0, 0x60);
    colors = pltt->pRawData;
    for (i = 0; i < 48; i++) {
        colors[i] =
            (((colors[i] >> 10) & 0x1f) / 2 << 10) | (((colors[i] >> 5) & 0x1f) / 2 << 5) | (colors[i] & 0x1f) / 2;
    }
    DC_FlushRange(pltt->pRawData, 0x60);
    GX_LoadOBJPltt(pltt->pRawData, 0x100, 0x60);
    GFL_HeapFree(plttBuf);

    if ((u8)getTrainerGender(work->param->mystatus) == 1) {
        charFile = 0x11;
        animFile = 0x10;
        cellFile = 0xf;
        plttFile = 6;
    } else {
        charFile = 0xe;
        animFile = 0xd;
        cellFile = 0xc;
        plttFile = 4;
    }
    arc = GFL_ArcSystemCreateFileHandle(ARCID_WIFI_2DCHAR, HEAPID_WORLD_TRADE);
    work->cellActorResource[WT_CELL_ACTOR_RESOURCE_HERO][WT_CELL_ACTOR_RESOURCE_CHAR] =
        CellActorSystem_LoadChars(arc, charFile, FALSE, CELL_ACTOR_VRAM_SUB, HEAPID_WORLD_TRADE);
    work->cellActorResource[WT_CELL_ACTOR_RESOURCE_HERO][WT_CELL_ACTOR_RESOURCE_PLTT] =
        CellActorSystem_LoadPlttRange(arc, plttFile, CELL_ACTOR_VRAM_SUB, 0, 0, 1, HEAPID_WORLD_TRADE);
    work->cellActorResource[WT_CELL_ACTOR_RESOURCE_HERO][WT_CELL_ACTOR_RESOURCE_CELL] =
        CellActorSystem_LoadCellAnims(arc, cellFile, animFile, HEAPID_WORLD_TRADE);
    GFL_ArcToolFree(arc);
}

static void WorldTrade_ShowOBJ(WorldTradeWork *work) {
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_OBJ, TRUE);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_OBJ, TRUE);
}

void WorldTrade_TouchWindowYesNoMake(WorldTradeWork *work, int y, int cgx, int palette, u8 passive) {
    WorldTrade_TouchWindowYesNoMakeEx(work, y, cgx, palette, 0, passive);
}

void WorldTrade_TouchWindowYesNoMakeEx(WorldTradeWork *wk, int y, int cgx, int palette, int frame, u8 passive) {
    // GFL_ASSERT written out: the game prints the names this code had before, for task_resource (task_res)
    if (!(wk->taskResource == NULL)) {
        GFL_DebugAssertFail("", 0, "wk->task_res == NULL");
    }
    GFL_ASSERT(wk->task_work == NULL);

    wk->taskResource =
        AppTaskMenuResource_Create((u8)frame, (u8)palette, wk->print.font, wk->print.printQueue, HEAPID_WORLD_TRADE);
    {
        AppTaskMenuItem items[2] = {
            { NULL, 0x39e3, 0 },
            { NULL, 0x39e3, 0 },
        };
        AppTaskMenuInit init;

        MI_CpuFill8(&init, 0, sizeof(AppTaskMenuInit));
        items[0].str = GFL_MessageDataLoadStringBufferNew(wk->messageManager, Worldtrade_Text_Yes);
        items[1].str = GFL_MessageDataLoadStringBufferNew(wk->messageManager, Worldtrade_Text_No);
        init.heapId = HEAPID_WORLD_TRADE;
        init.itemCount = 2;
        init.items = items;
        init.positionType = APP_TASKMENU_POSITION_BOTTOM_RIGHT;
        init.x = 32;
        init.y = y;
        init.width = 8;
        init.height = 3;
        wk->task_work = AppTaskMenu_Create(&init, wk->taskResource);
        GFL_StringBufFree(items[0].str);
        GFL_StringBufFree(items[1].str);
    }

    if (passive) {
        BOOL isMain = FALSE;

        if (frame <= 3) {
            isMain = TRUE;
        }
        WorldTrade_SetPassive(isMain);
    }
}

void WorldTrade_TouchWindowYesNoDel(WorldTradeWork *work) {
    if (work->task_work != NULL) {
        AppTaskMenu_Free(work->task_work);
        work->task_work = NULL;
    }
    if (work->taskResource != NULL) {
        AppTaskMenuResource_Free(work->taskResource);
        work->taskResource = NULL;
    }
}

u32 WorldTrade_TouchSwMain(WorldTradeWork *work) {
    u32 ret = WT_YESNO_WAIT;

    if (work->task_work != NULL) {
        AppTaskMenu_Update(work->task_work);
        if (AppTaskMenu_IsFlashFinished(work->task_work)) {
            ret = AppTaskMenu_GetCursorPosition(work->task_work);
            if (ret == 0) {
                ret = WT_YESNO_YES;
            } else if (ret == 1) {
                ret = WT_YESNO_COUNT;
            }
            WorldTrade_ClearPassive();
        }
    }
    return ret;
}

void WorldTrade_SelectBoxInit(WorldTradeWork *wk, u8 frame, int count, int y) {
    int i;

    // GFL_ASSERT written out: the game prints the names this code had before, for task_resource (task_res)
    if (!(wk->taskResource == NULL)) {
        GFL_DebugAssertFail("", 0, "wk->task_res == NULL");
    }
    GFL_ASSERT(wk->task_work == NULL);

    wk->taskResource = AppTaskMenuResource_Create(frame, 10, wk->print.font, wk->print.printQueue, HEAPID_WORLD_TRADE);
    {
        AppTaskMenuItem itemWork[3] = {
            { NULL, 0x39e3, 0 },
            { NULL, 0x39e3, 0 },
            { NULL, 0x39e3, 0 },
        };
        AppTaskMenuInit init;

        MI_CpuFill8(&init, 0, sizeof(AppTaskMenuInit));
        // The assert prints its expression with these spaces
        // clang-format off
        GFL_ASSERT(count <= NELEMS( itemWork ));
        // clang-format on
        for (i = 0; i < count; i++) {
            itemWork[i].str = wk->menuList[i].text;
        }
        init.heapId = HEAPID_WORLD_TRADE;
        init.itemCount = count;
        init.items = itemWork;
        init.positionType = APP_TASKMENU_POSITION_BOTTOM_RIGHT;
        init.x = 32;
        init.y = y;
        init.width = 13;
        init.height = 3;
        wk->task_work = AppTaskMenu_Create(&init, wk->taskResource);
    }
    WorldTrade_SetPassive(TRUE);
}

int WorldTrade_SelectBoxMain(WorldTradeWork *work) {
    int ret = -1;

    if (work->task_work != NULL) {
        AppTaskMenu_Update(work->task_work);
        if (AppTaskMenu_IsFlashFinished(work->task_work)) {
            ret = AppTaskMenu_GetCursorPosition(work->task_work) + 1;
            WorldTrade_ClearPassive();
        }
    }
    return ret;
}

void WorldTrade_SelectBoxEnd(WorldTradeWork *work) {
    if (work->task_work != NULL) {
        AppTaskMenu_Free(work->task_work);
        work->task_work = NULL;
    }
    if (work->taskResource != NULL) {
        AppTaskMenuResource_Free(work->taskResource);
        work->taskResource = NULL;
    }
    WorldTrade_ClearPassive();
}

void WorldTrade_SetNextSequence(WorldTradeWork *work, int toSequence, int nextSequence) {
    work->subprocessSequence = toSequence;
    work->subprocessNextSequence = nextSequence;
}

void WorldTrade_ActorPosition(CellActor *actor, int x, int y) {
    CellActorPosition pos;

    pos.x = x;
    pos.y = y;
    CellActor_SetSurfacePosition(actor, &pos, 1);
}

static int WorldTrade_WifiLinkLevel(void) {
    return 3 - DWC_GetLinkLevel();
}

void WorldTrade_SubProcessChange(WorldTradeWork *work, int subProcess, int mode) {
    work->subNextProcess = subProcess;
    work->subProcessMode = mode;
}

void WorldTrade_SubProcessUpdate(WorldTradeWork *work) {
    work->oldSubProcess = work->subProcess;
    work->subProcess = work->subNextProcess;
}

int WorldTrade_GetTalkSpeed(WorldTradeWork *work) {
    return TextSpeed_GetCurrentWait();
}

static const BGSystemVRAMConfig sWorldTradeVRAMConfig = {
    GX_VRAM_BG_128_D,   GX_VRAM_BGEXTPLTT_NONE,  GX_VRAM_SUB_BG_128_C,        GX_VRAM_SUB_BGEXTPLTT_NONE,
    GX_VRAM_OBJ_256_AB, GX_VRAM_OBJEXTPLTT_NONE, GX_VRAM_SUB_OBJ_16_I,        GX_VRAM_SUB_OBJEXTPLTT_NONE,
    GX_VRAM_TEX_NONE,   GX_VRAM_TEXPLTT_NONE,    GX_OBJVRAMMODE_CHAR_1D_128K, GX_OBJVRAMMODE_CHAR_1D_128K,
};

static void WorldTrade_SetupCellActors(WorldTradeWork *work) {
    WorldTrade_VramBankSet(&sWorldTradeVRAMConfig);
    WorldTrade_InitCellActor(work, &sWorldTradeVRAMConfig);
    WorldTrade_ShowOBJ(work);
}

static void WorldTrade_FreeCellActor(WorldTradeWork *work) {
    WorldTrade_FreeFieldObjData(work);
    CellActorSystem_FreePltt(work->cellActorResource[WT_CELL_ACTOR_RESOURCE_HERO][WT_CELL_ACTOR_RESOURCE_PLTT]);
    CellActorSystem_FreeChars(work->cellActorResource[WT_CELL_ACTOR_RESOURCE_HERO][WT_CELL_ACTOR_RESOURCE_CHAR]);
    CellActorSystem_FreeCellAnims(work->cellActorResource[WT_CELL_ACTOR_RESOURCE_HERO][WT_CELL_ACTOR_RESOURCE_CELL]);
    CellActorSystem_FreePltt(work->cellActorResource[WT_CELL_ACTOR_RESOURCE_SUB][WT_CELL_ACTOR_RESOURCE_PLTT]);
    CellActorSystem_FreeChars(work->cellActorResource[WT_CELL_ACTOR_RESOURCE_SUB][WT_CELL_ACTOR_RESOURCE_CHAR]);
    CellActorSystem_FreeCellAnims(work->cellActorResource[WT_CELL_ACTOR_RESOURCE_SUB][WT_CELL_ACTOR_RESOURCE_CELL]);
    CellActorSystem_FreePltt(work->cellActorResource[WT_CELL_ACTOR_RESOURCE_MAIN][WT_CELL_ACTOR_RESOURCE_PLTT]);
    CellActorSystem_FreeChars(work->cellActorResource[WT_CELL_ACTOR_RESOURCE_MAIN][WT_CELL_ACTOR_RESOURCE_CHAR]);
    CellActorSystem_FreeCellAnims(work->cellActorResource[WT_CELL_ACTOR_RESOURCE_MAIN][WT_CELL_ACTOR_RESOURCE_CELL]);
    CellActorSystem_FreeChars(work->cellActorResource[WT_CELL_ACTOR_RESOURCE_MAIN2][WT_CELL_ACTOR_RESOURCE_CHAR]);
    CellActorSystem_FreeCellAnims(work->cellActorResource[WT_CELL_ACTOR_RESOURCE_MAIN2][WT_CELL_ACTOR_RESOURCE_CELL]);
    CellActorUnit_Delete(work->cellActorUnit);
    work->cellActorUnit = NULL;
    CellActorSystem_Delete();
}

static void WorldTrade_ServerWaitTimeFunction(WorldTradeWork *work) {
    if (work->serverWaitTime != 0) {
        work->serverWaitTime--;
    }
}

void WorldTrade_BoxPokemonNumberGetStart(WorldTradeWork *work) {
    work->boxSearchFlag = 1;
    work->boxPokemonNumber = 0;
}

void WorldTrade_TimeIconAdd(WorldTradeWork *work) {
    work->timeWaitWork = WaitIcon_Create(GFL_VBlankGetTCBManager(), work->messageWindow, 15, 16, HEAPID_WORLD_TRADE);
}

void WorldTrade_TimeIconDel(WorldTradeWork *work) {
    if (work->timeWaitWork != NULL) {
        WaitIcon_Free(work->timeWaitWork);
        work->timeWaitWork = NULL;
        BmpWindow_FlushMap(work->messageWindow);
        GFL_BGSystemLoadScript(BmpWindow_GetBGIndex(work->messageWindow));
    }
}

void WorldTrade_CellActor_PositionChange(CellActor *actor, int x, int y) {
    CellActorPosition pos;

    pos.x = x;
    pos.y = y;
    CellActor_SetSurfacePosition(actor, &pos, 0);
}

// Darkens a screen behind a menu
static void WorldTrade_SetPassive(BOOL main) {
    if (main) {
        G2x_SetBlendBrightness_(
            REG_BLDCNT_ADDR,
            GX_BLEND_PLANEMASK_BG1 | GX_BLEND_PLANEMASK_BG2 | GX_BLEND_PLANEMASK_BG3 | GX_BLEND_PLANEMASK_OBJ, -7);
    } else {
        G2x_SetBlendBrightness_(
            REG_DB_BLDCNT_ADDR,
            GX_BLEND_PLANEMASK_BG1 | GX_BLEND_PLANEMASK_BG2 | GX_BLEND_PLANEMASK_BG3 | GX_BLEND_PLANEMASK_OBJ, -7);
    }
}

void WorldTrade_SetPassiveKeepBG2(BOOL main) {
    if (main) {
        G2x_SetBlendBrightness_(
            REG_BLDCNT_ADDR,
            GX_BLEND_PLANEMASK_BG0 | GX_BLEND_PLANEMASK_BG1 | GX_BLEND_PLANEMASK_BG3 | GX_BLEND_PLANEMASK_OBJ, -7);
    } else {
        G2x_SetBlendBrightness_(
            REG_DB_BLDCNT_ADDR,
            GX_BLEND_PLANEMASK_BG0 | GX_BLEND_PLANEMASK_BG1 | GX_BLEND_PLANEMASK_BG3 | GX_BLEND_PLANEMASK_OBJ, -7);
    }
}

void WorldTrade_ClearPassive(void) {
    G2_BlendNone();
    G2S_BlendNone();
}

void WorldTrade_InitGraphics(WorldTradeWork *work) {
    GFL_BGSystemDisableAllA();
    GFL_BGSystemDisableAllB();
    GFL_BGSystemSetEnabledBGsA(0);
    GFL_BGSystemSetEnabledBGsB(0);
    WorldTrade_SetupCellActors(work);
    GFL_BGSystemCreate(HEAPID_WORLD_TRADE);
    BmpWindow_InitAllocator(HEAPID_WORLD_TRADE);
    {
        BGSystemLCDConfig config = { GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BGMODE_0, GX_BG0_AS_2D };
        GFL_BGSystemSetLCDConfig(&config);
    }
    WorldTrade_WindowSetting();
    G2_BlendNone();
    G2S_BlendNone();
    if (work->vblankTask == NULL) {
        work->vblankTask = GFL_VBlankTCBAdd(WorldTrade_VBlankFunction, work, 0);
    }
}

void WorldTrade_ExitGraphics(WorldTradeWork *work) {
    if (work->vblankTask != NULL) {
        GFL_TCBRemove(work->vblankTask);
        work->vblankTask = NULL;
    }
    G2_BlendNone();
    G2S_BlendNone();
    WorldTrade_FreeCellActor(work);
    BmpWindow_FreeAllocator();
    GFL_BGSystemFree();
    GX_SetVisibleWnd(GX_WNDMASK_NONE);
    GXS_SetVisibleWnd(GX_WNDMASK_NONE);
}

void WorldTrade_ShowFatalError(WorldTradeWork *work) {
    GameData_CancelSave(GSYS_GetGameData(work->param->gsys));
    GFL_NetErrorShowWifi(0x29);
}
