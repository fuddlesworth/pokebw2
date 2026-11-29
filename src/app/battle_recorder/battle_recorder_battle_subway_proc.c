// The Battle Recorder's Battle Subway records screen: a menu of the Subway's lines on the sub screen, and the streaks
// of the chosen line with the player's Battle Points on the main screen. The name is a guess: the ROM gives none, and
// br_core.c runs it as BATTLE_RECORDER_PROCID_BTLSUBWAY

#include "types.h"
#include "app/battle_recorder/battle_recorder_battle_subway_proc.h"
#include "app/battle_recorder/battle_recorder_button.h"
#include "app/battle_recorder/battle_recorder_core.h"
#include "app/battle_recorder/battle_recorder_fade.h"
#include "app/battle_recorder/battle_recorder_proc_system.h"
#include "app/battle_recorder/battle_recorder_resource.h"
#include "app/battle_recorder/battle_recorder_util.h"
#include "constants/flags.h"
#include "constants/sound.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "system/game/game_data.h"
#include "system/game/game_event_work.h"
#include "system/save_data/save_data_battle_subway.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_bmp_oam.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_word_set.h"

// The lines of the menu, which are what the main screen shows
// Rows shared by the Single and Double Train record tables.
enum {
    BATTLE_RECORDER_BTLSUBWAY_WINS_ROW_TITLE = 0,
    BATTLE_RECORDER_BTLSUBWAY_WINS_ROW_TRAIN_NAME = 1,
    BATTLE_RECORDER_BTLSUBWAY_WINS_ROW_STREAK_LABEL = 2,
    BATTLE_RECORDER_BTLSUBWAY_WINS_ROW_STREAK_VALUE = 3,
    BATTLE_RECORDER_BTLSUBWAY_WINS_ROW_STREAK_UNIT = 4,
    BATTLE_RECORDER_BTLSUBWAY_WINS_ROW_RECORD_LABEL = 5,
    BATTLE_RECORDER_BTLSUBWAY_WINS_ROW_RECORD_VALUE = 6,
    BATTLE_RECORDER_BTLSUBWAY_WINS_ROW_RECORD_UNIT = 7,
};

// Rows of the Multi Train record table, grouped by Trainer and friend partners.
enum {
    BATTLE_RECORDER_BTLSUBWAY_MULTI_ROW_TITLE = 0,
    BATTLE_RECORDER_BTLSUBWAY_MULTI_ROW_TRAIN_NAME = 1,
    BATTLE_RECORDER_BTLSUBWAY_MULTI_ROW_TRAINER_LABEL = 2,
    BATTLE_RECORDER_BTLSUBWAY_MULTI_ROW_TRAINER_STREAK_LABEL = 3,
    BATTLE_RECORDER_BTLSUBWAY_MULTI_ROW_TRAINER_STREAK_VALUE = 4,
    BATTLE_RECORDER_BTLSUBWAY_MULTI_ROW_TRAINER_STREAK_UNIT = 5,
    BATTLE_RECORDER_BTLSUBWAY_MULTI_ROW_TRAINER_RECORD_LABEL = 6,
    BATTLE_RECORDER_BTLSUBWAY_MULTI_ROW_TRAINER_RECORD_VALUE = 7,
    BATTLE_RECORDER_BTLSUBWAY_MULTI_ROW_TRAINER_RECORD_UNIT = 8,
    BATTLE_RECORDER_BTLSUBWAY_MULTI_ROW_FRIEND_LABEL = 9,
    BATTLE_RECORDER_BTLSUBWAY_MULTI_ROW_FRIEND_STREAK_LABEL = 10,
    BATTLE_RECORDER_BTLSUBWAY_MULTI_ROW_FRIEND_STREAK_VALUE = 11,
    BATTLE_RECORDER_BTLSUBWAY_MULTI_ROW_FRIEND_STREAK_UNIT = 12,
    BATTLE_RECORDER_BTLSUBWAY_MULTI_ROW_FRIEND_RECORD_LABEL = 13,
    BATTLE_RECORDER_BTLSUBWAY_MULTI_ROW_FRIEND_RECORD_VALUE = 14,
    BATTLE_RECORDER_BTLSUBWAY_MULTI_ROW_FRIEND_RECORD_UNIT = 15,
};

// Rows of the Wi-Fi Train record table.
enum {
    BATTLE_RECORDER_BTLSUBWAY_WIFI_ROW_TITLE = 0,
    BATTLE_RECORDER_BTLSUBWAY_WIFI_ROW_TRAIN_NAME = 1,
    BATTLE_RECORDER_BTLSUBWAY_WIFI_ROW_RECORD_LABEL = 2,
    BATTLE_RECORDER_BTLSUBWAY_WIFI_ROW_RANK_LABEL = 3,
    BATTLE_RECORDER_BTLSUBWAY_WIFI_ROW_RANK_VALUE = 4,
};

// Menu-window slots; the selected page IDs start one higher.
enum {
    BATTLE_RECORDER_BTLSUBWAY_MENU_ROW_SINGLE = 0,
    BATTLE_RECORDER_BTLSUBWAY_MENU_ROW_DOUBLE = 1,
    BATTLE_RECORDER_BTLSUBWAY_MENU_ROW_MULTI = 2,
    BATTLE_RECORDER_BTLSUBWAY_MENU_ROW_WIFI = 3,
};

enum {
    BATTLE_RECORDER_BTLSUBWAY_PAGE_TOP,
    BATTLE_RECORDER_BTLSUBWAY_PAGE_SINGLE,
    BATTLE_RECORDER_BTLSUBWAY_PAGE_DOUBLE,
    BATTLE_RECORDER_BTLSUBWAY_PAGE_MULTI,
    BATTLE_RECORDER_BTLSUBWAY_PAGE_WIFI,
    BATTLE_RECORDER_BTLSUBWAY_PAGE_MAX,
};

#define BATTLE_RECORDER_BTLSUBWAY_MENU_MAX 4
#define BATTLE_RECORDER_BTLSUBWAY_MSGWIN_MAX 16
#define BATTLE_RECORDER_BTLSUBWAY_BP_DIGITS 4
#define BATTLE_RECORDER_BTLSUBWAY_STREAK_MAX 9999
#define BATTLE_RECORDER_BTLSUBWAY_PRINT_COLOR 0x3da0

// The graphics of the Battle Points, from br_res.c

