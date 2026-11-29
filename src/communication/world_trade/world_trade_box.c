// The ROM names this file worldtrade_box.c.
#include "types.h"
#include "communication/world_trade/world_trade_local.h"
#include "constants/arc.h"
#include "constants/pokemon.h"
#include "constants/species.h"
#include "dpw/dpw_tr.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_graphics.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_key.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/input/input_ui.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/gx.h"
#include "nitro/hw.h"
#include "nitro/os.h"
#include "nnsys/g2d.h"
#include "pml/pml_item.h"
#include "pml/pml_pokemon_party.h"
#include "system/save_data/save_data_box.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_bmp_menu_list.h"
#include "system/ui/ui_bmp_window_frame.h"
#include "system/ui/ui_wipe.h"
#include "system/ui/ui_word_set.h"

// Box_PokemonCheck results; an egg includes a bad egg.
enum {
    BOX_POKEMON_EMPTY = 0,
    BOX_POKEMON_NON_EGG = 1,
    BOX_POKEMON_EGG = 2,
};

// Touch rectangles after the thirty Pokemon and the Quit button.
enum {
    BOX_TOUCH_NEXT_PAGE = 31,
    BOX_TOUCH_PREVIOUS_PAGE = 32,
};

// Keyboard cursor actions in the box-name row.
enum {
    BOX_CURSOR_PREVIOUS_PAGE = 99,
    BOX_CURSOR_NEXT_PAGE = 101,
};

// Deposit menu choices, returned as the selected row plus one.
enum {
    BOX_DEPOSIT_SUMMARY = 1,
    BOX_DEPOSIT_PROCEED = 2,
    BOX_DEPOSIT_CANCEL = 3,
};

// Exchange menu choices, returned as the selected row plus one.
enum {
    BOX_EXCHANGE_SUMMARY = 1,
    BOX_EXCHANGE_PROCEED = 2,
    BOX_EXCHANGE_CANCEL = 3,
};

// The Global Trade Station's box screen, where the player picks a Pokémon of the party or the boxes to deposit or to
// offer in a trade. The names are ours, guessed

// The cursor's positions past the page's 30 Pokémon
#define BOX_CURSOR_END_POSITION 30
#define BOX_CURSOR_TRAY_POSITION 31

// A search's gender that takes either
#define SEARCH_GENDER_ANY 3

enum {
    BOX_SEQUENCE_START,
    BOX_SEQUENCE_MAIN,
    BOX_SEQUENCE_END,
    BOX_SEQUENCE_MESSAGE_WAIT,
    BOX_SEQUENCE_MESSAGE_CLEAR_WAIT,
    BOX_SEQUENCE_YESNO,
    BOX_SEQUENCE_YESNO_SELECT,
    BOX_SEQUENCE_SELECT_LIST,
    BOX_SEQUENCE_SELECT_WAIT,
    BOX_SEQUENCE_EXCHANGE_SELECT_LIST,
    BOX_SEQUENCE_EXCHANGE_SELECT_WAIT,
    BOX_SEQUENCE_CBALL_YESNO_MESSAGE,
    BOX_SEQUENCE_CBALL_YESNO,
    BOX_SEQUENCE_CBALL_YESNO_SELECT,
    BOX_SEQUENCE_CBALL_DEPOSIT_YESNO_MESSAGE,
    BOX_SEQUENCE_CBALL_DEPOSIT_YESNO,
    BOX_SEQUENCE_CBALL_DEPOSIT_YESNO_SELECT,
    BOX_SEQUENCE_CANCEL_WAIT,
};

typedef struct {
    u16 x;
    u16 y;
} BoxPosition;

static void Box_BgInit(void);
static void Box_BgExit(void);
static void Box_BgGraphicSet(WorldTradeWork *wk);
static void Box_SetCellActor(WorldTradeWork *wk);
static void Box_DelCellActor(WorldTradeWork *wk);
static void Box_BmpWindowInit(WorldTradeWork *wk);
static void Box_BmpWindowDelete(WorldTradeWork *wk);
static void Box_InitWork(WorldTradeWork *wk);
static void Box_FreeWork(WorldTradeWork *wk);
static int Box_SubSequenceStart(WorldTradeWork *wk);
static void Box_DepositDecideFunction(WorldTradeWork *wk);
static void Box_ExchangeDecideFunction(WorldTradeWork *wk);
static int Box_TouchFunction(WorldTradeWork *wk);
static void Box_CancelFunction(WorldTradeWork *wk, int mode);
static int Box_SubSequenceMain(WorldTradeWork *wk);
static void Box_CursorControl(WorldTradeWork *wk);
static void Box_CursorPositionPrioritySet(CellActor *cursor, int pos);
static int Box_RoundWork(int num, int max, int move);
static int Box_SubSequenceSelectList(WorldTradeWork *wk);
static int Box_SubSequenceSelectWait(WorldTradeWork *wk);
static int Box_SubSequenceExchangeSelectList(WorldTradeWork *wk);
static int Box_SubSequenceExchangeSelectWait(WorldTradeWork *wk);
static int Box_SubSequenceEnd(WorldTradeWork *wk);
static int Box_SubSequenceYesNumber(WorldTradeWork *wk);
static int Box_SubSequenceYesNoSelect(WorldTradeWork *wk);
static int Box_SubSequenceCBallYesNoMessage(WorldTradeWork *wk);
static int Box_SubSequenceCBallYesNumber(WorldTradeWork *wk);
static int Box_SubSequenceCBallYesNoSelect(WorldTradeWork *wk);
static int Box_ExchangeCheck(WorldTradeWork *wk);
static int Box_SubSequenceCBallDepositYesNoMessage(WorldTradeWork *wk);
static int Box_SubSequenceCBallDepositYesNumber(WorldTradeWork *wk);
static int Box_SubSequenceCBallDepositYesNoSelect(WorldTradeWork *wk);
static int Box_SubSequenceCancelWait(WorldTradeWork *wk);
static int Box_SubSequenceMessageWait(WorldTradeWork *wk);
static int Box_SubSequenceMessageClearWait(WorldTradeWork *wk);
static void Box_SubSequenceMessagePrint(WorldTradeWork *wk, int messageNumber, int wait, int flag, u16 dat,
                                        int winFlag);
static void *Box_CharDataGetbyHandle(ArcTool *handle, u32 dataIdx, NNSG2dCharacterData **charData, u32 heapId);
static void Box_TransPokemonIconCharacterPalette(int species, int form, int sex, int egg, int no, CellActor *icon,
                                                 ArcTool *handle, WorldTradePokemonBuf *pbuf);
static void Box_PokemonLevelSet(BoxPkm *pkm, Dpw_Tr_PokemonDataSimple *dat);
static void Box_PokemonIconDraw(WorldTradeWork *wk);
static void Box_PokemonIconSet(BoxPkm *pkm, CellActor *icon, CellActor *itemActor, u16 *no, int pos, ArcTool *handle,
                               Dpw_Tr_PokemonDataSimple *dat, WorldTradePokemonBuf *pbuf);
static void Box_NowBoxPageInfoGet(WorldTradeWork *wk, int now);
static BOOL Box_CheckPocket(PokeParty *party, BoxSaveAccessor *box, int tray, int pos);
static u32 Box_PokemonRibbonCheck(BoxPkm *pkm);
static BOOL Box_PokemonNewItemCheck(BoxPkm *pkm);
static int Box_PokemonCheck(PokeParty *party, BoxSaveAccessor *box, int tray, int pos);
static BOOL Box_CompareSearchData(Dpw_Tr_PokemonDataSimple *poke, Dpw_Tr_PokemonSearchData *search);
static BOOL Box_WantPokemonCheck(BoxPkm *pkm, Dpw_Tr_PokemonSearchData *want);
static void Box_MakeExchangePokemonData(Dpw_Tr_Data *dtd, WorldTradeWork *wk);
static void Box_PokemonIconPaletteSet(Dpw_Tr_PokemonDataSimple *box, CellActor **icons, Dpw_Tr_PokemonSearchData *want,
                                      WorldTradePokemonBuf *pbuf);
static void Box_BoxCountCheck(WorldTradeWork *wk);

static int (*sBoxSubSequenceTable[])(WorldTradeWork *wk) = {
    Box_SubSequenceStart,
    Box_SubSequenceMain,
    Box_SubSequenceEnd,
    Box_SubSequenceMessageWait,
    Box_SubSequenceMessageClearWait,
    Box_SubSequenceYesNumber,
    Box_SubSequenceYesNoSelect,
    Box_SubSequenceSelectList,
    Box_SubSequenceSelectWait,
    Box_SubSequenceExchangeSelectList,
    Box_SubSequenceExchangeSelectWait,
    Box_SubSequenceCBallYesNoMessage,
    Box_SubSequenceCBallYesNumber,
    Box_SubSequenceCBallYesNoSelect,
    Box_SubSequenceCBallDepositYesNoMessage,
    Box_SubSequenceCBallDepositYesNumber,
    Box_SubSequenceCBallDepositYesNoSelect,
    Box_SubSequenceCancelWait,
};

