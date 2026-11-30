// The ROM names this file worldtrade_deposit.c.
#include "types.h"
#include "communication/world_trade/world_trade_local.h"
#include "constants/arc.h"
#include "constants/pokemon.h"
#include "constants/sound.h"
#include "constants/species.h"
#include "constants/version.h"
#include "dpw/dpw_tr.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_key.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "pml/pml_pokemon_party.h"
#include "pml/pml_pokemon_personal.h"
#include "system/player/player_my_status.h"
#include "system/save_data/save_data_pokedex.h"
#include "system/save_data/save_data_unity_tower.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_bmp_menu_list.h"
#include "system/ui/ui_bmp_window_frame.h"
#include "system/ui/ui_string_tool.h"
#include "system/ui/ui_wipe.h"
#include "system/ui/ui_word_set.h"

// The Global Trade Station's deposit screen, where the player says which Pokémon they want for the one they deposit,
// and the printing of Pokémon names, genders, levels and countries that the other screens share. The names are ours,
// guessed

// The number of species and one, the size of the regional Pokédex's table
#define MONSNO_TABLE_SIZE 650

// The initials of the Pokémon names
#define HEADWORD_NUMBER 10

#define LEVEL_SELECT_NUMBER 12

enum {
    DEPOSIT_SEQUENCE_START,
    DEPOSIT_SEQUENCE_MAIN,
    DEPOSIT_SEQUENCE_END,
    DEPOSIT_SEQUENCE_HEADWORD_SELECT_LIST,
    DEPOSIT_SEQUENCE_HEADWORD_SELECT_WAIT,
    DEPOSIT_SEQUENCE_POKENAME_SELECT_LIST,
    DEPOSIT_SEQUENCE_POKENAME_SELECT_WAIT,
    DEPOSIT_SEQUENCE_SEX_SELECT_MES,
    DEPOSIT_SEQUENCE_SEX_SELECT_LIST,
    DEPOSIT_SEQUENCE_SEX_SELECT_WAIT,
    DEPOSIT_SEQUENCE_LEVEL_SELECT_MES,
    DEPOSIT_SEQUENCE_LEVEL_SELECT_LIST,
    DEPOSIT_SEQUENCE_LEVEL_SELECT_WAIT,
    DEPOSIT_SEQUENCE_DEPOSITOK_MESSAGE,
    DEPOSIT_SEQUENCE_DEPOSIT_YESNO,
    DEPOSIT_SEQUENCE_DEPOSIT_YESNO_WAIT,
    DEPOSIT_SEQUENCE_MES_WAIT,
};

// A level condition and its text
typedef struct {
    u32 msg;
    s16 min;
    s16 max;
} WorldTradeLevelTerm;

// Where the countries of each initial start in the country list
typedef struct {
    u8 start;
    u8 head;
} WorldTradeNationHead;

// An option of a selection list and its value
typedef struct {
    u32 msg;
    s32 value;
} WorldTradeSelectItem;

static void Deposit_SubSequenceMessagePrint(WorldTradeWork *work, int messageNumber, int wait, int flag, u16 data);
static void Deposit_BgInit(void);
static void Deposit_BgExit(void);
static void Deposit_BgGraphicSet(WorldTradeWork *work);
static void Deposit_BmpWindowInit(WorldTradeWork *work);
static void Deposit_BmpWindowDelete(WorldTradeWork *work);
static void Deposit_SetCellActor(WorldTradeWork *work);
static void Deposit_DelCellActor(WorldTradeWork *work);
static void Deposit_InitWork(WorldTradeWork *work);
static void Deposit_FreeWork(WorldTradeWork *work);
static int Deposit_SubSequenceStart(WorldTradeWork *work);
static int Deposit_SubSequenceMain(WorldTradeWork *work);
static int Deposit_SubSequenceHeadwordSelectList(WorldTradeWork *work);
static int Deposit_SubSequenceHeadwordSelectWait(WorldTradeWork *work);
static int Deposit_SubSequencePokemonNameSelectList(WorldTradeWork *work);
static int Deposit_SubSequencePokemonNameSelectWait(WorldTradeWork *work);
static int Deposit_SubSequenceSexSelectMessage(WorldTradeWork *work);
static int Deposit_SubSequenceSexSelectList(WorldTradeWork *work);
static int Deposit_SubSequenceSexSelectWait(WorldTradeWork *work);
static int Deposit_SubSequenceLevelSelectMessage(WorldTradeWork *work);
static int Deposit_SubSequenceLevelSelectList(WorldTradeWork *work);
static int Deposit_SubSequenceLevelSelectWait(WorldTradeWork *work);
static int Deposit_SubSequenceDepositOkMessage(WorldTradeWork *work);
static int Deposit_SubSequenceDepositOkYesNumber(WorldTradeWork *work);
static int Deposit_SubSequenceDepositOkYesNoWait(WorldTradeWork *work);
static int Deposit_SubSequenceEnd(WorldTradeWork *work);
static int Deposit_SubSequenceMessageWait(WorldTradeWork *work);
static u16 Deposit_GetSexBaseColor(int sex);
static u16 Deposit_GetSexColor(int sex, u16 color);
static void Deposit_DepositPokemonDataMake(Dpw_Tr_Data *dtd, WorldTradeWork *work);
static int Deposit_PokemonNameSortListMake(ListMenuOption **menuList, MessageData *monsNameManager,
                                           MessageData *messageManager, u16 *table, u8 *sinnoh, int num, int select,
                                           PokemonDexSave *dex);
static u32 Deposit_BmpListMain(BmpMenuList *list, u16 *positionBackup);

static int (*sDepositSubSequenceTable[])(WorldTradeWork *work) = {
    Deposit_SubSequenceStart,
    Deposit_SubSequenceMain,
    Deposit_SubSequenceEnd,
    Deposit_SubSequenceHeadwordSelectList,
    Deposit_SubSequenceHeadwordSelectWait,
    Deposit_SubSequencePokemonNameSelectList,
    Deposit_SubSequencePokemonNameSelectWait,
    Deposit_SubSequenceSexSelectMessage,
    Deposit_SubSequenceSexSelectList,
    Deposit_SubSequenceSexSelectWait,
    Deposit_SubSequenceLevelSelectMessage,
    Deposit_SubSequenceLevelSelectList,
    Deposit_SubSequenceLevelSelectWait,
    Deposit_SubSequenceDepositOkMessage,
    Deposit_SubSequenceDepositOkYesNumber,
    Deposit_SubSequenceDepositOkYesNoWait,
    Deposit_SubSequenceMessageWait,
};

static u16 sNameHeadTable[HEADWORD_NUMBER + 1] = {
    0, 112, 184, 253, 315, 392, 463, 595, 637, 649,
};

