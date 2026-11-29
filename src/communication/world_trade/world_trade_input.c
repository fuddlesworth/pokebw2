// The ROM names this file worldtrade_input.c.
#include "types.h"
#include "communication/world_trade/world_trade_local.h"
#include "constants/arc.h"
#include "constants/sound.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_key.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/input/input_ui.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "system/save_data/save_data_pokedex.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_bg_window_frame.h"
#include "system/ui/ui_bmp_menu_list.h"

// Separate Back positions in the initial picker and the gender picker.
enum {
    INPUT_HEAD2_BACK = 3,
    INPUT_SEX_BACK = 3,
};

// Touch controls after the four Pokemon-name or level rows.
enum {
    INPUT_LIST_BACK = 4,
    INPUT_LIST_PREVIOUS_PAGE = 5,
    INPUT_LIST_NEXT_PAGE = 6,
};

// Touch controls after the five country rows.
enum {
    INPUT_NATION_BACK = 5,
    INPUT_NATION_PREVIOUS_PAGE = 6,
    INPUT_NATION_NEXT_PAGE = 7,
};

// Any-country choice above the initial groups; its result becomes country zero.
enum {
    INPUT_NATION_ANY = 10,
};

// The Global Trade Station's input of a Pokémon's name, gender and level and of a country, in a window that slides
// over the lower screen, for the deposit and search screens. A name is chosen by its initial's group, then the
// initial, then the name, and a country the same way. The names are ours, guessed

// The steps of the input, by sInputFunctionTable
enum {
    WI_SEQUENCE_NONE,
    WI_SEQUENCE_WININ,
    WI_SEQUENCE_WINWAIT,
    WI_SEQUENCE_WINOUT,
    WI_SEQUENCE_WINOFF,
    WI_SEQUENCE_WINOUT_ALL,
    WI_SEQUENCE_HEAD1_INIT,
    WI_SEQUENCE_HEAD1_MAIN,
    WI_SEQUENCE_HEAD1_EXIT,
    WI_SEQUENCE_HEAD1_RETURN,
    WI_SEQUENCE_HEAD2_INIT,
    WI_SEQUENCE_HEAD2_MAIN,
    WI_SEQUENCE_HEAD2_EXIT,
    WI_SEQUENCE_HEAD2_RETURN,
    WI_SEQUENCE_POKENAME_INIT,
    WI_SEQUENCE_POKENAME_MAIN,
    WI_SEQUENCE_POKENAME_CANCEL_EXIT,
    WI_SEQUENCE_POKENAME_EXIT,
    WI_SEQUENCE_NATION_HEAD1_INIT,
    WI_SEQUENCE_NATION_HEAD1_MAIN,
    WI_SEQUENCE_NATION_HEAD1_EXIT,
    WI_SEQUENCE_NATION_HEAD1_RETURN,
    WI_SEQUENCE_NATION_HEAD2_INIT,
    WI_SEQUENCE_NATION_HEAD2_MAIN,
    WI_SEQUENCE_NATION_HEAD2_EXIT,
    WI_SEQUENCE_NATION_HEAD2_RETURN,
    WI_SEQUENCE_NATION_INIT,
    WI_SEQUENCE_NATION_MAIN,
    WI_SEQUENCE_NATION_CANCEL_EXIT,
    WI_SEQUENCE_NATION_EXIT,
    WI_SEQUENCE_SEX_INIT,
    WI_SEQUENCE_SEX_MAIN,
    WI_SEQUENCE_SEX_EXIT,
    WI_SEQUENCE_LEVEL_INIT,
    WI_SEQUENCE_LEVEL_MAIN,
    WI_SEQUENCE_LEVEL_EXIT,
};

// What the select functions return besides a choice
#define INPUT_NULL ((u32) - 1)
#define INPUT_CANCEL ((u32) - 2)

// The Back button of the initial groups
#define INPUT_HEAD_CANCEL 9

// The colors of a choice that can be taken and of one that can't
#define INPUT_COLOR_NORMAL 0x3dc2
#define INPUT_COLOR_GRAY 0x2122

// The BG the window frame is drawn on
#define INPUT_FRAME_BG 2

struct WorldTradeInputWork {
    BmpWin **menuWin;
    BmpWin **backWindow;
    CellActor *cursorActor;
    CellActor *arrowActor[2];
    CellActor *searchCursorActor;
    // The window's screen, which slides in and out
    BGWinFrame *bgWindowFrm;
    PokeDexSave *dex;
    MsgData *messageManager;
    MsgData *monsNameManager;
    MsgData *countryNameManager;
    u8 *sinnohTable;
    // The Pokémon names, levels or countries listed
    ListMenuOption *nameList;
    WorldTradeNumberFont *numberFont;
    // The initial's group and the initial chosen, and the results
    s16 head1;
    s16 head2;
    s16 poke;
    s16 nation;
    s8 sex;
    s8 level;
    int listpos;
    int seq;
    int next;
    int bgFrame;
    s16 type;
    s16 page;
    int listMax;
    int situation;
    // Whether any Pokémon of each initial has been seen
    u8 seeCheck[26];
    // The column the cursor left the grid from
    u8 listposBackupX;
    WorldTradePrint print;
};

typedef struct {
    int start;
    int count;
} WorldTradeHeadwordRange;

static void Input_SelectBmpWindowAdd(WorldTradeInputWork *wk, int mode);
static void Input_SelectBmpWindowDel(WorldTradeInputWork *wk, int mode);
static u32 Input_TouchPanelFunction(WorldTradeInputWork *wk, int mode);
static u32 Input_WordHeadSelectMain(WorldTradeInputWork *wk, u8 *seeCheck);
static u32 Input_Head2DecideFunction(WorldTradeInputWork *wk, int decide);
static u32 Input_WordHead2SelectMain(WorldTradeInputWork *wk, u8 *seeCheck);
static int Input_ListPageNumber(int num, int inPage);
static u32 Input_NameDecideFunction(WorldTradeInputWork *wk, int decide);
static void Input_NamePageRefresh(WorldTradeInputWork *wk, int move);
static u32 Input_PokemonNameSelectMain(WorldTradeInputWork *wk);
static u32 Input_SexSelectMain(WorldTradeInputWork *wk);
static void Input_LevelPageRefresh(WorldTradeInputWork *wk, int move);
static u32 Input_LevelDecideFunction(WorldTradeInputWork *wk, int decide);
static u32 Input_LevelSelectMain(WorldTradeInputWork *wk);
static u32 Input_NationHead1DecideFunction(WorldTradeInputWork *wk, int decide);
static u32 Input_NationHead1SelectMain(WorldTradeInputWork *wk, u8 *seeCheck);
static u32 Input_NationDecideFunction(WorldTradeInputWork *wk, int decide);
static void Input_NationPageRefresh(WorldTradeInputWork *wk, int move);
static u32 Input_NationSelectMain(WorldTradeInputWork *wk);
static void Input_HeadWord1Init(WorldTradeInputWork *wk, int type, int x);
static void Input_SexSelectInit(WorldTradeInputWork *wk);
static void Input_LevelSelectInit(WorldTradeInputWork *wk);
static void Input_SysPrint(BGWinFrame *frm, BmpWin *win, StrBuf *str, int x, u16 color, WorldTradePrint *print);
static u32 Input_SequenceNone(WorldTradeInputWork *wk);
static u32 Input_SequenceWindowIn(WorldTradeInputWork *wk);
static u32 Input_SequenceWindowWait(WorldTradeInputWork *wk);
static u32 Input_SequenceWindowOut(WorldTradeInputWork *wk);
static u32 Input_SequenceWindowOff(WorldTradeInputWork *wk);
static u32 Input_SequenceWindowOutAll(WorldTradeInputWork *wk);
static u32 Input_SequenceHead1Init(WorldTradeInputWork *wk);
static u32 Input_SequenceHead1Main(WorldTradeInputWork *wk);
static u32 Input_SequenceHead1Exit(WorldTradeInputWork *wk);
static u32 Input_SequenceHead1Return(WorldTradeInputWork *wk);
static u32 Input_SequenceHead2Init(WorldTradeInputWork *wk);
static u32 Input_SequenceHead2Main(WorldTradeInputWork *wk);
static u32 Input_SequenceHead2Exit(WorldTradeInputWork *wk);
static u32 Input_SequenceHead2Return(WorldTradeInputWork *wk);
static int Input_PokemonNameCountSeen(u8 *sinnoh, PokeDexSave *dex, int num, u16 *sortList, int start, int end);
static int Input_PokemonNameListMake(ListMenuOption **menulist, MsgData *monsNameManager, MsgData *messageManager,
                                     u8 *sinnoh, int head, PokeDexSave *dex);
static void Input_PokemonNameListPrint(WorldTradeInputWork *wk, int page, int max);
static void Input_NationListPrint(WorldTradeInputWork *wk, int page, int max);
static u32 Input_SequencePokemonNameInit(WorldTradeInputWork *wk);
static u32 Input_SequencePokemonNameMain(WorldTradeInputWork *wk);
static u32 Input_SequencePokemonNameCancelExit(WorldTradeInputWork *wk);
static u32 Input_SequencePokemonNameExit(WorldTradeInputWork *wk);
static u32 Input_SequenceNationHead1Init(WorldTradeInputWork *wk);
static u32 Input_SequenceNationHead1Main(WorldTradeInputWork *wk);
static u32 Input_SequenceNationHead1Exit(WorldTradeInputWork *wk);
static u32 Input_SequenceNationHead1Return(WorldTradeInputWork *wk);
static u32 Input_SequenceNationHead2Init(WorldTradeInputWork *wk);
static u32 Input_SequenceNationHead2Main(WorldTradeInputWork *wk);
static u32 Input_SequenceNationHead2Exit(WorldTradeInputWork *wk);
static u32 Input_SequenceNationHead2Return(WorldTradeInputWork *wk);
static u32 Input_SequenceNationInit(WorldTradeInputWork *wk);
static u32 Input_SequenceNationMain(WorldTradeInputWork *wk);
static u32 Input_SequenceNationCancelExit(WorldTradeInputWork *wk);
static u32 Input_SequenceNationExit(WorldTradeInputWork *wk);
static u32 Input_SequenceSexInit(WorldTradeInputWork *wk);
static u32 Input_SequenceSexMain(WorldTradeInputWork *wk);
static u32 Input_SequenceSexExit(WorldTradeInputWork *wk);
static u32 Input_SequenceLevelInit(WorldTradeInputWork *wk);
static u32 Input_SequenceLevelMain(WorldTradeInputWork *wk);
static u32 Input_SequenceLevelExit(WorldTradeInputWork *wk);
static void Input_SystemPrint(BGWinFrame *frm, MsgData *messageManager, BmpWin *win, int messageNumber, int x,
                              u16 color, WorldTradePrint *print);
static void Input_TouchPrint(BGWinFrame *frm, MsgData *messageManager, BmpWin *win, int messageNumber,
                             WorldTradePrint *print);
static void Input_PagePrint(BGWinFrame *frm, WorldTradeNumberFont *numberFont, BmpWin *win, int page, int max);
static int Input_PokemonSeeCountInitial(WorldTradeInputWork *wk, int initial);
static BOOL Input_PokemonSeeCountCategory(WorldTradeInputWork *wk, int select);
static int Input_NationCountInitial(WorldTradeInputWork *wk, int initial);
static BOOL Input_NationCountCategory(WorldTradeInputWork *wk, int select);

// Where the windows and the cursor's stops of each list are, in characters or pixels
static const u8 sSexWindowPosition[3][2] = { { 3, 3 }, { 3, 7 }, { 3, 11 } };
static const u8 sLevelWindowPosition[4][2] = { { 3, 2 }, { 3, 5 }, { 3, 8 }, { 3, 11 } };
static const u8 sSexCursorPosition[4][2] = { { 192, 32 }, { 192, 64 }, { 192, 96 }, { 192, 136 } };
static const u8 sLevelCursorPosition[5][2] = { { 192, 24 }, { 192, 48 }, { 192, 72 }, { 192, 96 }, { 192, 136 } };
static const u8 sNameCursorPosition[5][2] = { { 192, 24 }, { 192, 48 }, { 192, 72 }, { 192, 96 }, { 192, 136 } };
static const u8 sNameWindowPosition[4][3] = { { 4, 2, 0 }, { 4, 5, 0 }, { 4, 8, 0 }, { 4, 11, 0 } };
static const u8 sNationCursorPosition[6][2] = { { 136, 16 }, { 136, 40 },  { 136, 64 },
                                                { 136, 88 }, { 136, 112 }, { 192, 136 } };
static const u8 sNationWindowPosition[6][2] = { { 3, 1 }, { 3, 4 }, { 3, 7 }, { 3, 10 }, { 3, 13 }, { 24, 17 } };

// The gender each choice searches for: either, male or female, and the Back button
static const int sSexSelectTable[4] = { WT_INPUT_SEX_ANY, WT_INPUT_SEX_MALE, WT_INPUT_SEX_FEMALE, INPUT_CANCEL };

// Where the cursor goes from each choice of the initials with up, down, left and right
static const u8 sHead2KeyTable[4][4] = { { INPUT_HEAD2_BACK, INPUT_HEAD2_BACK, 2, 1 },
                                         { INPUT_HEAD2_BACK, INPUT_HEAD2_BACK, 0, 2 },
                                         { INPUT_HEAD2_BACK, INPUT_HEAD2_BACK, 1, 0 },
                                         { 2, 2, INPUT_HEAD2_BACK, INPUT_HEAD2_BACK } };

static const TouchRect sSexTouchTable[5] = {
    { 24, 44, 136, 248 }, { 56, 76, 136, 248 }, { 88, 108, 136, 248 }, { 133, 154, 197, 250 }, { TOUCH_RECT_END },
};