// The player's Battle Points: the icon and the digits
typedef struct {
    CellActor *icon;
    CellActor *digit[BATTLE_RECORDER_BTLSUBWAY_BP_DIGITS];
} BattleRecorderBattleSubwayBp;

typedef struct {
    BmpOamSys *bmpoam;
    PrintQueue *que;
    BattleRecorderBattleSubwayBp bp;
    BrMsgWin *text;
    BrBtn *btn;
    BrMsgWin *menuWin[BATTLE_RECORDER_BTLSUBWAY_MENU_MAX];
    BrMsgWin *msgWin[BATTLE_RECORDER_BTLSUBWAY_MSGWIN_MAX];
    BrBallEffect *ballEffect;
    u32 select;
    HeapID heapId;
} BattleRecorderBattleSubwayWork;

// Where a window is, in tiles, and its message
typedef struct {
    u8 x;
    u8 y;
    u8 w;
    u8 h;
    u32 messageID;
} BattleRecorderBattleSubwayMessageWindowData;

typedef struct {
    u32 left;
    u32 top;
    u32 right;
    u32 bottom;
} BattleRecorderBattleSubwayRect;

static BOOL BattleRecorderBattleSubway_ProcInit(GameProc *proc, u32 *state, void *param, void *work);
static BOOL BattleRecorderBattleSubway_ProcExit(GameProc *proc, u32 *state, void *param, void *work);
static BOOL BattleRecorderBattleSubway_ProcMain(GameProc *proc, u32 *state, void *param, void *work);
static void BattleRecorderBattleSubway_CreateTop(BattleRecorderBattleSubwayWork *wk,
                                                 BattleRecorderBattleSubwayProcParam *p);
static void BattleRecorderBattleSubway_CreateSingle(BattleRecorderBattleSubwayWork *wk,
                                                    BattleRecorderBattleSubwayProcParam *p);
static void BattleRecorderBattleSubway_CreateDouble(BattleRecorderBattleSubwayWork *wk,
                                                    BattleRecorderBattleSubwayProcParam *p);
static void BattleRecorderBattleSubway_CreateMulti(BattleRecorderBattleSubwayWork *wk,
                                                   BattleRecorderBattleSubwayProcParam *p);
static void BattleRecorderBattleSubway_CreateWifi(BattleRecorderBattleSubwayWork *wk,
                                                  BattleRecorderBattleSubwayProcParam *p);
static void BattleRecorderBattleSubway_DeletePage(BattleRecorderBattleSubwayWork *wk,
                                                  BattleRecorderBattleSubwayProcParam *p);
static void BattleRecorderBattleSubway_CreateMenu(BattleRecorderBattleSubwayWork *wk,
                                                  BattleRecorderBattleSubwayProcParam *p);
static void BattleRecorderBattleSubway_DeleteMenu(BattleRecorderBattleSubwayWork *wk,
                                                  BattleRecorderBattleSubwayProcParam *p);
static u32 BattleRecorderBattleSubway_GetTrgMenu(BattleRecorderBattleSubwayWork *wk, u32 x, u32 y);
static BOOL BattleRecorderBattleSubway_IsSuperSingle(BSubwayScoreData *score, GameData *gameData);
static BOOL BattleRecorderBattleSubway_IsSuperDouble(BSubwayScoreData *score, GameData *gameData);
static BOOL BattleRecorderBattleSubway_IsSuperMulti(BSubwayScoreData *score, GameData *gameData);
static void BattleRecorderBattleSubwayBp_Init(BattleRecorderBattleSubwayBp *bp, CellActorUnit *unit,
                                              const BattleRecorderResourceObjData *obj, u32 value, s16 x, s16 y,
                                              HeapID heapId);
static void BattleRecorderBattleSubwayBp_Exit(BattleRecorderBattleSubwayBp *bp);
static void BattleRecorderBattleSubwayBp_SetValue(BattleRecorderBattleSubwayBp *bp, u32 value);

static const BattleRecorderBattleSubwayMessageWindowData sBattleRecorderBattleSubwayTopWins[] = {
    { 4, 6, 24, 2, 0x82 },
};

static const BattleRecorderBattleSubwayMessageWindowData
    sBattleRecorderBattleSubwayMenuWins[BATTLE_RECORDER_BTLSUBWAY_MENU_MAX] = {
        { 4, 2, 24, 2, 0x7e },
        { 4, 6, 24, 2, 0x7f },
        { 4, 10, 24, 2, 0x80 },
        { 4, 14, 24, 2, 0x81 },
    };

// clang-format off
static const BattleRecorderBattleSubwayMessageWindowData sBattleRecorderBattleSubwayWifiWins[] = {
    { 3, 3, 12, 2, 0x7c },
    { 4, 6, 24, 2, 0x90 },
    { 4, 10, 13, 2, 0x8f },
    { 21, 10, 5, 2, 0x8e },
    { 27, 10, 2, 2, 0x89 },
};

// clang-format on

const GameProcFunctions BATTLE_RECORDER_BTLSUBWAY_PROC_FUNCTIONS = {
    BattleRecorderBattleSubway_ProcInit,
    BattleRecorderBattleSubway_ProcMain,
    BattleRecorderBattleSubway_ProcExit,
};

// clang-format off
static const BattleRecorderBattleSubwayMessageWindowData sBattleRecorderBattleSubwaySingleWins[] = {
    { 3, 3, 12, 2, 0x7c },
    { 4, 6, 24, 2, 0x7e },
    { 4, 10, 7, 2, 0x87 },
    { 14, 10, 7, 2, 0x89 },
    { 21, 10, 7, 2, 0x8b },
    { 4, 14, 7, 2, 0x88 },
    { 14, 14, 7, 2, 0x89 },
    { 21, 14, 7, 2, 0x8b },
};

// clang-format on

// clang-format off
static const BattleRecorderBattleSubwayMessageWindowData sBattleRecorderBattleSubwayDoubleWins[] = {
    { 3, 3, 12, 2, 0x7c },
    { 4, 6, 24, 2, 0x7f },
    { 4, 10, 7, 2, 0x87 },
    { 14, 10, 7, 2, 0x89 },
    { 21, 10, 7, 2, 0x8b },
    { 4, 14, 7, 2, 0x88 },
    { 14, 14, 7, 2, 0x89 },
    { 21, 14, 7, 2, 0x8b },
};

// clang-format on