// The countries in the order of their names. The explicit alignment is a guess, from the code of
// WorldTrade_NationSortListMake, which reads the table: MWCC keeps the loop of a function that reads an aligned object
// entered at its test (docs/matching.md). An alignment of 1, 2 or 4 gives the same code and layout, and the table's
// address allows nothing above 4.
static const u16 sCountryListTable[] ATTRIBUTE_ALIGN(4) = {
    1,   2,   3,   6,   8,   9,   12,  13,  15,  16,  17,  18,  20,  21,  22,  23,  25,  27,  28,  29,  31,  33,
    34,  35,  36,  40,  42,  43,  45,  47,  48,  49,  51,  53,  54,  58,  60,  61,  62,  63,  64,  71,  72,  73,
    74,  76,  79,  80,  81,  82,  83,  84,  85,  87,  88,  90,  91,  92,  93,  94,  95,  96,  98,  99,  101, 102,
    103, 105, 106, 109, 111, 115, 117, 118, 121, 125, 128, 130, 132, 134, 138, 139, 141, 145, 147, 148, 149, 150,
    151, 155, 156, 157, 160, 161, 163, 164, 166, 167, 173, 174, 181, 185, 186, 188, 189, 190, 191, 194, 170, 195,
    196, 198, 199, 200, 201, 203, 219, 205, 206, 210, 211, 215, 217, 218, 220, 221, 222, 224, 226, 227,
};

const u32 WorldTrade_CountryListNumber = NELEMS(sCountryListTable);

// The texts of the genders, by a search's gender
const u32 WorldTrade_SexStringTable[] = { 0x82, 0x83, 0x84, 0x82 };

// Where the windows of the wanted and the deposited Pokémon are
static const u16 sInfoBmpTable[6][2] = {
    { 0, 3 }, { 1, 5 }, { 2, 7 }, { 0, 11 }, { 1, 13 }, { 2, 15 },
};

static const BmpMenuListHeader sPokemonNameListHeader = {
    NULL, NULL, NULL, 10, 6, 4, 8, 0, 2, 1, 15, 2, 0, 0, 1, 0, 0, NULL, 12, 12, 0, NULL, NULL, NULL, 20,
};

static const WorldTradeNationHead sNationHeadTable[28] = {
    { 0, 0 },    { 8, 1 },    { 22, 2 },   { 35, 3 },   { 38, 4 },   { 41, 5 },   { 45, 6 },
    { 56, 7 },   { 59, 8 },   { 66, 9 },   { 69, 10 },  { 71, 11 },  { 75, 12 },  { 83, 13 },
    { 90, 14 },  { 91, 15 },  { 98, 16 },  { 98, 17 },  { 100, 18 }, { 115, 19 }, { 121, 20 },
    { 127, 21 }, { 130, 22 }, { 130, 23 }, { 130, 24 }, { 130, 25 }, { 130, 26 }, { 130, 0xff },
};

int WorldTrade_Deposit_Init(WorldTradeWork *work, int seq) {
    WorldTradeInputHeader header;

    Deposit_InitWork(work);
    Deposit_BgInit();
    WorldTrade_SubLcdBgInit(work, 0, 0);
    Deposit_BgGraphicSet(work);
    Deposit_BmpWindowInit(work);
    Deposit_SetCellActor(work);
    GFL_WipeSet(WIPE_MODE_MAIN, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, 0, 6, 1, HEAPID_WORLD_TRADE);
    WorldTrade_WifiIconAdd(work);

    WorldTrade_PokemonWantPrint(work->messageManager, work->monsNameManager, work->wordSet, &work->infoWindow[0], 0,
                                SEARCH_GENDER_ANY, -1, &work->print);
    WorldTrade_PokemonInfoPrint(work->messageManager, work->wordSet, &work->infoWindow[3], work->depositPkm,
                                &work->post, &work->print);

    header.menuWindow = work->menuWindow;
    header.backWindow = &work->backWindow;
    header.cursorActor = work->subCursorActor;
    header.arrowActor[0] = work->boxArrowActor[0];
    header.arrowActor[1] = work->boxArrowActor[1];
    header.searchCursorActor = NULL;
    header.messageManager = work->messageManager;
    header.monsNameManager = work->monsNameManager;
    header.countryNameManager = work->countryNameManager;
    header.dex = work->param->pokedex;
    header.sinnohTable = work->dw->sinnohTable;
    header.config = work->param->config;
    work->inputWork = WorldTrade_Input_Init(&header, 2, 0);

    work->subprocessSequence = DEPOSIT_SEQUENCE_START;
    work->subLcdBgKeep = 0;
    return WT_SEQUENCE_FADEIN;
}

int WorldTrade_Deposit_Main(WorldTradeWork *work, int seq) {
    return sDepositSubSequenceTable[work->subprocessSequence](work);
}

int WorldTrade_Deposit_End(WorldTradeWork *work, int seq) {
    Deposit_DelCellActor(work);
    WorldTrade_Input_Exit(work->inputWork);
    Deposit_FreeWork(work);
    Deposit_BmpWindowDelete(work);
    Deposit_BgExit();
    WorldTrade_SubLcdBgExit(work);
    CellActor_SetVisible(work->promptDsActor, FALSE);
    WorldTrade_SubProcessUpdate(work);
    return WT_SEQUENCE_INIT;
}

static void Deposit_SubSequenceMessagePrint(WorldTradeWork *work, int messageNumber, int wait, int flag, u16 data) {
    StringBuf *str = GFL_MessageDataLoadStringBufferNew(work->messageManager, messageNumber);
    BmpWindow *win;

    GFL_WordSetFormatStringBuffer(work->wordSet, work->talkString, str);
    GFL_BitmapFill(BmpWindow_GetBitmap(work->messageWindow), 15);
    win = work->messageWindow;
    BmpWindow_FlushChar(win);
    BmpWindow_FlushMap(win);
    GFL_BGSystemLoadScript(BmpWindow_GetBGIndex(win));
    BmpWindow_DrawFrame(work->messageWindow, 0, 1, 14);
    WorldTrade_Print(work->messageWindow, 0, work->talkString, 0, 0, &work->print);
    GFL_StringBufFree(str);
}

static void Deposit_BgInit(void) {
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
            2,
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
            GX_BG_CHARBASE(0x04000),
            0x8000,
            GX_BG_EXTPLTT_01,
            1,
            GX_BG_AREAOVER_XLU,
            FALSE,
        };
        GFL_BGSystemCreateBG(2, &setup, BGMODE_TEXT);
        GFL_BGSystemFillScriptArea(2, 0, 0, 0, 32, 24, 0);
        GFL_BGSystemLoadScript(2);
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
    GFL_BGSystemClearCharCore(0, 32, 0, HEAPID_WORLD_TRADE);
    GFL_BGSystemClearCharCore(3, 32, 0, HEAPID_WORLD_TRADE);
}

