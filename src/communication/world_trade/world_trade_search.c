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
    CURSOR_POSITION_NUMBER,
};

// The text color of the conditions and of the labels
#define SEARCH_INFO_COLOR 0x3c40
#define SEARCH_LABEL_COLOR 0x440

// The frames to wait for the server before giving up
#define SEARCH_TIMEOUT (30 * 60 * 4)

static void Search_BgInit(void);
static void Search_BgExit(void);
static void Search_BgGraphicSet(WorldTradeWork *wk);
static void Search_SetCellActor(WorldTradeWork *wk);
static void Search_DelCellActor(WorldTradeWork *wk);
static void Search_BmpWindowInit(WorldTradeWork *wk);
static void Search_BmpWindowDelete(WorldTradeWork *wk);
static void Search_InitWork(WorldTradeWork *wk);
static void Search_FreeWork(WorldTradeWork *wk);
static int Search_SubSequenceStart(WorldTradeWork *wk);
static int Search_TouchPanelFunction(WorldTradeWork *wk);
static void Search_DecideFunction(WorldTradeWork *wk, int decide);
static int Search_SubSequenceMain(WorldTradeWork *wk);
static int Search_SubSequenceSearchCheck(WorldTradeWork *wk);
static int Search_SubSequenceServerQuery(WorldTradeWork *wk);
static int Search_SubSequenceServerResult(WorldTradeWork *wk);
static int Search_SubSequenceSearchResultMessage(WorldTradeWork *wk);
static int Search_SubSequenceSearchResultMessageWait(WorldTradeWork *wk);
static int Search_SubSequenceResultTouchMessage(WorldTradeWork *wk);
static int Search_SubSequenceServerQueryFailure(WorldTradeWork *wk);
static int Search_SubSequenceErrorDisconnectMessage1(WorldTradeWork *wk);
static int Search_SubSequenceErrorDisconnectMessage2(WorldTradeWork *wk);
static int Search_CursorPositionGet(WorldTradeWork *wk);
static void Search_CursorMove(WorldTradeWork *wk);
static void Search_TouchCursorMove(WorldTradeWork *wk, int touch);
static int Search_SubSequenceEnd(WorldTradeWork *wk);
static int Search_SubSequenceEndToEnter(WorldTradeWork *wk);
static int Search_SubSequenceInputPokenameMessage(WorldTradeWork *wk);
static int Search_SubSequencePokenameSelectList(WorldTradeWork *wk);
static int Search_SubSequencePokenameSelectWait(WorldTradeWork *wk);
static int Search_SubSequenceSexSelectMes(WorldTradeWork *wk);
static int Search_SubSequenceSexSelectList(WorldTradeWork *wk);
static int Search_SubSequenceSexSelectWait(WorldTradeWork *wk);
static int Search_SubSequenceLevelSelectMes(WorldTradeWork *wk);
static int Search_SubSequenceLevelSelectList(WorldTradeWork *wk);
static int Search_SubSequenceLevelSelectWait(WorldTradeWork *wk);
static int Search_SubSequenceCountrySelectMes(WorldTradeWork *wk);
static int Search_SubSequenceCountrySelectList(WorldTradeWork *wk);
static int Search_SubSequenceCountrySelectWait(WorldTradeWork *wk);
static int Search_SubSequenceYesNumber(WorldTradeWork *wk);
static int Search_SubSequenceYesNoSelect(WorldTradeWork *wk);
static int Search_SubSequenceToMain(WorldTradeWork *wk);
static int Search_SubSequenceSearchErrorMessage(WorldTradeWork *wk);
static int Search_SubSequenceMessageWait(WorldTradeWork *wk);
static int Search_SubSequenceMessageWaitKey(WorldTradeWork *wk);
static int Search_SubSequenceMessageWaitFrames(WorldTradeWork *wk);
static int Search_SubSequenceExchangeScreen1(WorldTradeWork *wk);
static int Search_SubSequenceReturnScreen2(WorldTradeWork *wk);
static int Search_SubSequenceExchangeMain(WorldTradeWork *wk);
static int Search_SubSequenceCursorDecideWait(WorldTradeWork *wk);
static int Search_SubSequenceCursorQuitWait(WorldTradeWork *wk);
static int Search_SubSequenceCursorViewWait(WorldTradeWork *wk);
static void Search_SubSequenceMessagePrint(WorldTradeWork *wk, int messageNumber, int wait, int flag, u16 dat);
static void Search_WantLabelPrint(BmpWin **win, BmpWin **countryWindow, MsgData *messageManager,
                                  WorldTradePrint *print);
static void Search_FriendViewButtonPrint(BmpWin *win, MsgData *messageManager, int flag, WorldTradePrint *print);
static BOOL Search_DpwSearchCompare(const Dpw_Tr_PokemonSearchData *s1, const Dpw_Tr_PokemonSearchData *s2,
                                    int countryCode1, int countryCode2);
static void Search_SlideScreenVFunction(WorldTradeWork *wk);
static void Search_BgBlendSet(int rate);

// The cursor's position, its animation and its animation when chosen, at each place
static u16 sSearchCursorPosition[CURSOR_POSITION_NUMBER][4] = {
    { 0, 0, 2, 11 },    { 0, 40, 2, 11 },   { 0, 80, 2, 11 },    { 0, 120, 2, 11 },
    { 192, 32, 3, 12 }, { 192, 72, 3, 12 }, { 192, 112, 3, 12 },
};

