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
#define PARTNER_INFO_WINDOW_NUMBER 16

typedef struct {
    int x;
    int y;
    int w;
    int h;
    int bg;
} PartnerWindowPosition;

static void Partner_BgInit(int subBg1Offset);
static void Partner_BgExit(void);
static void Partner_BgGraphicSet(WorldTradeWork *work);
static void Partner_SetCellActor(WorldTradeWork *work);
static void Partner_DelCellActor(WorldTradeWork *work);
static void Partner_BmpWindowInit(WorldTradeWork *work);
static void Partner_BmpWindowDelete(WorldTradeWork *work);
static void Partner_InitWork(WorldTradeWork *work);
static void Partner_FreeWork(WorldTradeWork *work);
static int Partner_SubSequenceStart(WorldTradeWork *work);
static void Partner_DecidePartner(WorldTradeWork *work, int result);
static int Partner_SubSequenceMain(WorldTradeWork *work);
static int Partner_SubSequenceEnd(WorldTradeWork *work);
static int Partner_SubSequenceYesNumber(WorldTradeWork *work);
static int Partner_SubSequenceYesNoSelect(WorldTradeWork *work);
static void Partner_ChangePage(WorldTradeWork *work);
static int Partner_SubSequencePageChange(WorldTradeWork *work);
static int Partner_SubSequenceReturnScreen1(WorldTradeWork *work);
static int Partner_SubSequenceExchangeScreen2(WorldTradeWork *work);
static int Partner_SubSequenceMessageWait(WorldTradeWork *work);
static void Partner_SubSequenceMessagePrint(WorldTradeWork *work, int messageNumber, int wait, int flag, u16 data);
static void Partner_PokemonLabelPrint(MessageData *messageManager, BmpWindow **win, int msg, WorldTradePrint *print,
                                      u16 color);
static void Partner_TouchPrint(MessageData *messageManager, BmpWindow **win, int msg, WorldTradePrint *print);
static void Partner_WantPokemonInfoPrint(BmpWindow **win, MessageData *gtcMessage, MessageData *monsName,
                                         Dpw_Tr_PokemonSearchData *dtsd, WorldTradePrint *print);
static void Partner_TrainerInfoPrint(BmpWindow **win, StringBuf *str1, StringBuf *str2, WorldTradePrint *print);
static void Partner_SlideScreenVFunction(WorldTradeWork *work);

static int (*sPartnerSubSequenceTable[])(WorldTradeWork *work) = {
    Partner_SubSequenceStart,       Partner_SubSequenceMain,          Partner_SubSequenceEnd,
    Partner_SubSequenceMessageWait, Partner_SubSequenceYesNumber,     Partner_SubSequenceYesNoSelect,
    Partner_SubSequencePageChange,  Partner_SubSequenceReturnScreen1, Partner_SubSequenceExchangeScreen2,
};

