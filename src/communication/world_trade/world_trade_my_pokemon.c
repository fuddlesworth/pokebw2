#include "types.h"
#include "communication/world_trade/world_trade_local.h"
#include "constants/arc.h"
#include "constants/pokemon.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_gf_standard.h"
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
#include "nitro/os.h"
#include "nnsys/g2d.h"
#include "pml/pml_item.h"
#include "pml/pml_pokemon_graphic.h"
#include "pml/pml_pokemon_party.h"
#include "system/player/player_my_status.h"
#include "system/player/player_world_trade_data.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_bmp_menu_list.h"
#include "system/ui/ui_bmp_window_frame.h"
#include "system/ui/ui_wipe.h"
#include "system/ui/ui_word_set.h"

// Actions of the deposited Pokemon menu, in selected-row-plus-one order.
enum {
    MY_POKEMON_MENU_TAKE_BACK = 1,
    MY_POKEMON_MENU_QUIT = 2,
};

// The Global Trade Station's screen of the Pokémon the player deposited, where they can take it back. The file's name
// is a guess, as the ROM doesn't give it, and so are the names of its functions

enum {
    MY_POKEMON_SEQUENCE_START,
    MY_POKEMON_SEQUENCE_MAIN,
    MY_POKEMON_SEQUENCE_END,
    MY_POKEMON_SEQUENCE_MESSAGE_WAIT,
    MY_POKEMON_SEQUENCE_MESSAGE_1MIN_WAIT,
    MY_POKEMON_SEQUENCE_YESNO,
    MY_POKEMON_SEQUENCE_YESNO_SELECT,
    MY_POKEMON_SEQUENCE_SELECT_LIST,
    MY_POKEMON_SEQUENCE_SELECT_WAIT,
};

// How many windows of information the screen has
#define MY_POKEMON_INFOWIN_NUMBER 14

typedef struct {
    int x;
    int y;
    int w;
    int h;
} MyPokemonWindowPosition;

static void MyPokemon_BgInit(void);
static void MyPokemon_BgExit(void);
static void MyPokemon_BgGraphicSet(WorldTradeWork *wk);
static void MyPokemon_SetCellActor(WorldTradeWork *wk);
static void MyPokemon_DelCellActor(WorldTradeWork *wk);
static void MyPokemon_BmpWindowInit(WorldTradeWork *wk);
static void MyPokemon_BmpWindowDelete(WorldTradeWork *wk);
static void MyPokemon_InitWork(WorldTradeWork *wk);
static void MyPokemon_FreeWork(WorldTradeWork *wk);
static int MyPokemon_SubSequenceStart(WorldTradeWork *wk);
static int MyPokemon_SubSequenceMain(WorldTradeWork *wk);
static int MyPokemon_SubSequenceEnd(WorldTradeWork *wk);
static int MyPokemon_SubSequenceYesNumber(WorldTradeWork *wk);
static int MyPokemon_SubSequenceYesNoSelect(WorldTradeWork *wk);
static int MyPokemon_SubSequenceSelectList(WorldTradeWork *wk);
static int MyPokemon_SubSequenceSelectWait(WorldTradeWork *wk);
static int MyPokemon_SubSequenceMessageWait(WorldTradeWork *wk);
static int MyPokemon_SubSequenceMessage1MinWait(WorldTradeWork *wk);
static void MyPokemon_SubSequenceMessagePrint(WorldTradeWork *wk, int messageNumber, int wait, int flag, u16 dat,
                                              PartyPkm *pkm);
static u16 MyPokemon_SexMarkColor(int sex);
static void MyPokemon_WantPokemonPrintReWrite(WorldTradeWork *wk);

static int (*sMyPokemonSubSequenceTable[])(WorldTradeWork *wk) = {
    MyPokemon_SubSequenceStart,
    MyPokemon_SubSequenceMain,
    MyPokemon_SubSequenceEnd,
    MyPokemon_SubSequenceMessageWait,
    MyPokemon_SubSequenceMessage1MinWait,
    MyPokemon_SubSequenceYesNumber,
    MyPokemon_SubSequenceYesNoSelect,
    MyPokemon_SubSequenceSelectList,
    MyPokemon_SubSequenceSelectWait,
};

