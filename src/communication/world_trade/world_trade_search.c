// The ROM names this file worldtrade_search.c.
#include "types.h"
#include "communication/world_trade/world_trade_local.h"
#include "constants/arc.h"
#include "constants/sound.h"
#include "dpw/dpw_tr.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_graphics.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_key.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/input/input_ui.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/net/net_state.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/gx.h"
#include "nitro/hw.h"
#include "pml/pml_pokemon_personal.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_bmp_menu_list.h"
#include "system/ui/ui_bmp_window_frame.h"
#include "system/ui/ui_wipe.h"

// The Global Trade Station's search screen, where the player sets the Pokémon, gender, level and country to look for,
// asks the server, and picks one of the trainers found on the lower screen. The names are ours, guessed

enum {
    SEARCH_SEQUENCE_START,
    SEARCH_SEQUENCE_MAIN,
    SEARCH_SEQUENCE_END,
    SEARCH_SEQUENCE_END_TO_ENTER,
    SEARCH_SEQUENCE_INPUT_POKENAME_MES,
    SEARCH_SEQUENCE_POKENAME_SELECT_LIST,
    SEARCH_SEQUENCE_POKENAME_SELECT_WAIT,
    SEARCH_SEQUENCE_SEX_SELECT_MES,
    SEARCH_SEQUENCE_SEX_SELECT_LIST,
    SEARCH_SEQUENCE_SEX_SELECT_WAIT,
    SEARCH_SEQUENCE_LEVEL_SELECT_MES,
    SEARCH_SEQUENCE_LEVEL_SELECT_LIST,
    SEARCH_SEQUENCE_LEVEL_SELECT_WAIT,
    SEARCH_SEQUENCE_COUNTRY_SELECT_MES,
    SEARCH_SEQUENCE_COUNTRY_SELECT_LIST,
    SEARCH_SEQUENCE_COUNTRY_SELECT_WAIT,
    SEARCH_SEQUENCE_SEARCH_CHECK,
    SEARCH_SEQUENCE_SERVER_QUERY,
    SEARCH_SEQUENCE_SERVER_RESULT,
    SEARCH_SEQUENCE_SEARCH_RESULT_MESSAGE,
    SEARCH_SEQUENCE_SEARCH_RESULT_MESSAGE_WAIT,
    SEARCH_SEQUENCE_RESULT_TOUCH_MESSAGE,
    SEARCH_SEQUENCE_SERVER_QUERY_FAILURE,
    SEARCH_SEQUENCE_MES_WAIT,
    SEARCH_SEQUENCE_MES_WAIT_KEY,
    SEARCH_SEQUENCE_MES_WAIT_FRAMES,
    SEARCH_SEQUENCE_YESNO,
    SEARCH_SEQUENCE_YESNO_SELECT,
    SEARCH_SEQUENCE_TO_MAIN,
    SEARCH_SEQUENCE_SEARCH_ERROR_MES,
    SEARCH_SEQUENCE_ERROR_DISCONNECT_MES1,
    SEARCH_SEQUENCE_ERROR_DISCONNECT_MES2,
    SEARCH_SEQUENCE_EXCHANGE_SCREEN1,
    SEARCH_SEQUENCE_RETURN_SCREEN2,
    SEARCH_SEQUENCE_EXCHANGE_MAIN,
    SEARCH_SEQUENCE_CURSOR_DECIDE_WAIT,
    SEARCH_SEQUENCE_CURSOR_QUIT_WAIT,
    SEARCH_SEQUENCE_CURSOR_VIEW_WAIT,
};

// Where the cursor is: the conditions on the left, the buttons on the right
enum {
    CURSOR_POSITION_POKEMON,
    CURSOR_POSITION_SEX,
    CURSOR_POSITION_LEVEL,
    CURSOR_POSITION_NATION,
    CURSOR_POSITION_VIEW,
    CURSOR_POSITION_SEARCH,
    CURSOR_POSITION_BACK,
    CURSOR_POSITION_COUNT,
};

// The text color of the conditions and of the labels
#define SEARCH_INFO_COLOR 0x3c40
#define SEARCH_LABEL_COLOR 0x440

// The frames to wait for the server before giving up
#define SEARCH_TIMEOUT (30 * 60 * 4)

static void Search_BgInit(void);
static void Search_BgExit(void);
static void Search_BgGraphicSet(WorldTradeWork *work);
static void Search_SetCellActor(WorldTradeWork *work);
static void Search_DelCellActor(WorldTradeWork *work);
static void Search_BmpWindowInit(WorldTradeWork *work);
static void Search_BmpWindowDelete(WorldTradeWork *work);
static void Search_InitWork(WorldTradeWork *work);
static void Search_FreeWork(WorldTradeWork *work);
static int Search_SubSequenceStart(WorldTradeWork *work);
static int Search_TouchPanelFunction(WorldTradeWork *work);
static void Search_DecideFunction(WorldTradeWork *work, int decide);
static int Search_SubSequenceMain(WorldTradeWork *work);
static int Search_SubSequenceSearchCheck(WorldTradeWork *work);
static int Search_SubSequenceServerQuery(WorldTradeWork *work);
static int Search_SubSequenceServerResult(WorldTradeWork *work);
static int Search_SubSequenceSearchResultMessage(WorldTradeWork *work);
static int Search_SubSequenceSearchResultMessageWait(WorldTradeWork *work);
static int Search_SubSequenceResultTouchMessage(WorldTradeWork *work);
static int Search_SubSequenceServerQueryFailure(WorldTradeWork *work);
static int Search_SubSequenceErrorDisconnectMessage1(WorldTradeWork *work);
static int Search_SubSequenceErrorDisconnectMessage2(WorldTradeWork *work);
static int Search_CursorPositionGet(WorldTradeWork *work);
static void Search_CursorMove(WorldTradeWork *work);
static void Search_TouchCursorMove(WorldTradeWork *work, int touch);
static int Search_SubSequenceEnd(WorldTradeWork *work);
static int Search_SubSequenceEndToEnter(WorldTradeWork *work);
static int Search_SubSequenceInputPokenameMessage(WorldTradeWork *work);
static int Search_SubSequencePokenameSelectList(WorldTradeWork *work);
static int Search_SubSequencePokenameSelectWait(WorldTradeWork *work);
static int Search_SubSequenceSexSelectMes(WorldTradeWork *work);
static int Search_SubSequenceSexSelectList(WorldTradeWork *work);
static int Search_SubSequenceSexSelectWait(WorldTradeWork *work);
static int Search_SubSequenceLevelSelectMes(WorldTradeWork *work);
static int Search_SubSequenceLevelSelectList(WorldTradeWork *work);
static int Search_SubSequenceLevelSelectWait(WorldTradeWork *work);
static int Search_SubSequenceCountrySelectMes(WorldTradeWork *work);
static int Search_SubSequenceCountrySelectList(WorldTradeWork *work);
static int Search_SubSequenceCountrySelectWait(WorldTradeWork *work);
static int Search_SubSequenceYesNumber(WorldTradeWork *work);
static int Search_SubSequenceYesNoSelect(WorldTradeWork *work);
static int Search_SubSequenceToMain(WorldTradeWork *work);
static int Search_SubSequenceSearchErrorMessage(WorldTradeWork *work);
static int Search_SubSequenceMessageWait(WorldTradeWork *work);
static int Search_SubSequenceMessageWaitKey(WorldTradeWork *work);
static int Search_SubSequenceMessageWaitFrames(WorldTradeWork *work);
static int Search_SubSequenceExchangeScreen1(WorldTradeWork *work);
static int Search_SubSequenceReturnScreen2(WorldTradeWork *work);
static int Search_SubSequenceExchangeMain(WorldTradeWork *work);
static int Search_SubSequenceCursorDecideWait(WorldTradeWork *work);
static int Search_SubSequenceCursorQuitWait(WorldTradeWork *work);
static int Search_SubSequenceCursorViewWait(WorldTradeWork *work);
static void Search_SubSequenceMessagePrint(WorldTradeWork *work, int messageNumber, int wait, int flag, u16 data);
static void Search_WantLabelPrint(BmpWindow **win, BmpWindow **countryWindow, MessageData *messageManager,
                                  WorldTradePrint *print);
static void Search_FriendViewButtonPrint(BmpWindow *win, MessageData *messageManager, int flag, WorldTradePrint *print);
static BOOL Search_DpwSearchCompare(const Dpw_Tr_PokemonSearchData *s1, const Dpw_Tr_PokemonSearchData *s2,
                                    int countryCode1, int countryCode2);
static void Search_SlideScreenVFunction(WorldTradeWork *work);
static void Search_BgBlendSet(int rate);

// The cursor's position, its animation and its animation when chosen, at each place
static u16 sSearchCursorPosition[CURSOR_POSITION_COUNT][4] = {
    { 0, 0, 2, 11 },    { 0, 40, 2, 11 },   { 0, 80, 2, 11 },    { 0, 120, 2, 11 },
    { 192, 32, 3, 12 }, { 192, 72, 3, 12 }, { 192, 112, 3, 12 },
};