static const u8 sHead1WindowPosition[12][2] = {
    { 2, 5 },  { 6, 5 },  { 10, 5 },  { 2, 8 },  { 6, 8 }, { 10, 8 },
    { 2, 11 }, { 6, 11 }, { 10, 11 }, { 9, 17 }, { 2, 2 }, { 1, 2 },
};
static const u8 sHead1CursorPosition[12][2] = {
    { 2, 5 },  { 6, 5 },  { 10, 5 },  { 2, 8 },  { 6, 8 }, { 10, 8 },
    { 2, 11 }, { 6, 11 }, { 10, 11 }, { 8, 17 }, { 2, 2 }, { 1, 2 },
};

static const TouchRect sHead2TouchTable[5] = {
    { 39, 56, 142, 159 }, { 39, 56, 174, 191 }, { 39, 56, 206, 223 }, { 133, 154, 197, 250 }, { TOUCH_RECT_END },
};
static const TouchRect sNameTouchTable[8] = {
    { 16, 35, 136, 248 },   { 40, 60, 136, 248 },   { 64, 84, 136, 248 },   { 88, 108, 136, 248 },
    { 133, 154, 198, 248 }, { 108, 129, 143, 160 }, { 108, 126, 223, 240 }, { TOUCH_RECT_END },
};

static const u8 sNationHead1CursorPosition[11][2] = {
    { 2, 5 }, { 6, 5 }, { 10, 5 }, { 2, 8 }, { 6, 8 }, { 10, 8 }, { 2, 11 }, { 6, 11 }, { 10, 11 }, { 8, 17 }, { 8, 3 },
};

static const TouchRect sNationTouchTable[9] = {
    { 8, 28, 8, 247 },      { 32, 52, 8, 247 },   { 56, 76, 8, 247 },     { 80, 100, 8, 247 }, { 104, 124, 8, 247 },
    { 133, 154, 195, 248 }, { 124, 145, 77, 96 }, { 124, 145, 173, 190 }, { TOUCH_RECT_END },
};

// Where each group's initials start among the 26
static const int sHeadOffset[9] = { 0, 3, 6, 9, 12, 15, 18, 21, 24 };

static const u8 sHead1KeyTable[10][4] = {
    { INPUT_HEAD_CANCEL, 3, 2, 1 },
    { INPUT_HEAD_CANCEL, 4, 0, 2 },
    { INPUT_HEAD_CANCEL, 5, 1, 0 },
    { 0, 6, 5, 4 },
    { 1, 7, 3, 5 },
    { 2, 8, 4, 3 },
    { 3, INPUT_HEAD_CANCEL, 8, 7 },
    { 4, INPUT_HEAD_CANCEL, 6, 8 },
    { 5, INPUT_HEAD_CANCEL, 7, 6 },
    { 8, 2, INPUT_HEAD_CANCEL, INPUT_HEAD_CANCEL },
};
static const TouchRect sHead1TouchTable[11] = {
    { 39, 56, 142, 167 },  { 39, 56, 174, 199 },   { 39, 56, 206, 231 },  { 63, 80, 142, 167 },
    { 63, 80, 174, 199 },  { 63, 80, 206, 231 },   { 87, 104, 142, 167 }, { 87, 104, 174, 199 },
    { 87, 104, 206, 231 }, { 133, 154, 197, 250 }, { TOUCH_RECT_END },
};
static const u8 sNationHead1KeyTable[11][4] = {
    { INPUT_NATION_ANY, 3, 2, 1 },
    { INPUT_NATION_ANY, 4, 0, 2 },
    { INPUT_NATION_ANY, 5, 1, 0 },
    { 0, 6, 5, 4 },
    { 1, 7, 3, 5 },
    { 2, 8, 4, 3 },
    { 3, INPUT_HEAD_CANCEL, 8, 7 },
    { 4, INPUT_HEAD_CANCEL, 6, 8 },
    { 5, INPUT_HEAD_CANCEL, 7, 6 },
    { 8, INPUT_NATION_ANY, INPUT_HEAD_CANCEL, INPUT_HEAD_CANCEL },
    { INPUT_HEAD_CANCEL, 0, INPUT_NATION_ANY, INPUT_NATION_ANY },
};
static const TouchRect sNationHead1TouchTable[12] = {
    { 39, 56, 142, 167 },  { 39, 56, 174, 199 },   { 39, 56, 206, 231 },  { 63, 80, 142, 167 },
    { 63, 80, 174, 199 },  { 63, 80, 206, 231 },   { 87, 104, 142, 167 }, { 87, 104, 174, 199 },
    { 87, 104, 206, 231 }, { 133, 154, 197, 250 }, { 16, 35, 136, 248 },  { TOUCH_RECT_END },
};

// The initials of each group, as the first and the count
static const WorldTradeHeadwordRange sHeadwordRange[9] = {
    { 0, 3 }, { 3, 3 }, { 6, 3 }, { 9, 3 }, { 12, 3 }, { 15, 3 }, { 18, 3 }, { 21, 3 }, { 24, 2 },
};

// The message of each initial
static const u32 sHeadwordMessage[27] = {
    0xca, 0xcb, 0xcc, 0xcd, 0xce, 0xcf, 0xd0, 0xd1, 0xd2, 0xd3, 0xd4, 0xd5, 0xd6, 0xd7,
    0xd8, 0xd9, 0xda, 0xdb, 0xdc, 0xdd, 0xde, 0xdf, 0xe0, 0xe1, 0xe2, 0xe3, 0xf6,
};

static u32 (*sInputFunctionTable[])(WorldTradeInputWork *wk) = {
    Input_SequenceNone,
    Input_SequenceWindowIn,
    Input_SequenceWindowWait,
    Input_SequenceWindowOut,
    Input_SequenceWindowOff,
    Input_SequenceWindowOutAll,
    Input_SequenceHead1Init,
    Input_SequenceHead1Main,
    Input_SequenceHead1Exit,
    Input_SequenceHead1Return,
    Input_SequenceHead2Init,
    Input_SequenceHead2Main,
    Input_SequenceHead2Exit,
    Input_SequenceHead2Return,
    Input_SequencePokemonNameInit,
    Input_SequencePokemonNameMain,
    Input_SequencePokemonNameCancelExit,
    Input_SequencePokemonNameExit,
    Input_SequenceNationHead1Init,
    Input_SequenceNationHead1Main,
    Input_SequenceNationHead1Exit,
    Input_SequenceNationHead1Return,
    Input_SequenceNationHead2Init,
    Input_SequenceNationHead2Main,
    Input_SequenceNationHead2Exit,
    Input_SequenceNationHead2Return,
    Input_SequenceNationInit,
    Input_SequenceNationMain,
    Input_SequenceNationCancelExit,
    Input_SequenceNationExit,
    Input_SequenceSexInit,
    Input_SequenceSexMain,
    Input_SequenceSexExit,
    Input_SequenceLevelInit,
    Input_SequenceLevelMain,
    Input_SequenceLevelExit,
};

static void Input_SelectBmpWindowAdd(WorldTradeInputWork *wk, int mode) {
    int i;

    GFL_BGSystemFillChar(wk->bgFrame, 0, 1, 0);
    switch (mode) {
    case INPUT_MODE_HEADWORD_1:
        wk->menuWin[14] = BmpWindow_CreateDynamic(wk->bgFrame, 9, 17, 6, 2, 1, 1);
        GFL_BitmapFill(BmpWindow_GetBitmap(wk->menuWin[14]), 10);
        for (i = 0; i < 9; i++) {
            wk->menuWin[i] = BmpWindow_CreateDynamic(wk->bgFrame, sHead1WindowPosition[i][0],
                                                     sHead1WindowPosition[i][1], 3, 2, 1, 1);
            GFL_BitmapFill(BmpWindow_GetBitmap(wk->menuWin[i]), 10);
        }
        break;
    case INPUT_MODE_HEADWORD_2:
        wk->menuWin[14] = BmpWindow_CreateDynamic(wk->bgFrame, 9, 17, 6, 2, 1, 1);
        GFL_BitmapFill(BmpWindow_GetBitmap(wk->menuWin[14]), 10);
        wk->menuWin[0] = BmpWindow_CreateDynamic(wk->bgFrame, 2, 2, 3, 2, 1, 1);
        GFL_BitmapFill(BmpWindow_GetBitmap(wk->menuWin[0]), 7);
        for (i = 1; i < 4; i++) {
            wk->menuWin[i] = BmpWindow_CreateDynamic(wk->bgFrame, sHead1WindowPosition[i - 1][0],
                                                     sHead1WindowPosition[i - 1][1], 2, 2, 1, 1);
            GFL_BitmapFill(BmpWindow_GetBitmap(wk->menuWin[i]), 10);
        }
        break;
    case INPUT_MODE_POKEMON_NAME:
        wk->menuWin[14] = BmpWindow_CreateDynamic(wk->bgFrame, 9, 17, 6, 2, 1, 1);
        GFL_BitmapFill(BmpWindow_GetBitmap(wk->menuWin[14]), 10);
        for (i = 0; i < 4; i++) {
            wk->menuWin[i] =
                BmpWindow_CreateDynamic(wk->bgFrame, sNameWindowPosition[i][0], sNameWindowPosition[i][1], 8, 2, 1, 1);
            GFL_BitmapFill(BmpWindow_GetBitmap(wk->menuWin[i]), 10);
        }
        wk->menuWin[4] = BmpWindow_CreateDynamic(wk->bgFrame, 5, 14, 5, 1, 1, 1);
        GFL_BitmapFill(BmpWindow_GetBitmap(wk->menuWin[4]), 8);
        break;
    case INPUT_MODE_NATION_HEAD1:
        wk->menuWin[14] = BmpWindow_CreateDynamic(wk->bgFrame, 9, 17, 6, 2, 1, 1);
        GFL_BitmapFill(BmpWindow_GetBitmap(wk->menuWin[14]), 10);
        for (i = 0; i < 9; i++) {
            wk->menuWin[i] = BmpWindow_CreateDynamic(wk->bgFrame, sHead1WindowPosition[i][0],
                                                     sHead1WindowPosition[i][1], 3, 2, 1, 1);
            GFL_BitmapFill(BmpWindow_GetBitmap(wk->menuWin[i]), 10);
        }
        wk->menuWin[15] = BmpWindow_CreateDynamic(wk->bgFrame, 1, 2, 9, 2, 1, 1);
        GFL_BitmapFill(BmpWindow_GetBitmap(wk->menuWin[15]), 10);
        break;
    case INPUT_MODE_NATION:
        wk->menuWin[14] = BmpWindow_CreateDynamic(wk->bgFrame, 24, 17, 6, 2, 1, 1);
        GFL_BitmapFill(BmpWindow_GetBitmap(wk->menuWin[14]), 10);
        for (i = 0; i < 5; i++) {
            wk->menuWin[i] = BmpWindow_CreateDynamic(wk->bgFrame, sNationWindowPosition[i][0],
                                                     sNationWindowPosition[i][1], 23, 2, 1, 1);
            GFL_BitmapFill(BmpWindow_GetBitmap(wk->menuWin[i]), 10);
        }
        wk->menuWin[5] = BmpWindow_CreateDynamic(wk->bgFrame, 13, 16, 5, 1, 1, 1);
        GFL_BitmapFill(BmpWindow_GetBitmap(wk->menuWin[5]), 10);
        break;
    case INPUT_MODE_SEX:
        wk->menuWin[14] = BmpWindow_CreateDynamic(wk->bgFrame, 9, 17, 6, 2, 1, 1);
        GFL_BitmapFill(BmpWindow_GetBitmap(wk->menuWin[14]), 10);
        for (i = 0; i < 3; i++) {
            wk->menuWin[i] =
                BmpWindow_CreateDynamic(wk->bgFrame, sSexWindowPosition[i][0], sSexWindowPosition[i][1], 9, 2, 1, 1);
            GFL_BitmapFill(BmpWindow_GetBitmap(wk->menuWin[i]), 10);
        }
        break;
    case INPUT_MODE_LEVEL:
        wk->menuWin[14] = BmpWindow_CreateDynamic(wk->bgFrame, 9, 17, 6, 2, 1, 1);
        GFL_BitmapFill(BmpWindow_GetBitmap(wk->menuWin[14]), 10);
        for (i = 0; i < 4; i++) {
            wk->menuWin[i] = BmpWindow_CreateDynamic(wk->bgFrame, sLevelWindowPosition[i][0],
                                                     sLevelWindowPosition[i][1], 11, 2, 1, 1);
            GFL_BitmapFill(BmpWindow_GetBitmap(wk->menuWin[i]), 10);
        }
        wk->menuWin[4] = BmpWindow_CreateDynamic(wk->bgFrame, 5, 14, 5, 1, 1, 1);
        GFL_BitmapFill(BmpWindow_GetBitmap(wk->menuWin[4]), 8);
        break;
    }
}

// Clears the windows' characters, and the frame's edge when the window was moved to its place
static inline void Input_ClearFrameEdge(s8 x) {
    if (x == 16) {
        GFL_BGSystemFillScriptArea(INPUT_FRAME_BG, 5, 16, 1, 1, 15, 16);
        GFL_BGSystemFillScriptArea(INPUT_FRAME_BG, 6, 17, 1, 15, 15, 16);
        GFL_BGSystemLoadScript(INPUT_FRAME_BG);
    }
}

static inline void Input_ClearMenuWindow(WorldTradeInputWork *wk, int i) {
    GFL_BitmapFill(BmpWindow_GetBitmap(wk->menuWin[i]), 10);
    BmpWindow_FlushChar(wk->menuWin[i]);
    BmpWindow_Free(wk->menuWin[i]);
}