static void Deposit_BgExit(void) {
    GFL_BGSystemReleaseBG(2);
    GFL_BGSystemReleaseBG(1);
    GFL_BGSystemReleaseBG(0);
    GFL_BGSystemReleaseBG(3);
}

static void Deposit_BgGraphicSet(WorldTradeWork *work) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_WORLDTRADE, HEAPID_WORLD_TRADE);

    GFL_BGSystemLoadNCLRDefault(ARCID_WORLDTRADE, 0, 0, 0, 0x40, HEAPID_WORLD_TRADE);
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, 0, 0x1a0, 0x20, HEAPID_WORLD_TRADE);
    LoadSystemMessageBox(0, 1, 14, 0, HEAPID_WORLD_TRADE);
    LoadSystemMessageBox(0, 31, 11, 0, HEAPID_WORLD_TRADE);
    GFL_BGSystemLoadNCGRStatic(ARCID_WORLDTRADE, 9, 1, 0, 0, TRUE, HEAPID_WORLD_TRADE);
    loadBGScreenToVramByNarcNoReserveNegAlign(ARCID_WORLDTRADE, 20, 1, 0, 0x600, TRUE, HEAPID_WORLD_TRADE);
    GFL_BGSystemLoadArcNCGRStatic(arc, 12, 2, 0, 0, TRUE, HEAPID_WORLD_TRADE);
    WorldTrade_SubLcdWindowGraphicSet(work);
    GFL_ArcToolFree(arc);
}

static void Deposit_BmpWindowInit(WorldTradeWork *work) {
    BmpWindow *win;
    int i;

    work->messageWindow = BmpWindow_CreateDynamic(0, 2, 21, 27, 2, 13, TRUE);
    GFL_BitmapFill(BmpWindow_GetBitmap(work->messageWindow), 0);
    win = work->messageWindow;
    BmpWindow_FlushChar(win);
    BmpWindow_FlushMap(win);
    GFL_BGSystemLoadScript(BmpWindow_GetBGIndex(win));

    for (i = 0; i < 6; i++) {
        work->infoWindow[i] = BmpWindow_CreateDynamic(3, sInfoBmpTable[i][0], sInfoBmpTable[i][1], 12, 2, 13, TRUE);
        GFL_BitmapFill(BmpWindow_GetBitmap(work->infoWindow[i]), 0);
        win = work->infoWindow[i];
        BmpWindow_FlushChar(win);
        BmpWindow_FlushMap(win);
        GFL_BGSystemLoadScript(BmpWindow_GetBGIndex(win));
    }
    WorldTrade_SubLcdExplainPut(work, 3);
}

static void Deposit_BmpWindowDelete(WorldTradeWork *work) {
    int i;

    WorldTrade_PrintClear(&work->print);
    BmpWindow_Free(work->explainWindow);
    for (i = 0; i < 6; i++) {
        BmpWindow_Free(work->infoWindow[i]);
    }
    BmpWindow_Free(work->messageWindow);
}

static void Deposit_SetCellActor(WorldTradeWork *work) {
    CellActorSetup setup;

    MI_CpuFill8(&setup, 0, sizeof(CellActorSetup));
    setup.x = 160;
    setup.y = 32;
    work->subCursorActor = CellActor_Create(
        work->cellActorUnit, work->cellActorResource[WT_CELL_ACTOR_RESOURCE_MAIN2][WT_CELL_ACTOR_RESOURCE_CHAR],
        work->cellActorResource[WT_CELL_ACTOR_RESOURCE_MAIN][WT_CELL_ACTOR_RESOURCE_PLTT],
        work->cellActorResource[WT_CELL_ACTOR_RESOURCE_MAIN2][WT_CELL_ACTOR_RESOURCE_CELL], &setup, 0,
        HEAPID_WORLD_TRADE);
    CellActor_SetSequence(work->subCursorActor, 12);
    CellActor_SetAutoAnim(work->subCursorActor, TRUE);
    CellActor_StopAnim(work->subCursorActor);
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
}

static void Deposit_DelCellActor(WorldTradeWork *work) {
    CellActor_Delete(work->subCursorActor);
    CellActor_Delete(work->boxArrowActor[0]);
    CellActor_Delete(work->boxArrowActor[1]);
}

static void Deposit_InitWork(WorldTradeWork *work) {
    work->talkString = GFL_StringBufCreate(180, HEAPID_WORLD_TRADE);
    work->dw = GFL_HeapAllocate(HEAPID_WORLD_TRADE, sizeof(WorldTradeDepositWork), FALSE, "worldtrade_deposit.c", 692);
    MIi_CpuClearFast(0, work->dw, sizeof(WorldTradeDepositWork));
    work->dw->nameSortTable = WorldTrade_PokedexSortDataGet(HEAPID_WORLD_TRADE, 0, &work->dw->nameSortNumber);
    work->dw->sinnohTable = WorldTrade_SinnohPokedexDataGet(HEAPID_WORLD_TRADE);
    WorldTrade_SelectListPositionInit(&work->selectListPosition);
}

static void Deposit_FreeWork(WorldTradeWork *work) {
    GFL_HeapFree(work->dw->sinnohTable);
    GFL_HeapFree(work->dw->nameSortTable);
    GFL_HeapFree(work->dw);
    GFL_StringBufFree(work->talkString);
}

static int Deposit_SubSequenceStart(WorldTradeWork *work) {
    if (GFL_WipeIsFinished()) {
        Deposit_SubSequenceMessagePrint(work, 9, 1, 0, 0xf0f);
        WorldTrade_SetNextSequence(work, DEPOSIT_SEQUENCE_MES_WAIT, DEPOSIT_SEQUENCE_MAIN);
    }
    return WT_SEQUENCE_MAIN;
}

static int Deposit_SubSequenceMain(WorldTradeWork *work) {
    if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_B) {
        WorldTrade_SubProcessChange(work, WORLD_TRADE_MY_BOX, WT_MODE_DEPOSIT_SELECT);
        work->subprocessSequence = DEPOSIT_SEQUENCE_END;
    }
    // Overrides the end, so B only changes the screen that comes after the input
    work->subprocessSequence = DEPOSIT_SEQUENCE_HEADWORD_SELECT_LIST;
    return WT_SEQUENCE_MAIN;
}

static int Deposit_SubSequenceHeadwordSelectList(WorldTradeWork *work) {
    WorldTrade_Input_Start(work->inputWork, INPUT_MODE_POKEMON_NAME);
    work->subprocessSequence = DEPOSIT_SEQUENCE_POKENAME_SELECT_WAIT;
    return WT_SEQUENCE_MAIN;
}

