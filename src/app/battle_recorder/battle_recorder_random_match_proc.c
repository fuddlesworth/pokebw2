// The Battle Recorder's Random Matchup records screen: a menu of the records on the sub screen, and on the main screen
// the player's ratings or the wins and losses of the Rating and Free modes, by battle type. The name is a guess: the
// ROM gives none, and br_core.c runs it as BATTLE_RECORDER_PROCID_RANDOM_MATCH

#include "types.h"
#include "app/battle_recorder/battle_recorder_button.h"
#include "app/battle_recorder/battle_recorder_core.h"
#include "app/battle_recorder/battle_recorder_fade.h"
#include "app/battle_recorder/battle_recorder_proc_system.h"
#include "app/battle_recorder/battle_recorder_random_match_proc.h"
#include "app/battle_recorder/battle_recorder_resource.h"
#include "app/battle_recorder/battle_recorder_util.h"
#include "constants/sound.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "system/game/game_data.h"
#include "system/game/game_record.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_bmp_oam.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_word_set.h"

// Window rows of the numeric ratings table.
enum {
    BATTLE_RECORDER_RANDOM_MATCH_RATING_ROW_TITLE = 0,
    BATTLE_RECORDER_RANDOM_MATCH_RATING_ROW_RATING_LABEL = 1,
    BATTLE_RECORDER_RANDOM_MATCH_RATING_ROW_SINGLE_LABEL = 2,
    BATTLE_RECORDER_RANDOM_MATCH_RATING_ROW_DOUBLE_LABEL = 3,
    BATTLE_RECORDER_RANDOM_MATCH_RATING_ROW_TRIPLE_LABEL = 4,
    BATTLE_RECORDER_RANDOM_MATCH_RATING_ROW_ROTATION_LABEL = 5,
    BATTLE_RECORDER_RANDOM_MATCH_RATING_ROW_LAUNCHER_LABEL = 6,
    BATTLE_RECORDER_RANDOM_MATCH_RATING_ROW_SINGLE_VALUE = 7,
    BATTLE_RECORDER_RANDOM_MATCH_RATING_ROW_DOUBLE_VALUE = 8,
    BATTLE_RECORDER_RANDOM_MATCH_RATING_ROW_TRIPLE_VALUE = 9,
    BATTLE_RECORDER_RANDOM_MATCH_RATING_ROW_ROTATION_VALUE = 10,
    BATTLE_RECORDER_RANDOM_MATCH_RATING_ROW_LAUNCHER_VALUE = 11,
};

// Window rows shared by the Rating and Free win/loss record tables.
enum {
    BATTLE_RECORDER_RANDOM_MATCH_RECORD_ROW_TITLE = 0,
    BATTLE_RECORDER_RANDOM_MATCH_RECORD_ROW_WINS_LABEL = 1,
    BATTLE_RECORDER_RANDOM_MATCH_RECORD_ROW_LOSSES_LABEL = 2,
    BATTLE_RECORDER_RANDOM_MATCH_RECORD_ROW_SINGLE_LABEL = 3,
    BATTLE_RECORDER_RANDOM_MATCH_RECORD_ROW_DOUBLE_LABEL = 4,
    BATTLE_RECORDER_RANDOM_MATCH_RECORD_ROW_TRIPLE_LABEL = 5,
    BATTLE_RECORDER_RANDOM_MATCH_RECORD_ROW_ROTATION_LABEL = 6,
    BATTLE_RECORDER_RANDOM_MATCH_RECORD_ROW_LAUNCHER_LABEL = 7,
    BATTLE_RECORDER_RANDOM_MATCH_RECORD_ROW_SINGLE_WINS = 8,
    BATTLE_RECORDER_RANDOM_MATCH_RECORD_ROW_DOUBLE_WINS = 9,
    BATTLE_RECORDER_RANDOM_MATCH_RECORD_ROW_TRIPLE_WINS = 10,
    BATTLE_RECORDER_RANDOM_MATCH_RECORD_ROW_ROTATION_WINS = 11,
    BATTLE_RECORDER_RANDOM_MATCH_RECORD_ROW_LAUNCHER_WINS = 12,
    BATTLE_RECORDER_RANDOM_MATCH_RECORD_ROW_SINGLE_LOSSES = 13,
    BATTLE_RECORDER_RANDOM_MATCH_RECORD_ROW_DOUBLE_LOSSES = 14,
    BATTLE_RECORDER_RANDOM_MATCH_RECORD_ROW_TRIPLE_LOSSES = 15,
    BATTLE_RECORDER_RANDOM_MATCH_RECORD_ROW_ROTATION_LOSSES = 16,
    BATTLE_RECORDER_RANDOM_MATCH_RECORD_ROW_LAUNCHER_LOSSES = 17,
};

