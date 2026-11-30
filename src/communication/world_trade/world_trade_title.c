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
static void Title_DemoBgSet(WorldTradeWork *work);
static void Title_BgGraphicSet(WorldTradeWork *work);
static void Title_SetCellActor(WorldTradeWork *work);
static void Title_DelCellActor(WorldTradeWork *work);
static void Title_BmpWindowInit(WorldTradeWork *work);
static void Title_BmpWindowDelete(WorldTradeWork *work);
static void Title_InitWork(WorldTradeWork *work);
static void Title_FreeWork(WorldTradeWork *work);
static int Title_SubSequenceOpening(WorldTradeWork *work);
static int Title_SubSequenceOpeningMessage(WorldTradeWork *work);
static int Title_SubSequenceOpeningFade(WorldTradeWork *work);
static int Title_SubSequenceOpeningFadeWait(WorldTradeWork *work);
static int Title_SubSequenceOpeningWait(WorldTradeWork *work);
static int Title_SubSequenceStart(WorldTradeWork *work);
static int Title_TouchPanelFunction(WorldTradeWork *work);
static void Title_DecideFunction(WorldTradeWork *work, int decide);
static int Title_SubSequenceMain(WorldTradeWork *work);
static int Title_SubSequenceEndDemo(WorldTradeWork *work);
static int Title_SubSequenceEndDemoWait(WorldTradeWork *work);
static int Title_SubSequenceEnd(WorldTradeWork *work);
static int Title_SubSequenceYesNumber(WorldTradeWork *work);
static int Title_SubSequenceYesNoSelect(WorldTradeWork *work);
static int Title_SubSequenceCursorAnimWait(WorldTradeWork *work);
static int Title_SubSequenceMessageWait(WorldTradeWork *work);
static int Title_SubSequenceMessage1MinWait(WorldTradeWork *work);
static void Title_MenuPrint(WorldTradeWork *work);
static void Title_MessagePrint(WorldTradeWork *work, int messageNumber, int wait, int flag, u16 data);
static void Title_TalkPrint(WorldTradeWork *work, int messageNumber, int wait, int flag, u16 data);
static void Title_BmpWindowPrint(BmpWindow *win, MessageData *messageManager, int font, int messageNumber, u16 data,
                                 WorldTradePrint *print, u16 color);

static int (*sTitleSubSequenceTable[])(WorldTradeWork *work) = {
    Title_SubSequenceOpening,        Title_SubSequenceOpeningMessage,
    Title_SubSequenceOpeningFade,    Title_SubSequenceOpeningFadeWait,
    Title_SubSequenceOpeningWait,    Title_SubSequenceStart,
    Title_SubSequenceMain,           Title_SubSequenceEndDemo,
    Title_SubSequenceEndDemoWait,    Title_SubSequenceEnd,
    Title_SubSequenceMessageWait,    Title_SubSequenceMessage1MinWait,
    Title_SubSequenceYesNumber,      Title_SubSequenceYesNoSelect,
    Title_SubSequenceCursorAnimWait,
};