// Where the cursor and the Pokémon icons sit, for each position of the cursor
static const BoxPosition sCursorPosition[] = {
    { 19, 36 },  { 45, 36 },  { 71, 36 },  { 97, 36 },  { 123, 36 },  { 149, 36 },  { 19, 59 },   { 45, 59 },
    { 71, 59 },  { 97, 59 },  { 123, 59 }, { 149, 59 }, { 19, 82 },   { 45, 82 },   { 71, 82 },   { 97, 82 },
    { 123, 82 }, { 149, 82 }, { 19, 105 }, { 45, 105 }, { 71, 105 },  { 97, 105 },  { 123, 105 }, { 149, 105 },
    { 19, 128 }, { 45, 128 }, { 71, 128 }, { 97, 128 }, { 123, 128 }, { 149, 128 }, { 224, 135 }, { 82, 16 },
};

int WorldTrade_Box_Init(WorldTradeWork *wk, int seq) {
    Box_InitWork(wk);
    GX_SetDispSelect(GX_DISP_SELECT_SUB_MAIN);
    Box_BgInit();
    WorldTrade_SubLcdBgInit(wk, 0, 0);
    Box_BgGraphicSet(wk);
    Box_BmpWindowInit(wk);
    Box_SetCellActor(wk);
    WorldTrade_SetPartnerExchangePosition(wk);

    if (GXS_GetMasterBrightness() == 0) {
        GFL_WipeSet(WIPE_MODE_MAIN, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, 0, 6, 1, HEAPID_WORLDTRADE);
    } else {
        GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, 0, 6, 1, HEAPID_WORLDTRADE);
    }

    Box_NowBoxPageInfoGet(wk, wk->boxTrayNumber);
    WorldTrade_WifiIconAdd(wk);
    wk->subprocessSequence = BOX_SEQUENCE_START;
    wk->subLcdBgKeep = 0;
    return WT_SEQUENCE_FADEIN;
}

int WorldTrade_Box_Main(WorldTradeWork *wk, int seq) {
    return sBoxSubSequenceTable[wk->subprocessSequence](wk);
}

int WorldTrade_Box_End(WorldTradeWork *wk, int seq) {
    if (GXS_GetMasterBrightness() != 0) {
        WorldTrade_SetPartnerExchangePositionIsReturns(wk);
    }
    Box_DelCellActor(wk);
    Box_FreeWork(wk);
    Box_BmpWindowDelete(wk);
    Box_BgExit();
    WorldTrade_SubLcdBgExit(wk);
    CellActor_SetVisible(wk->promptDsActor, FALSE);
    WorldTrade_SubProcessUpdate(wk);
    return WT_SEQUENCE_INIT;
}

static void Box_BgInit(void) {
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
            GX_BG_SCRBASE(0xf800),
            GX_BG_CHARBASE(0x00000),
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
            GX_BG_SCRBASE(0xf000),
            GX_BG_CHARBASE(0x08000),
            0x8000,
            GX_BG_EXTPLTT_01,
            1,
            GX_BG_AREAOVER_XLU,
            FALSE,
        };
        GFL_BGSystemCreateBG(1, &setup, BGMODE_TEXT);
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
            GX_BG_SCRBASE(0xe800),
            GX_BG_CHARBASE(0x08000),
            0x8000,
            GX_BG_EXTPLTT_01,
            2,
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
            GX_BG_SCRBASE(0xe000),
            GX_BG_CHARBASE(0x00000),
            0x8000,
            GX_BG_EXTPLTT_01,
            0,
            GX_BG_AREAOVER_XLU,
            FALSE,
        };
        GFL_BGSystemCreateBG(3, &setup, BGMODE_TEXT);
        GFL_BGSystemClearScript(3);
        GFL_BGSystemSetBGEnabled(3, TRUE);
    }
    GFL_BGSystemClearCharCore(0, 32, 0, HEAPID_WORLDTRADE);
    GFL_BGSystemClearCharCore(3, 32, 0, HEAPID_WORLDTRADE);
}

static void Box_BgExit(void) {
    GFL_BGSystemReleaseBG(2);
    GFL_BGSystemReleaseBG(1);
    GFL_BGSystemReleaseBG(0);
    GFL_BGSystemReleaseBG(3);
}

static void Box_BgGraphicSet(WorldTradeWork *wk) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_WORLDTRADE, HEAPID_WORLDTRADE);

    GFL_G2DIOLoadArcNCLRDefault(arc, 1, 0, 0, 0x60, HEAPID_WORLDTRADE);
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, 0, 0x1a0, 0x20, HEAPID_WORLDTRADE);
    LoadSystemMessageBox(0, 1, 14, 0, HEAPID_WORLDTRADE);
    LoadSystemMessageBox(0, 31, 11, 0, HEAPID_WORLDTRADE);
    GFL_BGSystemLoadArcNCGRStatic(arc, 10, 1, 0, 0xa00, TRUE, HEAPID_WORLDTRADE);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 21, 1, 0, 0x600, TRUE, HEAPID_WORLDTRADE);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 31, 2, 0, 0x600, TRUE, HEAPID_WORLDTRADE);
    GFL_ArcToolFree(arc);

    WorldTrade_SubLcdBgGraphicSet(wk);
    WorldTrade_SubLcdWindowGraphicSet(wk);
}

// The arrows by the box name
static const BoxPosition sBoxArrowPosition[] = {
    { 154, 12 },
    { 14, 12 },
};