int WorldTrade_Partner_Init(WorldTradeWork *work, int seq) {
    Partner_InitWork(work);
    Partner_BgInit(-32 - work->drawOffset);
    if (GXS_GetMasterBrightness() == 0) {
        WorldTrade_SubLcdBgInit(work, -32 - work->drawOffset, 1);
    } else {
        WorldTrade_SubLcdBgInit(work, -32 - work->drawOffset, 0);
    }
    Partner_BgGraphicSet(work);
    Partner_BmpWindowInit(work);
    Partner_SetCellActor(work);

    WorldTrade_MyPokemonInfoPrint(
        work->messageManager, work->monsNameManager, work->wordSet, &work->infoWindow[0],
        PokemonParty_ToBoxPkm((PartyPkm *)work->downloadPokemonData[work->touchTrainerPosition].postData),
        &work->downloadPokemonData[work->touchTrainerPosition].postSimple, &work->print);
    WorldTrade_PokemonInfoPrint2(work->messageManager, &work->infoWindow[7],
                                 work->downloadPokemonData[work->touchTrainerPosition].name,
                                 (PartyPkm *)work->downloadPokemonData[work->touchTrainerPosition].postData,
                                 &work->infoWindow[12], &work->print);
    WorldTrade_TransPokemonGraphic((PartyPkm *)work->downloadPokemonData[work->touchTrainerPosition].postData);
    Partner_PokemonLabelPrint(work->messageManager, &work->infoWindow[14], 0x53, &work->print, 0x440);
    Partner_PokemonLabelPrint(work->messageManager, &work->infoWindow[9], 0x57, &work->print, 0x3c40);
    if (work->partnerChange == 0) {
        Partner_TouchPrint(work->messageManager, &work->menuWindow[0], 0x5e, &work->print);
        Partner_TouchPrint(work->messageManager, &work->menuWindow[1], 0x73, &work->print);
    }
    Partner_ChangePage(work);
    WorldTrade_SetPartnerCursorPosition(work, work->touchTrainerPosition, -work->drawOffset);
    work->vfunc2 = Partner_SlideScreenVFunction;
    GX_SetDispSelect(GX_DISP_SELECT_MAIN_SUB);
    GFL_NetSetIconScreen(TRUE, HEAPID_WORLD_TRADE);

    if (work->subProcessMode == WT_MODE_PARTNER_FROM_PARTNER) {
        if (GX_GetMasterBrightness() == -16 && GXS_GetMasterBrightness() != -16) {
            GFL_WipeSet(WIPE_MODE_MAIN, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, 0, 6, 1, HEAPID_WORLD_TRADE);
        } else if (GX_GetMasterBrightness() != -16 && GXS_GetMasterBrightness() == -16) {
            GFL_WipeSet(WIPE_MODE_SUB, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, 0, 6, 1, HEAPID_WORLD_TRADE);
        } else {
            GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, 0, 6, 1, HEAPID_WORLD_TRADE);
        }
    }

    work->subprocessSequence = PARTNER_SEQUENCE_START;
    work->subLcdBgKeep = 0;
    work->partnerChange = 0;
    return WT_SEQUENCE_FADEIN;
}

int WorldTrade_Partner_Main(WorldTradeWork *work, int seq) {
    int ret = sPartnerSubSequenceTable[work->subprocessSequence](work);
    int i;

    for (i = 0; i < 8; i++) {
        WorldTrade_ActorPosition(work->subActor[i], work->subActorY[i][0],
                                 work->subActorY[i][1] + work->drawOffset + 32);
    }
    WorldTrade_CellActor_PositionChange(work->pokemonActor, 208, 58 - work->drawOffset);
    WorldTrade_SetPartnerCursorPosition(work, work->touchTrainerPosition, work->drawOffset);
    return ret;
}

int WorldTrade_Partner_End(WorldTradeWork *work, int seq) {
    work->vfunc2 = NULL;
    Partner_DelCellActor(work);
    Partner_FreeWork(work);
    Partner_BmpWindowDelete(work);
    Partner_BgExit();
    WorldTrade_SubLcdBgExit(work);
    CellActor_SetVisible(work->promptDsActor, FALSE);
    WorldTrade_SubProcessUpdate(work);
    if (work->partnerChange == 0) {
        GFL_NetSetIconScreen(FALSE, HEAPID_WORLD_TRADE);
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
    GFL_BGSystemClearCharCore(2, 32, 0, HEAPID_WORLD_TRADE);
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_BG3, FALSE);
}

static void Partner_BgExit(void) {
    GFL_BGSystemReleaseBG(1);
    GFL_BGSystemReleaseBG(2);
}

static void Partner_BgGraphicSet(WorldTradeWork *work) {
    ArcTool *arc;

    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, 0, 0x1a0, 0x20, HEAPID_WORLD_TRADE);
    LoadSystemMessageBox(4, 1, 2, 0, HEAPID_WORLD_TRADE);
    arc = GFL_ArcSystemCreateFileHandle(ARCID_WORLDTRADE, HEAPID_WORLD_TRADE);
    GFL_BGSystemLoadArcNCGRStatic(arc, 16, 1, 0, 0xc00, TRUE, HEAPID_WORLD_TRADE);
    GFL_G2DIOLoadArcNCLRDefault(arc, 6, 0, 0, 0x60, HEAPID_WORLD_TRADE);
    if (work->partnerChange == 0) {
        GFL_BGSystemLoadArcNCGRStatic(arc, 15, 6, 0, 0, FALSE, HEAPID_WORLD_TRADE);
        loadBGScreenToVramByFileNoReserveNegAlign(arc, 35, 6, 0, 0, FALSE, HEAPID_WORLD_TRADE);
    }
    GFL_ArcToolFree(arc);
    if (work->partnerChange == 0) {
        GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, 4, 0x20, 0x20, HEAPID_WORLD_TRADE);
    }
}

