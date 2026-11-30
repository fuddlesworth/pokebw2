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
#define MY_POKEMON_INFO_WINDOW_NUMBER 14

typedef struct {
    int x;
    int y;
    int w;
    int h;
} MyPokemonWindowPosition;

static void MyPokemon_BgInit(void);
static void MyPokemon_BgExit(void);
static void MyPokemon_BgGraphicSet(WorldTradeWork *work);
static void MyPokemon_SetCellActor(WorldTradeWork *work);
static void MyPokemon_DelCellActor(WorldTradeWork *work);
static void MyPokemon_BmpWindowInit(WorldTradeWork *work);
static void MyPokemon_BmpWindowDelete(WorldTradeWork *work);
static void MyPokemon_InitWork(WorldTradeWork *work);
static void MyPokemon_FreeWork(WorldTradeWork *work);
static int MyPokemon_SubSequenceStart(WorldTradeWork *work);
static int MyPokemon_SubSequenceMain(WorldTradeWork *work);
static int MyPokemon_SubSequenceEnd(WorldTradeWork *work);
static int MyPokemon_SubSequenceYesNumber(WorldTradeWork *work);
static int MyPokemon_SubSequenceYesNoSelect(WorldTradeWork *work);
static int MyPokemon_SubSequenceSelectList(WorldTradeWork *work);
static int MyPokemon_SubSequenceSelectWait(WorldTradeWork *work);
static int MyPokemon_SubSequenceMessageWait(WorldTradeWork *work);
static int MyPokemon_SubSequenceMessage1MinWait(WorldTradeWork *work);
static void MyPokemon_SubSequenceMessagePrint(WorldTradeWork *work, int messageNumber, int wait, int flag, u16 data,
                                              PartyPkm *pkm);
static u16 MyPokemon_SexMarkColor(int sex);
static void MyPokemon_WantPokemonPrintReWrite(WorldTradeWork *work);

static int (*sMyPokemonSubSequenceTable[])(WorldTradeWork *work) = {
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

int WorldTrade_MyPokemon_Init(WorldTradeWork *work, int seq) {
    PartyPkm *pkm = WorldTradeData_GetPkmPtr(work->param->worldTrade_data);

    MyPokemon_InitWork(work);
    MyPokemon_BgInit();
    WorldTrade_SubLcdBgInit(work, 0, 0);
    MyPokemon_BgGraphicSet(work);
    MyPokemon_BmpWindowInit(work);
    MyPokemon_SetCellActor(work);

    WorldTrade_MyPokemonInfoPrint(work->messageManager, work->monsNameManager, work->wordSet, &work->infoWindow[0],
                                  PokemonParty_GetBoxPkm(pkm), &work->uploadPokemonData.postSimple, &work->print);
    WorldTrade_PokemonInfoPrint2(work->messageManager, &work->infoWindow[7], GetPlayerName(work->param->mystatus), pkm,
                                 &work->infoWindow[12], &work->print);
    WorldTrade_MyPokemonWantPrint(
        work->messageManager, work->monsNameManager, work->wordSet, &work->infoWindow[9],
        work->uploadPokemonData.wantSimple.characterNo, work->uploadPokemonData.wantSimple.gender,
        WorldTrade_LevelTermGet(work->uploadPokemonData.wantSimple.level_min,
                                work->uploadPokemonData.wantSimple.level_max, LEVEL_PRINT_TABLE_DEPOSIT),
        &work->print);
    WorldTrade_TransPokemonGraphic(pkm);

    GFL_WipeSet(WIPE_MODE_MAIN, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, 0, 6, 1, HEAPID_WORLD_TRADE);
    work->subprocessSequence = MY_POKEMON_SEQUENCE_START;
    work->subLcdBgKeep = 0;
    return WT_SEQUENCE_FADEIN;
}

int WorldTrade_MyPokemon_Main(WorldTradeWork *work, int seq) {
    return sMyPokemonSubSequenceTable[work->subprocessSequence](work);
}

int WorldTrade_MyPokemon_End(WorldTradeWork *work, int seq) {
    MyPokemon_DelCellActor(work);
    MyPokemon_FreeWork(work);
    MyPokemon_BmpWindowDelete(work);
    MyPokemon_BgExit();
    WorldTrade_SubLcdBgExit(work);
    CellActor_SetVisible(work->promptDsActor, FALSE);
    WorldTrade_SubProcessUpdate(work);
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
    GFL_BGSystemClearCharCore(2, 32, 0, HEAPID_WORLD_TRADE);
    GFL_BGSystemClearCharCore(3, 32, 0, HEAPID_WORLD_TRADE);
}

static void MyPokemon_BgExit(void) {
    GFL_BGSystemReleaseBG(0);
    GFL_BGSystemReleaseBG(1);
    GFL_BGSystemReleaseBG(2);
    GFL_BGSystemReleaseBG(3);
}

static void MyPokemon_BgGraphicSet(WorldTradeWork *work) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_WORLDTRADE, HEAPID_WORLD_TRADE);

    GFL_G2DIOLoadArcNCLRDefault(arc, 6, 0, 0, 0x60, HEAPID_WORLD_TRADE);
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, 0, 0x1a0, 0x20, HEAPID_WORLD_TRADE);
    LoadSystemMessageBox(2, 1, 14, 0, HEAPID_WORLD_TRADE);
    LoadSystemMessageBox(2, 31, 11, 0, HEAPID_WORLD_TRADE);
    GFL_BGSystemLoadArcNCGRStatic(arc, 16, 1, 0, 0, TRUE, HEAPID_WORLD_TRADE);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 22, 1, 0, 0x600, TRUE, HEAPID_WORLD_TRADE);
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, 4, 0x20, 0x20, HEAPID_WORLD_TRADE);
    WorldTrade_SubLcdWindowGraphicSet(work);
    GFL_ArcToolFree(arc);
}