int WorldTrade_Title_Init(WorldTradeWork *work, int seq) {
    Title_InitWork(work);
    GX_SetDispSelect(GX_DISP_SELECT_SUB_MAIN);
    Title_BgInit();
    Title_BgGraphicSet(work);
    Title_BmpWindowInit(work);
    WorldTrade_SubLcdBgInit(work, 0, FALSE);
    WorldTrade_SubLcdBgGraphicSet(work);
    if (work->openingFlag == 0) {
        GFL_BGSystemSetBGEnabled(4, FALSE);
    } else {
        WorldTrade_SubLcdWindowGraphicSet(work);
        GFL_BGSystemSetBGEnabled(4, TRUE);
    }
    WorldTrade_SubLcdExplainPut(work, 0);
    work->subLcdBgKeep = 0;
    Title_SetCellActor(work);
    WorldTrade_WifiIconAdd(work);
    Title_MenuPrint(work);

    if (work->openingFlag == 0) {
        // The first visit walks the player into the trade room
        Title_DemoBgSet(work);
        GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, 0, 6, 1, HEAPID_WORLD_TRADE);
        work->subprocessSequence = TITLE_SEQUENCE_OPENING;
        work->openingFlag = 1;
        WorldTrade_HeroDemo(work);
    } else {
        if (work->subOutFlag == 1 && GXS_GetMasterBrightness() != 0) {
            WorldTrade_SetPartnerExchangePosition(work);
            GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, 0, 6, 1, HEAPID_WORLD_TRADE);
        } else {
            GFL_WipeSet(WIPE_MODE_MAIN, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, 0, 6, 1, HEAPID_WORLD_TRADE);
        }
        work->subprocessSequence = TITLE_SEQUENCE_START;
    }
    work->subOutFlag = 0;
    WorldTrade_SubLcdMatchObjHide(work);
    return WT_SEQUENCE_FADEIN;
}

int WorldTrade_Title_Main(WorldTradeWork *work, int seq) {
    return sTitleSubSequenceTable[work->subprocessSequence](work);
}

int WorldTrade_Title_End(WorldTradeWork *work, int seq) {
    Title_DelCellActor(work);
    Title_FreeWork(work);
    Title_BmpWindowDelete(work);
    Title_BgExit();
    // The search and box screens keep the trade room
    if (work->subNextProcess == WORLD_TRADE_SEARCH || work->subNextProcess == WORLD_TRADE_MY_BOX) {
        work->subLcdBgKeep = 1;
    }
    WorldTrade_SubLcdBgExit(work);
    CellActor_SetVisible(work->promptDsActor, FALSE);
    WorldTrade_SubProcessUpdate(work);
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
    GFL_BGSystemClearCharCore(0, 32, 0, HEAPID_WORLD_TRADE);
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_OBJ, TRUE);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_OBJ, TRUE);
}

void WorldTrade_SubLcdBgInit(WorldTradeWork *work, int bg1YOffset, BOOL bg2NoClear) {
    if (work->subLcdBgInit == 0) {
        work->subLcdBgInit = 1;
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
        GFL_BGSystemClearCharCore(4, 32, 0, HEAPID_WORLD_TRADE);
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

void WorldTrade_SubLcdBgExit(WorldTradeWork *work) {
    if (work->subLcdBgInit == 1 && work->subLcdBgKeep == 0) {
        work->subLcdBgInit = 0;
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
static void Title_DemoBgSet(WorldTradeWork *work) {
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_BG0, FALSE);
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_BG1, FALSE);
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_BG2, FALSE);
    CellActor_SetVisible(work->cursorActor, FALSE);
}

static void Title_BgGraphicSet(WorldTradeWork *work) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_WORLDTRADE, HEAPID_WORLD_TRADE);

    GFL_G2DIOLoadArcNCLRDefault(arc, 3, 0, 0, 0x60, HEAPID_WORLD_TRADE);
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, 0, 0x1a0, 0x20, HEAPID_WORLD_TRADE);
    LoadSystemMessageBox(0, 1, 14, 0, HEAPID_WORLD_TRADE);
    LoadSystemMessageBox(0, 31, 11, 0, HEAPID_WORLD_TRADE);
    GFL_BGSystemLoadArcNCGRStatic(arc, 13, 1, 0, 0, TRUE, HEAPID_WORLD_TRADE);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 32, 1, 0, 0x600, TRUE, HEAPID_WORLD_TRADE);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 31, 2, 0, 0x600, TRUE, HEAPID_WORLD_TRADE);
    GFL_ArcToolFree(arc);
}

// Where the cursor sits on each choice
static const TitleCursorPosition sTitleCursorPosition[] = {
    { 128, 56 },
    { 128, 96 },
    { 128, 136 },
};