static int (*sSearchSubSequenceTable[])(WorldTradeWork *wk) = {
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

int WorldTrade_Search_Init(WorldTradeWork *wk, int seq) {
    WorldTradeInputHeader header;

    Search_InitWork(wk);
    Search_BgInit();
    Search_BgGraphicSet(wk);
    Search_BmpWindowInit(wk);
    Search_SetCellActor(wk);
    WorldTrade_SubLcdBgInit(wk, 0, 0);
    WorldTrade_SubLcdWindowGraphicSet(wk);
    WorldTrade_SubLcdExplainPut(wk, 4);
    wk->subLcdBgKeep = 0;

    // The header's config is left unset
    header.menuWin = wk->menuWin;
    header.backWindow = &wk->backWindow;
    header.cursorActor = wk->subCursorActor;
    header.arrowActor[0] = wk->boxArrowActor[0];
    header.arrowActor[1] = wk->boxArrowActor[1];
    header.searchCursorActor = wk->cursorActor;
    header.messageManager = wk->messageManager;
    header.monsNameManager = wk->monsNameManager;
    header.countryNameManager = wk->countryNameManager;
    header.dex = wk->param->pokedex;
    header.sinnohTable = wk->dw->sinnohTable;
    wk->inputWork = WorldTrade_Input_Init(&header, 2, INPUT_SITUATION_SEARCH);

    Search_WantLabelPrint(&wk->infoWindow[0], wk->countryWindow, wk->messageManager, &wk->print);
    Search_FriendViewButtonPrint(wk->infoWindow[8], wk->messageManager, wk->subLcdTouchOK, &wk->print);
    WorldTrade_PokemonNamePrint(wk->infoWindow[1], wk->monsNameManager, wk->search.characterNo, WT_TEXT_ALIGN_LEFT, 0,
                                SEARCH_INFO_COLOR, &wk->print);
    WorldTrade_SexPrint(wk->infoWindow[3], wk->messageManager, wk->search.gender, 1, 0, WT_TEXT_ALIGN_LEFT,
                        SEARCH_INFO_COLOR, &wk->print);
    WorldTrade_WantLevelPrint(
        wk->infoWindow[5], wk->messageManager,
        WorldTrade_LevelTermGet(wk->search.level_min, wk->search.level_max, LEVEL_PRINT_TABLE_SEARCH),
        WT_TEXT_ALIGN_LEFT, 0, SEARCH_INFO_COLOR, LEVEL_PRINT_TABLE_SEARCH, &wk->print);
    WorldTrade_CountryPrint(wk->countryWindow[1], wk->countryNameManager, wk->messageManager, wk->countryCode,
                            WT_TEXT_ALIGN_LEFT, 0, SEARCH_INFO_COLOR, &wk->print);

    wk->vfunc2 = Search_SlideScreenVFunction;
    if (wk->subProcessMode == WT_MODE_SEARCH_FROM_TITLE) {
        GFL_WipeSet(WIPE_MODE_MAIN, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, 0, 6, 1, HEAPID_WORLDTRADE);
    }
    wk->subprocessSequence = SEARCH_SEQUENCE_START;
    return WT_SEQUENCE_FADEIN;
}

int WorldTrade_Search_Main(WorldTradeWork *wk, int seq) {
    int ret = sSearchSubSequenceTable[wk->subprocessSequence](wk);
    int i;

    for (i = 0; i < 8; i++) {
        WorldTrade_ActorPosition(wk->subActor[i], wk->subActorY[i][0], wk->subActorY[i][1] + wk->drawOffset);
    }
    WorldTrade_CellActor_PositionChange(wk->cursorActor, sSearchCursorPosition[Search_CursorPositionGet(wk)][0],
                                        sSearchCursorPosition[Search_CursorPositionGet(wk)][1] - wk->drawOffset);
    WorldTrade_ActorPosition(wk->promptDsActor, 55, wk->drawOffset + 168);
    return ret;
}

int WorldTrade_Search_End(WorldTradeWork *wk, int seq) {
    wk->vfunc2 = NULL;
    WorldTrade_Input_Exit(wk->inputWork);
    Search_DelCellActor(wk);
    Search_FreeWork(wk);
    Search_BmpWindowDelete(wk);
    Search_BgExit();
    if (wk->subNextProcess == WORLDTRADE_TITLE) {
        wk->subLcdBgKeep = 1;
    }
    WorldTrade_SubLcdBgExit(wk);
    CellActor_SetVisible(wk->promptDsActor, FALSE);
    WorldTrade_SubProcessUpdate(wk);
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
    GFL_BGSystemClearCharCore(2, 32, 0, HEAPID_WORLDTRADE);
    GFL_BGSystemClearCharCore(0, 32, 0, HEAPID_WORLDTRADE);
    GFL_BGSystemClearCharCore(3, 32, 0, HEAPID_WORLDTRADE);
}

static void Search_BgExit(void) {
    GFL_BGSystemReleaseBG(2);
    GFL_BGSystemReleaseBG(1);
    GFL_BGSystemReleaseBG(0);
    GFL_BGSystemReleaseBG(3);
}

static void Search_BgGraphicSet(WorldTradeWork *wk) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_WORLDTRADE, HEAPID_WORLDTRADE);

    GFL_G2DIOLoadArcNCLRDefault(arc, 2, 0, 0, 0x60, HEAPID_WORLDTRADE);
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, 0, 0x1a0, 0x20, HEAPID_WORLDTRADE);
    LoadSystemMessageBox(0, 1, 14, 0, HEAPID_WORLDTRADE);
    LoadSystemMessageBox(0, 31, 11, 0, HEAPID_WORLDTRADE);
    GFL_BGSystemLoadArcNCGRStatic(arc, 11, 1, 0, 0, TRUE, HEAPID_WORLDTRADE);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 23, 1, 0, 0, TRUE, HEAPID_WORLDTRADE);
    GFL_BGSystemLoadArcNCGRStatic(arc, 12, 2, 0, 0, TRUE, HEAPID_WORLDTRADE);
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, 4, 0x20, 0x20, HEAPID_WORLDTRADE);
    GFL_ArcToolFree(arc);
}

static void Search_SetCellActor(WorldTradeWork *wk) {
    CellActorSetup setup;

    MI_CpuFill8(&setup, 0, sizeof(CellActorSetup));
    setup.x = sSearchCursorPosition[0][0];
    setup.y = sSearchCursorPosition[0][1];
    wk->cursorActor = CellActor_Create(
        wk->cellActorUnit, wk->cellActorResource[WT_CELL_ACTOR_RESOURCE_MAIN2][WT_CELL_ACTOR_RESOURCE_CHAR],
        wk->cellActorResource[WT_CELL_ACTOR_RESOURCE_MAIN][WT_CELL_ACTOR_RESOURCE_PLTT],
        wk->cellActorResource[WT_CELL_ACTOR_RESOURCE_MAIN2][WT_CELL_ACTOR_RESOURCE_CELL], &setup, 0, HEAPID_WORLDTRADE);
    CellActor_SetAutoAnim(wk->cursorActor, TRUE);
    CellActor_SetSequence(wk->cursorActor, sSearchCursorPosition[0][2]);
    CellActor_SetBgPriority(wk->cursorActor, 1);
    if (GCTX_HIDIsUsingTouch() == TRUE) {
        CellActor_SetVisible(wk->cursorActor, FALSE);
    } else {
        CellActor_SetVisible(wk->cursorActor, TRUE);
    }

    setup.x = 160;
    setup.y = 32;
    wk->subCursorActor = CellActor_Create(
        wk->cellActorUnit, wk->cellActorResource[WT_CELL_ACTOR_RESOURCE_MAIN2][WT_CELL_ACTOR_RESOURCE_CHAR],
        wk->cellActorResource[WT_CELL_ACTOR_RESOURCE_MAIN][WT_CELL_ACTOR_RESOURCE_PLTT],
        wk->cellActorResource[WT_CELL_ACTOR_RESOURCE_MAIN2][WT_CELL_ACTOR_RESOURCE_CELL], &setup, 0, HEAPID_WORLDTRADE);
    CellActor_SetSequence(wk->subCursorActor, 4);
    CellActor_SetVisible(wk->subCursorActor, FALSE);

    setup.x = 228;
    setup.y = 117;
    wk->boxArrowActor[0] = CellActor_Create(
        wk->cellActorUnit, wk->cellActorResource[WT_CELL_ACTOR_RESOURCE_MAIN][WT_CELL_ACTOR_RESOURCE_CHAR],
        wk->cellActorResource[WT_CELL_ACTOR_RESOURCE_MAIN][WT_CELL_ACTOR_RESOURCE_PLTT],
        wk->cellActorResource[WT_CELL_ACTOR_RESOURCE_MAIN][WT_CELL_ACTOR_RESOURCE_CELL], &setup, 0, HEAPID_WORLDTRADE);
    CellActor_SetSequence(wk->boxArrowActor[0], 38);
    CellActor_SetVisible(wk->boxArrowActor[0], FALSE);

    setup.x = 140;
    wk->boxArrowActor[1] = CellActor_Create(
        wk->cellActorUnit, wk->cellActorResource[WT_CELL_ACTOR_RESOURCE_MAIN][WT_CELL_ACTOR_RESOURCE_CHAR],
        wk->cellActorResource[WT_CELL_ACTOR_RESOURCE_MAIN][WT_CELL_ACTOR_RESOURCE_PLTT],
        wk->cellActorResource[WT_CELL_ACTOR_RESOURCE_MAIN][WT_CELL_ACTOR_RESOURCE_CELL], &setup, 0, HEAPID_WORLDTRADE);
    CellActor_SetSequence(wk->boxArrowActor[1], 39);
    CellActor_SetVisible(wk->boxArrowActor[1], FALSE);

    GFL_NetSetIconScreen(FALSE, HEAPID_WORLDTRADE);
}