// The lines of the menu on the sub screen. The first, of no line, is never hit
// clang-format off
static const BattleRecorderBattleSubwayRect sBattleRecorderBattleSubwayMenuRects[BATTLE_RECORDER_BTLSUBWAY_PAGE_MAX] = {
    { 0, 0, 0, 0 },
    { 24, 8, 232, 32 },
    { 24, 40, 232, 64 },
    { 24, 72, 232, 96 },
    { 24, 104, 232, 128 },
};

// clang-format on

// clang-format off
static const BattleRecorderBattleSubwayMessageWindowData sBattleRecorderBattleSubwayMultiWins[BATTLE_RECORDER_BTLSUBWAY_MSGWIN_MAX] = {
    { 3, 3, 12, 2, 0x7c },
    { 4, 6, 24, 2, 0x80 },
    { 4, 9, 15, 2, 0x8c },
    { 4, 12, 7, 2, 0x87 },
    { 14, 12, 7, 2, 0x89 },
    { 21, 12, 7, 2, 0x8b },
    { 4, 14, 7, 2, 0x88 },
    { 14, 14, 7, 2, 0x89 },
    { 21, 14, 7, 2, 0x8b },
    { 4, 17, 15, 2, 0x8d },
    { 4, 20, 7, 2, 0x87 },
    { 14, 20, 7, 2, 0x89 },
    { 21, 20, 7, 2, 0x8b },
    { 4, 22, 7, 2, 0x88 },
    { 14, 22, 7, 2, 0x89 },
    { 21, 22, 7, 2, 0x8b },
};

// clang-format on

static BOOL BattleRecorderBattleSubway_ProcInit(GameProc *proc, u32 *state, void *param, void *work) {
    BattleRecorderBattleSubwayProcParam *p = param;
    BattleRecorderBattleSubwayWork *wk;

    wk = GFL_ProcInitSubsystem(proc, sizeof(BattleRecorderBattleSubwayWork),
                               BattleRecorderProcSystem_GetHeapID(p->procSystem));
    MI_CpuFill8(wk, 0, sizeof(BattleRecorderBattleSubwayWork));
    wk->heapId = BattleRecorderProcSystem_GetHeapID(p->procSystem);

    wk->bmpoam = BmpOam_Init(wk->heapId, p->unit);
    wk->que = PrintQueue_CreateDefault(wk->heapId);
    wk->ballEffect = BattleRecorderBallEffect_Init(p->unit, p->res, CELL_ACTOR_SURFACE_SUB, wk->heapId);
    BattleRecorderResource_LoadOBJ(p->res, BATTLE_RECORDER_RESOURCE_OBJ_BTLSUBWAY_BP, wk->heapId);

    BattleRecorderBattleSubway_CreateMenu(wk, p);
    BattleRecorderBattleSubway_CreateTop(wk, p);
    return TRUE;
}

static BOOL BattleRecorderBattleSubway_ProcExit(GameProc *proc, u32 *state, void *param, void *work) {
    BattleRecorderBattleSubwayProcParam *p = param;
    BattleRecorderBattleSubwayWork *wk = work;

    BattleRecorderBattleSubway_DeleteMenu(wk, p);
    BattleRecorderBattleSubway_DeletePage(wk, p);
    GFL_BGSystemLoadScript(4);
    GFL_BGSystemLoadScript(1);
    BattleRecorderResource_UnloadOBJ(p->res, BATTLE_RECORDER_RESOURCE_OBJ_BTLSUBWAY_BP);
    BattleRecorderBallEffect_Exit(wk->ballEffect);
    PrintQueue_Free(wk->que);
    BmpOam_Exit(wk->bmpoam);
    GFL_ProcReleaseSubsystem(proc);
    return TRUE;
}

static BOOL BattleRecorderBattleSubway_ProcMain(GameProc *proc, u32 *state, void *param, void *work) {
    enum {
        SEQUENCE_FADEIN_START,
        SEQUENCE_FADEIN_WAIT,
        SEQUENCE_MAIN,
        SEQUENCE_CHANGE_FADEOUT_START,
        SEQUENCE_CHANGE_FADEOUT_WAIT,
        SEQUENCE_CHANGE,
        SEQUENCE_CHANGE_FADEIN_WAIT,
        SEQUENCE_FADEOUT_START,
        SEQUENCE_FADEOUT_WAIT,
        SEQUENCE_END,
    };
    BattleRecorderBattleSubwayProcParam *p = param;
    BattleRecorderBattleSubwayWork *wk = work;
    int i;

    switch (*state) {
    case SEQUENCE_FADEIN_START:
        BattleRecorderFade_StartFade(p->fade, BATTLE_RECORDER_FADE_TYPE_ALPHA_BG012, BATTLE_RECORDER_FADE_DISPLAY_BOTH,
                                     BATTLE_RECORDER_FADE_DIRECTION_IN);
        *state = SEQUENCE_FADEIN_WAIT;
        break;
    case SEQUENCE_FADEIN_WAIT:
        if (BattleRecorderFade_IsEnd(p->fade)) {
            *state = SEQUENCE_MAIN;
        }
        break;
    case SEQUENCE_MAIN: {
        u32 x;
        u32 y;

        if (GFL_HIDGetTouchPressedPoint(&x, &y)) {
            wk->select = BattleRecorderBattleSubway_GetTrgMenu(wk, x, y);
            if (wk->select != BATTLE_RECORDER_BTLSUBWAY_PAGE_TOP) {
                *state = SEQUENCE_CHANGE_FADEOUT_START;
            }
            if (BattleRecorderButton_GetTrg(wk->btn, x, y)) {
                BattleRecorderPoint pos;

                pos.x = x;
                pos.y = y;
                BattleRecorderBallEffect_Start(wk->ballEffect, BATTLE_RECORDER_BALL_EFFECT_SPREAD, &pos);
                *state = SEQUENCE_FADEOUT_START;
            }
        }
        break;
    }
    case SEQUENCE_CHANGE_FADEOUT_START:
        BattleRecorderFade_StartFade(p->fade, BATTLE_RECORDER_FADE_TYPE_ALPHA_BG012, BATTLE_RECORDER_FADE_DISPLAY_MAIN,
                                     BATTLE_RECORDER_FADE_DIRECTION_OUT);
        (*state)++;
        break;
    case SEQUENCE_CHANGE_FADEOUT_WAIT:
        if (BattleRecorderFade_IsEnd(p->fade)) {
            (*state)++;
        }
        break;
    case SEQUENCE_CHANGE:
        BattleRecorderBattleSubway_DeletePage(wk, p);
        switch (wk->select) {
        case BATTLE_RECORDER_BTLSUBWAY_PAGE_SINGLE:
            BattleRecorderBattleSubway_CreateSingle(wk, p);
            break;
        case BATTLE_RECORDER_BTLSUBWAY_PAGE_DOUBLE:
            BattleRecorderBattleSubway_CreateDouble(wk, p);
            break;
        case BATTLE_RECORDER_BTLSUBWAY_PAGE_MULTI:
            BattleRecorderBattleSubway_CreateMulti(wk, p);
            break;
        case BATTLE_RECORDER_BTLSUBWAY_PAGE_WIFI:
            BattleRecorderBattleSubway_CreateWifi(wk, p);
            break;
        }
        BattleRecorderFade_StartFade(p->fade, BATTLE_RECORDER_FADE_TYPE_ALPHA_BG012, BATTLE_RECORDER_FADE_DISPLAY_MAIN,
                                     BATTLE_RECORDER_FADE_DIRECTION_IN);
        (*state)++;
        break;
    case SEQUENCE_CHANGE_FADEIN_WAIT:
        if (BattleRecorderFade_IsEnd(p->fade)) {
            *state = SEQUENCE_MAIN;
        }
        break;
    case SEQUENCE_FADEOUT_START:
        BattleRecorderFade_StartFade(p->fade, BATTLE_RECORDER_FADE_TYPE_ALPHA_BG012, BATTLE_RECORDER_FADE_DISPLAY_BOTH,
                                     BATTLE_RECORDER_FADE_DIRECTION_OUT);
        *state = SEQUENCE_FADEOUT_WAIT;
        break;
    case SEQUENCE_FADEOUT_WAIT:
        if (BattleRecorderFade_IsEnd(p->fade)) {
            *state = SEQUENCE_END;
        }
        break;
    case SEQUENCE_END:
        BattleRecorderProcSystem_Pop(p->procSystem);
        return TRUE;
    }

    for (i = 0; i < BATTLE_RECORDER_BTLSUBWAY_MENU_MAX; i++) {
        if (wk->menuWin[i] != NULL) {
            BattleRecorderMessageWindow_Main(wk->menuWin[i]);
        }
    }
    for (i = 0; i < BATTLE_RECORDER_BTLSUBWAY_MSGWIN_MAX; i++) {
        if (wk->msgWin[i] != NULL) {
            BattleRecorderMessageWindow_Main(wk->msgWin[i]);
        }
    }
    PrintQueue_Main(wk->que);
    if (wk->text != NULL) {
        BattleRecorderText_Main(wk->text);
    }
    BattleRecorderBallEffect_Main(wk->ballEffect);
    return FALSE;
}