int WorldTrade_MyPokemon_Init(WorldTradeWork *wk, int seq) {
    PartyPkm *pkm = WorldTradeData_GetPkmPtr(wk->param->worldtrade_data);

    MyPokemon_InitWork(wk);
    MyPokemon_BgInit();
    WorldTrade_SubLcdBgInit(wk, 0, 0);
    MyPokemon_BgGraphicSet(wk);
    MyPokemon_BmpWindowInit(wk);
    MyPokemon_SetCellActor(wk);

    WorldTrade_MyPokemonInfoPrint(wk->messageManager, wk->monsNameManager, wk->wordSet, &wk->infoWindow[0],
                                  PokemonParty_GetBoxPkm(pkm), &wk->uploadPokemonData.postSimple, &wk->print);
    WorldTrade_PokemonInfoPrint2(wk->messageManager, &wk->infoWindow[7], GetPlayerName(wk->param->mystatus), pkm,
                                 &wk->infoWindow[12], &wk->print);
    WorldTrade_MyPokemonWantPrint(wk->messageManager, wk->monsNameManager, wk->wordSet, &wk->infoWindow[9],
                                  wk->uploadPokemonData.wantSimple.characterNo, wk->uploadPokemonData.wantSimple.gender,
                                  WorldTrade_LevelTermGet(wk->uploadPokemonData.wantSimple.level_min,
                                                          wk->uploadPokemonData.wantSimple.level_max,
                                                          LEVEL_PRINT_TABLE_DEPOSIT),
                                  &wk->print);
    WorldTrade_TransPokemonGraphic(pkm);

    GFL_WipeSet(WIPE_MODE_MAIN, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, 0, 6, 1, HEAPID_WORLDTRADE);
    wk->subprocessSequence = MY_POKEMON_SEQUENCE_START;
    wk->subLcdBgKeep = 0;
    return WT_SEQUENCE_FADEIN;
}

int WorldTrade_MyPokemon_Main(WorldTradeWork *wk, int seq) {
    return sMyPokemonSubSequenceTable[wk->subprocessSequence](wk);
}

int WorldTrade_MyPokemon_End(WorldTradeWork *wk, int seq) {
    MyPokemon_DelCellActor(wk);
    MyPokemon_FreeWork(wk);
    MyPokemon_BmpWindowDelete(wk);
    MyPokemon_BgExit();
    WorldTrade_SubLcdBgExit(wk);
    CellActor_SetVisible(wk->promptDsActor, FALSE);
    WorldTrade_SubProcessUpdate(wk);
    return WT_SEQUENCE_INIT;
}

static void MyPokemon_BgInit(void) {
    {
        BGSystemLCDConfig config = { GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BGMODE_0, GX_BG0_AS_3D };
        u32 enabled = GFL_BGSystemGetEnabledBGsB();

        GFL_BGSystemSetLCDConfig(&config);
        GFL_BGSystemSetEnabledBGsB(enabled);
    }
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_BG1 | GX_PLANEMASK_BG2 | GX_PLANEMASK_OBJ, TRUE);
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
    GFL_BGSystemClearCharCore(2, 32, 0, HEAPID_WORLDTRADE);
    GFL_BGSystemClearCharCore(3, 32, 0, HEAPID_WORLDTRADE);
}

static void MyPokemon_BgExit(void) {
    GFL_BGSystemReleaseBG(0);
    GFL_BGSystemReleaseBG(1);
    GFL_BGSystemReleaseBG(2);
    GFL_BGSystemReleaseBG(3);
}

static void MyPokemon_BgGraphicSet(WorldTradeWork *wk) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_WORLDTRADE, HEAPID_WORLDTRADE);

    GFL_G2DIOLoadArcNCLRDefault(arc, 6, 0, 0, 0x60, HEAPID_WORLDTRADE);
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, 0, 0x1a0, 0x20, HEAPID_WORLDTRADE);
    LoadSystemMessageBox(2, 1, 14, 0, HEAPID_WORLDTRADE);
    LoadSystemMessageBox(2, 31, 11, 0, HEAPID_WORLDTRADE);
    GFL_BGSystemLoadArcNCGRStatic(arc, 16, 1, 0, 0, TRUE, HEAPID_WORLDTRADE);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 22, 1, 0, 0x600, TRUE, HEAPID_WORLDTRADE);
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, 4, 0x20, 0x20, HEAPID_WORLDTRADE);
    WorldTrade_SubLcdWindowGraphicSet(wk);
    GFL_ArcToolFree(arc);
}

