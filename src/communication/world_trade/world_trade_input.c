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
    BmpWindow **menuWindow;
    BmpWindow **backWindow;
    CellActor *cursorActor;
    CellActor *arrowActor[2];
    CellActor *searchCursorActor;
    // The window's screen, which slides in and out
    BGWindowFrame *bgWindowFrm;
    PokemonDexSave *dex;
    MessageData *messageManager;
    MessageData *monsNameManager;
    MessageData *countryNameManager;
    u8 *sinnohTable;
    // The Pokémon names, levels or countries listed
    ListMenuOption *nameList;
    WorldTradeNumberFont *numberFont;
    // The initial's group and the initial chosen, and the results
    s16 head1;
    s16 head2;
    s16 pokemon;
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

static void Input_SelectBmpWindowAdd(WorldTradeInputWork *work, int mode);
static void Input_SelectBmpWindowDel(WorldTradeInputWork *work, int mode);
static u32 Input_TouchPanelFunction(WorldTradeInputWork *work, int mode);
static u32 Input_WordHeadSelectMain(WorldTradeInputWork *work, u8 *seeCheck);
static u32 Input_Head2DecideFunction(WorldTradeInputWork *work, int decide);
static u32 Input_WordHead2SelectMain(WorldTradeInputWork *work, u8 *seeCheck);
static int Input_ListPageNumber(int num, int inPage);
static u32 Input_NameDecideFunction(WorldTradeInputWork *work, int decide);
static void Input_NamePageRefresh(WorldTradeInputWork *work, int move);
static u32 Input_PokemonNameSelectMain(WorldTradeInputWork *work);
static u32 Input_SexSelectMain(WorldTradeInputWork *work);
static void Input_LevelPageRefresh(WorldTradeInputWork *work, int move);
static u32 Input_LevelDecideFunction(WorldTradeInputWork *work, int decide);
static u32 Input_LevelSelectMain(WorldTradeInputWork *work);
static u32 Input_NationHead1DecideFunction(WorldTradeInputWork *work, int decide);
static u32 Input_NationHead1SelectMain(WorldTradeInputWork *work, u8 *seeCheck);
static u32 Input_NationDecideFunction(WorldTradeInputWork *work, int decide);
static void Input_NationPageRefresh(WorldTradeInputWork *work, int move);
static u32 Input_NationSelectMain(WorldTradeInputWork *work);
static void Input_HeadWord1Init(WorldTradeInputWork *work, int type, int x);
static void Input_SexSelectInit(WorldTradeInputWork *work);
static void Input_LevelSelectInit(WorldTradeInputWork *work);
static void Input_PrintString(BGWindowFrame *frm, BmpWindow *win, StringBuf *str, int x, u16 color,
                              WorldTradePrint *print);
static u32 Input_SequenceNone(WorldTradeInputWork *work);
static u32 Input_SequenceWindowIn(WorldTradeInputWork *work);
static u32 Input_SequenceWindowWait(WorldTradeInputWork *work);
static u32 Input_SequenceWindowOut(WorldTradeInputWork *work);
static u32 Input_SequenceWindowOff(WorldTradeInputWork *work);
static u32 Input_SequenceWindowOutAll(WorldTradeInputWork *work);
static u32 Input_SequenceHead1Init(WorldTradeInputWork *work);
static u32 Input_SequenceHead1Main(WorldTradeInputWork *work);
static u32 Input_SequenceHead1Exit(WorldTradeInputWork *work);
static u32 Input_SequenceHead1Return(WorldTradeInputWork *work);
static u32 Input_SequenceHead2Init(WorldTradeInputWork *work);
static u32 Input_SequenceHead2Main(WorldTradeInputWork *work);
static u32 Input_SequenceHead2Exit(WorldTradeInputWork *work);
static u32 Input_SequenceHead2Return(WorldTradeInputWork *work);
static int Input_PokemonNameCountSeen(u8 *sinnoh, PokemonDexSave *dex, int num, u16 *sortList, int start, int end);
static int Input_PokemonNameListMake(ListMenuOption **menuList, MessageData *monsNameManager,
                                     MessageData *messageManager, u8 *sinnoh, int head, PokemonDexSave *dex);
static void Input_PokemonNameListPrint(WorldTradeInputWork *work, int page, int max);
static void Input_NationListPrint(WorldTradeInputWork *work, int page, int max);
static u32 Input_SequencePokemonNameInit(WorldTradeInputWork *work);
static u32 Input_SequencePokemonNameMain(WorldTradeInputWork *work);
static u32 Input_SequencePokemonNameCancelExit(WorldTradeInputWork *work);
static u32 Input_SequencePokemonNameExit(WorldTradeInputWork *work);
static u32 Input_SequenceNationHead1Init(WorldTradeInputWork *work);
static u32 Input_SequenceNationHead1Main(WorldTradeInputWork *work);
static u32 Input_SequenceNationHead1Exit(WorldTradeInputWork *work);
static u32 Input_SequenceNationHead1Return(WorldTradeInputWork *work);
static u32 Input_SequenceNationHead2Init(WorldTradeInputWork *work);
static u32 Input_SequenceNationHead2Main(WorldTradeInputWork *work);
static u32 Input_SequenceNationHead2Exit(WorldTradeInputWork *work);
static u32 Input_SequenceNationHead2Return(WorldTradeInputWork *work);
static u32 Input_SequenceNationInit(WorldTradeInputWork *work);
static u32 Input_SequenceNationMain(WorldTradeInputWork *work);
static u32 Input_SequenceNationCancelExit(WorldTradeInputWork *work);
static u32 Input_SequenceNationExit(WorldTradeInputWork *work);
static u32 Input_SequenceSexInit(WorldTradeInputWork *work);
static u32 Input_SequenceSexMain(WorldTradeInputWork *work);
static u32 Input_SequenceSexExit(WorldTradeInputWork *work);
static u32 Input_SequenceLevelInit(WorldTradeInputWork *work);
static u32 Input_SequenceLevelMain(WorldTradeInputWork *work);
static u32 Input_SequenceLevelExit(WorldTradeInputWork *work);
static void Input_SystemPrint(BGWindowFrame *frm, MessageData *messageManager, BmpWindow *win, int messageNumber, int x,
                              u16 color, WorldTradePrint *print);
static void Input_TouchPrint(BGWindowFrame *frm, MessageData *messageManager, BmpWindow *win, int messageNumber,
                             WorldTradePrint *print);
static void Input_PagePrint(BGWindowFrame *frm, WorldTradeNumberFont *numberFont, BmpWindow *win, int page, int max);
static int Input_PokemonSeeCountInitial(WorldTradeInputWork *work, int initial);
static BOOL Input_PokemonSeeCountCategory(WorldTradeInputWork *work, int select);
static int Input_NationCountInitial(WorldTradeInputWork *work, int initial);
static BOOL Input_NationCountCategory(WorldTradeInputWork *work, int select);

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