static void MyPokemon_SetCellActor(WorldTradeWork *work) {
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
    CellActor_SetBgPriority(work->pokemonActor, 1);
    CellActor_SetVisible(work->pokemonActor, TRUE);
    GFL_NetSetIconScreen(FALSE, HEAPID_WORLD_TRADE);
}

static void MyPokemon_DelCellActor(WorldTradeWork *work) {
    CellActor_Delete(work->pokemonActor);
}

// The windows of the Pokémon's information
static const MyPokemonWindowPosition sMyPokemonInfoWindowPosition[MY_POKEMON_INFO_WINDOW_NUMBER] = {
    { 2, 1, 12, 2 },  { 7, 4, 9, 2 },    { 11, 1, 4, 2 },  { 14, 1, 4, 2 },  { 1, 10, 6, 2 },
    { 7, 10, 13, 2 }, { 1, 4, 6, 2 },    { 1, 13, 10, 2 }, { 12, 13, 8, 2 }, { 1, 16, 12, 2 },
    { 2, 18, 10, 2 }, { 13, 18, 12, 2 }, { 1, 7, 5, 2 },   { 7, 7, 9, 2 },
};

static void MyPokemon_BmpWindowInit(WorldTradeWork *work) {
    BmpWindow *win;
    int i;

    work->messageWindow = BmpWindow_CreateDynamic(2, 2, 21, 27, 2, 13, TRUE);
    GFL_BitmapFill(BmpWindow_GetBitmap(work->messageWindow), 0);
    win = work->messageWindow;
    BmpWindow_FlushChar(win);
    BmpWindow_FlushMap(win);
    GFL_BGSystemLoadScript(BmpWindow_GetBGIndex(win));

    work->menuWindow[0] = BmpWindow_CreateDynamic(2, 21, 15, 10, 4, 13, TRUE);
    win = work->menuWindow[0];
    BmpWindow_FlushChar(win);
    BmpWindow_FlushMap(win);
    GFL_BGSystemLoadScript(BmpWindow_GetBGIndex(win));

    for (i = 0; i < MY_POKEMON_INFO_WINDOW_NUMBER; i++) {
        work->infoWindow[i] =
            BmpWindow_CreateDynamic(3, sMyPokemonInfoWindowPosition[i].x, sMyPokemonInfoWindowPosition[i].y,
                                    sMyPokemonInfoWindowPosition[i].w, sMyPokemonInfoWindowPosition[i].h, 13, TRUE);
        GFL_BitmapFill(BmpWindow_GetBitmap(work->infoWindow[i]), 0);
        win = work->infoWindow[i];
        BmpWindow_FlushChar(win);
        BmpWindow_FlushMap(win);
        GFL_BGSystemLoadScript(BmpWindow_GetBGIndex(win));
    }

    WorldTrade_SubLcdExplainPut(work, 2);
}