static int (*sSearchSubSequenceTable[])(WorldTradeWork *work) = {
    Search_SubSequenceStart,
    Search_SubSequenceMain,
    Search_SubSequenceEnd,
    Search_SubSequenceEndToEnter,
    Search_SubSequenceInputPokenameMessage,
    Search_SubSequencePokenameSelectList,
    Search_SubSequencePokenameSelectWait,
    Search_SubSequenceSexSelectMes,
    Search_SubSequenceSexSelectList,
    Search_SubSequenceSexSelectWait,
    Search_SubSequenceLevelSelectMes,
    Search_SubSequenceLevelSelectList,
    Search_SubSequenceLevelSelectWait,
    Search_SubSequenceCountrySelectMes,
    Search_SubSequenceCountrySelectList,
    Search_SubSequenceCountrySelectWait,
    Search_SubSequenceSearchCheck,
    Search_SubSequenceServerQuery,
    Search_SubSequenceServerResult,
    Search_SubSequenceSearchResultMessage,
    Search_SubSequenceSearchResultMessageWait,
    Search_SubSequenceResultTouchMessage,
    Search_SubSequenceServerQueryFailure,
    Search_SubSequenceMessageWait,
    Search_SubSequenceMessageWaitKey,
    Search_SubSequenceMessageWaitFrames,
    Search_SubSequenceYesNumber,
    Search_SubSequenceYesNoSelect,
    Search_SubSequenceToMain,
    Search_SubSequenceSearchErrorMessage,
    Search_SubSequenceErrorDisconnectMessage1,
    Search_SubSequenceErrorDisconnectMessage2,
    Search_SubSequenceExchangeScreen1,
    Search_SubSequenceReturnScreen2,
    Search_SubSequenceExchangeMain,
    Search_SubSequenceCursorDecideWait,
    Search_SubSequenceCursorQuitWait,
    Search_SubSequenceCursorViewWait,
};

int WorldTrade_Search_Init(WorldTradeWork *work, int seq) {
    WorldTradeInputHeader header;

    Search_InitWork(work);
    Search_BgInit();
    Search_BgGraphicSet(work);
    Search_BmpWindowInit(work);
    Search_SetCellActor(work);
    WorldTrade_SubLcdBgInit(work, 0, 0);
    WorldTrade_SubLcdWindowGraphicSet(work);
    WorldTrade_SubLcdExplainPut(work, 4);
    work->subLcdBgKeep = 0;

    // The header's config is left unset
    header.menuWindow = work->menuWindow;
    header.backWindow = &work->backWindow;
    header.cursorActor = work->subCursorActor;
    header.arrowActor[0] = work->boxArrowActor[0];
    header.arrowActor[1] = work->boxArrowActor[1];
    header.searchCursorActor = work->cursorActor;
    header.messageManager = work->messageManager;
    header.monsNameManager = work->monsNameManager;
    header.countryNameManager = work->countryNameManager;
    header.dex = work->param->pokedex;
    header.sinnohTable = work->dw->sinnohTable;
    work->inputWork = WorldTrade_Input_Init(&header, 2, INPUT_SITUATION_SEARCH);

    Search_WantLabelPrint(&work->infoWindow[0], work->countryWindow, work->messageManager, &work->print);
    Search_FriendViewButtonPrint(work->infoWindow[8], work->messageManager, work->subLcdTouchOK, &work->print);
    WorldTrade_PokemonNamePrint(work->infoWindow[1], work->monsNameManager, work->search.characterNo,
                                WT_TEXT_ALIGN_LEFT, 0, SEARCH_INFO_COLOR, &work->print);
    WorldTrade_SexPrint(work->infoWindow[3], work->messageManager, work->search.gender, 1, 0, WT_TEXT_ALIGN_LEFT,
                        SEARCH_INFO_COLOR, &work->print);
    WorldTrade_WantLevelPrint(
        work->infoWindow[5], work->messageManager,
        WorldTrade_LevelTermGet(work->search.level_min, work->search.level_max, LEVEL_PRINT_TABLE_SEARCH),
        WT_TEXT_ALIGN_LEFT, 0, SEARCH_INFO_COLOR, LEVEL_PRINT_TABLE_SEARCH, &work->print);
    WorldTrade_CountryPrint(work->countryWindow[1], work->countryNameManager, work->messageManager, work->countryCode,
                            WT_TEXT_ALIGN_LEFT, 0, SEARCH_INFO_COLOR, &work->print);

    work->vfunc2 = Search_SlideScreenVFunction;
    if (work->subProcessMode == WT_MODE_SEARCH_FROM_TITLE) {
        GFL_WipeSet(WIPE_MODE_MAIN, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, 0, 6, 1, HEAPID_WORLD_TRADE);
    }
    work->subprocessSequence = SEARCH_SEQUENCE_START;
    return WT_SEQUENCE_FADEIN;
}

int WorldTrade_Search_Main(WorldTradeWork *work, int seq) {
    int ret = sSearchSubSequenceTable[work->subprocessSequence](work);
    int i;

    for (i = 0; i < 8; i++) {
        WorldTrade_ActorPosition(work->subActor[i], work->subActorY[i][0], work->subActorY[i][1] + work->drawOffset);
    }
    WorldTrade_CellActor_PositionChange(work->cursorActor, sSearchCursorPosition[Search_CursorPositionGet(work)][0],
                                        sSearchCursorPosition[Search_CursorPositionGet(work)][1] - work->drawOffset);
    WorldTrade_ActorPosition(work->promptDsActor, 55, work->drawOffset + 168);
    return ret;
}

int WorldTrade_Search_End(WorldTradeWork *work, int seq) {
    work->vfunc2 = NULL;
    WorldTrade_Input_Exit(work->inputWork);
    Search_DelCellActor(work);
    Search_FreeWork(work);
    Search_BmpWindowDelete(work);
    Search_BgExit();
    if (work->subNextProcess == WORLD_TRADE_TITLE) {
        work->subLcdBgKeep = 1;
    }
    WorldTrade_SubLcdBgExit(work);
    CellActor_SetVisible(work->promptDsActor, FALSE);
    WorldTrade_SubProcessUpdate(work);
    return WT_SEQUENCE_INIT;
}

static void Search_BgInit(void) {
    {
        BGSystemLCDConfig config = { GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BGMODE_0, GX_BG0_AS_2D };
        u32 enabled = GFL_BGSystemGetEnabledBGsB();

        GFL_BGSystemSetLCDConfig(&config);
        GFL_BGSystemSetEnabledBGsB(enabled);
    }
    {
        BGSetup setup = {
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
            0,
            GX_BG_AREAOVER_XLU,
            FALSE,
        };
        GFL_BGSystemCreateBG(0, &setup, BGMODE_TEXT);
        GFL_BGSystemClearScript(0);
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
            GX_BG_SCRBASE(0x0800),
            GX_BG_CHARBASE(0x0c000),
            0x8000,
            GX_BG_EXTPLTT_01,
            3,
            GX_BG_AREAOVER_XLU,
            FALSE,
        };
        GFL_BGSystemCreateBG(1, &setup, BGMODE_TEXT);
        GFL_BGSystemClearScript(1);
        GFL_BGSystemSetBGEnabled(1, TRUE);
    }
    {
        BGSetup setup = {
            0,
            0,
            0x800,
            0,
            BGRES_256x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE(0x1000),
            GX_BG_CHARBASE(0x08000),
            0x8000,
            GX_BG_EXTPLTT_01,
            1,
            GX_BG_AREAOVER_XLU,
            FALSE,
        };
        GFL_BGSystemCreateBG(2, &setup, BGMODE_TEXT);
        GFL_BGSystemClearScript(2);
        GFL_BGSystemSetBGEnabled(2, TRUE);
    }
    {
        BGSetup setup = {
            0,
            0,
            0x800,
            0,
            BGRES_256x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE(0x1800),
            GX_BG_CHARBASE(0x1c000),
            0x8000,
            GX_BG_EXTPLTT_01,
            2,
            GX_BG_AREAOVER_XLU,
            FALSE,
        };
        GFL_BGSystemCreateBG(3, &setup, BGMODE_TEXT);
        GFL_BGSystemClearScript(3);
        GFL_BGSystemSetBGEnabled(3, TRUE);
    }
    GFL_BGSystemClearCharCore(2, 32, 0, HEAPID_WORLD_TRADE);
    GFL_BGSystemClearCharCore(0, 32, 0, HEAPID_WORLD_TRADE);
    GFL_BGSystemClearCharCore(3, 32, 0, HEAPID_WORLD_TRADE);
}

static void Search_BgExit(void) {
    GFL_BGSystemReleaseBG(2);
    GFL_BGSystemReleaseBG(1);
    GFL_BGSystemReleaseBG(0);
    GFL_BGSystemReleaseBG(3);
}

