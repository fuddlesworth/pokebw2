#include "types.h"
#include "communication/world_trade/world_trade_local.h"
#include "constants/arc.h"
#include "constants/sound.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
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
#include "gfl/net/net_gfl_net.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/gx.h"
#include "nitro/hw.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_bmp_window_frame.h"
#include "system/ui/ui_wipe.h"

// The Global Trade Station's title menu, where the player chooses to deposit or check a Pokémon, to search, or to
// leave, and the lower screen's trade room that the other screens share. The file's name is a guess, as the ROM
// doesn't give it, and so are the names of its functions

enum {
    TITLE_SEQUENCE_OPENING,
    TITLE_SEQUENCE_OPENING_MESSAGE,
    TITLE_SEQUENCE_OPENING_FADE,
    TITLE_SEQUENCE_OPENING_FADE_WAIT,
    TITLE_SEQUENCE_OPENING_WAIT,
    TITLE_SEQUENCE_START,
    TITLE_SEQUENCE_MAIN,
    TITLE_SEQUENCE_END_DEMO,
    TITLE_SEQUENCE_END_DEMO_WAIT,
    TITLE_SEQUENCE_END,
    TITLE_SEQUENCE_MES_WAIT,
    TITLE_SEQUENCE_MES_1MIN_WAIT,
    TITLE_SEQUENCE_YESNO,
    TITLE_SEQUENCE_YESNO_SELECT,
    TITLE_SEQUENCE_CURSOR_ANIM_WAIT,
};

// The menu's choices
enum {
    TITLE_MENU_DEPOSIT,
    TITLE_MENU_SEARCH,
    TITLE_MENU_EXIT,
};

typedef struct {
    u16 x;
    u16 y;
} TitleCursorPosition;

static void Title_BgInit(void);
static void Title_BgExit(void);
static void Title_DemoBgSet(WorldTradeWork *wk);
static void Title_BgGraphicSet(WorldTradeWork *wk);
static void Title_SetCellActor(WorldTradeWork *wk);
static void Title_DelCellActor(WorldTradeWork *wk);
static void Title_BmpWindowInit(WorldTradeWork *wk);
static void Title_BmpWindowDelete(WorldTradeWork *wk);
static void Title_InitWork(WorldTradeWork *wk);
static void Title_FreeWork(WorldTradeWork *wk);
static int Title_SubSequenceOpening(WorldTradeWork *wk);
static int Title_SubSequenceOpeningMessage(WorldTradeWork *wk);
static int Title_SubSequenceOpeningFade(WorldTradeWork *wk);
static int Title_SubSequenceOpeningFadeWait(WorldTradeWork *wk);
static int Title_SubSequenceOpeningWait(WorldTradeWork *wk);
static int Title_SubSequenceStart(WorldTradeWork *wk);
static int Title_TouchPanelFunction(WorldTradeWork *wk);
static void Title_DecideFunction(WorldTradeWork *wk, int decide);
static int Title_SubSequenceMain(WorldTradeWork *wk);
static int Title_SubSequenceEndDemo(WorldTradeWork *wk);
static int Title_SubSequenceEndDemoWait(WorldTradeWork *wk);
static int Title_SubSequenceEnd(WorldTradeWork *wk);
static int Title_SubSequenceYesNumber(WorldTradeWork *wk);
static int Title_SubSequenceYesNoSelect(WorldTradeWork *wk);
static int Title_SubSequenceCursorAnimWait(WorldTradeWork *wk);
static int Title_SubSequenceMessageWait(WorldTradeWork *wk);
static int Title_SubSequenceMessage1MinWait(WorldTradeWork *wk);
static void Title_MenuPrint(WorldTradeWork *wk);
static void Title_MessagePrint(WorldTradeWork *wk, int messageNumber, int wait, int flag, u16 dat);
static void Title_TalkPrint(WorldTradeWork *wk, int messageNumber, int wait, int flag, u16 dat);
static void Title_BmpWindowPrint(BmpWin *win, MsgData *messageManager, int font, int messageNumber, u16 dat,
                                 WorldTradePrint *print, u16 color);