static int Deposit_SubSequenceHeadwordSelectWait(WorldTradeWork *work) {
    switch (Deposit_BmpListMain(work->bmpListWork, &work->listpos)) {
    case 0:
        break;
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
    case 9:
    case 10:
        BmpMenuList_Free(work->bmpListWork, &work->dw->headwordListPosition, &work->dw->headwordPosition);
        ListMenuCore_FreeOptionList(work->menuList);
        work->subprocessSequence = DEPOSIT_SEQUENCE_POKENAME_SELECT_LIST;
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        break;
    case BMP_MENU_LIST_CANCEL:
        BmpMenuList_Free(work->bmpListWork, &work->dw->headwordListPosition, &work->dw->headwordPosition);
        ListMenuCore_FreeOptionList(work->menuList);
        WorldTrade_ClearWindow(work->menuWindow[0], WT_WINDOW_TRANSFER_NOW);
        BmpWindow_ClearFrame(work->messageWindow, 0);
        BmpWindow_Free(work->menuWindow[0]);
        BmpWindow_Free(work->menuWindow[1]);
        WorldTrade_SubProcessChange(work, WORLD_TRADE_MY_BOX, WT_MODE_DEPOSIT_SELECT);
        work->subprocessSequence = DEPOSIT_SEQUENCE_END;
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        break;
    }
    return WT_SEQUENCE_MAIN;
}

static int Deposit_SubSequencePokemonNameSelectList(WorldTradeWork *work) {
    work->bmpListWork = WorldTrade_PokemonNameListMake(work, &work->menuList, work->menuWindow[1], work->messageManager,
                                                       work->monsNameManager, work->dw, work->param->pokedex);
    work->listpos = WT_LISTPOS_NONE;
    work->subprocessSequence = DEPOSIT_SEQUENCE_POKENAME_SELECT_WAIT;
    return WT_SEQUENCE_MAIN;
}

BOOL WorldTrade_SexSelectionCheck(Dpw_Tr_PokemonSearchData *dtps, int sexSelection) {
    switch (sexSelection) {
    case GENDER_RATIO_MALE_ONLY:
        dtps->gender = WT_SEARCH_GENDER_MALE;
        return TRUE;
    case GENDER_RATIO_FEMALE_ONLY:
        dtps->gender = WT_SEARCH_GENDER_FEMALE;
        return TRUE;
    case GENDER_RATIO_GENDERLESS:
        dtps->gender = SEARCH_GENDER_ANY;
        return TRUE;
    }
    return FALSE;
}

static int Deposit_SubSequencePokemonNameSelectWait(WorldTradeWork *work) {
    u32 ret = WorldTrade_Input_Main(work->inputWork);
    int gender;
    PersonalData *personal;
    int sexSelection;

    switch (ret) {
    case BMP_MENU_LIST_CANCEL:
        BmpWindow_ClearFrame(work->messageWindow, 0);
        WorldTrade_SubProcessChange(work, WORLD_TRADE_MY_BOX, WT_MODE_DEPOSIT_SELECT);
        work->subprocessSequence = DEPOSIT_SEQUENCE_END;
        WorldTrade_SelectNameListBackup(&work->selectListPosition,
                                        work->dw->headwordListPosition + work->dw->headwordPosition,
                                        work->dw->nameListPosition, work->dw->namePosition);
        break;
    case BMP_MENU_LIST_NULL:
        break;
    default:
        work->want.characterNo = ret;
        personal = PML_PersonalLoad(ret, 0, HEAPID_WORLD_TRADE);
        sexSelection = PML_PersonalGetParam(personal, PERSONAL_SEX_RATIO);
        PML_PersonalFree(personal);
        work->dw->sexSelection = sexSelection;
        if (WorldTrade_SexSelectionCheck(&work->want, work->dw->sexSelection)) {
            work->subprocessSequence = DEPOSIT_SEQUENCE_LEVEL_SELECT_MES;
            gender = work->want.gender;
        } else {
            work->subprocessSequence = DEPOSIT_SEQUENCE_SEX_SELECT_MES;
            gender = SEARCH_GENDER_ANY;
        }
        WorldTrade_PokemonWantPrint(work->messageManager, work->monsNameManager, work->wordSet, &work->infoWindow[0],
                                    work->want.characterNo, gender, -1, &work->print);
        WorldTrade_SelectNameListBackup(&work->selectListPosition,
                                        work->dw->headwordListPosition + work->dw->headwordPosition,
                                        work->dw->nameListPosition, work->dw->namePosition);
        break;
    }
    return WT_SEQUENCE_MAIN;
}

static int Deposit_SubSequenceSexSelectMessage(WorldTradeWork *work) {
    Deposit_SubSequenceMessagePrint(work, 10, 1, 0, 0xf0f);
    WorldTrade_SetNextSequence(work, DEPOSIT_SEQUENCE_MES_WAIT, DEPOSIT_SEQUENCE_SEX_SELECT_LIST);
    return WT_SEQUENCE_MAIN;
}

static int Deposit_SubSequenceSexSelectList(WorldTradeWork *work) {
    work->listpos = WT_LISTPOS_NONE;
    WorldTrade_Input_Start(work->inputWork, INPUT_MODE_SEX);
    work->subprocessSequence = DEPOSIT_SEQUENCE_SEX_SELECT_WAIT;
    return WT_SEQUENCE_MAIN;
}

static int Deposit_SubSequenceSexSelectWait(WorldTradeWork *work) {
    u32 ret = WorldTrade_Input_Main(work->inputWork);

    switch (ret) {
    case BMP_MENU_LIST_CANCEL:
        BmpWindow_ClearFrame(work->messageWindow, 0);
        work->subprocessSequence = DEPOSIT_SEQUENCE_START;
        break;
    case WT_INPUT_SEX_MALE:
    case WT_INPUT_SEX_FEMALE:
    case WT_INPUT_SEX_ANY:
        work->want.gender = ret + 1;
        work->subprocessSequence = DEPOSIT_SEQUENCE_LEVEL_SELECT_MES;
        WorldTrade_PokemonWantPrint(work->messageManager, work->monsNameManager, work->wordSet, &work->infoWindow[0],
                                    work->want.characterNo, work->want.gender, -1, &work->print);
        break;
    }
    return WT_SEQUENCE_MAIN;
}

static int Deposit_SubSequenceLevelSelectMessage(WorldTradeWork *work) {
    Deposit_SubSequenceMessagePrint(work, 11, 1, 0, 0xf0f);
    WorldTrade_SetNextSequence(work, DEPOSIT_SEQUENCE_MES_WAIT, DEPOSIT_SEQUENCE_LEVEL_SELECT_LIST);
    return WT_SEQUENCE_MAIN;
}