static void Input_SelectBmpWindowDel(WorldTradeInputWork *wk, int mode) {
    int i;
    s8 x;
    s8 y;

    BGWindowFrame_GetPosition(wk->bgWindowFrm, 0, &x, &y);
    switch (mode) {
    case INPUT_MODE_HEADWORD_1:
        for (i = 0; i < 9; i++) {
            Input_ClearMenuWindow(wk, i);
        }
        Input_ClearFrameEdge(x);
        BmpWindow_Free(wk->menuWin[14]);
        break;
    case INPUT_MODE_HEADWORD_2:
        for (i = 0; i < 4; i++) {
            Input_ClearMenuWindow(wk, i);
        }
        Input_ClearFrameEdge(x);
        BmpWindow_Free(wk->menuWin[14]);
        break;
    case INPUT_MODE_POKEMON_NAME:
        for (i = 0; i < 5; i++) {
            Input_ClearMenuWindow(wk, i);
        }
        Input_ClearFrameEdge(x);
        BmpWindow_Free(wk->menuWin[14]);
        break;
    case INPUT_MODE_NATION_HEAD1:
        for (i = 0; i < 9; i++) {
            Input_ClearMenuWindow(wk, i);
        }
        Input_ClearFrameEdge(x);
        BmpWindow_Free(wk->menuWin[14]);
        BmpWindow_Free(wk->menuWin[15]);
        break;
    case INPUT_MODE_NATION:
        for (i = 0; i < 6; i++) {
            Input_ClearMenuWindow(wk, i);
        }
        BmpWindow_Free(wk->menuWin[14]);
        break;
    case INPUT_MODE_SEX:
        for (i = 0; i < 3; i++) {
            BmpWindow_Free(wk->menuWin[i]);
        }
        BmpWindow_Free(wk->menuWin[14]);
        break;
    case INPUT_MODE_LEVEL:
        for (i = 0; i < 5; i++) {
            BmpWindow_Free(wk->menuWin[i]);
        }
        BmpWindow_Free(wk->menuWin[14]);
        break;
    }
    GFL_BGSystemFreeFilledChar(wk->bgFrame, 1, 0);
}

WorldTradeInputWork *WorldTrade_Input_Init(WorldTradeInputHeader *header, int frame, int situation) {
    WorldTradeInputWork *wk =
        GFL_HeapAllocate(HEAPID_WORLDTRADE, sizeof(WorldTradeInputWork), FALSE, "worldtrade_input.c", 914);

    wk->menuWin = header->menuWin;
    wk->backWindow = header->backWindow;
    wk->cursorActor = header->cursorActor;
    wk->arrowActor[0] = header->arrowActor[0];
    wk->arrowActor[1] = header->arrowActor[1];
    wk->searchCursorActor = header->searchCursorActor;
    wk->messageManager = header->messageManager;
    wk->monsNameManager = header->monsNameManager;
    wk->countryNameManager = header->countryNameManager;
    wk->dex = header->dex;
    wk->sinnohTable = header->sinnohTable;
    wk->bgFrame = frame;
    wk->situation = situation;
    wk->head1 = 0;
    wk->head2 = 0;
    wk->poke = 0;
    wk->nation = 0;
    wk->sex = WT_INPUT_SEX_MALE;
    wk->level = 0;
    wk->listpos = 0;
    wk->listposBackupX = 0;
    wk->seq = WI_SEQUENCE_NONE;

    wk->bgWindowFrm = BGWindowFrame_Create(BGWINFRAME_TRANSFER_VBLANK, 1, HEAPID_WORLDTRADE);
    BGWindowFrame_InitFrame(wk->bgWindowFrm, 0, 2, 32, 20);
    WorldTrade_CellActor_PositionChange(wk->cursorActor, 144, 40);
    CellActor_SetSequence(wk->cursorActor, 4);
    CellActor_SetAutoAnim(wk->cursorActor, TRUE);
    CellActor_SetVisible(wk->cursorActor, FALSE);
    wk->numberFont = WorldTrade_NumberFontCreate(15, 14, 2, HEAPID_WORLDTRADE);
    WorldTrade_PrintInit(&wk->print, header->config);
    return wk;
}

void WorldTrade_Input_Start(WorldTradeInputWork *wk, int type) {
    wk->type = type;
    switch (type) {
    case INPUT_MODE_POKEMON_NAME:
        wk->listposBackupX = 0;
        wk->listpos = 0;
        wk->head1 = 0;
        wk->head2 = 0;
        wk->seq = WI_SEQUENCE_HEAD1_INIT;
        break;
    case INPUT_MODE_NATION:
        wk->listposBackupX = 0;
        wk->listpos = 0;
        wk->head1 = 0;
        wk->head2 = 0;
        wk->seq = WI_SEQUENCE_NATION_HEAD1_INIT;
        break;
    case INPUT_MODE_SEX:
        wk->listposBackupX = 0;
        wk->listpos = 0;
        wk->seq = WI_SEQUENCE_SEX_INIT;
        break;
    case INPUT_MODE_LEVEL:
        wk->listposBackupX = 0;
        wk->listpos = 0;
        wk->seq = WI_SEQUENCE_LEVEL_INIT;
        break;
    }
}

void WorldTrade_Input_Exit(WorldTradeInputWork *wk) {
    WorldTrade_PrintExit(&wk->print);
    WorldTrade_NumberFontDelete(wk->numberFont);
    BGWindowFrame_Delete(wk->bgWindowFrm);
    GFL_HeapFree(wk);
}

u32 WorldTrade_Input_Main(WorldTradeInputWork *wk) {
    u32 ret = sInputFunctionTable[wk->seq](wk);

    BGWindowFrame_UpdateMoves(wk->bgWindowFrm);
    WorldTrade_PrintMain(&wk->print);
    WorldTrade_NumberFontMain(wk->numberFont);
    return ret;
}

static u32 Input_TouchPanelFunction(WorldTradeInputWork *wk, int mode) {
    switch (mode) {
    case INPUT_MODE_HEADWORD_1:
        return GFL_HIDGetTouchPressedRect(sHead1TouchTable);
    case INPUT_MODE_NATION_HEAD1:
        return GFL_HIDGetTouchPressedRect(sNationHead1TouchTable);
    case INPUT_MODE_POKEMON_NAME:
    case INPUT_MODE_LEVEL:
        return GFL_HIDGetTouchPressedRect(sNameTouchTable);
    case INPUT_MODE_SEX:
        return GFL_HIDGetTouchPressedRect(sSexTouchTable);
    case INPUT_MODE_NATION:
        return GFL_HIDGetTouchPressedRect(sNationTouchTable);
    case INPUT_MODE_HEADWORD_2:
    case INPUT_MODE_NATION_HEAD2:
        return GFL_HIDGetTouchPressedRect(sHead2TouchTable);
    }
}

static u32 Input_WordHeadSelectMain(WorldTradeInputWork *wk, u8 *seeCheck) {
    int pos = wk->listpos;
    u32 ret;
    u32 hit;

    if (pos < INPUT_HEAD_CANCEL) {
        wk->listposBackupX = pos;
    }
    if (GCTX_HIDGetPressedKeys() != 0 && GCTX_HIDIsUsingTouch() == TRUE) {
        CellActor_SetVisible(wk->cursorActor, TRUE);
        GCTX_HIDSetUsingTouch(FALSE);
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        return INPUT_NULL;
    }
    if (GCTX_HIDIsUsingTouch() == FALSE) {
        if (GCTX_HIDGetTypedKeys() & PAD_KEY_UP) {
            wk->listpos = sHead1KeyTable[wk->listpos][0];
        } else if (GCTX_HIDGetTypedKeys() & PAD_KEY_DOWN) {
            wk->listpos = sHead1KeyTable[wk->listpos][1];
        } else if (GCTX_HIDGetTypedKeys() & PAD_KEY_LEFT) {
            wk->listpos = sHead1KeyTable[wk->listpos][2];
        } else if (GCTX_HIDGetTypedKeys() & PAD_KEY_RIGHT) {
            wk->listpos = sHead1KeyTable[wk->listpos][3];
        }
    }
    // Back into the grid from the Back button, at the column it was left from
    if (pos >= INPUT_HEAD_CANCEL && wk->listpos < INPUT_HEAD_CANCEL) {
        if (GCTX_HIDGetTypedKeys() & PAD_KEY_UP) {
            wk->listpos = wk->listposBackupX;
            while (wk->listpos + 3 < INPUT_HEAD_CANCEL) {
                wk->listpos += 3;
            }
        } else if (GCTX_HIDGetTypedKeys() & PAD_KEY_DOWN) {
            wk->listpos = wk->listposBackupX;
            while (wk->listpos - 3 >= 0) {
                wk->listpos -= 3;
            }
        }
    }
    if (pos != wk->listpos) {
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        WorldTrade_CellActor_PositionChange(wk->cursorActor, (sHead1CursorPosition[wk->listpos][0] + 16) * 8,
                                            sHead1CursorPosition[wk->listpos][1] * 8);
        if (wk->listpos == INPUT_HEAD_CANCEL) {
            CellActor_SetSequence(wk->cursorActor, 5);
        } else {
            CellActor_SetSequence(wk->cursorActor, 18);
        }
    }

    ret = INPUT_NULL;
    hit = Input_TouchPanelFunction(wk, INPUT_MODE_HEADWORD_1);
    if (hit != (u32)TOUCH_RECT_NONE) {
        WorldTrade_CellActor_PositionChange(wk->cursorActor, (sHead1CursorPosition[hit][0] + 16) * 8,
                                            sHead1CursorPosition[hit][1] * 8);
        if (hit == INPUT_HEAD_CANCEL) {
            CellActor_SetSequence(wk->cursorActor, 5);
        } else {
            wk->listpos = hit;
            CellActor_SetSequence(wk->cursorActor, 18);
        }
        if (hit == INPUT_HEAD_CANCEL) {
            GFL_SoundSEPlay(SEQ_SE_CANCEL1);
            ret = INPUT_CANCEL;
        } else if (seeCheck == NULL || seeCheck[hit] != 0) {
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            ret = hit;
        }
        if (ret == INPUT_NULL && GCTX_HIDIsUsingTouch() == FALSE) {
            CellActor_SetVisible(wk->cursorActor, FALSE);
        }
        GCTX_HIDSetUsingTouch(TRUE);
        return ret;
    }

    if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_A) {
        if (wk->listpos == INPUT_HEAD_CANCEL) {
            GFL_SoundSEPlay(SEQ_SE_CANCEL1);
            return INPUT_CANCEL;
        }
        GFL_ASSERT(wk->listpos < INPUT_HEAD_CANCEL);
        if (seeCheck == NULL || seeCheck[wk->listpos] != 0) {
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            return wk->listpos;
        }
    } else if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_B) {
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        CellActor_SetSequence(wk->cursorActor, 5);
        WorldTrade_CellActor_PositionChange(wk->cursorActor, 192, 136);
        return INPUT_CANCEL;
    }
    return INPUT_NULL;
}

static u32 Input_Head2DecideFunction(WorldTradeInputWork *wk, int decide) {
    if (decide != INPUT_HEAD2_BACK) {
        if (wk->head1 <= 8) {
            if (decide >= sHeadwordRange[wk->head1].count) {
                decide = INPUT_NULL;
            }
            return decide;
        }
        return decide;
    }
    return INPUT_CANCEL;
}

static u32 Input_WordHead2SelectMain(WorldTradeInputWork *wk, u8 *seeCheck) {
    int pos = wk->listpos;
    u32 hit;

    if (pos < INPUT_HEAD2_BACK) {
        wk->listposBackupX = pos;
    }
    if (GCTX_HIDGetPressedKeys() != 0 && GCTX_HIDIsUsingTouch() == TRUE) {
        CellActor_SetVisible(wk->cursorActor, TRUE);
        GCTX_HIDSetUsingTouch(FALSE);
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        return INPUT_NULL;
    }
    if (GCTX_HIDIsUsingTouch() == FALSE) {
        if (GCTX_HIDGetTypedKeys() & PAD_KEY_UP) {
            wk->listpos = sHead2KeyTable[wk->listpos][0];
        } else if (GCTX_HIDGetTypedKeys() & PAD_KEY_DOWN) {
            wk->listpos = sHead2KeyTable[wk->listpos][1];
        } else if (GCTX_HIDGetTypedKeys() & PAD_KEY_LEFT) {
            wk->listpos = sHead2KeyTable[wk->listpos][2];
        } else if (GCTX_HIDGetTypedKeys() & PAD_KEY_RIGHT) {
            wk->listpos = sHead2KeyTable[wk->listpos][3];
        }
    }
    if (pos == INPUT_HEAD2_BACK && wk->listpos < INPUT_HEAD2_BACK) {
        wk->listpos = wk->listposBackupX;
    }
    if (pos != wk->listpos) {
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        if (wk->listpos == INPUT_HEAD2_BACK) {
            WorldTrade_CellActor_PositionChange(wk->cursorActor, 192, 136);
            CellActor_SetSequence(wk->cursorActor, 5);
        } else {
            WorldTrade_CellActor_PositionChange(wk->cursorActor, (sHead1CursorPosition[wk->listpos][0] + 16) * 8,
                                                sHead1CursorPosition[wk->listpos][1] * 8);
            CellActor_SetSequence(wk->cursorActor, 4);
        }
    }

    hit = Input_TouchPanelFunction(wk, INPUT_MODE_HEADWORD_2);
    if (hit != (u32)TOUCH_RECT_NONE) {
        if (hit == INPUT_HEAD2_BACK) {
            WorldTrade_CellActor_PositionChange(wk->cursorActor, 192, 136);
            CellActor_SetSequence(wk->cursorActor, 5);
        } else {
            wk->listpos = hit;
            WorldTrade_CellActor_PositionChange(wk->cursorActor, (sHead1CursorPosition[hit][0] + 16) * 8,
                                                sHead1CursorPosition[hit][1] * 8);
            CellActor_SetSequence(wk->cursorActor, 4);
        }
        hit = Input_Head2DecideFunction(wk, hit);
        if (hit == INPUT_CANCEL) {
            GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        } else if (seeCheck == NULL || seeCheck[sHeadOffset[wk->head1] + hit] != 0) {
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        } else {
            hit = INPUT_NULL;
            if (GCTX_HIDIsUsingTouch() == FALSE) {
                CellActor_SetVisible(wk->cursorActor, FALSE);
            }
        }
        GCTX_HIDSetUsingTouch(TRUE);
        return hit;
    }

    if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_A) {
        hit = Input_Head2DecideFunction(wk, wk->listpos);
        if (hit == INPUT_NULL) {
            return hit;
        }
        if (hit == INPUT_CANCEL) {
            GFL_SoundSEPlay(SEQ_SE_CANCEL1);
            return hit;
        }
        if (seeCheck == NULL || seeCheck[sHeadOffset[wk->head1] + hit] != 0) {
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            return hit;
        }
    } else if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_B) {
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        CellActor_SetSequence(wk->cursorActor, 5);
        WorldTrade_CellActor_PositionChange(wk->cursorActor, 192, 136);
        return INPUT_CANCEL;
    }
    return INPUT_NULL;
}

