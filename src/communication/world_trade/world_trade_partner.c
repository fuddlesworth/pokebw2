#include "types.h"
#include "communication/world_trade/world_trade_local.h"
#include "constants/arc.h"
#include "constants/species.h"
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
#include "gfl/net/net_gfl_net.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/gx.h"
#include "nitro/hw.h"
#include "pml/pml_pokemon_party.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_bmp_window_frame.h"
#include "system/ui/ui_wipe.h"
#include "system/ui/ui_word_set.h"

// The Global Trade Station's screen of a Pokémon that a search found, with its trainer, where the player can offer
// a Pokémon for it. The file's name is a guess, as the ROM doesn't give it, and so are the names of its functions

enum {
    PARTNER_SEQUENCE_START,
    PARTNER_SEQUENCE_MAIN,
    PARTNER_SEQUENCE_END,
    PARTNER_SEQUENCE_MESSAGE_WAIT,
    PARTNER_SEQUENCE_YESNO,
    PARTNER_SEQUENCE_YESNO_SELECT,
    PARTNER_SEQUENCE_PAGE_CHANGE,
    PARTNER_SEQUENCE_RETURN_SCREEN1,
    PARTNER_SEQUENCE_EXCHANGE_SCREEN2,
};

// How many windows of information the screen has
#define PARTNER_INFOWIN_NUMBER 16

typedef struct {
    int x;
    int y;
    int w;
    int h;
    int bg;
} PartnerWindowPosition;

static void Partner_BgInit(int subBg1Offset);
static void Partner_BgExit(void);
static void Partner_BgGraphicSet(WorldTradeWork *wk);
static void Partner_SetCellActor(WorldTradeWork *wk);
static void Partner_DelCellActor(WorldTradeWork *wk);
static void Partner_BmpWindowInit(WorldTradeWork *wk);
static void Partner_BmpWindowDelete(WorldTradeWork *wk);
static void Partner_InitWork(WorldTradeWork *wk);
static void Partner_FreeWork(WorldTradeWork *wk);
static int Partner_SubSequenceStart(WorldTradeWork *wk);
static void Partner_DecidePartner(WorldTradeWork *wk, int result);
static int Partner_SubSequenceMain(WorldTradeWork *wk);
static int Partner_SubSequenceEnd(WorldTradeWork *wk);
static int Partner_SubSequenceYesNumber(WorldTradeWork *wk);
static int Partner_SubSequenceYesNoSelect(WorldTradeWork *wk);
static void Partner_ChangePage(WorldTradeWork *wk);
static int Partner_SubSequencePageChange(WorldTradeWork *wk);
static int Partner_SubSequenceReturnScreen1(WorldTradeWork *wk);
static int Partner_SubSequenceExchangeScreen2(WorldTradeWork *wk);
static int Partner_SubSequenceMessageWait(WorldTradeWork *wk);
static void Partner_SubSequenceMessagePrint(WorldTradeWork *wk, int messageNumber, int wait, int flag, u16 dat);
static void Partner_PokemonLabelPrint(MsgData *messageManager, BmpWin **win, int msg, WorldTradePrint *print,
                                      u16 color);
static void Partner_TouchPrint(MsgData *messageManager, BmpWin **win, int msg, WorldTradePrint *print);
static void Partner_WantPokemonInfoPrint(BmpWin **win, MsgData *gtcMessage, MsgData *monsName,
                                         Dpw_Tr_PokemonSearchData *dtsd, WorldTradePrint *print);
static void Partner_TrainerInfoPrint(BmpWin **win, StrBuf *str1, StrBuf *str2, WorldTradePrint *print);
static void Partner_SlideScreenVFunction(WorldTradeWork *wk);

static int (*sPartnerSubSequenceTable[])(WorldTradeWork *wk) = {
    Partner_SubSequenceStart,       Partner_SubSequenceMain,          Partner_SubSequenceEnd,
    Partner_SubSequenceMessageWait, Partner_SubSequenceYesNumber,     Partner_SubSequenceYesNoSelect,
    Partner_SubSequencePageChange,  Partner_SubSequenceReturnScreen1, Partner_SubSequenceExchangeScreen2,
};