static void Partner_SetCellActor(WorldTradeWork *work) {
    CellActorSetup setup;

    MI_CpuFill8(&setup, 0, sizeof(CellActorSetup));
    setup.x = 208;
    setup.y = 58;
    work->pokemonActor = CellActor_Create(
        work->cellActorUnit, work->cellActorResource[WT_CELL_ACTOR_RESOURCE_MAIN][WT_CELL_ACTOR_RESOURCE_CHAR],
        work->cellActorResource[WT_CELL_ACTOR_RESOURCE_MAIN][WT_CELL_ACTOR_RESOURCE_PLTT],
        work->cellActorResource[WT_CELL_ACTOR_RESOURCE_MAIN][WT_CELL_ACTOR_RESOURCE_CELL], &setup, 0,
        HEAPID_WORLD_TRADE);
    CellActor_SetAutoAnim(work->pokemonActor, TRUE);
    CellActor_SetSequence(work->pokemonActor, 36);
    CellActor_SetVisible(work->pokemonActor, TRUE);
    GFL_NetSetIconScreen(FALSE, HEAPID_WORLD_TRADE);
}

static void Partner_DelCellActor(WorldTradeWork *work) {
    CellActor_Delete(work->pokemonActor);
}

// The windows of the Pokémon's and its trainer's information
static const PartnerWindowPosition sPartnerInfoWindowPosition[PARTNER_INFO_WINDOW_NUMBER] = {
    { 2, 1, 12, 2, 2 },  { 7, 4, 9, 2, 2 },   { 11, 1, 7, 2, 2 },  { 14, 1, 7, 2, 2 },
    { 1, 10, 6, 2, 2 },  { 7, 10, 13, 2, 2 }, { 1, 4, 6, 2, 2 },   { 1, 13, 10, 2, 2 },
    { 12, 13, 8, 2, 2 }, { 1, 16, 13, 2, 2 }, { 2, 18, 27, 2, 2 }, { 3, 20, 27, 2, 2 },
    { 1, 7, 5, 2, 2 },   { 7, 7, 9, 2, 2 },   { 1, 1, 24, 2, 7 },  { 2, 3, 27, 2, 7 },
};

static void Partner_BmpWindowInit(WorldTradeWork *work) {
    int i;

    work->messageWindow = BmpWindow_CreateDynamic(4, 2, 19, 27, 4, 1, TRUE);
    if (work->partnerChange == 0) {
        work->menuWindow[0] = BmpWindow_CreateDynamic(4, 1, 21, 13, 2, 1, TRUE);
        work->menuWindow[1] = BmpWindow_CreateDynamic(4, 17, 21, 13, 2, 1, TRUE);
    }

    for (i = 0; i < PARTNER_INFO_WINDOW_NUMBER; i++) {
        if (sPartnerInfoWindowPosition[i].bg == 2) {
            work->infoWindow[i] = BmpWindow_CreateDynamic(
                sPartnerInfoWindowPosition[i].bg, sPartnerInfoWindowPosition[i].x, sPartnerInfoWindowPosition[i].y,
                sPartnerInfoWindowPosition[i].w, sPartnerInfoWindowPosition[i].h, 13, TRUE);
        } else {
            work->infoWindow[i] = BmpWindow_CreateDynamic(
                sPartnerInfoWindowPosition[i].bg, sPartnerInfoWindowPosition[i].x, sPartnerInfoWindowPosition[i].y,
                sPartnerInfoWindowPosition[i].w, sPartnerInfoWindowPosition[i].h, 1, TRUE);
        }
        BmpWindow_Transfer(work->infoWindow[i]);
    }
}

static void Partner_BmpWindowDelete(WorldTradeWork *work) {
    BmpWindow *win;
    int i;

    WorldTrade_PrintClear(&work->print);
    BmpWindow_Free(work->messageWindow);
    if (work->partnerChange == 0) {
        win = work->menuWindow[1];
        BmpWindow_ClearScreen(win);
        GFL_BGSystemLoadScript(BmpWindow_GetBGIndex(win));
        win = work->menuWindow[0];
        BmpWindow_ClearScreen(win);
        GFL_BGSystemLoadScript(BmpWindow_GetBGIndex(win));
        BmpWindow_Free(work->menuWindow[1]);
        BmpWindow_Free(work->menuWindow[0]);
    }
    for (i = 0; i < PARTNER_INFO_WINDOW_NUMBER; i++) {
        win = work->infoWindow[i];
        BmpWindow_ClearScreen(win);
        GFL_BGSystemLoadScript(BmpWindow_GetBGIndex(win));
        BmpWindow_Free(work->infoWindow[i]);
    }
}