static void Search_BgGraphicSet(WorldTradeWork *work) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_WORLDTRADE, HEAPID_WORLD_TRADE);

    GFL_G2DIOLoadArcNCLRDefault(arc, 2, 0, 0, 0x60, HEAPID_WORLD_TRADE);
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, 0, 0x1a0, 0x20, HEAPID_WORLD_TRADE);
    LoadSystemMessageBox(0, 1, 14, 0, HEAPID_WORLD_TRADE);
    LoadSystemMessageBox(0, 31, 11, 0, HEAPID_WORLD_TRADE);
    GFL_BGSystemLoadArcNCGRStatic(arc, 11, 1, 0, 0, TRUE, HEAPID_WORLD_TRADE);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 23, 1, 0, 0, TRUE, HEAPID_WORLD_TRADE);
    GFL_BGSystemLoadArcNCGRStatic(arc, 12, 2, 0, 0, TRUE, HEAPID_WORLD_TRADE);
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, 4, 0x20, 0x20, HEAPID_WORLD_TRADE);
    GFL_ArcToolFree(arc);
}

static void Search_SetCellActor(WorldTradeWork *work) {
    CellActorSetup setup;

    MI_CpuFill8(&setup, 0, sizeof(CellActorSetup));
    setup.x = sSearchCursorPosition[0][0];
    setup.y = sSearchCursorPosition[0][1];
    work->cursorActor = CellActor_Create(
        work->cellActorUnit, work->cellActorResource[WT_CELL_ACTOR_RESOURCE_MAIN2][WT_CELL_ACTOR_RESOURCE_CHAR],
        work->cellActorResource[WT_CELL_ACTOR_RESOURCE_MAIN][WT_CELL_ACTOR_RESOURCE_PLTT],
        work->cellActorResource[WT_CELL_ACTOR_RESOURCE_MAIN2][WT_CELL_ACTOR_RESOURCE_CELL], &setup, 0,
        HEAPID_WORLD_TRADE);
    CellActor_SetAutoAnim(work->cursorActor, TRUE);
    CellActor_SetSequence(work->cursorActor, sSearchCursorPosition[0][2]);
    CellActor_SetBgPriority(work->cursorActor, 1);
    if (GCTX_HIDIsUsingTouch() == TRUE) {
        CellActor_SetVisible(work->cursorActor, FALSE);
    } else {
        CellActor_SetVisible(work->cursorActor, TRUE);
    }

    setup.x = 160;
    setup.y = 32;
    work->subCursorActor = CellActor_Create(
        work->cellActorUnit, work->cellActorResource[WT_CELL_ACTOR_RESOURCE_MAIN2][WT_CELL_ACTOR_RESOURCE_CHAR],
        work->cellActorResource[WT_CELL_ACTOR_RESOURCE_MAIN][WT_CELL_ACTOR_RESOURCE_PLTT],
        work->cellActorResource[WT_CELL_ACTOR_RESOURCE_MAIN2][WT_CELL_ACTOR_RESOURCE_CELL], &setup, 0,
        HEAPID_WORLD_TRADE);
    CellActor_SetSequence(work->subCursorActor, 4);
    CellActor_SetVisible(work->subCursorActor, FALSE);

    setup.x = 228;
    setup.y = 117;
    work->boxArrowActor[0] = CellActor_Create(
        work->cellActorUnit, work->cellActorResource[WT_CELL_ACTOR_RESOURCE_MAIN][WT_CELL_ACTOR_RESOURCE_CHAR],
        work->cellActorResource[WT_CELL_ACTOR_RESOURCE_MAIN][WT_CELL_ACTOR_RESOURCE_PLTT],
        work->cellActorResource[WT_CELL_ACTOR_RESOURCE_MAIN][WT_CELL_ACTOR_RESOURCE_CELL], &setup, 0,
        HEAPID_WORLD_TRADE);
    CellActor_SetSequence(work->boxArrowActor[0], 38);
    CellActor_SetVisible(work->boxArrowActor[0], FALSE);

    setup.x = 140;
    work->boxArrowActor[1] = CellActor_Create(
        work->cellActorUnit, work->cellActorResource[WT_CELL_ACTOR_RESOURCE_MAIN][WT_CELL_ACTOR_RESOURCE_CHAR],
        work->cellActorResource[WT_CELL_ACTOR_RESOURCE_MAIN][WT_CELL_ACTOR_RESOURCE_PLTT],
        work->cellActorResource[WT_CELL_ACTOR_RESOURCE_MAIN][WT_CELL_ACTOR_RESOURCE_CELL], &setup, 0,
        HEAPID_WORLD_TRADE);
    CellActor_SetSequence(work->boxArrowActor[1], 39);
    CellActor_SetVisible(work->boxArrowActor[1], FALSE);

    GFL_NetSetIconScreen(FALSE, HEAPID_WORLD_TRADE);
}

static void Search_DelCellActor(WorldTradeWork *work) {
    CellActor_Delete(work->cursorActor);
    CellActor_Delete(work->subCursorActor);
    CellActor_Delete(work->boxArrowActor[0]);
    CellActor_Delete(work->boxArrowActor[1]);
}

// The windows of the search's conditions, of its buttons and of its country
static const u16 sSearchCountryWindowPosition[2][2] = {
    { 1, 16 },
    { 2, 18 },
};

static const u16 sSearchButtonWindowPosition[3][2] = {
    { 22, 8 },
    { 22, 13 },
    { 22, 3 },
};

static const u16 sSearchInfoWindowPosition[6][2] = {
    { 1, 1 }, { 2, 3 }, { 1, 6 }, { 2, 8 }, { 1, 11 }, { 2, 13 },
};

static void Search_BmpWindowInit(WorldTradeWork *work) {
    BmpWindow *win;
    int i;

    work->messageWindow = BmpWindow_CreateDynamic(0, 2, 21, 27, 2, 13, TRUE);
    GFL_BitmapFill(BmpWindow_GetBitmap(work->messageWindow), 0);
    win = work->messageWindow;
    BmpWindow_FlushChar(win);
    BmpWindow_FlushMap(win);
    GFL_BGSystemLoadScript(BmpWindow_GetBGIndex(win));
    GFL_BGSystemFillChar(3, 0, 1, 0);

    for (i = 0; i < 6; i++) {
        work->infoWindow[i] = BmpWindow_CreateDynamic(3, sSearchInfoWindowPosition[i][0],
                                                      sSearchInfoWindowPosition[i][1], 11, 2, 13, FALSE);
        GFL_BitmapFill(BmpWindow_GetBitmap(work->infoWindow[i]), 0);
        win = work->infoWindow[i];
        BmpWindow_FlushChar(win);
        BmpWindow_FlushMap(win);
        GFL_BGSystemLoadScript(BmpWindow_GetBGIndex(win));
    }
    for (i = 0; i < 2; i++) {
        work->countryWindow[i] = BmpWindow_CreateDynamic(3, sSearchCountryWindowPosition[i][0],
                                                         sSearchCountryWindowPosition[i][1], 28, 2, 13, FALSE);
        GFL_BitmapFill(BmpWindow_GetBitmap(work->countryWindow[i]), 0);
        win = work->countryWindow[i];
        BmpWindow_FlushChar(win);
        BmpWindow_FlushMap(win);
        GFL_BGSystemLoadScript(BmpWindow_GetBGIndex(win));
    }
    for (i = 0; i < 3; i++) {
        work->infoWindow[6 + i] = BmpWindow_CreateDynamic(3, sSearchButtonWindowPosition[i][0],
                                                          sSearchButtonWindowPosition[i][1], 10, 2, 13, FALSE);
        GFL_BitmapFill(BmpWindow_GetBitmap(work->infoWindow[6 + i]), 0);
        win = work->infoWindow[6 + i];
        BmpWindow_FlushChar(win);
        BmpWindow_FlushMap(win);
        GFL_BGSystemLoadScript(BmpWindow_GetBGIndex(win));
    }
}

static void Search_BmpWindowDelete(WorldTradeWork *work) {
    int i;

    WorldTrade_PrintClear(&work->print);
    BmpWindow_Free(work->explainWindow);
    BmpWindow_Free(work->messageWindow);
    for (i = 0; i < 9; i++) {
        BmpWindow_Free(work->infoWindow[i]);
    }
    for (i = 0; i < 2; i++) {
        BmpWindow_Free(work->countryWindow[i]);
    }
    GFL_BGSystemFreeFilledChar(3, 1, 0);
}

static void Search_InitWork(WorldTradeWork *work) {
    work->talkString = GFL_StringBufCreate(180, HEAPID_WORLD_TRADE);
    work->titleString = GFL_MessageDataLoadStringBufferNew(work->messageManager, 0x30);
    work->dw = GFL_HeapAllocate(HEAPID_WORLD_TRADE, sizeof(WorldTradeDepositWork), FALSE, "worldtrade_search.c", 849);
    MIi_CpuClearFast(0, work->dw, sizeof(WorldTradeDepositWork));
    work->dw->sinnohTable = WorldTrade_SinnohPokedexDataGet(HEAPID_WORLD_TRADE);
    WorldTrade_SelectListPositionInit(&work->selectListPosition);
}