int WorldTrade_Partner_Init(WorldTradeWork *wk, int seq) {
    Partner_InitWork(wk);
    Partner_BgInit(-32 - wk->drawOffset);
    if (GXS_GetMasterBrightness() == 0) {
        WorldTrade_SubLcdBgInit(wk, -32 - wk->drawOffset, 1);
    } else {
        WorldTrade_SubLcdBgInit(wk, -32 - wk->drawOffset, 0);
    }
    Partner_BgGraphicSet(wk);
    Partner_BmpWindowInit(wk);
    Partner_SetCellActor(wk);

    WorldTrade_MyPokemonInfoPrint(
        wk->messageManager, wk->monsNameManager, wk->wordSet, &wk->infoWin[0],
        PokemonParty_ToBoxPkm((PartyPkm *)wk->downloadPokemonData[wk->touchTrainerPosition].postData),
        &wk->downloadPokemonData[wk->touchTrainerPosition].postSimple, &wk->print);
    WorldTrade_PokemonInfoPrint2(
        wk->messageManager, &wk->infoWin[7], wk->downloadPokemonData[wk->touchTrainerPosition].name,
        (PartyPkm *)wk->downloadPokemonData[wk->touchTrainerPosition].postData, &wk->infoWin[12], &wk->print);
    WorldTrade_TransPokemonGraphic((PartyPkm *)wk->downloadPokemonData[wk->touchTrainerPosition].postData);
    Partner_PokemonLabelPrint(wk->messageManager, &wk->infoWin[14], 0x53, &wk->print, 0x440);
    Partner_PokemonLabelPrint(wk->messageManager, &wk->infoWin[9], 0x57, &wk->print, 0x3c40);
    if (wk->partnerChange == 0) {
        Partner_TouchPrint(wk->messageManager, &wk->menuWin[0], 0x5e, &wk->print);
        Partner_TouchPrint(wk->messageManager, &wk->menuWin[1], 0x73, &wk->print);
    }
    Partner_ChangePage(wk);
    WorldTrade_SetPartnerCursorPosition(wk, wk->touchTrainerPosition, -wk->drawOffset);
    wk->vfunc2 = Partner_SlideScreenVFunction;
    GX_SetDispSelect(GX_DISP_SELECT_MAIN_SUB);
    GFL_NetSetIconScreen(TRUE, HEAPID_WORLDTRADE);

    if (wk->subProcessMode == WT_MODE_PARTNER_FROM_PARTNER) {
        if (GX_GetMasterBrightness() == -16 && GXS_GetMasterBrightness() != -16) {
            GFL_WipeSet(WIPE_MODE_MAIN, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, 0, 6, 1, HEAPID_WORLDTRADE);
        } else if (GX_GetMasterBrightness() != -16 && GXS_GetMasterBrightness() == -16) {
            GFL_WipeSet(WIPE_MODE_SUB, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, 0, 6, 1, HEAPID_WORLDTRADE);
        } else {
            GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, 0, 6, 1, HEAPID_WORLDTRADE);
        }
    }

    wk->subprocessSequence = PARTNER_SEQUENCE_START;
    wk->subLcdBgKeep = 0;
    wk->partnerChange = 0;
    return WT_SEQUENCE_FADEIN;
}

int WorldTrade_Partner_Main(WorldTradeWork *wk, int seq) {
    int ret = sPartnerSubSequenceTable[wk->subprocessSequence](wk);
    int i;

    for (i = 0; i < 8; i++) {
        WorldTrade_ActorPosition(wk->subActor[i], wk->subActorY[i][0], wk->subActorY[i][1] + wk->drawOffset + 32);
    }
    WorldTrade_CellActor_PositionChange(wk->pokemonActor, 208, 58 - wk->drawOffset);
    WorldTrade_SetPartnerCursorPosition(wk, wk->touchTrainerPosition, wk->drawOffset);
    return ret;
}

int WorldTrade_Partner_End(WorldTradeWork *wk, int seq) {
    wk->vfunc2 = NULL;
    Partner_DelCellActor(wk);
    Partner_FreeWork(wk);
    Partner_BmpWindowDelete(wk);
    Partner_BgExit();
    WorldTrade_SubLcdBgExit(wk);
    CellActor_SetVisible(wk->promptDsActor, FALSE);
    WorldTrade_SubProcessUpdate(wk);
    if (wk->partnerChange == 0) {
        GFL_NetSetIconScreen(FALSE, HEAPID_WORLDTRADE);
    }
    return WT_SEQUENCE_INIT;
}