static u32 (*sInputFunctionTable[])(WorldTradeInputWork *work) = {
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

static void Input_SelectBmpWindowAdd(WorldTradeInputWork *work, int mode) {
    int i;

    GFL_BGSystemFillChar(work->bgFrame, 0, 1, 0);
    switch (mode) {
    case INPUT_MODE_HEADWORD_1:
        work->menuWindow[14] = BmpWindow_CreateDynamic(work->bgFrame, 9, 17, 6, 2, 1, 1);
        GFL_BitmapFill(BmpWindow_GetBitmap(work->menuWindow[14]), 10);
        for (i = 0; i < 9; i++) {
            work->menuWindow[i] = BmpWindow_CreateDynamic(work->bgFrame, sHead1WindowPosition[i][0],
                                                          sHead1WindowPosition[i][1], 3, 2, 1, 1);
            GFL_BitmapFill(BmpWindow_GetBitmap(work->menuWindow[i]), 10);
        }
        break;
    case INPUT_MODE_HEADWORD_2:
        work->menuWindow[14] = BmpWindow_CreateDynamic(work->bgFrame, 9, 17, 6, 2, 1, 1);
        GFL_BitmapFill(BmpWindow_GetBitmap(work->menuWindow[14]), 10);
        work->menuWindow[0] = BmpWindow_CreateDynamic(work->bgFrame, 2, 2, 3, 2, 1, 1);
        GFL_BitmapFill(BmpWindow_GetBitmap(work->menuWindow[0]), 7);
        for (i = 1; i < 4; i++) {
            work->menuWindow[i] = BmpWindow_CreateDynamic(work->bgFrame, sHead1WindowPosition[i - 1][0],
                                                          sHead1WindowPosition[i - 1][1], 2, 2, 1, 1);
            GFL_BitmapFill(BmpWindow_GetBitmap(work->menuWindow[i]), 10);
        }
        break;
    case INPUT_MODE_POKEMON_NAME:
        work->menuWindow[14] = BmpWindow_CreateDynamic(work->bgFrame, 9, 17, 6, 2, 1, 1);
        GFL_BitmapFill(BmpWindow_GetBitmap(work->menuWindow[14]), 10);
        for (i = 0; i < 4; i++) {
            work->menuWindow[i] = BmpWindow_CreateDynamic(work->bgFrame, sNameWindowPosition[i][0],
                                                          sNameWindowPosition[i][1], 8, 2, 1, 1);
            GFL_BitmapFill(BmpWindow_GetBitmap(work->menuWindow[i]), 10);
        }
        work->menuWindow[4] = BmpWindow_CreateDynamic(work->bgFrame, 5, 14, 5, 1, 1, 1);
        GFL_BitmapFill(BmpWindow_GetBitmap(work->menuWindow[4]), 8);
        break;
    case INPUT_MODE_NATION_HEAD1:
        work->menuWindow[14] = BmpWindow_CreateDynamic(work->bgFrame, 9, 17, 6, 2, 1, 1);
        GFL_BitmapFill(BmpWindow_GetBitmap(work->menuWindow[14]), 10);
        for (i = 0; i < 9; i++) {
            work->menuWindow[i] = BmpWindow_CreateDynamic(work->bgFrame, sHead1WindowPosition[i][0],
                                                          sHead1WindowPosition[i][1], 3, 2, 1, 1);
            GFL_BitmapFill(BmpWindow_GetBitmap(work->menuWindow[i]), 10);
        }
        work->menuWindow[15] = BmpWindow_CreateDynamic(work->bgFrame, 1, 2, 9, 2, 1, 1);
        GFL_BitmapFill(BmpWindow_GetBitmap(work->menuWindow[15]), 10);
        break;
    case INPUT_MODE_NATION:
        work->menuWindow[14] = BmpWindow_CreateDynamic(work->bgFrame, 24, 17, 6, 2, 1, 1);
        GFL_BitmapFill(BmpWindow_GetBitmap(work->menuWindow[14]), 10);
        for (i = 0; i < 5; i++) {
            work->menuWindow[i] = BmpWindow_CreateDynamic(work->bgFrame, sNationWindowPosition[i][0],
                                                          sNationWindowPosition[i][1], 23, 2, 1, 1);
            GFL_BitmapFill(BmpWindow_GetBitmap(work->menuWindow[i]), 10);
        }
        work->menuWindow[5] = BmpWindow_CreateDynamic(work->bgFrame, 13, 16, 5, 1, 1, 1);
        GFL_BitmapFill(BmpWindow_GetBitmap(work->menuWindow[5]), 10);
        break;
    case INPUT_MODE_SEX:
        work->menuWindow[14] = BmpWindow_CreateDynamic(work->bgFrame, 9, 17, 6, 2, 1, 1);
        GFL_BitmapFill(BmpWindow_GetBitmap(work->menuWindow[14]), 10);
        for (i = 0; i < 3; i++) {
            work->menuWindow[i] =
                BmpWindow_CreateDynamic(work->bgFrame, sSexWindowPosition[i][0], sSexWindowPosition[i][1], 9, 2, 1, 1);
            GFL_BitmapFill(BmpWindow_GetBitmap(work->menuWindow[i]), 10);
        }
        break;
    case INPUT_MODE_LEVEL:
        work->menuWindow[14] = BmpWindow_CreateDynamic(work->bgFrame, 9, 17, 6, 2, 1, 1);
        GFL_BitmapFill(BmpWindow_GetBitmap(work->menuWindow[14]), 10);
        for (i = 0; i < 4; i++) {
            work->menuWindow[i] = BmpWindow_CreateDynamic(work->bgFrame, sLevelWindowPosition[i][0],
                                                          sLevelWindowPosition[i][1], 11, 2, 1, 1);
            GFL_BitmapFill(BmpWindow_GetBitmap(work->menuWindow[i]), 10);
        }
        work->menuWindow[4] = BmpWindow_CreateDynamic(work->bgFrame, 5, 14, 5, 1, 1, 1);
        GFL_BitmapFill(BmpWindow_GetBitmap(work->menuWindow[4]), 8);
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

static inline void Input_ClearMenuWindow(WorldTradeInputWork *work, int i) {
    GFL_BitmapFill(BmpWindow_GetBitmap(work->menuWindow[i]), 10);
    BmpWindow_FlushChar(work->menuWindow[i]);
    BmpWindow_Free(work->menuWindow[i]);
}

static void Input_SelectBmpWindowDel(WorldTradeInputWork *work, int mode) {
    int i;
    s8 x;
    s8 y;

    BGWindowFrame_GetPosition(work->bgWindowFrm, 0, &x, &y);
    switch (mode) {
    case INPUT_MODE_HEADWORD_1:
        for (i = 0; i < 9; i++) {
            Input_ClearMenuWindow(work, i);
        }
        Input_ClearFrameEdge(x);
        BmpWindow_Free(work->menuWindow[14]);
        break;
    case INPUT_MODE_HEADWORD_2:
        for (i = 0; i < 4; i++) {
            Input_ClearMenuWindow(work, i);
        }
        Input_ClearFrameEdge(x);
        BmpWindow_Free(work->menuWindow[14]);
        break;
    case INPUT_MODE_POKEMON_NAME:
        for (i = 0; i < 5; i++) {
            Input_ClearMenuWindow(work, i);
        }
        Input_ClearFrameEdge(x);
        BmpWindow_Free(work->menuWindow[14]);
        break;
    case INPUT_MODE_NATION_HEAD1:
        for (i = 0; i < 9; i++) {
            Input_ClearMenuWindow(work, i);
        }
        Input_ClearFrameEdge(x);
        BmpWindow_Free(work->menuWindow[14]);
        BmpWindow_Free(work->menuWindow[15]);
        break;
    case INPUT_MODE_NATION:
        for (i = 0; i < 6; i++) {
            Input_ClearMenuWindow(work, i);
        }
        BmpWindow_Free(work->menuWindow[14]);
        break;
    case INPUT_MODE_SEX:
        for (i = 0; i < 3; i++) {
            BmpWindow_Free(work->menuWindow[i]);
        }
        BmpWindow_Free(work->menuWindow[14]);
        break;
    case INPUT_MODE_LEVEL:
        for (i = 0; i < 5; i++) {
            BmpWindow_Free(work->menuWindow[i]);
        }
        BmpWindow_Free(work->menuWindow[14]);
        break;
    }
    GFL_BGSystemFreeFilledChar(work->bgFrame, 1, 0);
}

WorldTradeInputWork *WorldTrade_Input_Init(WorldTradeInputHeader *header, int frame, int situation) {
    WorldTradeInputWork *work =
        GFL_HeapAllocate(HEAPID_WORLD_TRADE, sizeof(WorldTradeInputWork), FALSE, "worldtrade_input.c", 914);

    work->menuWindow = header->menuWindow;
    work->backWindow = header->backWindow;
    work->cursorActor = header->cursorActor;
    work->arrowActor[0] = header->arrowActor[0];
    work->arrowActor[1] = header->arrowActor[1];
    work->searchCursorActor = header->searchCursorActor;
    work->messageManager = header->messageManager;
    work->monsNameManager = header->monsNameManager;
    work->countryNameManager = header->countryNameManager;
    work->dex = header->dex;
    work->sinnohTable = header->sinnohTable;
    work->bgFrame = frame;
    work->situation = situation;
    work->head1 = 0;
    work->head2 = 0;
    work->pokemon = 0;
    work->nation = 0;
    work->sex = WT_INPUT_SEX_MALE;
    work->level = 0;
    work->listpos = 0;
    work->listposBackupX = 0;
    work->seq = WI_SEQUENCE_NONE;

    work->bgWindowFrm = BGWindowFrame_Create(BGWINFRAME_TRANSFER_VBLANK, 1, HEAPID_WORLD_TRADE);
    BGWindowFrame_InitFrame(work->bgWindowFrm, 0, 2, 32, 20);
    WorldTrade_CellActor_PositionChange(work->cursorActor, 144, 40);
    CellActor_SetSequence(work->cursorActor, 4);
    CellActor_SetAutoAnim(work->cursorActor, TRUE);
    CellActor_SetVisible(work->cursorActor, FALSE);
    work->numberFont = WorldTrade_NumberFontCreate(15, 14, 2, HEAPID_WORLD_TRADE);
    WorldTrade_PrintInit(&work->print, header->config);
    return work;
}

void WorldTrade_Input_Start(WorldTradeInputWork *work, int type) {
    work->type = type;
    switch (type) {
    case INPUT_MODE_POKEMON_NAME:
        work->listposBackupX = 0;
        work->listpos = 0;
        work->head1 = 0;
        work->head2 = 0;
        work->seq = WI_SEQUENCE_HEAD1_INIT;
        break;
    case INPUT_MODE_NATION:
        work->listposBackupX = 0;
        work->listpos = 0;
        work->head1 = 0;
        work->head2 = 0;
        work->seq = WI_SEQUENCE_NATION_HEAD1_INIT;
        break;
    case INPUT_MODE_SEX:
        work->listposBackupX = 0;
        work->listpos = 0;
        work->seq = WI_SEQUENCE_SEX_INIT;
        break;
    case INPUT_MODE_LEVEL:
        work->listposBackupX = 0;
        work->listpos = 0;
        work->seq = WI_SEQUENCE_LEVEL_INIT;
        break;
    }
}

void WorldTrade_Input_Exit(WorldTradeInputWork *work) {
    WorldTrade_PrintExit(&work->print);
    WorldTrade_NumberFontDelete(work->numberFont);
    BGWindowFrame_Delete(work->bgWindowFrm);
    GFL_HeapFree(work);
}

u32 WorldTrade_Input_Main(WorldTradeInputWork *work) {
    u32 ret = sInputFunctionTable[work->seq](work);

    BGWindowFrame_UpdateMoves(work->bgWindowFrm);
    WorldTrade_PrintMain(&work->print);
    WorldTrade_NumberFontMain(work->numberFont);
    return ret;
}

static u32 Input_TouchPanelFunction(WorldTradeInputWork *work, int mode) {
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

static u32 Input_Head2DecideFunction(WorldTradeInputWork *work, int decide) {
    if (decide != INPUT_HEAD2_BACK) {
        if (work->head1 <= 8) {
            if (decide >= sHeadwordRange[work->head1].count) {
                decide = INPUT_NULL;
            }
            return decide;
        }
        return decide;
    }
    return INPUT_CANCEL;
}

static u32 Input_WordHead2SelectMain(WorldTradeInputWork *work, u8 *seeCheck) {
    int pos = work->listpos;
    u32 hit;

    if (pos < INPUT_HEAD2_BACK) {
        work->listposBackupX = pos;
    }
    if (GCTX_HIDGetPressedKeys() != 0 && GCTX_HIDIsUsingTouch() == TRUE) {
        CellActor_SetVisible(work->cursorActor, TRUE);
        GCTX_HIDSetUsingTouch(FALSE);
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        return INPUT_NULL;
    }
    if (GCTX_HIDIsUsingTouch() == FALSE) {
        if (GCTX_HIDGetTypedKeys() & PAD_KEY_UP) {
            work->listpos = sHead2KeyTable[work->listpos][0];
        } else if (GCTX_HIDGetTypedKeys() & PAD_KEY_DOWN) {
            work->listpos = sHead2KeyTable[work->listpos][1];
        } else if (GCTX_HIDGetTypedKeys() & PAD_KEY_LEFT) {
            work->listpos = sHead2KeyTable[work->listpos][2];
        } else if (GCTX_HIDGetTypedKeys() & PAD_KEY_RIGHT) {
            work->listpos = sHead2KeyTable[work->listpos][3];
        }
    }
    if (pos == INPUT_HEAD2_BACK && work->listpos < INPUT_HEAD2_BACK) {
        work->listpos = work->listposBackupX;
    }
    if (pos != work->listpos) {
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        if (work->listpos == INPUT_HEAD2_BACK) {
            WorldTrade_CellActor_PositionChange(work->cursorActor, 192, 136);
            CellActor_SetSequence(work->cursorActor, 5);
        } else {
            WorldTrade_CellActor_PositionChange(work->cursorActor, (sHead1CursorPosition[work->listpos][0] + 16) * 8,
                                                sHead1CursorPosition[work->listpos][1] * 8);
            CellActor_SetSequence(work->cursorActor, 4);
        }
    }

    hit = Input_TouchPanelFunction(work, INPUT_MODE_HEADWORD_2);
    if (hit != (u32)TOUCH_RECT_NONE) {
        if (hit == INPUT_HEAD2_BACK) {
            WorldTrade_CellActor_PositionChange(work->cursorActor, 192, 136);
            CellActor_SetSequence(work->cursorActor, 5);
        } else {
            work->listpos = hit;
            WorldTrade_CellActor_PositionChange(work->cursorActor, (sHead1CursorPosition[hit][0] + 16) * 8,
                                                sHead1CursorPosition[hit][1] * 8);
            CellActor_SetSequence(work->cursorActor, 4);
        }
        hit = Input_Head2DecideFunction(work, hit);
        if (hit == INPUT_CANCEL) {
            GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        } else if (seeCheck == NULL || seeCheck[sHeadOffset[work->head1] + hit] != 0) {
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        } else {
            hit = INPUT_NULL;
            if (GCTX_HIDIsUsingTouch() == FALSE) {
                CellActor_SetVisible(work->cursorActor, FALSE);
            }
        }
        GCTX_HIDSetUsingTouch(TRUE);
        return hit;
    }

    if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_A) {
        hit = Input_Head2DecideFunction(work, work->listpos);
        if (hit == INPUT_NULL) {
            return hit;
        }
        if (hit == INPUT_CANCEL) {
            GFL_SoundSEPlay(SEQ_SE_CANCEL1);
            return hit;
        }
        if (seeCheck == NULL || seeCheck[sHeadOffset[work->head1] + hit] != 0) {
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            return hit;
        }
    } else if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_B) {
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        CellActor_SetSequence(work->cursorActor, 5);
        WorldTrade_CellActor_PositionChange(work->cursorActor, 192, 136);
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

static u32 Input_NameDecideFunction(WorldTradeInputWork *work, int decide) {
    switch (decide) {
    case INPUT_LIST_BACK:
        return INPUT_CANCEL;
    case INPUT_LIST_PREVIOUS_PAGE:
        Input_NamePageRefresh(work, -1);
        return INPUT_NULL;
    case INPUT_LIST_NEXT_PAGE:
        Input_NamePageRefresh(work, 1);
        return INPUT_NULL;
    default: {
        int index = decide + work->page * 4;

        if (index < work->listMax) {
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            return work->nameList[index].value;
        }
        return INPUT_NULL;
    }
    }
}

static void Input_NamePageRefresh(WorldTradeInputWork *work, int move) {
    int max = Input_ListPageNumber(work->listMax, 4) - 1;

    if (max == 0) {
        return;
    }
    if (move < 0) {
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        CellActor_SetAutoAnim(work->arrowActor[1], TRUE);
        CellActor_SetSequence(work->arrowActor[1], 39);
        if (work->page != 0) {
            work->page--;
        } else {
            work->page = max;
        }
    } else {
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        CellActor_SetAutoAnim(work->arrowActor[0], TRUE);
        CellActor_SetSequence(work->arrowActor[0], 38);
        if (work->page < max) {
            work->page++;
        } else {
            work->page = 0;
        }
    }
    Input_PokemonNameListPrint(work, work->page, work->listMax);
    Input_PagePrint(work->bgWindowFrm, work->numberFont, work->menuWindow[4], work->page,
                    Input_ListPageNumber(work->listMax, 4));
}

static u32 Input_PokemonNameSelectMain(WorldTradeInputWork *work) {
    int pos = work->listpos;
    u32 hit;

    if (GCTX_HIDGetPressedKeys() != 0 && GCTX_HIDIsUsingTouch() == TRUE) {
        CellActor_SetVisible(work->cursorActor, TRUE);
        GCTX_HIDSetUsingTouch(FALSE);
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        return INPUT_NULL;
    }
    if (GCTX_HIDIsUsingTouch() == FALSE) {
        if (GCTX_HIDGetTypedKeys() & PAD_KEY_UP) {
            if (work->listpos != 0) {
                work->listpos--;
            } else {
                work->listpos = INPUT_LIST_BACK;
            }
        } else if (GCTX_HIDGetTypedKeys() & PAD_KEY_DOWN) {
            if (work->listpos != INPUT_LIST_BACK) {
                work->listpos++;
            } else {
                work->listpos = 0;
            }
        } else if (GCTX_HIDGetTypedKeys() & PAD_KEY_LEFT) {
            Input_NamePageRefresh(work, -1);
        } else if (GCTX_HIDGetTypedKeys() & PAD_KEY_RIGHT) {
            Input_NamePageRefresh(work, 1);
        }
    }
    if (pos != work->listpos) {
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        WorldTrade_CellActor_PositionChange(work->cursorActor, sNameCursorPosition[work->listpos][0],
                                            sNameCursorPosition[work->listpos][1]);
        if (work->listpos == INPUT_LIST_BACK) {
            CellActor_SetSequence(work->cursorActor, 5);
        } else {
            CellActor_SetSequence(work->cursorActor, 6);
        }
    }

    hit = Input_TouchPanelFunction(work, INPUT_MODE_POKEMON_NAME);
    if (hit != (u32)TOUCH_RECT_NONE) {
        if (hit < 5) {
            WorldTrade_CellActor_PositionChange(work->cursorActor, sNameCursorPosition[hit][0],
                                                sNameCursorPosition[hit][1]);
            if (hit == INPUT_LIST_BACK) {
                CellActor_SetSequence(work->cursorActor, 5);
            } else {
                work->listpos = hit;
                CellActor_SetSequence(work->cursorActor, 6);
            }
        }
        hit = Input_NameDecideFunction(work, hit);
        if (hit == INPUT_NULL && GCTX_HIDIsUsingTouch() == FALSE) {
            CellActor_SetVisible(work->cursorActor, FALSE);
        }
        GCTX_HIDSetUsingTouch(TRUE);
        return hit;
    }

    if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_A) {
        return Input_NameDecideFunction(work, work->listpos);
    }
    if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_B) {
        WorldTrade_CellActor_PositionChange(work->cursorActor, 192, 136);
        CellActor_SetSequence(work->cursorActor, 5);
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        return INPUT_CANCEL;
    }
    return INPUT_NULL;
}

static u32 Input_SexSelectMain(WorldTradeInputWork *work) {
    int pos = work->listpos;
    u32 hit;
    u32 ret;

    if (GCTX_HIDGetPressedKeys() != 0 && GCTX_HIDIsUsingTouch() == TRUE) {
        CellActor_SetVisible(work->cursorActor, TRUE);
        GCTX_HIDSetUsingTouch(FALSE);
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        return INPUT_NULL;
    }
    if (GCTX_HIDIsUsingTouch() == FALSE) {
        if (GCTX_HIDGetTypedKeys() & PAD_KEY_UP) {
            if (work->listpos != 0) {
                work->listpos--;
            } else {
                work->listpos = INPUT_SEX_BACK;
            }
        } else if (GCTX_HIDGetTypedKeys() & PAD_KEY_DOWN) {
            if (work->listpos != INPUT_SEX_BACK) {
                work->listpos++;
            } else {
                work->listpos = 0;
            }
        }
    }
    if (pos != work->listpos) {
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        WorldTrade_CellActor_PositionChange(work->cursorActor, sSexCursorPosition[work->listpos][0],
                                            sSexCursorPosition[work->listpos][1]);
        if (work->listpos == INPUT_SEX_BACK) {
            CellActor_SetSequence(work->cursorActor, 5);
        } else {
            CellActor_SetSequence(work->cursorActor, 6);
        }
    }

    hit = Input_TouchPanelFunction(work, INPUT_MODE_SEX);
    if (hit != (u32)TOUCH_RECT_NONE) {
        GCTX_HIDSetUsingTouch(TRUE);
        WorldTrade_CellActor_PositionChange(work->cursorActor, sSexCursorPosition[hit][0], sSexCursorPosition[hit][1]);
        if (hit == INPUT_SEX_BACK) {
            CellActor_SetSequence(work->cursorActor, 5);
        } else {
            CellActor_SetSequence(work->cursorActor, 6);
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
        if (sSexSelectTable[work->listpos] == INPUT_CANCEL) {
            GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        } else {
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        }
        return sSexSelectTable[work->listpos];
    }
    if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_B) {
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        WorldTrade_CellActor_PositionChange(work->cursorActor, 192, 136);
        CellActor_SetSequence(work->cursorActor, 5);
        return INPUT_CANCEL;
    }
    return INPUT_NULL;
}

static void Input_LevelPageRefresh(WorldTradeInputWork *work, int move) {
    if (move < 0) {
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        CellActor_SetAutoAnim(work->arrowActor[1], TRUE);
        CellActor_SetSequence(work->arrowActor[1], 39);
        if (work->page != 0) {
            work->page--;
        } else {
            work->page = 2;
        }
    } else {
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        CellActor_SetAutoAnim(work->arrowActor[0], TRUE);
        CellActor_SetSequence(work->arrowActor[0], 38);
        if (work->page < 2) {
            work->page++;
        } else {
            work->page = 0;
        }
    }
    Input_PokemonNameListPrint(work, work->page, work->listMax);
    Input_PagePrint(work->bgWindowFrm, work->numberFont, work->menuWindow[4], work->page,
                    Input_ListPageNumber(work->listMax, 4));
}

static u32 Input_LevelDecideFunction(WorldTradeInputWork *work, int decide) {
    switch (decide) {
    case INPUT_LIST_BACK:
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        return INPUT_CANCEL;
    case INPUT_LIST_PREVIOUS_PAGE:
        Input_LevelPageRefresh(work, -1);
        return INPUT_NULL;
    case INPUT_LIST_NEXT_PAGE:
        Input_LevelPageRefresh(work, 1);
        return INPUT_NULL;
    default:
        if (decide + work->page * 4 < work->listMax) {
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            return work->nameList[decide].value;
        }
        return INPUT_NULL;
    }
}

static u32 Input_LevelSelectMain(WorldTradeInputWork *work) {
    int pos = work->listpos;
    u32 hit;

    if (GCTX_HIDGetPressedKeys() != 0 && GCTX_HIDIsUsingTouch() == TRUE) {
        CellActor_SetVisible(work->cursorActor, TRUE);
        GCTX_HIDSetUsingTouch(FALSE);
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        return INPUT_NULL;
    }
    if (GCTX_HIDIsUsingTouch() == FALSE) {
        if (GCTX_HIDGetTypedKeys() & PAD_KEY_UP) {
            if (work->listpos != 0) {
                work->listpos--;
            } else {
                work->listpos = INPUT_LIST_BACK;
            }
        } else if (GCTX_HIDGetTypedKeys() & PAD_KEY_DOWN) {
            if (work->listpos != INPUT_LIST_BACK) {
                work->listpos++;
            } else {
                work->listpos = 0;
            }
        } else if (GCTX_HIDGetTypedKeys() & PAD_KEY_LEFT) {
            Input_LevelPageRefresh(work, -1);
        } else if (GCTX_HIDGetTypedKeys() & PAD_KEY_RIGHT) {
            Input_LevelPageRefresh(work, 1);
        }
    }
    if (pos != work->listpos) {
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        WorldTrade_CellActor_PositionChange(work->cursorActor, sLevelCursorPosition[work->listpos][0],
                                            sLevelCursorPosition[work->listpos][1]);
        if (work->listpos == INPUT_LIST_BACK) {
            CellActor_SetSequence(work->cursorActor, 5);
        } else {
            CellActor_SetSequence(work->cursorActor, 6);
        }
    }

    hit = Input_TouchPanelFunction(work, INPUT_MODE_LEVEL);
    if (hit != (u32)TOUCH_RECT_NONE) {
        if (hit < 5) {
            WorldTrade_CellActor_PositionChange(work->cursorActor, sLevelCursorPosition[hit][0],
                                                sLevelCursorPosition[hit][1]);
            if (hit == INPUT_LIST_BACK) {
                CellActor_SetSequence(work->cursorActor, 5);
            } else {
                work->listpos = hit;
                CellActor_SetSequence(work->cursorActor, 6);
            }
        }
        hit = Input_LevelDecideFunction(work, hit);
        if (hit == INPUT_NULL && GCTX_HIDIsUsingTouch() == FALSE) {
            CellActor_SetVisible(work->cursorActor, FALSE);
        }
        GCTX_HIDSetUsingTouch(TRUE);
        return hit;
    }

    if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_A) {
        return Input_LevelDecideFunction(work, work->listpos);
    }
    if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_B) {
        WorldTrade_CellActor_PositionChange(work->cursorActor, 192, 136);
        CellActor_SetSequence(work->cursorActor, 5);
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        return INPUT_CANCEL;
    }
    return INPUT_NULL;
}