static void Search_FreeWork(WorldTradeWork *work) {
    GFL_HeapFree(work->dw->sinnohTable);
    GFL_HeapFree(work->dw);
    GFL_StringBufFree(work->talkString);
    GFL_StringBufFree(work->titleString);
}

static int Search_SubSequenceStart(WorldTradeWork *work) {
    if (GCTX_HIDIsUsingTouch() == TRUE) {
        CellActor_SetVisible(work->cursorActor, FALSE);
    } else {
        CellActor_SetVisible(work->cursorActor, TRUE);
    }

    if (work->subProcessMode == WT_MODE_SEARCH_PARTNER_RETURN) {
        if (work->searchResult != 0) {
            Search_SubSequenceMessagePrint(work, 0x26, 0, 0, 0xf0f);
        } else {
            Search_SubSequenceMessagePrint(work, 8, 1, 0, 0xf0f);
        }
        if (GX_GetMasterBrightness() == -16) {
            GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, 0, 16, 1, HEAPID_WORLD_TRADE);
            work->subprocessSequence = SEARCH_SEQUENCE_RETURN_SCREEN2;
        } else {
            work->subprocessSequence = SEARCH_SEQUENCE_MAIN;
        }
    } else {
        Search_SubSequenceMessagePrint(work, 8, 1, 0, 0xf0f);
        WorldTrade_SetNextSequence(work, SEARCH_SEQUENCE_MES_WAIT, SEARCH_SEQUENCE_MAIN);
    }
    CellActor_SetVisible(work->promptDsActor, TRUE);
    return WT_SEQUENCE_MAIN;
}

static const TouchRect sSearchTouchRects[] = {
    { 3, 41, 2, 99 },     { 43, 81, 2, 99 },    { 83, 121, 2, 99 },    { 123, 161, 2, 99 },
    { 19, 45, 145, 255 }, { 58, 85, 145, 255 }, { 98, 125, 145, 255 }, { TOUCH_RECT_END, 0, 0, 0 },
};

// The column and row of the cursor that each touch rectangle puts it on
static u8 sSearchCursorTable[CURSOR_POSITION_COUNT][2] = {
    { 0, 0 }, { 0, 1 }, { 0, 2 }, { 0, 3 }, { 1, 0 }, { 1, 1 }, { 1, 2 },
};

static int Search_TouchPanelFunction(WorldTradeWork *work) {
    return GFL_HIDGetTouchPressedRect(sSearchTouchRects);
}

static void Search_DecideFunction(WorldTradeWork *work, int decide) {
    PersonalData *personal;
    int sexSelection;

    switch (decide) {
    case CURSOR_POSITION_POKEMON:
        work->subprocessSequence = SEARCH_SEQUENCE_INPUT_POKENAME_MES;
        break;
    case CURSOR_POSITION_SEX:
        if (work->search.characterNo != 0) {
            personal = PML_PersonalLoad(work->search.characterNo, 0, HEAPID_WORLD_TRADE);
            sexSelection = PML_PersonalGetParam(personal, PERSONAL_SEX_RATIO);
            PML_PersonalFree(personal);
            work->dw->sexSelection = sexSelection;
            if (WorldTrade_SexSelectionCheck(&work->search, work->dw->sexSelection)) {
                break;
            }
        }
        work->subprocessSequence = SEARCH_SEQUENCE_SEX_SELECT_MES;
        break;
    case CURSOR_POSITION_LEVEL:
        work->subprocessSequence = SEARCH_SEQUENCE_LEVEL_SELECT_MES;
        break;
    case CURSOR_POSITION_NATION:
        work->subprocessSequence = SEARCH_SEQUENCE_COUNTRY_SELECT_MES;
        break;
    case CURSOR_POSITION_VIEW:
        if (work->searchResult != 0) {
            work->subprocessSequence = SEARCH_SEQUENCE_EXCHANGE_SCREEN1;
            GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, 0, 16, 1, HEAPID_WORLD_TRADE);
        }
        break;
    case CURSOR_POSITION_SEARCH:
        work->subprocessSequence = SEARCH_SEQUENCE_SEARCH_CHECK;
        break;
    case CURSOR_POSITION_BACK:
        Search_SubSequenceMessagePrint(work, 0xf, 1, 0, 0xf0f);
        WorldTrade_SetNextSequence(work, SEARCH_SEQUENCE_MES_WAIT, SEARCH_SEQUENCE_YESNO);
        break;
    }
}

static int Search_SubSequenceMain(WorldTradeWork *work) {
    int touch = Search_TouchPanelFunction(work);
    PersonalData *personal;
    int sexSelection;
    int pos;

    if (touch != TOUCH_RECT_NONE) {
        GCTX_HIDSetUsingTouch(TRUE);
        Search_TouchCursorMove(work, touch);
        pos = Search_CursorPositionGet(work);
        switch (pos) {
        case CURSOR_POSITION_SEX:
            if (work->search.characterNo != 0) {
                personal = PML_PersonalLoad(work->search.characterNo, 0, HEAPID_WORLD_TRADE);
                sexSelection = PML_PersonalGetParam(personal, PERSONAL_SEX_RATIO);
                PML_PersonalFree(personal);
                work->dw->sexSelection = sexSelection;
                if (WorldTrade_SexSelectionCheck(&work->search, work->dw->sexSelection)) {
                    CellActor_SetVisible(work->cursorActor, TRUE);
                    CellActor_SetSequence(work->cursorActor, sSearchCursorPosition[Search_CursorPositionGet(work)][3]);
                    GFL_SoundSEPlay(SEQ_SE_BEEP);
                    return WT_SEQUENCE_MAIN;
                }
            }
            CellActor_SetVisible(work->cursorActor, TRUE);
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            CellActor_SetSequence(work->cursorActor, sSearchCursorPosition[Search_CursorPositionGet(work)][3]);
            work->subprocessSequence = SEARCH_SEQUENCE_CURSOR_DECIDE_WAIT;
            break;
        case CURSOR_POSITION_SEARCH:
            if (work->search.characterNo == 0 ||
                Search_DpwSearchCompare(&work->search, &work->searchBackup, work->countryCode,
                                        work->searchBackupCountryCode)) {
                GFL_SoundSEPlay(SEQ_SE_BEEP);
            } else {
                GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            }
            CellActor_SetVisible(work->cursorActor, TRUE);
            CellActor_SetSequence(work->cursorActor, sSearchCursorPosition[Search_CursorPositionGet(work)][3]);
            work->subprocessSequence = SEARCH_SEQUENCE_CURSOR_DECIDE_WAIT;
            break;
        case CURSOR_POSITION_VIEW:
            if (work->searchResult != 0) {
                CellActor_SetVisible(work->cursorActor, TRUE);
                GFL_SoundSEPlay(SEQ_SE_DECIDE1);
                CellActor_SetSequence(work->cursorActor, sSearchCursorPosition[Search_CursorPositionGet(work)][3]);
                work->subprocessSequence = SEARCH_SEQUENCE_CURSOR_DECIDE_WAIT;
            } else {
                CellActor_SetVisible(work->cursorActor, TRUE);
                CellActor_SetSequence(work->cursorActor, sSearchCursorPosition[Search_CursorPositionGet(work)][3]);
                GFL_SoundSEPlay(SEQ_SE_BEEP);
                work->subprocessSequence = SEARCH_SEQUENCE_CURSOR_VIEW_WAIT;
            }
            break;
        default:
            CellActor_SetVisible(work->cursorActor, TRUE);
            if (pos == CURSOR_POSITION_BACK) {
                GFL_SoundSEPlay(SEQ_SE_CANCEL1);
            } else {
                GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            }
            CellActor_SetSequence(work->cursorActor, sSearchCursorPosition[Search_CursorPositionGet(work)][3]);
            work->subprocessSequence = SEARCH_SEQUENCE_CURSOR_DECIDE_WAIT;
            break;
        }
    } else {
        if (GCTX_HIDGetPressedKeys() != 0 && GCTX_HIDIsUsingTouch() == TRUE) {
            CellActor_SetVisible(work->cursorActor, TRUE);
            GCTX_HIDSetUsingTouch(FALSE);
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            return WT_SEQUENCE_MAIN;
        }
        Search_CursorMove(work);
        if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_A) {
            pos = Search_CursorPositionGet(work);
            switch (pos) {
            case CURSOR_POSITION_SEX:
                if (work->search.characterNo != 0) {
                    personal = PML_PersonalLoad(work->search.characterNo, 0, HEAPID_WORLD_TRADE);
                    sexSelection = PML_PersonalGetParam(personal, PERSONAL_SEX_RATIO);
                    PML_PersonalFree(personal);
                    work->dw->sexSelection = sexSelection;
                    if (WorldTrade_SexSelectionCheck(&work->search, work->dw->sexSelection)) {
                        CellActor_SetVisible(work->cursorActor, TRUE);
                        CellActor_SetSequence(work->cursorActor,
                                              sSearchCursorPosition[Search_CursorPositionGet(work)][3]);
                        GFL_SoundSEPlay(SEQ_SE_BEEP);
                        return WT_SEQUENCE_MAIN;
                    }
                }
                CellActor_SetVisible(work->cursorActor, TRUE);
                GFL_SoundSEPlay(SEQ_SE_DECIDE1);
                CellActor_SetSequence(work->cursorActor, sSearchCursorPosition[Search_CursorPositionGet(work)][3]);
                work->subprocessSequence = SEARCH_SEQUENCE_CURSOR_DECIDE_WAIT;
                break;
            case CURSOR_POSITION_SEARCH:
                if (work->search.characterNo == 0 ||
                    Search_DpwSearchCompare(&work->search, &work->searchBackup, work->countryCode,
                                            work->searchBackupCountryCode)) {
                    GFL_SoundSEPlay(SEQ_SE_BEEP);
                } else {
                    GFL_SoundSEPlay(SEQ_SE_DECIDE1);
                }
                CellActor_SetSequence(work->cursorActor, sSearchCursorPosition[Search_CursorPositionGet(work)][3]);
                work->subprocessSequence = SEARCH_SEQUENCE_CURSOR_DECIDE_WAIT;
                break;
            case CURSOR_POSITION_VIEW:
                if (work->searchResult != 0) {
                    GFL_SoundSEPlay(SEQ_SE_DECIDE1);
                    CellActor_SetSequence(work->cursorActor, sSearchCursorPosition[Search_CursorPositionGet(work)][3]);
                    work->subprocessSequence = SEARCH_SEQUENCE_CURSOR_DECIDE_WAIT;
                } else {
                    CellActor_SetVisible(work->cursorActor, TRUE);
                    CellActor_SetSequence(work->cursorActor, sSearchCursorPosition[Search_CursorPositionGet(work)][3]);
                    GFL_SoundSEPlay(SEQ_SE_BEEP);
                    work->subprocessSequence = SEARCH_SEQUENCE_CURSOR_VIEW_WAIT;
                }
                break;
            default:
                if (pos == CURSOR_POSITION_BACK) {
                    GFL_SoundSEPlay(SEQ_SE_CANCEL1);
                } else {
                    GFL_SoundSEPlay(SEQ_SE_DECIDE1);
                }
                CellActor_SetSequence(work->cursorActor, sSearchCursorPosition[Search_CursorPositionGet(work)][3]);
                work->subprocessSequence = SEARCH_SEQUENCE_CURSOR_DECIDE_WAIT;
                break;
            }
        } else if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_B) {
            work->dw->cursorSide = 1;
            work->dw->rightCursorPosition = 2;
            CellActor_SetSequence(work->cursorActor, sSearchCursorPosition[Search_CursorPositionGet(work)][3]);
            work->subprocessSequence = SEARCH_SEQUENCE_CURSOR_QUIT_WAIT;
            GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        }
    }
    return WT_SEQUENCE_MAIN;
}