static void Title_SetCellActor(WorldTradeWork *work) {
    CellActorSetup setup;

    setup.x = sTitleCursorPosition[work->titleCursorPosition].x;
    setup.y = sTitleCursorPosition[work->titleCursorPosition].y;
    setup.sequence = 0;
    setup.priority = 0;
    setup.bgPriority = 1;
    work->cursorActor = CellActor_Create(
        work->cellActorUnit, work->cellActorResource[WT_CELL_ACTOR_RESOURCE_MAIN2][WT_CELL_ACTOR_RESOURCE_CHAR],
        work->cellActorResource[WT_CELL_ACTOR_RESOURCE_MAIN][WT_CELL_ACTOR_RESOURCE_PLTT],
        work->cellActorResource[WT_CELL_ACTOR_RESOURCE_MAIN2][WT_CELL_ACTOR_RESOURCE_CELL], &setup, 0,
        HEAPID_WORLD_TRADE);
    CellActor_SetAutoAnim(work->cursorActor, TRUE);
    CellActor_SetSequence(work->cursorActor, 0);
    // The cursor only shows while the keys are used
    if (GCTX_HIDIsUsingTouch() == TRUE) {
        CellActor_SetVisible(work->cursorActor, FALSE);
    } else {
        CellActor_SetSequence(work->cursorActor, 0);
        CellActor_SetVisible(work->cursorActor, TRUE);
    }
    GFL_NetSetIconScreen(FALSE, HEAPID_WORLD_TRADE);
}

static void Title_DelCellActor(WorldTradeWork *work) {
    CellActor_Delete(work->cursorActor);
}

static void Title_BmpWindowInit(WorldTradeWork *work) {
    int i;

    work->titleWindow = BmpWindow_CreateDynamic(1, 2, 1, 28, 2, 1, TRUE);
    GFL_BitmapFill(BmpWindow_GetBitmap(work->titleWindow), 10);
    BmpWindow_TransferNow(work->titleWindow);
    WorldTrade_PrintColor(work->titleWindow, 0, work->titleString, 0, 2, 0, 0x35ca, &work->print);

    for (i = 0; i < 3; i++) {
        work->menuWindow[i] = BmpWindow_CreateDynamic(1, 9, i * 5 + 6, 15, 2, 1, TRUE);
        GFL_BitmapFill(BmpWindow_GetBitmap(work->menuWindow[i]), 1);
        BmpWindow_TransferNow(work->menuWindow[i]);
    }

    work->messageWindow = BmpWindow_CreateDynamic(0, 2, 21, 27, 2, 13, TRUE);
    GFL_BitmapFill(BmpWindow_GetBitmap(work->messageWindow), 15);
    work->talkWindow = BmpWindow_CreateDynamic(0, 2, 19, 27, 4, 13, TRUE);
    GFL_BitmapFill(BmpWindow_GetBitmap(work->talkWindow), 15);
}

static void Title_BmpWindowDelete(WorldTradeWork *work) {
    int i;

    WorldTrade_PrintClear(&work->print);
    BmpWindow_Free(work->explainWindow);
    BmpWindow_Free(work->talkWindow);
    BmpWindow_Free(work->messageWindow);
    for (i = 0; i < 3; i++) {
        BmpWindow_Free(work->menuWindow[i]);
    }
    BmpWindow_Free(work->titleWindow);
}

static void Title_InitWork(WorldTradeWork *work) {
    work->talkString = GFL_StringBufCreate(180, HEAPID_WORLD_TRADE);
    work->titleString = GFL_MessageDataLoadStringBufferNew(work->messageManager, 0x2d);
}

static void Title_FreeWork(WorldTradeWork *work) {
    GFL_StringBufFree(work->talkString);
    GFL_StringBufFree(work->titleString);
}