static void Partner_BgInit(int subBg1Offset) {
    {
        BGSystemLCDConfig config = { GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BGMODE_0, GX_BG0_AS_3D };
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
    GFL_BGSystemClearCharCore(2, 32, 0, HEAPID_WORLDTRADE);
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_BG3, FALSE);
}

static void Partner_BgExit(void) {
    GFL_BGSystemReleaseBG(1);
    GFL_BGSystemReleaseBG(2);
}

static void Partner_BgGraphicSet(WorldTradeWork *wk) {
    ArcTool *arc;

    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, 0, 0x1a0, 0x20, HEAPID_WORLDTRADE);
    LoadSystemMessageBox(4, 1, 2, 0, HEAPID_WORLDTRADE);
    arc = GFL_ArcSystemCreateFileHandle(ARCID_WORLDTRADE, HEAPID_WORLDTRADE);
    GFL_BGSystemLoadArcNCGRStatic(arc, 16, 1, 0, 0xc00, TRUE, HEAPID_WORLDTRADE);
    GFL_G2DIOLoadArcNCLRDefault(arc, 6, 0, 0, 0x60, HEAPID_WORLDTRADE);
    if (wk->partnerChange == 0) {
        GFL_BGSystemLoadArcNCGRStatic(arc, 15, 6, 0, 0, FALSE, HEAPID_WORLDTRADE);
        loadBGScreenToVramByFileNoReserveNegAlign(arc, 35, 6, 0, 0, FALSE, HEAPID_WORLDTRADE);
    }
    GFL_ArcToolFree(arc);
    if (wk->partnerChange == 0) {
        GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, 4, 0x20, 0x20, HEAPID_WORLDTRADE);
    }
}

static void Partner_SetCellActor(WorldTradeWork *wk) {
    CellActorSetup setup;

    MI_CpuFill8(&setup, 0, sizeof(CellActorSetup));
    setup.x = 208;
    setup.y = 58;
    wk->pokemonActor = CellActor_Create(
        wk->clactUnit, wk->cellActorResource[WT_CELL_ACTOR_RESOURCE_MAIN][WT_CELL_ACTOR_RESOURCE_CHAR],
        wk->cellActorResource[WT_CELL_ACTOR_RESOURCE_MAIN][WT_CELL_ACTOR_RESOURCE_PLTT],
        wk->cellActorResource[WT_CELL_ACTOR_RESOURCE_MAIN][WT_CELL_ACTOR_RESOURCE_CELL], &setup, 0, HEAPID_WORLDTRADE);
    CellActor_SetAutoAnim(wk->pokemonActor, TRUE);
    CellActor_SetSequence(wk->pokemonActor, 36);
    CellActor_SetVisible(wk->pokemonActor, TRUE);
    GFL_NetSetIconScreen(FALSE, HEAPID_WORLDTRADE);
}

static void Partner_DelCellActor(WorldTradeWork *wk) {
    CellActor_Delete(wk->pokemonActor);
}

// The windows of the Pokémon's and its trainer's information
static const PartnerWindowPosition sPartnerInfoWindowPosition[PARTNER_INFOWIN_NUMBER] = {
    { 2, 1, 12, 2, 2 },  { 7, 4, 9, 2, 2 },   { 11, 1, 7, 2, 2 },  { 14, 1, 7, 2, 2 },
    { 1, 10, 6, 2, 2 },  { 7, 10, 13, 2, 2 }, { 1, 4, 6, 2, 2 },   { 1, 13, 10, 2, 2 },
    { 12, 13, 8, 2, 2 }, { 1, 16, 13, 2, 2 }, { 2, 18, 27, 2, 2 }, { 3, 20, 27, 2, 2 },
    { 1, 7, 5, 2, 2 },   { 7, 7, 9, 2, 2 },   { 1, 1, 24, 2, 7 },  { 2, 3, 27, 2, 7 },
};