static int Input_ListPageNumber(int num, int inPage) {
    if (num == 0) {
        return 1;
    }
    return (num + (inPage - 1)) / inPage;
}

static u32 Input_NameDecideFunction(WorldTradeInputWork *wk, int decide) {
    switch (decide) {
    case INPUT_LIST_BACK:
        return INPUT_CANCEL;
    case INPUT_LIST_PREVIOUS_PAGE:
        Input_NamePageRefresh(wk, -1);
        return INPUT_NULL;
    case INPUT_LIST_NEXT_PAGE:
        Input_NamePageRefresh(wk, 1);
        return INPUT_NULL;
    default: {
        int index = decide + wk->page * 4;

        if (index < wk->listMax) {
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            return wk->nameList[index].value;
        }
        return INPUT_NULL;
    }
    }
}

static void Input_NamePageRefresh(WorldTradeInputWork *wk, int move) {
    int max = Input_ListPageNumber(wk->listMax, 4) - 1;

    if (max == 0) {
        return;
    }
    if (move < 0) {
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        CellActor_SetAutoAnim(wk->arrowActor[1], TRUE);
        CellActor_SetSequence(wk->arrowActor[1], 39);
        if (wk->page != 0) {
            wk->page--;
        } else {
            wk->page = max;
        }
    } else {
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        CellActor_SetAutoAnim(wk->arrowActor[0], TRUE);
        CellActor_SetSequence(wk->arrowActor[0], 38);
        if (wk->page < max) {
            wk->page++;
        } else {
            wk->page = 0;
        }
    }
    Input_PokemonNameListPrint(wk, wk->page, wk->listMax);
    Input_PagePrint(wk->bgWindowFrm, wk->numberFont, wk->menuWin[4], wk->page, Input_ListPageNumber(wk->listMax, 4));
}

static u32 Input_PokemonNameSelectMain(WorldTradeInputWork *wk) {
    int pos = wk->listpos;
    u32 hit;

    if (GCTX_HIDGetPressedKeys() != 0 && GCTX_HIDIsUsingTouch() == TRUE) {
        CellActor_SetVisible(wk->cursorActor, TRUE);
        GCTX_HIDSetUsingTouch(FALSE);
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        return INPUT_NULL;
    }
    if (GCTX_HIDIsUsingTouch() == FALSE) {
        if (GCTX_HIDGetTypedKeys() & PAD_KEY_UP) {
            if (wk->listpos != 0) {
                wk->listpos--;
            } else {
                wk->listpos = INPUT_LIST_BACK;
            }
        } else if (GCTX_HIDGetTypedKeys() & PAD_KEY_DOWN) {
            if (wk->listpos != INPUT_LIST_BACK) {
                wk->listpos++;
            } else {
                wk->listpos = 0;
            }
        } else if (GCTX_HIDGetTypedKeys() & PAD_KEY_LEFT) {
            Input_NamePageRefresh(wk, -1);
        } else if (GCTX_HIDGetTypedKeys() & PAD_KEY_RIGHT) {
            Input_NamePageRefresh(wk, 1);
        }
    }
    if (pos != wk->listpos) {
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        WorldTrade_CellActor_PositionChange(wk->cursorActor, sNameCursorPosition[wk->listpos][0],
                                            sNameCursorPosition[wk->listpos][1]);
        if (wk->listpos == INPUT_LIST_BACK) {
            CellActor_SetSequence(wk->cursorActor, 5);
        } else {
            CellActor_SetSequence(wk->cursorActor, 6);
        }
    }

    hit = Input_TouchPanelFunction(wk, INPUT_MODE_POKEMON_NAME);
    if (hit != (u32)TOUCH_RECT_NONE) {
        if (hit < 5) {
            WorldTrade_CellActor_PositionChange(wk->cursorActor, sNameCursorPosition[hit][0],
                                                sNameCursorPosition[hit][1]);
            if (hit == INPUT_LIST_BACK) {
                CellActor_SetSequence(wk->cursorActor, 5);
            } else {
                wk->listpos = hit;
                CellActor_SetSequence(wk->cursorActor, 6);
            }
        }
        hit = Input_NameDecideFunction(wk, hit);
        if (hit == INPUT_NULL && GCTX_HIDIsUsingTouch() == FALSE) {
            CellActor_SetVisible(wk->cursorActor, FALSE);
        }
        GCTX_HIDSetUsingTouch(TRUE);
        return hit;
    }

    if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_A) {
        return Input_NameDecideFunction(wk, wk->listpos);
    }
    if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_B) {
        WorldTrade_CellActor_PositionChange(wk->cursorActor, 192, 136);
        CellActor_SetSequence(wk->cursorActor, 5);
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        return INPUT_CANCEL;
    }
    return INPUT_NULL;
}

static u32 Input_SexSelectMain(WorldTradeInputWork *wk) {
    int pos = wk->listpos;
    u32 hit;
    u32 ret;

    if (GCTX_HIDGetPressedKeys() != 0 && GCTX_HIDIsUsingTouch() == TRUE) {
        CellActor_SetVisible(wk->cursorActor, TRUE);
        GCTX_HIDSetUsingTouch(FALSE);
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        return INPUT_NULL;
    }
    if (GCTX_HIDIsUsingTouch() == FALSE) {
        if (GCTX_HIDGetTypedKeys() & PAD_KEY_UP) {
            if (wk->listpos != 0) {
                wk->listpos--;
            } else {
                wk->listpos = INPUT_SEX_BACK;
            }
        } else if (GCTX_HIDGetTypedKeys() & PAD_KEY_DOWN) {
            if (wk->listpos != INPUT_SEX_BACK) {
                wk->listpos++;
            } else {
                wk->listpos = 0;
            }
        }
    }
    if (pos != wk->listpos) {
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        WorldTrade_CellActor_PositionChange(wk->cursorActor, sSexCursorPosition[wk->listpos][0],
                                            sSexCursorPosition[wk->listpos][1]);
        if (wk->listpos == INPUT_SEX_BACK) {
            CellActor_SetSequence(wk->cursorActor, 5);
        } else {
            CellActor_SetSequence(wk->cursorActor, 6);
        }
    }

    hit = Input_TouchPanelFunction(wk, INPUT_MODE_SEX);
    if (hit != (u32)TOUCH_RECT_NONE) {
        GCTX_HIDSetUsingTouch(TRUE);
        WorldTrade_CellActor_PositionChange(wk->cursorActor, sSexCursorPosition[hit][0], sSexCursorPosition[hit][1]);
        if (hit == INPUT_SEX_BACK) {
            CellActor_SetSequence(wk->cursorActor, 5);
        } else {
            CellActor_SetSequence(wk->cursorActor, 6);
        }
        ret = sSexSelectTable[hit];
        if (ret == INPUT_CANCEL) {
            GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        } else {
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        }
        return ret;
    }

    if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_A) {
        if (sSexSelectTable[wk->listpos] == INPUT_CANCEL) {
            GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        } else {
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        }
        return sSexSelectTable[wk->listpos];
    }
    if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_B) {
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        WorldTrade_CellActor_PositionChange(wk->cursorActor, 192, 136);
        CellActor_SetSequence(wk->cursorActor, 5);
        return INPUT_CANCEL;
    }
    return INPUT_NULL;
}

static void Input_LevelPageRefresh(WorldTradeInputWork *wk, int move) {
    if (move < 0) {
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        CellActor_SetAutoAnim(wk->arrowActor[1], TRUE);
        CellActor_SetSequence(wk->arrowActor[1], 39);
        if (wk->page != 0) {
            wk->page--;
        } else {
            wk->page = 2;
        }
    } else {
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        CellActor_SetAutoAnim(wk->arrowActor[0], TRUE);
        CellActor_SetSequence(wk->arrowActor[0], 38);
        if (wk->page < 2) {
            wk->page++;
        } else {
            wk->page = 0;
        }
    }
    Input_PokemonNameListPrint(wk, wk->page, wk->listMax);
    Input_PagePrint(wk->bgWindowFrm, wk->numberFont, wk->menuWin[4], wk->page, Input_ListPageNumber(wk->listMax, 4));
}

static u32 Input_LevelDecideFunction(WorldTradeInputWork *wk, int decide) {
    switch (decide) {
    case INPUT_LIST_BACK:
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        return INPUT_CANCEL;
    case INPUT_LIST_PREVIOUS_PAGE:
        Input_LevelPageRefresh(wk, -1);
        return INPUT_NULL;
    case INPUT_LIST_NEXT_PAGE:
        Input_LevelPageRefresh(wk, 1);
        return INPUT_NULL;
    default:
        if (decide + wk->page * 4 < wk->listMax) {
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            return wk->nameList[decide].value;
        }
        return INPUT_NULL;
    }
}

static u32 Input_LevelSelectMain(WorldTradeInputWork *wk) {
    int pos = wk->listpos;
    u32 hit;

    if (GCTX_HIDGetPressedKeys() != 0 && GCTX_HIDIsUsingTouch() == TRUE) {
        CellActor_SetVisible(wk->cursorActor, TRUE);
        GCTX_HIDSetUsingTouch(FALSE);
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        return INPUT_NULL;
    }
    if (GCTX_HIDIsUsingTouch() == FALSE) {
        if (GCTX_HIDGetTypedKeys() & PAD_KEY_UP) {
            if (wk->listpos != 0) {
                wk->listpos--;
            } else {
                wk->listpos = INPUT_LIST_BACK;
            }
        } else if (GCTX_HIDGetTypedKeys() & PAD_KEY_DOWN) {
            if (wk->listpos != INPUT_LIST_BACK) {
                wk->listpos++;
            } else {
                wk->listpos = 0;
            }
        } else if (GCTX_HIDGetTypedKeys() & PAD_KEY_LEFT) {
            Input_LevelPageRefresh(wk, -1);
        } else if (GCTX_HIDGetTypedKeys() & PAD_KEY_RIGHT) {
            Input_LevelPageRefresh(wk, 1);
        }
    }
    if (pos != wk->listpos) {
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        WorldTrade_CellActor_PositionChange(wk->cursorActor, sLevelCursorPosition[wk->listpos][0],
                                            sLevelCursorPosition[wk->listpos][1]);
        if (wk->listpos == INPUT_LIST_BACK) {
            CellActor_SetSequence(wk->cursorActor, 5);
        } else {
            CellActor_SetSequence(wk->cursorActor, 6);
        }
    }

    hit = Input_TouchPanelFunction(wk, INPUT_MODE_LEVEL);
    if (hit != (u32)TOUCH_RECT_NONE) {
        if (hit < 5) {
            WorldTrade_CellActor_PositionChange(wk->cursorActor, sLevelCursorPosition[hit][0],
                                                sLevelCursorPosition[hit][1]);
            if (hit == INPUT_LIST_BACK) {
                CellActor_SetSequence(wk->cursorActor, 5);
            } else {
                wk->listpos = hit;
                CellActor_SetSequence(wk->cursorActor, 6);
            }
        }
        hit = Input_LevelDecideFunction(wk, hit);
        if (hit == INPUT_NULL && GCTX_HIDIsUsingTouch() == FALSE) {
            CellActor_SetVisible(wk->cursorActor, FALSE);
        }
        GCTX_HIDSetUsingTouch(TRUE);
        return hit;
    }

    if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_A) {
        return Input_LevelDecideFunction(wk, wk->listpos);
    }
    if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_B) {
        WorldTrade_CellActor_PositionChange(wk->cursorActor, 192, 136);
        CellActor_SetSequence(wk->cursorActor, 5);
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        return INPUT_CANCEL;
    }
    return INPUT_NULL;
}

static u32 Input_NationHead1DecideFunction(WorldTradeInputWork *wk, int decide) {
    switch (decide) {
    case INPUT_HEAD_CANCEL:
        return INPUT_CANCEL;
    case INPUT_NATION_ANY:
        return INPUT_NATION_ANY;
    }
    return decide;
}