// Menu-window slots, separate from the page IDs.
enum {
    BATTLE_RECORDER_RANDOM_MATCH_MENU_ROW_RATING = 0,
    BATTLE_RECORDER_RANDOM_MATCH_MENU_ROW_RATING_RECORDS = 1,
    BATTLE_RECORDER_RANDOM_MATCH_MENU_ROW_FREE_RECORDS = 2,
};

// The records of the menu, which are what the main screen shows
enum {
    BATTLE_RECORDER_RANDOM_MATCH_PAGE_TOP,
    BATTLE_RECORDER_RANDOM_MATCH_PAGE_RATING,
    BATTLE_RECORDER_RANDOM_MATCH_PAGE_RATE,
    BATTLE_RECORDER_RANDOM_MATCH_PAGE_FREE,
    BATTLE_RECORDER_RANDOM_MATCH_PAGE_COUNT,
};

#define BATTLE_RECORDER_RANDOM_MATCH_MENU_MAX 3
#define BATTLE_RECORDER_RANDOM_MATCH_MESSAGE_WINDOW_MAX 18
#define BATTLE_RECORDER_RANDOM_MATCH_PRINT_COLOR 0x3da0

typedef struct {
    BmpOamSystem *bmpoam;
    PrintQueue *que;
    BattleRecorderMessageWindow *text;
    BattleRecorderButton *button;
    BattleRecorderMessageWindow *menuWindow[BATTLE_RECORDER_RANDOM_MATCH_MENU_MAX];
    BattleRecorderMessageWindow *messageWindow[BATTLE_RECORDER_RANDOM_MATCH_MESSAGE_WINDOW_MAX];
    BattleRecorderBallEffect *ballEffect;
    u32 select;
    HeapID heapId;
} BattleRecorderRndMatchWork;

// Where a window is, in tiles, and its message
typedef struct {
    u8 x;
    u8 y;
    u8 w;
    u8 h;
    u32 messageID;
} BattleRecorderRndMatchMessageWindowData;

typedef struct {
    u32 left;
    u32 top;
    u32 right;
    u32 bottom;
} BattleRecorderRndMatchRect;

static BOOL BattleRecorderRndMatch_ProcInit(GameProc *proc, u32 *state, void *param, void *work);
static BOOL BattleRecorderRndMatch_ProcExit(GameProc *proc, u32 *state, void *param, void *work);
static BOOL BattleRecorderRndMatch_ProcMain(GameProc *proc, u32 *state, void *param, void *work);
static void BattleRecorderRndMatch_CreateTop(BattleRecorderRndMatchWork *work, BattleRecorderRndMatchProcParam *p);
static void BattleRecorderRndMatch_CreateRating(BattleRecorderRndMatchWork *work, BattleRecorderRndMatchProcParam *p);
static void BattleRecorderRndMatch_CreateRate(BattleRecorderRndMatchWork *work, BattleRecorderRndMatchProcParam *p);
static void BattleRecorderRndMatch_CreateFree(BattleRecorderRndMatchWork *work, BattleRecorderRndMatchProcParam *p);
static void BattleRecorderRndMatch_DeletePage(BattleRecorderRndMatchWork *work, BattleRecorderRndMatchProcParam *p);
static void BattleRecorderRndMatch_CreateMenu(BattleRecorderRndMatchWork *work, BattleRecorderRndMatchProcParam *p);
static void BattleRecorderRndMatch_DeleteMenu(BattleRecorderRndMatchWork *work, BattleRecorderRndMatchProcParam *p);
static u32 BattleRecorderRndMatch_GetTrgMenu(BattleRecorderRndMatchWork *work, u32 x, u32 y);