static int Deposit_SubSequenceLevelSelectList(WorldTradeWork *work) {
    WorldTrade_Input_Start(work->inputWork, INPUT_MODE_LEVEL);
    work->listpos = WT_LISTPOS_NONE;
    work->subprocessSequence = DEPOSIT_SEQUENCE_LEVEL_SELECT_WAIT;
    return WT_SEQUENCE_MAIN;
}

static int Deposit_SubSequenceLevelSelectWait(WorldTradeWork *work) {
    u32 ret = WorldTrade_Input_Main(work->inputWork);

    switch (ret) {
    case LEVEL_SELECT_NUMBER:
    case BMP_MENU_LIST_CANCEL:
        BmpWindow_ClearFrame(work->messageWindow, 0);
        if (WorldTrade_SexSelectionCheck(&work->want, work->dw->sexSelection)) {
            work->subprocessSequence = DEPOSIT_SEQUENCE_START;
        } else {
            work->subprocessSequence = DEPOSIT_SEQUENCE_SEX_SELECT_MES;
        }
        break;
    case BMP_MENU_LIST_NULL:
        break;
    default:
        WorldTrade_LevelMinMaxSet(&work->want, ret, LEVEL_PRINT_TABLE_DEPOSIT);
        work->subprocessSequence = DEPOSIT_SEQUENCE_DEPOSITOK_MESSAGE;
        WorldTrade_PokemonWantPrint(
            work->messageManager, work->monsNameManager, work->wordSet, &work->infoWindow[0], work->want.characterNo,
            work->want.gender,
            WorldTrade_LevelTermGet(work->want.level_min, work->want.level_max, LEVEL_PRINT_TABLE_DEPOSIT),
            &work->print);
        break;
    }
    return WT_SEQUENCE_MAIN;
}

static int Deposit_SubSequenceDepositOkMessage(WorldTradeWork *work) {
    Deposit_SubSequenceMessagePrint(work, 23, 1, 0, 0xf0f);
    WorldTrade_SetNextSequence(work, DEPOSIT_SEQUENCE_MES_WAIT, DEPOSIT_SEQUENCE_DEPOSIT_YESNO);
    return WT_SEQUENCE_MAIN;
}

static int Deposit_SubSequenceDepositOkYesNumber(WorldTradeWork *work) {
    WorldTrade_TouchWindowYesNoMake(work, 20, 0x126, 3, FALSE);
    work->subprocessSequence = DEPOSIT_SEQUENCE_DEPOSIT_YESNO_WAIT;
    return WT_SEQUENCE_MAIN;
}

static int Deposit_SubSequenceDepositOkYesNoWait(WorldTradeWork *work) {
    u32 ret = WorldTrade_TouchSwMain(work);

    if (ret == WT_YESNO_YES) {
        WorldTrade_TouchWindowYesNoDel(work);
        WorldTrade_SubProcessChange(work, WORLD_TRADE_UPLOAD, WT_MODE_UPLOAD);
        work->subprocessSequence = DEPOSIT_SEQUENCE_END;
        work->subOutFlag = 1;
        Deposit_DepositPokemonDataMake(&work->uploadPokemonData, work);
    } else if (ret == WT_YESNO_COUNT) {
        WorldTrade_TouchWindowYesNoDel(work);
        WorldTrade_SubProcessChange(work, WORLD_TRADE_MY_BOX, WT_MODE_DEPOSIT_SELECT);
        work->subprocessSequence = DEPOSIT_SEQUENCE_END;
    }
    return WT_SEQUENCE_MAIN;
}

static int Deposit_SubSequenceEnd(WorldTradeWork *work) {
    if (work->subNextProcess == WORLD_TRADE_ENTER) {
        GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, 0, 6, 1, HEAPID_WORLD_TRADE);
        work->subOutFlag = 1;
    } else {
        GFL_WipeSet(WIPE_MODE_MAIN, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, 0, 6, 1, HEAPID_WORLD_TRADE);
    }
    work->subprocessSequence = DEPOSIT_SEQUENCE_START;
    return WT_SEQUENCE_FADEOUT;
}

static int Deposit_SubSequenceMessageWait(WorldTradeWork *work) {
    if (!WorldTrade_PrintIsBusy(&work->print)) {
        work->subprocessSequence = work->subprocessNextSequence;
    }
    return WT_SEQUENCE_MAIN;
}

static u16 Deposit_GetSexBaseColor(int sex) {
    switch (sex) {
    case GENDER_MALE:
        return 0x14c0;
    case GENDER_FEMALE:
        return 0xc80;
    }
    return 0;
}

void WorldTrade_PokemonNamePrint(BmpWindow *win, MessageData *nameManager, int monsno, int flag, int y, u16 color,
                                 WorldTradePrint *print) {
    StringBuf *str;

    if (monsno != 0) {
        str = GFL_MessageDataLoadStringBufferNew(nameManager, monsno);
        WorldTrade_SystemPrint(win, str, 0, y, flag, color, print);
        GFL_StringBufFree(str);
    }
}

void WorldTrade_PokemonNamePrintNoPut(BmpWindow *win, MessageData *nameManager, int monsno, int y, u16 color,
                                      WorldTradePrint *print) {
    StringBuf *str;

    if (monsno != 0) {
        str = GFL_MessageDataLoadStringBufferNew(nameManager, monsno);
        WorldTrade_PrintColor(win, 0, str, 0, y, 0, color, print);
        GFL_StringBufFree(str);
    }
}

void WorldTrade_CountryPrint(BmpWindow *win, MessageData *nameManager, MessageData *messageManager, int countryCode,
                             int flag, int y, u16 color, WorldTradePrint *print) {
    StringBuf *str;

    if (countryCode != 0) {
        str = GFL_MessageDataLoadStringBufferNew(nameManager, countryCode);
        WorldTrade_SystemPrint(win, str, 0, y, flag, color, print);
        GFL_StringBufFree(str);
    } else {
        str = GFL_MessageDataLoadStringBufferNew(messageManager, 0xbb);
        WorldTrade_SystemPrint(win, str, 0, y, flag, color, print);
        GFL_StringBufFree(str);
    }
}

static u16 Deposit_GetSexColor(int sex, u16 color) {
    if (sex == WT_SEARCH_GENDER_MALE) {
        return Deposit_GetSexBaseColor(GENDER_MALE);
    }
    if (sex == WT_SEARCH_GENDER_FEMALE) {
        color = Deposit_GetSexBaseColor(GENDER_FEMALE);
    }
    return color;
}

void WorldTrade_SexPrint(BmpWindow *win, MessageData *messageManager, int sex, int flag, int y, int printFlag,
                         u16 color, WorldTradePrint *print) {
    StringBuf *str;

    if (flag == 0 && sex == SEARCH_GENDER_ANY) {
        return;
    }
    str = GFL_MessageDataLoadStringBufferNew(messageManager, WorldTrade_SexStringTable[sex]);
    // A print flag past 3 is an x position
    if (printFlag > 3) {
        WorldTrade_SystemPrint(win, str, printFlag, y, WT_TEXT_ALIGN_LEFT, Deposit_GetSexColor(sex, color), print);
    } else {
        WorldTrade_SystemPrint(win, str, 0, y, printFlag, Deposit_GetSexColor(sex, color), print);
    }
    GFL_StringBufFree(str);
}