static int (*sTitleSubSequenceTable[])(WorldTradeWork *wk) = {
    Title_SubSequenceOpening,        Title_SubSequenceOpeningMessage,
    Title_SubSequenceOpeningFade,    Title_SubSequenceOpeningFadeWait,
    Title_SubSequenceOpeningWait,    Title_SubSequenceStart,
    Title_SubSequenceMain,           Title_SubSequenceEndDemo,
    Title_SubSequenceEndDemoWait,    Title_SubSequenceEnd,
    Title_SubSequenceMessageWait,    Title_SubSequenceMessage1MinWait,
    Title_SubSequenceYesNumber,      Title_SubSequenceYesNoSelect,
    Title_SubSequenceCursorAnimWait,
};

int WorldTrade_Title_Init(WorldTradeWork *wk, int seq) {
    Title_InitWork(wk);
    GX_SetDispSelect(GX_DISP_SELECT_SUB_MAIN);
    Title_BgInit();
    Title_BgGraphicSet(wk);
    Title_BmpWindowInit(wk);
    WorldTrade_SubLcdBgInit(wk, 0, FALSE);
    WorldTrade_SubLcdBgGraphicSet(wk);
    if (wk->openingFlag == 0) {
        GFL_BGSystemSetBGEnabled(4, FALSE);
    } else {
        WorldTrade_SubLcdWindowGraphicSet(wk);
        GFL_BGSystemSetBGEnabled(4, TRUE);
    }
    WorldTrade_SubLcdExplainPut(wk, 0);
    wk->subLcdBgKeep = 0;
    Title_SetCellActor(wk);
    WorldTrade_WifiIconAdd(wk);
    Title_MenuPrint(wk);

    if (wk->openingFlag == 0) {
        // The first visit walks the player into the trade room
        Title_DemoBgSet(wk);
        GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, 0, 6, 1, HEAPID_WORLDTRADE);
        wk->subprocessSequence = TITLE_SEQUENCE_OPENING;
        wk->openingFlag = 1;
        WorldTrade_HeroDemo(wk);
    } else {
        if (wk->subOutFlag == 1 && GXS_GetMasterBrightness() != 0) {
            WorldTrade_SetPartnerExchangePosition(wk);
            GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, 0, 6, 1, HEAPID_WORLDTRADE);
        } else {
            GFL_WipeSet(WIPE_MODE_MAIN, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, 0, 6, 1, HEAPID_WORLDTRADE);
        }
        wk->subprocessSequence = TITLE_SEQUENCE_START;
    }
    wk->subOutFlag = 0;
    WorldTrade_SubLcdMatchObjHide(wk);
    return WT_SEQUENCE_FADEIN;
}

int WorldTrade_Title_Main(WorldTradeWork *wk, int seq) {
    return sTitleSubSequenceTable[wk->subprocessSequence](wk);
}

int WorldTrade_Title_End(WorldTradeWork *wk, int seq) {
    Title_DelCellActor(wk);
    Title_FreeWork(wk);
    Title_BmpWindowDelete(wk);
    Title_BgExit();
    // The search and box screens keep the trade room
    if (wk->subNextProcess == WORLDTRADE_SEARCH || wk->subNextProcess == WORLDTRADE_MYBOX) {
        wk->subLcdBgKeep = 1;
    }
    WorldTrade_SubLcdBgExit(wk);
    CellActor_SetVisible(wk->promptDsActor, FALSE);
    WorldTrade_SubProcessUpdate(wk);
    return WT_SEQUENCE_INIT;
}

static void Title_BgInit(void) {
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
            1,
            GX_BG_AREAOVER_XLU,
            FALSE,
        };
        GFL_BGSystemCreateBG(2, &setup, BGMODE_TEXT);
        GFL_BGSystemSetBGEnabled(2, TRUE);
    }
    GFL_BGSystemClearCharCore(0, 32, 0, HEAPID_WORLDTRADE);
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_OBJ, TRUE);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_OBJ, TRUE);
}