static void Partner_BmpWindowInit(WorldTradeWork *wk) {
    int i;

    wk->msgWin = BmpWindow_CreateDynamic(4, 2, 19, 27, 4, 1, TRUE);
    if (wk->partnerChange == 0) {
        wk->menuWin[0] = BmpWindow_CreateDynamic(4, 1, 21, 13, 2, 1, TRUE);
        wk->menuWin[1] = BmpWindow_CreateDynamic(4, 17, 21, 13, 2, 1, TRUE);
    }

    for (i = 0; i < PARTNER_INFOWIN_NUMBER; i++) {
        if (sPartnerInfoWindowPosition[i].bg == 2) {
            wk->infoWin[i] = BmpWindow_CreateDynamic(sPartnerInfoWindowPosition[i].bg, sPartnerInfoWindowPosition[i].x,
                                                     sPartnerInfoWindowPosition[i].y, sPartnerInfoWindowPosition[i].w,
                                                     sPartnerInfoWindowPosition[i].h, 13, TRUE);
        } else {
            wk->infoWin[i] = BmpWindow_CreateDynamic(sPartnerInfoWindowPosition[i].bg, sPartnerInfoWindowPosition[i].x,
                                                     sPartnerInfoWindowPosition[i].y, sPartnerInfoWindowPosition[i].w,
                                                     sPartnerInfoWindowPosition[i].h, 1, TRUE);
        }
        BmpWindow_Transfer(wk->infoWin[i]);
    }
}

static void Partner_BmpWindowDelete(WorldTradeWork *wk) {
    BmpWin *win;
    int i;

    WorldTrade_PrintClear(&wk->print);
    BmpWindow_Free(wk->msgWin);
    if (wk->partnerChange == 0) {
        win = wk->menuWin[1];
        BmpWindow_ClearScreen(win);
        GFL_BGSystemLoadScript(BmpWindow_GetBGIndex(win));
        win = wk->menuWin[0];
        BmpWindow_ClearScreen(win);
        GFL_BGSystemLoadScript(BmpWindow_GetBGIndex(win));
        BmpWindow_Free(wk->menuWin[1]);
        BmpWindow_Free(wk->menuWin[0]);
    }
    for (i = 0; i < PARTNER_INFOWIN_NUMBER; i++) {
        win = wk->infoWin[i];
        BmpWindow_ClearScreen(win);
        GFL_BGSystemLoadScript(BmpWindow_GetBGIndex(win));
        BmpWindow_Free(wk->infoWin[i]);
    }
}

static void Partner_InitWork(WorldTradeWork *wk) {
    Dpw_Tr_Data *dtd = &wk->downloadPokemonData[wk->touchTrainerPosition];

    wk->talkString = GFL_StringBufCreate(180, HEAPID_WORLDTRADE);
    GFL_WordSetClearAll(wk->wordSet);
    if (dtd->countryCode != 0) {
        loadCountryToStringBuffer(wk->wordSet, 8, dtd->countryCode);
    }
    if (dtd->localCode != 0) {
        loadCountryAreaToStringBuffer(wk->wordSet, 9, dtd->countryCode, dtd->localCode);
    }
    wk->infoString[0] = WorldTrade_ExpandMessage(wk->wordSet, wk->messageManager, 0x58, HEAPID_WORLDTRADE);
    wk->infoString[1] = WorldTrade_ExpandMessage(wk->wordSet, wk->messageManager, 0x59, HEAPID_WORLDTRADE);
}

static void Partner_FreeWork(WorldTradeWork *wk) {
    GFL_StringBufFree(wk->infoString[0]);
    GFL_StringBufFree(wk->infoString[1]);
    GFL_StringBufFree(wk->talkString);
}

static int Partner_SubSequenceStart(WorldTradeWork *wk) {
    CellActor_SetVisible(wk->promptDsActor, FALSE);
    if (wk->subProcessMode == WT_MODE_PARTNER_FROM_SEARCH) {
        GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, 0, 16, 1, HEAPID_WORLDTRADE);
        wk->subprocessSequence = PARTNER_SEQUENCE_RETURN_SCREEN1;
    } else {
        wk->subprocessSequence = PARTNER_SEQUENCE_MAIN;
        CellActor_SetVisible(wk->partnerCursorActor, TRUE);
    }
    return WT_SEQUENCE_MAIN;
}