const GameProcFunctions BATTLE_RECORDER_RANDOM_MATCH_PROC_FUNCTIONS = {
    BattleRecorderRndMatch_ProcInit,
    BattleRecorderRndMatch_ProcMain,
    BattleRecorderRndMatch_ProcExit,
};

static const BattleRecorderRndMatchMessageWindowData
    sBattleRecorderRndMatchMenuWins[BATTLE_RECORDER_RANDOM_MATCH_MENU_MAX] = {
        { 4, 3, 24, 2, 0x92 },
        { 4, 8, 24, 2, 0x93 },
        { 4, 13, 24, 2, 0x94 },
    };

// The records of the menu on the sub screen. The first, of no record, is never hit
static const BattleRecorderRndMatchRect sBattleRecorderRndMatchMenuRects[BATTLE_RECORDER_RANDOM_MATCH_PAGE_COUNT] = {
    { 0, 0, 0, 0 },
    { 24, 16, 232, 40 },
    { 24, 56, 232, 80 },
    { 24, 96, 232, 120 },
};

static const BattleRecorderRndMatchMessageWindowData sBattleRecorderRndMatchRatingWins[] = {
    { 4, 3, 24, 2, 0x92 },   { 14, 6, 14, 2, 0x9e },  { 3, 9, 11, 2, 0x97 },   { 3, 12, 11, 2, 0x98 },
    { 3, 15, 11, 2, 0x99 },  { 3, 18, 11, 2, 0x9a },  { 3, 21, 11, 2, 0x9b },  { 18, 9, 11, 2, 0x9c },
    { 18, 12, 11, 2, 0x9c }, { 18, 15, 11, 2, 0x9c }, { 18, 18, 11, 2, 0x9c }, { 18, 21, 11, 2, 0x9c },
};

static const BattleRecorderRndMatchMessageWindowData
    sBattleRecorderRndMatchFreeWins[BATTLE_RECORDER_RANDOM_MATCH_MESSAGE_WINDOW_MAX] = {
        { 4, 3, 24, 2, 0x94 },  { 17, 6, 5, 2, 0x95 },  { 24, 6, 5, 2, 0x96 },  { 3, 9, 11, 2, 0x97 },
        { 3, 12, 11, 2, 0x98 }, { 3, 15, 11, 2, 0x99 }, { 3, 18, 11, 2, 0x9a }, { 3, 21, 11, 2, 0x9b },
        { 17, 9, 5, 2, 0x9d },  { 17, 12, 5, 2, 0x9d }, { 17, 15, 5, 2, 0x9d }, { 17, 18, 5, 2, 0x9d },
        { 17, 21, 5, 2, 0x9d }, { 24, 9, 5, 2, 0x9d },  { 24, 12, 5, 2, 0x9d }, { 24, 15, 5, 2, 0x9d },
        { 24, 18, 5, 2, 0x9d }, { 24, 21, 5, 2, 0x9d },
    };

static const BattleRecorderRndMatchMessageWindowData
    sBattleRecorderRndMatchRateWins[BATTLE_RECORDER_RANDOM_MATCH_MESSAGE_WINDOW_MAX] = {
        { 4, 3, 24, 2, 0x93 },  { 17, 6, 5, 2, 0x95 },  { 24, 6, 5, 2, 0x96 },  { 3, 9, 11, 2, 0x97 },
        { 3, 12, 11, 2, 0x98 }, { 3, 15, 11, 2, 0x99 }, { 3, 18, 11, 2, 0x9a }, { 3, 21, 11, 2, 0x9b },
        { 17, 9, 5, 2, 0x9d },  { 17, 12, 5, 2, 0x9d }, { 17, 15, 5, 2, 0x9d }, { 17, 18, 5, 2, 0x9d },
        { 17, 21, 5, 2, 0x9d }, { 24, 9, 5, 2, 0x9d },  { 24, 12, 5, 2, 0x9d }, { 24, 15, 5, 2, 0x9d },
        { 24, 18, 5, 2, 0x9d }, { 24, 21, 5, 2, 0x9d },
    };