void WorldTrade_SexPrintNoPut(BmpWindow *win, MessageData *messageManager, int sex, int flag, int x, int y, u16 color,
                              WorldTradePrint *print) {
    StringBuf *str;

    if (flag == 0 && sex == SEARCH_GENDER_ANY) {
        return;
    }
    str = GFL_MessageDataLoadStringBufferNew(messageManager, WorldTrade_SexStringTable[sex]);
    WorldTrade_PrintColor(win, 0, str, x, y, 0, Deposit_GetSexColor(sex, color), print);
    GFL_StringBufFree(str);
}

void WorldTrade_WantLevelPrint(BmpWindow *win, MessageData *messageManager, int level, int flag, int y, u16 color,
                               int tableSelect, WorldTradePrint *print) {
    WorldTrade_WantLevelPrint_XY(win, messageManager, level, flag, 0, y, color, tableSelect, print);
}

// Not referred to
WorldTradeSelectItem WorldTrade_SexSelectTable[] = {
    { 0x82, WT_INPUT_SEX_ANY },
    { 0x83, WT_INPUT_SEX_MALE },
    { 0x84, WT_INPUT_SEX_FEMALE },
    { 0x85, BMP_MENU_LIST_CANCEL },
};

static const WorldTradeLevelTerm sSearchLevelMinMaxTable[SEARCH_LEVEL_SELECT_NUMBER] = {
    { 0xad, 0, 0 },   { 0xae, 1, 10 },  { 0xaf, 11, 20 }, { 0xb0, 21, 30 }, { 0xb1, 31, 40 },  { 0xb2, 41, 50 },
    { 0xb3, 51, 60 }, { 0xb4, 61, 70 }, { 0xb5, 71, 80 }, { 0xb6, 81, 90 }, { 0xb7, 91, 100 },
};

static const WorldTradeLevelTerm sLevelMinMaxTable[LEVEL_SELECT_NUMBER] = {
    { 0x86, 0, 0 },  { 0x87, 0, 9 },  { 0x88, 10, 0 }, { 0x89, 20, 0 }, { 0x8a, 30, 0 }, { 0x8b, 40, 0 },
    { 0x8c, 50, 0 }, { 0x8d, 60, 0 }, { 0x8e, 70, 0 }, { 0x8f, 80, 0 }, { 0x90, 90, 0 }, { 0x91, 100, 100 },
};

void WorldTrade_WantLevelPrint_XY(BmpWindow *win, MessageData *messageManager, int level, int flag, int x, int y,
                                  u16 color, int tableSelect, WorldTradePrint *print) {
    StringBuf *str;
    const WorldTradeLevelTerm *table;

    if (level == -1) {
        return;
    }
    table = sLevelMinMaxTable;
    if (tableSelect != LEVEL_PRINT_TABLE_DEPOSIT) {
        table = sSearchLevelMinMaxTable;
    }
    str = GFL_MessageDataLoadStringBufferNew(messageManager, table[level].msg);
    WorldTrade_SystemPrint(win, str, x, y, flag, color, print);
    GFL_StringBufFree(str);
}

void WorldTrade_PokemonWantPrint(MessageData *messageManager, MessageData *monsNameManager, WordSet *wordSet,
                                 BmpWindow **win, int monsno, int sex, int level, WorldTradePrint *print) {
    StringBuf *str;
    BOOL printSex = TRUE;
    int i;

    str = GFL_MessageDataLoadStringBufferNew(messageManager, 0x6b);

    WorldTrade_SystemPrint(win[0], str, 1, 0, WT_TEXT_ALIGN_LEFT, 0x440, print);
    for (i = 1; i < 3; i++) {
        GFL_BitmapFill(BmpWindow_GetBitmap(win[i]), 0);
    }
    WorldTrade_PokemonNamePrint(win[1], monsNameManager, monsno, WT_TEXT_ALIGN_LEFT, 0, 0x440, print);
    // The names of the Nidoran show their gender already
    if (monsno == SPECIES_NIDORAN_F && sex == WT_SEARCH_GENDER_FEMALE) {
        printSex = FALSE;
    } else if (monsno == SPECIES_NIDORAN_M && sex == WT_SEARCH_GENDER_MALE) {
        printSex = FALSE;
    }
    if (printSex && (sex == WT_SEARCH_GENDER_MALE || sex == WT_SEARCH_GENDER_FEMALE)) {
        WorldTrade_SexPrint(win[1], messageManager, sex, 0, 0, 70, 0x440, print);
    }
    WorldTrade_WantLevelPrint(win[2], messageManager, level, WT_TEXT_ALIGN_RIGHT, 0, 0x440, LEVEL_PRINT_TABLE_DEPOSIT,
                              print);
    GFL_StringBufFree(str);
}

void WorldTrade_MyPokemonWantPrint(MessageData *messageManager, MessageData *monsNameManager, WordSet *wordSet,
                                   BmpWindow **win, int monsno, int sex, int level, WorldTradePrint *print) {
    StringBuf *str;
    BOOL printSex = TRUE;
    int i;

    str = GFL_MessageDataLoadStringBufferNew(messageManager, 0x6b);

    WorldTrade_SystemPrint(win[0], str, 0, 0, WT_TEXT_ALIGN_LEFT, 0x440, print);
    for (i = 1; i < 3; i++) {
        GFL_BitmapFill(BmpWindow_GetBitmap(win[i]), 0);
    }
    WorldTrade_PokemonNamePrint(win[1], monsNameManager, monsno, WT_TEXT_ALIGN_LEFT, 0, 0x440, print);
    if (monsno == SPECIES_NIDORAN_F && sex == WT_SEARCH_GENDER_FEMALE) {
        printSex = FALSE;
    } else if (monsno == SPECIES_NIDORAN_M && sex == WT_SEARCH_GENDER_MALE) {
        printSex = FALSE;
    }
    if (printSex && (sex == WT_SEARCH_GENDER_MALE || sex == WT_SEARCH_GENDER_FEMALE)) {
        WorldTrade_SexPrint(win[1], messageManager, sex, 0, 0, 70, 0x440, print);
    }
    WorldTrade_WantLevelPrint(win[2], messageManager, level, WT_TEXT_ALIGN_LEFT, 0, 0x440, LEVEL_PRINT_TABLE_DEPOSIT,
                              print);
    GFL_StringBufFree(str);
}