static void Box_SetCellActor(WorldTradeWork *wk) {
    CellActorSetup setup;
    int i;

    MI_CpuFill8(&setup, 0, sizeof(CellActorSetup));
    setup.x = sCursorPosition[wk->boxCursorPosition].x;
    setup.y = sCursorPosition[wk->boxCursorPosition].y;
    wk->cursorActor = CellActor_Create(
        wk->cellActorUnit, wk->cellActorResource[WT_CELL_ACTOR_RESOURCE_MAIN][WT_CELL_ACTOR_RESOURCE_CHAR],
        wk->cellActorResource[WT_CELL_ACTOR_RESOURCE_MAIN][WT_CELL_ACTOR_RESOURCE_PLTT],
        wk->cellActorResource[WT_CELL_ACTOR_RESOURCE_MAIN][WT_CELL_ACTOR_RESOURCE_CELL], &setup, 0, HEAPID_WORLDTRADE);
    CellActor_SetAutoAnim(wk->cursorActor, TRUE);
    CellActor_SetSequence(wk->cursorActor, 4);
    if (GCTX_HIDIsUsingTouch() == TRUE) {
        CellActor_SetVisible(wk->cursorActor, FALSE);
    } else {
        CellActor_SetVisible(wk->cursorActor, TRUE);
    }
    if (wk->boxCursorPosition == BOX_CURSOR_TRAY_POSITION ||
        (wk->boxCursorPosition >= 0 && wk->boxCursorPosition <= 5)) {
        CellActor_SetBgPriority(wk->cursorActor, 0);
    } else {
        CellActor_SetBgPriority(wk->cursorActor, 1);
    }

    for (i = 0; i < BOX_POKEMON_NUMBER; i++) {
        setup.x = sCursorPosition[i].x;
        setup.y = sCursorPosition[i].y;
        setup.priority = 30 - i % 6;
        wk->pokemonIconActor[i] = CellActor_Create(
            wk->cellActorUnit, wk->cellActorResource[WT_CELL_ACTOR_RESOURCE_MAIN][WT_CELL_ACTOR_RESOURCE_CHAR],
            wk->cellActorResource[WT_CELL_ACTOR_RESOURCE_MAIN][WT_CELL_ACTOR_RESOURCE_PLTT],
            wk->cellActorResource[WT_CELL_ACTOR_RESOURCE_MAIN][WT_CELL_ACTOR_RESOURCE_CELL], &setup, 0,
            HEAPID_WORLDTRADE);
        CellActor_SetSequence(wk->pokemonIconActor[i], i + 6);
        CellActor_SetBgPriority(wk->pokemonIconActor[i], 1);
    }
    for (i = 0; i < BOX_POKEMON_NUMBER; i++) {
        setup.x = sCursorPosition[i].x;
        setup.y = sCursorPosition[i].y + 6;
        setup.priority = 10;
        wk->itemIconActor[i] = CellActor_Create(
            wk->cellActorUnit, wk->cellActorResource[WT_CELL_ACTOR_RESOURCE_MAIN][WT_CELL_ACTOR_RESOURCE_CHAR],
            wk->cellActorResource[WT_CELL_ACTOR_RESOURCE_MAIN][WT_CELL_ACTOR_RESOURCE_PLTT],
            wk->cellActorResource[WT_CELL_ACTOR_RESOURCE_MAIN][WT_CELL_ACTOR_RESOURCE_CELL], &setup, 0,
            HEAPID_WORLDTRADE);
        CellActor_SetSequence(wk->itemIconActor[i], 40);
        CellActor_SetBgPriority(wk->itemIconActor[i], 1);
    }
    for (i = 0; i < 6; i++) {
        setup.x = sCursorPosition[i].x + 8;
        setup.y = sCursorPosition[i].y + 6;
        setup.priority = 10;
        wk->cballActor[i] = CellActor_Create(
            wk->cellActorUnit, wk->cellActorResource[WT_CELL_ACTOR_RESOURCE_MAIN][WT_CELL_ACTOR_RESOURCE_CHAR],
            wk->cellActorResource[WT_CELL_ACTOR_RESOURCE_MAIN][WT_CELL_ACTOR_RESOURCE_PLTT],
            wk->cellActorResource[WT_CELL_ACTOR_RESOURCE_MAIN][WT_CELL_ACTOR_RESOURCE_CELL], &setup, 0,
            HEAPID_WORLDTRADE);
        CellActor_SetSequence(wk->cballActor[i], 42);
        CellActor_SetBgPriority(wk->cballActor[i], 1);
    }
    for (i = 0; i < 2; i++) {
        setup.x = sBoxArrowPosition[i].x;
        setup.y = sBoxArrowPosition[i].y;
        wk->boxArrowActor[i] = CellActor_Create(
            wk->cellActorUnit, wk->cellActorResource[WT_CELL_ACTOR_RESOURCE_MAIN][WT_CELL_ACTOR_RESOURCE_CHAR],
            wk->cellActorResource[WT_CELL_ACTOR_RESOURCE_MAIN][WT_CELL_ACTOR_RESOURCE_PLTT],
            wk->cellActorResource[WT_CELL_ACTOR_RESOURCE_MAIN][WT_CELL_ACTOR_RESOURCE_CELL], &setup, 0,
            HEAPID_WORLDTRADE);
        CellActor_SetSequence(wk->boxArrowActor[i], i + 38);
        CellActor_SetBgPriority(wk->boxArrowActor[i], 1);
    }

    setup.x = 239;
    setup.y = 136;
    setup.priority = 100;
    setup.bgPriority = 1;
    wk->fingerActor = CellActor_Create(
        wk->cellActorUnit, wk->cellActorResource[WT_CELL_ACTOR_RESOURCE_MAIN2][WT_CELL_ACTOR_RESOURCE_CHAR],
        wk->cellActorResource[WT_CELL_ACTOR_RESOURCE_MAIN][WT_CELL_ACTOR_RESOURCE_PLTT],
        wk->cellActorResource[WT_CELL_ACTOR_RESOURCE_MAIN2][WT_CELL_ACTOR_RESOURCE_CELL], &setup, 0, HEAPID_WORLDTRADE);
    CellActor_SetSequence(wk->fingerActor, 12);
    CellActor_SetAutoAnim(wk->fingerActor, TRUE);
    CellActor_StopAnim(wk->fingerActor);
    CellActor_SetVisible(wk->fingerActor, FALSE);

    CellActor_SetVisible(wk->promptDsActor, TRUE);
    WorldTrade_ActorPosition(wk->promptDsActor, 55, 168);
}

static void Box_DelCellActor(WorldTradeWork *wk) {
    int i;

    CellActor_Delete(wk->fingerActor);
    for (i = 0; i < 2; i++) {
        CellActor_Delete(wk->boxArrowActor[i]);
    }
    CellActor_Delete(wk->cursorActor);
    for (i = 0; i < BOX_POKEMON_NUMBER; i++) {
        CellActor_Delete(wk->pokemonIconActor[i]);
        CellActor_Delete(wk->itemIconActor[i]);
    }
    for (i = 0; i < 6; i++) {
        CellActor_Delete(wk->cballActor[i]);
    }
}

static void Box_BmpWindowInit(WorldTradeWork *wk) {
    BmpWin *win;

    wk->subWindow = BmpWindow_CreateDynamic(3, 4, 0, 13, 3, 13, TRUE);
    GFL_BitmapFill(BmpWindow_GetBitmap(wk->subWindow), 0);
    win = wk->subWindow;
    BmpWindow_FlushChar(win);
    BmpWindow_FlushMap(win);
    GFL_BGSystemLoadScript(BmpWindow_GetBGIndex(win));

    wk->msgWin = BmpWindow_CreateDynamic(0, 2, 21, 27, 2, 13, TRUE);
    GFL_BitmapFill(BmpWindow_GetBitmap(wk->msgWin), 0);
    win = wk->msgWin;
    BmpWindow_FlushChar(win);
    BmpWindow_FlushMap(win);
    GFL_BGSystemLoadScript(BmpWindow_GetBGIndex(win));

    wk->talkWindow = BmpWindow_CreateDynamic(0, 2, 19, 27, 4, 13, TRUE);
    GFL_BitmapFill(BmpWindow_GetBitmap(wk->talkWindow), 0);
    // BUG: Shows the message window again instead of the talk window
#ifdef BUGFIX
    win = wk->talkWindow;
#else
    win = wk->msgWin;
#endif
    BmpWindow_FlushChar(win);
    BmpWindow_FlushMap(win);
    GFL_BGSystemLoadScript(BmpWindow_GetBGIndex(win));

    wk->menuWin[1] = BmpWindow_CreateDynamic(1, 24, 16, 6, 2, 0, TRUE);
    GFL_BitmapFill(BmpWindow_GetBitmap(wk->menuWin[1]), 4);
    win = wk->menuWin[1];
    BmpWindow_FlushChar(win);
    BmpWindow_FlushMap(win);
    GFL_BGSystemLoadScript(BmpWindow_GetBGIndex(win));
    WorldTrade_SystemPrint(wk->menuWin[1], wk->endString, 0, 1, WT_TEXT_ALIGN_CENTER, 0x3dc4, &wk->print);

    if (wk->subProcessMode == WT_MODE_DEPOSIT_SELECT) {
        WorldTrade_SubLcdExplainPut(wk, 3);
    } else {
        WorldTrade_SubLcdExplainPut(wk, 1);
    }
}

static void Box_BmpWindowDelete(WorldTradeWork *wk) {
    WorldTrade_PrintClear(&wk->print);
    BmpWindow_Free(wk->explainWindow);
    BmpWindow_Free(wk->talkWindow);
    BmpWindow_Free(wk->menuWin[1]);
    BmpWindow_Free(wk->msgWin);
    BmpWindow_Free(wk->subWindow);
}

static void Box_InitWork(WorldTradeWork *wk) {
    Box_BoxCountCheck(wk);
    wk->boxTrayNameString = GFL_StringBufCreate(18, HEAPID_WORLDTRADE);
    wk->talkString = GFL_StringBufCreate(180, HEAPID_WORLDTRADE);
    wk->endString = GFL_MessageDataLoadStringBufferNew(wk->messageManager, 0x73);
    if (wk->boxCursorPosition == BOX_CURSOR_END_POSITION) {
        wk->boxCursorPosition = 0;
    }
    wk->boxWork = GFL_HeapAllocate(HEAPID_WORLDTRADE, sizeof(Dpw_Tr_PokemonDataSimple) * BOX_POKEMON_NUMBER, FALSE,
                                   "worldtrade_box.c", 836);
}

static void Box_FreeWork(WorldTradeWork *wk) {
    GFL_HeapFree(wk->boxWork);
    GFL_StringBufFree(wk->boxTrayNameString);
    GFL_StringBufFree(wk->talkString);
    GFL_StringBufFree(wk->endString);
}

static int Box_SubSequenceStart(WorldTradeWork *wk) {
    int messageNumber;

    if (GFL_WipeIsFinished()) {
        if (wk->subProcessMode == WT_MODE_DEPOSIT_SELECT) {
            messageNumber = 0x15;
        } else if (wk->subProcessMode == WT_MODE_EXCHANGE_SELECT) {
            messageNumber = 0x11;
        }
        Box_SubSequenceMessagePrint(wk, messageNumber, 1, 0, 0xf0f, 0);
        WorldTrade_SetNextSequence(wk, BOX_SEQUENCE_MESSAGE_WAIT, BOX_SEQUENCE_MAIN);
        if (GCTX_HIDIsUsingTouch() == TRUE) {
            CellActor_SetVisible(wk->cursorActor, FALSE);
        } else {
            CellActor_SetVisible(wk->cursorActor, TRUE);
        }
    }
    return WT_SEQUENCE_MAIN;
}