static void Partner_InitWork(WorldTradeWork *work) {
    Dpw_Tr_Data *dtd = &work->downloadPokemonData[work->touchTrainerPosition];

    work->talkString = GFL_StringBufCreate(180, HEAPID_WORLD_TRADE);
    GFL_WordSetClearAll(work->wordSet);
    if (dtd->countryCode != 0) {
        loadCountryToStringBuffer(work->wordSet, 8, dtd->countryCode);
    }
    if (dtd->localCode != 0) {
        loadCountryAreaToStringBuffer(work->wordSet, 9, dtd->countryCode, dtd->localCode);
    }
    work->infoString[0] = WorldTrade_ExpandMessage(work->wordSet, work->messageManager, 0x58, HEAPID_WORLD_TRADE);
    work->infoString[1] = WorldTrade_ExpandMessage(work->wordSet, work->messageManager, 0x59, HEAPID_WORLD_TRADE);
}

static void Partner_FreeWork(WorldTradeWork *work) {
    GFL_StringBufFree(work->infoString[0]);
    GFL_StringBufFree(work->infoString[1]);
    GFL_StringBufFree(work->talkString);
}

static int Partner_SubSequenceStart(WorldTradeWork *work) {
    CellActor_SetVisible(work->promptDsActor, FALSE);
    if (work->subProcessMode == WT_MODE_PARTNER_FROM_SEARCH) {
        GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, 0, 16, 1, HEAPID_WORLD_TRADE);
        work->subprocessSequence = PARTNER_SEQUENCE_RETURN_SCREEN1;
    } else {
        work->subprocessSequence = PARTNER_SEQUENCE_MAIN;
        CellActor_SetVisible(work->partnerCursorActor, TRUE);
    }
    return WT_SEQUENCE_MAIN;
}

static void Partner_DecidePartner(WorldTradeWork *work, int result) {
    if (result != work->touchTrainerPosition && result >= 0) {
        CellActor_SetSequence(work->subActor[result + 1], result * 4 + 16);
        work->subprocessSequence = PARTNER_SEQUENCE_END;
        WorldTrade_SubProcessChange(work, WORLD_TRADE_PARTNER, WT_MODE_PARTNER_FROM_PARTNER);
        work->touchTrainerPosition = result;
        WorldTrade_SetPartnerCursorPosition(work, result, 0);
        GFL_SoundSEPlay(0x54c);
        work->subLcdBgKeep = 1;
        work->partnerChange = 1;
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

static int Partner_SubSequenceMain(WorldTradeWork *work) {
    int next;
    int ret;

    if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_A) {
        Partner_SubSequenceMessagePrint(work, 0x10, 1, 0, 0xf0f);
        WorldTrade_SetNextSequence(work, PARTNER_SEQUENCE_MESSAGE_WAIT, PARTNER_SEQUENCE_YESNO);
        GFL_SoundSEPlay(0x54c);
    } else if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_B) {
        GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, 0, 16, 1, HEAPID_WORLD_TRADE);
        work->subprocessSequence = PARTNER_SEQUENCE_EXCHANGE_SCREEN2;
        GFL_SoundSEPlay(0x551);
    } else if (GCTX_HIDGetPressedKeys() & PAD_KEY_LEFT) {
        next = sPartnerKeyTable[work->touchTrainerPosition][0];
        if (work->touchTrainerPosition != next && work->searchResult >= next + 1) {
            Partner_DecidePartner(work, next);
        }
    } else if (GCTX_HIDGetPressedKeys() & PAD_KEY_RIGHT) {
        next = sPartnerKeyTable[work->touchTrainerPosition][1];
        if (work->touchTrainerPosition != next && work->searchResult >= next + 1) {
            Partner_DecidePartner(work, next);
        }
    } else {
        ret = WorldTrade_SubLcdObjHitCheck(work->searchResult);
        if (ret != -1) {
            Partner_DecidePartner(work, ret);
        }
        ret = GFL_HIDGetTouchPressedRect(sPartnerTouchRects);
        if (ret == 0) {
            Partner_SubSequenceMessagePrint(work, 0x10, 1, 0, 0xf0f);
            WorldTrade_SetNextSequence(work, PARTNER_SEQUENCE_MESSAGE_WAIT, PARTNER_SEQUENCE_YESNO);
            GFL_SoundSEPlay(0x54c);
        } else if (ret == 1) {
            GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, 0, 16, 1, HEAPID_WORLD_TRADE);
            work->subprocessSequence = PARTNER_SEQUENCE_EXCHANGE_SCREEN2;
            GFL_SoundSEPlay(0x551);
        }
    }
    return WT_SEQUENCE_MAIN;
}