static u32 Input_NationHead1DecideFunction(WorldTradeInputWork *work, int decide) {
    switch (decide) {
    case INPUT_HEAD_CANCEL:
        return INPUT_CANCEL;
    case INPUT_NATION_ANY:
        return INPUT_NATION_ANY;
    }
    return decide;
}

static u32 Input_NationHead1SelectMain(WorldTradeInputWork *work, u8 *seeCheck) {
    int pos = work->listpos;
    u32 hit;

    if (pos < 9) {
        work->listposBackupX = pos;
    }
    if (GCTX_HIDGetPressedKeys() != 0 && GCTX_HIDIsUsingTouch() == TRUE) {
        CellActor_SetVisible(work->cursorActor, TRUE);
        GCTX_HIDSetUsingTouch(FALSE);
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        return INPUT_NULL;
    }
    if (GCTX_HIDIsUsingTouch() == FALSE) {
        if (GCTX_HIDGetTypedKeys() & PAD_KEY_UP) {
            work->listpos = sNationHead1KeyTable[work->listpos][0];
        } else if (GCTX_HIDGetTypedKeys() & PAD_KEY_DOWN) {
            work->listpos = sNationHead1KeyTable[work->listpos][1];
        } else if (GCTX_HIDGetTypedKeys() & PAD_KEY_LEFT) {
            work->listpos = sNationHead1KeyTable[work->listpos][2];
        } else if (GCTX_HIDGetTypedKeys() & PAD_KEY_RIGHT) {
            work->listpos = sNationHead1KeyTable[work->listpos][3];
        }
    }
    if (pos >= 9 && work->listpos < 9) {
        if (GCTX_HIDGetTypedKeys() & PAD_KEY_UP) {
            work->listpos = work->listposBackupX;
            while (work->listpos + 3 < 9) {
                work->listpos += 3;
            }
        } else if (GCTX_HIDGetTypedKeys() & PAD_KEY_DOWN) {
            work->listpos = work->listposBackupX;
            while (work->listpos - 3 >= 0) {
                work->listpos -= 3;
            }
        }
    }
    if (pos != work->listpos) {
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        WorldTrade_CellActor_PositionChange(work->cursorActor, (sNationHead1CursorPosition[work->listpos][0] + 16) * 8,
                                            sNationHead1CursorPosition[work->listpos][1] * 8);
        switch (work->listpos) {
        case INPUT_HEAD_CANCEL:
            CellActor_SetSequence(work->cursorActor, 5);
            break;
        case INPUT_NATION_ANY:
            CellActor_SetSequence(work->cursorActor, 6);
            break;
        default:
            CellActor_SetSequence(work->cursorActor, 18);
            break;
        }
    }

    hit = Input_TouchPanelFunction(work, INPUT_MODE_NATION_HEAD1);
    if (hit != (u32)TOUCH_RECT_NONE) {
        WorldTrade_CellActor_PositionChange(work->cursorActor, (sNationHead1CursorPosition[hit][0] + 16) * 8,
                                            sNationHead1CursorPosition[hit][1] * 8);
        switch (hit) {
        case INPUT_HEAD_CANCEL:
            CellActor_SetSequence(work->cursorActor, 5);
            break;
        case INPUT_NATION_ANY:
            CellActor_SetSequence(work->cursorActor, 6);
            break;
        default:
            CellActor_SetSequence(work->cursorActor, 18);
            work->listpos = hit;
            break;
        }
        hit = Input_NationHead1DecideFunction(work, hit);
        if (hit == INPUT_CANCEL) {
            GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        } else if (hit == INPUT_NATION_ANY || seeCheck == NULL || seeCheck[hit] != 0) {
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        } else {
            hit = INPUT_NULL;
        }
        if (hit == INPUT_NULL && GCTX_HIDIsUsingTouch() == FALSE) {
            CellActor_SetVisible(work->cursorActor, FALSE);
        }
        GCTX_HIDSetUsingTouch(TRUE);
        return hit;
    }

    if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_A) {
        hit = Input_NationHead1DecideFunction(work, work->listpos);
        if (hit == INPUT_CANCEL) {
            GFL_SoundSEPlay(SEQ_SE_CANCEL1);
            return hit;
        }
        if (hit == INPUT_NATION_ANY || seeCheck == NULL || seeCheck[hit] != 0) {
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            return hit;
        }
    } else if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_B) {
        WorldTrade_CellActor_PositionChange(work->cursorActor, 192, 136);
        CellActor_SetSequence(work->cursorActor, 5);
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        return INPUT_CANCEL;
    }
    return INPUT_NULL;
}