static void Box_DepositDecideFunction(WorldTradeWork *wk) {
    if (wk->boxCursorPosition == BOX_CURSOR_END_POSITION) {
        CellActor_SetVisible(wk->fingerActor, TRUE);
        CellActor_RestartAnim(wk->fingerActor);
        wk->subprocessSequence = BOX_SEQUENCE_CANCEL_WAIT;
        GFL_SoundSEPlay(0x551);
    } else if (wk->boxCursorPosition != BOX_CURSOR_TRAY_POSITION) {
        switch (Box_PokemonCheck(wk->param->myparty, wk->param->mybox, wk->boxTrayNumber, wk->boxCursorPosition)) {
        case BOX_POKEMON_NON_EGG:
            GFL_SoundSEPlay(0x54c);
            if (Box_CheckPocket(wk->param->myparty, wk->param->mybox, wk->boxTrayNumber, wk->boxCursorPosition)) {
                WorldTrade_SetBoxPkmNickname(wk->wordSet, 0,
                                             WorldTrade_GetPokemonPtr(wk->param->myparty, wk->param->mybox,
                                                                      wk->boxTrayNumber, wk->boxCursorPosition));
                Box_SubSequenceMessagePrint(wk, 0x16, 1, 0, 0xf0f, 0);
                WorldTrade_SetNextSequence(wk, BOX_SEQUENCE_MESSAGE_WAIT, BOX_SEQUENCE_SELECT_LIST);
            } else {
                Box_SubSequenceMessagePrint(wk, 0x1a, 1, 0, 0xf0f, 1);
                WorldTrade_SetNextSequence(wk, BOX_SEQUENCE_MESSAGE_CLEAR_WAIT, BOX_SEQUENCE_MAIN);
            }
            break;
        case BOX_POKEMON_EGG:
            GFL_SoundSEPlay(0x54c);
            Box_SubSequenceMessagePrint(wk, 0x21, 1, 0, 0xf0f, 1);
            WorldTrade_SetNextSequence(wk, BOX_SEQUENCE_MESSAGE_CLEAR_WAIT, BOX_SEQUENCE_MAIN);
            break;
        }
    }
}

static void Box_ExchangeDecideFunction(WorldTradeWork *wk) {
    BoxPkm *pkm;

    if (wk->boxCursorPosition == BOX_CURSOR_END_POSITION) {
        CellActor_SetVisible(wk->fingerActor, TRUE);
        CellActor_RestartAnim(wk->fingerActor);
        wk->subprocessSequence = BOX_SEQUENCE_CANCEL_WAIT;
        GFL_SoundSEPlay(0x551);
    } else if (wk->boxCursorPosition != BOX_CURSOR_TRAY_POSITION) {
        switch (Box_PokemonCheck(wk->param->myparty, wk->param->mybox, wk->boxTrayNumber, wk->boxCursorPosition)) {
        case BOX_POKEMON_NON_EGG:
            pkm = WorldTrade_GetPokemonPtr(wk->param->myparty, wk->param->mybox, wk->boxTrayNumber,
                                           wk->boxCursorPosition);
            if (Box_WantPokemonCheck(pkm, &wk->downloadPokemonData[wk->touchTrainerPosition].wantSimple)) {
                if (Box_CheckPocket(wk->param->myparty, wk->param->mybox, wk->boxTrayNumber, wk->boxCursorPosition)) {
                    WorldTrade_SetBoxPkmNickname(wk->wordSet, 0, pkm);
                    Box_SubSequenceMessagePrint(wk, 0x12, 1, 0, 0xf0f, 0);
                    WorldTrade_SetNextSequence(wk, BOX_SEQUENCE_MESSAGE_WAIT, BOX_SEQUENCE_EXCHANGE_SELECT_LIST);
                    GFL_SoundSEPlay(0x54c);
                } else {
                    Box_SubSequenceMessagePrint(wk, 0x1a, 1, 0, 0xf0f, 1);
                    WorldTrade_SetNextSequence(wk, BOX_SEQUENCE_MESSAGE_CLEAR_WAIT, BOX_SEQUENCE_MAIN);
                }
            } else {
                GFL_SoundSEPlay(0x551);
            }
            break;
        case BOX_POKEMON_EMPTY:
        case BOX_POKEMON_EGG:
            GFL_SoundSEPlay(0x551);
            break;
        }
    }
}

// The touch areas of the page's Pokémon, then the Quit button and the arrows
static const TouchRect sBoxTouchRects[] = {
    { 23, 49, 8, 30 },      { 23, 49, 34, 56 },   { 23, 49, 60, 82 },    { 23, 49, 86, 108 },    { 23, 49, 112, 134 },
    { 23, 49, 138, 160 },   { 46, 72, 8, 30 },    { 46, 72, 34, 56 },    { 46, 72, 60, 82 },     { 46, 72, 86, 108 },
    { 46, 72, 112, 134 },   { 46, 72, 138, 160 }, { 69, 95, 8, 30 },     { 69, 95, 34, 56 },     { 69, 95, 60, 82 },
    { 69, 95, 86, 108 },    { 69, 95, 112, 134 }, { 69, 95, 138, 160 },  { 92, 118, 8, 30 },     { 92, 118, 34, 56 },
    { 92, 118, 60, 82 },    { 92, 118, 86, 108 }, { 92, 118, 112, 134 }, { 92, 118, 138, 160 },  { 115, 141, 8, 30 },
    { 115, 141, 34, 56 },   { 115, 141, 60, 82 }, { 115, 141, 86, 108 }, { 115, 141, 112, 134 }, { 115, 141, 138, 160 },
    { 123, 148, 186, 245 }, { 4, 28, 146, 162 },  { 4, 28, 10, 26 },     { 0xff, 0, 0, 0 },
};

static int Box_TouchFunction(WorldTradeWork *wk) {
    int ret = GFL_HIDGetTouchPressedRect(sBoxTouchRects);

    if (ret != -1) {
        CellActor_SetVisible(wk->cursorActor, FALSE);
        GCTX_HIDSetUsingTouch(TRUE);
    }
    return ret;
}

static void Box_CancelFunction(WorldTradeWork *wk, int mode) {
    if (mode == WT_MODE_DEPOSIT_SELECT) {
        WorldTrade_SubProcessChange(wk, WORLDTRADE_TITLE, 0);
        wk->subprocessSequence = BOX_SEQUENCE_END;
    } else if (mode == WT_MODE_EXCHANGE_SELECT) {
        WorldTrade_SubProcessChange(wk, WORLDTRADE_PARTNER, WT_MODE_PARTNER_FROM_PARTNER);
        wk->subprocessSequence = BOX_SEQUENCE_END;
    }
}

static int Box_SubSequenceMain(WorldTradeWork *wk) {
    int touch = Box_TouchFunction(wk);

    if (touch != -1) {
        switch (touch) {
        case BOX_TOUCH_NEXT_PAGE:
            CellActor_SetAutoAnim(wk->boxArrowActor[0], TRUE);
            CellActor_SetSequence(wk->boxArrowActor[0], 38);
            wk->boxTrayNumber = Box_RoundWork(wk->boxTrayNumber, wk->boxCount, 1);
            Box_NowBoxPageInfoGet(wk, wk->boxTrayNumber);
            GFL_SoundSEPlay(0x548);
            break;
        case BOX_TOUCH_PREVIOUS_PAGE:
            CellActor_SetAutoAnim(wk->boxArrowActor[1], TRUE);
            CellActor_SetSequence(wk->boxArrowActor[1], 39);
            wk->boxTrayNumber = Box_RoundWork(wk->boxTrayNumber, wk->boxCount, -1);
            Box_NowBoxPageInfoGet(wk, wk->boxTrayNumber);
            GFL_SoundSEPlay(0x548);
            break;
        case BOX_CURSOR_END_POSITION:
            CellActor_SetVisible(wk->fingerActor, TRUE);
            CellActor_RestartAnim(wk->fingerActor);
            wk->subprocessSequence = BOX_SEQUENCE_CANCEL_WAIT;
            wk->boxCursorPosition = touch;
            GFL_SoundSEPlay(0x551);
            Box_CursorPositionPrioritySet(wk->cursorActor, wk->boxCursorPosition);
            break;
        default:
            wk->boxCursorPosition = touch;
            Box_CursorPositionPrioritySet(wk->cursorActor, wk->boxCursorPosition);
            if (wk->subProcessMode == WT_MODE_DEPOSIT_SELECT) {
                Box_DepositDecideFunction(wk);
            } else if (wk->subProcessMode == WT_MODE_EXCHANGE_SELECT) {
                Box_ExchangeDecideFunction(wk);
            }
            break;
        }
    } else {
        Box_CursorControl(wk);
        if (wk->subProcessMode == WT_MODE_DEPOSIT_SELECT) {
            if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_B) {
                CellActor_SetVisible(wk->fingerActor, TRUE);
                CellActor_RestartAnim(wk->fingerActor);
                wk->subprocessSequence = BOX_SEQUENCE_CANCEL_WAIT;
                GFL_SoundSEPlay(0x551);
            } else if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_A) {
                Box_DepositDecideFunction(wk);
            }
        } else if (wk->subProcessMode == WT_MODE_EXCHANGE_SELECT) {
            if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_B) {
                CellActor_SetVisible(wk->fingerActor, TRUE);
                CellActor_RestartAnim(wk->fingerActor);
                wk->subprocessSequence = BOX_SEQUENCE_CANCEL_WAIT;
                GFL_SoundSEPlay(0x551);
            } else if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_A) {
                Box_ExchangeDecideFunction(wk);
            }
        }
    }
    return WT_SEQUENCE_MAIN;
}