static BOOL BattleRecorderRndMatch_ProcInit(GameProc *proc, u32 *state, void *param, void *data) {
    BattleRecorderRndMatchProcParam *p = param;
    BattleRecorderRndMatchWork *work;

    work = GFL_ProcInitSubsystem(proc, sizeof(BattleRecorderRndMatchWork),
                                 BattleRecorderProcSystem_GetHeapID(p->procSystem));
    MI_CpuFill8(work, 0, sizeof(BattleRecorderRndMatchWork));
    work->heapId = BattleRecorderProcSystem_GetHeapID(p->procSystem);

    work->bmpoam = BmpOam_Init(work->heapId, p->unit);
    work->que = PrintQueue_CreateDefault(work->heapId);
    work->ballEffect = BattleRecorderBallEffect_Init(p->unit, p->res, CELL_ACTOR_SURFACE_SUB, work->heapId);

    BattleRecorderRndMatch_CreateTop(work, p);
    BattleRecorderRndMatch_CreateMenu(work, p);
    return TRUE;
}

static BOOL BattleRecorderRndMatch_ProcExit(GameProc *proc, u32 *state, void *param, void *data) {
    BattleRecorderRndMatchProcParam *p = param;
    BattleRecorderRndMatchWork *work = data;

    BattleRecorderRndMatch_DeletePage(work, p);
    BattleRecorderRndMatch_DeleteMenu(work, p);
    GFL_BGSystemLoadScript(4);
    GFL_BGSystemLoadScript(1);
    BattleRecorderBallEffect_Exit(work->ballEffect);
    PrintQueue_Free(work->que);
    BmpOam_Exit(work->bmpoam);
    GFL_ProcReleaseSubsystem(proc);
    return TRUE;
}