static u32 Input_NationDecideFunction(WorldTradeInputWork *work, int decide) {
    switch (decide) {
    case INPUT_NATION_BACK:
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        return INPUT_CANCEL;
    case INPUT_NATION_PREVIOUS_PAGE:
        Input_NationPageRefresh(work, -1);
        return INPUT_NULL;
    case INPUT_NATION_NEXT_PAGE:
        Input_NationPageRefresh(work, 1);
        return INPUT_NULL;
    default: {
        int index = decide + work->page * 5;

        if (index < work->listMax) {
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            return work->nameList[index].value;
        }
        return INPUT_NULL;
    }
    }
}

static void Input_NationPageRefresh(WorldTradeInputWork *work, int move) {
    int max = Input_ListPageNumber(work->listMax, 5) - 1;

    if (max == 0) {
        return;
    }
    if (move < 0) {
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        CellActor_SetAutoAnim(work->arrowActor[1], TRUE);
        CellActor_SetSequence(work->arrowActor[1], 39);
        if (work->page != 0) {
            work->page--;
        } else {
            work->page = max;
        }
    } else {
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        CellActor_SetAutoAnim(work->arrowActor[0], TRUE);
        CellActor_SetSequence(work->arrowActor[0], 38);
        if (work->page < max) {
            work->page++;
        } else {
            work->page = 0;
        }
    }
    Input_NationListPrint(work, work->page, work->listMax);
    Input_PagePrint(work->bgWindowFrm, work->numberFont, work->menuWindow[5], work->page,
                    Input_ListPageNumber(work->listMax, 5));
}

static u32 Input_NationSelectMain(WorldTradeInputWork *work) {
    int pos = work->listpos;
    u32 hit;

    if (GCTX_HIDGetPressedKeys() != 0 && GCTX_HIDIsUsingTouch() == TRUE) {
        CellActor_SetVisible(work->cursorActor, TRUE);
        GCTX_HIDSetUsingTouch(FALSE);
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        return INPUT_NULL;
    }
    if (GCTX_HIDIsUsingTouch() == FALSE) {
        if (GCTX_HIDGetTypedKeys() & PAD_KEY_UP) {
            if (work->listpos != 0) {
                work->listpos--;
            } else {
                work->listpos = INPUT_NATION_BACK;
            }
        } else if (GCTX_HIDGetTypedKeys() & PAD_KEY_DOWN) {
            if (work->listpos != INPUT_NATION_BACK) {
                work->listpos++;
            } else {
                work->listpos = 0;
            }
        } else if (GCTX_HIDGetTypedKeys() & PAD_KEY_LEFT) {
            Input_NationPageRefresh(work, -1);
        } else if (GCTX_HIDGetTypedKeys() & PAD_KEY_RIGHT) {
            Input_NationPageRefresh(work, 1);
        }
    }
    if (pos != work->listpos) {
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        WorldTrade_CellActor_PositionChange(work->cursorActor, sNationCursorPosition[work->listpos][0],
                                            sNationCursorPosition[work->listpos][1]);
        if (work->listpos == INPUT_NATION_BACK) {
            CellActor_SetSequence(work->cursorActor, 5);
        } else {
            CellActor_SetSequence(work->cursorActor, 7);
        }
    }

    hit = Input_TouchPanelFunction(work, INPUT_MODE_NATION);
    if (hit != (u32)TOUCH_RECT_NONE) {
        if (hit < 6) {
            WorldTrade_CellActor_PositionChange(work->cursorActor, sNationCursorPosition[hit][0],
                                                sNationCursorPosition[hit][1]);
            if (hit == INPUT_NATION_BACK) {
                CellActor_SetSequence(work->cursorActor, 5);
            } else {
                work->listpos = hit;
                CellActor_SetSequence(work->cursorActor, 7);
            }
        }
        hit = Input_NationDecideFunction(work, hit);
        if (hit == INPUT_NULL && GCTX_HIDIsUsingTouch() == FALSE) {
            CellActor_SetVisible(work->cursorActor, FALSE);
        }
        GCTX_HIDSetUsingTouch(TRUE);
        return hit;
    }

    if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_A) {
        return Input_NationDecideFunction(work, work->listpos);
    }
    if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_B) {
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        WorldTrade_CellActor_PositionChange(work->cursorActor, 192, 136);
        CellActor_SetSequence(work->cursorActor, 5);
        return INPUT_CANCEL;
    }
    return INPUT_NULL;
}

static void Input_HeadWord1Init(WorldTradeInputWork *work, int type, int x) {
    int i;
    StringBuf *str;
    u16 color;

    BGWindowFrame_LoadScreen(work->bgWindowFrm, 0, ARCID_WORLDTRADE, type == INPUT_MODE_NATION_HEAD1 ? 0x1b : 0x1c,
                             TRUE);
    BGWindowFrame_GetScreen(work->bgWindowFrm, 0);
    Input_SelectBmpWindowAdd(work, type);
    Input_TouchPrint(work->bgWindowFrm, work->messageManager, work->menuWindow[14], 0x4a, &work->print);
    MI_CpuFill8(work->seeCheck, 1, sizeof(work->seeCheck));
    for (i = 0; i < 9; i++) {
        str = GFL_MessageDataLoadStringBufferNew(work->messageManager, i + 0x74);
        if (type == INPUT_MODE_HEADWORD_1) {
            if (Input_PokemonSeeCountCategory(work, i) == TRUE) {
                color = INPUT_COLOR_NORMAL;
                work->seeCheck[i] = 1;
            } else {
                color = INPUT_COLOR_GRAY;
                work->seeCheck[i] = 0;
            }
        } else {
            if (Input_NationCountCategory(work, i) == TRUE) {
                color = INPUT_COLOR_NORMAL;
                work->seeCheck[i] = 1;
            } else {
                color = INPUT_COLOR_GRAY;
                work->seeCheck[i] = 0;
            }
        }
        Input_PrintString(work->bgWindowFrm, work->menuWindow[i], str, 2, color, &work->print);
        GFL_StringBufFree(str);
    }
    if (type == INPUT_MODE_NATION_HEAD1) {
        str = GFL_MessageDataLoadStringBufferNew(work->messageManager, 0xbc);
        Input_PrintString(work->bgWindowFrm, work->menuWindow[15], str, 2, INPUT_COLOR_NORMAL, &work->print);
        GFL_StringBufFree(str);
    }
    BGWindowFrame_Put(work->bgWindowFrm, 0, x, 0);
    BGWindowFrame_Show(work->bgWindowFrm, 0);
}