// The main screen before a line is chosen: the explanation and the Battle Points
static void BattleRecorderBattleSubway_CreateTop(BattleRecorderBattleSubwayWork *wk,
                                                 BattleRecorderBattleSubwayProcParam *p) {
    Font *font;
    MsgData *msg;
    int i;
    u32 bp;
    BattleRecorderResourceObjData obj;

    font = BattleRecorderResource_GetFont(p->res);
    msg = BattleRecorderResource_GetMessageData(p->res);
    BattleRecorderResource_LoadBG(p->res, BATTLE_RECORDER_RESOURCE_BG_BTLSUBWAY_TOP, wk->heapId);

    for (i = 0; i < 1; i++) {
        const BattleRecorderBattleSubwayMessageWindowData *data = &sBattleRecorderBattleSubwayTopWins[i];

        wk->msgWin[i] =
            BattleRecorderMessageWindow_Init(1, data->x, data->y, data->w, data->h, 14, wk->que, wk->heapId);
        BattleRecorderMessageWindow_SetPosition(wk->msgWin[i], 0, 1, BATTLE_RECORDER_MSGWIN_POSITION_ABSOLUTE);
        BattleRecorderMessageWindow_Print(wk->msgWin[i], msg, data->messageID, font,
                                          BATTLE_RECORDER_BTLSUBWAY_PRINT_COLOR);
    }

    wk->text = BattleRecorderText_Init(p->res, wk->que, wk->heapId);
    BattleRecorderText_Print(wk->text, p->res, 0x86);

    bp = BSubwayScoreData_GetBattlePoints(p->score);
    BattleRecorderResource_GetObjData(p->res, BATTLE_RECORDER_RESOURCE_OBJ_BTLSUBWAY_BP, &obj);
    BattleRecorderBattleSubwayBp_Init(&wk->bp, p->unit, &obj, bp, 104, 88, wk->heapId);
}

// NitroSDK's MATH_IMin, which nitro/math.h doesn't have yet
static inline int MATH_IMin(int a, int b) {
    return (a <= b) ? a : b;
}