static BOOL BattleRecorderRndMatch_ProcMain(GameProc *proc, u32 *state, void *param, void *data) {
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
    BattleRecorderRndMatchProcParam *p = param;
    BattleRecorderRndMatchWork *work = data;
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
            work->select = BattleRecorderRndMatch_GetTrgMenu(work, x, y);
            if (work->select != BATTLE_RECORDER_RANDOM_MATCH_PAGE_TOP) {
                *state = SEQUENCE_CHANGE_FADEOUT_START;
            }
            if (BattleRecorderButton_GetTrg(work->button, x, y)) {
                BattleRecorderPoint pos;

                pos.x = x;
                pos.y = y;
                BattleRecorderBallEffect_Start(work->ballEffect, BATTLE_RECORDER_BALL_EFFECT_SPREAD, &pos);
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
        BattleRecorderRndMatch_DeletePage(work, p);
        switch (work->select) {
        case BATTLE_RECORDER_RANDOM_MATCH_PAGE_RATING:
            BattleRecorderRndMatch_CreateRating(work, p);
            break;
        case BATTLE_RECORDER_RANDOM_MATCH_PAGE_RATE:
            BattleRecorderRndMatch_CreateRate(work, p);
            break;
        case BATTLE_RECORDER_RANDOM_MATCH_PAGE_FREE:
            BattleRecorderRndMatch_CreateFree(work, p);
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

    for (i = 0; i < BATTLE_RECORDER_RANDOM_MATCH_MENU_MAX; i++) {
        if (work->menuWindow[i] != NULL) {
            BattleRecorderMessageWindow_Main(work->menuWindow[i]);
        }
    }
    for (i = 0; i < BATTLE_RECORDER_RANDOM_MATCH_MESSAGE_WINDOW_MAX; i++) {
        if (work->messageWindow[i] != NULL) {
            BattleRecorderMessageWindow_Main(work->messageWindow[i]);
        }
    }
    PrintQueue_Main(work->que);
    BattleRecorderBallEffect_Main(work->ballEffect);
    if (work->text != NULL) {
        BattleRecorderText_Main(work->text);
    }
    return FALSE;
}

// The main screen before a record is chosen: the explanation
static void BattleRecorderRndMatch_CreateTop(BattleRecorderRndMatchWork *work, BattleRecorderRndMatchProcParam *p) {
    work->text = BattleRecorderText_Init(p->res, work->que, work->heapId);
    BattleRecorderText_Print(work->text, p->res, 0x86);
}

// The player's rating in each battle type
static void BattleRecorderRndMatch_CreateRating(BattleRecorderRndMatchWork *work, BattleRecorderRndMatchProcParam *p) {
    Font *font;
    MessageData *msg;
    WordSet *wordSet;
    StringBuf *str;
    int i;

    font = BattleRecorderResource_GetFont(p->res);
    msg = BattleRecorderResource_GetMessageData(p->res);
    wordSet = BattleRecorderResource_GetWordSet(p->res);
    BattleRecorderResource_LoadBG(p->res, BATTLE_RECORDER_RESOURCE_BG_RANDOM_MATCH_RATING, work->heapId);

    for (i = 0; i < 12; i++) {
        BOOL isFormat = TRUE;
        const BattleRecorderRndMatchMessageWindowData *data = &sBattleRecorderRndMatchRatingWins[i];

        work->messageWindow[i] =
            BattleRecorderMessageWindow_Init(1, data->x, data->y, data->w, data->h, 14, work->que, work->heapId);
        BattleRecorderMessageWindow_SetPosition(work->messageWindow[i], 0, 1,
                                                BATTLE_RECORDER_MESSAGE_WINDOW_POSITION_ABSOLUTE);
        switch (i) {
        case BATTLE_RECORDER_RANDOM_MATCH_RATING_ROW_TITLE:
            copyVarForText(wordSet, 0, GetGameDataPlayerInfo(p->gameData));
            break;
        case BATTLE_RECORDER_RANDOM_MATCH_RATING_ROW_SINGLE_VALUE:
            WordSetNumber(wordSet, 0,
                          RndMatchData_GetParam(p->record, RANDOM_MATCH_RECORD_RATING + 0, RANDOM_MATCH_FIELD_RATING),
                          4, 1, TRUE);
            break;
        case BATTLE_RECORDER_RANDOM_MATCH_RATING_ROW_DOUBLE_VALUE:
            WordSetNumber(wordSet, 0,
                          RndMatchData_GetParam(p->record, RANDOM_MATCH_RECORD_RATING + 1, RANDOM_MATCH_FIELD_RATING),
                          4, 1, TRUE);
            break;
        case BATTLE_RECORDER_RANDOM_MATCH_RATING_ROW_TRIPLE_VALUE:
            WordSetNumber(wordSet, 0,
                          RndMatchData_GetParam(p->record, RANDOM_MATCH_RECORD_RATING + 2, RANDOM_MATCH_FIELD_RATING),
                          4, 1, TRUE);
            break;
        case BATTLE_RECORDER_RANDOM_MATCH_RATING_ROW_ROTATION_VALUE:
            WordSetNumber(wordSet, 0,
                          RndMatchData_GetParam(p->record, RANDOM_MATCH_RECORD_RATING + 3, RANDOM_MATCH_FIELD_RATING),
                          4, 1, TRUE);
            break;
        case BATTLE_RECORDER_RANDOM_MATCH_RATING_ROW_LAUNCHER_VALUE:
            WordSetNumber(wordSet, 0,
                          RndMatchData_GetParam(p->record, RANDOM_MATCH_RECORD_RATING + 4, RANDOM_MATCH_FIELD_RATING),
                          4, 1, TRUE);
            break;
        default:
            str = GFL_MessageDataLoadStringBufferNew(msg, data->messageID);
            isFormat = FALSE;
            break;
        }
        if (isFormat) {
            StringBuf *src = GFL_MessageDataLoadStringBufferNew(msg, data->messageID);

            str = GFL_StringBufCreate(0x80, work->heapId);
            GFL_WordSetFormatStringBuffer(wordSet, str, src);
            GFL_StringBufFree(src);
        }
        BattleRecorderMessageWindow_PrintBuf(work->messageWindow[i], str, font,
                                             BATTLE_RECORDER_RANDOM_MATCH_PRINT_COLOR);
        GFL_StringBufFree(str);
    }
}

// The wins and losses of the Rating mode in each battle type
static void BattleRecorderRndMatch_CreateRate(BattleRecorderRndMatchWork *work, BattleRecorderRndMatchProcParam *p) {
    Font *font;
    MessageData *msg;
    WordSet *wordSet;
    StringBuf *str;
    int i;
    u32 value;
    BOOL isFormat;

    font = BattleRecorderResource_GetFont(p->res);
    msg = BattleRecorderResource_GetMessageData(p->res);
    wordSet = BattleRecorderResource_GetWordSet(p->res);
    BattleRecorderResource_LoadBG(p->res, BATTLE_RECORDER_RESOURCE_BG_RANDOM_MATCH_RECORDS, work->heapId);

    for (i = 0; i < BATTLE_RECORDER_RANDOM_MATCH_MESSAGE_WINDOW_MAX; i++) {
        const BattleRecorderRndMatchMessageWindowData *data = &sBattleRecorderRndMatchRateWins[i];

        work->messageWindow[i] =
            BattleRecorderMessageWindow_Init(1, data->x, data->y, data->w, data->h, 14, work->que, work->heapId);
        BattleRecorderMessageWindow_SetPosition(work->messageWindow[i], 0, 1,
                                                BATTLE_RECORDER_MESSAGE_WINDOW_POSITION_ABSOLUTE);
        if (BATTLE_RECORDER_RANDOM_MATCH_RECORD_ROW_SINGLE_WINS <= i &&
            i <= BATTLE_RECORDER_RANDOM_MATCH_RECORD_ROW_LAUNCHER_WINS) {
            value = RndMatchData_GetParam(
                p->record, i - BATTLE_RECORDER_RANDOM_MATCH_RECORD_ROW_SINGLE_WINS + RANDOM_MATCH_RECORD_RATING,
                RANDOM_MATCH_FIELD_WINDOW);
            isFormat = TRUE;
        } else if (BATTLE_RECORDER_RANDOM_MATCH_RECORD_ROW_SINGLE_LOSSES <= i &&
                   i <= BATTLE_RECORDER_RANDOM_MATCH_RECORD_ROW_LAUNCHER_LOSSES) {
            value = RndMatchData_GetParam(
                p->record, i - BATTLE_RECORDER_RANDOM_MATCH_RECORD_ROW_SINGLE_LOSSES + RANDOM_MATCH_RECORD_RATING,
                RANDOM_MATCH_FIELD_LOSE);
            isFormat = TRUE;
        } else {
            str = GFL_MessageDataLoadStringBufferNew(msg, data->messageID);
            isFormat = FALSE;
        }
        if (isFormat) {
            StringBuf *src = GFL_MessageDataLoadStringBufferNew(msg, data->messageID);

            str = GFL_StringBufCreate(0x80, work->heapId);
            WordSetNumber(wordSet, 0, value, 5, 1, TRUE);
            GFL_WordSetFormatStringBuffer(wordSet, str, src);
            GFL_StringBufFree(src);
        }
        BattleRecorderMessageWindow_PrintBuf(work->messageWindow[i], str, font,
                                             BATTLE_RECORDER_RANDOM_MATCH_PRINT_COLOR);
        GFL_StringBufFree(str);
    }
}

// The wins and losses of the Free mode in each battle type
static void BattleRecorderRndMatch_CreateFree(BattleRecorderRndMatchWork *work, BattleRecorderRndMatchProcParam *p) {
    Font *font;
    MessageData *msg;
    WordSet *wordSet;
    StringBuf *str;
    int i;
    u32 value;
    BOOL isFormat;

    font = BattleRecorderResource_GetFont(p->res);
    msg = BattleRecorderResource_GetMessageData(p->res);
    wordSet = BattleRecorderResource_GetWordSet(p->res);
    BattleRecorderResource_LoadBG(p->res, BATTLE_RECORDER_RESOURCE_BG_RANDOM_MATCH_RECORDS, work->heapId);

    for (i = 0; i < BATTLE_RECORDER_RANDOM_MATCH_MESSAGE_WINDOW_MAX; i++) {
        const BattleRecorderRndMatchMessageWindowData *data = &sBattleRecorderRndMatchFreeWins[i];

        work->messageWindow[i] =
            BattleRecorderMessageWindow_Init(1, data->x, data->y, data->w, data->h, 14, work->que, work->heapId);
        BattleRecorderMessageWindow_SetPosition(work->messageWindow[i], 0, 1,
                                                BATTLE_RECORDER_MESSAGE_WINDOW_POSITION_ABSOLUTE);
        if (BATTLE_RECORDER_RANDOM_MATCH_RECORD_ROW_SINGLE_WINS <= i &&
            i <= BATTLE_RECORDER_RANDOM_MATCH_RECORD_ROW_LAUNCHER_WINS) {
            value = RndMatchData_GetParam(p->record, i - BATTLE_RECORDER_RANDOM_MATCH_RECORD_ROW_SINGLE_WINS,
                                          RANDOM_MATCH_FIELD_WINDOW);
            isFormat = TRUE;
        } else if (BATTLE_RECORDER_RANDOM_MATCH_RECORD_ROW_SINGLE_LOSSES <= i &&
                   i <= BATTLE_RECORDER_RANDOM_MATCH_RECORD_ROW_LAUNCHER_LOSSES) {
            value = RndMatchData_GetParam(p->record, i - BATTLE_RECORDER_RANDOM_MATCH_RECORD_ROW_SINGLE_LOSSES,
                                          RANDOM_MATCH_FIELD_LOSE);
            isFormat = TRUE;
        } else {
            str = GFL_MessageDataLoadStringBufferNew(msg, data->messageID);
            isFormat = FALSE;
        }
        if (isFormat) {
            StringBuf *src = GFL_MessageDataLoadStringBufferNew(msg, data->messageID);

            str = GFL_StringBufCreate(0x80, work->heapId);
            WordSetNumber(wordSet, 0, value, 5, 1, TRUE);
            GFL_WordSetFormatStringBuffer(wordSet, str, src);
            GFL_StringBufFree(src);
        }
        BattleRecorderMessageWindow_PrintBuf(work->messageWindow[i], str, font,
                                             BATTLE_RECORDER_RANDOM_MATCH_PRINT_COLOR);
        GFL_StringBufFree(str);
    }
}

static void BattleRecorderRndMatch_DeletePage(BattleRecorderRndMatchWork *work, BattleRecorderRndMatchProcParam *p) {
    int i;

    for (i = 0; i < BATTLE_RECORDER_RANDOM_MATCH_MESSAGE_WINDOW_MAX; i++) {
        if (work->messageWindow[i] != NULL) {
            BattleRecorderMessageWindow_Exit(work->messageWindow[i]);
            work->messageWindow[i] = NULL;
        }
    }
    BattleRecorderResource_UnloadBG(p->res, BATTLE_RECORDER_RESOURCE_BG_RANDOM_MATCH_RECORDS);
    if (work->text != NULL) {
        BattleRecorderText_Exit(work->text, p->res);
        work->text = NULL;
    }
}

// Makes the menu of the records and the return button on the sub screen
static void BattleRecorderRndMatch_CreateMenu(BattleRecorderRndMatchWork *work, BattleRecorderRndMatchProcParam *p) {
    Font *font;
    WordSet *wordSet;
    MessageData *msg;
    CellActorSetup setup;
    BattleRecorderResourceObjData obj;
    StringBuf *src;
    StringBuf *str;
    PlayerInfo *player;
    int i;

    BattleRecorderResource_LoadOBJ(p->res, BATTLE_RECORDER_RESOURCE_OBJ_CONTROLS_S, work->heapId);
    BattleRecorderResource_LoadBG(p->res, BATTLE_RECORDER_RESOURCE_BG_RANDOM_MATCH_MENU, work->heapId);
    font = BattleRecorderResource_GetFont(p->res);
    msg = BattleRecorderResource_GetMessageData(p->res);
    wordSet = BattleRecorderResource_GetWordSet(p->res);

    MI_CpuFill8(&setup, 0, sizeof(CellActorSetup));
    setup.x = 80;
    setup.y = 168;
    setup.sequence = 0;
    setup.priority = 1;
    BattleRecorderResource_GetObjData(p->res, BATTLE_RECORDER_RESOURCE_OBJ_CONTROLS_S, &obj);
    work->button = BattleRecorderButton_InitEx(&setup, 4, 96, CELL_ACTOR_SURFACE_SUB, p->unit, work->bmpoam, font, msg,
                                               &obj, work->heapId);

    src = GFL_StringBufCreate(0x80, work->heapId);
    str = GFL_StringBufCreate(0x80, work->heapId);
    player = GetGameDataPlayerInfo(p->gameData);

    for (i = 0; i < BATTLE_RECORDER_RANDOM_MATCH_MENU_MAX; i++) {
        const BattleRecorderRndMatchMessageWindowData *data = &sBattleRecorderRndMatchMenuWins[i];

        work->menuWindow[i] =
            BattleRecorderMessageWindow_Init(4, data->x, data->y, data->w, data->h, 14, work->que, work->heapId);
        if (i == BATTLE_RECORDER_RANDOM_MATCH_MENU_ROW_RATING) {
            // The player's name
            GFL_MessageDataLoadStringBuffer(msg, data->messageID, src);
            copyVarForText(wordSet, 0, player);
            GFL_WordSetFormatStringBuffer(wordSet, str, src);
        } else {
            GFL_MessageDataLoadStringBuffer(msg, data->messageID, str);
        }
        BattleRecorderMessageWindow_PrintBuf(work->menuWindow[i], str, font, BATTLE_RECORDER_RANDOM_MATCH_PRINT_COLOR);
    }

    GFL_StringBufFree(src);
    GFL_StringBufFree(str);
}

static void BattleRecorderRndMatch_DeleteMenu(BattleRecorderRndMatchWork *work, BattleRecorderRndMatchProcParam *p) {
    int i;

    for (i = 0; i < BATTLE_RECORDER_RANDOM_MATCH_MENU_MAX; i++) {
        if (work->menuWindow[i] != NULL) {
            BattleRecorderMessageWindow_Exit(work->menuWindow[i]);
            work->menuWindow[i] = NULL;
        }
    }
    if (work->button != NULL) {
        BattleRecorderButton_Exit(work->button);
        work->button = NULL;
    }
    BattleRecorderResource_UnloadOBJ(p->res, BATTLE_RECORDER_RESOURCE_OBJ_CONTROLS_S);
    BattleRecorderResource_UnloadBG(p->res, BATTLE_RECORDER_RESOURCE_BG_RANDOM_MATCH_MENU);
}

// The record of the menu that the touch is on, other than the one shown, or BATTLE_RECORDER_RANDOM_MATCH_PAGE_TOP
static u32 BattleRecorderRndMatch_GetTrgMenu(BattleRecorderRndMatchWork *work, u32 x, u32 y) {
    u32 select = work->select;
    int i;

    for (i = 0; i < BATTLE_RECORDER_RANDOM_MATCH_PAGE_COUNT; i++) {
        if (i != select) {
            const BattleRecorderRndMatchRect *rect = &sBattleRecorderRndMatchMenuRects[i];

            if ((u32)(x - rect->left) <= (u32)(rect->right - rect->left) &&
                (u32)(y - rect->top) <= (u32)(rect->bottom - rect->top)) {
                BattleRecorderPoint pos;

                pos.x = x;
                pos.y = y;
                BattleRecorderBallEffect_Start(work->ballEffect, BATTLE_RECORDER_BALL_EFFECT_SPREAD, &pos);
                GFL_SoundSEPlay(SEQ_SE_BREC_06);
                return i;
            }
        }
    }
    return BATTLE_RECORDER_RANDOM_MATCH_PAGE_TOP;
}