static void Input_SexSelectInit(WorldTradeInputWork *work) {
    int i;
    StringBuf *str;

    BGWindowFrame_LoadScreen(work->bgWindowFrm, 0, ARCID_WORLDTRADE, 0x19, TRUE);
    BGWindowFrame_GetScreen(work->bgWindowFrm, 0);
    Input_SelectBmpWindowAdd(work, INPUT_MODE_SEX);
    for (i = 0; i < 3; i++) {
        str = GFL_MessageDataLoadStringBufferNew(work->messageManager, i + 0x82);
        Input_PrintString(work->bgWindowFrm, work->menuWindow[i], str, 2, INPUT_COLOR_NORMAL, &work->print);
        GFL_StringBufFree(str);
    }
    Input_TouchPrint(work->bgWindowFrm, work->messageManager, work->menuWindow[14], 0x4a, &work->print);
    BGWindowFrame_Put(work->bgWindowFrm, 0, 32, 0);
    BGWindowFrame_Show(work->bgWindowFrm, 0);
    BGWindowFrame_StartMove(work->bgWindowFrm, 0, -4, 0, 4);
}

static void Input_LevelSelectInit(WorldTradeInputWork *work) {
    BGWindowFrame_LoadScreen(work->bgWindowFrm, 0, ARCID_WORLDTRADE, 0x1d, TRUE);
    BGWindowFrame_GetScreen(work->bgWindowFrm, 0);
    Input_SelectBmpWindowAdd(work, INPUT_MODE_LEVEL);
    if (work->situation == INPUT_SITUATION_SEARCH) {
        work->listMax = WorldTrade_LevelListAdd(&work->nameList, work->messageManager, LEVEL_PRINT_TABLE_SEARCH);
    } else if (work->situation == INPUT_SITUATION_DEPOSIT) {
        work->listMax = WorldTrade_LevelListAdd(&work->nameList, work->messageManager, LEVEL_PRINT_TABLE_DEPOSIT);
    }
    Input_PokemonNameListPrint(work, 0, work->listMax);
    work->page = 0;
    Input_PagePrint(work->bgWindowFrm, work->numberFont, work->menuWindow[4], work->page,
                    Input_ListPageNumber(work->listMax, 4));
    Input_TouchPrint(work->bgWindowFrm, work->messageManager, work->menuWindow[14], 0x4a, &work->print);
    BGWindowFrame_Put(work->bgWindowFrm, 0, 32, 0);
    CellActor_SetSequence(work->cursorActor, 6);
    work->listposBackupX = 0;
    work->listpos = 0;
    WorldTrade_CellActor_PositionChange(work->cursorActor, sNameCursorPosition[work->listpos][0],
                                        sNameCursorPosition[work->listpos][1]);
    BGWindowFrame_Show(work->bgWindowFrm, 0);
    BGWindowFrame_StartMove(work->bgWindowFrm, 0, -4, 0, 4);
    work->seq = WI_SEQUENCE_LEVEL_MAIN;
}

static void Input_PrintString(BGWindowFrame *frm, BmpWindow *win, StringBuf *str, int x, u16 color,
                              WorldTradePrint *print) {
    WorldTrade_PrintColor(win, 0, str, x, 0, 0, color, print);
    BmpWindow_FlushChar(win);
    BGWindowFrame_WriteBmpWindow(frm, 0, win);
}

static u32 Input_SequenceNone(WorldTradeInputWork *work) {
    return INPUT_NULL;
}

static u32 Input_SequenceWindowIn(WorldTradeInputWork *work) {
    if (BGWindowFrame_IsMoving(work->bgWindowFrm, 0) == FALSE) {
        if (GCTX_HIDIsUsingTouch() == TRUE) {
            CellActor_SetVisible(work->cursorActor, FALSE);
        } else {
            CellActor_SetVisible(work->cursorActor, TRUE);
        }
        if (work->type == INPUT_MODE_LEVEL) {
            CellActor_SetAutoAnim(work->arrowActor[0], FALSE);
            CellActor_SetAutoAnim(work->arrowActor[1], FALSE);
            CellActor_SetSequence(work->arrowActor[0], 38);
            CellActor_SetSequence(work->arrowActor[1], 39);
            WorldTrade_CellActor_PositionChange(work->arrowActor[0], 228, 120);
            WorldTrade_CellActor_PositionChange(work->arrowActor[1], 154, 120);
            CellActor_SetVisible(work->arrowActor[0], TRUE);
            CellActor_SetVisible(work->arrowActor[1], TRUE);
        }
        work->seq = work->next;
    }
    return INPUT_NULL;
}

static u32 Input_SequenceWindowWait(WorldTradeInputWork *work) {
    if (BGWindowFrame_IsMoving(work->bgWindowFrm, 0) == FALSE) {
        work->seq = work->next;
    }
    return INPUT_NULL;
}

static u32 Input_SequenceWindowOut(WorldTradeInputWork *work) {
    if (CellActor_IsAnimActive(work->cursorActor)) {
        return INPUT_NULL;
    }
    CellActor_SetVisible(work->cursorActor, FALSE);
    CellActor_SetVisible(work->arrowActor[0], FALSE);
    CellActor_SetVisible(work->arrowActor[1], FALSE);
    if (work->type == INPUT_MODE_NATION && work->next == WI_SEQUENCE_NATION_CANCEL_EXIT) {
        BGWindowFrame_StartMove(work->bgWindowFrm, 0, 6, 0, 6);
    } else {
        BGWindowFrame_StartMove(work->bgWindowFrm, 0, 4, 0, 4);
    }
    work->seq = WI_SEQUENCE_WINOFF;
    return INPUT_NULL;
}

static u32 Input_SequenceWindowOff(WorldTradeInputWork *work) {
    if (BGWindowFrame_IsMoving(work->bgWindowFrm, 0) == FALSE) {
        BGWindowFrame_Hide(work->bgWindowFrm, 0);
        work->seq = work->next;
    }
    return INPUT_NULL;
}

static u32 Input_SequenceWindowOutAll(WorldTradeInputWork *work) {
    if (CellActor_IsAnimActive(work->cursorActor)) {
        return INPUT_NULL;
    }
    CellActor_SetVisible(work->cursorActor, FALSE);
    CellActor_SetVisible(work->arrowActor[0], FALSE);
    CellActor_SetVisible(work->arrowActor[1], FALSE);
    BGWindowFrame_StartMove(work->bgWindowFrm, 0, 4, 0, 4);
    work->seq = WI_SEQUENCE_WINWAIT;
    return INPUT_NULL;
}

static u32 Input_SequenceHead1Init(WorldTradeInputWork *work) {
    Input_HeadWord1Init(work, INPUT_MODE_HEADWORD_1, 32);
    CellActor_SetSequence(work->cursorActor, 18);
    WorldTrade_CellActor_PositionChange(work->cursorActor, 144, 40);
    BGWindowFrame_StartMove(work->bgWindowFrm, 0, -4, 0, 4);
    work->seq = WI_SEQUENCE_WININ;
    work->next = WI_SEQUENCE_HEAD1_MAIN;
    work->head1 = -1;
    return INPUT_NULL;
}

static u32 Input_SequenceHead1Main(WorldTradeInputWork *work) {
    u32 ret = Input_WordHeadSelectMain(work, work->seeCheck);

    if (ret != INPUT_CANCEL) {
        if (ret <= 8) {
            CellActor_SetVisible(work->cursorActor, TRUE);
            CellActor_SetSequence(work->cursorActor, 19);
            work->seq = WI_SEQUENCE_HEAD1_EXIT;
            work->head1 = ret;
        }
    } else {
        CellActor_SetVisible(work->cursorActor, TRUE);
        CellActor_SetSequence(work->cursorActor, CellActor_GetSequence(work->cursorActor) + 9);
        work->seq = WI_SEQUENCE_WINOUT;
        work->next = WI_SEQUENCE_HEAD1_EXIT;
        work->head1 = -1;
    }
    return INPUT_NULL;
}

static u32 Input_SequenceHead1Exit(WorldTradeInputWork *work) {
    if (CellActor_IsAnimActive(work->cursorActor)) {
        return INPUT_NULL;
    }
    Input_SelectBmpWindowDel(work, INPUT_MODE_HEADWORD_1);
    CellActor_SetVisible(work->cursorActor, FALSE);
    if (work->head1 >= 0) {
        if (sHeadwordRange[work->head1].count != 1) {
            work->seq = WI_SEQUENCE_HEAD2_INIT;
        } else {
            work->head2 = 0;
            work->seq = WI_SEQUENCE_POKENAME_INIT;
        }
    } else {
        return INPUT_CANCEL;
    }
    return INPUT_NULL;
}

static u32 Input_SequenceHead1Return(WorldTradeInputWork *work) {
    int i;
    StringBuf *str;
    u16 color;

    BGWindowFrame_LoadScreen(work->bgWindowFrm, 0, ARCID_WORLDTRADE, 0x1c, TRUE);
    BGWindowFrame_GetScreen(work->bgWindowFrm, 0);
    Input_SelectBmpWindowAdd(work, INPUT_MODE_HEADWORD_1);
    Input_TouchPrint(work->bgWindowFrm, work->messageManager, work->menuWindow[14], 0x4a, &work->print);
    MI_CpuFill8(work->seeCheck, 1, sizeof(work->seeCheck));
    for (i = 0; i < 9; i++) {
        str = GFL_MessageDataLoadStringBufferNew(work->messageManager, i + 0x74);
        if (Input_PokemonSeeCountCategory(work, i) == TRUE) {
            color = INPUT_COLOR_NORMAL;
            work->seeCheck[i] = 1;
        } else {
            color = INPUT_COLOR_GRAY;
            work->seeCheck[i] = 0;
        }
        Input_PrintString(work->bgWindowFrm, work->menuWindow[i], str, 2, color, &work->print);
        GFL_StringBufFree(str);
    }
    BGWindowFrame_Put(work->bgWindowFrm, 0, 16, 0);
    BGWindowFrame_Show(work->bgWindowFrm, 0);
    CellActor_SetSequence(work->cursorActor, 18);
    WorldTrade_CellActor_PositionChange(work->cursorActor, (sHead1CursorPosition[work->head1][0] + 16) * 8,
                                        sHead1CursorPosition[work->head1][1] * 8);
    work->listpos = work->head1;
    CellActor_SetVisible(work->cursorActor, TRUE);
    work->seq = WI_SEQUENCE_HEAD1_MAIN;
    if (GCTX_HIDIsUsingTouch() == TRUE) {
        CellActor_SetVisible(work->cursorActor, FALSE);
    } else {
        CellActor_SetVisible(work->cursorActor, TRUE);
    }
    return INPUT_NULL;
}