static void Search_DelCellActor(WorldTradeWork *wk) {
    CellActor_Delete(wk->cursorActor);
    CellActor_Delete(wk->subCursorActor);
    CellActor_Delete(wk->boxArrowActor[0]);
    CellActor_Delete(wk->boxArrowActor[1]);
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

static void Search_BmpWindowInit(WorldTradeWork *wk) {
    BmpWin *win;
    int i;

    wk->msgWin = BmpWindow_CreateDynamic(0, 2, 21, 27, 2, 13, TRUE);
    GFL_BitmapFill(BmpWindow_GetBitmap(wk->msgWin), 0);
    win = wk->msgWin;
    BmpWindow_FlushChar(win);
    BmpWindow_FlushMap(win);
    GFL_BGSystemLoadScript(BmpWindow_GetBGIndex(win));
    GFL_BGSystemFillChar(3, 0, 1, 0);

    for (i = 0; i < 6; i++) {
        wk->infoWindow[i] = BmpWindow_CreateDynamic(3, sSearchInfoWindowPosition[i][0], sSearchInfoWindowPosition[i][1],
                                                    11, 2, 13, FALSE);
        GFL_BitmapFill(BmpWindow_GetBitmap(wk->infoWindow[i]), 0);
        win = wk->infoWindow[i];
        BmpWindow_FlushChar(win);
        BmpWindow_FlushMap(win);
        GFL_BGSystemLoadScript(BmpWindow_GetBGIndex(win));
    }
    for (i = 0; i < 2; i++) {
        wk->countryWindow[i] = BmpWindow_CreateDynamic(3, sSearchCountryWindowPosition[i][0],
                                                       sSearchCountryWindowPosition[i][1], 28, 2, 13, FALSE);
        GFL_BitmapFill(BmpWindow_GetBitmap(wk->countryWindow[i]), 0);
        win = wk->countryWindow[i];
        BmpWindow_FlushChar(win);
        BmpWindow_FlushMap(win);
        GFL_BGSystemLoadScript(BmpWindow_GetBGIndex(win));
    }
    for (i = 0; i < 3; i++) {
        wk->infoWindow[6 + i] = BmpWindow_CreateDynamic(3, sSearchButtonWindowPosition[i][0],
                                                        sSearchButtonWindowPosition[i][1], 10, 2, 13, FALSE);
        GFL_BitmapFill(BmpWindow_GetBitmap(wk->infoWindow[6 + i]), 0);
        win = wk->infoWindow[6 + i];
        BmpWindow_FlushChar(win);
        BmpWindow_FlushMap(win);
        GFL_BGSystemLoadScript(BmpWindow_GetBGIndex(win));
    }
}

static void Search_BmpWindowDelete(WorldTradeWork *wk) {
    int i;

    WorldTrade_PrintClear(&wk->print);
    BmpWindow_Free(wk->explainWindow);
    BmpWindow_Free(wk->msgWin);
    for (i = 0; i < 9; i++) {
        BmpWindow_Free(wk->infoWindow[i]);
    }
    for (i = 0; i < 2; i++) {
        BmpWindow_Free(wk->countryWindow[i]);
    }
    GFL_BGSystemFreeFilledChar(3, 1, 0);
}

static void Search_InitWork(WorldTradeWork *wk) {
    wk->talkString = GFL_StringBufCreate(180, HEAPID_WORLDTRADE);
    wk->titleString = GFL_MessageDataLoadStringBufferNew(wk->messageManager, 0x30);
    wk->dw = GFL_HeapAllocate(HEAPID_WORLDTRADE, sizeof(WorldTradeDepositWork), FALSE, "worldtrade_search.c", 849);
    MIi_CpuClearFast(0, wk->dw, sizeof(WorldTradeDepositWork));
    wk->dw->sinnohTable = WorldTrade_SinnohPokedexDataGet(HEAPID_WORLDTRADE);
    WorldTrade_SelectListPositionInit(&wk->selectListPosition);
}

static void Search_FreeWork(WorldTradeWork *wk) {
    GFL_HeapFree(wk->dw->sinnohTable);
    GFL_HeapFree(wk->dw);
    GFL_StringBufFree(wk->talkString);
    GFL_StringBufFree(wk->titleString);
}

static int Search_SubSequenceStart(WorldTradeWork *wk) {
    if (GCTX_HIDIsUsingTouch() == TRUE) {
        CellActor_SetVisible(wk->cursorActor, FALSE);
    } else {
        CellActor_SetVisible(wk->cursorActor, TRUE);
    }

    if (wk->subProcessMode == WT_MODE_SEARCH_PARTNER_RETURN) {
        if (wk->searchResult != 0) {
            Search_SubSequenceMessagePrint(wk, 0x26, 0, 0, 0xf0f);
        } else {
            Search_SubSequenceMessagePrint(wk, 8, 1, 0, 0xf0f);
        }
        if (GX_GetMasterBrightness() == -16) {
            GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, 0, 16, 1, HEAPID_WORLDTRADE);
            wk->subprocessSequence = SEARCH_SEQUENCE_RETURN_SCREEN2;
        } else {
            wk->subprocessSequence = SEARCH_SEQUENCE_MAIN;
        }
    } else {
        Search_SubSequenceMessagePrint(wk, 8, 1, 0, 0xf0f);
        WorldTrade_SetNextSequence(wk, SEARCH_SEQUENCE_MES_WAIT, SEARCH_SEQUENCE_MAIN);
    }
    CellActor_SetVisible(wk->promptDsActor, TRUE);
    return WT_SEQUENCE_MAIN;
}

static const TouchRect sSearchTouchRects[] = {
    { 3, 41, 2, 99 },     { 43, 81, 2, 99 },    { 83, 121, 2, 99 },    { 123, 161, 2, 99 },
    { 19, 45, 145, 255 }, { 58, 85, 145, 255 }, { 98, 125, 145, 255 }, { TOUCH_RECT_END, 0, 0, 0 },
};

// The column and row of the cursor that each touch rectangle puts it on
static u8 sSearchCursorTable[CURSOR_POSITION_NUMBER][2] = {
    { 0, 0 }, { 0, 1 }, { 0, 2 }, { 0, 3 }, { 1, 0 }, { 1, 1 }, { 1, 2 },
};

static int Search_TouchPanelFunction(WorldTradeWork *wk) {
    return GFL_HIDGetTouchPressedRect(sSearchTouchRects);
}

static void Search_DecideFunction(WorldTradeWork *wk, int decide) {
    PersonalData *personal;
    int sexSelection;

    switch (decide) {
    case CURSOR_POSITION_POKEMON:
        wk->subprocessSequence = SEARCH_SEQUENCE_INPUT_POKENAME_MES;
        break;
    case CURSOR_POSITION_SEX:
        if (wk->search.characterNo != 0) {
            personal = PML_PersonalLoad(wk->search.characterNo, 0, HEAPID_WORLDTRADE);
            sexSelection = PML_PersonalGetParam(personal, PERSONAL_SEX_RATIO);
            PML_PersonalFree(personal);
            wk->dw->sexSelection = sexSelection;
            if (WorldTrade_SexSelectionCheck(&wk->search, wk->dw->sexSelection)) {
                break;
            }
        }
        wk->subprocessSequence = SEARCH_SEQUENCE_SEX_SELECT_MES;
        break;
    case CURSOR_POSITION_LEVEL:
        wk->subprocessSequence = SEARCH_SEQUENCE_LEVEL_SELECT_MES;
        break;
    case CURSOR_POSITION_NATION:
        wk->subprocessSequence = SEARCH_SEQUENCE_COUNTRY_SELECT_MES;
        break;
    case CURSOR_POSITION_VIEW:
        if (wk->searchResult != 0) {
            wk->subprocessSequence = SEARCH_SEQUENCE_EXCHANGE_SCREEN1;
            GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, 0, 16, 1, HEAPID_WORLDTRADE);
        }
        break;
    case CURSOR_POSITION_SEARCH:
        wk->subprocessSequence = SEARCH_SEQUENCE_SEARCH_CHECK;
        break;
    case CURSOR_POSITION_BACK:
        Search_SubSequenceMessagePrint(wk, 0xf, 1, 0, 0xf0f);
        WorldTrade_SetNextSequence(wk, SEARCH_SEQUENCE_MES_WAIT, SEARCH_SEQUENCE_YESNO);
        break;
    }
}