static void MyPokemon_BmpWindowDelete(WorldTradeWork *work) {
    int i;

    WorldTrade_PrintClear(&work->print);
    BmpWindow_Free(work->explainWindow);
    BmpWindow_Free(work->messageWindow);
    BmpWindow_Free(work->menuWindow[0]);
    for (i = 0; i < MY_POKEMON_INFO_WINDOW_NUMBER; i++) {
        BmpWindow_Free(work->infoWindow[i]);
    }
}

static void MyPokemon_InitWork(WorldTradeWork *work) {
    int i;

    work->talkString = GFL_StringBufCreate(180, HEAPID_WORLD_TRADE);
    work->titleString = GFL_MessageDataLoadStringBufferNew(work->messageManager, 0x2d);
    for (i = 0; i < 10; i++) {
        work->infoString[i] = GFL_StringBufCreate(20, HEAPID_WORLD_TRADE);
    }
}

static void MyPokemon_FreeWork(WorldTradeWork *work) {
    int i;

    for (i = 0; i < 10; i++) {
        GFL_StringBufFree(work->infoString[i]);
    }
    GFL_StringBufFree(work->talkString);
    GFL_StringBufFree(work->titleString);
}

static int MyPokemon_SubSequenceStart(WorldTradeWork *work) {
    work->subprocessSequence = MY_POKEMON_SEQUENCE_MAIN;
    return WT_SEQUENCE_MAIN;
}

static int MyPokemon_SubSequenceMain(WorldTradeWork *work) {
    PartyPkm *pkm = WorldTradeData_GetPkmPtr(work->param->worldTrade_data);

    if ((GCTX_HIDGetPressedKeys() & PAD_BUTTON_A) || GFL_HIDIsTouchPressed()) {
        MyPokemon_SubSequenceMessagePrint(work, 5, 1, 0, 0xf0f, pkm);
        WorldTrade_SetNextSequence(work, MY_POKEMON_SEQUENCE_MESSAGE_WAIT, MY_POKEMON_SEQUENCE_SELECT_LIST);
        GFL_SoundSEPlay(0x54c);
    } else if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_B) {
        work->subprocessSequence = MY_POKEMON_SEQUENCE_END;
        WorldTrade_SubProcessChange(work, WORLD_TRADE_TITLE, 0);
        GFL_SoundSEPlay(0x551);
    }
    return WT_SEQUENCE_MAIN;
}

static int MyPokemon_SubSequenceEnd(WorldTradeWork *work) {
    GFL_WipeSet(WIPE_MODE_MAIN, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, 0, 6, 1, HEAPID_WORLD_TRADE);
    work->subprocessSequence = MY_POKEMON_SEQUENCE_START;
    return WT_SEQUENCE_FADEOUT;
}

static int MyPokemon_SubSequenceYesNumber(WorldTradeWork *work) {
    WorldTrade_TouchWindowYesNoMakeEx(work, 20, 0x16a, 8, 2, TRUE);
    WorldTrade_ClearPassive();
    WorldTrade_SetPassiveKeepBG2(TRUE);
    work->subprocessSequence = MY_POKEMON_SEQUENCE_YESNO_SELECT;
    return WT_SEQUENCE_MAIN;
}