static u32 Input_SequenceHead2Init(WorldTradeInputWork *work) {
    int i;
    u16 color;

    BGWindowFrame_LoadScreen(work->bgWindowFrm, 0, ARCID_WORLDTRADE, 0x1a, TRUE);
    BGWindowFrame_GetScreen(work->bgWindowFrm, 0);
    Input_SelectBmpWindowAdd(work, INPUT_MODE_HEADWORD_2);
    MI_CpuFill8(work->seeCheck, 1, sizeof(work->seeCheck));
    Input_SystemPrint(work->bgWindowFrm, work->messageManager, work->menuWindow[0], work->head1 + 0x74, 2,
                      INPUT_COLOR_NORMAL, &work->print);
    for (i = 1; i <= sHeadwordRange[work->head1].count; i++) {
        if (Input_PokemonSeeCountInitial(work, sHeadOffset[work->head1] + i - 1) > 0) {
            color = INPUT_COLOR_NORMAL;
            work->seeCheck[sHeadOffset[work->head1] + i - 1] = 1;
        } else {
            color = INPUT_COLOR_GRAY;
            work->seeCheck[sHeadOffset[work->head1] + i - 1] = 0;
        }
        Input_SystemPrint(work->bgWindowFrm, work->messageManager, work->menuWindow[i],
                          sHeadwordMessage[sHeadwordRange[work->head1].start + i - 1], 5, color, &work->print);
    }
    Input_TouchPrint(work->bgWindowFrm, work->messageManager, work->menuWindow[14], 0x4a, &work->print);
    BGWindowFrame_Put(work->bgWindowFrm, 0, 16, 0);
    CellActor_SetSequence(work->cursorActor, 4);
    if (work->head2 < 0) {
        work->listpos = 0;
    } else {
        work->listpos = work->head2;
    }
    WorldTrade_CellActor_PositionChange(work->cursorActor, (sHead1CursorPosition[work->listpos][0] + 16) * 8,
                                        sHead1CursorPosition[work->listpos][1] * 8);
    if (GCTX_HIDIsUsingTouch() == TRUE) {
        CellActor_SetVisible(work->cursorActor, FALSE);
    } else {
        CellActor_SetVisible(work->cursorActor, TRUE);
    }
    work->seq = WI_SEQUENCE_HEAD2_MAIN;
    return INPUT_NULL;
}

static u32 Input_SequenceHead2Main(WorldTradeInputWork *work) {
    u32 ret = Input_WordHead2SelectMain(work, work->seeCheck);

    switch (ret) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
        CellActor_SetVisible(work->cursorActor, TRUE);
        CellActor_SetSequence(work->cursorActor, CellActor_GetSequence(work->cursorActor) + 9);
        work->seq = WI_SEQUENCE_HEAD2_EXIT;
        work->head2 = ret;
        break;
    case INPUT_CANCEL:
        CellActor_SetVisible(work->cursorActor, TRUE);
        CellActor_SetSequence(work->cursorActor, CellActor_GetSequence(work->cursorActor) + 9);
        work->seq = WI_SEQUENCE_HEAD2_EXIT;
        work->head2 = -1;
        break;
    }
    return INPUT_NULL;
}

static u32 Input_SequenceHead2Exit(WorldTradeInputWork *work) {
    if (CellActor_IsAnimActive(work->cursorActor)) {
        return INPUT_NULL;
    }
    CellActor_SetVisible(work->cursorActor, FALSE);
    Input_SelectBmpWindowDel(work, INPUT_MODE_HEADWORD_2);
    if (work->head2 >= 0) {
        work->seq = WI_SEQUENCE_POKENAME_INIT;
    } else {
        work->seq = WI_SEQUENCE_HEAD1_RETURN;
    }
    return INPUT_NULL;
}

static u32 Input_SequenceHead2Return(WorldTradeInputWork *work) {
    if (GCTX_HIDIsUsingTouch() == TRUE) {
        CellActor_SetVisible(work->cursorActor, FALSE);
    } else {
        CellActor_SetVisible(work->cursorActor, TRUE);
    }
    work->seq = WI_SEQUENCE_HEAD2_INIT;
    return INPUT_NULL;
}

static int Input_PokemonNameCountSeen(u8 *sinnoh, PokemonDexSave *dex, int num, u16 *sortList, int start, int end) {
    int i;
    int count = 0;

    for (i = start; i < end; i++) {
        if (PokemonDex_IsSeen(dex, sortList[i])) {
            count++;
        }
    }
    return count;
}

static int Input_PokemonNameListMake(ListMenuOption **menuList, MessageData *monsNameManager,
                                     MessageData *messageManager, u8 *sinnoh, int head, PokemonDexSave *dex) {
    int i;
    int num;
    int start;
    int end;
    int count;
    u16 *sortList = WorldTrade_PokedexSortDataGet(HEAPID_WORLD_TRADE, 0, &num);

    WorldTrade_HeadwordRangeGet(head, &start, &end);
    num = end - start;
    count = Input_PokemonNameCountSeen(sinnoh, dex, num, sortList, start, end);
    *menuList = ListMenuCore_CreateOptionList(count + 1, HEAPID_WORLD_TRADE);
    for (i = start; i < end; i++) {
        if (PokemonDex_IsSeen(dex, sortList[i])) {
            ListMenuCore_AppendMessageOption(*menuList, monsNameManager, sortList[i], sortList[i], HEAPID_WORLD_TRADE);
        }
    }
    GFL_HeapFree(sortList);
    return count;
}

static void Input_PokemonNameListPrint(WorldTradeInputWork *work, int page, int max) {
    int i;

    for (i = 0; i < 4; i++) {
        GFL_BitmapFill(BmpWindow_GetBitmap(work->menuWindow[i]), 10);
        if (i + page * 4 < max) {
            Input_PrintString(work->bgWindowFrm, work->menuWindow[i], work->nameList[i + page * 4].text, 0,
                              INPUT_COLOR_NORMAL, &work->print);
        } else {
            BmpWindow_FlushChar(work->menuWindow[i]);
            BGWindowFrame_WriteBmpWindow(work->bgWindowFrm, 0, work->menuWindow[i]);
        }
    }
}

static void Input_NationListPrint(WorldTradeInputWork *work, int page, int max) {
    int i;

    for (i = 0; i < 5; i++) {
        GFL_BitmapFill(BmpWindow_GetBitmap(work->menuWindow[i]), 10);
        if (i + page * 5 < max) {
            Input_PrintString(work->bgWindowFrm, work->menuWindow[i], work->nameList[i + page * 5].text, 0,
                              INPUT_COLOR_NORMAL, &work->print);
        } else {
            BmpWindow_FlushChar(work->menuWindow[i]);
            BGWindowFrame_WriteBmpWindow(work->bgWindowFrm, 0, work->menuWindow[i]);
        }
    }
}

static u32 Input_SequencePokemonNameInit(WorldTradeInputWork *work) {
    u8 pageMax;

    BGWindowFrame_LoadScreen(work->bgWindowFrm, 0, ARCID_WORLDTRADE, 0x1d, TRUE);
    BGWindowFrame_GetScreen(work->bgWindowFrm, 0);
    Input_SelectBmpWindowAdd(work, INPUT_MODE_POKEMON_NAME);
    work->listMax = Input_PokemonNameListMake(&work->nameList, work->monsNameManager, work->messageManager,
                                              work->sinnohTable, work->head2 + sHeadOffset[work->head1], work->dex);
    work->page = 0;
    Input_PokemonNameListPrint(work, 0, work->listMax);
    pageMax = Input_ListPageNumber(work->listMax, 4);
    Input_PagePrint(work->bgWindowFrm, work->numberFont, work->menuWindow[4], work->page, pageMax);
    Input_TouchPrint(work->bgWindowFrm, work->messageManager, work->menuWindow[14], 0x4a, &work->print);
    BGWindowFrame_Put(work->bgWindowFrm, 0, 16, 0);
    CellActor_SetSequence(work->cursorActor, 6);
    work->listpos = 0;
    WorldTrade_CellActor_PositionChange(work->cursorActor, sNameCursorPosition[work->listpos][0],
                                        sNameCursorPosition[work->listpos][1]);
    WorldTrade_CellActor_PositionChange(work->arrowActor[0], 228, 120);
    WorldTrade_CellActor_PositionChange(work->arrowActor[1], 154, 120);
    if (GCTX_HIDIsUsingTouch() == TRUE) {
        CellActor_SetVisible(work->cursorActor, FALSE);
    } else {
        CellActor_SetVisible(work->cursorActor, TRUE);
    }
    if (pageMax == 1) {
        CellActor_SetSequence(work->arrowActor[0], 61);
        CellActor_SetSequence(work->arrowActor[1], 62);
    } else {
        CellActor_SetSequence(work->arrowActor[0], 38);
        CellActor_SetSequence(work->arrowActor[1], 39);
    }
    CellActor_SetAutoAnim(work->arrowActor[0], FALSE);
    CellActor_SetAutoAnim(work->arrowActor[1], FALSE);
    CellActor_SetVisible(work->arrowActor[0], TRUE);
    CellActor_SetVisible(work->arrowActor[1], TRUE);
    work->seq = WI_SEQUENCE_POKENAME_MAIN;
    return INPUT_NULL;
}

static u32 Input_SequencePokemonNameMain(WorldTradeInputWork *work) {
    u32 ret = Input_PokemonNameSelectMain(work);

    switch (ret) {
    case INPUT_CANCEL:
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        CellActor_SetVisible(work->cursorActor, TRUE);
        CellActor_SetSequence(work->cursorActor, CellActor_GetSequence(work->cursorActor) + 9);
        work->seq = WI_SEQUENCE_POKENAME_CANCEL_EXIT;
        work->pokemon = -1;
        break;
    case INPUT_NULL:
        break;
    default:
        CellActor_SetVisible(work->cursorActor, TRUE);
        CellActor_SetSequence(work->cursorActor, CellActor_GetSequence(work->cursorActor) + 9);
        work->seq = WI_SEQUENCE_WINOUT;
        work->next = WI_SEQUENCE_POKENAME_EXIT;
        work->pokemon = ret;
        break;
    }
    return INPUT_NULL;
}