// Waits for the player's walk, then checks the server for a trade of the deposited Pokémon
static int Title_SubSequenceOpening(WorldTradeWork *work) {
    if (work->demoEnd) {
        GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_BG0, FALSE);
        GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_BG1, FALSE);
        GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_BG2, FALSE);
        WorldTrade_SubProcessChange(work, WORLD_TRADE_UPLOAD, WT_MODE_SERVER_CHECK);
        work->subReturnProcess = WORLD_TRADE_TITLE;
        work->subprocessSequence = TITLE_SEQUENCE_END;
    }
    return WT_SEQUENCE_MAIN;
}

static int Title_SubSequenceOpeningMessage(WorldTradeWork *work) {
    WorldTrade_SetNextSequence(work, TITLE_SEQUENCE_MES_WAIT, TITLE_SEQUENCE_OPENING_FADE);
    return WT_SEQUENCE_MAIN;
}

static int Title_SubSequenceOpeningFade(WorldTradeWork *work) {
    GFL_WipeSet(WIPE_MODE_MAIN, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, 0, 6, 1, HEAPID_WORLD_TRADE);
    work->subprocessSequence = TITLE_SEQUENCE_OPENING_FADE_WAIT;
    return WT_SEQUENCE_MAIN;
}

static int Title_SubSequenceOpeningFadeWait(WorldTradeWork *work) {
    if (GFL_WipeIsFinished()) {
        work->subprocessSequence = TITLE_SEQUENCE_START;
    }
    return WT_SEQUENCE_MAIN;
}

static int Title_SubSequenceOpeningWait(WorldTradeWork *work) {
    if (GFL_WipeIsFinished()) {
        work->subprocessSequence = TITLE_SEQUENCE_START;
    }
    return WT_SEQUENCE_MAIN;
}

static int Title_SubSequenceStart(WorldTradeWork *work) {
    Title_MessagePrint(work, 4, 1, 0, 0xf0f);
    WorldTrade_SetNextSequence(work, TITLE_SEQUENCE_MES_WAIT, TITLE_SEQUENCE_MAIN);
    CellActor_SetAutoAnim(work->cursorActor, TRUE);
    WorldTrade_BoxPokemonNumberGetStart(work);
    return WT_SEQUENCE_MAIN;
}

static const TouchRect sTitleTouchRects[] = {
    { 40, 71, 24, 231 },
    { 80, 111, 24, 231 },
    { 120, 151, 24, 231 },
    { TOUCH_RECT_END },
};

static int Title_TouchPanelFunction(WorldTradeWork *work) {
    return GFL_HIDGetTouchPressedRect(sTitleTouchRects);
}

static void Title_DecideFunction(WorldTradeWork *work, int decide) {
    switch (decide) {
    case TITLE_MENU_DEPOSIT:
        if (work->depositFlag == 0) {
            WorldTrade_SubProcessChange(work, WORLD_TRADE_MY_BOX, WT_MODE_DEPOSIT_SELECT);
            work->subprocessSequence = TITLE_SEQUENCE_END;
        } else if (work->serverWaitTime == 0) {
            // Checks the server, then waits a minute before it may again
            WorldTrade_SubProcessChange(work, WORLD_TRADE_UPLOAD, WT_MODE_SERVER_CHECK);
            work->subReturnProcess = WORLD_TRADE_MY_POKEMON;
            work->subprocessSequence = TITLE_SEQUENCE_END;
            work->serverWaitTime = 60 * 60;
        } else {
            Title_MessagePrint(work, 40, 1, 0, 0xf0f);
            WorldTrade_SetNextSequence(work, TITLE_SEQUENCE_MES_1MIN_WAIT, TITLE_SEQUENCE_START);
            GFL_SoundSEPlay(SEQ_SE_BEEP);
            work->wait = 0;
        }
        break;
    case TITLE_MENU_SEARCH:
        work->subLcdTouchOK = 0;
        WorldTrade_SubProcessChange(work, WORLD_TRADE_SEARCH, WT_MODE_SEARCH_FROM_TITLE);
        work->subprocessSequence = TITLE_SEQUENCE_END;
        break;
    case TITLE_MENU_EXIT:
        Title_TalkPrint(work, 7, WorldTrade_GetTalkSpeed(work), 0, 0xf0f);
        WorldTrade_SetNextSequence(work, TITLE_SEQUENCE_MES_WAIT, TITLE_SEQUENCE_YESNO);
        break;
    }
}