// Where the cursor goes from each position, up, down, left and right. 99 and 101 turn the page
static const u8 sCursorMoveTable[][4] = {
    { BOX_CURSOR_TRAY_POSITION, 6, 5, 1 },
    { BOX_CURSOR_TRAY_POSITION, 7, 0, 2 },
    { BOX_CURSOR_TRAY_POSITION, 8, 1, 3 },
    { BOX_CURSOR_TRAY_POSITION, 9, 2, 4 },
    { BOX_CURSOR_TRAY_POSITION, 10, 3, 5 },
    { BOX_CURSOR_TRAY_POSITION, 11, 4, 0 },
    { 0, 12, 11, 7 },
    { 1, 13, 6, 8 },
    { 2, 14, 7, 9 },
    { 3, 15, 8, 10 },
    { 4, 16, 9, 11 },
    { 5, 17, 10, 6 },
    { 6, 18, 17, 13 },
    { 7, 19, 12, 14 },
    { 8, 20, 13, 15 },
    { 9, 21, 14, 16 },
    { 10, 22, 15, 17 },
    { 11, 23, 16, 12 },
    { 12, 24, 23, 19 },
    { 13, 25, 18, 20 },
    { 14, 26, 19, 21 },
    { 15, 27, 20, 22 },
    { 16, 28, 21, 23 },
    { 17, 29, 22, 18 },
    { 18, BOX_CURSOR_TRAY_POSITION, 30, 25 },
    { 19, BOX_CURSOR_TRAY_POSITION, 24, 26 },
    { 20, BOX_CURSOR_TRAY_POSITION, 25, 27 },
    { 21, BOX_CURSOR_TRAY_POSITION, 26, 28 },
    { 22, BOX_CURSOR_TRAY_POSITION, 27, 29 },
    { 23, BOX_CURSOR_TRAY_POSITION, 28, 30 },
    { 30, 30, 29, 24 },
    { 26, 2, BOX_CURSOR_PREVIOUS_PAGE, BOX_CURSOR_NEXT_PAGE },
};

static void Box_CursorControl(WorldTradeWork *wk) {
    BOOL moved = FALSE;
    int move = 0;

    if (GCTX_HIDGetPressedKeys() != 0 && GCTX_HIDIsUsingTouch() == TRUE) {
        CellActor_SetVisible(wk->cursorActor, TRUE);
        GCTX_HIDSetUsingTouch(FALSE);
        GFL_SoundSEPlay(0x548);
        return;
    }

    if (GCTX_HIDGetPressedKeys() & PAD_KEY_UP) {
        move = 1;
    } else if (GCTX_HIDGetPressedKeys() & PAD_KEY_DOWN) {
        move = 2;
    } else if (GCTX_HIDGetPressedKeys() & PAD_KEY_LEFT) {
        move = 3;
    } else if (GCTX_HIDGetPressedKeys() & PAD_KEY_RIGHT) {
        move = 4;
    }

    if (move != 0) {
        u8 next = sCursorMoveTable[wk->boxCursorPosition][move - 1];

        if (next != wk->boxCursorPosition) {
            if (next == BOX_CURSOR_PREVIOUS_PAGE || next == BOX_CURSOR_NEXT_PAGE) {
                u8 arrow = next == BOX_CURSOR_NEXT_PAGE ? 0 : 1;

                CellActor_SetAutoAnim(wk->boxArrowActor[arrow], TRUE);
                CellActor_SetSequence(wk->boxArrowActor[arrow], arrow + 38);
                wk->boxTrayNumber = Box_RoundWork(wk->boxTrayNumber, wk->boxCount, next - 100);
                Box_NowBoxPageInfoGet(wk, wk->boxTrayNumber);
                GFL_SoundSEPlay(0x548);
            } else {
                moved = TRUE;
                wk->boxCursorPosition = next;
            }
        }
    }
    if (moved) {
        GFL_SoundSEPlay(0x548);
    }
    Box_CursorPositionPrioritySet(wk->cursorActor, wk->boxCursorPosition);
}

static void Box_CursorPositionPrioritySet(CellActor *cursor, int pos) {
    WorldTrade_CellActor_PositionChange(cursor, sCursorPosition[pos].x, sCursorPosition[pos].y);
    if (pos == BOX_CURSOR_TRAY_POSITION || (pos >= 0 && pos <= 5)) {
        CellActor_SetBgPriority(cursor, 0);
    } else {
        CellActor_SetBgPriority(cursor, 1);
    }
}

// Turns the page from num by move, through the party's page between the last box and the first
static int Box_RoundWork(int num, int max, int move) {
    if (num == BOX_TRAY_PARTY) {
        if (move > 0) {
            return 0;
        } else if (move < 0) {
            return max - 1;
        }
    } else {
        num += move;
        if (num < 0) {
            return BOX_TRAY_PARTY;
        }
        if (num == max) {
            return BOX_TRAY_PARTY;
        }
    }
    return num;
}

static int Box_SubSequenceSelectList(WorldTradeWork *wk) {
    wk->menuList = ListMenuCore_CreateOptionList(3, HEAPID_WORLDTRADE);
    ListMenuCore_AppendMessageOption(wk->menuList, wk->messageManager, 0x68, BOX_DEPOSIT_SUMMARY, HEAPID_WORLDTRADE);
    ListMenuCore_AppendMessageOption(wk->menuList, wk->messageManager, 0x69, BOX_DEPOSIT_PROCEED, HEAPID_WORLDTRADE);
    ListMenuCore_AppendMessageOption(wk->menuList, wk->messageManager, 0x6a, BOX_DEPOSIT_CANCEL, HEAPID_WORLDTRADE);
    WorldTrade_SelectBoxInit(wk, 0, 3, 20);
    wk->subprocessSequence = BOX_SEQUENCE_SELECT_WAIT;
    return WT_SEQUENCE_MAIN;
}

static int Box_SubSequenceSelectWait(WorldTradeWork *wk) {
    u32 ret = WorldTrade_SelectBoxMain(wk);
    BoxPkm *pkm;

    switch (ret) {
    case BOX_DEPOSIT_SUMMARY:
        WorldTrade_SelectBoxEnd(wk);
        ListMenuCore_FreeOptionList(wk->menuList);
        BmpWindow_ClearFrame(wk->msgWin, 0);
        wk->subprocessSequence = BOX_SEQUENCE_END;
        WorldTrade_SubProcessChange(wk, WORLDTRADE_STATUS, WT_MODE_DEPOSIT_SELECT);
        break;
    case BOX_DEPOSIT_PROCEED:
        WorldTrade_SelectBoxEnd(wk);
        ListMenuCore_FreeOptionList(wk->menuList);
        pkm = WorldTrade_GetPokemonPtr(wk->param->myparty, wk->param->mybox, wk->boxTrayNumber, wk->boxCursorPosition);
        if (Box_PokemonRibbonCheck(pkm)) {
            Box_SubSequenceMessagePrint(wk, 0x2b, 1, 0, 0xf0f, 1);
            WorldTrade_SetNextSequence(wk, BOX_SEQUENCE_MESSAGE_CLEAR_WAIT, BOX_SEQUENCE_MAIN);
        } else if (hasPokemonChangedForm(pkm)) {
            Box_SubSequenceMessagePrint(wk, 0xbf, 1, 0, 0xf0f, 1);
            WorldTrade_SetNextSequence(wk, BOX_SEQUENCE_MESSAGE_CLEAR_WAIT, BOX_SEQUENCE_MAIN);
        } else if (Box_PokemonNewItemCheck(pkm)) {
            Box_SubSequenceMessagePrint(wk, 0xc1, 1, 0, 0xf0f, 1);
            WorldTrade_SetNextSequence(wk, BOX_SEQUENCE_MESSAGE_CLEAR_WAIT, BOX_SEQUENCE_MAIN);
        } else {
            if (WorldTrade_GetPPorPPP(wk->boxTrayNumber)) {
                PokemonParty_GetPkm(wk->param->myparty, wk->boxCursorPosition);
            }
            wk->depositPkm = WorldTrade_GetPokemonPtr(wk->param->myparty, wk->param->mybox, wk->boxTrayNumber,
                                                      wk->boxCursorPosition);
            wk->subprocessSequence = BOX_SEQUENCE_END;
            WorldTrade_SubProcessChange(wk, WORLDTRADE_DEPOSIT, 0);
        }
        break;
    case BOX_DEPOSIT_CANCEL:
    case BMPMENULIST_CANCEL:
        WorldTrade_SelectBoxEnd(wk);
        ListMenuCore_FreeOptionList(wk->menuList);
        BmpWindow_ClearFrame(wk->msgWin, 0);
        wk->subprocessSequence = BOX_SEQUENCE_START;
        break;
    }
    return WT_SEQUENCE_MAIN;
}