static u32 Input_SequencePokemonNameCancelExit(WorldTradeInputWork *work) {
    if (CellActor_IsAnimActive(work->cursorActor)) {
        return INPUT_NULL;
    }
    CellActor_SetVisible(work->cursorActor, FALSE);
    CellActor_SetVisible(work->arrowActor[0], FALSE);
    CellActor_SetVisible(work->arrowActor[1], FALSE);
    Input_SelectBmpWindowDel(work, INPUT_MODE_POKEMON_NAME);
    ListMenuCore_FreeOptionList(work->nameList);
    if (sHeadwordRange[work->head1].count != 1) {
        work->seq = WI_SEQUENCE_HEAD2_RETURN;
    } else {
        work->seq = WI_SEQUENCE_HEAD1_RETURN;
    }
    return INPUT_NULL;
}

static u32 Input_SequencePokemonNameExit(WorldTradeInputWork *work) {
    if (CellActor_IsAnimActive(work->cursorActor)) {
        return INPUT_NULL;
    }
    CellActor_SetVisible(work->cursorActor, FALSE);
    Input_SelectBmpWindowDel(work, INPUT_MODE_POKEMON_NAME);
    ListMenuCore_FreeOptionList(work->nameList);
    return work->pokemon;
}

static u32 Input_SequenceNationHead1Init(WorldTradeInputWork *work) {
    Input_HeadWord1Init(work, INPUT_MODE_NATION_HEAD1, 32);
    CellActor_SetSequence(work->cursorActor, 18);
    BGWindowFrame_StartMove(work->bgWindowFrm, 0, -4, 0, 4);
    work->seq = WI_SEQUENCE_WININ;
    work->next = WI_SEQUENCE_NATION_HEAD1_MAIN;
    work->listpos = INPUT_NATION_ANY;
    work->head1 = -1;
    WorldTrade_CellActor_PositionChange(work->cursorActor, (sNationHead1CursorPosition[work->listpos][0] + 16) * 8,
                                        sNationHead1CursorPosition[work->listpos][1] * 8);
    CellActor_SetSequence(work->cursorActor, 6);
    return INPUT_NULL;
}

static u32 Input_SequenceNationHead1Main(WorldTradeInputWork *work) {
    u32 ret = Input_NationHead1SelectMain(work, work->seeCheck);

    switch (ret) {
    case INPUT_CANCEL:
        CellActor_SetVisible(work->cursorActor, TRUE);
        CellActor_SetSequence(work->cursorActor, CellActor_GetSequence(work->cursorActor) + 9);
        work->seq = WI_SEQUENCE_WINOUT;
        work->next = WI_SEQUENCE_NATION_HEAD1_EXIT;
        work->head1 = -1;
        break;
    case INPUT_NATION_ANY:
        CellActor_SetVisible(work->cursorActor, TRUE);
        CellActor_SetSequence(work->cursorActor, CellActor_GetSequence(work->cursorActor) + 9);
        work->seq = WI_SEQUENCE_WINOUT;
        work->next = WI_SEQUENCE_NATION_HEAD1_EXIT;
        work->head1 = -2;
        break;
    case INPUT_NULL:
        break;
    default:
        CellActor_SetVisible(work->cursorActor, TRUE);
        CellActor_SetSequence(work->cursorActor, 19);
        work->head1 = ret;
        work->seq = WI_SEQUENCE_NATION_HEAD1_EXIT;
        break;
    }
    return INPUT_NULL;
}

static u32 Input_SequenceNationHead1Exit(WorldTradeInputWork *work) {
    if (CellActor_IsAnimActive(work->cursorActor)) {
        return INPUT_NULL;
    }
    CellActor_SetVisible(work->cursorActor, FALSE);
    Input_SelectBmpWindowDel(work, INPUT_MODE_NATION_HEAD1);
    if (work->head1 < 0) {
        if (work->head1 == -1) {
            return INPUT_CANCEL;
        }
        // Any country
        if (work->head1 == -2) {
            return 0;
        }
    } else if (sHeadwordRange[work->head1].count != 1) {
        work->seq = WI_SEQUENCE_NATION_HEAD2_INIT;
    } else {
        // Only one initial: straight to the countries
        work->head2 = 0;
        BGWindowFrame_StartMove(work->bgWindowFrm, 0, -4, 0, 3);
        if (work->searchCursorActor != NULL) {
            CellActor_SetVisible(work->searchCursorActor, FALSE);
        }
        CellActor_SetSequence(work->cursorActor, 7);
        work->seq = WI_SEQUENCE_WINWAIT;
        BGWindowFrame_LoadScreen(work->bgWindowFrm, 0, ARCID_WORLDTRADE, 0x18, TRUE);
        work->next = WI_SEQUENCE_NATION_INIT;
    }
    return INPUT_NULL;
}

static u32 Input_SequenceNationHead1Return(WorldTradeInputWork *work) {
    Input_HeadWord1Init(work, INPUT_MODE_NATION_HEAD1, 16);
    CellActor_SetSequence(work->cursorActor, 18);
    CellActor_SetVisible(work->cursorActor, TRUE);
    work->listpos = work->head1;
    WorldTrade_CellActor_PositionChange(work->cursorActor, (sNationHead1CursorPosition[work->listpos][0] + 16) * 8,
                                        sNationHead1CursorPosition[work->listpos][1] * 8);
    if (GCTX_HIDIsUsingTouch() == TRUE) {
        CellActor_SetVisible(work->cursorActor, FALSE);
    } else {
        CellActor_SetVisible(work->cursorActor, TRUE);
    }
    work->seq = WI_SEQUENCE_NATION_HEAD1_MAIN;
    return INPUT_NULL;
}

static u32 Input_SequenceNationHead2Init(WorldTradeInputWork *work) {
    int i;
    u16 color;

    BGWindowFrame_LoadScreen(work->bgWindowFrm, 0, ARCID_WORLDTRADE, 0x1a, TRUE);
    BGWindowFrame_GetScreen(work->bgWindowFrm, 0);
    Input_SelectBmpWindowAdd(work, INPUT_MODE_HEADWORD_2);
    MI_CpuFill8(work->seeCheck, 1, sizeof(work->seeCheck));
    Input_SystemPrint(work->bgWindowFrm, work->messageManager, work->menuWindow[0], work->head1 + 0x74, 2,
                      INPUT_COLOR_NORMAL, &work->print);
    for (i = 1; i < 4; i++) {
        if (Input_NationCountInitial(work, sHeadOffset[work->head1] + i - 1) > 0) {
            color = INPUT_COLOR_NORMAL;
            work->seeCheck[sHeadOffset[work->head1] + i - 1] = 1;
        } else {
            color = INPUT_COLOR_GRAY;
            work->seeCheck[sHeadOffset[work->head1] + i - 1] = 0;
        }
        Input_SystemPrint(work->bgWindowFrm, work->messageManager, work->menuWindow[i],
                          sHeadwordMessage[sHeadwordRange[work->head1].start + i - 1], 5, color, &work->print);
    }
    Input_TouchPrint(work->bgWindowFrm, work->messageManager, work->menuWindow[14], 0x4a, &work->print);
    BGWindowFrame_Put(work->bgWindowFrm, 0, 16, 0);
    CellActor_SetSequence(work->cursorActor, 4);
    if (work->head2 < 0) {
        work->listpos = 0;
    } else {
        work->listpos = work->head2;
    }
    WorldTrade_CellActor_PositionChange(work->cursorActor, (sHead1CursorPosition[work->listpos][0] + 16) * 8,
                                        sHead1CursorPosition[work->listpos][1] * 8);
    if (GCTX_HIDIsUsingTouch() == TRUE) {
        CellActor_SetVisible(work->cursorActor, FALSE);
    } else {
        CellActor_SetVisible(work->cursorActor, TRUE);
    }
    if (work->searchCursorActor != NULL) {
        CellActor_SetVisible(work->searchCursorActor, TRUE);
    }
    work->seq = WI_SEQUENCE_NATION_HEAD2_MAIN;
    return INPUT_NULL;
}

static u32 Input_SequenceNationHead2Main(WorldTradeInputWork *work) {
    u32 ret = Input_WordHead2SelectMain(work, work->seeCheck);

    switch (ret) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
        CellActor_SetVisible(work->cursorActor, TRUE);
        CellActor_SetSequence(work->cursorActor, CellActor_GetSequence(work->cursorActor) + 9);
        work->seq = WI_SEQUENCE_NATION_HEAD2_EXIT;
        work->head2 = ret;
        break;
    case INPUT_CANCEL:
        CellActor_SetVisible(work->cursorActor, TRUE);
        CellActor_SetSequence(work->cursorActor, CellActor_GetSequence(work->cursorActor) + 9);
        work->seq = WI_SEQUENCE_NATION_HEAD2_EXIT;
        work->head2 = -1;
        break;
    }
    return INPUT_NULL;
}

static u32 Input_SequenceNationHead2Exit(WorldTradeInputWork *work) {
    if (CellActor_IsAnimActive(work->cursorActor)) {
        return INPUT_NULL;
    }
    CellActor_SetVisible(work->cursorActor, FALSE);
    Input_SelectBmpWindowDel(work, INPUT_MODE_HEADWORD_2);
    if (work->head2 < 0) {
        work->seq = WI_SEQUENCE_NATION_HEAD1_RETURN;
    } else {
        BGWindowFrame_StartMove(work->bgWindowFrm, 0, -4, 0, 3);
        if (work->searchCursorActor != NULL) {
            CellActor_SetVisible(work->searchCursorActor, FALSE);
        }
        CellActor_SetSequence(work->cursorActor, 7);
        work->seq = WI_SEQUENCE_WINWAIT;
        BGWindowFrame_LoadScreen(work->bgWindowFrm, 0, ARCID_WORLDTRADE, 0x18, TRUE);
        work->next = WI_SEQUENCE_NATION_INIT;
    }
    return INPUT_NULL;
}

static u32 Input_SequenceNationHead2Return(WorldTradeInputWork *work) {
    work->seq = WI_SEQUENCE_NATION_HEAD2_INIT;
    work->listpos = work->head2;
    if (GCTX_HIDIsUsingTouch() == TRUE) {
        CellActor_SetVisible(work->cursorActor, FALSE);
    } else {
        CellActor_SetVisible(work->cursorActor, TRUE);
    }
    return INPUT_NULL;
}