static void Partner_DecidePartner(WorldTradeWork *wk, int result) {
    if (result != wk->touchTrainerPosition && result >= 0) {
        CellActor_SetSequence(wk->subActor[result + 1], result * 4 + 16);
        wk->subprocessSequence = PARTNER_SEQUENCE_END;
        WorldTrade_SubProcessChange(wk, WORLDTRADE_PARTNER, WT_MODE_PARTNER_FROM_PARTNER);
        wk->touchTrainerPosition = result;
        WorldTrade_SetPartnerCursorPosition(wk, result, 0);
        GFL_SoundSEPlay(0x54c);
        wk->subLcdBgKeep = 1;
        wk->partnerChange = 1;
    }
}

// The two buttons: the Pokémon's trainer and Back
static const TouchRect sPartnerTouchRects[] = {
    { 162, 191, 3, 125 },
    { 162, 191, 130, 253 },
    { TOUCH_RECT_END, 0, 0, 0 },
};

// The trainer that left and right go to, from each of the found trainers
static const u8 sPartnerKeyTable[SEARCH_POKEMON_MAX][2] = {
    { 1, 2 }, { 3, 0 }, { 0, 4 }, { 5, 1 }, { 2, 6 }, { 5, 3 }, { 4, 6 },
};

static int Partner_SubSequenceMain(WorldTradeWork *wk) {
    int next;
    int ret;

    if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_A) {
        Partner_SubSequenceMessagePrint(wk, 0x10, 1, 0, 0xf0f);
        WorldTrade_SetNextSequence(wk, PARTNER_SEQUENCE_MESSAGE_WAIT, PARTNER_SEQUENCE_YESNO);
        GFL_SoundSEPlay(0x54c);
    } else if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_B) {
        GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, 0, 16, 1, HEAPID_WORLDTRADE);
        wk->subprocessSequence = PARTNER_SEQUENCE_EXCHANGE_SCREEN2;
        GFL_SoundSEPlay(0x551);
    } else if (GCTX_HIDGetPressedKeys() & PAD_KEY_LEFT) {
        next = sPartnerKeyTable[wk->touchTrainerPosition][0];
        if (wk->touchTrainerPosition != next && wk->searchResult >= next + 1) {
            Partner_DecidePartner(wk, next);
        }
    } else if (GCTX_HIDGetPressedKeys() & PAD_KEY_RIGHT) {
        next = sPartnerKeyTable[wk->touchTrainerPosition][1];
        if (wk->touchTrainerPosition != next && wk->searchResult >= next + 1) {
            Partner_DecidePartner(wk, next);
        }
    } else {
        ret = WorldTrade_SubLcdObjHitCheck(wk->searchResult);
        if (ret != -1) {
            Partner_DecidePartner(wk, ret);
        }
        ret = GFL_HIDGetTouchPressedRect(sPartnerTouchRects);
        if (ret == 0) {
            Partner_SubSequenceMessagePrint(wk, 0x10, 1, 0, 0xf0f);
            WorldTrade_SetNextSequence(wk, PARTNER_SEQUENCE_MESSAGE_WAIT, PARTNER_SEQUENCE_YESNO);
            GFL_SoundSEPlay(0x54c);
        } else if (ret == 1) {
            GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, 0, 16, 1, HEAPID_WORLDTRADE);
            wk->subprocessSequence = PARTNER_SEQUENCE_EXCHANGE_SCREEN2;
            GFL_SoundSEPlay(0x551);
        }
    }
    return WT_SEQUENCE_MAIN;
}

static int Partner_SubSequenceEnd(WorldTradeWork *wk) {
    CellActor_SetVisible(wk->partnerCursorActor, FALSE);
    if (wk->subProcessMode != WT_MODE_SEARCH_PARTNER_RETURN) {
        if (wk->subProcessMode == WT_MODE_EXCHANGE_SELECT) {
            GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, 0, 6, 1, HEAPID_WORLDTRADE);
        } else {
            GFL_WipeSet(WIPE_MODE_MAIN, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, 0, 6, 1, HEAPID_WORLDTRADE);
        }
    }
    wk->subprocessSequence = PARTNER_SEQUENCE_START;
    return WT_SEQUENCE_FADEOUT;
}