static int Search_SubSequenceSearchCheck(WorldTradeWork *work) {
    if (work->search.characterNo == 0) {
        Search_SubSequenceMessagePrint(work, 0xc, 1, 0, 0xf0f);
        WorldTrade_SetNextSequence(work, SEARCH_SEQUENCE_MES_WAIT, SEARCH_SEQUENCE_MAIN);
    } else if (Search_DpwSearchCompare(&work->search, &work->searchBackup, work->countryCode,
                                       work->searchBackupCountryCode)) {
        Search_SubSequenceMessagePrint(work, 0x27, 1, 0, 0xf0f);
        WorldTrade_SetNextSequence(work, SEARCH_SEQUENCE_MES_WAIT, SEARCH_SEQUENCE_MAIN);
    } else {
        GFL_SoundSEPlay(SEQ_SE_SYS_78);
        work->searchResultDelay = 118;
        Search_SubSequenceMessagePrint(work, 0xd, 1, 0, 0xf0f);
        WorldTrade_SetNextSequence(work, SEARCH_SEQUENCE_MES_WAIT, SEARCH_SEQUENCE_SERVER_QUERY);
        if (work->searchResult > 0) {
            WorldTrade_SubLcdMatchObjHide(work);
        }
    }
    return WT_SEQUENCE_MAIN;
}

static int Search_SubSequenceServerQuery(WorldTradeWork *work) {
    if (work->countryCode == 0) {
        DpwTr_Search(&work->search, SEARCH_POKEMON_MAX, work->downloadPokemonData);
    } else {
        Dpw_Tr_PokemonSearchDataEx searchEx;

        MI_CpuFill8(&searchEx, 0, sizeof(Dpw_Tr_PokemonSearchDataEx));
        searchEx.characterNo = work->search.characterNo;
        searchEx.gender = work->search.gender;
        searchEx.level_min = work->search.level_min;
        searchEx.level_max = work->search.level_max;
        searchEx.unused = work->search.unused;
        searchEx.maxNum = SEARCH_POKEMON_MAX;
        searchEx.countryCode = work->countryCode;
        DpwTr_SearchEx(&searchEx, work->downloadPokemonData);
    }
    work->searchBackup = work->search;
    work->searchBackupCountryCode = work->countryCode;
    work->timeoutCount = 0;
    work->subprocessSequence = SEARCH_SEQUENCE_SERVER_RESULT;
    work->subLcdTouchOK = 0;
    return WT_SEQUENCE_MAIN;
}

static int Search_SubSequenceServerResult(WorldTradeWork *work) {
    s32 result;

    if (DpwTr_IsFinished()) {
        result = DpwTr_GetResult();
        work->timeoutCount = 0;
        switch (result) {
        case 0:
        case 1:
        case 2:
        case 3:
        case 4:
        case 5:
        case 6:
        case 7:
            work->searchResult = result;
            work->subprocessSequence = SEARCH_SEQUENCE_SEARCH_RESULT_MESSAGE;
            break;
        case DPW_TR_RESULT_SERVER_MAINTENANCE:
        case -14:
            GFL_SoundStop();
            work->searchResult = 0;
            work->subprocessSequence = SEARCH_SEQUENCE_ERROR_DISCONNECT_MES1;
            GFL_NetErrorShutdown();
            NetState_ClearWifiError();
            GFL_NetErrorClear();
            NetState_ClearError();
            break;
        case DPW_TR_RESULT_ERROR:
            GFL_SoundStop();
            WorldTrade_ShowFatalError(work);
            break;
        case DPW_TR_RESULT_CANCELED:
        case -15:
            GFL_SoundStop();
            work->subprocessSequence = SEARCH_SEQUENCE_SERVER_QUERY_FAILURE;
            break;
        }
    } else if (++work->timeoutCount == SEARCH_TIMEOUT) {
        GFL_SoundStop();
        WorldTrade_ShowFatalError(work);
    }
    return WT_SEQUENCE_MAIN;
}

static int Search_SubSequenceSearchResultMessage(WorldTradeWork *work) {
    if (work->searchResultDelay == 0) {
        GFL_SoundStop();
        WorldTrade_SubLcdMatchObjAppear(work, work->searchResult, 1);
        if (work->searchResult == 0) {
            Search_FriendViewButtonPrint(work->infoWindow[8], work->messageManager, 0, &work->print);
        } else {
            Search_FriendViewButtonPrint(work->infoWindow[8], work->messageManager, 1, &work->print);
        }
        work->subprocessSequence = SEARCH_SEQUENCE_SEARCH_RESULT_MESSAGE_WAIT;
    }
    return WT_SEQUENCE_MAIN;
}

static int Search_SubSequenceSearchResultMessageWait(WorldTradeWork *work) {
    if (work->searchResult == 0) {
        Search_SubSequenceMessagePrint(work, 0xe, 1, 0, 0xf0f);
        WorldTrade_SetNextSequence(work, SEARCH_SEQUENCE_MES_WAIT, SEARCH_SEQUENCE_MAIN);
        GFL_SoundSEPlay(SEQ_SE_BEEP);
    } else {
        Search_SubSequenceMessagePrint(work, 0x24, 1, 0, 0xf0f);
        WorldTrade_SetNextSequence(work, SEARCH_SEQUENCE_MES_WAIT, SEARCH_SEQUENCE_RESULT_TOUCH_MESSAGE);
        work->wait = 0;
    }
    return WT_SEQUENCE_MAIN;
}