static int Title_SubSequenceMain(WorldTradeWork *work) {
    int touch = Title_TouchPanelFunction(work);

    if (touch != TOUCH_RECT_NONE) {
        work->titleCursorPosition = touch;
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        WorldTrade_CellActor_PositionChange(work->cursorActor, sTitleCursorPosition[work->titleCursorPosition].x,
                                            sTitleCursorPosition[work->titleCursorPosition].y);
        CellActor_SetVisible(work->cursorActor, TRUE);
        CellActor_SetSequence(work->cursorActor, 1);
        work->subprocessSequence = TITLE_SEQUENCE_CURSOR_ANIM_WAIT;
        GCTX_HIDSetUsingTouch(TRUE);
        if (work->titleCursorPosition == TITLE_MENU_EXIT) {
            GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        } else {
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        }
        return WT_SEQUENCE_MAIN;
    }

    // A key in touch mode only shows the cursor
    if (GCTX_HIDGetPressedKeys() && GCTX_HIDIsUsingTouch() == TRUE) {
        CellActor_SetVisible(work->cursorActor, TRUE);
        GCTX_HIDSetUsingTouch(FALSE);
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        return WT_SEQUENCE_MAIN;
    }

    if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_B) {
        work->titleCursorPosition = TITLE_MENU_EXIT;
        WorldTrade_CellActor_PositionChange(work->cursorActor, sTitleCursorPosition[work->titleCursorPosition].x,
                                            sTitleCursorPosition[work->titleCursorPosition].y);
        CellActor_SetVisible(work->cursorActor, TRUE);
        CellActor_SetSequence(work->cursorActor, 1);
        work->subprocessSequence = TITLE_SEQUENCE_CURSOR_ANIM_WAIT;
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
    } else if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_A) {
        CellActor_SetVisible(work->cursorActor, TRUE);
        CellActor_SetSequence(work->cursorActor, 1);
        work->subprocessSequence = TITLE_SEQUENCE_CURSOR_ANIM_WAIT;
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
    } else if (GCTX_HIDGetPressedKeys() & PAD_KEY_UP) {
        if (work->titleCursorPosition != 0) {
            work->titleCursorPosition--;
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            CellActor_SetVisible(work->cursorActor, TRUE);
            CellActor_RestartAnim(work->cursorActor);
            WorldTrade_CellActor_PositionChange(work->cursorActor, sTitleCursorPosition[work->titleCursorPosition].x,
                                                sTitleCursorPosition[work->titleCursorPosition].y);
        }
    } else if (GCTX_HIDGetPressedKeys() & PAD_KEY_DOWN) {
        if (work->titleCursorPosition < 2) {
            work->titleCursorPosition++;
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            CellActor_SetVisible(work->cursorActor, TRUE);
            CellActor_RestartAnim(work->cursorActor);
            WorldTrade_CellActor_PositionChange(work->cursorActor, sTitleCursorPosition[work->titleCursorPosition].x,
                                                sTitleCursorPosition[work->titleCursorPosition].y);
        }
    }
    return WT_SEQUENCE_MAIN;
}

static int Title_SubSequenceEndDemo(WorldTradeWork *work) {
    WorldTrade_ReturnHeroDemo(work);
    work->subprocessSequence = TITLE_SEQUENCE_END_DEMO_WAIT;
    work->demoEnd = 0;
    return WT_SEQUENCE_MAIN;
}

static int Title_SubSequenceEndDemoWait(WorldTradeWork *work) {
    if (work->demoEnd) {
        work->subprocessSequence = TITLE_SEQUENCE_END;
    }
    return WT_SEQUENCE_MAIN;
}