static u32 Input_NationHead1SelectMain(WorldTradeInputWork *wk, u8 *seeCheck) {
    int pos = wk->listpos;
    u32 hit;

    if (pos < 9) {
        wk->listposBackupX = pos;
    }
    if (GCTX_HIDGetPressedKeys() != 0 && GCTX_HIDIsUsingTouch() == TRUE) {
        CellActor_SetVisible(wk->cursorActor, TRUE);
        GCTX_HIDSetUsingTouch(FALSE);
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        return INPUT_NULL;
    }
    if (GCTX_HIDIsUsingTouch() == FALSE) {
        if (GCTX_HIDGetTypedKeys() & PAD_KEY_UP) {
            wk->listpos = sNationHead1KeyTable[wk->listpos][0];
        } else if (GCTX_HIDGetTypedKeys() & PAD_KEY_DOWN) {
            wk->listpos = sNationHead1KeyTable[wk->listpos][1];
        } else if (GCTX_HIDGetTypedKeys() & PAD_KEY_LEFT) {
            wk->listpos = sNationHead1KeyTable[wk->listpos][2];
        } else if (GCTX_HIDGetTypedKeys() & PAD_KEY_RIGHT) {
            wk->listpos = sNationHead1KeyTable[wk->listpos][3];
        }
    }
    if (pos >= 9 && wk->listpos < 9) {
        if (GCTX_HIDGetTypedKeys() & PAD_KEY_UP) {
            wk->listpos = wk->listposBackupX;
            while (wk->listpos + 3 < 9) {
                wk->listpos += 3;
            }
        } else if (GCTX_HIDGetTypedKeys() & PAD_KEY_DOWN) {
            wk->listpos = wk->listposBackupX;
            while (wk->listpos - 3 >= 0) {
                wk->listpos -= 3;
            }
        }
    }
    if (pos != wk->listpos) {
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        WorldTrade_CellActor_PositionChange(wk->cursorActor, (sNationHead1CursorPosition[wk->listpos][0] + 16) * 8,
                                            sNationHead1CursorPosition[wk->listpos][1] * 8);
        switch (wk->listpos) {
        case INPUT_HEAD_CANCEL:
            CellActor_SetSequence(wk->cursorActor, 5);
            break;
        case INPUT_NATION_ANY:
            CellActor_SetSequence(wk->cursorActor, 6);
            break;
        default:
            CellActor_SetSequence(wk->cursorActor, 18);
            break;
        }
    }

    hit = Input_TouchPanelFunction(wk, INPUT_MODE_NATION_HEAD1);
    if (hit != (u32)TOUCH_RECT_NONE) {
        WorldTrade_CellActor_PositionChange(wk->cursorActor, (sNationHead1CursorPosition[hit][0] + 16) * 8,
                                            sNationHead1CursorPosition[hit][1] * 8);
        switch (hit) {
        case INPUT_HEAD_CANCEL:
            CellActor_SetSequence(wk->cursorActor, 5);
            break;
        case INPUT_NATION_ANY:
            CellActor_SetSequence(wk->cursorActor, 6);
            break;
        default:
            CellActor_SetSequence(wk->cursorActor, 18);
            wk->listpos = hit;
            break;
        }
        hit = Input_NationHead1DecideFunction(wk, hit);
        if (hit == INPUT_CANCEL) {
            GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        } else if (hit == INPUT_NATION_ANY || seeCheck == NULL || seeCheck[hit] != 0) {
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        } else {
            hit = INPUT_NULL;
        }
        if (hit == INPUT_NULL && GCTX_HIDIsUsingTouch() == FALSE) {
            CellActor_SetVisible(wk->cursorActor, FALSE);
        }
        GCTX_HIDSetUsingTouch(TRUE);
        return hit;
    }

    if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_A) {
        hit = Input_NationHead1DecideFunction(wk, wk->listpos);
        if (hit == INPUT_CANCEL) {
            GFL_SoundSEPlay(SEQ_SE_CANCEL1);
            return hit;
        }
        if (hit == INPUT_NATION_ANY || seeCheck == NULL || seeCheck[hit] != 0) {
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            return hit;
        }
    } else if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_B) {
        WorldTrade_CellActor_PositionChange(wk->cursorActor, 192, 136);
        CellActor_SetSequence(wk->cursorActor, 5);
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        return INPUT_CANCEL;
    }
    return INPUT_NULL;
}

static u32 Input_NationDecideFunction(WorldTradeInputWork *wk, int decide) {
    switch (decide) {
    case INPUT_NATION_BACK:
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        return INPUT_CANCEL;
    case INPUT_NATION_PREVIOUS_PAGE:
        Input_NationPageRefresh(wk, -1);
        return INPUT_NULL;
    case INPUT_NATION_NEXT_PAGE:
        Input_NationPageRefresh(wk, 1);
        return INPUT_NULL;
    default: {
        int index = decide + wk->page * 5;

        if (index < wk->listMax) {
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            return wk->nameList[index].value;
        }
        return INPUT_NULL;
    }
    }
}

static void Input_NationPageRefresh(WorldTradeInputWork *wk, int move) {
    int max = Input_ListPageNumber(wk->listMax, 5) - 1;

    if (max == 0) {
        return;
    }
    if (move < 0) {
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        CellActor_SetAutoAnim(wk->arrowActor[1], TRUE);
        CellActor_SetSequence(wk->arrowActor[1], 39);
        if (wk->page != 0) {
            wk->page--;
        } else {
            wk->page = max;
        }
    } else {
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        CellActor_SetAutoAnim(wk->arrowActor[0], TRUE);
        CellActor_SetSequence(wk->arrowActor[0], 38);
        if (wk->page < max) {
            wk->page++;
        } else {
            wk->page = 0;
        }
    }
    Input_NationListPrint(wk, wk->page, wk->listMax);
    Input_PagePrint(wk->bgWindowFrm, wk->numberFont, wk->menuWin[5], wk->page, Input_ListPageNumber(wk->listMax, 5));
}

static u32 Input_NationSelectMain(WorldTradeInputWork *wk) {
    int pos = wk->listpos;
    u32 hit;

    if (GCTX_HIDGetPressedKeys() != 0 && GCTX_HIDIsUsingTouch() == TRUE) {
        CellActor_SetVisible(wk->cursorActor, TRUE);
        GCTX_HIDSetUsingTouch(FALSE);
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        return INPUT_NULL;
    }
    if (GCTX_HIDIsUsingTouch() == FALSE) {
        if (GCTX_HIDGetTypedKeys() & PAD_KEY_UP) {
            if (wk->listpos != 0) {
                wk->listpos--;
            } else {
                wk->listpos = INPUT_NATION_BACK;
            }
        } else if (GCTX_HIDGetTypedKeys() & PAD_KEY_DOWN) {
            if (wk->listpos != INPUT_NATION_BACK) {
                wk->listpos++;
            } else {
                wk->listpos = 0;
            }
        } else if (GCTX_HIDGetTypedKeys() & PAD_KEY_LEFT) {
            Input_NationPageRefresh(wk, -1);
        } else if (GCTX_HIDGetTypedKeys() & PAD_KEY_RIGHT) {
            Input_NationPageRefresh(wk, 1);
        }
    }
    if (pos != wk->listpos) {
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        WorldTrade_CellActor_PositionChange(wk->cursorActor, sNationCursorPosition[wk->listpos][0],
                                            sNationCursorPosition[wk->listpos][1]);
        if (wk->listpos == INPUT_NATION_BACK) {
            CellActor_SetSequence(wk->cursorActor, 5);
        } else {
            CellActor_SetSequence(wk->cursorActor, 7);
        }
    }

    hit = Input_TouchPanelFunction(wk, INPUT_MODE_NATION);
    if (hit != (u32)TOUCH_RECT_NONE) {
        if (hit < 6) {
            WorldTrade_CellActor_PositionChange(wk->cursorActor, sNationCursorPosition[hit][0],
                                                sNationCursorPosition[hit][1]);
            if (hit == INPUT_NATION_BACK) {
                CellActor_SetSequence(wk->cursorActor, 5);
            } else {
                wk->listpos = hit;
                CellActor_SetSequence(wk->cursorActor, 7);
            }
        }
        hit = Input_NationDecideFunction(wk, hit);
        if (hit == INPUT_NULL && GCTX_HIDIsUsingTouch() == FALSE) {
            CellActor_SetVisible(wk->cursorActor, FALSE);
        }
        GCTX_HIDSetUsingTouch(TRUE);
        return hit;
    }

    if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_A) {
        return Input_NationDecideFunction(wk, wk->listpos);
    }
    if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_B) {
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        WorldTrade_CellActor_PositionChange(wk->cursorActor, 192, 136);
        CellActor_SetSequence(wk->cursorActor, 5);
        return INPUT_CANCEL;
    }
    return INPUT_NULL;
}

static void Input_HeadWord1Init(WorldTradeInputWork *wk, int type, int x) {
    int i;
    StrBuf *str;
    u16 color;

    BGWindowFrame_LoadScreen(wk->bgWindowFrm, 0, ARCID_WORLDTRADE, type == INPUT_MODE_NATION_HEAD1 ? 0x1b : 0x1c, TRUE);
    BGWindowFrame_GetScreen(wk->bgWindowFrm, 0);
    Input_SelectBmpWindowAdd(wk, type);
    Input_TouchPrint(wk->bgWindowFrm, wk->messageManager, wk->menuWin[14], 0x4a, &wk->print);
    MI_CpuFill8(wk->seeCheck, 1, sizeof(wk->seeCheck));
    for (i = 0; i < 9; i++) {
        str = GFL_MessageDataLoadStringBufferNew(wk->messageManager, i + 0x74);
        if (type == INPUT_MODE_HEADWORD_1) {
            if (Input_PokemonSeeCountCategory(wk, i) == TRUE) {
                color = INPUT_COLOR_NORMAL;
                wk->seeCheck[i] = 1;
            } else {
                color = INPUT_COLOR_GRAY;
                wk->seeCheck[i] = 0;
            }
        } else {
            if (Input_NationCountCategory(wk, i) == TRUE) {
                color = INPUT_COLOR_NORMAL;
                wk->seeCheck[i] = 1;
            } else {
                color = INPUT_COLOR_GRAY;
                wk->seeCheck[i] = 0;
            }
        }
        Input_SysPrint(wk->bgWindowFrm, wk->menuWin[i], str, 2, color, &wk->print);
        GFL_StringBufFree(str);
    }
    if (type == INPUT_MODE_NATION_HEAD1) {
        str = GFL_MessageDataLoadStringBufferNew(wk->messageManager, 0xbc);
        Input_SysPrint(wk->bgWindowFrm, wk->menuWin[15], str, 2, INPUT_COLOR_NORMAL, &wk->print);
        GFL_StringBufFree(str);
    }
    BGWindowFrame_Put(wk->bgWindowFrm, 0, x, 0);
    BGWindowFrame_Show(wk->bgWindowFrm, 0);
}

static void Input_SexSelectInit(WorldTradeInputWork *wk) {
    int i;
    StrBuf *str;

    BGWindowFrame_LoadScreen(wk->bgWindowFrm, 0, ARCID_WORLDTRADE, 0x19, TRUE);
    BGWindowFrame_GetScreen(wk->bgWindowFrm, 0);
    Input_SelectBmpWindowAdd(wk, INPUT_MODE_SEX);
    for (i = 0; i < 3; i++) {
        str = GFL_MessageDataLoadStringBufferNew(wk->messageManager, i + 0x82);
        Input_SysPrint(wk->bgWindowFrm, wk->menuWin[i], str, 2, INPUT_COLOR_NORMAL, &wk->print);
        GFL_StringBufFree(str);
    }
    Input_TouchPrint(wk->bgWindowFrm, wk->messageManager, wk->menuWin[14], 0x4a, &wk->print);
    BGWindowFrame_Put(wk->bgWindowFrm, 0, 32, 0);
    BGWindowFrame_Show(wk->bgWindowFrm, 0);
    BGWindowFrame_StartMove(wk->bgWindowFrm, 0, -4, 0, 4);
}

static void Input_LevelSelectInit(WorldTradeInputWork *wk) {
    BGWindowFrame_LoadScreen(wk->bgWindowFrm, 0, ARCID_WORLDTRADE, 0x1d, TRUE);
    BGWindowFrame_GetScreen(wk->bgWindowFrm, 0);
    Input_SelectBmpWindowAdd(wk, INPUT_MODE_LEVEL);
    if (wk->situation == INPUT_SITUATION_SEARCH) {
        wk->listMax = WorldTrade_LevelListAdd(&wk->nameList, wk->messageManager, LEVEL_PRINT_TABLE_SEARCH);
    } else if (wk->situation == INPUT_SITUATION_DEPOSIT) {
        wk->listMax = WorldTrade_LevelListAdd(&wk->nameList, wk->messageManager, LEVEL_PRINT_TABLE_DEPOSIT);
    }
    Input_PokemonNameListPrint(wk, 0, wk->listMax);
    wk->page = 0;
    Input_PagePrint(wk->bgWindowFrm, wk->numberFont, wk->menuWin[4], wk->page, Input_ListPageNumber(wk->listMax, 4));
    Input_TouchPrint(wk->bgWindowFrm, wk->messageManager, wk->menuWin[14], 0x4a, &wk->print);
    BGWindowFrame_Put(wk->bgWindowFrm, 0, 32, 0);
    CellActor_SetSequence(wk->cursorActor, 6);
    wk->listposBackupX = 0;
    wk->listpos = 0;
    WorldTrade_CellActor_PositionChange(wk->cursorActor, sNameCursorPosition[wk->listpos][0],
                                        sNameCursorPosition[wk->listpos][1]);
    BGWindowFrame_Show(wk->bgWindowFrm, 0);
    BGWindowFrame_StartMove(wk->bgWindowFrm, 0, -4, 0, 4);
    wk->seq = WI_SEQUENCE_LEVEL_MAIN;
}