static void MyPokemon_SetCellActor(WorldTradeWork *wk) {
    CellActorSetup setup;

    MI_CpuFill8(&setup, 0, sizeof(CellActorSetup));
    setup.x = 208;
    setup.y = 58;
    wk->pokemonActor = CellActor_Create(
        wk->cellActorUnit, wk->cellActorResource[WT_CELL_ACTOR_RESOURCE_MAIN][WT_CELL_ACTOR_RESOURCE_CHAR],
        wk->cellActorResource[WT_CELL_ACTOR_RESOURCE_MAIN][WT_CELL_ACTOR_RESOURCE_PLTT],
        wk->cellActorResource[WT_CELL_ACTOR_RESOURCE_MAIN][WT_CELL_ACTOR_RESOURCE_CELL], &setup, 0, HEAPID_WORLDTRADE);
    CellActor_SetAutoAnim(wk->pokemonActor, TRUE);
    CellActor_SetSequence(wk->pokemonActor, 36);
    CellActor_SetBgPriority(wk->pokemonActor, 1);
    CellActor_SetVisible(wk->pokemonActor, TRUE);
    GFL_NetSetIconScreen(FALSE, HEAPID_WORLDTRADE);
}

static void MyPokemon_DelCellActor(WorldTradeWork *wk) {
    CellActor_Delete(wk->pokemonActor);
}

// The windows of the Pokémon's information
static const MyPokemonWindowPosition sMyPokemonInfoWindowPosition[MY_POKEMON_INFOWIN_NUMBER] = {
    { 2, 1, 12, 2 },  { 7, 4, 9, 2 },    { 11, 1, 4, 2 },  { 14, 1, 4, 2 },  { 1, 10, 6, 2 },
    { 7, 10, 13, 2 }, { 1, 4, 6, 2 },    { 1, 13, 10, 2 }, { 12, 13, 8, 2 }, { 1, 16, 12, 2 },
    { 2, 18, 10, 2 }, { 13, 18, 12, 2 }, { 1, 7, 5, 2 },   { 7, 7, 9, 2 },
};

static void MyPokemon_BmpWindowInit(WorldTradeWork *wk) {
    BmpWin *win;
    int i;

    wk->msgWin = BmpWindow_CreateDynamic(2, 2, 21, 27, 2, 13, TRUE);
    GFL_BitmapFill(BmpWindow_GetBitmap(wk->msgWin), 0);
    win = wk->msgWin;
    BmpWindow_FlushChar(win);
    BmpWindow_FlushMap(win);
    GFL_BGSystemLoadScript(BmpWindow_GetBGIndex(win));

    wk->menuWin[0] = BmpWindow_CreateDynamic(2, 21, 15, 10, 4, 13, TRUE);
    win = wk->menuWin[0];
    BmpWindow_FlushChar(win);
    BmpWindow_FlushMap(win);
    GFL_BGSystemLoadScript(BmpWindow_GetBGIndex(win));

    for (i = 0; i < MY_POKEMON_INFOWIN_NUMBER; i++) {
        wk->infoWindow[i] =
            BmpWindow_CreateDynamic(3, sMyPokemonInfoWindowPosition[i].x, sMyPokemonInfoWindowPosition[i].y,
                                    sMyPokemonInfoWindowPosition[i].w, sMyPokemonInfoWindowPosition[i].h, 13, TRUE);
        GFL_BitmapFill(BmpWindow_GetBitmap(wk->infoWindow[i]), 0);
        win = wk->infoWindow[i];
        BmpWindow_FlushChar(win);
        BmpWindow_FlushMap(win);
        GFL_BGSystemLoadScript(BmpWindow_GetBGIndex(win));
    }

    WorldTrade_SubLcdExplainPut(wk, 2);
}