static int Title_SubSequenceEnd(WorldTradeWork *work) {
    if (work->subNextProcess == WORLD_TRADE_ENTER) {
        GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, 0, 6, 1, HEAPID_WORLD_TRADE);
    } else {
        GFL_WipeSet(WIPE_MODE_MAIN, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, 0, 6, 1, HEAPID_WORLD_TRADE);
    }
    work->subprocessSequence = TITLE_SEQUENCE_OPENING;
    return WT_SEQUENCE_FADEOUT;
}

static int Title_SubSequenceYesNumber(WorldTradeWork *work) {
    WorldTrade_TouchWindowYesNoMake(work, 18, 0x102, 3, TRUE);
    work->subprocessSequence = TITLE_SEQUENCE_YESNO_SELECT;
    return WT_SEQUENCE_MAIN;
}

static inline void Title_ClearWindow(BmpWindow *win) {
    BmpWindow_ClearScreen(win);
    GFL_BGSystemQueueScriptLoad(BmpWindow_GetBGIndex(win));
}

static int Title_SubSequenceYesNoSelect(WorldTradeWork *work) {
    u32 ret = WorldTrade_TouchSwMain(work);

    if (ret == WT_YESNO_YES) {
        // Leaves the station
        WorldTrade_TouchWindowYesNoDel(work);
        BmpWindow_ClearFrame(work->talkWindow, 2);
        Title_ClearWindow(work->talkWindow);
        Title_ClearWindow(work->explainWindow);
        GFL_BGSystemSetBGEnabled(6, FALSE);
        CellActor_SetVisible(work->promptDsActor, FALSE);
        WorldTrade_SubProcessChange(work, WORLD_TRADE_ENTER, WT_MODE_LOGOUT);
        work->subprocessSequence = TITLE_SEQUENCE_END_DEMO;
    } else if (ret == WT_YESNO_COUNT) {
        WorldTrade_TouchWindowYesNoDel(work);
        BmpWindow_ClearFrame(work->talkWindow, 2);
        Title_ClearWindow(work->talkWindow);
        CellActor_SetAutoAnim(work->cursorActor, TRUE);
        work->subprocessSequence = TITLE_SEQUENCE_START;
        CellActor_SetVisible(work->cursorActor, TRUE);
    }
    return WT_SEQUENCE_MAIN;
}

static int Title_SubSequenceCursorAnimWait(WorldTradeWork *work) {
    if (!CellActor_IsAnimActive(work->cursorActor)) {
        CellActor_SetSequence(work->cursorActor, 0);
        if (GCTX_HIDIsUsingTouch() == TRUE) {
            CellActor_SetVisible(work->cursorActor, FALSE);
        } else {
            CellActor_SetVisible(work->cursorActor, TRUE);
        }
        Title_DecideFunction(work, work->titleCursorPosition);
    }
    return WT_SEQUENCE_MAIN;
}

static int Title_SubSequenceMessageWait(WorldTradeWork *work) {
    if (!WorldTrade_PrintIsBusy(&work->print)) {
        work->subprocessSequence = work->subprocessNextSequence;
    }
    return WT_SEQUENCE_MAIN;
}

static int Title_SubSequenceMessage1MinWait(WorldTradeWork *work) {
    if (!WorldTrade_PrintIsBusy(&work->print)) {
        work->wait++;
        if (work->wait > 45) {
            work->wait = 0;
            work->subprocessSequence = work->subprocessNextSequence;
        }
    }
    return WT_SEQUENCE_MAIN;
}

// The choices' texts, without and with a Pokémon deposited
static const u32 sTitleMenuMessageTable[][3] = {
    { 0x2f, 0x30, 0x31 },
    { 0x2e, 0x30, 0x31 },
};