static int Box_SubSequenceExchangeSelectList(WorldTradeWork *wk) {
    wk->menuList = ListMenuCore_CreateOptionList(3, HEAPID_WORLDTRADE);
    ListMenuCore_AppendMessageOption(wk->menuList, wk->messageManager, 0x5d, BOX_EXCHANGE_SUMMARY, HEAPID_WORLDTRADE);
    ListMenuCore_AppendMessageOption(wk->menuList, wk->messageManager, 0x5e, BOX_EXCHANGE_PROCEED, HEAPID_WORLDTRADE);
    ListMenuCore_AppendMessageOption(wk->menuList, wk->messageManager, 0x5f, BOX_EXCHANGE_CANCEL, HEAPID_WORLDTRADE);
    WorldTrade_SelectBoxInit(wk, 0, 3, 20);
    wk->subprocessSequence = BOX_SEQUENCE_EXCHANGE_SELECT_WAIT;
    return WT_SEQUENCE_MAIN;
}

static int Box_SubSequenceExchangeSelectWait(WorldTradeWork *wk) {
    u32 ret = WorldTrade_SelectBoxMain(wk);
    BoxPkm *pkm;

    switch (ret) {
    case BOX_EXCHANGE_SUMMARY:
        WorldTrade_SelectBoxEnd(wk);
        ListMenuCore_FreeOptionList(wk->menuList);
        wk->subprocessSequence = BOX_SEQUENCE_END;
        WorldTrade_SubProcessChange(wk, WORLDTRADE_STATUS, WT_MODE_EXCHANGE_SELECT);
        break;
    case BOX_EXCHANGE_PROCEED:
        WorldTrade_SelectBoxEnd(wk);
        ListMenuCore_FreeOptionList(wk->menuList);
        BmpWindow_ClearFrame(wk->msgWin, 0);
        pkm = WorldTrade_GetPokemonPtr(wk->param->myparty, wk->param->mybox, wk->boxTrayNumber, wk->boxCursorPosition);
        if (Box_PokemonRibbonCheck(pkm)) {
            Box_SubSequenceMessagePrint(wk, 0x2b, 1, 0, 0xf0f, 1);
            WorldTrade_SetNextSequence(wk, BOX_SEQUENCE_MESSAGE_CLEAR_WAIT, BOX_SEQUENCE_MAIN);
        } else if (hasPokemonChangedForm(pkm)) {
            Box_SubSequenceMessagePrint(wk, 0xbf, 1, 0, 0xf0f, 1);
            WorldTrade_SetNextSequence(wk, BOX_SEQUENCE_MESSAGE_CLEAR_WAIT, BOX_SEQUENCE_MAIN);
        } else if (Box_PokemonNewItemCheck(pkm)) {
            Box_SubSequenceMessagePrint(wk, 0xc1, 1, 0, 0xf0f, 1);
            WorldTrade_SetNextSequence(wk, BOX_SEQUENCE_MESSAGE_CLEAR_WAIT, BOX_SEQUENCE_MAIN);
        } else {
            if (WorldTrade_GetPPorPPP(wk->boxTrayNumber)) {
                PokemonParty_GetPkm(wk->param->myparty, wk->boxCursorPosition);
            }
            // Shaymin's Sky Forme reverts when traded
            if (PML_PkmGetParam(pkm, PKM_PARAM_SPECIES, NULL) == SPECIES_SHAYMIN) {
                PML_PkmChangeForme(pkm, 0);
            }
            Box_ExchangeCheck(wk);
        }
        break;
    case BOX_EXCHANGE_CANCEL:
    case BMPMENULIST_CANCEL:
        WorldTrade_SelectBoxEnd(wk);
        ListMenuCore_FreeOptionList(wk->menuList);
        BmpWindow_ClearFrame(wk->msgWin, 0);
        wk->subprocessSequence = BOX_SEQUENCE_START;
        break;
    }
    return WT_SEQUENCE_MAIN;
}

static int Box_SubSequenceEnd(WorldTradeWork *wk) {
    if (wk->subNextProcess == WORLDTRADE_ENTER || wk->subNextProcess == WORLDTRADE_STATUS ||
        wk->subNextProcess == WORLDTRADE_PARTNER) {
        GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, 0, 6, 1, HEAPID_WORLDTRADE);
        wk->subOutFlag = 1;
    } else {
        GFL_WipeSet(WIPE_MODE_MAIN, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, 0, 6, 1, HEAPID_WORLDTRADE);
    }
    wk->subprocessSequence = BOX_SEQUENCE_START;
    return WT_SEQUENCE_FADEOUT;
}

static int Box_SubSequenceYesNumber(WorldTradeWork *wk) {
    WorldTrade_TouchWindowYesNoMake(wk, 20, 0x1ad, 8, TRUE);
    wk->subprocessSequence = BOX_SEQUENCE_YESNO_SELECT;
    return WT_SEQUENCE_MAIN;
}

static int Box_SubSequenceYesNoSelect(WorldTradeWork *wk) {
    u32 ret = WorldTrade_TouchSwMain(wk);

    GFL_ASSERT(0);
    if (ret == WT_YESNO_YES) {
        WorldTrade_TouchWindowYesNoDel(wk);
        wk->subprocessSequence = BOX_SEQUENCE_END;
        WorldTrade_SubProcessChange(wk, WORLDTRADE_ENTER, 0);
    } else if (ret == WT_YESNO_NUMBER) {
        WorldTrade_TouchWindowYesNoDel(wk);
        wk->subprocessSequence = BOX_SEQUENCE_START;
    }
    return WT_SEQUENCE_MAIN;
}

static int Box_SubSequenceCBallYesNoMessage(WorldTradeWork *wk) {
    Box_SubSequenceMessagePrint(wk, 0x19, 1, 0, 0xf0f, 1);
    WorldTrade_SetNextSequence(wk, BOX_SEQUENCE_MESSAGE_WAIT, BOX_SEQUENCE_CBALL_YESNO);
    return WT_SEQUENCE_MAIN;
}

static int Box_SubSequenceCBallYesNumber(WorldTradeWork *wk) {
    WorldTrade_TouchWindowYesNoMake(wk, 18, 0x1ad, 8, TRUE);
    wk->subprocessSequence = BOX_SEQUENCE_CBALL_YESNO_SELECT;
    return WT_SEQUENCE_MAIN;
}

static int Box_SubSequenceCBallYesNoSelect(WorldTradeWork *wk) {
    u32 ret = WorldTrade_TouchSwMain(wk);

    if (ret == WT_YESNO_YES) {
        WorldTrade_TouchWindowYesNoDel(wk);
        Box_ExchangeCheck(wk);
    } else if (ret == WT_YESNO_NUMBER) {
        WorldTrade_TouchWindowYesNoDel(wk);
        BmpWindow_ClearFrame(wk->talkWindow, 0);
        wk->subprocessSequence = BOX_SEQUENCE_MAIN;
    }
    return WT_SEQUENCE_MAIN;
}

static int Box_ExchangeCheck(WorldTradeWork *wk) {
    if (WorldTrade_PokemonMailCheck((PartyPkm *)wk->downloadPokemonData[wk->touchTrainerPosition].postData) &&
        wk->boxTrayNumber != BOX_TRAY_PARTY && PokemonParty_GetPkmCount(wk->param->myparty) == PARTY_SIZE) {
        Box_SubSequenceMessagePrint(wk, 0x29, 1, 0, 0xf0f, 1);
        WorldTrade_SetNextSequence(wk, BOX_SEQUENCE_MESSAGE_CLEAR_WAIT, BOX_SEQUENCE_MAIN);
        return FALSE;
    }
    wk->depositPkm =
        WorldTrade_GetPokemonPtr(wk->param->myparty, wk->param->mybox, wk->boxTrayNumber, wk->boxCursorPosition);
    wk->subprocessSequence = BOX_SEQUENCE_END;
    wk->subOutFlag = 1;
    WorldTrade_SubProcessChange(wk, WORLDTRADE_UPLOAD, WT_MODE_EXCHANGE);
    Box_MakeExchangePokemonData(&wk->uploadPokemonData, wk);
    wk->searchResult = 0;
    return TRUE;
}