void WorldTrade_SubLcdBgInit(WorldTradeWork *wk, int bg1YOffset, BOOL bg2NoClear) {
    if (wk->subLcdBgInit == 0) {
        wk->subLcdBgInit = 1;
        {
            BGSetup setup = {
                0,
                0,
                0x800,
                0,
                BGRES_256x256,
                GX_BG_COLORMODE_16,
                GX_BG_SCRBASE(0xf000),
                GX_BG_CHARBASE(0x10000),
                0x8000,
                GX_BG_EXTPLTT_01,
                0,
                GX_BG_AREAOVER_XLU,
                FALSE,
            };
            GFL_BGSystemCreateBG(4, &setup, BGMODE_TEXT);
            GFL_BGSystemFillScriptAsync(4, 0);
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
                GX_BG_CHARBASE(0x14000),
                0x8000,
                GX_BG_EXTPLTT_01,
                1,
                GX_BG_AREAOVER_XLU,
                FALSE,
            };
            GFL_BGSystemCreateBG(6, &setup, BGMODE_TEXT);
            if (!bg2NoClear) {
                GFL_BGSystemFillScriptAsync(6, 0);
            }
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
                2,
                GX_BG_AREAOVER_XLU,
                FALSE,
            };
            setup.y = bg1YOffset;
            GFL_BGSystemCreateBG(5, &setup, BGMODE_TEXT);
        }
        GFL_BGSystemClearCharCore(4, 32, 0, HEAPID_WORLDTRADE);
        {
            BGSetup setup = {
                0,
                0,
                0x800,
                0,
                BGRES_256x256,
                GX_BG_COLORMODE_16,
                GX_BG_SCRBASE(0xd800),
                GX_BG_CHARBASE(0x10000),
                0x8000,
                GX_BG_EXTPLTT_01,
                0,
                GX_BG_AREAOVER_XLU,
                FALSE,
            };
            GFL_BGSystemCreateBG(7, &setup, BGMODE_TEXT);
            GFL_BGSystemFillScriptAsync(7, 0);
        }
    }
    GFL_BGSystemSetBGEnabled(4, TRUE);
    GFL_BGSystemSetBGEnabled(5, TRUE);
    GFL_BGSystemSetBGEnabled(6, TRUE);
    GFL_BGSystemSetBGEnabled(7, TRUE);
}

void WorldTrade_SubLcdBgExit(WorldTradeWork *wk) {
    if (wk->subLcdBgInit == 1 && wk->subLcdBgKeep == 0) {
        wk->subLcdBgInit = 0;
        GFL_BGSystemReleaseBG(6);
        GFL_BGSystemReleaseBG(5);
        GFL_BGSystemReleaseBG(4);
        GFL_BGSystemReleaseBG(7);
    }
}

static void Title_BgExit(void) {
    GFL_BGSystemReleaseBG(2);
    GFL_BGSystemReleaseBG(1);
    GFL_BGSystemReleaseBG(0);
}

// Hides the menu while the player walks in
static void Title_DemoBgSet(WorldTradeWork *wk) {
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_BG0, FALSE);
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_BG1, FALSE);
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_BG2, FALSE);
    CellActor_SetVisible(wk->cursorActor, FALSE);
}

static void Title_BgGraphicSet(WorldTradeWork *wk) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_WORLDTRADE, HEAPID_WORLDTRADE);

    GFL_G2DIOLoadArcNCLRDefault(arc, 3, 0, 0, 0x60, HEAPID_WORLDTRADE);
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, 0, 0x1a0, 0x20, HEAPID_WORLDTRADE);
    LoadSystemMessageBox(0, 1, 14, 0, HEAPID_WORLDTRADE);
    LoadSystemMessageBox(0, 31, 11, 0, HEAPID_WORLDTRADE);
    GFL_BGSystemLoadArcNCGRStatic(arc, 13, 1, 0, 0, TRUE, HEAPID_WORLDTRADE);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 32, 1, 0, 0x600, TRUE, HEAPID_WORLDTRADE);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 31, 2, 0, 0x600, TRUE, HEAPID_WORLDTRADE);
    GFL_ArcToolFree(arc);
}