static int Partner_SubSequenceEnd(WorldTradeWork *work) {
    CellActor_SetVisible(work->partnerCursorActor, FALSE);
    if (work->subProcessMode != WT_MODE_SEARCH_PARTNER_RETURN) {
        if (work->subProcessMode == WT_MODE_EXCHANGE_SELECT) {
            GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, 0, 6, 1, HEAPID_WORLD_TRADE);
        } else {
            GFL_WipeSet(WIPE_MODE_MAIN, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, 0, 6, 1, HEAPID_WORLD_TRADE);
        }
    }
    work->subprocessSequence = PARTNER_SEQUENCE_START;
    return WT_SEQUENCE_FADEOUT;
}

static int Partner_SubSequenceYesNumber(WorldTradeWork *work) {
    WorldTrade_TouchWindowYesNoMakeEx(work, 18, 0x12e, 3, 4, TRUE);
    work->subprocessSequence = PARTNER_SEQUENCE_YESNO_SELECT;
    return WT_SEQUENCE_MAIN;
}

static int Partner_SubSequenceYesNoSelect(WorldTradeWork *work) {
    u32 ret = WorldTrade_TouchSwMain(work);

    if (ret == WT_YESNO_YES) {
        WorldTrade_TouchWindowYesNoDel(work);
        work->subprocessSequence = PARTNER_SEQUENCE_END;
        WorldTrade_SubProcessChange(work, WORLD_TRADE_MYBOX, WT_MODE_EXCHANGE_SELECT);
        Partner_PokemonLabelPrint(work->messageManager, &work->infoWindow[14], 0x53, &work->print, 0x440);
        Partner_PokemonLabelPrint(work->messageManager, &work->infoWindow[9], 0x57, &work->print, 0x3c40);
        Partner_ChangePage(work);
    } else if (ret == WT_YESNO_NUMBER) {
        WorldTrade_TouchWindowYesNoDel(work);
        BmpWindow_ClearFrame(work->messageWindow, 0);
        work->subprocessSequence = PARTNER_SEQUENCE_MAIN;
        Partner_TouchPrint(work->messageManager, &work->menuWindow[0], 0x5e, &work->print);
        Partner_TouchPrint(work->messageManager, &work->menuWindow[1], 0x73, &work->print);
    }
    return WT_SEQUENCE_MAIN;
}

static void Partner_ChangePage(WorldTradeWork *work) {
    loadBGScreenToVramByNarcNoReserveNegAlign(ARCID_WORLDTRADE, 30, 1, 0, 0x800, TRUE, HEAPID_WORLD_TRADE);
    Partner_TrainerInfoPrint(&work->infoWindow[10], work->infoString[0], work->infoString[1], &work->print);
    Partner_WantPokemonInfoPrint(&work->infoWindow[15], work->messageManager, work->monsNameManager,
                                 &work->downloadPokemonData[work->touchTrainerPosition].wantSimple, &work->print);
}

static int Partner_SubSequencePageChange(WorldTradeWork *work) {
    Partner_ChangePage(work);
    work->subprocessSequence = PARTNER_SEQUENCE_MAIN;
    return WT_SEQUENCE_MAIN;
}

// Slides the screens in from the search screen
static int Partner_SubSequenceReturnScreen1(WorldTradeWork *work) {
    work->drawOffset++;
    if (GFL_WipeIsFinished()) {
        work->drawOffset = 0;
        work->subprocessSequence = PARTNER_SEQUENCE_MAIN;
        CellActor_SetVisible(work->partnerCursorActor, TRUE);
    }
    return WT_SEQUENCE_MAIN;
}