static int MyPokemon_SubSequenceYesNoSelect(WorldTradeWork *work) {
    u32 ret = WorldTrade_TouchSwMain(work);

    if (ret == WT_YESNO_YES) {
        WorldTrade_TouchWindowYesNoDel(work);
        work->subprocessSequence = MY_POKEMON_SEQUENCE_END;
        work->subOutFlag = 1;
        WorldTrade_SubProcessChange(work, WORLD_TRADE_UPLOAD, WT_MODE_DOWNLOAD);
        MyPokemon_WantPokemonPrintReWrite(work);
    } else if (ret == WT_YESNO_COUNT) {
        WorldTrade_TouchWindowYesNoDel(work);
        work->subprocessSequence = MY_POKEMON_SEQUENCE_START;
        BmpWindow_ClearFrame(work->messageWindow, 0);
        MyPokemon_WantPokemonPrintReWrite(work);
    }
    return WT_SEQUENCE_MAIN;
}

static int MyPokemon_SubSequenceSelectList(WorldTradeWork *work) {
    work->menuList = ListMenuCore_CreateOptionList(2, HEAPID_WORLD_TRADE);
    ListMenuCore_AppendMessageOption(work->menuList, work->messageManager, 0x3d, MY_POKEMON_MENU_TAKE_BACK,
                                     HEAPID_WORLD_TRADE);
    ListMenuCore_AppendMessageOption(work->menuList, work->messageManager, 0x3e, MY_POKEMON_MENU_QUIT,
                                     HEAPID_WORLD_TRADE);
    WorldTrade_SelectBoxInit(work, 2, 2, 20);
    WorldTrade_SetPassiveKeepBG2(TRUE);
    work->subprocessSequence = MY_POKEMON_SEQUENCE_SELECT_WAIT;
    return WT_SEQUENCE_MAIN;
}

static int MyPokemon_SubSequenceSelectWait(WorldTradeWork *work) {
    PartyPkm *pkm;
    int ret = WorldTrade_SelectBoxMain(work);

    if (ret == MY_POKEMON_MENU_TAKE_BACK) {
        WorldTrade_SelectBoxEnd(work);
        ListMenuCore_FreeOptionList(work->menuList);
        pkm = WorldTradeData_GetPkmPtr(work->param->worldTrade_data);
        // A Pokémon with mail goes to the party, which must have room
        if (WorldTrade_PokemonMailCheck(pkm) && PokemonParty_GetPkmCount(work->param->myParty) == PARTY_SIZE) {
            MyPokemon_SubSequenceMessagePrint(work, 0x2a, 1, 0, 0xf0f, pkm);
            WorldTrade_SetNextSequence(work, MY_POKEMON_SEQUENCE_MESSAGE_WAIT, MY_POKEMON_SEQUENCE_MAIN);
            return WT_SEQUENCE_MAIN;
        }
        MyPokemon_SubSequenceMessagePrint(work, 6, 1, 0, 0xf0f, pkm);
        WorldTrade_SetNextSequence(work, MY_POKEMON_SEQUENCE_MESSAGE_WAIT, MY_POKEMON_SEQUENCE_YESNO);
        MyPokemon_WantPokemonPrintReWrite(work);
    } else if (ret == MY_POKEMON_MENU_QUIT || ret == BMP_MENU_LIST_CANCEL) {
        WorldTrade_SelectBoxEnd(work);
        ListMenuCore_FreeOptionList(work->menuList);
        work->subprocessSequence = MY_POKEMON_SEQUENCE_END;
        WorldTrade_SubProcessChange(work, WORLD_TRADE_TITLE, 0);
        MyPokemon_WantPokemonPrintReWrite(work);
    }
    return WT_SEQUENCE_MAIN;
}

static int MyPokemon_SubSequenceMessageWait(WorldTradeWork *work) {
    if (!WorldTrade_PrintIsBusy(&work->print)) {
        work->subprocessSequence = work->subprocessNextSequence;
    }
    return WT_SEQUENCE_MAIN;
}

static int MyPokemon_SubSequenceMessage1MinWait(WorldTradeWork *work) {
    if (!WorldTrade_PrintIsBusy(&work->print)) {
        work->wait++;
        if (work->wait > 45) {
            work->wait = 0;
            work->subprocessSequence = work->subprocessNextSequence;
        }
    }
    return WT_SEQUENCE_MAIN;
}