static void MyPokemon_BmpWindowDelete(WorldTradeWork *wk) {
    int i;

    WorldTrade_PrintClear(&wk->print);
    BmpWindow_Free(wk->explainWindow);
    BmpWindow_Free(wk->msgWin);
    BmpWindow_Free(wk->menuWin[0]);
    for (i = 0; i < MY_POKEMON_INFOWIN_NUMBER; i++) {
        BmpWindow_Free(wk->infoWindow[i]);
    }
}

static void MyPokemon_InitWork(WorldTradeWork *wk) {
    int i;

    wk->talkString = GFL_StringBufCreate(180, HEAPID_WORLDTRADE);
    wk->titleString = GFL_MessageDataLoadStringBufferNew(wk->messageManager, 0x2d);
    for (i = 0; i < 10; i++) {
        wk->infoString[i] = GFL_StringBufCreate(20, HEAPID_WORLDTRADE);
    }
}

static void MyPokemon_FreeWork(WorldTradeWork *wk) {
    int i;

    for (i = 0; i < 10; i++) {
        GFL_StringBufFree(wk->infoString[i]);
    }
    GFL_StringBufFree(wk->talkString);
    GFL_StringBufFree(wk->titleString);
}

static int MyPokemon_SubSequenceStart(WorldTradeWork *wk) {
    wk->subprocessSequence = MY_POKEMON_SEQUENCE_MAIN;
    return WT_SEQUENCE_MAIN;
}

static int MyPokemon_SubSequenceMain(WorldTradeWork *wk) {
    PartyPkm *pkm = WorldTradeData_GetPkmPtr(wk->param->worldtrade_data);

    if ((GCTX_HIDGetPressedKeys() & PAD_BUTTON_A) || GFL_HIDIsTouchPressed()) {
        MyPokemon_SubSequenceMessagePrint(wk, 5, 1, 0, 0xf0f, pkm);
        WorldTrade_SetNextSequence(wk, MY_POKEMON_SEQUENCE_MESSAGE_WAIT, MY_POKEMON_SEQUENCE_SELECT_LIST);
        GFL_SoundSEPlay(0x54c);
    } else if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_B) {
        wk->subprocessSequence = MY_POKEMON_SEQUENCE_END;
        WorldTrade_SubProcessChange(wk, WORLDTRADE_TITLE, 0);
        GFL_SoundSEPlay(0x551);
    }
    return WT_SEQUENCE_MAIN;
}

static int MyPokemon_SubSequenceEnd(WorldTradeWork *wk) {
    GFL_WipeSet(WIPE_MODE_MAIN, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, 0, 6, 1, HEAPID_WORLDTRADE);
    wk->subprocessSequence = MY_POKEMON_SEQUENCE_START;
    return WT_SEQUENCE_FADEOUT;
}

static int MyPokemon_SubSequenceYesNumber(WorldTradeWork *wk) {
    WorldTrade_TouchWindowYesNoMakeEx(wk, 20, 0x16a, 8, 2, TRUE);
    WorldTrade_ClearPassive();
    WorldTrade_SetPassiveKeepBG2(TRUE);
    wk->subprocessSequence = MY_POKEMON_SEQUENCE_YESNO_SELECT;
    return WT_SEQUENCE_MAIN;
}

static int MyPokemon_SubSequenceYesNoSelect(WorldTradeWork *wk) {
    u32 ret = WorldTrade_TouchSwMain(wk);

    if (ret == WT_YESNO_YES) {
        WorldTrade_TouchWindowYesNoDel(wk);
        wk->subprocessSequence = MY_POKEMON_SEQUENCE_END;
        wk->subOutFlag = 1;
        WorldTrade_SubProcessChange(wk, WORLDTRADE_UPLOAD, WT_MODE_DOWNLOAD);
        MyPokemon_WantPokemonPrintReWrite(wk);
    } else if (ret == WT_YESNO_NUMBER) {
        WorldTrade_TouchWindowYesNoDel(wk);
        wk->subprocessSequence = MY_POKEMON_SEQUENCE_START;
        BmpWindow_ClearFrame(wk->msgWin, 0);
        MyPokemon_WantPokemonPrintReWrite(wk);
    }
    return WT_SEQUENCE_MAIN;
}