static void Title_MenuPrint(WorldTradeWork *work) {
    const u32 *msgs = sTitleMenuMessageTable[work->depositFlag];
    int i;

    for (i = 0; i < 3; i++) {
        GFL_BitmapFill(BmpWindow_GetBitmap(work->menuWindow[i]), 1);
        Title_BmpWindowPrint(work->menuWindow[i], work->messageManager, 0, msgs[i], 0, &work->print, 0x3dc1);
    }
}

static void Title_MessagePrint(WorldTradeWork *work, int messageNumber, int wait, int flag, u16 data) {
    GFL_MessageDataLoadStringBuffer(work->messageManager, messageNumber, work->talkString);
    GFL_BitmapFill(BmpWindow_GetBitmap(work->messageWindow), 15);
    BmpWindow_TransferNow(work->messageWindow);
    BmpWindow_DrawFrame(work->messageWindow, 0, 1, 14);
    WorldTrade_Print(work->messageWindow, 0, work->talkString, 0, 0, &work->print);
}

static void Title_TalkPrint(WorldTradeWork *work, int messageNumber, int wait, int flag, u16 data) {
    GFL_MessageDataLoadStringBuffer(work->messageManager, messageNumber, work->talkString);
    GFL_BitmapFill(BmpWindow_GetBitmap(work->talkWindow), 15);
    BmpWindow_DrawFrame(work->talkWindow, 0, 1, 14);
    WorldTrade_Print(work->talkWindow, 0, work->talkString, 0, 0, &work->print);
    BmpWindow_TransferNow(work->talkWindow);
}

static void Title_BmpWindowPrint(BmpWindow *win, MessageData *messageManager, int font, int messageNumber, u16 data,
                                 WorldTradePrint *print, u16 color) {
    StringBuf *str = GFL_MessageDataLoadStringBufferNew(messageManager, messageNumber);

    WorldTrade_PrintColor(win, font, str, 0, 0, 0, color, print);
    GFL_StringBufFree(str);
}

void WorldTrade_SubLcdBgGraphicSet(WorldTradeWork *work) {
    if (work->subLcdBgInit == 1 && work->subLcdBgKeep == 0) {
        ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_WORLDTRADE, HEAPID_WORLD_TRADE);

        GFL_G2DIOLoadArcNCLR(arc, 4, 4, 0x160, 0x160, 0xa0, HEAPID_WORLD_TRADE);
        GFL_BGSystemLoadArcNCGRStatic(arc, 14, 5, 0, 0x1c00, FALSE, HEAPID_WORLD_TRADE);
        GFL_G2DIOLoadNSCRAsync(arc, 33, 5, 0, 0, 0, FALSE, HEAPID_WORLD_TRADE);
        GFL_ArcToolFree(arc);
        GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, 4, 0x20, 0x20, HEAPID_WORLD_TRADE);
    }
}

void WorldTrade_SubLcdWindowGraphicSet(WorldTradeWork *work) {
    if (work->subLcdBgInit == 1 && work->subLcdBgKeep == 0) {
        ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_WORLDTRADE, HEAPID_WORLD_TRADE);

        GFL_G2DIOLoadArcNCLRDefault(arc, 5, 4, 0, 0x20, HEAPID_WORLD_TRADE);
        GFL_BGSystemLoadArcNCGRStatic(arc, 15, 6, 0, 0, FALSE, HEAPID_WORLD_TRADE);
        GFL_G2DIOLoadNSCRAsync(arc, 34, 6, 0, 0, 0, FALSE, HEAPID_WORLD_TRADE);
        GFL_ArcToolFree(arc);
    }
    CellActor_SetVisible(work->promptDsActor, TRUE);
}

void WorldTrade_SubLcdExplainPut(WorldTradeWork *work, int explain) {
    work->explainWindow = BmpWindow_CreateDynamic(4, 12, 19, 18, 4, 1, TRUE);
    GFL_BitmapFill(BmpWindow_GetBitmap(work->explainWindow), 0);
    WorldTrade_ExplainPrint(work->explainWindow, work->messageManager, explain, &work->print);
    BmpWindow_Transfer(work->explainWindow);
}