// Slides the screens back to the search screen
static int Partner_SubSequenceExchangeScreen2(WorldTradeWork *work) {
    work->drawOffset--;
    if (GFL_WipeIsFinished()) {
        GX_SetDispSelect(GX_DISP_SELECT_SUB_MAIN);
        work->subprocessSequence = PARTNER_SEQUENCE_END;
        WorldTrade_SubProcessChange(work, WORLD_TRADE_SEARCH, WT_MODE_SEARCH_PARTNER_RETURN);
        work->drawOffset = 16;
    }
    return WT_SEQUENCE_MAIN;
}

static int Partner_SubSequenceMessageWait(WorldTradeWork *work) {
    if (!WorldTrade_PrintIsBusy(&work->print)) {
        work->subprocessSequence = work->subprocessNextSequence;
    }
    return WT_SEQUENCE_MAIN;
}

static void Partner_SubSequenceMessagePrint(WorldTradeWork *work, int messageNumber, int wait, int flag, u16 data) {
    BmpWindow *win;

    GFL_MessageDataLoadStringBuffer(work->messageManager, messageNumber, work->talkString);
    GFL_BitmapFill(BmpWindow_GetBitmap(work->messageWindow), 15);
    BmpWindow_DrawFrame(work->messageWindow, 0, 1, 2);
    WorldTrade_Print(work->messageWindow, 0, work->talkString, 0, 0, &work->print);
    win = work->messageWindow;
    BmpWindow_FlushChar(win);
    BmpWindow_FlushMap(win);
    GFL_BGSystemLoadScript(BmpWindow_GetBGIndex(win));
}

static void Partner_PokemonLabelPrint(MessageData *messageManager, BmpWindow **win, int msg, WorldTradePrint *print,
                                      u16 color) {
    StringBuf *str = GFL_MessageDataLoadStringBufferNew(messageManager, msg);

    WorldTrade_SystemPrint(win[0], str, 0, 2, WT_TEXT_ALIGN_LEFT, color, print);
    GFL_StringBufFree(str);
}

static void Partner_TouchPrint(MessageData *messageManager, BmpWindow **win, int msg, WorldTradePrint *print) {
    StringBuf *str = GFL_MessageDataLoadStringBufferNew(messageManager, msg);
    BmpWindow *window;

    WorldTrade_TouchPrint(win[0], str, 0, 0, WT_TEXT_ALIGN_CENTER, 0x3c40, print);
    window = win[0];
    BmpWindow_FlushChar(window);
    BmpWindow_FlushMap(window);
    GFL_BGSystemLoadScript(BmpWindow_GetBGIndex(window));
    GFL_StringBufFree(str);
}

static void Partner_WantPokemonInfoPrint(BmpWindow **win, MessageData *gtcMessage, MessageData *monsName,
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

static void Partner_TrainerInfoPrint(BmpWindow **win, StringBuf *str1, StringBuf *str2, WorldTradePrint *print) {
    GFL_BitmapFill(BmpWindow_GetBitmap(win[0]), 0);
    GFL_BitmapFill(BmpWindow_GetBitmap(win[1]), 0);
    if (str1 != NULL) {
        WorldTrade_SystemPrint(win[0], str1, 0, 0, WT_TEXT_ALIGN_LEFT, 0x440, print);
    }
    if (str2 != NULL) {
        WorldTrade_SystemPrint(win[1], str2, 0, 0, WT_TEXT_ALIGN_LEFT, 0x440, print);
    }
}

static void Partner_SlideScreenVFunction(WorldTradeWork *work) {
    GFL_BGSystemMoveBG(0, BG_MOVE_SET_Y, work->drawOffset);
    GFL_BGSystemMoveBG(1, BG_MOVE_SET_Y, work->drawOffset);
    GFL_BGSystemMoveBG(2, BG_MOVE_SET_Y, work->drawOffset);
    GFL_BGSystemMoveBG(3, BG_MOVE_SET_Y, work->drawOffset);
    GFL_BGSystemMoveBG(4, BG_MOVE_SET_Y, -work->drawOffset);
    GFL_BGSystemMoveBG(5, BG_MOVE_SET_Y, -32 - work->drawOffset);
    GFL_BGSystemMoveBG(6, BG_MOVE_SET_Y, -work->drawOffset);
    GFL_BGSystemMoveBG(7, BG_MOVE_SET_Y, -work->drawOffset);
}