static int Box_SubSequenceCBallDepositYesNoMessage(WorldTradeWork *wk) {
    Box_SubSequenceMessagePrint(wk, 0x19, 1, 0, 0xf0f, 1);
    WorldTrade_SetNextSequence(wk, BOX_SEQUENCE_MESSAGE_WAIT, BOX_SEQUENCE_CBALL_DEPOSIT_YESNO);
    return WT_SEQUENCE_MAIN;
}

static int Box_SubSequenceCBallDepositYesNumber(WorldTradeWork *wk) {
    WorldTrade_TouchWindowYesNoMake(wk, 18, 0x1ad, 8, TRUE);
    wk->subprocessSequence = BOX_SEQUENCE_CBALL_DEPOSIT_YESNO_SELECT;
    return WT_SEQUENCE_MAIN;
}

static int Box_SubSequenceCBallDepositYesNoSelect(WorldTradeWork *wk) {
    u32 ret = WorldTrade_TouchSwMain(wk);

    if (ret == WT_YESNO_YES) {
        WorldTrade_TouchWindowYesNoDel(wk);
        wk->depositPkm =
            WorldTrade_GetPokemonPtr(wk->param->myparty, wk->param->mybox, wk->boxTrayNumber, wk->boxCursorPosition);
        wk->subprocessSequence = BOX_SEQUENCE_END;
        WorldTrade_SubProcessChange(wk, WORLDTRADE_DEPOSIT, 0);
    } else if (ret == WT_YESNO_NUMBER) {
        WorldTrade_TouchWindowYesNoDel(wk);
        BmpWindow_ClearFrame(wk->talkWindow, 0);
        wk->subprocessSequence = BOX_SEQUENCE_MAIN;
    }
    return WT_SEQUENCE_MAIN;
}

static int Box_SubSequenceCancelWait(WorldTradeWork *wk) {
    if (!CellActor_IsAnimActive(wk->fingerActor)) {
        Box_CancelFunction(wk, wk->subProcessMode);
    }
    return WT_SEQUENCE_MAIN;
}

static int Box_SubSequenceMessageWait(WorldTradeWork *wk) {
    if (!WorldTrade_PrintIsBusy(&wk->print)) {
        wk->subprocessSequence = wk->subprocessNextSequence;
    }
    return WT_SEQUENCE_MAIN;
}

static int Box_SubSequenceMessageClearWait(WorldTradeWork *wk) {
    if (!WorldTrade_PrintIsBusy(&wk->print)) {
        if (GCTX_HIDGetPressedKeys() || GFL_HIDIsTouchPressed()) {
            BmpWindow_ClearFrame(wk->talkWindow, 0);
            wk->subprocessSequence = wk->subprocessNextSequence;
        }
    }
    return WT_SEQUENCE_MAIN;
}

static void Box_SubSequenceMessagePrint(WorldTradeWork *wk, int messageNumber, int wait, int flag, u16 dat,
                                        int winFlag) {
    StrBuf *str = GFL_MessageDataLoadStringBufferNew(wk->messageManager, messageNumber);
    BmpWin *win;

    GFL_WordSetFormatStringBuffer(wk->wordSet, wk->talkString, str);
    if (winFlag == 0) {
        win = wk->msgWin;
    } else {
        win = wk->talkWindow;
    }
    GFL_BitmapFill(BmpWindow_GetBitmap(win), 15);
    BmpWindow_FlushChar(win);
    BmpWindow_FlushMap(win);
    GFL_BGSystemLoadScript(BmpWindow_GetBGIndex(win));
    BmpWindow_DrawFrame(win, 0, 1, 14);
    WorldTrade_Print(win, 0, wk->talkString, 0, 0, &wk->print);
    GFL_StringBufFree(str);
}

static void *Box_CharDataGetbyHandle(ArcTool *handle, u32 dataIdx, NNSG2dCharacterData **charData, u32 heapId) {
    void *file = GFL_ArcToolReadHeapNew(handle, dataIdx, heapId);

    if (file != NULL) {
        if (!NNS_G2dGetUnpackedBGCharacterData(file, charData)) {
            GFL_HeapFree(file);
            return NULL;
        }
    }
    return file;
}

static void Box_TransPokemonIconCharacterPalette(int species, int form, int sex, int egg, int no, CellActor *icon,
                                                 ArcTool *handle, WorldTradePokemonBuf *pbuf) {
    NNSG2dCharacterData *charData;
    void *file = Box_CharDataGetbyHandle(handle, PokemonParty_GetIconIndex(species, form, sex, egg), &charData,
                                         HEAPID_WORLDTRADE);

    MIi_CpuCopyFast(charData->pRawData, pbuf->chars, 0x200);
    pbuf->charOffset = (no * 16 + 28) * 32;
    pbuf->icon = icon;
    pbuf->palette = PokemonIcon_GetPalette(species, form, sex, egg) + 5;
    GFL_HeapFree(file);
}

static void Box_PokemonLevelSet(BoxPkm *pkm, Dpw_Tr_PokemonDataSimple *dat) {
    dat->level = PML_PkmGetLevel(pkm);
}

static void Box_PokemonIconDraw(WorldTradeWork *wk) {
    int i;
    WorldTradePokemonBuf *pbuf = wk->boxIcon;

    for (i = 0; i < BOX_POKEMON_NUMBER; i++, pbuf++) {
        if (pbuf->icon != NULL) {
            DC_FlushRange(pbuf->chars, 0x200);
            GX_LoadOBJ(pbuf->chars, pbuf->charOffset, 0x200);
            CellActor_SetPalette(pbuf->icon, (u8)pbuf->palette, 1);
        }
    }
    GFL_HeapFree(wk->boxIcon);
}

static void Box_PokemonIconSet(BoxPkm *pkm, CellActor *icon, CellActor *itemActor, u16 *no, int pos, ArcTool *handle,
                               Dpw_Tr_PokemonDataSimple *dat, WorldTradePokemonBuf *pbuf) {
    int exists;
    int item;
    int egg;
    int form;

    PML_PkmDecrypt(pkm);
    exists = PML_PkmGetParam(pkm, PKM_PARAM_SPECIES_VALID, NULL);
    *no = PML_PkmGetParam(pkm, PKM_PARAM_SPECIES, NULL);
    form = PML_PkmGetParam(pkm, PKM_PARAM_FORM, NULL);
    egg = PML_PkmGetParam(pkm, PKM_PARAM_IS_EGG, NULL);
    item = PML_PkmGetParam(pkm, PKM_PARAM_ITEM, NULL);
    dat->characterNo = *no;
    dat->gender = PML_PkmGetParam(pkm, PKM_PARAM_SEX, NULL) + 1;
    if (egg) {
        dat->level = 0;
    }
    PML_PkmReEncrypt(pkm, TRUE);

    if (exists) {
        Box_TransPokemonIconCharacterPalette(*no, form, dat->gender - 1, egg, pos, icon, handle, pbuf);
        CellActor_SetVisible(icon, TRUE);
        if (item) {
            CellActor_SetVisible(itemActor, TRUE);
            if (PML_ItemIsMail(item)) {
                CellActor_SetSequence(itemActor, 41);
            } else {
                CellActor_SetSequence(itemActor, 40);
            }
        } else {
            CellActor_SetVisible(itemActor, FALSE);
        }
    } else {
        CellActor_SetVisible(icon, FALSE);
        CellActor_SetVisible(itemActor, FALSE);
        pbuf->icon = NULL;
    }
}