static int Search_SubSequenceMain(WorldTradeWork *wk) {
    int touch = Search_TouchPanelFunction(wk);
    PersonalData *personal;
    int sexSelection;
    int pos;

    if (touch != TOUCH_RECT_NONE) {
        GCTX_HIDSetUsingTouch(TRUE);
        Search_TouchCursorMove(wk, touch);
        pos = Search_CursorPositionGet(wk);
        switch (pos) {
        case CURSOR_POSITION_SEX:
            if (wk->search.characterNo != 0) {
                personal = PML_PersonalLoad(wk->search.characterNo, 0, HEAPID_WORLDTRADE);
                sexSelection = PML_PersonalGetParam(personal, PERSONAL_SEX_RATIO);
                PML_PersonalFree(personal);
                wk->dw->sexSelection = sexSelection;
                if (WorldTrade_SexSelectionCheck(&wk->search, wk->dw->sexSelection)) {
                    CellActor_SetVisible(wk->cursorActor, TRUE);
                    CellActor_SetSequence(wk->cursorActor, sSearchCursorPosition[Search_CursorPositionGet(wk)][3]);
                    GFL_SoundSEPlay(SEQ_SE_BEEP);
                    return WT_SEQUENCE_MAIN;
                }
            }
            CellActor_SetVisible(wk->cursorActor, TRUE);
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            CellActor_SetSequence(wk->cursorActor, sSearchCursorPosition[Search_CursorPositionGet(wk)][3]);
            wk->subprocessSequence = SEARCH_SEQUENCE_CURSOR_DECIDE_WAIT;
            break;
        case CURSOR_POSITION_SEARCH:
            if (wk->search.characterNo == 0 ||
                Search_DpwSearchCompare(&wk->search, &wk->searchBackup, wk->countryCode, wk->searchBackupCountryCode)) {
                GFL_SoundSEPlay(SEQ_SE_BEEP);
            } else {
                GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            }
            CellActor_SetVisible(wk->cursorActor, TRUE);
            CellActor_SetSequence(wk->cursorActor, sSearchCursorPosition[Search_CursorPositionGet(wk)][3]);
            wk->subprocessSequence = SEARCH_SEQUENCE_CURSOR_DECIDE_WAIT;
            break;
        case CURSOR_POSITION_VIEW:
            if (wk->searchResult != 0) {
                CellActor_SetVisible(wk->cursorActor, TRUE);
                GFL_SoundSEPlay(SEQ_SE_DECIDE1);
                CellActor_SetSequence(wk->cursorActor, sSearchCursorPosition[Search_CursorPositionGet(wk)][3]);
                wk->subprocessSequence = SEARCH_SEQUENCE_CURSOR_DECIDE_WAIT;
            } else {
                CellActor_SetVisible(wk->cursorActor, TRUE);
                CellActor_SetSequence(wk->cursorActor, sSearchCursorPosition[Search_CursorPositionGet(wk)][3]);
                GFL_SoundSEPlay(SEQ_SE_BEEP);
                wk->subprocessSequence = SEARCH_SEQUENCE_CURSOR_VIEW_WAIT;
            }
            break;
        default:
            CellActor_SetVisible(wk->cursorActor, TRUE);
            if (pos == CURSOR_POSITION_BACK) {
                GFL_SoundSEPlay(SEQ_SE_CANCEL1);
            } else {
                GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            }
            CellActor_SetSequence(wk->cursorActor, sSearchCursorPosition[Search_CursorPositionGet(wk)][3]);
            wk->subprocessSequence = SEARCH_SEQUENCE_CURSOR_DECIDE_WAIT;
            break;
        }
    } else {
        if (GCTX_HIDGetPressedKeys() != 0 && GCTX_HIDIsUsingTouch() == TRUE) {
            CellActor_SetVisible(wk->cursorActor, TRUE);
            GCTX_HIDSetUsingTouch(FALSE);
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            return WT_SEQUENCE_MAIN;
        }
        Search_CursorMove(wk);
        if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_A) {
            pos = Search_CursorPositionGet(wk);
            switch (pos) {
            case CURSOR_POSITION_SEX:
                if (wk->search.characterNo != 0) {
                    personal = PML_PersonalLoad(wk->search.characterNo, 0, HEAPID_WORLDTRADE);
                    sexSelection = PML_PersonalGetParam(personal, PERSONAL_SEX_RATIO);
                    PML_PersonalFree(personal);
                    wk->dw->sexSelection = sexSelection;
                    if (WorldTrade_SexSelectionCheck(&wk->search, wk->dw->sexSelection)) {
                        CellActor_SetVisible(wk->cursorActor, TRUE);
                        CellActor_SetSequence(wk->cursorActor, sSearchCursorPosition[Search_CursorPositionGet(wk)][3]);
                        GFL_SoundSEPlay(SEQ_SE_BEEP);
                        return WT_SEQUENCE_MAIN;
                    }
                }
                CellActor_SetVisible(wk->cursorActor, TRUE);
                GFL_SoundSEPlay(SEQ_SE_DECIDE1);
                CellActor_SetSequence(wk->cursorActor, sSearchCursorPosition[Search_CursorPositionGet(wk)][3]);
                wk->subprocessSequence = SEARCH_SEQUENCE_CURSOR_DECIDE_WAIT;
                break;
            case CURSOR_POSITION_SEARCH:
                if (wk->search.characterNo == 0 ||
                    Search_DpwSearchCompare(&wk->search, &wk->searchBackup, wk->countryCode,
                                            wk->searchBackupCountryCode)) {
                    GFL_SoundSEPlay(SEQ_SE_BEEP);
                } else {
                    GFL_SoundSEPlay(SEQ_SE_DECIDE1);
                }
                CellActor_SetSequence(wk->cursorActor, sSearchCursorPosition[Search_CursorPositionGet(wk)][3]);
                wk->subprocessSequence = SEARCH_SEQUENCE_CURSOR_DECIDE_WAIT;
                break;
            case CURSOR_POSITION_VIEW:
                if (wk->searchResult != 0) {
                    GFL_SoundSEPlay(SEQ_SE_DECIDE1);
                    CellActor_SetSequence(wk->cursorActor, sSearchCursorPosition[Search_CursorPositionGet(wk)][3]);
                    wk->subprocessSequence = SEARCH_SEQUENCE_CURSOR_DECIDE_WAIT;
                } else {
                    CellActor_SetVisible(wk->cursorActor, TRUE);
                    CellActor_SetSequence(wk->cursorActor, sSearchCursorPosition[Search_CursorPositionGet(wk)][3]);
                    GFL_SoundSEPlay(SEQ_SE_BEEP);
                    wk->subprocessSequence = SEARCH_SEQUENCE_CURSOR_VIEW_WAIT;
                }
                break;
            default:
                if (pos == CURSOR_POSITION_BACK) {
                    GFL_SoundSEPlay(SEQ_SE_CANCEL1);
                } else {
                    GFL_SoundSEPlay(SEQ_SE_DECIDE1);
                }
                CellActor_SetSequence(wk->cursorActor, sSearchCursorPosition[Search_CursorPositionGet(wk)][3]);
                wk->subprocessSequence = SEARCH_SEQUENCE_CURSOR_DECIDE_WAIT;
                break;
            }
        } else if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_B) {
            wk->dw->cursorSide = 1;
            wk->dw->rightCursorPosition = 2;
            CellActor_SetSequence(wk->cursorActor, sSearchCursorPosition[Search_CursorPositionGet(wk)][3]);
            wk->subprocessSequence = SEARCH_SEQUENCE_CURSOR_QUIT_WAIT;
            GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        }
    }
    return WT_SEQUENCE_MAIN;
}