// The streaks of the Single Line, or of the Super Single Line once it is open
static void BattleRecorderBattleSubway_CreateSingle(BattleRecorderBattleSubwayWork *wk,
                                                    BattleRecorderBattleSubwayProcParam *p) {
    Font *font;
    MsgData *msg;
    WordSet *wordSet;
    u32 mode;
    int i;
    StrBuf *str;
    u32 bp;
    BattleRecorderResourceObjData obj;

    font = BattleRecorderResource_GetFont(p->res);
    msg = BattleRecorderResource_GetMessageData(p->res);
    wordSet = BattleRecorderResource_GetWordSet(p->res);
    BattleRecorderResource_LoadBG(p->res, BATTLE_RECORDER_RESOURCE_BG_BTLSUBWAY_SINGLE, wk->heapId);

    if (BattleRecorderBattleSubway_IsSuperSingle(p->score, p->gameData)) {
        mode = BATTLE_SUBWAY_MODE_SUPER_SINGLE;
    } else {
        mode = BATTLE_SUBWAY_MODE_SINGLE;
    }

    for (i = 0; i < 8; i++) {
        const BattleRecorderBattleSubwayMessageWindowData *data = &sBattleRecorderBattleSubwaySingleWins[i];

        wk->msgWin[i] =
            BattleRecorderMessageWindow_Init(1, data->x, data->y, data->w, data->h, 14, wk->que, wk->heapId);
        BattleRecorderMessageWindow_SetPosition(wk->msgWin[i], 0, 1, BATTLE_RECORDER_MSGWIN_POSITION_ABSOLUTE);
        switch (i) {
        case BATTLE_RECORDER_BTLSUBWAY_WINS_ROW_TRAIN_NAME:
            // The line's name
            str = GFL_MessageDataLoadStringBufferNew(
                msg, BattleRecorderBattleSubway_IsSuperSingle(p->score, p->gameData) ? 0x83 : 0x7e);
            break;
        case BATTLE_RECORDER_BTLSUBWAY_WINS_ROW_STREAK_LABEL:
            str = GFL_MessageDataLoadStringBufferNew(msg, BSubwayScoreData_HasStage(p->score, mode) ? 0x91 : 0x87);
            break;
        case BATTLE_RECORDER_BTLSUBWAY_WINS_ROW_STREAK_VALUE: {
            int streak = MATH_IMin(BSubwayScoreData_GetStreak(p->score, mode), BATTLE_RECORDER_BTLSUBWAY_STREAK_MAX);
            StrBuf *src;

            src = GFL_MessageDataLoadStringBufferNew(msg, data->messageID);
            str = GFL_StringBufCreate(0x80, wk->heapId);
            WordSetNumber(wordSet, 0, streak, 4, 1, TRUE);
            GFL_WordSetFormatStringBuffer(wordSet, str, src);
            GFL_StringBufFree(src);
            break;
        }
        case BATTLE_RECORDER_BTLSUBWAY_WINS_ROW_RECORD_VALUE: {
            int streak = MATH_IMin(BSubwayScoreData_GetMaxStreak(p->score, mode), BATTLE_RECORDER_BTLSUBWAY_STREAK_MAX);
            StrBuf *src;

            src = GFL_MessageDataLoadStringBufferNew(msg, data->messageID);
            str = GFL_StringBufCreate(0x80, wk->heapId);
            WordSetNumber(wordSet, 0, streak, 4, 1, TRUE);
            GFL_WordSetFormatStringBuffer(wordSet, str, src);
            GFL_StringBufFree(src);
            break;
        }
        default:
            str = GFL_MessageDataLoadStringBufferNew(msg, data->messageID);
            break;
        }
        BattleRecorderMessageWindow_PrintBuf(wk->msgWin[i], str, font, BATTLE_RECORDER_BTLSUBWAY_PRINT_COLOR);
        GFL_StringBufFree(str);
    }

    bp = BSubwayScoreData_GetBattlePoints(p->score);
    BattleRecorderResource_GetObjData(p->res, BATTLE_RECORDER_RESOURCE_OBJ_BTLSUBWAY_BP, &obj);
    BattleRecorderBattleSubwayBp_Init(&wk->bp, p->unit, &obj, bp, 160, 32, wk->heapId);
}

// The streaks of the Double Line, or of the Super Double Line
static void BattleRecorderBattleSubway_CreateDouble(BattleRecorderBattleSubwayWork *wk,
                                                    BattleRecorderBattleSubwayProcParam *p) {
    Font *font;
    MsgData *msg;
    WordSet *wordSet;
    u32 mode;
    int i;
    StrBuf *str;
    u32 bp;
    BattleRecorderResourceObjData obj;

    font = BattleRecorderResource_GetFont(p->res);
    msg = BattleRecorderResource_GetMessageData(p->res);
    wordSet = BattleRecorderResource_GetWordSet(p->res);
    BattleRecorderResource_LoadBG(p->res, BATTLE_RECORDER_RESOURCE_BG_BTLSUBWAY_DOUBLE, wk->heapId);

    if (BattleRecorderBattleSubway_IsSuperDouble(p->score, p->gameData)) {
        mode = BATTLE_SUBWAY_MODE_SUPER_DOUBLE;
    } else {
        mode = BATTLE_SUBWAY_MODE_DOUBLE;
    }

    for (i = 0; i < 8; i++) {
        const BattleRecorderBattleSubwayMessageWindowData *data = &sBattleRecorderBattleSubwayDoubleWins[i];

        wk->msgWin[i] =
            BattleRecorderMessageWindow_Init(1, data->x, data->y, data->w, data->h, 14, wk->que, wk->heapId);
        BattleRecorderMessageWindow_SetPosition(wk->msgWin[i], 0, 1, BATTLE_RECORDER_MSGWIN_POSITION_ABSOLUTE);
        switch (i) {
        case BATTLE_RECORDER_BTLSUBWAY_WINS_ROW_TRAIN_NAME:
            // The line's name
            str = GFL_MessageDataLoadStringBufferNew(
                msg, BattleRecorderBattleSubway_IsSuperDouble(p->score, p->gameData) ? 0x84 : 0x7f);
            break;
        case BATTLE_RECORDER_BTLSUBWAY_WINS_ROW_STREAK_LABEL:
            str = GFL_MessageDataLoadStringBufferNew(msg, BSubwayScoreData_HasStage(p->score, mode) ? 0x91 : 0x87);
            break;
        case BATTLE_RECORDER_BTLSUBWAY_WINS_ROW_STREAK_VALUE: {
            int streak = MATH_IMin(BSubwayScoreData_GetStreak(p->score, mode), BATTLE_RECORDER_BTLSUBWAY_STREAK_MAX);
            StrBuf *src;

            src = GFL_MessageDataLoadStringBufferNew(msg, data->messageID);
            str = GFL_StringBufCreate(0x80, wk->heapId);
            WordSetNumber(wordSet, 0, streak, 4, 1, TRUE);
            GFL_WordSetFormatStringBuffer(wordSet, str, src);
            GFL_StringBufFree(src);
            break;
        }
        case BATTLE_RECORDER_BTLSUBWAY_WINS_ROW_RECORD_VALUE: {
            int streak = MATH_IMin(BSubwayScoreData_GetMaxStreak(p->score, mode), BATTLE_RECORDER_BTLSUBWAY_STREAK_MAX);
            StrBuf *src;

            src = GFL_MessageDataLoadStringBufferNew(msg, data->messageID);
            str = GFL_StringBufCreate(0x80, wk->heapId);
            WordSetNumber(wordSet, 0, streak, 4, 1, TRUE);
            GFL_WordSetFormatStringBuffer(wordSet, str, src);
            GFL_StringBufFree(src);
            break;
        }
        default:
            str = GFL_MessageDataLoadStringBufferNew(msg, data->messageID);
            break;
        }
        BattleRecorderMessageWindow_PrintBuf(wk->msgWin[i], str, font, BATTLE_RECORDER_BTLSUBWAY_PRINT_COLOR);
        GFL_StringBufFree(str);
    }

    bp = BSubwayScoreData_GetBattlePoints(p->score);
    BattleRecorderResource_GetObjData(p->res, BATTLE_RECORDER_RESOURCE_OBJ_BTLSUBWAY_BP, &obj);
    BattleRecorderBattleSubwayBp_Init(&wk->bp, p->unit, &obj, bp, 160, 32, wk->heapId);
}