static int Partner_SubSequenceYesNumber(WorldTradeWork *wk) {
    WorldTrade_TouchWindowYesNoMakeEx(wk, 18, 0x12e, 3, 4, TRUE);
    wk->subprocessSequence = PARTNER_SEQUENCE_YESNO_SELECT;
    return WT_SEQUENCE_MAIN;
}

static int Partner_SubSequenceYesNoSelect(WorldTradeWork *wk) {
    u32 ret = WorldTrade_TouchSwMain(wk);

    if (ret == WT_YESNO_YES) {
        WorldTrade_TouchWindowYesNoDel(wk);
        wk->subprocessSequence = PARTNER_SEQUENCE_END;
        WorldTrade_SubProcessChange(wk, WORLDTRADE_MYBOX, WT_MODE_EXCHANGE_SELECT);
        Partner_PokemonLabelPrint(wk->messageManager, &wk->infoWin[14], 0x53, &wk->print, 0x440);
        Partner_PokemonLabelPrint(wk->messageManager, &wk->infoWin[9], 0x57, &wk->print, 0x3c40);
        Partner_ChangePage(wk);
    } else if (ret == WT_YESNO_NUMBER) {
        WorldTrade_TouchWindowYesNoDel(wk);
        BmpWindow_ClearFrame(wk->msgWin, 0);
        wk->subprocessSequence = PARTNER_SEQUENCE_MAIN;
        Partner_TouchPrint(wk->messageManager, &wk->menuWin[0], 0x5e, &wk->print);
        Partner_TouchPrint(wk->messageManager, &wk->menuWin[1], 0x73, &wk->print);
    }
    return WT_SEQUENCE_MAIN;
}

static void Partner_ChangePage(WorldTradeWork *wk) {
    loadBGScreenToVramByNarcNoReserveNegAlign(ARCID_WORLDTRADE, 30, 1, 0, 0x800, TRUE, HEAPID_WORLDTRADE);
    Partner_TrainerInfoPrint(&wk->infoWin[10], wk->infoString[0], wk->infoString[1], &wk->print);
    Partner_WantPokemonInfoPrint(&wk->infoWin[15], wk->messageManager, wk->monsNameManager,
                                 &wk->downloadPokemonData[wk->touchTrainerPosition].wantSimple, &wk->print);
}

static int Partner_SubSequencePageChange(WorldTradeWork *wk) {
    Partner_ChangePage(wk);
    wk->subprocessSequence = PARTNER_SEQUENCE_MAIN;
    return WT_SEQUENCE_MAIN;
}

// Slides the screens in from the search screen
static int Partner_SubSequenceReturnScreen1(WorldTradeWork *wk) {
    wk->drawOffset++;
    if (GFL_WipeIsFinished()) {
        wk->drawOffset = 0;
        wk->subprocessSequence = PARTNER_SEQUENCE_MAIN;
        CellActor_SetVisible(wk->partnerCursorActor, TRUE);
    }
    return WT_SEQUENCE_MAIN;
}

// Slides the screens back to the search screen
static int Partner_SubSequenceExchangeScreen2(WorldTradeWork *wk) {
    wk->drawOffset--;
    if (GFL_WipeIsFinished()) {
        GX_SetDispSelect(GX_DISP_SELECT_SUB_MAIN);
        wk->subprocessSequence = PARTNER_SEQUENCE_END;
        WorldTrade_SubProcessChange(wk, WORLDTRADE_SEARCH, WT_MODE_SEARCH_PARTNER_RETURN);
        wk->drawOffset = 16;
    }
    return WT_SEQUENCE_MAIN;
}

static int Partner_SubSequenceMessageWait(WorldTradeWork *wk) {
    if (!WorldTrade_PrintIsBusy(&wk->print)) {
        wk->subprocessSequence = wk->subprocessNextSequence;
    }
    return WT_SEQUENCE_MAIN;
}

static void Partner_SubSequenceMessagePrint(WorldTradeWork *wk, int messageNumber, int wait, int flag, u16 dat) {
    BmpWin *win;

    GFL_MessageDataLoadStringBuffer(wk->messageManager, messageNumber, wk->talkString);
    GFL_BitmapFill(BmpWindow_GetBitmap(wk->msgWin), 15);
    BmpWindow_DrawFrame(wk->msgWin, 0, 1, 2);
    WorldTrade_Print(wk->msgWin, 0, wk->talkString, 0, 0, &wk->print);
    win = wk->msgWin;
    BmpWindow_FlushChar(win);
    BmpWindow_FlushMap(win);
    GFL_BGSystemLoadScript(BmpWindow_GetBGIndex(win));
}