static int Search_SubSequenceSearchCheck(WorldTradeWork *wk) {
    if (wk->search.characterNo == 0) {
        Search_SubSequenceMessagePrint(wk, 0xc, 1, 0, 0xf0f);
        WorldTrade_SetNextSequence(wk, SEARCH_SEQUENCE_MES_WAIT, SEARCH_SEQUENCE_MAIN);
    } else if (Search_DpwSearchCompare(&wk->search, &wk->searchBackup, wk->countryCode, wk->searchBackupCountryCode)) {
        Search_SubSequenceMessagePrint(wk, 0x27, 1, 0, 0xf0f);
        WorldTrade_SetNextSequence(wk, SEARCH_SEQUENCE_MES_WAIT, SEARCH_SEQUENCE_MAIN);
    } else {
        GFL_SoundSEPlay(SEQ_SE_SYS_78);
        wk->searchResultDelay = 118;
        Search_SubSequenceMessagePrint(wk, 0xd, 1, 0, 0xf0f);
        WorldTrade_SetNextSequence(wk, SEARCH_SEQUENCE_MES_WAIT, SEARCH_SEQUENCE_SERVER_QUERY);
        if (wk->searchResult > 0) {
            WorldTrade_SubLcdMatchObjHide(wk);
        }
    }
    return WT_SEQUENCE_MAIN;
}

static int Search_SubSequenceServerQuery(WorldTradeWork *wk) {
    if (wk->countryCode == 0) {
        DpwTr_Search(&wk->search, SEARCH_POKEMON_MAX, wk->downloadPokemonData);
    } else {
        Dpw_Tr_PokemonSearchDataEx searchEx;

        MI_CpuFill8(&searchEx, 0, sizeof(Dpw_Tr_PokemonSearchDataEx));
        searchEx.characterNo = wk->search.characterNo;
        searchEx.gender = wk->search.gender;
        searchEx.level_min = wk->search.level_min;
        searchEx.level_max = wk->search.level_max;
        searchEx.unused = wk->search.unused;
        searchEx.maxNum = SEARCH_POKEMON_MAX;
        searchEx.countryCode = wk->countryCode;
        DpwTr_SearchEx(&searchEx, wk->downloadPokemonData);
    }
    wk->searchBackup = wk->search;
    wk->searchBackupCountryCode = wk->countryCode;
    wk->timeoutCount = 0;
    wk->subprocessSequence = SEARCH_SEQUENCE_SERVER_RESULT;
    wk->subLcdTouchOK = 0;
    return WT_SEQUENCE_MAIN;
}

static int Search_SubSequenceServerResult(WorldTradeWork *wk) {
    s32 result;

    if (DpwTr_IsFinished()) {
        result = DpwTr_GetResult();
        wk->timeoutCount = 0;
        switch (result) {
        case 0:
        case 1:
        case 2:
        case 3:
        case 4:
        case 5:
        case 6:
        case 7:
            wk->searchResult = result;
            wk->subprocessSequence = SEARCH_SEQUENCE_SEARCH_RESULT_MESSAGE;
            break;
        case DPW_TR_RESULT_SERVER_MAINTENANCE:
        case -14:
            GFL_SoundStop();
            wk->searchResult = 0;
            wk->subprocessSequence = SEARCH_SEQUENCE_ERROR_DISCONNECT_MES1;
            GFL_NetErrShutdown();
            NetState_ClearWifiError();
            GFL_NetErrClear();
            NetState_ClearError();
            break;
        case DPW_TR_RESULT_ERROR:
            GFL_SoundStop();
            WorldTrade_ShowFatalError(wk);
            break;
        case DPW_TR_RESULT_CANCELED:
        case -15:
            GFL_SoundStop();
            wk->subprocessSequence = SEARCH_SEQUENCE_SERVER_QUERY_FAILURE;
            break;
        }
    } else if (++wk->timeoutCount == SEARCH_TIMEOUT) {
        GFL_SoundStop();
        WorldTrade_ShowFatalError(wk);
    }
    return WT_SEQUENCE_MAIN;
}

static int Search_SubSequenceSearchResultMessage(WorldTradeWork *wk) {
    if (wk->searchResultDelay == 0) {
        GFL_SoundStop();
        WorldTrade_SubLcdMatchObjAppear(wk, wk->searchResult, 1);
        if (wk->searchResult == 0) {
            Search_FriendViewButtonPrint(wk->infoWindow[8], wk->messageManager, 0, &wk->print);
        } else {
            Search_FriendViewButtonPrint(wk->infoWindow[8], wk->messageManager, 1, &wk->print);
        }
        wk->subprocessSequence = SEARCH_SEQUENCE_SEARCH_RESULT_MESSAGE_WAIT;
    }
    return WT_SEQUENCE_MAIN;
}

static int Search_SubSequenceSearchResultMessageWait(WorldTradeWork *wk) {
    if (wk->searchResult == 0) {
        Search_SubSequenceMessagePrint(wk, 0xe, 1, 0, 0xf0f);
        WorldTrade_SetNextSequence(wk, SEARCH_SEQUENCE_MES_WAIT, SEARCH_SEQUENCE_MAIN);
        GFL_SoundSEPlay(SEQ_SE_BEEP);
    } else {
        Search_SubSequenceMessagePrint(wk, 0x24, 1, 0, 0xf0f);
        WorldTrade_SetNextSequence(wk, SEARCH_SEQUENCE_MES_WAIT, SEARCH_SEQUENCE_RESULT_TOUCH_MESSAGE);
        wk->wait = 0;
    }
    return WT_SEQUENCE_MAIN;
}

static int Search_SubSequenceResultTouchMessage(WorldTradeWork *wk) {
    if (++wk->wait > 45) {
        Search_SubSequenceMessagePrint(wk, 0x26, 1, 0, 0xf0f);
        WorldTrade_SetNextSequence(wk, SEARCH_SEQUENCE_MES_WAIT, SEARCH_SEQUENCE_MAIN);
        wk->subLcdTouchOK = 1;
    }
    return WT_SEQUENCE_MAIN;
}

static int Search_SubSequenceServerQueryFailure(WorldTradeWork *wk) {
    wk->searchBackup.characterNo = 0;
    Search_SubSequenceMessagePrint(wk, 0x2c, 1, 0, 0xf0f);
    WorldTrade_SetNextSequence(wk, SEARCH_SEQUENCE_MES_WAIT, SEARCH_SEQUENCE_MAIN);
    GFL_SoundSEPlay(SEQ_SE_BEEP);
    wk->searchResult = 0;
    Search_FriendViewButtonPrint(wk->infoWindow[8], wk->messageManager, 0, &wk->print);
    return WT_SEQUENCE_MAIN;
}

static int Search_SubSequenceErrorDisconnectMessage1(WorldTradeWork *wk) {
    Search_SubSequenceMessagePrint(wk, 0xab, 4, 0, 0xf0f);
    WorldTrade_SetNextSequence(wk, SEARCH_SEQUENCE_MES_WAIT_KEY, SEARCH_SEQUENCE_ERROR_DISCONNECT_MES2);
    wk->wait = 0;
    GFL_SoundSEPlay(SEQ_SE_BEEP);
    return WT_SEQUENCE_MAIN;
}