static void Input_SysPrint(BGWinFrame *frm, BmpWin *win, StrBuf *str, int x, u16 color, WorldTradePrint *print) {
    WorldTrade_PrintColor(win, 0, str, x, 0, 0, color, print);
    BmpWindow_FlushChar(win);
    BGWindowFrame_WriteBmpWindow(frm, 0, win);
}

static u32 Input_SequenceNone(WorldTradeInputWork *wk) {
    return INPUT_NULL;
}

static u32 Input_SequenceWindowIn(WorldTradeInputWork *wk) {
    if (BGWindowFrame_IsMoving(wk->bgWindowFrm, 0) == FALSE) {
        if (GCTX_HIDIsUsingTouch() == TRUE) {
            CellActor_SetVisible(wk->cursorActor, FALSE);
        } else {
            CellActor_SetVisible(wk->cursorActor, TRUE);
        }
        if (wk->type == INPUT_MODE_LEVEL) {
            CellActor_SetAutoAnim(wk->arrowActor[0], FALSE);
            CellActor_SetAutoAnim(wk->arrowActor[1], FALSE);
            CellActor_SetSequence(wk->arrowActor[0], 38);
            CellActor_SetSequence(wk->arrowActor[1], 39);
            WorldTrade_CellActor_PositionChange(wk->arrowActor[0], 228, 120);
            WorldTrade_CellActor_PositionChange(wk->arrowActor[1], 154, 120);
            CellActor_SetVisible(wk->arrowActor[0], TRUE);
            CellActor_SetVisible(wk->arrowActor[1], TRUE);
        }
        wk->seq = wk->next;
    }
    return INPUT_NULL;
}

static u32 Input_SequenceWindowWait(WorldTradeInputWork *wk) {
    if (BGWindowFrame_IsMoving(wk->bgWindowFrm, 0) == FALSE) {
        wk->seq = wk->next;
    }
    return INPUT_NULL;
}

static u32 Input_SequenceWindowOut(WorldTradeInputWork *wk) {
    if (CellActor_IsAnimActive(wk->cursorActor)) {
        return INPUT_NULL;
    }
    CellActor_SetVisible(wk->cursorActor, FALSE);
    CellActor_SetVisible(wk->arrowActor[0], FALSE);
    CellActor_SetVisible(wk->arrowActor[1], FALSE);
    if (wk->type == INPUT_MODE_NATION && wk->next == WI_SEQUENCE_NATION_CANCEL_EXIT) {
        BGWindowFrame_StartMove(wk->bgWindowFrm, 0, 6, 0, 6);
    } else {
        BGWindowFrame_StartMove(wk->bgWindowFrm, 0, 4, 0, 4);
    }
    wk->seq = WI_SEQUENCE_WINOFF;
    return INPUT_NULL;
}

static u32 Input_SequenceWindowOff(WorldTradeInputWork *wk) {
    if (BGWindowFrame_IsMoving(wk->bgWindowFrm, 0) == FALSE) {
        BGWindowFrame_Hide(wk->bgWindowFrm, 0);
        wk->seq = wk->next;
    }
    return INPUT_NULL;
}

static u32 Input_SequenceWindowOutAll(WorldTradeInputWork *wk) {
    if (CellActor_IsAnimActive(wk->cursorActor)) {
        return INPUT_NULL;
    }
    CellActor_SetVisible(wk->cursorActor, FALSE);
    CellActor_SetVisible(wk->arrowActor[0], FALSE);
    CellActor_SetVisible(wk->arrowActor[1], FALSE);
    BGWindowFrame_StartMove(wk->bgWindowFrm, 0, 4, 0, 4);
    wk->seq = WI_SEQUENCE_WINWAIT;
    return INPUT_NULL;
}

static u32 Input_SequenceHead1Init(WorldTradeInputWork *wk) {
    Input_HeadWord1Init(wk, INPUT_MODE_HEADWORD_1, 32);
    CellActor_SetSequence(wk->cursorActor, 18);
    WorldTrade_CellActor_PositionChange(wk->cursorActor, 144, 40);
    BGWindowFrame_StartMove(wk->bgWindowFrm, 0, -4, 0, 4);
    wk->seq = WI_SEQUENCE_WININ;
    wk->next = WI_SEQUENCE_HEAD1_MAIN;
    wk->head1 = -1;
    return INPUT_NULL;
}

static u32 Input_SequenceHead1Main(WorldTradeInputWork *wk) {
    u32 ret = Input_WordHeadSelectMain(wk, wk->seeCheck);

    if (ret != INPUT_CANCEL) {
        if (ret <= 8) {
            CellActor_SetVisible(wk->cursorActor, TRUE);
            CellActor_SetSequence(wk->cursorActor, 19);
            wk->seq = WI_SEQUENCE_HEAD1_EXIT;
            wk->head1 = ret;
        }
    } else {
        CellActor_SetVisible(wk->cursorActor, TRUE);
        CellActor_SetSequence(wk->cursorActor, CellActor_GetSequence(wk->cursorActor) + 9);
        wk->seq = WI_SEQUENCE_WINOUT;
        wk->next = WI_SEQUENCE_HEAD1_EXIT;
        wk->head1 = -1;
    }
    return INPUT_NULL;
}

static u32 Input_SequenceHead1Exit(WorldTradeInputWork *wk) {
    if (CellActor_IsAnimActive(wk->cursorActor)) {
        return INPUT_NULL;
    }
    Input_SelectBmpWindowDel(wk, INPUT_MODE_HEADWORD_1);
    CellActor_SetVisible(wk->cursorActor, FALSE);
    if (wk->head1 >= 0) {
        if (sHeadwordRange[wk->head1].count != 1) {
            wk->seq = WI_SEQUENCE_HEAD2_INIT;
        } else {
            wk->head2 = 0;
            wk->seq = WI_SEQUENCE_POKENAME_INIT;
        }
    } else {
        return INPUT_CANCEL;
    }
    return INPUT_NULL;
}

static u32 Input_SequenceHead1Return(WorldTradeInputWork *wk) {
    int i;
    StrBuf *str;
    u16 color;

    BGWindowFrame_LoadScreen(wk->bgWindowFrm, 0, ARCID_WORLDTRADE, 0x1c, TRUE);
    BGWindowFrame_GetScreen(wk->bgWindowFrm, 0);
    Input_SelectBmpWindowAdd(wk, INPUT_MODE_HEADWORD_1);
    Input_TouchPrint(wk->bgWindowFrm, wk->messageManager, wk->menuWin[14], 0x4a, &wk->print);
    MI_CpuFill8(wk->seeCheck, 1, sizeof(wk->seeCheck));
    for (i = 0; i < 9; i++) {
        str = GFL_MessageDataLoadStringBufferNew(wk->messageManager, i + 0x74);
        if (Input_PokemonSeeCountCategory(wk, i) == TRUE) {
            color = INPUT_COLOR_NORMAL;
            wk->seeCheck[i] = 1;
        } else {
            color = INPUT_COLOR_GRAY;
            wk->seeCheck[i] = 0;
        }
        Input_SysPrint(wk->bgWindowFrm, wk->menuWin[i], str, 2, color, &wk->print);
        GFL_StringBufFree(str);
    }
    BGWindowFrame_Put(wk->bgWindowFrm, 0, 16, 0);
    BGWindowFrame_Show(wk->bgWindowFrm, 0);
    CellActor_SetSequence(wk->cursorActor, 18);
    WorldTrade_CellActor_PositionChange(wk->cursorActor, (sHead1CursorPosition[wk->head1][0] + 16) * 8,
                                        sHead1CursorPosition[wk->head1][1] * 8);
    wk->listpos = wk->head1;
    CellActor_SetVisible(wk->cursorActor, TRUE);
    wk->seq = WI_SEQUENCE_HEAD1_MAIN;
    if (GCTX_HIDIsUsingTouch() == TRUE) {
        CellActor_SetVisible(wk->cursorActor, FALSE);
    } else {
        CellActor_SetVisible(wk->cursorActor, TRUE);
    }
    return INPUT_NULL;
}

static u32 Input_SequenceHead2Init(WorldTradeInputWork *wk) {
    int i;
    u16 color;

    BGWindowFrame_LoadScreen(wk->bgWindowFrm, 0, ARCID_WORLDTRADE, 0x1a, TRUE);
    BGWindowFrame_GetScreen(wk->bgWindowFrm, 0);
    Input_SelectBmpWindowAdd(wk, INPUT_MODE_HEADWORD_2);
    MI_CpuFill8(wk->seeCheck, 1, sizeof(wk->seeCheck));
    Input_SystemPrint(wk->bgWindowFrm, wk->messageManager, wk->menuWin[0], wk->head1 + 0x74, 2, INPUT_COLOR_NORMAL,
                      &wk->print);
    for (i = 1; i <= sHeadwordRange[wk->head1].count; i++) {
        if (Input_PokemonSeeCountInitial(wk, sHeadOffset[wk->head1] + i - 1) > 0) {
            color = INPUT_COLOR_NORMAL;
            wk->seeCheck[sHeadOffset[wk->head1] + i - 1] = 1;
        } else {
            color = INPUT_COLOR_GRAY;
            wk->seeCheck[sHeadOffset[wk->head1] + i - 1] = 0;
        }
        Input_SystemPrint(wk->bgWindowFrm, wk->messageManager, wk->menuWin[i],
                          sHeadwordMessage[sHeadwordRange[wk->head1].start + i - 1], 5, color, &wk->print);
    }
    Input_TouchPrint(wk->bgWindowFrm, wk->messageManager, wk->menuWin[14], 0x4a, &wk->print);
    BGWindowFrame_Put(wk->bgWindowFrm, 0, 16, 0);
    CellActor_SetSequence(wk->cursorActor, 4);
    if (wk->head2 < 0) {
        wk->listpos = 0;
    } else {
        wk->listpos = wk->head2;
    }
    WorldTrade_CellActor_PositionChange(wk->cursorActor, (sHead1CursorPosition[wk->listpos][0] + 16) * 8,
                                        sHead1CursorPosition[wk->listpos][1] * 8);
    if (GCTX_HIDIsUsingTouch() == TRUE) {
        CellActor_SetVisible(wk->cursorActor, FALSE);
    } else {
        CellActor_SetVisible(wk->cursorActor, TRUE);
    }
    wk->seq = WI_SEQUENCE_HEAD2_MAIN;
    return INPUT_NULL;
}

static u32 Input_SequenceHead2Main(WorldTradeInputWork *wk) {
    u32 ret = Input_WordHead2SelectMain(wk, wk->seeCheck);

    switch (ret) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
        CellActor_SetVisible(wk->cursorActor, TRUE);
        CellActor_SetSequence(wk->cursorActor, CellActor_GetSequence(wk->cursorActor) + 9);
        wk->seq = WI_SEQUENCE_HEAD2_EXIT;
        wk->head2 = ret;
        break;
    case INPUT_CANCEL:
        CellActor_SetVisible(wk->cursorActor, TRUE);
        CellActor_SetSequence(wk->cursorActor, CellActor_GetSequence(wk->cursorActor) + 9);
        wk->seq = WI_SEQUENCE_HEAD2_EXIT;
        wk->head2 = -1;
        break;
    }
    return INPUT_NULL;
}

static u32 Input_SequenceHead2Exit(WorldTradeInputWork *wk) {
    if (CellActor_IsAnimActive(wk->cursorActor)) {
        return INPUT_NULL;
    }
    CellActor_SetVisible(wk->cursorActor, FALSE);
    Input_SelectBmpWindowDel(wk, INPUT_MODE_HEADWORD_2);
    if (wk->head2 >= 0) {
        wk->seq = WI_SEQUENCE_POKENAME_INIT;
    } else {
        wk->seq = WI_SEQUENCE_HEAD1_RETURN;
    }
    return INPUT_NULL;
}

static u32 Input_SequenceHead2Return(WorldTradeInputWork *wk) {
    if (GCTX_HIDIsUsingTouch() == TRUE) {
        CellActor_SetVisible(wk->cursorActor, FALSE);
    } else {
        CellActor_SetVisible(wk->cursorActor, TRUE);
    }
    wk->seq = WI_SEQUENCE_HEAD2_INIT;
    return INPUT_NULL;
}

static int Input_PokemonNameCountSeen(u8 *sinnoh, PokeDexSave *dex, int num, u16 *sortList, int start, int end) {
    int i;
    int count = 0;

    for (i = start; i < end; i++) {
        if (PokemonDex_IsSeen(dex, sortList[i])) {
            count++;
        }
    }
    return count;
}

static int Input_PokemonNameListMake(ListMenuOption **menulist, MsgData *monsNameManager, MsgData *messageManager,
                                     u8 *sinnoh, int head, PokeDexSave *dex) {
    int i;
    int num;
    int start;
    int end;
    int count;
    u16 *sortList = WorldTrade_PokedexSortDataGet(HEAPID_WORLDTRADE, 0, &num);

    WorldTrade_HeadwordRangeGet(head, &start, &end);
    num = end - start;
    count = Input_PokemonNameCountSeen(sinnoh, dex, num, sortList, start, end);
    *menulist = ListMenuCore_CreateOptionList(count + 1, HEAPID_WORLDTRADE);
    for (i = start; i < end; i++) {
        if (PokemonDex_IsSeen(dex, sortList[i])) {
            ListMenuCore_AppendMessageOption(*menulist, monsNameManager, sortList[i], sortList[i], HEAPID_WORLDTRADE);
        }
    }
    GFL_HeapFree(sortList);
    return count;
}