static void MyPokemon_SubSequenceMessagePrint(WorldTradeWork *work, int messageNumber, int wait, int flag, u16 data,
                                              PartyPkm *pkm) {
    StringBuf *str;
    BmpWindow *win;

    setPartyPokemonSpeciesNameToStringBuffer(work->wordSet, 0, pkm);
    str = GFL_MessageDataLoadStringBufferNew(work->messageManager, messageNumber);
    GFL_WordSetFormatStringBuffer(work->wordSet, work->talkString, str);
    GFL_BitmapFill(BmpWindow_GetBitmap(work->messageWindow), 15);
    BmpWindow_DrawFrame(work->messageWindow, 0, 1, 14);
    win = work->messageWindow;
    BmpWindow_FlushChar(win);
    BmpWindow_FlushMap(win);
    GFL_BGSystemLoadScript(BmpWindow_GetBGIndex(win));
    WorldTrade_Print(work->messageWindow, 0, work->talkString, 0, 0, &work->print);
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

void WorldTrade_MyPokemonInfoPrint(MessageData *messageManager, MessageData *monsNameManager, WordSet *wordSet,
                                   BmpWindow **win, BoxPkm *pkm, Dpw_Tr_PokemonDataSimple *post,
                                   WorldTradePrint *print) {
    StringBuf *stringBuffer;
    StringBuf *sexbuf;
    StringBuf *levelLabel;
    StringBuf *levelbuf;
    StringBuf *itemLabel;
    StringBuf *nameLabel;
    StringBuf *namebuf = GFL_StringBufCreate(26, HEAPID_WORLD_TRADE);
    StringBuf *itembuf = GFL_StringBufCreate(38, HEAPID_WORLD_TRADE);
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
    levelbuf = WorldTrade_ExpandMessage(wordSet, messageManager, 0x71, HEAPID_WORLD_TRADE);
    stringBuffer = GFL_MessageDataLoadStringBufferNew(monsNameManager, monsno);
    setItemNameToStringBuffer(itembuf, itemNumber, HEAPID_WORLD_TRADE);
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

void WorldTrade_PokemonInfoPrint2(MessageData *messageManager, BmpWindow **win, u16 *name, PartyPkm *pkm,
                                  BmpWindow **oyaWindow, WorldTradePrint *print) {
    StringBuf *ownerbuf;
    StringBuf *ownerLabel;
    StringBuf *oyaLabel;
    StringBuf *oyabuf;

    ownerbuf = GFL_StringBufCreate(34, HEAPID_WORLD_TRADE);
    oyabuf = GFL_StringBufCreate(34, HEAPID_WORLD_TRADE);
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
                                                      POKEMON_GRAPHIC_DIRECTION_FRONT, HEAPID_WORLD_TRADE);
    u32 arcId;
    u32 palette;

    DC_FlushRange(charData->pRawData, 0x1200);
    GX_LoadOBJ(charData->pRawData, 0x3f80, 0x1200);
    GFL_HeapFree(buf);

    arcId = GetPokemonGraphicsARCID();
    palette = GetPokemonPaletteDataNumber(
        arcId, PokemonParty_GetParam(pkm, PKM_PARAM_SPECIES, NULL), PokemonParty_GetParam(pkm, PKM_PARAM_FORM, NULL),
        PokemonParty_GetParam(pkm, PKM_PARAM_SEX, NULL), PokemonParty_IsRare(pkm), 0, 0);
    GFL_BGSystemLoadNCLRDefault(GetPokemonGraphicsARCID(), palette, 1, 0x1a0, 0x20, HEAPID_WORLD_TRADE);
}

static void MyPokemon_WantPokemonPrintReWrite(WorldTradeWork *work) {
    WorldTrade_MyPokemonWantPrint(
        work->messageManager, work->monsNameManager, work->wordSet, &work->infoWindow[9],
        work->uploadPokemonData.wantSimple.characterNo, work->uploadPokemonData.wantSimple.gender,
        WorldTrade_LevelTermGet(work->uploadPokemonData.wantSimple.level_min,
                                work->uploadPokemonData.wantSimple.level_max, LEVEL_PRINT_TABLE_DEPOSIT),
        &work->print);
}