// The streaks of the Multi Line, or of the Super Multi Line: with a partner of the game, then with a friend
static void BattleRecorderBattleSubway_CreateMulti(BattleRecorderBattleSubwayWork *wk,
                                                   BattleRecorderBattleSubwayProcParam *p) {
    Font *font;
    MsgData *msg;
    WordSet *wordSet;
    u32 mode;
    u32 commMode;
    int i;
    StrBuf *str;
    u32 bp;
    BattleRecorderResourceObjData obj;

    font = BattleRecorderResource_GetFont(p->res);
    msg = BattleRecorderResource_GetMessageData(p->res);
    wordSet = BattleRecorderResource_GetWordSet(p->res);
    BattleRecorderResource_LoadBG(p->res, BATTLE_RECORDER_RESOURCE_BG_BTLSUBWAY_MULTI, wk->heapId);

    if (BattleRecorderBattleSubway_IsSuperMulti(p->score, p->gameData)) {
        mode = BATTLE_SUBWAY_MODE_SUPER_MULTI;
        commMode = BATTLE_SUBWAY_MODE_SUPER_COMM_MULTI;
    } else {
        mode = BATTLE_SUBWAY_MODE_MULTI;
        commMode = BATTLE_SUBWAY_MODE_COMM_MULTI;
    }

    for (i = 0; i < BATTLE_RECORDER_BTLSUBWAY_MSGWIN_MAX; i++) {
        const BattleRecorderBattleSubwayMessageWindowData *data = &sBattleRecorderBattleSubwayMultiWins[i];

        wk->msgWin[i] =
            BattleRecorderMessageWindow_Init(1, data->x, data->y, data->w, data->h, 14, wk->que, wk->heapId);
        BattleRecorderMessageWindow_SetPosition(wk->msgWin[i], 0, 1, BATTLE_RECORDER_MSGWIN_POSITION_ABSOLUTE);
        switch (i) {
        case BATTLE_RECORDER_BTLSUBWAY_MULTI_ROW_TRAIN_NAME:
            // The line's name
            str = GFL_MessageDataLoadStringBufferNew(
                msg, BattleRecorderBattleSubway_IsSuperMulti(p->score, p->gameData) ? 0x85 : 0x80);
            break;
        case BATTLE_RECORDER_BTLSUBWAY_MULTI_ROW_TRAINER_STREAK_LABEL:
            str = GFL_MessageDataLoadStringBufferNew(msg, BSubwayScoreData_HasStage(p->score, mode) ? 0x91 : 0x87);
            break;
        case BATTLE_RECORDER_BTLSUBWAY_MULTI_ROW_TRAINER_STREAK_VALUE: {
            int streak = MATH_IMin(BSubwayScoreData_GetStreak(p->score, mode), BATTLE_RECORDER_BTLSUBWAY_STREAK_MAX);
            StrBuf *src;

            src = GFL_MessageDataLoadStringBufferNew(msg, data->messageID);
            str = GFL_StringBufCreate(0x80, wk->heapId);
            WordSetNumber(wordSet, 0, streak, 4, 1, TRUE);
            GFL_WordSetFormatStringBuffer(wordSet, str, src);
            GFL_StringBufFree(src);
            break;
        }
        case BATTLE_RECORDER_BTLSUBWAY_MULTI_ROW_TRAINER_RECORD_VALUE: {
            int streak = MATH_IMin(BSubwayScoreData_GetMaxStreak(p->score, mode), BATTLE_RECORDER_BTLSUBWAY_STREAK_MAX);
            StrBuf *src;

            src = GFL_MessageDataLoadStringBufferNew(msg, data->messageID);
            str = GFL_StringBufCreate(0x80, wk->heapId);
            WordSetNumber(wordSet, 0, streak, 4, 1, TRUE);
            GFL_WordSetFormatStringBuffer(wordSet, str, src);
            GFL_StringBufFree(src);
            break;
        }
        case BATTLE_RECORDER_BTLSUBWAY_MULTI_ROW_FRIEND_STREAK_LABEL:
            str = GFL_MessageDataLoadStringBufferNew(msg, BSubwayScoreData_HasStage(p->score, commMode) ? 0x91 : 0x87);
            break;
        case BATTLE_RECORDER_BTLSUBWAY_MULTI_ROW_FRIEND_STREAK_VALUE: {
            int streak =
                MATH_IMin(BSubwayScoreData_GetStreak(p->score, commMode), BATTLE_RECORDER_BTLSUBWAY_STREAK_MAX);
            StrBuf *src;

            src = GFL_MessageDataLoadStringBufferNew(msg, data->messageID);
            str = GFL_StringBufCreate(0x80, wk->heapId);
            WordSetNumber(wordSet, 0, streak, 4, 1, TRUE);
            GFL_WordSetFormatStringBuffer(wordSet, str, src);
            GFL_StringBufFree(src);
            break;
        }
        case BATTLE_RECORDER_BTLSUBWAY_MULTI_ROW_FRIEND_RECORD_VALUE: {
            int streak =
                MATH_IMin(BSubwayScoreData_GetMaxStreak(p->score, commMode), BATTLE_RECORDER_BTLSUBWAY_STREAK_MAX);
            StrBuf *src;

            src = GFL_MessageDataLoadStringBufferNew(msg, data->messageID);
            str = GFL_StringBufCreate(0x80, wk->heapId);
            WordSetNumber(wordSet, 0, streak, 4, 1, TRUE);
            GFL_WordSetFormatStringBuffer(wordSet, str, src);
            GFL_StringBufFree(src);
            break;
        }
        default:
            str = GFL_MessageDataLoadStringBufferNew(msg, data->messageID);
            break;
        }
        BattleRecorderMessageWindow_PrintBuf(wk->msgWin[i], str, font, BATTLE_RECORDER_BTLSUBWAY_PRINT_COLOR);
        GFL_StringBufFree(str);
    }

    bp = BSubwayScoreData_GetBattlePoints(p->score);
    BattleRecorderResource_GetObjData(p->res, BATTLE_RECORDER_RESOURCE_OBJ_BTLSUBWAY_BP, &obj);
    BattleRecorderBattleSubwayBp_Init(&wk->bp, p->unit, &obj, bp, 160, 32, wk->heapId);
}