void WorldTrade_PokemonInfoPrint(MessageData *messageManager, WordSet *wordSet, BmpWindow **win, BoxPkm *pkm,
                                 Dpw_Tr_PokemonDataSimple *post, WorldTradePrint *print) {
    StringBuf *title;
    StringBuf *levelString;
    StringBuf *name = GFL_StringBufCreate(11, HEAPID_WORLD_TRADE);
    StringBuf *sexString = GFL_StringBufCreate(11, HEAPID_WORLD_TRADE);
    u32 showSex;
    int level;
    int sex;
    int i;

    PML_PkmGetParam(pkm, PKM_PARAM_NICKNAME, name);
    sex = PML_PkmGetParam(pkm, PKM_PARAM_SEX, NULL) + 1;
    level = PML_PkmGetLevel(pkm);
    showSex = PML_PkmGetParam(pkm, PKM_PARAM_SHOW_SEX, NULL);
    title = GFL_MessageDataLoadStringBufferNew(messageManager, 0x6e);
    WordSetNumber(wordSet, 3, level, 3, 0, TRUE);
    levelString = WorldTrade_ExpandMessage(wordSet, messageManager, 0x72, HEAPID_WORLD_TRADE);
    if (sex != WT_POKEMON_SEX_GENDERLESS) {
        GFL_MessageDataLoadStringBuffer(messageManager, WorldTrade_SexStringTable[sex], sexString);
    }
    for (i = 0; i < 3; i++) {
        GFL_BitmapFill(BmpWindow_GetBitmap(win[i]), 0);
    }
    WorldTrade_SystemPrint(win[0], title, 1, 0, WT_TEXT_ALIGN_LEFT, 0x3c40, print);
    WorldTrade_SystemPrint(win[1], name, 0, 0, WT_TEXT_ALIGN_LEFT, 0x3c40, print);
    WorldTrade_SystemPrint(win[2], levelString, 0, 0, WT_TEXT_ALIGN_RIGHT, 0x3c40, print);
    if (sex != WT_POKEMON_SEX_GENDERLESS && showSex) {
        WorldTrade_SystemPrint(win[1], sexString, 70, 0, WT_TEXT_ALIGN_LEFT, Deposit_GetSexBaseColor(sex - 1), print);
    }
    post->characterNo = PML_PkmGetParam(pkm, PKM_PARAM_SPECIES, NULL);
    post->gender = sex;
    post->level = level;
    GFL_StringBufFree(levelString);
    GFL_StringBufFree(sexString);
    GFL_StringBufFree(name);
    GFL_StringBufFree(title);
}

u16 *WorldTrade_PokedexSortDataGet(int heapId, int idx, int *num) {
    u32 size;
    u16 *data = GFL_ArcSystemReadHeapNewLZGetLen(ARCID_POKEDEX_DATA, 5, FALSE, heapId, &size);

    *num = size / 2;
    return data;
}

// Where the species of each initial, A to Z, start and end in the list sorted by name
static const u32 PokedexSortInitialTable[27] = {
    0,   28,  62,  112, 147, 167, 184, 226, 249, 253, 260, 282, 315, 372,
    386, 392, 435, 438, 463, 557, 590, 595, 615, 636, 637, 640, 649,
};

void WorldTrade_HeadwordRangeGet(int select, int *start, int *end) {
    // GFL_ASSERT written out: the game prints Game Freak's name for PokedexSortInitialTable, ZukanSortHiraTable
    if (!(select < NELEMS(PokedexSortInitialTable))) {
        GFL_DebugAssertFail("", 0, "select < NELEMS(ZukanSortHiraTable)");
    }
    *start = PokedexSortInitialTable[select];
    *end = PokedexSortInitialTable[select + 1];
}

u8 *WorldTrade_SinnohPokedexDataGet(int heapId) {
    u32 i = 0;
    u8 *table = GFL_HeapAllocate(HEAPID_WORLD_TRADE, MONSNO_TABLE_SIZE, FALSE, "worldtrade_deposit.c", 1942);
    u32 size;
    u16 *data;
    u32 num;

    MIi_CpuClearFast(0, table, MONSNO_TABLE_SIZE);
    data = GFL_ArcSystemReadHeapNewLZGetLen(ARCID_POKEDEX_DATA, 4, FALSE, heapId, &size);
    num = size / 2;
    for (; i < num; i++) {
        if (data[i] < MONSNO_TABLE_SIZE) {
            table[data[i]] = 1;
        }
    }
    GFL_HeapFree(data);
    return table;
}

void WorldTrade_PostPokemonBaseDataMake(Dpw_Tr_Data *dtd, WorldTradeWork *work) {
    // Shaymin and Kyurem go to the server in their base forms
    if (WorldTrade_GetPPorPPP(work->boxTrayNumber)) {
        u32 species = PML_PkmGetParam(work->depositPkm, PKM_PARAM_SPECIES, NULL);

        if (species == SPECIES_SHAYMIN || species == SPECIES_KYUREM) {
            PokemonParty_ChangeForme((PartyPkm *)work->depositPkm, 0);
        }
        MIi_CpuCopyFast(work->depositPkm, dtd, PokemonParty_GetPkmRawSize());
    } else {
        u32 species = PML_PkmGetParam(work->depositPkm, PKM_PARAM_SPECIES, NULL);

        if (species == SPECIES_SHAYMIN || species == SPECIES_KYUREM) {
            PML_PkmChangeForme(work->depositPkm, 0);
        }
        WorldTrade_BoxPkmToPartyPkm(work->depositPkm, (PartyPkm *)dtd);
    }

    wcharsncpy(GetPlayerName(work->param->mystatus), dtd->name, 8);
    dtd->trainerID = getIDAsUInt(work->param->mystatus);
    dtd->countryCode = UnityTowerVisitor_GetCountry(work->param->mystatus);
    dtd->localCode = UnityTowerVisitor_GetProvince(work->param->mystatus);
    dtd->trainerType = PlayerInfo_GetUnionView(work->param->mystatus);
    dtd->gender = getTrainerGender(work->param->mystatus);
#ifdef BLACK2
    dtd->versionCode = VERSION_BLACK2;
#else
    dtd->versionCode = VERSION_WHITE2;
#endif
    dtd->langCode = 2;
    dtd->hobby = getPlayerSurveys(work->param->wifihistory);
    dtd->countryCount = UnityTower_GetCountryCount(work->param->wifihistory);
    dtd->ratingLevel = UnityTower_GetRatingLevel(work->param->wifihistory);
}

static void Deposit_DepositPokemonDataMake(Dpw_Tr_Data *dtd, WorldTradeWork *work) {
    WorldTrade_PostPokemonBaseDataMake(dtd, work);
    dtd->postSimple = work->post;
    dtd->wantSimple = work->want;
}