static int Search_SubSequenceResultTouchMessage(WorldTradeWork *work) {
    if (++work->wait > 45) {
        Search_SubSequenceMessagePrint(work, 0x26, 1, 0, 0xf0f);
        WorldTrade_SetNextSequence(work, SEARCH_SEQUENCE_MES_WAIT, SEARCH_SEQUENCE_MAIN);
        work->subLcdTouchOK = 1;
    }
    return WT_SEQUENCE_MAIN;
}

static int Search_SubSequenceServerQueryFailure(WorldTradeWork *work) {
    work->searchBackup.characterNo = 0;
    Search_SubSequenceMessagePrint(work, 0x2c, 1, 0, 0xf0f);
    WorldTrade_SetNextSequence(work, SEARCH_SEQUENCE_MES_WAIT, SEARCH_SEQUENCE_MAIN);
    GFL_SoundSEPlay(SEQ_SE_BEEP);
    work->searchResult = 0;
    Search_FriendViewButtonPrint(work->infoWindow[8], work->messageManager, 0, &work->print);
    return WT_SEQUENCE_MAIN;
}

static int Search_SubSequenceErrorDisconnectMessage1(WorldTradeWork *work) {
    Search_SubSequenceMessagePrint(work, 0xab, 4, 0, 0xf0f);
    WorldTrade_SetNextSequence(work, SEARCH_SEQUENCE_MES_WAIT_KEY, SEARCH_SEQUENCE_ERROR_DISCONNECT_MES2);
    work->wait = 0;
    GFL_SoundSEPlay(SEQ_SE_BEEP);
    return WT_SEQUENCE_MAIN;
}

static int Search_SubSequenceErrorDisconnectMessage2(WorldTradeWork *work) {
    Search_SubSequenceMessagePrint(work, 0xac, 4, 0, 0xf0f);
    WorldTrade_SetNextSequence(work, SEARCH_SEQUENCE_MES_WAIT_KEY, SEARCH_SEQUENCE_END_TO_ENTER);
    WorldTrade_SubProcessChange(work, WORLD_TRADE_ENTER, WT_MODE_RELOGIN);
    GFL_SoundSEPlay(SEQ_SE_BEEP);
    return WT_SEQUENCE_MAIN;
}

static int Search_CursorPositionGet(WorldTradeWork *work) {
    int pos;

    if (work->dw->cursorSide == 0) {
        pos = work->dw->leftCursorPosition;
    } else {
        pos = work->dw->rightCursorPosition + 4;
    }
    GFL_ASSERT(pos < 7);
    return pos;
}

static void Search_CursorMove(WorldTradeWork *work) {
    if (GCTX_HIDGetPressedKeys() & PAD_KEY_UP) {
        if (work->dw->cursorSide == 0) {
            if (work->dw->leftCursorPosition > 0) {
                work->dw->leftCursorPosition--;
                GFL_SoundSEPlay(SEQ_SE_SELECT1);
                CellActor_SetSequence(work->cursorActor, sSearchCursorPosition[Search_CursorPositionGet(work)][2]);
            }
        } else if (work->dw->rightCursorPosition > 0) {
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            work->dw->rightCursorPosition--;
            CellActor_SetSequence(work->cursorActor, sSearchCursorPosition[Search_CursorPositionGet(work)][2]);
        }
    } else if (GCTX_HIDGetPressedKeys() & PAD_KEY_DOWN) {
        if (work->dw->cursorSide == 0) {
            if (work->dw->leftCursorPosition < 3) {
                work->dw->leftCursorPosition++;
                GFL_SoundSEPlay(SEQ_SE_SELECT1);
                CellActor_SetSequence(work->cursorActor, sSearchCursorPosition[Search_CursorPositionGet(work)][2]);
            }
        } else if (work->dw->rightCursorPosition < 2) {
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            work->dw->rightCursorPosition++;
            CellActor_SetSequence(work->cursorActor, sSearchCursorPosition[Search_CursorPositionGet(work)][2]);
        }
    } else if (GCTX_HIDGetPressedKeys() & PAD_KEY_RIGHT) {
        if (work->dw->cursorSide != 1) {
            work->dw->cursorSide = 1;
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            CellActor_SetSequence(work->cursorActor, sSearchCursorPosition[Search_CursorPositionGet(work)][2]);
        } else {
            work->dw->cursorSide = 1;
        }
    } else if (GCTX_HIDGetPressedKeys() & PAD_KEY_LEFT) {
        if (work->dw->cursorSide != 0) {
            work->dw->cursorSide = 0;
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            CellActor_SetSequence(work->cursorActor, sSearchCursorPosition[Search_CursorPositionGet(work)][2]);
        } else {
            work->dw->cursorSide = 0;
        }
    }
    WorldTrade_CellActor_PositionChange(work->cursorActor, sSearchCursorPosition[Search_CursorPositionGet(work)][0],
                                        sSearchCursorPosition[Search_CursorPositionGet(work)][1]);
}

static void Search_TouchCursorMove(WorldTradeWork *work, int touch) {
    if (sSearchCursorTable[touch][0] == 0) {
        work->dw->cursorSide = 0;
        work->dw->leftCursorPosition = sSearchCursorTable[touch][1];
    } else {
        work->dw->cursorSide = 1;
        work->dw->rightCursorPosition = sSearchCursorTable[touch][1];
    }
    WorldTrade_CellActor_PositionChange(work->cursorActor, sSearchCursorPosition[Search_CursorPositionGet(work)][0],
                                        sSearchCursorPosition[Search_CursorPositionGet(work)][1]);
}

static int Search_SubSequenceEnd(WorldTradeWork *work) {
    if (work->drawOffset == 0) {
        GFL_WipeSet(WIPE_MODE_MAIN, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, 0, 6, 1, HEAPID_WORLD_TRADE);
    }
    work->subprocessSequence = SEARCH_SEQUENCE_START;
    return WT_SEQUENCE_FADEOUT;
}

static int Search_SubSequenceEndToEnter(WorldTradeWork *work) {
    DpwTr_End();
    WorldTrade_TimeIconDel(work);
    GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, 0, 6, 1, HEAPID_WORLD_TRADE);
    work->subprocessSequence = SEARCH_SEQUENCE_START;
    return WT_SEQUENCE_FADEOUT;
}

static int Search_SubSequenceInputPokenameMessage(WorldTradeWork *work) {
    Search_SubSequenceMessagePrint(work, 9, 1, 0, 0xf0f);
    WorldTrade_SetNextSequence(work, SEARCH_SEQUENCE_MES_WAIT, SEARCH_SEQUENCE_POKENAME_SELECT_LIST);
    return WT_SEQUENCE_MAIN;
}

static int Search_SubSequencePokenameSelectList(WorldTradeWork *work) {
    WorldTrade_Input_Start(work->inputWork, INPUT_MODE_POKEMON_NAME);
    Search_BgBlendSet(9);
    work->subprocessSequence = SEARCH_SEQUENCE_POKENAME_SELECT_WAIT;
    return WT_SEQUENCE_MAIN;
}

static int Search_SubSequencePokenameSelectWait(WorldTradeWork *work) {
    u32 ret = WorldTrade_Input_Main(work->inputWork);
    PersonalData *personal;
    int sexSelection;

    switch (ret) {
    case BMP_MENU_LIST_CANCEL:
        Search_BgBlendSet(0);
        work->subprocessSequence = SEARCH_SEQUENCE_START;
        WorldTrade_SelectNameListBackup(&work->selectListPosition,
                                        work->dw->headwordListPosition + work->dw->headwordPosition,
                                        work->dw->nameListPosition, work->dw->namePosition);
        break;
    case BMP_MENU_LIST_NULL:
        break;
    default:
        Search_BgBlendSet(0);
        work->search.characterNo = ret;
        work->subprocessSequence = SEARCH_SEQUENCE_START;
        GFL_BitmapFill(BmpWindow_GetBitmap(work->infoWindow[1]), 0);
        WorldTrade_PokemonNamePrint(work->infoWindow[1], work->monsNameManager, ret, WT_TEXT_ALIGN_LEFT, 0,
                                    SEARCH_INFO_COLOR, &work->print);
        personal = PML_PersonalLoad(ret, 0, HEAPID_WORLD_TRADE);
        sexSelection = PML_PersonalGetParam(personal, PERSONAL_SEX_RATIO);
        PML_PersonalFree(personal);
        work->dw->sexSelection = sexSelection;
        WorldTrade_SelectNameListBackup(&work->selectListPosition,
                                        work->dw->headwordListPosition + work->dw->headwordPosition,
                                        work->dw->nameListPosition, work->dw->namePosition);
        if (WorldTrade_SexSelectionCheck(&work->search, work->dw->sexSelection)) {
            GFL_BitmapFill(BmpWindow_GetBitmap(work->infoWindow[3]), 0);
            WorldTrade_SexPrint(work->infoWindow[3], work->messageManager, work->search.gender, 1, 0,
                                WT_TEXT_ALIGN_LEFT, SEARCH_INFO_COLOR, &work->print);
        }
        break;
    }
    return WT_SEQUENCE_MAIN;
}