static void Box_NowBoxPageInfoGet(WorldTradeWork *wk, int now) {
    BoxSaveAccessor *box = wk->param->mybox;
    u16 no[BOX_POKEMON_NUMBER];
    ArcTool *handle;
    WorldTradePokemonBuf *pbuf;
    BoxPkm *pkm;
    int num;
    u16 i = 0;

    pbuf = GFL_HeapAllocate(HEAPID_TAIL(HEAPID_USER), sizeof(WorldTradePokemonBuf) * BOX_POKEMON_NUMBER, FALSE,
                            "worldtrade_box.c", 2185);
    wk->boxIcon = pbuf;
    handle = GFL_ArcSystemCreateFileHandle(7, HEAPID_WORLDTRADE);

    if (now >= 0 && now < wk->boxCount) {
        for (i = 0; i < BOX_POKEMON_NUMBER; i++) {
            Box_PokemonLevelSet(BoxSaveAccessor_GetPkm(box, now, i), &wk->boxWork[i]);
        }
        for (i = 0; i < BOX_POKEMON_NUMBER; i++) {
            wk->boxWork[i].characterNo = 0;
            Box_PokemonIconSet(BoxSaveAccessor_GetPkm(box, now, i), wk->pokemonIconActor[i], wk->itemIconActor[i],
                               &no[i], i, handle, &wk->boxWork[i], &pbuf[i]);
            if (i < 6) {
                CellActor_SetVisible(wk->cballActor[i], FALSE);
            }
        }
        loadBoxNameToStringBuffer(box, now, wk->boxTrayNameString);
    } else if (now == BOX_TRAY_PARTY) {
        num = PokemonParty_GetPkmCount(wk->param->myparty);
        for (i = 0; i < num; i++) {
            pkm = PokemonParty_ToBoxPkm(PokemonParty_GetPkm(wk->param->myparty, i));
            Box_PokemonLevelSet(pkm, &wk->boxWork[i]);
            Box_PokemonIconSet(pkm, wk->pokemonIconActor[i], wk->itemIconActor[i], &no[i], i, handle, &wk->boxWork[i],
                               &pbuf[i]);
            CellActor_SetVisible(wk->cballActor[i], FALSE);
        }
        for (; i < BOX_POKEMON_NUMBER; i++) {
            wk->boxWork[i].characterNo = 0;
            CellActor_SetVisible(wk->pokemonIconActor[i], FALSE);
            CellActor_SetVisible(wk->itemIconActor[i], FALSE);
            pbuf[i].icon = NULL;
            if (i < 6) {
                CellActor_SetVisible(wk->cballActor[i], FALSE);
            }
        }
        GFL_MessageDataLoadStringBuffer(wk->messageManager, 0x62, wk->boxTrayNameString);
    } else {
        // "BOX out of range %d"
        GFL_ASSERT_MESSAGE(FALSE, "BOX\x94\xcd\x88\xcd\x8a\x4f%d\n", now);
    }
    GFL_ArcToolFree(handle);

    GFL_BitmapFill(BmpWindow_GetBitmap(wk->subWindow), 0);
    WorldTrade_SystemPrint(wk->subWindow, wk->boxTrayNameString, 0, 5, WT_TEXT_ALIGN_CENTER, 0x440, &wk->print);
    if (wk->subProcessMode == WT_MODE_EXCHANGE_SELECT) {
        Box_PokemonIconPaletteSet(wk->boxWork, wk->pokemonIconActor,
                                  &wk->downloadPokemonData[wk->touchTrainerPosition].wantSimple, pbuf);
    }
    wk->vfunc = Box_PokemonIconDraw;
}

BOOL WorldTrade_GetPPorPPP(int tray) {
    if (tray == BOX_TRAY_PARTY) {
        return TRUE;
    }
    return FALSE;
}

BoxPkm *WorldTrade_GetPokemonPtr(PokeParty *party, BoxSaveAccessor *box, int tray, int pos) {
    if (WorldTrade_GetPPorPPP(tray)) {
        if (pos > PokemonParty_GetPkmCount(party) - 1) {
            return NULL;
        }
        return PokemonParty_ToBoxPkm(PokemonParty_GetPkm(party, pos));
    }
    return BoxSaveAccessor_GetPkm(box, tray, pos);
}

int WorldTrade_GetBoxPokemonNumber(PokeParty *party, BoxSaveAccessor *box, int tray) {
    if (WorldTrade_GetPPorPPP(tray)) {
        return PokemonParty_GetPkmCount(party);
    }
    return howManyPokesInGeneralAreInBox(box, tray);
}

// Whether the Pokémon may leave: not the party's last one
static BOOL Box_CheckPocket(PokeParty *party, BoxSaveAccessor *box, int tray, int pos) {
    if (WorldTrade_GetPPorPPP(tray) && PokemonParty_GetPkmCount(party) < 2) {
        return FALSE;
    }
    return TRUE;
}

// The ribbons that keep a Pokémon from the Global Trade Station
static const u32 sRibbonCheckTable[] = {
    0x69, 0x6a, 0x6b, 0x6c, 0x33, 0x34, 0x2c, 0x2f, 0x30, 0x31, 0x32, 0x66, 0x67, 0x68, 0x2e,
};

static u32 Box_PokemonRibbonCheck(BoxPkm *pkm) {
    BOOL flag = PML_PkmDecrypt(pkm);
    int i;
    u32 ret;

    for (i = 0; i < NELEMS(sRibbonCheckTable); i++) {
        ret = PML_PkmGetParam(pkm, sRibbonCheckTable[i], NULL);
        if (ret == TRUE) {
            break;
        }
    }
    PML_PkmReEncrypt(pkm, flag);
    return ret;
}

static BOOL Box_PokemonNewItemCheck(BoxPkm *pkm) {
    BOOL flag = PML_PkmDecrypt(pkm);

    PML_PkmGetParam(pkm, PKM_PARAM_ITEM, NULL);
    PML_PkmReEncrypt(pkm, flag);
    return FALSE;
}

// 0 for no Pokémon, 2 for an egg, 1 for a Pokémon
static int Box_PokemonCheck(PokeParty *party, BoxSaveAccessor *box, int tray, int pos) {
    BoxPkm *pkm = WorldTrade_GetPokemonPtr(party, box, tray, pos);

    if (pkm == NULL) {
        return BOX_POKEMON_EMPTY;
    }
    if (PML_PkmGetParam(pkm, PKM_PARAM_SPECIES_VALID, NULL) == 0) {
        return BOX_POKEMON_EMPTY;
    }
    if (PML_PkmGetParam(pkm, PKM_PARAM_EGG_OR_BAD_EGG, NULL)) {
        return BOX_POKEMON_EGG;
    }
    return BOX_POKEMON_NON_EGG;
}

static BOOL Box_CompareSearchData(Dpw_Tr_PokemonDataSimple *poke, Dpw_Tr_PokemonSearchData *search) {
    if (poke->characterNo != search->characterNo) {
        return FALSE;
    }
    if (search->gender != SEARCH_GENDER_ANY && search->gender != poke->gender) {
        return FALSE;
    }
    if (poke->level == 0) {
        return FALSE;
    }
    if (search->level_min != 0 && search->level_min > poke->level) {
        return FALSE;
    }
    if (search->level_max != 0 && search->level_max < poke->level) {
        return FALSE;
    }
    return TRUE;
}

static BOOL Box_WantPokemonCheck(BoxPkm *pkm, Dpw_Tr_PokemonSearchData *want) {
    Dpw_Tr_PokemonDataSimple poke;

    poke.characterNo = PML_PkmGetParam(pkm, PKM_PARAM_SPECIES, NULL);
    poke.gender = PML_PkmGetParam(pkm, PKM_PARAM_SEX, NULL) + 1;
    poke.level = PML_PkmGetLevel(pkm);
    return Box_CompareSearchData(&poke, want);
}

static void Box_MakeExchangePokemonData(Dpw_Tr_Data *dtd, WorldTradeWork *wk) {
    Dpw_Tr_PokemonDataSimple post;
    Dpw_Tr_PokemonSearchData want;
    BoxPkm *pkm;

    post.characterNo = PML_PkmGetParam(wk->depositPkm, PKM_PARAM_SPECIES, NULL);
    post.gender = PML_PkmGetParam(wk->depositPkm, PKM_PARAM_SEX, NULL) + 1;
    post.level = PML_PkmGetLevel(wk->depositPkm);
    dtd->postSimple = post;
    WorldTrade_PostPokemonBaseDataMake(dtd, wk);

    pkm = PokemonParty_ToBoxPkm((PartyPkm *)wk->downloadPokemonData[wk->touchTrainerPosition].postData);
    want.characterNo = PML_PkmGetParam(pkm, PKM_PARAM_SPECIES, NULL);
    want.gender = PML_PkmGetParam(pkm, PKM_PARAM_SEX, NULL) + 1;
    want.level_min = 0;
    want.level_max = 0;
    dtd->wantSimple = want;
}

// Shows the Pokémon that the trade partner doesn't want with darker icons
static void Box_PokemonIconPaletteSet(Dpw_Tr_PokemonDataSimple *box, CellActor **icons, Dpw_Tr_PokemonSearchData *want,
                                      WorldTradePokemonBuf *pbuf) {
    int i;

    for (i = 0; i < BOX_POKEMON_NUMBER; i++) {
        if (box[i].characterNo != 0 && !Box_CompareSearchData(&box[i], want)) {
            pbuf[i].palette += 3;
        }
    }
}

BOOL WorldTrade_PokemonMailCheck(PartyPkm *pkm) {
    BOOL ret = FALSE;

    if (PML_ItemIsMail(PokemonParty_GetParam(pkm, PKM_PARAM_ITEM, NULL))) {
        ret = TRUE;
    }
    return ret;
}

// Unlocks more boxes once every box holds a Pokémon
static void Box_BoxCountCheck(WorldTradeWork *wk) {
    u32 i;

    wk->boxCount = BoxSaveAccessor_GetAvailableBoxCount(wk->param->mybox);
    if (wk->boxCount < 24) {
        for (i = 0; i < wk->boxCount; i++) {
            if (howManyPokesInGeneralAreInBox(wk->param->mybox, i) == 0) {
                break;
            }
        }
        if (i == wk->boxCount) {
            wk->boxCount = BoxSaveAccessor_UnlockMoreBoxes(wk->param->mybox);
        }
    }
}