static int Deposit_PokemonNameSortListMake(ListMenuOption **menuList, MessageData *monsNameManager,
                                           MessageData *messageManager, u16 *table, u8 *sinnoh, int num, int select,
                                           PokemonDexSave *dex) {
    int count = 0;
    int start = sNameHeadTable[select];
    int max = sNameHeadTable[select + 1] - start;
    int i;

    for (i = 0; i < max; i++) {
        if (PokemonDex_IsSeen(dex, table[start + i])) {
            count++;
        }
    }
    *menuList = ListMenuCore_CreateOptionList(count + 1, HEAPID_WORLD_TRADE);
    for (i = 0; i < max; i++) {
        if (PokemonDex_IsSeen(dex, table[start + i])) {
            ListMenuCore_AppendMessageOption(*menuList, monsNameManager, table[start + i], table[start + i],
                                             HEAPID_WORLD_TRADE);
        }
    }
    ListMenuCore_AppendMessageOption(*menuList, messageManager, 0x85, BMP_MENU_LIST_CANCEL, HEAPID_WORLD_TRADE);
    return count + 1;
}

BmpMenuList *WorldTrade_PokemonNameListMake(WorldTradeWork *work, ListMenuOption **menuList, BmpWindow *win,
                                            MessageData *messageManager, MessageData *monsNameManager,
                                            WorldTradeDepositWork *dw, PokemonDexSave *dex) {
    BmpMenuListHeader header;
    int head;
    int num;

    GFL_BitmapFill(BmpWindow_GetBitmap(win), 15);
    head = dw->headwordListPosition + dw->headwordPosition;
    num = Deposit_PokemonNameSortListMake(menuList, monsNameManager, messageManager, dw->nameSortTable, dw->sinnohTable,
                                          dw->nameSortNumber, head, dex);
    header = sPokemonNameListHeader;
    header.count = num;
    header.options = *menuList;
    BmpWindow_DrawFrame(win, 0, 31, 11);
    return BmpMenuList_Create(&header, work->selectListPosition.nameList[head],
                              work->selectListPosition.namePosition[head], HEAPID_WORLD_TRADE);
}

int WorldTrade_LevelListAdd(ListMenuOption **menuList, MessageData *messageManager, int tableSelect) {
    int i;
    int num;
    const WorldTradeLevelTerm *table;

    if (tableSelect == LEVEL_PRINT_TABLE_DEPOSIT) {
        table = sLevelMinMaxTable;
        num = LEVEL_SELECT_NUMBER;
    } else {
        table = sSearchLevelMinMaxTable;
        num = SEARCH_LEVEL_SELECT_NUMBER;
    }
    *menuList = ListMenuCore_CreateOptionList(num, HEAPID_WORLD_TRADE);
    for (i = 0; i < num; i++) {
        ListMenuCore_AppendMessageOption(*menuList, messageManager, table[i].msg, i, HEAPID_WORLD_TRADE);
    }
    return num;
}

void WorldTrade_LevelMinMaxSet(Dpw_Tr_PokemonSearchData *dtps, int index, int tableSelect) {
    const WorldTradeLevelTerm *table;

    // clang-format off
    if (tableSelect == LEVEL_PRINT_TABLE_DEPOSIT) {
        table = sLevelMinMaxTable;
        // GFL_ASSERT written out: the game prints the names this code had before, for LEVEL_SELECT_NUMBER (LEVEL_SELECT_NUM)
        if (!(index<(LEVEL_SELECT_NUMBER))) {
            GFL_DebugAssertFail("", 0, "index<(LEVEL_SELECT_NUM)");
        }
    } else {
        table = sSearchLevelMinMaxTable;
        // GFL_ASSERT written out: the game prints the names this code had before, for SEARCH_LEVEL_SELECT_NUMBER (SEARCH_LEVEL_SELECT_NUM)
        if (!(index<(SEARCH_LEVEL_SELECT_NUMBER))) {
            GFL_DebugAssertFail("", 0, "index<(SEARCH_LEVEL_SELECT_NUM)");
        }
    }
    // clang-format on
    dtps->level_min = table[index].min;
    dtps->level_max = table[index].max;
}

int WorldTrade_LevelTermGet(int min, int max, int tableSelect) {
    int i;
    int num;
    const WorldTradeLevelTerm *table;

    if (tableSelect == LEVEL_PRINT_TABLE_DEPOSIT) {
        table = sLevelMinMaxTable;
        num = LEVEL_SELECT_NUMBER;
    } else {
        table = sSearchLevelMinMaxTable;
        num = SEARCH_LEVEL_SELECT_NUMBER;
    }
    for (i = 0; i < num; i++) {
        if (min == table[i].min && max == table[i].max) {
            return i;
        }
    }
    return 0;
}

void WorldTrade_CountryCodeSet(WorldTradeWork *work, int countryCode) {
    if (countryCode == 0) {
        work->countryCode = 0;
    } else if (countryCode - 1 < WorldTrade_CountryListNumber) {
        work->countryCode = sCountryListTable[countryCode - 1];
    }
}

int WorldTrade_NationSortListNumberGet(int start, int *number) {
    int i;

    for (i = 0; i < 28; i++) {
        if (start == sNationHeadTable[i].head) {
            *number = sNationHeadTable[i].start;
            return sNationHeadTable[i + 1].start - sNationHeadTable[i].start;
        }
    }
    return 0;
}

int WorldTrade_NationSortListMake(ListMenuOption **menuList, MessageData *countryNameManager, int start) {
    int first;
    int num = WorldTrade_NationSortListNumberGet(start, &first);
    int i;

    *menuList = ListMenuCore_CreateOptionList(num, HEAPID_WORLD_TRADE);
    for (i = 0; i < num; i++) {
        ListMenuCore_AppendMessageOption(*menuList, countryNameManager, sCountryListTable[first + i], first + i + 1,
                                         HEAPID_WORLD_TRADE);
    }
    return num;
}

static u32 Deposit_BmpListMain(BmpMenuList *list, u16 *positionBackup) {
    u16 pos;
    u32 ret = BmpMenuList_Update(list);

    BmpMenuList_GetCursorIndex(list, &pos);
    if (*positionBackup != pos) {
        if (*positionBackup != WT_LISTPOS_NONE) {
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
        }
        *positionBackup = pos;
    }
    return ret;
}

void WorldTrade_SelectListPositionInit(WorldTradeSelectListPosition *slp) {
    int i;

    for (i = 0; i < 10; i++) {
        slp->nameList[i] = 0;
        slp->namePosition[i] = 0;
    }
    slp->headList = 0;
    slp->headPosition = 0;
}

void WorldTrade_SelectNameListBackup(WorldTradeSelectListPosition *slp, int head, int list, int pos) {
    slp->nameList[head] = list;
    slp->namePosition[head] = pos;
}