// The player's rank on the Wi-Fi Line
static void BattleRecorderBattleSubway_CreateWifi(BattleRecorderBattleSubwayWork *wk,
                                                  BattleRecorderBattleSubwayProcParam *p) {
    Font *font;
    MsgData *msg;
    WordSet *wordSet;
    StrBuf *str;
    int i;
    u32 bp;
    BattleRecorderResourceObjData obj;

    font = BattleRecorderResource_GetFont(p->res);
    msg = BattleRecorderResource_GetMessageData(p->res);
    wordSet = BattleRecorderResource_GetWordSet(p->res);
    BattleRecorderResource_LoadBG(p->res, BATTLE_RECORDER_RESOURCE_BG_BTLSUBWAY_WIFI, wk->heapId);

    for (i = 0; i < 5; i++) {
        const BattleRecorderBattleSubwayMessageWindowData *data = &sBattleRecorderBattleSubwayWifiWins[i];

        wk->msgWin[i] =
            BattleRecorderMessageWindow_Init(1, data->x, data->y, data->w, data->h, 14, wk->que, wk->heapId);
        if (i == BATTLE_RECORDER_BTLSUBWAY_WIFI_ROW_RANK_VALUE) {
            u32 rank = BSubwayScoreData_GetWifiRank(p->score);
            StrBuf *src = GFL_MessageDataLoadStringBufferNew(msg, data->messageID);

            str = GFL_StringBufCreate(0x80, wk->heapId);
            WordSetNumber(wordSet, 0, rank, 2, 1, TRUE);
            GFL_WordSetFormatStringBuffer(wordSet, str, src);
            GFL_StringBufFree(src);
        } else {
            str = GFL_MessageDataLoadStringBufferNew(msg, data->messageID);
        }
        BattleRecorderMessageWindow_PrintBuf(wk->msgWin[i], str, font, BATTLE_RECORDER_BTLSUBWAY_PRINT_COLOR);
        GFL_StringBufFree(str);
    }

    bp = BSubwayScoreData_GetBattlePoints(p->score);
    BattleRecorderResource_GetObjData(p->res, BATTLE_RECORDER_RESOURCE_OBJ_BTLSUBWAY_BP, &obj);
    BattleRecorderBattleSubwayBp_Init(&wk->bp, p->unit, &obj, bp, 160, 32, wk->heapId);
}

static void BattleRecorderBattleSubway_DeletePage(BattleRecorderBattleSubwayWork *wk,
                                                  BattleRecorderBattleSubwayProcParam *p) {
    int i;

    BattleRecorderBattleSubwayBp_Exit(&wk->bp);
    for (i = 0; i < BATTLE_RECORDER_BTLSUBWAY_MSGWIN_MAX; i++) {
        if (wk->msgWin[i] != NULL) {
            BattleRecorderMessageWindow_Exit(wk->msgWin[i]);
            wk->msgWin[i] = NULL;
        }
    }
    BattleRecorderResource_UnloadBG(p->res, BATTLE_RECORDER_RESOURCE_BG_BTLSUBWAY_SINGLE);
    if (wk->text != NULL) {
        BattleRecorderText_Exit(wk->text, p->res);
        wk->text = NULL;
    }
}

// Makes the menu of the lines and the return button on the sub screen
static void BattleRecorderBattleSubway_CreateMenu(BattleRecorderBattleSubwayWork *wk,
                                                  BattleRecorderBattleSubwayProcParam *p) {
    Font *font;
    MsgData *msg;
    CellActorSetup setup;
    BattleRecorderResourceObjData obj;
    int i;
    u32 messageID;

    BattleRecorderResource_LoadOBJ(p->res, BATTLE_RECORDER_RESOURCE_OBJ_CONTROLS_S, wk->heapId);
    BattleRecorderResource_LoadBG(p->res, BATTLE_RECORDER_RESOURCE_BG_BTLSUBWAY_MENU, wk->heapId);
    font = BattleRecorderResource_GetFont(p->res);
    msg = BattleRecorderResource_GetMessageData(p->res);

    MI_CpuFill8(&setup, 0, sizeof(CellActorSetup));
    setup.x = 80;
    setup.y = 168;
    setup.sequence = 0;
    setup.priority = 1;
    BattleRecorderResource_GetObjData(p->res, BATTLE_RECORDER_RESOURCE_OBJ_CONTROLS_S, &obj);
    wk->btn = BattleRecorderButton_InitEx(&setup, 4, 96, CELL_ACTOR_SURFACE_SUB, p->unit, wk->bmpoam, font, msg, &obj,
                                          wk->heapId);

    for (i = 0; i < BATTLE_RECORDER_BTLSUBWAY_MENU_MAX; i++) {
        const BattleRecorderBattleSubwayMessageWindowData *data = &sBattleRecorderBattleSubwayMenuWins[i];

        wk->menuWin[i] =
            BattleRecorderMessageWindow_Init(4, data->x, data->y, data->w, data->h, 14, wk->que, wk->heapId);
        switch (i) {
        case BATTLE_RECORDER_BTLSUBWAY_MENU_ROW_SINGLE:
            if (BattleRecorderBattleSubway_IsSuperSingle(p->score, p->gameData)) {
                messageID = 0x83;
            } else {
                messageID = 0x7e;
            }
            break;
        case BATTLE_RECORDER_BTLSUBWAY_MENU_ROW_DOUBLE:
            if (BattleRecorderBattleSubway_IsSuperDouble(p->score, p->gameData)) {
                messageID = 0x84;
            } else {
                messageID = 0x7f;
            }
            break;
        case BATTLE_RECORDER_BTLSUBWAY_MENU_ROW_MULTI:
            if (BattleRecorderBattleSubway_IsSuperMulti(p->score, p->gameData)) {
                messageID = 0x85;
            } else {
                messageID = 0x80;
            }
            break;
        case BATTLE_RECORDER_BTLSUBWAY_MENU_ROW_WIFI:
            messageID = 0x81;
            break;
        }
        BattleRecorderMessageWindow_Print(wk->menuWin[i], msg, messageID, font, BATTLE_RECORDER_BTLSUBWAY_PRINT_COLOR);
    }
}