static u32 Input_SequenceNationInit(WorldTradeInputWork *work) {
    u8 pageMax;

    BGWindowFrame_LoadScreen(work->bgWindowFrm, 0, ARCID_WORLDTRADE, 0x18, TRUE);
    Input_SelectBmpWindowAdd(work, INPUT_MODE_NATION);
    work->listMax = WorldTrade_NationSortListMake(&work->nameList, work->countryNameManager,
                                                  work->head2 + sHeadOffset[work->head1]);
    Input_NationListPrint(work, 0, work->listMax);
    work->page = 0;
    pageMax = Input_ListPageNumber(work->listMax, 5);
    Input_PagePrint(work->bgWindowFrm, work->numberFont, work->menuWindow[5], work->page, pageMax);
    Input_TouchPrint(work->bgWindowFrm, work->messageManager, work->menuWindow[14], 0x4a, &work->print);
    BGWindowFrame_Put(work->bgWindowFrm, 0, 1, 0);
    work->listpos = 0;
    WorldTrade_CellActor_PositionChange(work->cursorActor, sNationCursorPosition[work->listpos][0],
                                        sNationCursorPosition[work->listpos][1]);
    WorldTrade_CellActor_PositionChange(work->arrowActor[0], 176, 136);
    WorldTrade_CellActor_PositionChange(work->arrowActor[1], 88, 136);
    if (GCTX_HIDIsUsingTouch() == TRUE) {
        CellActor_SetVisible(work->cursorActor, FALSE);
    } else {
        CellActor_SetVisible(work->cursorActor, TRUE);
    }
    if (pageMax == 1) {
        CellActor_SetSequence(work->arrowActor[0], 61);
        CellActor_SetSequence(work->arrowActor[1], 62);
    } else {
        CellActor_SetSequence(work->arrowActor[0], 38);
        CellActor_SetSequence(work->arrowActor[1], 39);
    }
    CellActor_SetAutoAnim(work->arrowActor[0], FALSE);
    CellActor_SetAutoAnim(work->arrowActor[1], FALSE);
    CellActor_SetVisible(work->arrowActor[0], TRUE);
    CellActor_SetVisible(work->arrowActor[1], TRUE);
    work->seq = WI_SEQUENCE_NATION_MAIN;
    return INPUT_NULL;
}

static u32 Input_SequenceNationMain(WorldTradeInputWork *work) {
    u32 ret = Input_NationSelectMain(work);

    switch (ret) {
    case INPUT_CANCEL:
        CellActor_SetVisible(work->cursorActor, TRUE);
        CellActor_SetSequence(work->cursorActor, CellActor_GetSequence(work->cursorActor) + 9);
        BGWindowFrame_LoadScreen(work->bgWindowFrm, 0, ARCID_WORLDTRADE, 0x18, TRUE);
        work->seq = WI_SEQUENCE_WINOUT_ALL;
        work->next = WI_SEQUENCE_NATION_CANCEL_EXIT;
        break;
    case INPUT_NULL:
        break;
    default:
        CellActor_SetVisible(work->cursorActor, TRUE);
        CellActor_SetSequence(work->cursorActor, CellActor_GetSequence(work->cursorActor) + 9);
        work->seq = WI_SEQUENCE_WINOUT;
        work->next = WI_SEQUENCE_NATION_EXIT;
        work->nation = ret;
        break;
    }
    return INPUT_NULL;
}

static u32 Input_SequenceNationCancelExit(WorldTradeInputWork *work) {
    if (CellActor_IsAnimActive(work->cursorActor)) {
        return INPUT_NULL;
    }
    CellActor_SetVisible(work->cursorActor, FALSE);
    CellActor_SetVisible(work->arrowActor[0], FALSE);
    CellActor_SetVisible(work->arrowActor[1], FALSE);
    Input_SelectBmpWindowDel(work, INPUT_MODE_NATION);
    ListMenuCore_FreeOptionList(work->nameList);
    if (sHeadwordRange[work->head1].count != 1) {
        work->seq = WI_SEQUENCE_NATION_HEAD2_RETURN;
    } else {
        work->seq = WI_SEQUENCE_NATION_HEAD1_RETURN;
    }
    return INPUT_NULL;
}

static u32 Input_SequenceNationExit(WorldTradeInputWork *work) {
    if (CellActor_IsAnimActive(work->cursorActor)) {
        return INPUT_NULL;
    }
    CellActor_SetVisible(work->cursorActor, FALSE);
    CellActor_SetVisible(work->arrowActor[0], FALSE);
    CellActor_SetVisible(work->arrowActor[1], FALSE);
    Input_SelectBmpWindowDel(work, INPUT_MODE_NATION);
    ListMenuCore_FreeOptionList(work->nameList);
    return work->nation;
}

static u32 Input_SequenceSexInit(WorldTradeInputWork *work) {
    work->listpos = 0;
    Input_SexSelectInit(work);
    CellActor_SetSequence(work->cursorActor, 6);
    WorldTrade_CellActor_PositionChange(work->cursorActor, sSexCursorPosition[work->listpos][0],
                                        sSexCursorPosition[work->listpos][1]);
    work->seq = WI_SEQUENCE_WININ;
    work->next = WI_SEQUENCE_SEX_MAIN;
    return INPUT_NULL;
}

static u32 Input_SequenceSexMain(WorldTradeInputWork *work) {
    u32 ret = Input_SexSelectMain(work);

    switch (ret) {
    case INPUT_CANCEL:
        CellActor_SetVisible(work->cursorActor, TRUE);
        CellActor_SetSequence(work->cursorActor, CellActor_GetSequence(work->cursorActor) + 9);
        work->seq = WI_SEQUENCE_WINOUT;
        work->next = WI_SEQUENCE_SEX_EXIT;
        work->sex = INPUT_CANCEL;
        break;
    case INPUT_NULL:
        break;
    default:
        CellActor_SetVisible(work->cursorActor, TRUE);
        CellActor_SetSequence(work->cursorActor, CellActor_GetSequence(work->cursorActor) + 9);
        work->seq = WI_SEQUENCE_WINOUT;
        work->next = WI_SEQUENCE_SEX_EXIT;
        work->sex = ret;
        break;
    }
    return INPUT_NULL;
}

static u32 Input_SequenceSexExit(WorldTradeInputWork *work) {
    if (CellActor_IsAnimActive(work->cursorActor)) {
        return INPUT_NULL;
    }
    CellActor_SetVisible(work->cursorActor, FALSE);
    Input_SelectBmpWindowDel(work, INPUT_MODE_SEX);
    return work->sex;
}

static u32 Input_SequenceLevelInit(WorldTradeInputWork *work) {
    work->listpos = 0;
    Input_LevelSelectInit(work);
    CellActor_SetSequence(work->cursorActor, 6);
    WorldTrade_CellActor_PositionChange(work->cursorActor, sLevelCursorPosition[work->listpos][0],
                                        sLevelCursorPosition[work->listpos][1]);
    work->seq = WI_SEQUENCE_WININ;
    work->next = WI_SEQUENCE_LEVEL_MAIN;
    return INPUT_NULL;
}

static u32 Input_SequenceLevelMain(WorldTradeInputWork *work) {
    u32 ret = Input_LevelSelectMain(work);

    switch (ret) {
    case INPUT_CANCEL:
        CellActor_SetVisible(work->cursorActor, TRUE);
        CellActor_SetSequence(work->cursorActor, CellActor_GetSequence(work->cursorActor) + 9);
        work->seq = WI_SEQUENCE_WINOUT;
        work->next = WI_SEQUENCE_LEVEL_EXIT;
        work->level = INPUT_CANCEL;
        break;
    case INPUT_NULL:
        break;
    default:
        CellActor_SetVisible(work->cursorActor, TRUE);
        CellActor_SetSequence(work->cursorActor, CellActor_GetSequence(work->cursorActor) + 9);
        work->seq = WI_SEQUENCE_WINOUT;
        work->next = WI_SEQUENCE_LEVEL_EXIT;
        work->level = work->nameList[ret + work->page * 4].value;
        break;
    }
    return INPUT_NULL;
}

static u32 Input_SequenceLevelExit(WorldTradeInputWork *work) {
    if (CellActor_IsAnimActive(work->cursorActor)) {
        return INPUT_NULL;
    }
    CellActor_SetVisible(work->cursorActor, FALSE);
    Input_SelectBmpWindowDel(work, INPUT_MODE_LEVEL);
    ListMenuCore_FreeOptionList(work->nameList);
    return work->level;
}

static void Input_SystemPrint(BGWindowFrame *frm, MessageData *messageManager, BmpWindow *win, int messageNumber, int x,
                              u16 color, WorldTradePrint *print) {
    StringBuf *str = GFL_MessageDataLoadStringBufferNew(messageManager, messageNumber);

    Input_PrintString(frm, win, str, x, color, print);
    GFL_StringBufFree(str);
}

static void Input_TouchPrint(BGWindowFrame *frm, MessageData *messageManager, BmpWindow *win, int messageNumber,
                             WorldTradePrint *print) {
    StringBuf *str = GFL_MessageDataLoadStringBufferNew(messageManager, messageNumber);

    WorldTrade_PrintColor(win, 0, str, 0, 0, 0, INPUT_COLOR_NORMAL, print);
    BmpWindow_FlushChar(win);
    BGWindowFrame_WriteBmpWindow(frm, 0, win);
    GFL_StringBufFree(str);
}

static void Input_PagePrint(BGWindowFrame *frm, WorldTradeNumberFont *numberFont, BmpWindow *win, int page, int max) {
    GFL_BitmapFill(BmpWindow_GetBitmap(win), 8);
    WorldTrade_NumberFontPrintNumber(numberFont, page + 1, 2, 1, win, 0, 0);
    WorldTrade_NumberFontPrintSlash(numberFont, 0, win, 16, 0);
    WorldTrade_NumberFontPrintNumber(numberFont, max, 2, 0, win, 24, 0);
    BmpWindow_FlushChar(win);
    BGWindowFrame_WriteBmpWindow(frm, 0, win);
}

static int Input_PokemonSeeCountInitial(WorldTradeInputWork *work, int initial) {
    int num;
    int start;
    int end;
    int count;
    u16 *sortList = WorldTrade_PokedexSortDataGet(HEAPID_WORLD_TRADE, 0, &num);

    WorldTrade_HeadwordRangeGet(initial, &start, &end);
    num = end - start;
    count = Input_PokemonNameCountSeen(work->sinnohTable, work->dex, num, sortList, start, end);
    GFL_HeapFree(sortList);
    return count;
}

static BOOL Input_PokemonSeeCountCategory(WorldTradeInputWork *work, int select) {
    int start = sHeadOffset[select];
    int i;

    if (sHeadwordRange[select].count > 0) {
        for (i = 0; i < sHeadwordRange[select].count; i++) {
            if (Input_PokemonSeeCountInitial(work, start + i) > 0) {
                return TRUE;
            }
        }
    } else if (Input_PokemonSeeCountInitial(work, start) > 0) {
        return TRUE;
    }
    return FALSE;
}

static int Input_NationCountInitial(WorldTradeInputWork *work, int initial) {
    int number;

    return WorldTrade_NationSortListNumberGet(initial, &number);
}

static BOOL Input_NationCountCategory(WorldTradeInputWork *work, int select) {
    int start = sHeadOffset[select];
    int i;

    if (sHeadwordRange[select].count > 0) {
        for (i = 0; i < sHeadwordRange[select].count; i++) {
            if (Input_NationCountInitial(work, start + i) > 0) {
                return TRUE;
            }
        }
    } else if (Input_NationCountInitial(work, start) > 0) {
        return TRUE;
    }
    return FALSE;
}