static int MyPokemon_SubSequenceSelectList(WorldTradeWork *wk) {
    wk->menuList = ListMenuCore_CreateOptionList(2, HEAPID_WORLDTRADE);
    ListMenuCore_AppendMessageOption(wk->menuList, wk->messageManager, 0x3d, MY_POKEMON_MENU_TAKE_BACK,
                                     HEAPID_WORLDTRADE);
    ListMenuCore_AppendMessageOption(wk->menuList, wk->messageManager, 0x3e, MY_POKEMON_MENU_QUIT, HEAPID_WORLDTRADE);
    WorldTrade_SelectBoxInit(wk, 2, 2, 20);
    WorldTrade_SetPassiveKeepBG2(TRUE);
    wk->subprocessSequence = MY_POKEMON_SEQUENCE_SELECT_WAIT;
    return WT_SEQUENCE_MAIN;
}

static int MyPokemon_SubSequenceSelectWait(WorldTradeWork *wk) {
    PartyPkm *pkm;
    int ret = WorldTrade_SelectBoxMain(wk);

    if (ret == MY_POKEMON_MENU_TAKE_BACK) {
        WorldTrade_SelectBoxEnd(wk);
        ListMenuCore_FreeOptionList(wk->menuList);
        pkm = WorldTradeData_GetPkmPtr(wk->param->worldtrade_data);
        // A Pokémon with mail goes to the party, which must have room
        if (WorldTrade_PokemonMailCheck(pkm) && PokemonParty_GetPkmCount(wk->param->myparty) == PARTY_SIZE) {
            MyPokemon_SubSequenceMessagePrint(wk, 0x2a, 1, 0, 0xf0f, pkm);
            WorldTrade_SetNextSequence(wk, MY_POKEMON_SEQUENCE_MESSAGE_WAIT, MY_POKEMON_SEQUENCE_MAIN);
            return WT_SEQUENCE_MAIN;
        }
        MyPokemon_SubSequenceMessagePrint(wk, 6, 1, 0, 0xf0f, pkm);
        WorldTrade_SetNextSequence(wk, MY_POKEMON_SEQUENCE_MESSAGE_WAIT, MY_POKEMON_SEQUENCE_YESNO);
        MyPokemon_WantPokemonPrintReWrite(wk);
    } else if (ret == MY_POKEMON_MENU_QUIT || ret == BMPMENULIST_CANCEL) {
        WorldTrade_SelectBoxEnd(wk);
        ListMenuCore_FreeOptionList(wk->menuList);
        wk->subprocessSequence = MY_POKEMON_SEQUENCE_END;
        WorldTrade_SubProcessChange(wk, WORLDTRADE_TITLE, 0);
        MyPokemon_WantPokemonPrintReWrite(wk);
    }
    return WT_SEQUENCE_MAIN;
}

static int MyPokemon_SubSequenceMessageWait(WorldTradeWork *wk) {
    if (!WorldTrade_PrintIsBusy(&wk->print)) {
        wk->subprocessSequence = wk->subprocessNextSequence;
    }
    return WT_SEQUENCE_MAIN;
}

static int MyPokemon_SubSequenceMessage1MinWait(WorldTradeWork *wk) {
    if (!WorldTrade_PrintIsBusy(&wk->print)) {
        wk->wait++;
        if (wk->wait > 45) {
            wk->wait = 0;
            wk->subprocessSequence = wk->subprocessNextSequence;
        }
    }
    return WT_SEQUENCE_MAIN;
}