static int Search_SubSequenceErrorDisconnectMessage2(WorldTradeWork *wk) {
    Search_SubSequenceMessagePrint(wk, 0xac, 4, 0, 0xf0f);
    WorldTrade_SetNextSequence(wk, SEARCH_SEQUENCE_MES_WAIT_KEY, SEARCH_SEQUENCE_END_TO_ENTER);
    WorldTrade_SubProcessChange(wk, WORLDTRADE_ENTER, WT_MODE_RELOGIN);
    GFL_SoundSEPlay(SEQ_SE_BEEP);
    return WT_SEQUENCE_MAIN;
}

static int Search_CursorPositionGet(WorldTradeWork *wk) {
    int pos;

    if (wk->dw->cursorSide == 0) {
        pos = wk->dw->leftCursorPosition;
    } else {
        pos = wk->dw->rightCursorPosition + 4;
    }
    GFL_ASSERT(pos < 7);
    return pos;
}

static void Search_CursorMove(WorldTradeWork *wk) {
    if (GCTX_HIDGetPressedKeys() & PAD_KEY_UP) {
        if (wk->dw->cursorSide == 0) {
            if (wk->dw->leftCursorPosition > 0) {
                wk->dw->leftCursorPosition--;
                GFL_SoundSEPlay(SEQ_SE_SELECT1);
                CellActor_SetSequence(wk->cursorActor, sSearchCursorPosition[Search_CursorPositionGet(wk)][2]);
            }
        } else if (wk->dw->rightCursorPosition > 0) {
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            wk->dw->rightCursorPosition--;
            CellActor_SetSequence(wk->cursorActor, sSearchCursorPosition[Search_CursorPositionGet(wk)][2]);
        }
    } else if (GCTX_HIDGetPressedKeys() & PAD_KEY_DOWN) {
        if (wk->dw->cursorSide == 0) {
            if (wk->dw->leftCursorPosition < 3) {
                wk->dw->leftCursorPosition++;
                GFL_SoundSEPlay(SEQ_SE_SELECT1);
                CellActor_SetSequence(wk->cursorActor, sSearchCursorPosition[Search_CursorPositionGet(wk)][2]);
            }
        } else if (wk->dw->rightCursorPosition < 2) {
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            wk->dw->rightCursorPosition++;
            CellActor_SetSequence(wk->cursorActor, sSearchCursorPosition[Search_CursorPositionGet(wk)][2]);
        }
    } else if (GCTX_HIDGetPressedKeys() & PAD_KEY_RIGHT) {
        if (wk->dw->cursorSide != 1) {
            wk->dw->cursorSide = 1;
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            CellActor_SetSequence(wk->cursorActor, sSearchCursorPosition[Search_CursorPositionGet(wk)][2]);
        } else {
            wk->dw->cursorSide = 1;
        }
    } else if (GCTX_HIDGetPressedKeys() & PAD_KEY_LEFT) {
        if (wk->dw->cursorSide != 0) {
            wk->dw->cursorSide = 0;
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            CellActor_SetSequence(wk->cursorActor, sSearchCursorPosition[Search_CursorPositionGet(wk)][2]);
        } else {
            wk->dw->cursorSide = 0;
        }
    }
    WorldTrade_CellActor_PositionChange(wk->cursorActor, sSearchCursorPosition[Search_CursorPositionGet(wk)][0],
                                        sSearchCursorPosition[Search_CursorPositionGet(wk)][1]);
}

static void Search_TouchCursorMove(WorldTradeWork *wk, int touch) {
    if (sSearchCursorTable[touch][0] == 0) {
        wk->dw->cursorSide = 0;
        wk->dw->leftCursorPosition = sSearchCursorTable[touch][1];
    } else {
        wk->dw->cursorSide = 1;
        wk->dw->rightCursorPosition = sSearchCursorTable[touch][1];
    }
    WorldTrade_CellActor_PositionChange(wk->cursorActor, sSearchCursorPosition[Search_CursorPositionGet(wk)][0],
                                        sSearchCursorPosition[Search_CursorPositionGet(wk)][1]);
}

static int Search_SubSequenceEnd(WorldTradeWork *wk) {
    if (wk->drawOffset == 0) {
        GFL_WipeSet(WIPE_MODE_MAIN, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, 0, 6, 1, HEAPID_WORLDTRADE);
    }
    wk->subprocessSequence = SEARCH_SEQUENCE_START;
    return WT_SEQUENCE_FADEOUT;
}

static int Search_SubSequenceEndToEnter(WorldTradeWork *wk) {
    DpwTr_End();
    WorldTrade_TimeIconDel(wk);
    GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, 0, 6, 1, HEAPID_WORLDTRADE);
    wk->subprocessSequence = SEARCH_SEQUENCE_START;
    return WT_SEQUENCE_FADEOUT;
}

static int Search_SubSequenceInputPokenameMessage(WorldTradeWork *wk) {
    Search_SubSequenceMessagePrint(wk, 9, 1, 0, 0xf0f);
    WorldTrade_SetNextSequence(wk, SEARCH_SEQUENCE_MES_WAIT, SEARCH_SEQUENCE_POKENAME_SELECT_LIST);
    return WT_SEQUENCE_MAIN;
}

static int Search_SubSequencePokenameSelectList(WorldTradeWork *wk) {
    WorldTrade_Input_Start(wk->inputWork, INPUT_MODE_POKEMON_NAME);
    Search_BgBlendSet(9);
    wk->subprocessSequence = SEARCH_SEQUENCE_POKENAME_SELECT_WAIT;
    return WT_SEQUENCE_MAIN;
}

static int Search_SubSequencePokenameSelectWait(WorldTradeWork *wk) {
    u32 ret = WorldTrade_Input_Main(wk->inputWork);
    PersonalData *personal;
    int sexSelection;

    switch (ret) {
    case BMPMENULIST_CANCEL:
        Search_BgBlendSet(0);
        wk->subprocessSequence = SEARCH_SEQUENCE_START;
        WorldTrade_SelectNameListBackup(&wk->selectListPosition,
                                        wk->dw->headwordListPosition + wk->dw->headwordPosition,
                                        wk->dw->nameListPosition, wk->dw->namePosition);
        break;
    case BMPMENULIST_NULL:
        break;
    default:
        Search_BgBlendSet(0);
        wk->search.characterNo = ret;
        wk->subprocessSequence = SEARCH_SEQUENCE_START;
        GFL_BitmapFill(BmpWindow_GetBitmap(wk->infoWindow[1]), 0);
        WorldTrade_PokemonNamePrint(wk->infoWindow[1], wk->monsNameManager, ret, WT_TEXT_ALIGN_LEFT, 0,
                                    SEARCH_INFO_COLOR, &wk->print);
        personal = PML_PersonalLoad(ret, 0, HEAPID_WORLDTRADE);
        sexSelection = PML_PersonalGetParam(personal, PERSONAL_SEX_RATIO);
        PML_PersonalFree(personal);
        wk->dw->sexSelection = sexSelection;
        WorldTrade_SelectNameListBackup(&wk->selectListPosition,
                                        wk->dw->headwordListPosition + wk->dw->headwordPosition,
                                        wk->dw->nameListPosition, wk->dw->namePosition);
        if (WorldTrade_SexSelectionCheck(&wk->search, wk->dw->sexSelection)) {
            GFL_BitmapFill(BmpWindow_GetBitmap(wk->infoWindow[3]), 0);
            WorldTrade_SexPrint(wk->infoWindow[3], wk->messageManager, wk->search.gender, 1, 0, WT_TEXT_ALIGN_LEFT,
                                SEARCH_INFO_COLOR, &wk->print);
        }
        break;
    }
    return WT_SEQUENCE_MAIN;
}