static int Search_SubSequenceSexSelectMes(WorldTradeWork *work) {
    Search_SubSequenceMessagePrint(work, 10, 1, 0, 0xf0f);
    WorldTrade_SetNextSequence(work, SEARCH_SEQUENCE_MES_WAIT, SEARCH_SEQUENCE_SEX_SELECT_LIST);
    return WT_SEQUENCE_MAIN;
}

static int Search_SubSequenceSexSelectList(WorldTradeWork *work) {
    WorldTrade_Input_Start(work->inputWork, INPUT_MODE_SEX);
    Search_BgBlendSet(9);
    work->subprocessSequence = SEARCH_SEQUENCE_SEX_SELECT_WAIT;
    return WT_SEQUENCE_MAIN;
}

static int Search_SubSequenceSexSelectWait(WorldTradeWork *work) {
    u32 ret = WorldTrade_Input_Main(work->inputWork);
    BmpWindow *win;

    switch (ret) {
    case BMP_MENU_LIST_CANCEL:
        Search_BgBlendSet(0);
        BmpWindow_ClearFrame(work->messageWindow, 0);
        win = work->messageWindow;
        BmpWindow_FlushChar(win);
        BmpWindow_FlushMap(win);
        GFL_BGSystemLoadScript(BmpWindow_GetBGIndex(win));
        work->subprocessSequence = SEARCH_SEQUENCE_START;
        break;
    case WT_INPUT_SEX_MALE:
    case WT_INPUT_SEX_FEMALE:
    case WT_INPUT_SEX_ANY:
        Search_BgBlendSet(0);
        work->search.gender = ret + 1;
        work->subprocessSequence = SEARCH_SEQUENCE_START;
        GFL_BitmapFill(BmpWindow_GetBitmap(work->infoWindow[3]), 0);
        WorldTrade_SexPrint(work->infoWindow[3], work->messageManager, work->search.gender, 1, 0, WT_TEXT_ALIGN_LEFT,
                            SEARCH_INFO_COLOR, &work->print);
        break;
    }
    return WT_SEQUENCE_MAIN;
}

static int Search_SubSequenceLevelSelectMes(WorldTradeWork *work) {
    Search_SubSequenceMessagePrint(work, 11, 1, 0, 0xf0f);
    WorldTrade_SetNextSequence(work, SEARCH_SEQUENCE_MES_WAIT, SEARCH_SEQUENCE_LEVEL_SELECT_LIST);
    return WT_SEQUENCE_MAIN;
}

static int Search_SubSequenceLevelSelectList(WorldTradeWork *work) {
    work->listpos = WT_LISTPOS_NONE;
    WorldTrade_Input_Start(work->inputWork, INPUT_MODE_LEVEL);
    Search_BgBlendSet(9);
    work->subprocessSequence = SEARCH_SEQUENCE_LEVEL_SELECT_WAIT;
    return WT_SEQUENCE_MAIN;
}

static int Search_SubSequenceLevelSelectWait(WorldTradeWork *work) {
    u32 ret = WorldTrade_Input_Main(work->inputWork);

    switch (ret) {
    case SEARCH_LEVEL_SELECT_NUMBER:
    case BMP_MENU_LIST_CANCEL:
        Search_BgBlendSet(0);
        work->subprocessSequence = SEARCH_SEQUENCE_START;
        break;
    case BMP_MENU_LIST_NULL:
        break;
    default:
        Search_BgBlendSet(0);
        WorldTrade_LevelMinMaxSet(&work->search, ret, LEVEL_PRINT_TABLE_SEARCH);
        work->subprocessSequence = SEARCH_SEQUENCE_START;
        GFL_BitmapFill(BmpWindow_GetBitmap(work->infoWindow[5]), 0);
        WorldTrade_WantLevelPrint(work->infoWindow[5], work->messageManager, ret, WT_TEXT_ALIGN_LEFT, 0,
                                  SEARCH_INFO_COLOR, LEVEL_PRINT_TABLE_SEARCH, &work->print);
        break;
    }
    return WT_SEQUENCE_MAIN;
}

static int Search_SubSequenceCountrySelectMes(WorldTradeWork *work) {
    Search_SubSequenceMessagePrint(work, 0xbe, 1, 0, 0xf0f);
    WorldTrade_SetNextSequence(work, SEARCH_SEQUENCE_MES_WAIT, SEARCH_SEQUENCE_COUNTRY_SELECT_LIST);
    return WT_SEQUENCE_MAIN;
}

static int Search_SubSequenceCountrySelectList(WorldTradeWork *work) {
    work->listpos = WT_LISTPOS_NONE;
    WorldTrade_Input_Start(work->inputWork, INPUT_MODE_NATION);
    Search_BgBlendSet(9);
    work->subprocessSequence = SEARCH_SEQUENCE_COUNTRY_SELECT_WAIT;
    return WT_SEQUENCE_MAIN;
}

static int Search_SubSequenceCountrySelectWait(WorldTradeWork *work) {
    u32 ret = WorldTrade_Input_Main(work->inputWork);
    BmpWindow *win;

    if (ret != BMP_MENU_LIST_NULL) {
        if (ret == BMP_MENU_LIST_CANCEL || ret == WorldTrade_CountryListNumber + 1) {
            Search_BgBlendSet(0);
            BmpWindow_ClearFrame(work->messageWindow, 0);
            win = work->messageWindow;
            BmpWindow_FlushChar(win);
            BmpWindow_FlushMap(win);
            GFL_BGSystemLoadScript(BmpWindow_GetBGIndex(win));
            work->subprocessSequence = SEARCH_SEQUENCE_START;
        } else {
            Search_BgBlendSet(0);
            WorldTrade_CountryCodeSet(work, ret);
            work->subprocessSequence = SEARCH_SEQUENCE_START;
            GFL_BitmapFill(BmpWindow_GetBitmap(work->countryWindow[1]), 0);
            WorldTrade_CountryPrint(work->countryWindow[1], work->countryNameManager, work->messageManager,
                                    work->countryCode, WT_TEXT_ALIGN_LEFT, 0, SEARCH_INFO_COLOR, &work->print);
        }
    }
    return WT_SEQUENCE_MAIN;
}

static int Search_SubSequenceYesNumber(WorldTradeWork *work) {
    WorldTrade_TouchWindowYesNoMake(work, 20, 0x120, 3, TRUE);
    work->subprocessSequence = SEARCH_SEQUENCE_YESNO_SELECT;
    return WT_SEQUENCE_MAIN;
}

static int Search_SubSequenceYesNoSelect(WorldTradeWork *work) {
    u32 ret = WorldTrade_TouchSwMain(work);

    if (ret == WT_YESNO_YES) {
        WorldTrade_TouchWindowYesNoDel(work);
        work->subprocessSequence = SEARCH_SEQUENCE_END;
        WorldTrade_SubProcessChange(work, WORLD_TRADE_TITLE, 0);
        if (work->searchResult > 0) {
            WorldTrade_SubLcdMatchObjHide(work);
        }
        work->searchResult = 0;
    } else if (ret == WT_YESNO_COUNT) {
        WorldTrade_TouchWindowYesNoDel(work);
        work->subprocessSequence = SEARCH_SEQUENCE_START;
    }
    return WT_SEQUENCE_MAIN;
}

static int Search_SubSequenceToMain(WorldTradeWork *work) {
    work->subprocessSequence = SEARCH_SEQUENCE_MAIN;
    return WT_SEQUENCE_MAIN;
}

static int Search_SubSequenceSearchErrorMessage(WorldTradeWork *work) {
    Search_SubSequenceMessagePrint(work, 0x9e, 1, 0, 0xf0f);
    WorldTrade_SetNextSequence(work, SEARCH_SEQUENCE_MES_WAIT, SEARCH_SEQUENCE_MAIN);
    return WT_SEQUENCE_MAIN;
}

static int Search_SubSequenceMessageWait(WorldTradeWork *work) {
    if (!WorldTrade_PrintIsBusy(&work->print)) {
        work->subprocessSequence = work->subprocessNextSequence;
    }
    return WT_SEQUENCE_MAIN;
}

static int Search_SubSequenceMessageWaitKey(WorldTradeWork *work) {
    if (!WorldTrade_PrintIsBusy(&work->print)) {
        if (GCTX_HIDGetPressedKeys() || GFL_HIDIsTouchPressed()) {
            work->subprocessSequence = work->subprocessNextSequence;
        }
    }
    return WT_SEQUENCE_MAIN;
}

static int Search_SubSequenceMessageWaitFrames(WorldTradeWork *work) {
    if (!WorldTrade_PrintIsBusy(&work->print)) {
        if (++work->wait > 45) {
            work->wait = 0;
            work->subprocessSequence = work->subprocessNextSequence;
        }
    }
    return WT_SEQUENCE_MAIN;
}