static void MyPokemon_SubSequenceMessagePrint(WorldTradeWork *wk, int messageNumber, int wait, int flag, u16 dat,
                                              PartyPkm *pkm) {
    StrBuf *str;
    BmpWin *win;

    setPartyPokemonSpeciesNameToStringBuffer(wk->wordSet, 0, pkm);
    str = GFL_MessageDataLoadStringBufferNew(wk->messageManager, messageNumber);
    GFL_WordSetFormatStringBuffer(wk->wordSet, wk->talkString, str);
    GFL_BitmapFill(BmpWindow_GetBitmap(wk->msgWin), 15);
    BmpWindow_DrawFrame(wk->msgWin, 0, 1, 14);
    win = wk->msgWin;
    BmpWindow_FlushChar(win);
    BmpWindow_FlushMap(win);
    GFL_BGSystemLoadScript(BmpWindow_GetBGIndex(win));
    WorldTrade_Print(wk->msgWin, 0, wk->talkString, 0, 0, &wk->print);
    GFL_StringBufFree(str);
}

// The color of the gender mark
static u16 MyPokemon_SexMarkColor(int sex) {
    switch (sex) {
    case 0:
        return 0;
    case WT_POKEMON_SEX_MALE:
        return 0x14c0;
    case WT_POKEMON_SEX_FEMALE:
        return 0xc80;
    }
    return 0;
}

void WorldTrade_MyPokemonInfoPrint(MsgData *messageManager, MsgData *monsNameManager, WordSet *wordSet, BmpWin **win,
                                   BoxPkm *pkm, Dpw_Tr_PokemonDataSimple *post, WorldTradePrint *print) {
    StrBuf *stringBuffer;
    StrBuf *sexbuf;
    StrBuf *levelLabel;
    StrBuf *levelbuf;
    StrBuf *itemLabel;
    StrBuf *nameLabel;
    StrBuf *namebuf = GFL_StringBufCreate(26, HEAPID_WORLDTRADE);
    StrBuf *itembuf = GFL_StringBufCreate(38, HEAPID_WORLDTRADE);
    int sex;
    int level;
    int itemNumber;
    int i;
    int monsno;
    int showSex;

    PML_PkmGetParam(pkm, PKM_PARAM_NICKNAME, namebuf);
    monsno = post->characterNo;
    sex = post->gender;
    level = post->level;
    itemNumber = PML_PkmGetParam(pkm, PKM_PARAM_ITEM, NULL);
    showSex = PML_PkmGetParam(pkm, 0xad, NULL);

    itemLabel = GFL_MessageDataLoadStringBufferNew(messageManager, 0x4f);
    sexbuf = GFL_MessageDataLoadStringBufferNew(messageManager, WorldTrade_SexStringTable[sex]);
    levelLabel = GFL_MessageDataLoadStringBufferNew(messageManager, 0x70);
    WordSetNumber(wordSet, 3, level, 3, 0, TRUE);
    levelbuf = WorldTrade_ExpandMessage(wordSet, messageManager, 0x71, HEAPID_WORLDTRADE);
    stringBuffer = GFL_MessageDataLoadStringBufferNew(monsNameManager, monsno);
    setItemNameToStringBuffer(itembuf, itemNumber, HEAPID_WORLDTRADE);
    nameLabel = GFL_MessageDataLoadStringBufferNew(messageManager, 0x41);

    for (i = 0; i < 6; i++) {
        GFL_BitmapFill(BmpWindow_GetBitmap(win[i]), 0);
    }

    WorldTrade_SystemPrint(win[0], namebuf, 0, 0, WT_TEXT_ALIGN_LEFT, 0x440, print);
    if (sex != WT_POKEMON_SEX_GENDERLESS && showSex) {
        WorldTrade_SystemPrint(win[0], sexbuf, 64, 0, WT_TEXT_ALIGN_LEFT, MyPokemon_SexMarkColor(sex), print);
    }
    WorldTrade_SystemPrint(win[1], stringBuffer, 7, 0, WT_TEXT_ALIGN_LEFT, 0x440, print);
    WorldTrade_SystemPrint(win[2], levelLabel, 0, 0, WT_TEXT_ALIGN_LEFT, 0x440, print);
    WorldTrade_SystemPrint(win[3], levelbuf, 0, 0, WT_TEXT_ALIGN_LEFT, 0x440, print);
    WorldTrade_SystemPrint(win[4], itemLabel, 0, 0, WT_TEXT_ALIGN_LEFT, 0x3c40, print);
    WorldTrade_SystemPrint(win[5], itembuf, 7, 0, WT_TEXT_ALIGN_LEFT, 0x440, print);
    WorldTrade_SystemPrint(win[6], nameLabel, 0, 0, WT_TEXT_ALIGN_LEFT, 0x3c40, print);

    GFL_StringBufFree(itemLabel);
    GFL_StringBufFree(itembuf);
    GFL_StringBufFree(levelLabel);
    GFL_StringBufFree(levelbuf);
    GFL_StringBufFree(sexbuf);
    GFL_StringBufFree(namebuf);
    GFL_StringBufFree(stringBuffer);
    GFL_StringBufFree(nameLabel);
}