// Where the cursor sits on each choice
static const TitleCursorPosition sTitleCursorPosition[] = {
    { 128, 56 },
    { 128, 96 },
    { 128, 136 },
};

static void Title_SetCellActor(WorldTradeWork *wk) {
    CellActorSetup setup;

    setup.x = sTitleCursorPosition[wk->titleCursorPosition].x;
    setup.y = sTitleCursorPosition[wk->titleCursorPosition].y;
    setup.sequence = 0;
    setup.priority = 0;
    setup.bgPriority = 1;
    wk->cursorActor = CellActor_Create(
        wk->cellActorUnit, wk->cellActorResource[WT_CELL_ACTOR_RESOURCE_MAIN2][WT_CELL_ACTOR_RESOURCE_CHAR],
        wk->cellActorResource[WT_CELL_ACTOR_RESOURCE_MAIN][WT_CELL_ACTOR_RESOURCE_PLTT],
        wk->cellActorResource[WT_CELL_ACTOR_RESOURCE_MAIN2][WT_CELL_ACTOR_RESOURCE_CELL], &setup, 0, HEAPID_WORLDTRADE);
    CellActor_SetAutoAnim(wk->cursorActor, TRUE);
    CellActor_SetSequence(wk->cursorActor, 0);
    // The cursor only shows while the keys are used
    if (GCTX_HIDIsUsingTouch() == TRUE) {
        CellActor_SetVisible(wk->cursorActor, FALSE);
    } else {
        CellActor_SetSequence(wk->cursorActor, 0);
        CellActor_SetVisible(wk->cursorActor, TRUE);
    }
    GFL_NetSetIconScreen(FALSE, HEAPID_WORLDTRADE);
}

static void Title_DelCellActor(WorldTradeWork *wk) {
    CellActor_Delete(wk->cursorActor);
}

static void Title_BmpWindowInit(WorldTradeWork *wk) {
    int i;

    wk->titleWindow = BmpWindow_CreateDynamic(1, 2, 1, 28, 2, 1, TRUE);
    GFL_BitmapFill(BmpWindow_GetBitmap(wk->titleWindow), 10);
    BmpWindow_TransferNow(wk->titleWindow);
    WorldTrade_PrintColor(wk->titleWindow, 0, wk->titleString, 0, 2, 0, 0x35ca, &wk->print);

    for (i = 0; i < 3; i++) {
        wk->menuWin[i] = BmpWindow_CreateDynamic(1, 9, i * 5 + 6, 15, 2, 1, TRUE);
        GFL_BitmapFill(BmpWindow_GetBitmap(wk->menuWin[i]), 1);
        BmpWindow_TransferNow(wk->menuWin[i]);
    }

    wk->msgWin = BmpWindow_CreateDynamic(0, 2, 21, 27, 2, 13, TRUE);
    GFL_BitmapFill(BmpWindow_GetBitmap(wk->msgWin), 15);
    wk->talkWindow = BmpWindow_CreateDynamic(0, 2, 19, 27, 4, 13, TRUE);
    GFL_BitmapFill(BmpWindow_GetBitmap(wk->talkWindow), 15);
}

static void Title_BmpWindowDelete(WorldTradeWork *wk) {
    int i;

    WorldTrade_PrintClear(&wk->print);
    BmpWindow_Free(wk->explainWindow);
    BmpWindow_Free(wk->talkWindow);
    BmpWindow_Free(wk->msgWin);
    for (i = 0; i < 3; i++) {
        BmpWindow_Free(wk->menuWin[i]);
    }
    BmpWindow_Free(wk->titleWindow);
}

static void Title_InitWork(WorldTradeWork *wk) {
    wk->talkString = GFL_StringBufCreate(180, HEAPID_WORLDTRADE);
    wk->titleString = GFL_MessageDataLoadStringBufferNew(wk->messageManager, 0x2d);
}

static void Title_FreeWork(WorldTradeWork *wk) {
    GFL_StringBufFree(wk->talkString);
    GFL_StringBufFree(wk->titleString);
}