static int Search_SubSequenceSexSelectMes(WorldTradeWork *wk) {
    Search_SubSequenceMessagePrint(wk, 10, 1, 0, 0xf0f);
    WorldTrade_SetNextSequence(wk, SEARCH_SEQUENCE_MES_WAIT, SEARCH_SEQUENCE_SEX_SELECT_LIST);
    return WT_SEQUENCE_MAIN;
}

static int Search_SubSequenceSexSelectList(WorldTradeWork *wk) {
    WorldTrade_Input_Start(wk->inputWork, INPUT_MODE_SEX);
    Search_BgBlendSet(9);
    wk->subprocessSequence = SEARCH_SEQUENCE_SEX_SELECT_WAIT;
    return WT_SEQUENCE_MAIN;
}

static int Search_SubSequenceSexSelectWait(WorldTradeWork *wk) {
    u32 ret = WorldTrade_Input_Main(wk->inputWork);
    BmpWin *win;

    switch (ret) {
    case BMPMENULIST_CANCEL:
        Search_BgBlendSet(0);
        BmpWindow_ClearFrame(wk->msgWin, 0);
        win = wk->msgWin;
        BmpWindow_FlushChar(win);
        BmpWindow_FlushMap(win);
        GFL_BGSystemLoadScript(BmpWindow_GetBGIndex(win));
        wk->subprocessSequence = SEARCH_SEQUENCE_START;
        break;
    case WT_INPUT_SEX_MALE:
    case WT_INPUT_SEX_FEMALE:
    case WT_INPUT_SEX_ANY:
        Search_BgBlendSet(0);
        wk->search.gender = ret + 1;
        wk->subprocessSequence = SEARCH_SEQUENCE_START;
        GFL_BitmapFill(BmpWindow_GetBitmap(wk->infoWindow[3]), 0);
        WorldTrade_SexPrint(wk->infoWindow[3], wk->messageManager, wk->search.gender, 1, 0, WT_TEXT_ALIGN_LEFT,
                            SEARCH_INFO_COLOR, &wk->print);
        break;
    }
    return WT_SEQUENCE_MAIN;
}

static int Search_SubSequenceLevelSelectMes(WorldTradeWork *wk) {
    Search_SubSequenceMessagePrint(wk, 11, 1, 0, 0xf0f);
    WorldTrade_SetNextSequence(wk, SEARCH_SEQUENCE_MES_WAIT, SEARCH_SEQUENCE_LEVEL_SELECT_LIST);
    return WT_SEQUENCE_MAIN;
}

static int Search_SubSequenceLevelSelectList(WorldTradeWork *wk) {
    wk->listpos = WT_LISTPOS_NONE;
    WorldTrade_Input_Start(wk->inputWork, INPUT_MODE_LEVEL);
    Search_BgBlendSet(9);
    wk->subprocessSequence = SEARCH_SEQUENCE_LEVEL_SELECT_WAIT;
    return WT_SEQUENCE_MAIN;
}

static int Search_SubSequenceLevelSelectWait(WorldTradeWork *wk) {
    u32 ret = WorldTrade_Input_Main(wk->inputWork);

    switch (ret) {
    case SEARCH_LEVEL_SELECT_NUMBER:
    case BMPMENULIST_CANCEL:
        Search_BgBlendSet(0);
        wk->subprocessSequence = SEARCH_SEQUENCE_START;
        break;
    case BMPMENULIST_NULL:
        break;
    default:
        Search_BgBlendSet(0);
        WorldTrade_LevelMinMaxSet(&wk->search, ret, LEVEL_PRINT_TABLE_SEARCH);
        wk->subprocessSequence = SEARCH_SEQUENCE_START;
        GFL_BitmapFill(BmpWindow_GetBitmap(wk->infoWindow[5]), 0);
        WorldTrade_WantLevelPrint(wk->infoWindow[5], wk->messageManager, ret, WT_TEXT_ALIGN_LEFT, 0, SEARCH_INFO_COLOR,
                                  LEVEL_PRINT_TABLE_SEARCH, &wk->print);
        break;
    }
    return WT_SEQUENCE_MAIN;
}

static int Search_SubSequenceCountrySelectMes(WorldTradeWork *wk) {
    Search_SubSequenceMessagePrint(wk, 0xbe, 1, 0, 0xf0f);
    WorldTrade_SetNextSequence(wk, SEARCH_SEQUENCE_MES_WAIT, SEARCH_SEQUENCE_COUNTRY_SELECT_LIST);
    return WT_SEQUENCE_MAIN;
}

static int Search_SubSequenceCountrySelectList(WorldTradeWork *wk) {
    wk->listpos = WT_LISTPOS_NONE;
    WorldTrade_Input_Start(wk->inputWork, INPUT_MODE_NATION);
    Search_BgBlendSet(9);
    wk->subprocessSequence = SEARCH_SEQUENCE_COUNTRY_SELECT_WAIT;
    return WT_SEQUENCE_MAIN;
}

static int Search_SubSequenceCountrySelectWait(WorldTradeWork *wk) {
    u32 ret = WorldTrade_Input_Main(wk->inputWork);
    BmpWin *win;

    if (ret != BMPMENULIST_NULL) {
        if (ret == BMPMENULIST_CANCEL || ret == WorldTrade_CountryListNumber + 1) {
            Search_BgBlendSet(0);
            BmpWindow_ClearFrame(wk->msgWin, 0);
            win = wk->msgWin;
            BmpWindow_FlushChar(win);
            BmpWindow_FlushMap(win);
            GFL_BGSystemLoadScript(BmpWindow_GetBGIndex(win));
            wk->subprocessSequence = SEARCH_SEQUENCE_START;
        } else {
            Search_BgBlendSet(0);
            WorldTrade_CountryCodeSet(wk, ret);
            wk->subprocessSequence = SEARCH_SEQUENCE_START;
            GFL_BitmapFill(BmpWindow_GetBitmap(wk->countryWindow[1]), 0);
            WorldTrade_CountryPrint(wk->countryWindow[1], wk->countryNameManager, wk->messageManager, wk->countryCode,
                                    WT_TEXT_ALIGN_LEFT, 0, SEARCH_INFO_COLOR, &wk->print);
        }
    }
    return WT_SEQUENCE_MAIN;
}

static int Search_SubSequenceYesNumber(WorldTradeWork *wk) {
    WorldTrade_TouchWindowYesNoMake(wk, 20, 0x120, 3, TRUE);
    wk->subprocessSequence = SEARCH_SEQUENCE_YESNO_SELECT;
    return WT_SEQUENCE_MAIN;
}

static int Search_SubSequenceYesNoSelect(WorldTradeWork *wk) {
    u32 ret = WorldTrade_TouchSwMain(wk);

    if (ret == WT_YESNO_YES) {
        WorldTrade_TouchWindowYesNoDel(wk);
        wk->subprocessSequence = SEARCH_SEQUENCE_END;
        WorldTrade_SubProcessChange(wk, WORLDTRADE_TITLE, 0);
        if (wk->searchResult > 0) {
            WorldTrade_SubLcdMatchObjHide(wk);
        }
        wk->searchResult = 0;
    } else if (ret == WT_YESNO_NUMBER) {
        WorldTrade_TouchWindowYesNoDel(wk);
        wk->subprocessSequence = SEARCH_SEQUENCE_START;
    }
    return WT_SEQUENCE_MAIN;
}

static int Search_SubSequenceToMain(WorldTradeWork *wk) {
    wk->subprocessSequence = SEARCH_SEQUENCE_MAIN;
    return WT_SEQUENCE_MAIN;
}