static void Input_PokemonNameListPrint(WorldTradeInputWork *wk, int page, int max) {
    int i;

    for (i = 0; i < 4; i++) {
        GFL_BitmapFill(BmpWindow_GetBitmap(wk->menuWin[i]), 10);
        if (i + page * 4 < max) {
            Input_SysPrint(wk->bgWindowFrm, wk->menuWin[i], wk->nameList[i + page * 4].text, 0, INPUT_COLOR_NORMAL,
                           &wk->print);
        } else {
            BmpWindow_FlushChar(wk->menuWin[i]);
            BGWindowFrame_WriteBmpWindow(wk->bgWindowFrm, 0, wk->menuWin[i]);
        }
    }
}

static void Input_NationListPrint(WorldTradeInputWork *wk, int page, int max) {
    int i;

    for (i = 0; i < 5; i++) {
        GFL_BitmapFill(BmpWindow_GetBitmap(wk->menuWin[i]), 10);
        if (i + page * 5 < max) {
            Input_SysPrint(wk->bgWindowFrm, wk->menuWin[i], wk->nameList[i + page * 5].text, 0, INPUT_COLOR_NORMAL,
                           &wk->print);
        } else {
            BmpWindow_FlushChar(wk->menuWin[i]);
            BGWindowFrame_WriteBmpWindow(wk->bgWindowFrm, 0, wk->menuWin[i]);
        }
    }
}

static u32 Input_SequencePokemonNameInit(WorldTradeInputWork *wk) {
    u8 pageMax;

    BGWindowFrame_LoadScreen(wk->bgWindowFrm, 0, ARCID_WORLDTRADE, 0x1d, TRUE);
    BGWindowFrame_GetScreen(wk->bgWindowFrm, 0);
    Input_SelectBmpWindowAdd(wk, INPUT_MODE_POKEMON_NAME);
    wk->listMax = Input_PokemonNameListMake(&wk->nameList, wk->monsNameManager, wk->messageManager, wk->sinnohTable,
                                            wk->head2 + sHeadOffset[wk->head1], wk->dex);
    wk->page = 0;
    Input_PokemonNameListPrint(wk, 0, wk->listMax);
    pageMax = Input_ListPageNumber(wk->listMax, 4);
    Input_PagePrint(wk->bgWindowFrm, wk->numberFont, wk->menuWin[4], wk->page, pageMax);
    Input_TouchPrint(wk->bgWindowFrm, wk->messageManager, wk->menuWin[14], 0x4a, &wk->print);
    BGWindowFrame_Put(wk->bgWindowFrm, 0, 16, 0);
    CellActor_SetSequence(wk->cursorActor, 6);
    wk->listpos = 0;
    WorldTrade_CellActor_PositionChange(wk->cursorActor, sNameCursorPosition[wk->listpos][0],
                                        sNameCursorPosition[wk->listpos][1]);
    WorldTrade_CellActor_PositionChange(wk->arrowActor[0], 228, 120);
    WorldTrade_CellActor_PositionChange(wk->arrowActor[1], 154, 120);
    if (GCTX_HIDIsUsingTouch() == TRUE) {
        CellActor_SetVisible(wk->cursorActor, FALSE);
    } else {
        CellActor_SetVisible(wk->cursorActor, TRUE);
    }
    if (pageMax == 1) {
        CellActor_SetSequence(wk->arrowActor[0], 61);
        CellActor_SetSequence(wk->arrowActor[1], 62);
    } else {
        CellActor_SetSequence(wk->arrowActor[0], 38);
        CellActor_SetSequence(wk->arrowActor[1], 39);
    }
    CellActor_SetAutoAnim(wk->arrowActor[0], FALSE);
    CellActor_SetAutoAnim(wk->arrowActor[1], FALSE);
    CellActor_SetVisible(wk->arrowActor[0], TRUE);
    CellActor_SetVisible(wk->arrowActor[1], TRUE);
    wk->seq = WI_SEQUENCE_POKENAME_MAIN;
    return INPUT_NULL;
}

static u32 Input_SequencePokemonNameMain(WorldTradeInputWork *wk) {
    u32 ret = Input_PokemonNameSelectMain(wk);

    switch (ret) {
    case INPUT_CANCEL:
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        CellActor_SetVisible(wk->cursorActor, TRUE);
        CellActor_SetSequence(wk->cursorActor, CellActor_GetSequence(wk->cursorActor) + 9);
        wk->seq = WI_SEQUENCE_POKENAME_CANCEL_EXIT;
        wk->poke = -1;
        break;
    case INPUT_NULL:
        break;
    default:
        CellActor_SetVisible(wk->cursorActor, TRUE);
        CellActor_SetSequence(wk->cursorActor, CellActor_GetSequence(wk->cursorActor) + 9);
        wk->seq = WI_SEQUENCE_WINOUT;
        wk->next = WI_SEQUENCE_POKENAME_EXIT;
        wk->poke = ret;
        break;
    }
    return INPUT_NULL;
}

static u32 Input_SequencePokemonNameCancelExit(WorldTradeInputWork *wk) {
    if (CellActor_IsAnimActive(wk->cursorActor)) {
        return INPUT_NULL;
    }
    CellActor_SetVisible(wk->cursorActor, FALSE);
    CellActor_SetVisible(wk->arrowActor[0], FALSE);
    CellActor_SetVisible(wk->arrowActor[1], FALSE);
    Input_SelectBmpWindowDel(wk, INPUT_MODE_POKEMON_NAME);
    ListMenuCore_FreeOptionList(wk->nameList);
    if (sHeadwordRange[wk->head1].count != 1) {
        wk->seq = WI_SEQUENCE_HEAD2_RETURN;
    } else {
        wk->seq = WI_SEQUENCE_HEAD1_RETURN;
    }
    return INPUT_NULL;
}

static u32 Input_SequencePokemonNameExit(WorldTradeInputWork *wk) {
    if (CellActor_IsAnimActive(wk->cursorActor)) {
        return INPUT_NULL;
    }
    CellActor_SetVisible(wk->cursorActor, FALSE);
    Input_SelectBmpWindowDel(wk, INPUT_MODE_POKEMON_NAME);
    ListMenuCore_FreeOptionList(wk->nameList);
    return wk->poke;
}

static u32 Input_SequenceNationHead1Init(WorldTradeInputWork *wk) {
    Input_HeadWord1Init(wk, INPUT_MODE_NATION_HEAD1, 32);
    CellActor_SetSequence(wk->cursorActor, 18);
    BGWindowFrame_StartMove(wk->bgWindowFrm, 0, -4, 0, 4);
    wk->seq = WI_SEQUENCE_WININ;
    wk->next = WI_SEQUENCE_NATION_HEAD1_MAIN;
    wk->listpos = INPUT_NATION_ANY;
    wk->head1 = -1;
    WorldTrade_CellActor_PositionChange(wk->cursorActor, (sNationHead1CursorPosition[wk->listpos][0] + 16) * 8,
                                        sNationHead1CursorPosition[wk->listpos][1] * 8);
    CellActor_SetSequence(wk->cursorActor, 6);
    return INPUT_NULL;
}

static u32 Input_SequenceNationHead1Main(WorldTradeInputWork *wk) {
    u32 ret = Input_NationHead1SelectMain(wk, wk->seeCheck);

    switch (ret) {
    case INPUT_CANCEL:
        CellActor_SetVisible(wk->cursorActor, TRUE);
        CellActor_SetSequence(wk->cursorActor, CellActor_GetSequence(wk->cursorActor) + 9);
        wk->seq = WI_SEQUENCE_WINOUT;
        wk->next = WI_SEQUENCE_NATION_HEAD1_EXIT;
        wk->head1 = -1;
        break;
    case INPUT_NATION_ANY:
        CellActor_SetVisible(wk->cursorActor, TRUE);
        CellActor_SetSequence(wk->cursorActor, CellActor_GetSequence(wk->cursorActor) + 9);
        wk->seq = WI_SEQUENCE_WINOUT;
        wk->next = WI_SEQUENCE_NATION_HEAD1_EXIT;
        wk->head1 = -2;
        break;
    case INPUT_NULL:
        break;
    default:
        CellActor_SetVisible(wk->cursorActor, TRUE);
        CellActor_SetSequence(wk->cursorActor, 19);
        wk->head1 = ret;
        wk->seq = WI_SEQUENCE_NATION_HEAD1_EXIT;
        break;
    }
    return INPUT_NULL;
}

static u32 Input_SequenceNationHead1Exit(WorldTradeInputWork *wk) {
    if (CellActor_IsAnimActive(wk->cursorActor)) {
        return INPUT_NULL;
    }
    CellActor_SetVisible(wk->cursorActor, FALSE);
    Input_SelectBmpWindowDel(wk, INPUT_MODE_NATION_HEAD1);
    if (wk->head1 < 0) {
        if (wk->head1 == -1) {
            return INPUT_CANCEL;
        }
        // Any country
        if (wk->head1 == -2) {
            return 0;
        }
    } else if (sHeadwordRange[wk->head1].count != 1) {
        wk->seq = WI_SEQUENCE_NATION_HEAD2_INIT;
    } else {
        // Only one initial: straight to the countries
        wk->head2 = 0;
        BGWindowFrame_StartMove(wk->bgWindowFrm, 0, -4, 0, 3);
        if (wk->searchCursorActor != NULL) {
            CellActor_SetVisible(wk->searchCursorActor, FALSE);
        }
        CellActor_SetSequence(wk->cursorActor, 7);
        wk->seq = WI_SEQUENCE_WINWAIT;
        BGWindowFrame_LoadScreen(wk->bgWindowFrm, 0, ARCID_WORLDTRADE, 0x18, TRUE);
        wk->next = WI_SEQUENCE_NATION_INIT;
    }
    return INPUT_NULL;
}

static u32 Input_SequenceNationHead1Return(WorldTradeInputWork *wk) {
    Input_HeadWord1Init(wk, INPUT_MODE_NATION_HEAD1, 16);
    CellActor_SetSequence(wk->cursorActor, 18);
    CellActor_SetVisible(wk->cursorActor, TRUE);
    wk->listpos = wk->head1;
    WorldTrade_CellActor_PositionChange(wk->cursorActor, (sNationHead1CursorPosition[wk->listpos][0] + 16) * 8,
                                        sNationHead1CursorPosition[wk->listpos][1] * 8);
    if (GCTX_HIDIsUsingTouch() == TRUE) {
        CellActor_SetVisible(wk->cursorActor, FALSE);
    } else {
        CellActor_SetVisible(wk->cursorActor, TRUE);
    }
    wk->seq = WI_SEQUENCE_NATION_HEAD1_MAIN;
    return INPUT_NULL;
}

static u32 Input_SequenceNationHead2Init(WorldTradeInputWork *wk) {
    int i;
    u16 color;

    BGWindowFrame_LoadScreen(wk->bgWindowFrm, 0, ARCID_WORLDTRADE, 0x1a, TRUE);
    BGWindowFrame_GetScreen(wk->bgWindowFrm, 0);
    Input_SelectBmpWindowAdd(wk, INPUT_MODE_HEADWORD_2);
    MI_CpuFill8(wk->seeCheck, 1, sizeof(wk->seeCheck));
    Input_SystemPrint(wk->bgWindowFrm, wk->messageManager, wk->menuWin[0], wk->head1 + 0x74, 2, INPUT_COLOR_NORMAL,
                      &wk->print);
    for (i = 1; i < 4; i++) {
        if (Input_NationCountInitial(wk, sHeadOffset[wk->head1] + i - 1) > 0) {
            color = INPUT_COLOR_NORMAL;
            wk->seeCheck[sHeadOffset[wk->head1] + i - 1] = 1;
        } else {
            color = INPUT_COLOR_GRAY;
            wk->seeCheck[sHeadOffset[wk->head1] + i - 1] = 0;
        }
        Input_SystemPrint(wk->bgWindowFrm, wk->messageManager, wk->menuWin[i],
                          sHeadwordMessage[sHeadwordRange[wk->head1].start + i - 1], 5, color, &wk->print);
    }
    Input_TouchPrint(wk->bgWindowFrm, wk->messageManager, wk->menuWin[14], 0x4a, &wk->print);
    BGWindowFrame_Put(wk->bgWindowFrm, 0, 16, 0);
    CellActor_SetSequence(wk->cursorActor, 4);
    if (wk->head2 < 0) {
        wk->listpos = 0;
    } else {
        wk->listpos = wk->head2;
    }
    WorldTrade_CellActor_PositionChange(wk->cursorActor, (sHead1CursorPosition[wk->listpos][0] + 16) * 8,
                                        sHead1CursorPosition[wk->listpos][1] * 8);
    if (GCTX_HIDIsUsingTouch() == TRUE) {
        CellActor_SetVisible(wk->cursorActor, FALSE);
    } else {
        CellActor_SetVisible(wk->cursorActor, TRUE);
    }
    if (wk->searchCursorActor != NULL) {
        CellActor_SetVisible(wk->searchCursorActor, TRUE);
    }
    wk->seq = WI_SEQUENCE_NATION_HEAD2_MAIN;
    return INPUT_NULL;
}

static u32 Input_SequenceNationHead2Main(WorldTradeInputWork *wk) {
    u32 ret = Input_WordHead2SelectMain(wk, wk->seeCheck);

    switch (ret) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
        CellActor_SetVisible(wk->cursorActor, TRUE);
        CellActor_SetSequence(wk->cursorActor, CellActor_GetSequence(wk->cursorActor) + 9);
        wk->seq = WI_SEQUENCE_NATION_HEAD2_EXIT;
        wk->head2 = ret;
        break;
    case INPUT_CANCEL:
        CellActor_SetVisible(wk->cursorActor, TRUE);
        CellActor_SetSequence(wk->cursorActor, CellActor_GetSequence(wk->cursorActor) + 9);
        wk->seq = WI_SEQUENCE_NATION_HEAD2_EXIT;
        wk->head2 = -1;
        break;
    }
    return INPUT_NULL;
}