// Waits for the player's walk, then checks the server for a trade of the deposited Pokémon
static int Title_SubSequenceOpening(WorldTradeWork *wk) {
    if (wk->demoEnd) {
        GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_BG0, FALSE);
        GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_BG1, FALSE);
        GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_BG2, FALSE);
        WorldTrade_SubProcessChange(wk, WORLDTRADE_UPLOAD, WT_MODE_SERVER_CHECK);
        wk->subReturnProcess = WORLDTRADE_TITLE;
        wk->subprocessSequence = TITLE_SEQUENCE_END;
    }
    return WT_SEQUENCE_MAIN;
}

static int Title_SubSequenceOpeningMessage(WorldTradeWork *wk) {
    WorldTrade_SetNextSequence(wk, TITLE_SEQUENCE_MES_WAIT, TITLE_SEQUENCE_OPENING_FADE);
    return WT_SEQUENCE_MAIN;
}

static int Title_SubSequenceOpeningFade(WorldTradeWork *wk) {
    GFL_WipeSet(WIPE_MODE_MAIN, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, 0, 6, 1, HEAPID_WORLDTRADE);
    wk->subprocessSequence = TITLE_SEQUENCE_OPENING_FADE_WAIT;
    return WT_SEQUENCE_MAIN;
}

static int Title_SubSequenceOpeningFadeWait(WorldTradeWork *wk) {
    if (GFL_WipeIsFinished()) {
        wk->subprocessSequence = TITLE_SEQUENCE_START;
    }
    return WT_SEQUENCE_MAIN;
}

static int Title_SubSequenceOpeningWait(WorldTradeWork *wk) {
    if (GFL_WipeIsFinished()) {
        wk->subprocessSequence = TITLE_SEQUENCE_START;
    }
    return WT_SEQUENCE_MAIN;
}

static int Title_SubSequenceStart(WorldTradeWork *wk) {
    Title_MessagePrint(wk, 4, 1, 0, 0xf0f);
    WorldTrade_SetNextSequence(wk, TITLE_SEQUENCE_MES_WAIT, TITLE_SEQUENCE_MAIN);
    CellActor_SetAutoAnim(wk->cursorActor, TRUE);
    WorldTrade_BoxPokemonNumberGetStart(wk);
    return WT_SEQUENCE_MAIN;
}

static const TouchRect sTitleTouchRects[] = {
    { 40, 71, 24, 231 },
    { 80, 111, 24, 231 },
    { 120, 151, 24, 231 },
    { TOUCH_RECT_END },
};

static int Title_TouchPanelFunction(WorldTradeWork *wk) {
    return GFL_HIDGetTouchPressedRect(sTitleTouchRects);
}

static void Title_DecideFunction(WorldTradeWork *wk, int decide) {
    switch (decide) {
    case TITLE_MENU_DEPOSIT:
        if (wk->depositFlag == 0) {
            WorldTrade_SubProcessChange(wk, WORLDTRADE_MYBOX, WT_MODE_DEPOSIT_SELECT);
            wk->subprocessSequence = TITLE_SEQUENCE_END;
        } else if (wk->serverWaitTime == 0) {
            // Checks the server, then waits a minute before it may again
            WorldTrade_SubProcessChange(wk, WORLDTRADE_UPLOAD, WT_MODE_SERVER_CHECK);
            wk->subReturnProcess = WORLDTRADE_MY_POKEMON;
            wk->subprocessSequence = TITLE_SEQUENCE_END;
            wk->serverWaitTime = 60 * 60;
        } else {
            Title_MessagePrint(wk, 40, 1, 0, 0xf0f);
            WorldTrade_SetNextSequence(wk, TITLE_SEQUENCE_MES_1MIN_WAIT, TITLE_SEQUENCE_START);
            GFL_SoundSEPlay(SEQ_SE_BEEP);
            wk->wait = 0;
        }
        break;
    case TITLE_MENU_SEARCH:
        wk->subLcdTouchOK = 0;
        WorldTrade_SubProcessChange(wk, WORLDTRADE_SEARCH, WT_MODE_SEARCH_FROM_TITLE);
        wk->subprocessSequence = TITLE_SEQUENCE_END;
        break;
    case TITLE_MENU_EXIT:
        Title_TalkPrint(wk, 7, WorldTrade_GetTalkSpeed(wk), 0, 0xf0f);
        WorldTrade_SetNextSequence(wk, TITLE_SEQUENCE_MES_WAIT, TITLE_SEQUENCE_YESNO);
        break;
    }
}