static void Partner_PokemonLabelPrint(MsgData *messageManager, BmpWin **win, int msg, WorldTradePrint *print,
                                      u16 color) {
    StrBuf *str = GFL_MessageDataLoadStringBufferNew(messageManager, msg);

    WorldTrade_SystemPrint(win[0], str, 0, 2, WT_TEXT_ALIGN_LEFT, color, print);
    GFL_StringBufFree(str);
}

static void Partner_TouchPrint(MsgData *messageManager, BmpWin **win, int msg, WorldTradePrint *print) {
    StrBuf *str = GFL_MessageDataLoadStringBufferNew(messageManager, msg);
    BmpWin *window;

    WorldTrade_TouchPrint(win[0], str, 0, 0, WT_TEXT_ALIGN_CENTER, 0x3c40, print);
    window = win[0];
    BmpWindow_FlushChar(window);
    BmpWindow_FlushMap(window);
    GFL_BGSystemLoadScript(BmpWindow_GetBGIndex(window));
    GFL_StringBufFree(str);
}

static void Partner_WantPokemonInfoPrint(BmpWin **win, MsgData *gtcMessage, MsgData *monsName,
                                         Dpw_Tr_PokemonSearchData *dtsd, WorldTradePrint *print) {
    BOOL showSex;

    GFL_BitmapFill(BmpWindow_GetBitmap(win[0]), 0);
    WorldTrade_PokemonNamePrintNoPut(win[0], monsName, dtsd->characterNo, 0, 0x440, print);
    // The Nidoran's names show their gender already
    showSex = TRUE;
    if (dtsd->characterNo == SPECIES_NIDORAN_M || dtsd->characterNo == SPECIES_NIDORAN_F) {
        showSex = FALSE;
    }
    if (showSex) {
        WorldTrade_SexPrintNoPut(win[0], gtcMessage, dtsd->gender, 0, 73, 0, 0x440, print);
    }
    WorldTrade_WantLevelPrint_XY(win[0], gtcMessage,
                                 WorldTrade_LevelTermGet(dtsd->level_min, dtsd->level_max, LEVEL_PRINT_TABLE_DEPOSIT),
                                 0, 104, 0, 0x440, LEVEL_PRINT_TABLE_DEPOSIT, print);
}

static void Partner_TrainerInfoPrint(BmpWin **win, StrBuf *str1, StrBuf *str2, WorldTradePrint *print) {
    GFL_BitmapFill(BmpWindow_GetBitmap(win[0]), 0);
    GFL_BitmapFill(BmpWindow_GetBitmap(win[1]), 0);
    if (str1 != NULL) {
        WorldTrade_SystemPrint(win[0], str1, 0, 0, WT_TEXT_ALIGN_LEFT, 0x440, print);
    }
    if (str2 != NULL) {
        WorldTrade_SystemPrint(win[1], str2, 0, 0, WT_TEXT_ALIGN_LEFT, 0x440, print);
    }
}

static void Partner_SlideScreenVFunction(WorldTradeWork *wk) {
    GFL_BGSystemMoveBG(0, BG_MOVE_SET_Y, wk->drawOffset);
    GFL_BGSystemMoveBG(1, BG_MOVE_SET_Y, wk->drawOffset);
    GFL_BGSystemMoveBG(2, BG_MOVE_SET_Y, wk->drawOffset);
    GFL_BGSystemMoveBG(3, BG_MOVE_SET_Y, wk->drawOffset);
    GFL_BGSystemMoveBG(4, BG_MOVE_SET_Y, -wk->drawOffset);
    GFL_BGSystemMoveBG(5, BG_MOVE_SET_Y, -32 - wk->drawOffset);
    GFL_BGSystemMoveBG(6, BG_MOVE_SET_Y, -wk->drawOffset);
    GFL_BGSystemMoveBG(7, BG_MOVE_SET_Y, -wk->drawOffset);
}