static int Search_SubSequenceExchangeScreen1(WorldTradeWork *work) {
    work->drawOffset++;
    if (GFL_WipeIsFinished()) {
        GX_SetDispSelect(GX_DISP_SELECT_MAIN_SUB);
        work->drawOffset = -16;
        if (work->subLcdTouchOK) {
            work->subprocessSequence = SEARCH_SEQUENCE_END;
            WorldTrade_SubProcessChange(work, WORLD_TRADE_PARTNER, WT_MODE_PARTNER_FROM_SEARCH);
            work->touchTrainerPosition = 0;
        }
        CellActor_SetVisible(work->promptDsActor, FALSE);
    }
    return WT_SEQUENCE_MAIN;
}

static int Search_SubSequenceReturnScreen2(WorldTradeWork *work) {
    work->drawOffset--;
    if (GFL_WipeIsFinished()) {
        work->drawOffset = 0;
        work->subprocessSequence = SEARCH_SEQUENCE_MAIN;
    }
    return WT_SEQUENCE_MAIN;
}

static int Search_SubSequenceExchangeMain(WorldTradeWork *work) {
    int touch;

    if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_A) {
        GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, 0, 16, 1, HEAPID_WORLD_TRADE);
    } else {
        touch = WorldTrade_SubLcdObjHitCheck(work->searchResult);
        if (work->subLcdTouchOK && touch >= 0) {
            CellActor_SetSequence(work->subActor[touch + 1], touch * 4 + 16);
            work->subprocessSequence = SEARCH_SEQUENCE_END;
            WorldTrade_SubProcessChange(work, WORLD_TRADE_PARTNER, 0);
            work->touchTrainerPosition = touch;
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        }
    }
    return WT_SEQUENCE_MAIN;
}

static int Search_SubSequenceCursorDecideWait(WorldTradeWork *work) {
    if (!CellActor_IsAnimActive(work->cursorActor)) {
        CellActor_SetSequence(work->cursorActor, sSearchCursorPosition[Search_CursorPositionGet(work)][2]);
        if (GCTX_HIDIsUsingTouch() == TRUE) {
            CellActor_SetVisible(work->cursorActor, FALSE);
        } else {
            CellActor_SetVisible(work->cursorActor, TRUE);
        }
        Search_DecideFunction(work, Search_CursorPositionGet(work));
    }
    return WT_SEQUENCE_MAIN;
}

static int Search_SubSequenceCursorQuitWait(WorldTradeWork *work) {
    if (!CellActor_IsAnimActive(work->cursorActor)) {
        CellActor_SetSequence(work->cursorActor, sSearchCursorPosition[Search_CursorPositionGet(work)][2]);
        if (GCTX_HIDIsUsingTouch() == TRUE) {
            CellActor_SetVisible(work->cursorActor, FALSE);
        } else {
            CellActor_SetVisible(work->cursorActor, TRUE);
        }
        Search_SubSequenceMessagePrint(work, 0xf, 1, 0, 0xf0f);
        WorldTrade_SetNextSequence(work, SEARCH_SEQUENCE_MES_WAIT, SEARCH_SEQUENCE_YESNO);
    }
    return WT_SEQUENCE_MAIN;
}

static int Search_SubSequenceCursorViewWait(WorldTradeWork *work) {
    if (!CellActor_IsAnimActive(work->cursorActor)) {
        CellActor_SetSequence(work->cursorActor, sSearchCursorPosition[Search_CursorPositionGet(work)][2]);
        if (GCTX_HIDIsUsingTouch() == TRUE) {
            CellActor_SetVisible(work->cursorActor, FALSE);
        } else {
            CellActor_SetVisible(work->cursorActor, TRUE);
        }
        work->subprocessSequence = SEARCH_SEQUENCE_MAIN;
    }
    return WT_SEQUENCE_MAIN;
}

static void Search_SubSequenceMessagePrint(WorldTradeWork *work, int messageNumber, int wait, int flag, u16 data) {
    BmpWindow *win;

    GFL_MessageDataLoadStringBuffer(work->messageManager, messageNumber, work->talkString);
    GFL_BitmapFill(BmpWindow_GetBitmap(work->messageWindow), 15);
    BmpWindow_DrawFrame(work->messageWindow, 0, 1, 14);
    WorldTrade_Print(work->messageWindow, 0, work->talkString, 0, 0, &work->print);
    win = work->messageWindow;
    BmpWindow_FlushChar(win);
    BmpWindow_FlushMap(win);
    GFL_BGSystemLoadScript(BmpWindow_GetBGIndex(win));
}

static void Search_WantLabelPrint(BmpWindow **win, BmpWindow **countryWindow, MessageData *messageManager,
                                  WorldTradePrint *print) {
    StringBuf *str;

    str = GFL_MessageDataLoadStringBufferNew(messageManager, 0x43);
    WorldTrade_SystemPrint(win[0], str, 0, 0, WT_TEXT_ALIGN_LEFT, SEARCH_LABEL_COLOR, print);
    GFL_StringBufFree(str);
    str = GFL_MessageDataLoadStringBufferNew(messageManager, 0x45);
    WorldTrade_SystemPrint(win[2], str, 0, 0, WT_TEXT_ALIGN_LEFT, SEARCH_LABEL_COLOR, print);
    GFL_StringBufFree(str);
    str = GFL_MessageDataLoadStringBufferNew(messageManager, 0x47);
    WorldTrade_SystemPrint(win[4], str, 0, 0, WT_TEXT_ALIGN_LEFT, SEARCH_LABEL_COLOR, print);
    GFL_StringBufFree(str);
    str = GFL_MessageDataLoadStringBufferNew(messageManager, 0xb9);
    WorldTrade_SystemPrint(countryWindow[0], str, 0, 0, WT_TEXT_ALIGN_LEFT, SEARCH_LABEL_COLOR, print);
    GFL_StringBufFree(str);
    str = GFL_MessageDataLoadStringBufferNew(messageManager, 0x49);
    WorldTrade_TouchPrint(win[6], str, 0, 0, WT_TEXT_ALIGN_LEFT, SEARCH_LABEL_COLOR, print);
    GFL_StringBufFree(str);
    str = GFL_MessageDataLoadStringBufferNew(messageManager, 0xfc);
    WorldTrade_TouchPrint(win[7], str, 0, 0, WT_TEXT_ALIGN_LEFT, SEARCH_LABEL_COLOR, print);
    GFL_StringBufFree(str);
}

// The button that shows the trainers found, lit only when there are some
static void Search_FriendViewButtonPrint(BmpWindow *win, MessageData *messageManager, int flag,
                                         WorldTradePrint *print) {
    StringBuf *str;
    u16 color = SEARCH_INFO_COLOR;
    u8 palette;

    if (flag) {
        color = SEARCH_LABEL_COLOR;
        palette = 0;
    } else {
        palette = 2;
    }
    GFL_BGSystemSetScriptPaletteNumber(1, 17, 2, 15, 4, palette);
    GFL_BGSystemLoadScript(1);
    str = GFL_MessageDataLoadStringBufferNew(messageManager, 0x4b);
    WorldTrade_TouchPrint(win, str, 0, 0, WT_TEXT_ALIGN_LEFT, color, print);
    GFL_StringBufFree(str);
}

// Whether a search is the same as the last one
static BOOL Search_DpwSearchCompare(const Dpw_Tr_PokemonSearchData *s1, const Dpw_Tr_PokemonSearchData *s2,
                                    int countryCode1, int countryCode2) {
    if (s1->characterNo == s2->characterNo && s1->gender == s2->gender && s1->level_min == s2->level_min &&
        s1->level_max == s2->level_max && countryCode1 == countryCode2) {
        return TRUE;
    }
    return FALSE;
}

static void Search_SlideScreenVFunction(WorldTradeWork *work) {
    GFL_BGSystemMoveBG(0, BG_MOVE_SET_Y, work->drawOffset);
    GFL_BGSystemMoveBG(1, BG_MOVE_SET_Y, work->drawOffset);
    GFL_BGSystemMoveBG(2, BG_MOVE_SET_Y, work->drawOffset);
    GFL_BGSystemMoveBG(3, BG_MOVE_SET_Y, work->drawOffset);
    GFL_BGSystemMoveBG(4, BG_MOVE_SET_Y, -work->drawOffset);
    GFL_BGSystemMoveBG(5, BG_MOVE_SET_Y, -work->drawOffset);
    GFL_BGSystemMoveBG(6, BG_MOVE_SET_Y, -work->drawOffset);
    GFL_BGSystemMoveBG(7, BG_MOVE_SET_Y, -work->drawOffset);
}

// Darkens the main screen behind the input
static void Search_BgBlendSet(int rate) {
    if (rate) {
        G2x_SetBlendBrightness_(REG_BLDCNT_ADDR, GX_BLEND_PLANEMASK_BG1 | GX_BLEND_PLANEMASK_BG3, rate);
    } else {
        G2_BlendNone();
    }
}