static int Title_SubSequenceMain(WorldTradeWork *wk) {
    int touch = Title_TouchPanelFunction(wk);

    if (touch != TOUCH_RECT_NONE) {
        wk->titleCursorPosition = touch;
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        WorldTrade_CellActor_PositionChange(wk->cursorActor, sTitleCursorPosition[wk->titleCursorPosition].x,
                                            sTitleCursorPosition[wk->titleCursorPosition].y);
        CellActor_SetVisible(wk->cursorActor, TRUE);
        CellActor_SetSequence(wk->cursorActor, 1);
        wk->subprocessSequence = TITLE_SEQUENCE_CURSOR_ANIM_WAIT;
        GCTX_HIDSetUsingTouch(TRUE);
        if (wk->titleCursorPosition == TITLE_MENU_EXIT) {
            GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        } else {
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        }
        return WT_SEQUENCE_MAIN;
    }

    // A key in touch mode only shows the cursor
    if (GCTX_HIDGetPressedKeys() && GCTX_HIDIsUsingTouch() == TRUE) {
        CellActor_SetVisible(wk->cursorActor, TRUE);
        GCTX_HIDSetUsingTouch(FALSE);
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        return WT_SEQUENCE_MAIN;
    }

    if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_B) {
        wk->titleCursorPosition = TITLE_MENU_EXIT;
        WorldTrade_CellActor_PositionChange(wk->cursorActor, sTitleCursorPosition[wk->titleCursorPosition].x,
                                            sTitleCursorPosition[wk->titleCursorPosition].y);
        CellActor_SetVisible(wk->cursorActor, TRUE);
        CellActor_SetSequence(wk->cursorActor, 1);
        wk->subprocessSequence = TITLE_SEQUENCE_CURSOR_ANIM_WAIT;
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
    } else if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_A) {
        CellActor_SetVisible(wk->cursorActor, TRUE);
        CellActor_SetSequence(wk->cursorActor, 1);
        wk->subprocessSequence = TITLE_SEQUENCE_CURSOR_ANIM_WAIT;
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
    } else if (GCTX_HIDGetPressedKeys() & PAD_KEY_UP) {
        if (wk->titleCursorPosition != 0) {
            wk->titleCursorPosition--;
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            CellActor_SetVisible(wk->cursorActor, TRUE);
            CellActor_RestartAnim(wk->cursorActor);
            WorldTrade_CellActor_PositionChange(wk->cursorActor, sTitleCursorPosition[wk->titleCursorPosition].x,
                                                sTitleCursorPosition[wk->titleCursorPosition].y);
        }
    } else if (GCTX_HIDGetPressedKeys() & PAD_KEY_DOWN) {
        if (wk->titleCursorPosition < 2) {
            wk->titleCursorPosition++;
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            CellActor_SetVisible(wk->cursorActor, TRUE);
            CellActor_RestartAnim(wk->cursorActor);
            WorldTrade_CellActor_PositionChange(wk->cursorActor, sTitleCursorPosition[wk->titleCursorPosition].x,
                                                sTitleCursorPosition[wk->titleCursorPosition].y);
        }
    }
    return WT_SEQUENCE_MAIN;
}

static int Title_SubSequenceEndDemo(WorldTradeWork *wk) {
    WorldTrade_ReturnHeroDemo(wk);
    wk->subprocessSequence = TITLE_SEQUENCE_END_DEMO_WAIT;
    wk->demoEnd = 0;
    return WT_SEQUENCE_MAIN;
}

static int Title_SubSequenceEndDemoWait(WorldTradeWork *wk) {
    if (wk->demoEnd) {
        wk->subprocessSequence = TITLE_SEQUENCE_END;
    }
    return WT_SEQUENCE_MAIN;
}