static void BattleRecorderBattleSubway_DeleteMenu(BattleRecorderBattleSubwayWork *wk,
                                                  BattleRecorderBattleSubwayProcParam *p) {
    int i;

    for (i = 0; i < BATTLE_RECORDER_BTLSUBWAY_MENU_MAX; i++) {
        if (wk->menuWin[i] != NULL) {
            BattleRecorderMessageWindow_Exit(wk->menuWin[i]);
            wk->menuWin[i] = NULL;
        }
    }
    if (wk->btn != NULL) {
        BattleRecorderButton_Exit(wk->btn);
        wk->btn = NULL;
    }
    BattleRecorderResource_UnloadOBJ(p->res, BATTLE_RECORDER_RESOURCE_OBJ_CONTROLS_S);
    BattleRecorderResource_UnloadBG(p->res, BATTLE_RECORDER_RESOURCE_BG_BTLSUBWAY_MENU);
}

// The line of the menu that the touch is on, other than the one shown, or BATTLE_RECORDER_BTLSUBWAY_PAGE_TOP
static u32 BattleRecorderBattleSubway_GetTrgMenu(BattleRecorderBattleSubwayWork *wk, u32 x, u32 y) {
    u32 select = wk->select;
    int i;

    for (i = 0; i < BATTLE_RECORDER_BTLSUBWAY_PAGE_MAX; i++) {
        if (i != select) {
            const BattleRecorderBattleSubwayRect *rect = &sBattleRecorderBattleSubwayMenuRects[i];

            if ((u32)(x - rect->left) <= (u32)(rect->right - rect->left) &&
                (u32)(y - rect->top) <= (u32)(rect->bottom - rect->top)) {
                BattleRecorderPoint pos;

                pos.x = x;
                pos.y = y;
                BattleRecorderBallEffect_Start(wk->ballEffect, BATTLE_RECORDER_BALL_EFFECT_SPREAD, &pos);
                GFL_SoundSEPlay(SEQ_SE_BREC_06);
                return i;
            }
        }
    }
    return BATTLE_RECORDER_BTLSUBWAY_PAGE_TOP;
}

// Whether the Super lines are open and the player has taken the line
static BOOL BattleRecorderBattleSubway_IsSuperSingle(BSubwayScoreData *score, GameData *gameData) {
    BOOL flag = BSubwayScoreData_SetFlag(score, BATTLE_SUBWAY_SCORE_FLAG_SINGLE_CLEARED, BATTLE_SUBWAY_FLAG_GET);
    BOOL isOpen = EventWork_FlagGet(GameData_GetEventWork(gameData), EVENT_FLAG_0x0960);

    if (flag && isOpen) {
        return TRUE;
    }
    return FALSE;
}

static BOOL BattleRecorderBattleSubway_IsSuperDouble(BSubwayScoreData *score, GameData *gameData) {
    BOOL flag = BSubwayScoreData_SetFlag(score, BATTLE_SUBWAY_SCORE_FLAG_DOUBLE_CLEARED, BATTLE_SUBWAY_FLAG_GET);
    BOOL isOpen = EventWork_FlagGet(GameData_GetEventWork(gameData), EVENT_FLAG_0x0960);

    if (flag && isOpen) {
        return TRUE;
    }
    return FALSE;
}

static BOOL BattleRecorderBattleSubway_IsSuperMulti(BSubwayScoreData *score, GameData *gameData) {
    BOOL flag = BSubwayScoreData_SetFlag(score, BATTLE_SUBWAY_SCORE_FLAG_MULTI_CLEARED, BATTLE_SUBWAY_FLAG_GET);
    BOOL isOpen = EventWork_FlagGet(GameData_GetEventWork(gameData), EVENT_FLAG_0x0960);

    if (flag && isOpen) {
        return TRUE;
    }
    return FALSE;
}

// Makes the Battle Points: the icon at the position and four digits to its right
static void BattleRecorderBattleSubwayBp_Init(BattleRecorderBattleSubwayBp *bp, CellActorUnit *unit,
                                              const BattleRecorderResourceObjData *obj, u32 value, s16 x, s16 y,
                                              HeapID heapId) {
    CellActorSetup setup;
    int i;

    MI_CpuFill8(bp, 0, sizeof(BattleRecorderBattleSubwayBp));
    MI_CpuFill8(&setup, 0, sizeof(CellActorSetup));
    setup.x = x;
    setup.y = y;
    setup.sequence = 10;
    bp->icon = CellActor_Create(unit, obj->chr, obj->plt, obj->cell, &setup, 0, heapId);
    CellActor_SetObjMode(bp->icon, 1);

    setup.sequence = 0;
    for (i = 0; i < BATTLE_RECORDER_BTLSUBWAY_BP_DIGITS; i++) {
        setup.x = x + 20 + i * 16;
        setup.y = y;
        bp->digit[i] = CellActor_Create(unit, obj->chr, obj->plt, obj->cell, &setup, 0, heapId);
        CellActor_SetObjMode(bp->digit[i], 1);
    }
    BattleRecorderBattleSubwayBp_SetValue(bp, value);
}

static void BattleRecorderBattleSubwayBp_Exit(BattleRecorderBattleSubwayBp *bp) {
    int i;

    for (i = 0; i < BATTLE_RECORDER_BTLSUBWAY_BP_DIGITS; i++) {
        if (bp->digit[i] != NULL) {
            CellActor_Delete(bp->digit[i]);
            bp->digit[i] = NULL;
        }
    }
    CellActor_Delete(bp->icon);
    MI_CpuFill8(bp, 0, sizeof(BattleRecorderBattleSubwayBp));
}

static void BattleRecorderBattleSubwayBp_SetValue(BattleRecorderBattleSubwayBp *bp, u32 value) {
    static const u32 sBattleRecorderBattleSubwayBpDigits[] = { 1, 10, 100, 1000, 10000 };
    u8 rest = value;
    int digitCount = 0;
    int i;

    // The number of digits, which nothing uses
    if (rest != 0) {
        for (;;) {
            if (rest == 0) {
                break;
            }
            rest /= 10;
            digitCount++;
        }
    }

    for (i = 0; i < BATTLE_RECORDER_BTLSUBWAY_BP_DIGITS; i++) {
        CellActor_SetSequence(bp->digit[i], 0);
    }
    for (i = 0; i < BATTLE_RECORDER_BTLSUBWAY_BP_DIGITS; i++) {
        u32 number = value % sBattleRecorderBattleSubwayBpDigits[i + 1] / sBattleRecorderBattleSubwayBpDigits[i];

        CellActor_SetSequence(bp->digit[BATTLE_RECORDER_BTLSUBWAY_BP_DIGITS - 1 - i], number);
    }
}