static u32 Input_SequenceNationHead2Exit(WorldTradeInputWork *wk) {
    if (CellActor_IsAnimActive(wk->cursorActor)) {
        return INPUT_NULL;
    }
    CellActor_SetVisible(wk->cursorActor, FALSE);
    Input_SelectBmpWindowDel(wk, INPUT_MODE_HEADWORD_2);
    if (wk->head2 < 0) {
        wk->seq = WI_SEQUENCE_NATION_HEAD1_RETURN;
    } else {
        BGWindowFrame_StartMove(wk->bgWindowFrm, 0, -4, 0, 3);
        if (wk->searchCursorActor != NULL) {
            CellActor_SetVisible(wk->searchCursorActor, FALSE);
        }
        CellActor_SetSequence(wk->cursorActor, 7);
        wk->seq = WI_SEQUENCE_WINWAIT;
        BGWindowFrame_LoadScreen(wk->bgWindowFrm, 0, ARCID_WORLDTRADE, 0x18, TRUE);
        wk->next = WI_SEQUENCE_NATION_INIT;
    }
    return INPUT_NULL;
}

static u32 Input_SequenceNationHead2Return(WorldTradeInputWork *wk) {
    wk->seq = WI_SEQUENCE_NATION_HEAD2_INIT;
    wk->listpos = wk->head2;
    if (GCTX_HIDIsUsingTouch() == TRUE) {
        CellActor_SetVisible(wk->cursorActor, FALSE);
    } else {
        CellActor_SetVisible(wk->cursorActor, TRUE);
    }
    return INPUT_NULL;
}

static u32 Input_SequenceNationInit(WorldTradeInputWork *wk) {
    u8 pageMax;

    BGWindowFrame_LoadScreen(wk->bgWindowFrm, 0, ARCID_WORLDTRADE, 0x18, TRUE);
    Input_SelectBmpWindowAdd(wk, INPUT_MODE_NATION);
    wk->listMax =
        WorldTrade_NationSortListMake(&wk->nameList, wk->countryNameManager, wk->head2 + sHeadOffset[wk->head1]);
    Input_NationListPrint(wk, 0, wk->listMax);
    wk->page = 0;
    pageMax = Input_ListPageNumber(wk->listMax, 5);
    Input_PagePrint(wk->bgWindowFrm, wk->numberFont, wk->menuWin[5], wk->page, pageMax);
    Input_TouchPrint(wk->bgWindowFrm, wk->messageManager, wk->menuWin[14], 0x4a, &wk->print);
    BGWindowFrame_Put(wk->bgWindowFrm, 0, 1, 0);
    wk->listpos = 0;
    WorldTrade_CellActor_PositionChange(wk->cursorActor, sNationCursorPosition[wk->listpos][0],
                                        sNationCursorPosition[wk->listpos][1]);
    WorldTrade_CellActor_PositionChange(wk->arrowActor[0], 176, 136);
    WorldTrade_CellActor_PositionChange(wk->arrowActor[1], 88, 136);
    if (GCTX_HIDIsUsingTouch() == TRUE) {
        CellActor_SetVisible(wk->cursorActor, FALSE);
    } else {
        CellActor_SetVisible(wk->cursorActor, TRUE);
    }
    if (pageMax == 1) {
        CellActor_SetSequence(wk->arrowActor[0], 61);
        CellActor_SetSequence(wk->arrowActor[1], 62);
    } else {
        CellActor_SetSequence(wk->arrowActor[0], 38);
        CellActor_SetSequence(wk->arrowActor[1], 39);
    }
    CellActor_SetAutoAnim(wk->arrowActor[0], FALSE);
    CellActor_SetAutoAnim(wk->arrowActor[1], FALSE);
    CellActor_SetVisible(wk->arrowActor[0], TRUE);
    CellActor_SetVisible(wk->arrowActor[1], TRUE);
    wk->seq = WI_SEQUENCE_NATION_MAIN;
    return INPUT_NULL;
}

static u32 Input_SequenceNationMain(WorldTradeInputWork *wk) {
    u32 ret = Input_NationSelectMain(wk);

    switch (ret) {
    case INPUT_CANCEL:
        CellActor_SetVisible(wk->cursorActor, TRUE);
        CellActor_SetSequence(wk->cursorActor, CellActor_GetSequence(wk->cursorActor) + 9);
        BGWindowFrame_LoadScreen(wk->bgWindowFrm, 0, ARCID_WORLDTRADE, 0x18, TRUE);
        wk->seq = WI_SEQUENCE_WINOUT_ALL;
        wk->next = WI_SEQUENCE_NATION_CANCEL_EXIT;
        break;
    case INPUT_NULL:
        break;
    default:
        CellActor_SetVisible(wk->cursorActor, TRUE);
        CellActor_SetSequence(wk->cursorActor, CellActor_GetSequence(wk->cursorActor) + 9);
        wk->seq = WI_SEQUENCE_WINOUT;
        wk->next = WI_SEQUENCE_NATION_EXIT;
        wk->nation = ret;
        break;
    }
    return INPUT_NULL;
}

static u32 Input_SequenceNationCancelExit(WorldTradeInputWork *wk) {
    if (CellActor_IsAnimActive(wk->cursorActor)) {
        return INPUT_NULL;
    }
    CellActor_SetVisible(wk->cursorActor, FALSE);
    CellActor_SetVisible(wk->arrowActor[0], FALSE);
    CellActor_SetVisible(wk->arrowActor[1], FALSE);
    Input_SelectBmpWindowDel(wk, INPUT_MODE_NATION);
    ListMenuCore_FreeOptionList(wk->nameList);
    if (sHeadwordRange[wk->head1].count != 1) {
        wk->seq = WI_SEQUENCE_NATION_HEAD2_RETURN;
    } else {
        wk->seq = WI_SEQUENCE_NATION_HEAD1_RETURN;
    }
    return INPUT_NULL;
}

static u32 Input_SequenceNationExit(WorldTradeInputWork *wk) {
    if (CellActor_IsAnimActive(wk->cursorActor)) {
        return INPUT_NULL;
    }
    CellActor_SetVisible(wk->cursorActor, FALSE);
    CellActor_SetVisible(wk->arrowActor[0], FALSE);
    CellActor_SetVisible(wk->arrowActor[1], FALSE);
    Input_SelectBmpWindowDel(wk, INPUT_MODE_NATION);
    ListMenuCore_FreeOptionList(wk->nameList);
    return wk->nation;
}

static u32 Input_SequenceSexInit(WorldTradeInputWork *wk) {
    wk->listpos = 0;
    Input_SexSelectInit(wk);
    CellActor_SetSequence(wk->cursorActor, 6);
    WorldTrade_CellActor_PositionChange(wk->cursorActor, sSexCursorPosition[wk->listpos][0],
                                        sSexCursorPosition[wk->listpos][1]);
    wk->seq = WI_SEQUENCE_WININ;
    wk->next = WI_SEQUENCE_SEX_MAIN;
    return INPUT_NULL;
}

static u32 Input_SequenceSexMain(WorldTradeInputWork *wk) {
    u32 ret = Input_SexSelectMain(wk);

    switch (ret) {
    case INPUT_CANCEL:
        CellActor_SetVisible(wk->cursorActor, TRUE);
        CellActor_SetSequence(wk->cursorActor, CellActor_GetSequence(wk->cursorActor) + 9);
        wk->seq = WI_SEQUENCE_WINOUT;
        wk->next = WI_SEQUENCE_SEX_EXIT;
        wk->sex = INPUT_CANCEL;
        break;
    case INPUT_NULL:
        break;
    default:
        CellActor_SetVisible(wk->cursorActor, TRUE);
        CellActor_SetSequence(wk->cursorActor, CellActor_GetSequence(wk->cursorActor) + 9);
        wk->seq = WI_SEQUENCE_WINOUT;
        wk->next = WI_SEQUENCE_SEX_EXIT;
        wk->sex = ret;
        break;
    }
    return INPUT_NULL;
}

static u32 Input_SequenceSexExit(WorldTradeInputWork *wk) {
    if (CellActor_IsAnimActive(wk->cursorActor)) {
        return INPUT_NULL;
    }
    CellActor_SetVisible(wk->cursorActor, FALSE);
    Input_SelectBmpWindowDel(wk, INPUT_MODE_SEX);
    return wk->sex;
}

static u32 Input_SequenceLevelInit(WorldTradeInputWork *wk) {
    wk->listpos = 0;
    Input_LevelSelectInit(wk);
    CellActor_SetSequence(wk->cursorActor, 6);
    WorldTrade_CellActor_PositionChange(wk->cursorActor, sLevelCursorPosition[wk->listpos][0],
                                        sLevelCursorPosition[wk->listpos][1]);
    wk->seq = WI_SEQUENCE_WININ;
    wk->next = WI_SEQUENCE_LEVEL_MAIN;
    return INPUT_NULL;
}

static u32 Input_SequenceLevelMain(WorldTradeInputWork *wk) {
    u32 ret = Input_LevelSelectMain(wk);

    switch (ret) {
    case INPUT_CANCEL:
        CellActor_SetVisible(wk->cursorActor, TRUE);
        CellActor_SetSequence(wk->cursorActor, CellActor_GetSequence(wk->cursorActor) + 9);
        wk->seq = WI_SEQUENCE_WINOUT;
        wk->next = WI_SEQUENCE_LEVEL_EXIT;
        wk->level = INPUT_CANCEL;
        break;
    case INPUT_NULL:
        break;
    default:
        CellActor_SetVisible(wk->cursorActor, TRUE);
        CellActor_SetSequence(wk->cursorActor, CellActor_GetSequence(wk->cursorActor) + 9);
        wk->seq = WI_SEQUENCE_WINOUT;
        wk->next = WI_SEQUENCE_LEVEL_EXIT;
        wk->level = wk->nameList[ret + wk->page * 4].value;
        break;
    }
    return INPUT_NULL;
}

static u32 Input_SequenceLevelExit(WorldTradeInputWork *wk) {
    if (CellActor_IsAnimActive(wk->cursorActor)) {
        return INPUT_NULL;
    }
    CellActor_SetVisible(wk->cursorActor, FALSE);
    Input_SelectBmpWindowDel(wk, INPUT_MODE_LEVEL);
    ListMenuCore_FreeOptionList(wk->nameList);
    return wk->level;
}

static void Input_SystemPrint(BGWinFrame *frm, MsgData *messageManager, BmpWin *win, int messageNumber, int x,
                              u16 color, WorldTradePrint *print) {
    StrBuf *str = GFL_MessageDataLoadStringBufferNew(messageManager, messageNumber);

    Input_SysPrint(frm, win, str, x, color, print);
    GFL_StringBufFree(str);
}

static void Input_TouchPrint(BGWinFrame *frm, MsgData *messageManager, BmpWin *win, int messageNumber,
                             WorldTradePrint *print) {
    StrBuf *str = GFL_MessageDataLoadStringBufferNew(messageManager, messageNumber);

    WorldTrade_PrintColor(win, 0, str, 0, 0, 0, INPUT_COLOR_NORMAL, print);
    BmpWindow_FlushChar(win);
    BGWindowFrame_WriteBmpWindow(frm, 0, win);
    GFL_StringBufFree(str);
}

static void Input_PagePrint(BGWinFrame *frm, WorldTradeNumberFont *numberFont, BmpWin *win, int page, int max) {
    GFL_BitmapFill(BmpWindow_GetBitmap(win), 8);
    WorldTrade_NumberFontPrintNumber(numberFont, page + 1, 2, 1, win, 0, 0);
    WorldTrade_NumberFontPrintSlash(numberFont, 0, win, 16, 0);
    WorldTrade_NumberFontPrintNumber(numberFont, max, 2, 0, win, 24, 0);
    BmpWindow_FlushChar(win);
    BGWindowFrame_WriteBmpWindow(frm, 0, win);
}

static int Input_PokemonSeeCountInitial(WorldTradeInputWork *wk, int initial) {
    int num;
    int start;
    int end;
    int count;
    u16 *sortList = WorldTrade_PokedexSortDataGet(HEAPID_WORLDTRADE, 0, &num);

    WorldTrade_HeadwordRangeGet(initial, &start, &end);
    num = end - start;
    count = Input_PokemonNameCountSeen(wk->sinnohTable, wk->dex, num, sortList, start, end);
    GFL_HeapFree(sortList);
    return count;
}

static BOOL Input_PokemonSeeCountCategory(WorldTradeInputWork *wk, int select) {
    int start = sHeadOffset[select];
    int i;

    if (sHeadwordRange[select].count > 0) {
        for (i = 0; i < sHeadwordRange[select].count; i++) {
            if (Input_PokemonSeeCountInitial(wk, start + i) > 0) {
                return TRUE;
            }
        }
    } else if (Input_PokemonSeeCountInitial(wk, start) > 0) {
        return TRUE;
    }
    return FALSE;
}

static int Input_NationCountInitial(WorldTradeInputWork *wk, int initial) {
    int number;

    return WorldTrade_NationSortListNumberGet(initial, &number);
}

static BOOL Input_NationCountCategory(WorldTradeInputWork *wk, int select) {
    int start = sHeadOffset[select];
    int i;

    if (sHeadwordRange[select].count > 0) {
        for (i = 0; i < sHeadwordRange[select].count; i++) {
            if (Input_NationCountInitial(wk, start + i) > 0) {
                return TRUE;
            }
        }
    } else if (Input_NationCountInitial(wk, start) > 0) {
        return TRUE;
    }
    return FALSE;
}