static int Title_SubSequenceEnd(WorldTradeWork *wk) {
    if (wk->subNextProcess == WORLDTRADE_ENTER) {
        GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, 0, 6, 1, HEAPID_WORLDTRADE);
    } else {
        GFL_WipeSet(WIPE_MODE_MAIN, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, 0, 6, 1, HEAPID_WORLDTRADE);
    }
    wk->subprocessSequence = TITLE_SEQUENCE_OPENING;
    return WT_SEQUENCE_FADEOUT;
}

static int Title_SubSequenceYesNumber(WorldTradeWork *wk) {
    WorldTrade_TouchWindowYesNoMake(wk, 18, 0x102, 3, TRUE);
    wk->subprocessSequence = TITLE_SEQUENCE_YESNO_SELECT;
    return WT_SEQUENCE_MAIN;
}

static inline void Title_ClearWindow(BmpWin *win) {
    BmpWindow_ClearScreen(win);
    GFL_BGSystemQueueScriptLoad(BmpWindow_GetBGIndex(win));
}

static int Title_SubSequenceYesNoSelect(WorldTradeWork *wk) {
    u32 ret = WorldTrade_TouchSwMain(wk);

    if (ret == WT_YESNO_YES) {
        // Leaves the station
        WorldTrade_TouchWindowYesNoDel(wk);
        BmpWindow_ClearFrame(wk->talkWindow, 2);
        Title_ClearWindow(wk->talkWindow);
        Title_ClearWindow(wk->explainWindow);
        GFL_BGSystemSetBGEnabled(6, FALSE);
        CellActor_SetVisible(wk->promptDsActor, FALSE);
        WorldTrade_SubProcessChange(wk, WORLDTRADE_ENTER, WT_MODE_LOGOUT);
        wk->subprocessSequence = TITLE_SEQUENCE_END_DEMO;
    } else if (ret == WT_YESNO_NUMBER) {
        WorldTrade_TouchWindowYesNoDel(wk);
        BmpWindow_ClearFrame(wk->talkWindow, 2);
        Title_ClearWindow(wk->talkWindow);
        CellActor_SetAutoAnim(wk->cursorActor, TRUE);
        wk->subprocessSequence = TITLE_SEQUENCE_START;
        CellActor_SetVisible(wk->cursorActor, TRUE);
    }
    return WT_SEQUENCE_MAIN;
}

static int Title_SubSequenceCursorAnimWait(WorldTradeWork *wk) {
    if (!CellActor_IsAnimActive(wk->cursorActor)) {
        CellActor_SetSequence(wk->cursorActor, 0);
        if (GCTX_HIDIsUsingTouch() == TRUE) {
            CellActor_SetVisible(wk->cursorActor, FALSE);
        } else {
            CellActor_SetVisible(wk->cursorActor, TRUE);
        }
        Title_DecideFunction(wk, wk->titleCursorPosition);
    }
    return WT_SEQUENCE_MAIN;
}

static int Title_SubSequenceMessageWait(WorldTradeWork *wk) {
    if (!WorldTrade_PrintIsBusy(&wk->print)) {
        wk->subprocessSequence = wk->subprocessNextSequence;
    }
    return WT_SEQUENCE_MAIN;
}

static int Title_SubSequenceMessage1MinWait(WorldTradeWork *wk) {
    if (!WorldTrade_PrintIsBusy(&wk->print)) {
        wk->wait++;
        if (wk->wait > 45) {
            wk->wait = 0;
            wk->subprocessSequence = wk->subprocessNextSequence;
        }
    }
    return WT_SEQUENCE_MAIN;
}

// The choices' texts, without and with a Pokémon deposited
static const u32 sTitleMenuMessageTable[][3] = {
    { 0x2f, 0x30, 0x31 },
    { 0x2e, 0x30, 0x31 },
};