void WorldTrade_PokemonInfoPrint2(MsgData *messageManager, BmpWin **win, u16 *name, PartyPkm *pkm, BmpWin **oyaWindow,
                                  WorldTradePrint *print) {
    StrBuf *ownerbuf;
    StrBuf *ownerLabel;
    StrBuf *oyaLabel;
    StrBuf *oyabuf;

    ownerbuf = GFL_StringBufCreate(34, HEAPID_WORLDTRADE);
    oyabuf = GFL_StringBufCreate(34, HEAPID_WORLDTRADE);
    ownerLabel = GFL_MessageDataLoadStringBufferNew(messageManager, 0x37);
    GFL_StringBufLoadString(ownerbuf, name);
    oyaLabel = GFL_MessageDataLoadStringBufferNew(messageManager, 0xc2);
    PokemonParty_GetParam(pkm, PKM_PARAM_OT_NAME, oyabuf);

    WorldTrade_SystemPrint(win[0], ownerLabel, 0, 0, WT_TEXT_ALIGN_LEFT, 0x3c40, print);
    WorldTrade_SystemPrint(win[1], ownerbuf, 0, 0, WT_TEXT_ALIGN_LEFT, 0x440, print);
    WorldTrade_SystemPrint(oyaWindow[0], oyaLabel, 0, 0, WT_TEXT_ALIGN_LEFT, 0x3c40, print);
    WorldTrade_SystemPrint(oyaWindow[1], oyabuf, 7, 0, WT_TEXT_ALIGN_LEFT, 0x440, print);

    GFL_StringBufFree(ownerLabel);
    GFL_StringBufFree(ownerbuf);
    GFL_StringBufFree(oyaLabel);
    GFL_StringBufFree(oyabuf);
}

void WorldTrade_TransPokemonGraphic(PartyPkm *pkm) {
    NNSG2dCharacterData *charData;
    void *buf = LoadSingleCellSpindaGraphicsByBoxData(&charData, PokemonParty_GetBoxPkm(pkm),
                                                      POKEMON_GRAPHIC_DIRECTION_FRONT, HEAPID_WORLDTRADE);
    u32 arcId;
    u32 palette;

    DC_FlushRange(charData->pRawData, 0x1200);
    GX_LoadOBJ(charData->pRawData, 0x3f80, 0x1200);
    GFL_HeapFree(buf);

    arcId = GetPokemonGraphicsARCID();
    palette = GetPokemonPaletteDataNumber(
        arcId, PokemonParty_GetParam(pkm, PKM_PARAM_SPECIES, NULL), PokemonParty_GetParam(pkm, PKM_PARAM_FORM, NULL),
        PokemonParty_GetParam(pkm, PKM_PARAM_SEX, NULL), PokemonParty_IsRare(pkm), 0, 0);
    GFL_BGSystemLoadNCLRDefault(GetPokemonGraphicsARCID(), palette, 1, 0x1a0, 0x20, HEAPID_WORLDTRADE);
}

static void MyPokemon_WantPokemonPrintReWrite(WorldTradeWork *wk) {
    WorldTrade_MyPokemonWantPrint(wk->messageManager, wk->monsNameManager, wk->wordSet, &wk->infoWindow[9],
                                  wk->uploadPokemonData.wantSimple.characterNo, wk->uploadPokemonData.wantSimple.gender,
                                  WorldTrade_LevelTermGet(wk->uploadPokemonData.wantSimple.level_min,
                                                          wk->uploadPokemonData.wantSimple.level_max,
                                                          LEVEL_PRINT_TABLE_DEPOSIT),
                                  &wk->print);
}