static int Search_SubSequenceSearchErrorMessage(WorldTradeWork *wk) {
    Search_SubSequenceMessagePrint(wk, 0x9e, 1, 0, 0xf0f);
    WorldTrade_SetNextSequence(wk, SEARCH_SEQUENCE_MES_WAIT, SEARCH_SEQUENCE_MAIN);
    return WT_SEQUENCE_MAIN;
}

static int Search_SubSequenceMessageWait(WorldTradeWork *wk) {
    if (!WorldTrade_PrintIsBusy(&wk->print)) {
        wk->subprocessSequence = wk->subprocessNextSequence;
    }
    return WT_SEQUENCE_MAIN;
}

static int Search_SubSequenceMessageWaitKey(WorldTradeWork *wk) {
    if (!WorldTrade_PrintIsBusy(&wk->print)) {
        if (GCTX_HIDGetPressedKeys() || GFL_HIDIsTouchPressed()) {
            wk->subprocessSequence = wk->subprocessNextSequence;
        }
    }
    return WT_SEQUENCE_MAIN;
}

static int Search_SubSequenceMessageWaitFrames(WorldTradeWork *wk) {
    if (!WorldTrade_PrintIsBusy(&wk->print)) {
        if (++wk->wait > 45) {
            wk->wait = 0;
            wk->subprocessSequence = wk->subprocessNextSequence;
        }
    }
    return WT_SEQUENCE_MAIN;
}

static int Search_SubSequenceExchangeScreen1(WorldTradeWork *wk) {
    wk->drawOffset++;
    if (GFL_WipeIsFinished()) {
        GX_SetDispSelect(GX_DISP_SELECT_MAIN_SUB);
        wk->drawOffset = -16;
        if (wk->subLcdTouchOK) {
            wk->subprocessSequence = SEARCH_SEQUENCE_END;
            WorldTrade_SubProcessChange(wk, WORLDTRADE_PARTNER, WT_MODE_PARTNER_FROM_SEARCH);
            wk->touchTrainerPosition = 0;
        }
        CellActor_SetVisible(wk->promptDsActor, FALSE);
    }
    return WT_SEQUENCE_MAIN;
}

static int Search_SubSequenceReturnScreen2(WorldTradeWork *wk) {
    wk->drawOffset--;
    if (GFL_WipeIsFinished()) {
        wk->drawOffset = 0;
        wk->subprocessSequence = SEARCH_SEQUENCE_MAIN;
    }
    return WT_SEQUENCE_MAIN;
}

static int Search_SubSequenceExchangeMain(WorldTradeWork *wk) {
    int touch;

    if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_A) {
        GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, 0, 16, 1, HEAPID_WORLDTRADE);
    } else {
        touch = WorldTrade_SubLcdObjHitCheck(wk->searchResult);
        if (wk->subLcdTouchOK && touch >= 0) {
            CellActor_SetSequence(wk->subActor[touch + 1], touch * 4 + 16);
            wk->subprocessSequence = SEARCH_SEQUENCE_END;
            WorldTrade_SubProcessChange(wk, WORLDTRADE_PARTNER, 0);
            wk->touchTrainerPosition = touch;
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        }
    }
    return WT_SEQUENCE_MAIN;
}

static int Search_SubSequenceCursorDecideWait(WorldTradeWork *wk) {
    if (!CellActor_IsAnimActive(wk->cursorActor)) {
        CellActor_SetSequence(wk->cursorActor, sSearchCursorPosition[Search_CursorPositionGet(wk)][2]);
        if (GCTX_HIDIsUsingTouch() == TRUE) {
            CellActor_SetVisible(wk->cursorActor, FALSE);
        } else {
            CellActor_SetVisible(wk->cursorActor, TRUE);
        }
        Search_DecideFunction(wk, Search_CursorPositionGet(wk));
    }
    return WT_SEQUENCE_MAIN;
}

static int Search_SubSequenceCursorQuitWait(WorldTradeWork *wk) {
    if (!CellActor_IsAnimActive(wk->cursorActor)) {
        CellActor_SetSequence(wk->cursorActor, sSearchCursorPosition[Search_CursorPositionGet(wk)][2]);
        if (GCTX_HIDIsUsingTouch() == TRUE) {
            CellActor_SetVisible(wk->cursorActor, FALSE);
        } else {
            CellActor_SetVisible(wk->cursorActor, TRUE);
        }
        Search_SubSequenceMessagePrint(wk, 0xf, 1, 0, 0xf0f);
        WorldTrade_SetNextSequence(wk, SEARCH_SEQUENCE_MES_WAIT, SEARCH_SEQUENCE_YESNO);
    }
    return WT_SEQUENCE_MAIN;
}

static int Search_SubSequenceCursorViewWait(WorldTradeWork *wk) {
    if (!CellActor_IsAnimActive(wk->cursorActor)) {
        CellActor_SetSequence(wk->cursorActor, sSearchCursorPosition[Search_CursorPositionGet(wk)][2]);
        if (GCTX_HIDIsUsingTouch() == TRUE) {
            CellActor_SetVisible(wk->cursorActor, FALSE);
        } else {
            CellActor_SetVisible(wk->cursorActor, TRUE);
        }
        wk->subprocessSequence = SEARCH_SEQUENCE_MAIN;
    }
    return WT_SEQUENCE_MAIN;
}

static void Search_SubSequenceMessagePrint(WorldTradeWork *wk, int messageNumber, int wait, int flag, u16 dat) {
    BmpWin *win;

    GFL_MessageDataLoadStringBuffer(wk->messageManager, messageNumber, wk->talkString);
    GFL_BitmapFill(BmpWindow_GetBitmap(wk->msgWin), 15);
    BmpWindow_DrawFrame(wk->msgWin, 0, 1, 14);
    WorldTrade_Print(wk->msgWin, 0, wk->talkString, 0, 0, &wk->print);
    win = wk->msgWin;
    BmpWindow_FlushChar(win);
    BmpWindow_FlushMap(win);
    GFL_BGSystemLoadScript(BmpWindow_GetBGIndex(win));
}

static void Search_WantLabelPrint(BmpWin **win, BmpWin **countryWindow, MsgData *messageManager,
                                  WorldTradePrint *print) {
    StrBuf *str;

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
static void Search_FriendViewButtonPrint(BmpWin *win, MsgData *messageManager, int flag, WorldTradePrint *print) {
    StrBuf *str;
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

static void Search_SlideScreenVFunction(WorldTradeWork *wk) {
    GFL_BGSystemMoveBG(0, BG_MOVE_SET_Y, wk->drawOffset);
    GFL_BGSystemMoveBG(1, BG_MOVE_SET_Y, wk->drawOffset);
    GFL_BGSystemMoveBG(2, BG_MOVE_SET_Y, wk->drawOffset);
    GFL_BGSystemMoveBG(3, BG_MOVE_SET_Y, wk->drawOffset);
    GFL_BGSystemMoveBG(4, BG_MOVE_SET_Y, -wk->drawOffset);
    GFL_BGSystemMoveBG(5, BG_MOVE_SET_Y, -wk->drawOffset);
    GFL_BGSystemMoveBG(6, BG_MOVE_SET_Y, -wk->drawOffset);
    GFL_BGSystemMoveBG(7, BG_MOVE_SET_Y, -wk->drawOffset);
}

// Darkens the main screen behind the input
static void Search_BgBlendSet(int rate) {
    if (rate) {
        G2x_SetBlendBrightness_(REG_BLDCNT_ADDR, GX_BLEND_PLANEMASK_BG1 | GX_BLEND_PLANEMASK_BG3, rate);
    } else {
        G2_BlendNone();
    }
}