static void Title_MenuPrint(WorldTradeWork *wk) {
    const u32 *msgs = sTitleMenuMessageTable[wk->depositFlag];
    int i;

    for (i = 0; i < 3; i++) {
        GFL_BitmapFill(BmpWindow_GetBitmap(wk->menuWin[i]), 1);
        Title_BmpWindowPrint(wk->menuWin[i], wk->messageManager, 0, msgs[i], 0, &wk->print, 0x3dc1);
    }
}

static void Title_MessagePrint(WorldTradeWork *wk, int messageNumber, int wait, int flag, u16 dat) {
    GFL_MessageDataLoadStringBuffer(wk->messageManager, messageNumber, wk->talkString);
    GFL_BitmapFill(BmpWindow_GetBitmap(wk->msgWin), 15);
    BmpWindow_TransferNow(wk->msgWin);
    BmpWindow_DrawFrame(wk->msgWin, 0, 1, 14);
    WorldTrade_Print(wk->msgWin, 0, wk->talkString, 0, 0, &wk->print);
}

static void Title_TalkPrint(WorldTradeWork *wk, int messageNumber, int wait, int flag, u16 dat) {
    GFL_MessageDataLoadStringBuffer(wk->messageManager, messageNumber, wk->talkString);
    GFL_BitmapFill(BmpWindow_GetBitmap(wk->talkWindow), 15);
    BmpWindow_DrawFrame(wk->talkWindow, 0, 1, 14);
    WorldTrade_Print(wk->talkWindow, 0, wk->talkString, 0, 0, &wk->print);
    BmpWindow_TransferNow(wk->talkWindow);
}

static void Title_BmpWindowPrint(BmpWin *win, MsgData *messageManager, int font, int messageNumber, u16 dat,
                                 WorldTradePrint *print, u16 color) {
    StrBuf *str = GFL_MessageDataLoadStringBufferNew(messageManager, messageNumber);

    WorldTrade_PrintColor(win, font, str, 0, 0, 0, color, print);
    GFL_StringBufFree(str);
}

void WorldTrade_SubLcdBgGraphicSet(WorldTradeWork *wk) {
    if (wk->subLcdBgInit == 1 && wk->subLcdBgKeep == 0) {
        ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_WORLDTRADE, HEAPID_WORLDTRADE);

        GFL_G2DIOLoadArcNCLR(arc, 4, 4, 0x160, 0x160, 0xa0, HEAPID_WORLDTRADE);
        GFL_BGSystemLoadArcNCGRStatic(arc, 14, 5, 0, 0x1c00, FALSE, HEAPID_WORLDTRADE);
        GFL_G2DIOLoadNSCRAsync(arc, 33, 5, 0, 0, 0, FALSE, HEAPID_WORLDTRADE);
        GFL_ArcToolFree(arc);
        GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, 4, 0x20, 0x20, HEAPID_WORLDTRADE);
    }
}

void WorldTrade_SubLcdWindowGraphicSet(WorldTradeWork *wk) {
    if (wk->subLcdBgInit == 1 && wk->subLcdBgKeep == 0) {
        ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_WORLDTRADE, HEAPID_WORLDTRADE);

        GFL_G2DIOLoadArcNCLRDefault(arc, 5, 4, 0, 0x20, HEAPID_WORLDTRADE);
        GFL_BGSystemLoadArcNCGRStatic(arc, 15, 6, 0, 0, FALSE, HEAPID_WORLDTRADE);
        GFL_G2DIOLoadNSCRAsync(arc, 34, 6, 0, 0, 0, FALSE, HEAPID_WORLDTRADE);
        GFL_ArcToolFree(arc);
    }
    CellActor_SetVisible(wk->promptDsActor, TRUE);
}

void WorldTrade_SubLcdExplainPut(WorldTradeWork *wk, int explain) {
    wk->explainWindow = BmpWindow_CreateDynamic(4, 12, 19, 18, 4, 1, TRUE);
    GFL_BitmapFill(BmpWindow_GetBitmap(wk->explainWindow), 0);
    WorldTrade_ExplainPrint(wk->explainWindow, wk->messageManager, explain, &wk->print);
    BmpWindow_Transfer(wk->explainWindow);
}
