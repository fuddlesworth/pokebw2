// The Battle Recorder's battle video screen: it shows a battle video's summary (the player, the battle mode, the
// video's number and the Pokémon) or its player's profile, with the buttons to play it, to go back and, for a video of
// the Global Link, to save it. It downloads a video found by its number first, and downloads the whole video when one
// of the Global Link is played. The name is a guess: the ROM gives none, and br_core.c runs it as
// BATTLE_RECORDER_PROCID_RECORD

#include "types.h"
#include "app/battle_recorder/battle_recorder_button.h"
#include "app/battle_recorder/battle_recorder_core.h"
#include "app/battle_recorder/battle_recorder_fade.h"
#include "app/battle_recorder/battle_recorder_net.h"
#include "app/battle_recorder/battle_recorder_overlay.h"
#include "app/battle_recorder/battle_recorder_proc_system.h"
#include "app/battle_recorder/battle_recorder_record_proc.h"
#include "app/battle_recorder/battle_recorder_resource.h"
#include "app/battle_recorder/battle_recorder_util.h"
#include "constants/arc.h"
#include "constants/sound.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/save/save_backup_system.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "pml/pml_pokemon_icon.h"
#include "system/battle/battle_record.h"
#include "system/game/game_data.h"
#include "system/net/net_gds_profile.h"
#include "system/sound/sound_system.h"
#include "system/system_easy_chat.h"
#include "system/ui/ui_bmp_oam.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_word_set.h"

// The buttons on the sub screen
enum {
    BUTTON_RETURN,
    BUTTON_SAVE,
    BUTTON_MAX,
};

// The windows of the summary
enum {
    MESSAGE_WINDOW_NAME,
    MESSAGE_WINDOW_MODE,
    MESSAGE_WINDOW_NUMBER,
    MESSAGE_WINDOW_COUNTER,
    MESSAGE_WINDOW_COUNTER_UNIT,
    MESSAGE_WINDOW_COUNT,
};

// The windows on the sub screen: the title, or the two answers of the question before an unwatched video plays
#define BATTLE_RECORDER_RECORD_TITLE_MAX 2

#define BATTLE_RECORDER_RECORD_PRINT_COLOR 0x3da0

typedef struct {
    BmpOamSystem *bmpoam;
    PrintQueue *que;
    BattleRecorderSequence *seq;
    // For the main and the sub screen
    BattleRecorderBallEffect *ballEffect[2];
    u32 padding14;
    BattleRecorderMessageWindow *text;
    BattleRecorderButton *button[BUTTON_MAX];
    u32 padding24;
    BattleRecorderMessageWindow *title[BATTLE_RECORDER_RECORD_TITLE_MAX];
    BattleRecorderMessageWindow *messageWindow[MESSAGE_WINDOW_COUNT];
    BattleRecorderProfile *profileWindow;
    u32 iconPlt;
    u32 iconCell;
    u32 iconCharacter[BATTLE_RECORD_HEADER_PKM_MAX];
    CellActor *icon[BATTLE_RECORD_HEADER_PKM_MAX];
    // Whether the main screen shows the player's profile instead of the summary
    BOOL isProfile;
    HeapID heapId;
    u16 saveSequence;
    u16 saveSequence2;
    u32 cnt;
    GdsProfile *profile;
    BattleRecHeader *header;
    // Whether the video was watched to its end, without which a saved video has to be marked before it plays
    BOOL isSecure;
    BOOL canSave;
    BattleRecorderRecordProcParam *param;
    BOOL isInfoCreated;
    BOOL isButtonsCreated;
    BOOL isProfileCreated;
    BOOL isTextCreated;
    BOOL isConfirmCreated;
} BattleRecorderRecordWork;

// Where a window is, in tiles, and its message
typedef struct {
    u8 x;
    u8 y;
    u8 w;
    u8 h;
    u32 messageID;
} BattleRecorderRecordMessageWinData;

// Icon position-table rows for the two- and four-Trainer header layouts.
enum {
    BATTLE_RECORDER_RECORD_ICON_LAYOUT_TWO_TRAINERS = 0,
    BATTLE_RECORDER_RECORD_ICON_LAYOUT_FOUR_TRAINERS = 1,
};

static BOOL BattleRecorderRecord_ProcInit(GameProc *proc, u32 *state, void *param, void *work);
static BOOL BattleRecorderRecord_ProcExit(GameProc *proc, u32 *state, void *param, void *work);
static BOOL BattleRecorderRecord_ProcMain(GameProc *proc, u32 *state, void *param, void *work);
static void BattleRecorderRecord_SequenceStart(BattleRecorderSequence *sequenceWork, u32 *sequence, void *workAddress);
static void BattleRecorderRecord_SequenceFadeIn(BattleRecorderSequence *sequenceWork, u32 *sequence, void *workAddress);
static void BattleRecorderRecord_SequenceFadeOut(BattleRecorderSequence *sequenceWork, u32 *sequence,
                                                 void *workAddress);
static void BattleRecorderRecord_SequenceEnd(BattleRecorderSequence *sequenceWork, u32 *sequence, void *workAddress);
static void BattleRecorderRecord_SequenceMain(BattleRecorderSequence *sequenceWork, u32 *sequence, void *workAddress);
static void BattleRecorderRecord_SequenceChangePage(BattleRecorderSequence *sequenceWork, u32 *sequence,
                                                    void *workAddress);
static void BattleRecorderRecord_SequenceDownloadOutline(BattleRecorderSequence *sequenceWork, u32 *sequence,
                                                         void *workAddress);
static void BattleRecorderRecord_SequenceDownloadPlay(BattleRecorderSequence *sequenceWork, u32 *sequence,
                                                      void *workAddress);
static void BattleRecorderRecord_SequenceSecureSave(BattleRecorderSequence *sequenceWork, u32 *sequence,
                                                    void *workAddress);
static void BattleRecorderRecord_SequenceConfirmPlay(BattleRecorderSequence *sequenceWork, u32 *sequence,
                                                     void *workAddress);
static void BattleRecorderRecord_CreateInfo(BattleRecorderRecordWork *work, BattleRecorderRecordProcParam *param);
static void BattleRecorderRecord_CreateIcons(BattleRecorderRecordWork *work, CellActorUnit *unit,
                                             BattleRecHeader *header, HeapID heapId);
static void BattleRecorderRecord_CreateProfile(BattleRecorderRecordWork *work, BattleRecorderRecordProcParam *param);
static void BattleRecorderRecord_DeleteProfile(BattleRecorderRecordWork *work, BattleRecorderRecordProcParam *param);
static void BattleRecorderRecord_DeleteInfo(BattleRecorderRecordWork *work, BattleRecorderRecordProcParam *param);
static void BattleRecorderRecord_CreateButtons(BattleRecorderRecordWork *work, BattleRecorderRecordProcParam *param);
static void BattleRecorderRecord_DeleteButtons(BattleRecorderRecordWork *work, BattleRecorderRecordProcParam *param);
static void BattleRecorderRecord_CreateText(BattleRecorderRecordWork *work, BattleRecorderRecordProcParam *param);
static void BattleRecorderRecord_DeleteText(BattleRecorderRecordWork *work, BattleRecorderRecordProcParam *param);
static void BattleRecorderRecord_CreateConfirm(BattleRecorderRecordWork *work, BattleRecorderRecordProcParam *param);
static void BattleRecorderRecord_DeleteConfirm(BattleRecorderRecordWork *work, BattleRecorderRecordProcParam *param);
static BOOL BattleRecorderRecord_IsMultiMode(BattleRecHeader *header);
static BOOL BattleRecorderRecord_IsCounterMode(BattleRecHeader *header);
static BOOL BattleRecorderRecord_GetTrgChange(BattleRecorderRecordWork *work, u32 x, u32 y);
static BOOL BattleRecorderRecord_GetTrgPlay(BattleRecorderRecordWork *work, u32 x, u32 y);
static BOOL BattleRecorderRecord_GetTrgYes(BattleRecorderRecordWork *work, u32 x, u32 y);
static BOOL BattleRecorderRecord_GetTrgNumber(BattleRecorderRecordWork *work, u32 x, u32 y);

const GameProcFunctions BATTLE_RECORDER_RECORD_PROC_FUNCTIONS = {
    BattleRecorderRecord_ProcInit,
    BattleRecorderRecord_ProcMain,
    BattleRecorderRecord_ProcExit,
};

// The answers of the question before an unwatched video plays. The last two entries are not read: the third is where
// BattleRecorderRecord_CreateButtons puts the title
static const BattleRecorderRecordMessageWinData sBattleRecorderRecordConfirmWins[] = {
    { 4, 6, 9, 2, 0x9f },
    { 18, 6, 9, 2, 0xa0 },
    { 8, 3, 16, 2, 0x71 },
    { 0, 0, 0, 0, 0 },
};

// clang-format off
static const BattleRecorderRecordMessageWinData sBattleRecorderRecordInfoWins[MESSAGE_WINDOW_COUNT] = {
    [MESSAGE_WINDOW_NAME] = { 4, 4, 24, 2, 8 },
    [MESSAGE_WINDOW_MODE] = { 4, 6, 24, 4, 0xa4 },
    [MESSAGE_WINDOW_NUMBER] = { 2, 21, 28, 2, 0xc },
    [MESSAGE_WINDOW_COUNTER] = { 3, 11, 7, 2, 0xa },
    [MESSAGE_WINDOW_COUNTER_UNIT] = { 3, 13, 7, 2, 0xb },
};

// clang-format on

// Where the Pokémon icons go: in two rows of six, or in four groups of three
static const struct {
    s16 x;
    s16 y;
} sBattleRecorderRecordIconPosition[2][BATTLE_RECORD_HEADER_PKM_MAX] = {
    {
        { 24, 152 },
        { 48, 152 },
        { 72, 152 },
        { 96, 152 },
        { 120, 152 },
        { 144, 152 },
        { 88, 104 },
        { 112, 104 },
        { 136, 104 },
        { 160, 104 },
        { 184, 104 },
        { 208, 104 },
    },
    {
        { 24, 136 },
        { 48, 136 },
        { 72, 136 },
        { 144, 136 },
        { 168, 136 },
        { 192, 136 },
        { 40, 160 },
        { 64, 160 },
        { 88, 160 },
        { 160, 160 },
        { 184, 160 },
        { 208, 160 },
    },
};

static BOOL BattleRecorderRecord_ProcInit(GameProc *proc, u32 *state, void *param, void *data) {
    BattleRecorderRecordProcParam *p_param = param;
    BattleRecorderRecordWork *work;
    int i;

    work = GFL_ProcInitSubsystem(proc, sizeof(BattleRecorderRecordWork),
                                 BattleRecorderProcSystem_GetHeapID(p_param->procSystem));
    MI_CpuFill8(work, 0, sizeof(BattleRecorderRecordWork));
    work->heapId = BattleRecorderProcSystem_GetHeapID(p_param->procSystem);
    work->isProfile = FALSE;
    work->param = p_param;

    work->bmpoam = BmpOam_Init(work->heapId, p_param->unit);
    work->que = PrintQueue_CreateDefault(work->heapId);
    work->seq = BattleRecorderSequence_Init(work, NULL, work->heapId);
    for (i = 0; i < 2; i++) {
        work->ballEffect[i] = BattleRecorderBallEffect_Init(p_param->unit, p_param->res, i, work->heapId);
    }

    switch (work->param->mode) {
    case BATTLE_RECORDER_RECORD_MODE_BROWSE: {
        BattleRecorderOutlineData *outline = work->param->outline;

        work->header = &outline->data[outline->select].header;
        work->profile = &work->param->outline->data[work->param->outline->select].profile;
        work->canSave = TRUE;
        if (*work->param->recordReadComplete && work->param->isRecovery) {
            work->param->outline->isSecure[work->param->outline->select] = TRUE;
        }
        work->isSecure = work->param->outline->isSecure[work->param->outline->select];
        break;
    }
    case BATTLE_RECORDER_RECORD_MODE_MINE:
        work->header = BattleRecord_GetHeader();
        work->profile = getVSPlayerAllocation();
        work->isSecure = TRUE;
        work->canSave = FALSE;
        break;
    case BATTLE_RECORDER_RECORD_MODE_OTHER1:
    case BATTLE_RECORDER_RECORD_MODE_OTHER2:
    case BATTLE_RECORDER_RECORD_MODE_OTHER3:
        work->header = BattleRecord_GetHeader();
        work->profile = getVSPlayerAllocation();
        work->isSecure = BattleRecord_GetHeaderValue(work->header, BATTLE_RECORD_HEADER_SECURE, 0);
        work->canSave = FALSE;
        break;
    case BATTLE_RECORDER_RECORD_MODE_CODE_INPUT:
        if (!work->param->isRecovery) {
            // The video is downloaded first
            work->header = NULL;
            work->profile = NULL;
        } else {
            work->header = BattleRecord_GetHeader();
            work->profile = getVSPlayerAllocation();
            work->isSecure = *work->param->recordReadComplete;
        }
        work->canSave = TRUE;
        break;
    }

    if (work->param->mode == BATTLE_RECORDER_RECORD_MODE_CODE_INPUT) {
        if (!work->param->isRecovery) {
            BattleRecorderSequence_SetNext(work->seq, BattleRecorderRecord_SequenceDownloadOutline);
        } else {
            BattleRecorderSequence_SetNext(work->seq, BattleRecorderRecord_SequenceStart);
        }
    } else if ((work->param->mode == BATTLE_RECORDER_RECORD_MODE_OTHER1 ||
                work->param->mode == BATTLE_RECORDER_RECORD_MODE_OTHER2 ||
                work->param->mode == BATTLE_RECORDER_RECORD_MODE_OTHER3) &&
               work->param->isRecovery && *work->param->recordReadComplete && !work->isSecure) {
        // A saved video that has just been watched to its end for the first time is marked
        BattleRecorderSequence_SetNext(work->seq, BattleRecorderRecord_SequenceSecureSave);
    } else {
        BattleRecorderSequence_SetNext(work->seq, BattleRecorderRecord_SequenceStart);
    }
    return TRUE;
}

static BOOL BattleRecorderRecord_ProcExit(GameProc *proc, u32 *state, void *param, void *data) {
    BattleRecorderRecordProcParam *p_param = param;
    BattleRecorderRecordWork *work = data;
    int i;

    BattleRecorderRecord_DeleteProfile(work, p_param);
    BattleRecorderRecord_DeleteInfo(work, p_param);
    BattleRecorderRecord_DeleteButtons(work, p_param);
    BattleRecorderRecord_DeleteText(work, p_param);
    BattleRecorderRecord_DeleteConfirm(work, p_param);
    p_param->isSecure = work->isSecure;

    GFL_BGSystemLoadScript(4);
    GFL_BGSystemLoadScript(1);
    if (work->text != NULL) {
        BattleRecorderText_Exit(work->text, work->param->res);
        work->text = NULL;
    }
    for (i = 0; i < 2; i++) {
        BattleRecorderBallEffect_Exit(work->ballEffect[i]);
    }
    BattleRecorderSequence_Exit(work->seq);
    PrintQueue_Free(work->que);
    BmpOam_Exit(work->bmpoam);
    GFL_ProcReleaseSubsystem(proc);
    return TRUE;
}

static BOOL BattleRecorderRecord_ProcMain(GameProc *proc, u32 *state, void *param, void *data) {
    BattleRecorderRecordWork *work = data;
    int i;

    if (!GameData_CheckEventsPaused(work->param->gameData) &&
        BattleRecorderNet_CheckError(work->param->net) == BATTLE_RECORDER_NET_ERROR_FAILED) {
        BattleRecorderProcSystem_Abort(work->param->procSystem);
        return TRUE;
    }

    BattleRecorderSequence_Main(work->seq);
    if (BattleRecorderSequence_IsEnd(work->seq)) {
        return TRUE;
    }

    for (i = 0; i < 2; i++) {
        BattleRecorderBallEffect_Main(work->ballEffect[i]);
    }
    PrintQueue_Main(work->que);
    for (i = 0; i < BATTLE_RECORDER_RECORD_TITLE_MAX; i++) {
        if (work->title[i] != NULL) {
            BattleRecorderMessageWindow_Main(work->title[i]);
        }
    }
    for (i = 0; i < MESSAGE_WINDOW_COUNT; i++) {
        if (work->messageWindow[i] != NULL) {
            BattleRecorderMessageWindow_Main(work->messageWindow[i]);
        }
    }
    if (work->profileWindow != NULL) {
        BattleRecorderProfile_Main(work->profileWindow);
    }
    if (work->text != NULL) {
        BattleRecorderText_Main(work->text);
    }
    return FALSE;
}

// Makes the screen and fades it in
static void BattleRecorderRecord_SequenceStart(BattleRecorderSequence *sequenceWork, u32 *sequence, void *workAddress) {
    BattleRecorderRecordWork *work = workAddress;

    BattleRecorderRecord_CreateButtons(work, work->param);
    if (work->isProfile) {
        BattleRecorderRecord_CreateProfile(work, work->param);
    } else {
        BattleRecorderRecord_CreateInfo(work, work->param);
    }
    BattleRecorderSequence_SetNext(sequenceWork, BattleRecorderRecord_SequenceFadeIn);
}

static void BattleRecorderRecord_SequenceFadeIn(BattleRecorderSequence *sequenceWork, u32 *sequence,
                                                void *workAddress) {
    enum {
        SEQUENCE_FADEIN_START,
        SEQUENCE_FADEIN_WAIT,
        SEQUENCE_NEXT,
    };
    BattleRecorderRecordWork *work = workAddress;

    switch (*sequence) {
    case SEQUENCE_FADEIN_START:
        BattleRecorderFade_StartFade(work->param->fade, BATTLE_RECORDER_FADE_TYPE_ALPHA_BG012,
                                     BATTLE_RECORDER_FADE_DISPLAY_BOTH, BATTLE_RECORDER_FADE_DIRECTION_IN);
        *sequence = SEQUENCE_FADEIN_WAIT;
        break;
    case SEQUENCE_FADEIN_WAIT:
        if (BattleRecorderFade_IsEnd(work->param->fade)) {
            *sequence = SEQUENCE_NEXT;
        }
        break;
    case SEQUENCE_NEXT:
        BattleRecorderSequence_SetNext(sequenceWork, BattleRecorderRecord_SequenceMain);
        break;
    }
}

static void BattleRecorderRecord_SequenceFadeOut(BattleRecorderSequence *sequenceWork, u32 *sequence,
                                                 void *workAddress) {
    enum {
        SEQUENCE_FADEOUT_START,
        SEQUENCE_FADEOUT_WAIT,
        SEQUENCE_NEXT,
    };
    BattleRecorderRecordWork *work = workAddress;

    switch (*sequence) {
    case SEQUENCE_FADEOUT_START:
        BattleRecorderFade_StartFade(work->param->fade, BATTLE_RECORDER_FADE_TYPE_ALPHA_BG012,
                                     BATTLE_RECORDER_FADE_DISPLAY_BOTH, BATTLE_RECORDER_FADE_DIRECTION_OUT);
        *sequence = SEQUENCE_FADEOUT_WAIT;
        break;
    case SEQUENCE_FADEOUT_WAIT:
        if (BattleRecorderFade_IsEnd(work->param->fade)) {
            *sequence = SEQUENCE_NEXT;
        }
        break;
    case SEQUENCE_NEXT:
        BattleRecorderSequence_SetNext(sequenceWork, BattleRecorderRecord_SequenceEnd);
        break;
    }
}

static void BattleRecorderRecord_SequenceEnd(BattleRecorderSequence *sequenceWork, u32 *sequence, void *workAddress) {
    BattleRecorderRecordWork *work = workAddress;

    if (work->isProfile) {
        BattleRecorderRecord_DeleteProfile(work, work->param);
    } else {
        BattleRecorderRecord_DeleteInfo(work, work->param);
    }
    BattleRecorderRecord_DeleteButtons(work, work->param);
    BattleRecorderSequence_End(sequenceWork);
}

// Waits for the player to touch a button
static void BattleRecorderRecord_SequenceMain(BattleRecorderSequence *sequenceWork, u32 *sequence, void *workAddress) {
    BattleRecorderRecordWork *work = workAddress;
    u32 x;
    u32 y;

    if (GFL_HIDGetTouchPressedPoint(&x, &y)) {
        if (BattleRecorderRecord_GetTrgChange(work, x, y)) {
            work->isProfile ^= 1;
            BattleRecorderSequence_SetNext(sequenceWork, BattleRecorderRecord_SequenceChangePage);
        }
        if (BattleRecorderButton_GetTrg(work->button[BUTTON_RETURN], x, y)) {
            BattleRecorderPoint pos;

            pos.x = x;
            pos.y = y;
            BattleRecorderBallEffect_Start(work->ballEffect[CELL_ACTOR_SURFACE_SUB], BATTLE_RECORDER_BALL_EFFECT_SPREAD,
                                           &pos);
            work->param->result = BATTLE_RECORDER_RECORD_RESULT_NONE;
            BattleRecorderProcSystem_Pop(work->param->procSystem);
            BattleRecorderSequence_SetNext(sequenceWork, BattleRecorderRecord_SequenceFadeOut);
        }
        if (work->button[BUTTON_SAVE] != NULL && BattleRecorderButton_GetTrg(work->button[BUTTON_SAVE], x, y)) {
            BattleRecorderPoint pos;

            pos.x = x;
            pos.y = y;
            BattleRecorderBallEffect_Start(work->ballEffect[CELL_ACTOR_SURFACE_SUB], BATTLE_RECORDER_BALL_EFFECT_SPREAD,
                                           &pos);
            BattleRecorderProcSystem_Push(work->param->procSystem, BATTLE_RECORDER_PROCID_BATTLE_VIDEO_SAVE);
            work->param->videoNumber = BattleRecord_GetHeaderValue(work->header, BATTLE_RECORD_HEADER_DATA_NUMBER, 0);
            BattleRecorderSequence_SetNext(sequenceWork, BattleRecorderRecord_SequenceFadeOut);
        }
        if (BattleRecorderRecord_GetTrgPlay(work, x, y)) {
            if (work->param->mode == BATTLE_RECORDER_RECORD_MODE_BROWSE ||
                work->param->mode == BATTLE_RECORDER_RECORD_MODE_CODE_INPUT) {
                BattleRecorderSequence_SetNext(sequenceWork, BattleRecorderRecord_SequenceDownloadPlay);
            } else if (!work->isSecure) {
                BattleRecorderSequence_SetNext(sequenceWork, BattleRecorderRecord_SequenceConfirmPlay);
            } else {
                work->param->result = BATTLE_RECORDER_RECORD_RESULT_PLAY_VIDEO;
                BattleRecorderProcSystem_Interrupt(work->param->procSystem);
                BattleRecorderSequence_SetNext(sequenceWork, BattleRecorderRecord_SequenceFadeOut);
            }
        }
    }
}

// Swaps the summary and the profile on the main screen
static void BattleRecorderRecord_SequenceChangePage(BattleRecorderSequence *sequenceWork, u32 *sequence,
                                                    void *workAddress) {
    enum {
        SEQUENCE_FADEOUT_START,
        SEQUENCE_FADEOUT_WAIT,
        SEQUENCE_CHANGE,
        SEQUENCE_FADEIN_WAIT,
    };
    BattleRecorderRecordWork *work = workAddress;

    switch (*sequence) {
    case SEQUENCE_FADEOUT_START:
        BattleRecorderFade_StartFade(work->param->fade, BATTLE_RECORDER_FADE_TYPE_ALPHA_BG012,
                                     BATTLE_RECORDER_FADE_DISPLAY_MAIN, BATTLE_RECORDER_FADE_DIRECTION_OUT);
        (*sequence)++;
        break;
    case SEQUENCE_FADEOUT_WAIT:
        if (BattleRecorderFade_IsEnd(work->param->fade)) {
            (*sequence)++;
        }
        break;
    case SEQUENCE_CHANGE: {
        Font *font = BattleRecorderResource_GetFont(work->param->res);
        MessageData *msg = BattleRecorderResource_GetMessageData(work->param->res);

        if (work->isProfile) {
            BattleRecorderRecord_DeleteInfo(work, work->param);
            BattleRecorderMessageWindow_Print(work->title[0], msg, 0x72, font, BATTLE_RECORDER_RECORD_PRINT_COLOR);
            BattleRecorderRecord_CreateProfile(work, work->param);
        } else {
            BattleRecorderRecord_DeleteProfile(work, work->param);
            BattleRecorderMessageWindow_Print(work->title[0], msg, 0x71, font, BATTLE_RECORDER_RECORD_PRINT_COLOR);
            BattleRecorderRecord_CreateInfo(work, work->param);
        }
        BattleRecorderFade_StartFade(work->param->fade, BATTLE_RECORDER_FADE_TYPE_ALPHA_BG012,
                                     BATTLE_RECORDER_FADE_DISPLAY_MAIN, BATTLE_RECORDER_FADE_DIRECTION_IN);
        (*sequence)++;
        break;
    }
    case SEQUENCE_FADEIN_WAIT:
        if (BattleRecorderFade_IsEnd(work->param->fade)) {
            BattleRecorderSequence_SetNext(sequenceWork, BattleRecorderRecord_SequenceMain);
        }
        break;
    }
}

// Downloads the video of the number the player entered and shows it, or shows the error and goes back
static void BattleRecorderRecord_SequenceDownloadOutline(BattleRecorderSequence *sequenceWork, u32 *sequence,
                                                         void *workAddress) {
    enum {
        SEQUENCE_INIT,
        SEQUENCE_FADEIN_START,
        SEQUENCE_FADEIN_WAIT,
        SEQUENCE_DOWNLOAD_START,
        SEQUENCE_DOWNLOAD_WAIT,
        SEQUENCE_DOWNLOAD_END,
        SEQUENCE_FADEOUT_START,
        SEQUENCE_FADEOUT_WAIT,
        SEQUENCE_INFO_FADEIN_START,
        SEQUENCE_INFO_FADEIN_WAIT,
        SEQUENCE_NEXT,
        SEQUENCE_MESSAGE_WAIT,
        SEQUENCE_ERROR_FADEOUT_START,
        SEQUENCE_ERROR_FADEOUT_WAIT,
        SEQUENCE_ERROR_END,
    };
    BattleRecorderRecordWork *work = workAddress;

    switch (*sequence) {
    case SEQUENCE_INIT:
        BattleRecorderRecord_CreateText(work, work->param);
        BattleRecorderText_Print(work->text, work->param->res, 0x14b);
        *sequence = SEQUENCE_FADEIN_START;
        break;
    case SEQUENCE_FADEIN_START:
        BattleRecorderFade_StartFade(work->param->fade, BATTLE_RECORDER_FADE_TYPE_ALPHA_BG012,
                                     BATTLE_RECORDER_FADE_DISPLAY_BOTH, BATTLE_RECORDER_FADE_DIRECTION_IN);
        *sequence = SEQUENCE_FADEIN_WAIT;
        break;
    case SEQUENCE_FADEIN_WAIT:
        if (BattleRecorderFade_IsEnd(work->param->fade)) {
            *sequence = SEQUENCE_DOWNLOAD_START;
        }
        break;
    case SEQUENCE_DOWNLOAD_START: {
        BattleRecorderNetRequestParam req;

        MI_CpuFill8(&req, 0, sizeof(BattleRecorderNetRequestParam));
        req.dataNumber = work->param->videoNumber;
        BattleRecorderNet_StartRequest(work->param->net, BATTLE_RECORDER_NET_REQUEST_DOWNLOAD_VIDEO, &req);
        work->cnt = 0;
        *sequence = SEQUENCE_DOWNLOAD_WAIT;
        break;
    }
    case SEQUENCE_DOWNLOAD_WAIT:
        // The balls turn for at least 96 frames
        work->cnt++;
        if (BattleRecorderNet_IsRequestEnd(work->param->net) && work->cnt > 96) {
            BattleRecorderBallEffect_Start(work->ballEffect[CELL_ACTOR_SURFACE_MAIN], BATTLE_RECORDER_BALL_EFFECT_NONE,
                                           NULL);
            *sequence = SEQUENCE_DOWNLOAD_END;
        }
        break;
    case SEQUENCE_DOWNLOAD_END: {
        u32 messageID;

        if (!BattleRecorderNet_GetResultMessage(work->param->net, &messageID)) {
            BattleRecVideo *video;
            u32 value;

            if (BattleRecorderNet_GetDownloadVideo(work->param->net, &video, &value)) {
                work->profile = (GdsProfile *)video->profile;
                work->header = &video->header;
                *sequence = SEQUENCE_FADEOUT_START;
            } else {
                BattleRecorderText_Print(work->text, work->param->res, 0x114);
                *sequence = SEQUENCE_MESSAGE_WAIT;
            }
        } else {
            BattleRecorderText_Print(work->text, work->param->res, messageID);
            *sequence = SEQUENCE_MESSAGE_WAIT;
        }
        break;
    }
    case SEQUENCE_MESSAGE_WAIT:
        if (GFL_HIDIsTouchPressed()) {
            u32 x;
            u32 y;
            BattleRecorderPoint pos;

            GFL_HIDGetTouchPressedPoint(&x, &y);
            pos.x = x;
            pos.y = y;
            BattleRecorderBallEffect_Start(work->ballEffect[CELL_ACTOR_SURFACE_SUB], BATTLE_RECORDER_BALL_EFFECT_SPREAD,
                                           &pos);
            GFL_SoundSEPlay(SEQ_SE_BREC_06);
            BattleRecorderProcSystem_Pop(work->param->procSystem);
            *sequence = SEQUENCE_ERROR_FADEOUT_START;
        }
        break;
    case SEQUENCE_FADEOUT_START:
        BattleRecorderFade_StartFade(work->param->fade, BATTLE_RECORDER_FADE_TYPE_ALPHA_BG012,
                                     BATTLE_RECORDER_FADE_DISPLAY_BOTH, BATTLE_RECORDER_FADE_DIRECTION_OUT);
        *sequence = SEQUENCE_FADEOUT_WAIT;
        break;
    case SEQUENCE_FADEOUT_WAIT:
        if (BattleRecorderFade_IsEnd(work->param->fade)) {
            BattleRecorderRecord_DeleteText(work, work->param);
            BattleRecorderRecord_CreateButtons(work, work->param);
            BattleRecorderRecord_CreateInfo(work, work->param);
            *sequence = SEQUENCE_INFO_FADEIN_START;
        }
        break;
    case SEQUENCE_INFO_FADEIN_START:
        BattleRecorderFade_StartFade(work->param->fade, BATTLE_RECORDER_FADE_TYPE_ALPHA_BG012,
                                     BATTLE_RECORDER_FADE_DISPLAY_BOTH, BATTLE_RECORDER_FADE_DIRECTION_IN);
        *sequence = SEQUENCE_INFO_FADEIN_WAIT;
        break;
    case SEQUENCE_INFO_FADEIN_WAIT:
        if (BattleRecorderFade_IsEnd(work->param->fade)) {
            *sequence = SEQUENCE_NEXT;
        }
        break;
    case SEQUENCE_NEXT:
        BattleRecorderSequence_SetNext(sequenceWork, BattleRecorderRecord_SequenceMain);
        break;
    case SEQUENCE_ERROR_FADEOUT_START:
        BattleRecorderFade_StartFade(work->param->fade, BATTLE_RECORDER_FADE_TYPE_ALPHA_BG012,
                                     BATTLE_RECORDER_FADE_DISPLAY_BOTH, BATTLE_RECORDER_FADE_DIRECTION_OUT);
        *sequence = SEQUENCE_ERROR_FADEOUT_WAIT;
        break;
    case SEQUENCE_ERROR_FADEOUT_WAIT:
        if (BattleRecorderFade_IsEnd(work->param->fade)) {
            *sequence = SEQUENCE_ERROR_END;
        }
        break;
    case SEQUENCE_ERROR_END:
        BattleRecorderRecord_DeleteText(work, work->param);
        BattleRecorderSequence_End(sequenceWork);
        break;
    }
}

// Downloads the whole video of the Global Link and leaves to play it, or shows the error and the screen again
static void BattleRecorderRecord_SequenceDownloadPlay(BattleRecorderSequence *sequenceWork, u32 *sequence,
                                                      void *workAddress) {
    enum {
        SEQUENCE_FADEOUT_START,
        SEQUENCE_FADEOUT_WAIT,
        SEQUENCE_CHANGE,
        SEQUENCE_FADEIN_START,
        SEQUENCE_FADEIN_WAIT,
        SEQUENCE_DOWNLOAD_START,
        SEQUENCE_DOWNLOAD_WAIT,
        SEQUENCE_DOWNLOAD_END,
        SEQUENCE_PLAY_FADEOUT_START,
        SEQUENCE_PLAY_FADEOUT_WAIT,
        SEQUENCE_PLAY_END,
        SEQUENCE_MESSAGE_WAIT,
        SEQUENCE_ERROR_FADEOUT_START,
        SEQUENCE_ERROR_FADEOUT_WAIT,
        SEQUENCE_ERROR_END,
    };
    BattleRecorderRecordWork *work = workAddress;

    switch (*sequence) {
    case SEQUENCE_FADEOUT_START:
        BattleRecorderFade_StartFade(work->param->fade, BATTLE_RECORDER_FADE_TYPE_ALPHA_BG012,
                                     BATTLE_RECORDER_FADE_DISPLAY_BOTH, BATTLE_RECORDER_FADE_DIRECTION_OUT);
        *sequence = SEQUENCE_FADEOUT_WAIT;
        break;
    case SEQUENCE_FADEOUT_WAIT:
        if (BattleRecorderFade_IsEnd(work->param->fade)) {
            *sequence = SEQUENCE_CHANGE;
        }
        break;
    case SEQUENCE_CHANGE:
        if (work->isProfile) {
            BattleRecorderRecord_DeleteProfile(work, work->param);
        } else {
            BattleRecorderRecord_DeleteInfo(work, work->param);
        }
        BattleRecorderRecord_DeleteButtons(work, work->param);
        BattleRecorderRecord_CreateText(work, work->param);
        BattleRecorderText_Print(work->text, work->param->res, 0x14b);
        *sequence = SEQUENCE_FADEIN_START;
        break;
    case SEQUENCE_FADEIN_START:
        BattleRecorderFade_StartFade(work->param->fade, BATTLE_RECORDER_FADE_TYPE_ALPHA_BG012,
                                     BATTLE_RECORDER_FADE_DISPLAY_BOTH, BATTLE_RECORDER_FADE_DIRECTION_IN);
        *sequence = SEQUENCE_FADEIN_WAIT;
        break;
    case SEQUENCE_FADEIN_WAIT:
        if (BattleRecorderFade_IsEnd(work->param->fade)) {
            *sequence = SEQUENCE_DOWNLOAD_START;
        }
        break;
    case SEQUENCE_DOWNLOAD_START: {
        BattleRecorderNetRequestParam req;

        MI_CpuFill8(&req, 0, sizeof(BattleRecorderNetRequestParam));
        req.dataNumber = BattleRecord_GetHeaderValue(work->header, BATTLE_RECORD_HEADER_DATA_NUMBER, 0);
        BattleRecorderNet_StartRequest(work->param->net, BATTLE_RECORDER_NET_REQUEST_DOWNLOAD_VIDEO, &req);
        work->cnt = 0;
        *sequence = SEQUENCE_DOWNLOAD_WAIT;
        break;
    }
    case SEQUENCE_DOWNLOAD_WAIT:
        work->cnt++;
        if (BattleRecorderNet_IsRequestEnd(work->param->net) && work->cnt > 96) {
            BattleRecorderBallEffect_Start(work->ballEffect[CELL_ACTOR_SURFACE_MAIN], BATTLE_RECORDER_BALL_EFFECT_NONE,
                                           NULL);
            *sequence = SEQUENCE_DOWNLOAD_END;
        }
        break;
    case SEQUENCE_DOWNLOAD_END: {
        u32 messageID;

        if (!BattleRecorderNet_GetResultMessage(work->param->net, &messageID)) {
            u32 value;
            BattleRecVideo *video;

            if (BattleRecorderNet_GetDownloadVideo(work->param->net, &video, &value)) {
                BattleRecord_StoreDownloaded((GdsProfile *)video->profile, &video->header, &video->body,
                                             GameData_GetSaveControl(work->param->gameData));
                *work->param->downloadedVideoNumberLowWord = (s32)value;
                work->param->result = BATTLE_RECORDER_RECORD_RESULT_PLAY_VIDEO;
                BattleRecorderProcSystem_Interrupt(work->param->procSystem);
                *sequence = SEQUENCE_PLAY_FADEOUT_START;
            } else {
                BattleRecorderText_Print(work->text, work->param->res, 0x114);
                *sequence = SEQUENCE_MESSAGE_WAIT;
            }
        } else {
            BattleRecorderText_Print(work->text, work->param->res, messageID);
            *sequence = SEQUENCE_MESSAGE_WAIT;
        }
        break;
    }
    case SEQUENCE_MESSAGE_WAIT:
        if (GFL_HIDIsTouchPressed()) {
            u32 x;
            u32 y;
            BattleRecorderPoint pos;

            GFL_HIDGetTouchPressedPoint(&x, &y);
            pos.x = x;
            pos.y = y;
            BattleRecorderBallEffect_Start(work->ballEffect[CELL_ACTOR_SURFACE_SUB], BATTLE_RECORDER_BALL_EFFECT_SPREAD,
                                           &pos);
            GFL_SoundSEPlay(SEQ_SE_BREC_06);
            *sequence = SEQUENCE_ERROR_FADEOUT_START;
        }
        break;
    case SEQUENCE_PLAY_FADEOUT_START:
        BattleRecorderFade_StartFade(work->param->fade, BATTLE_RECORDER_FADE_TYPE_ALPHA_BG012,
                                     BATTLE_RECORDER_FADE_DISPLAY_BOTH, BATTLE_RECORDER_FADE_DIRECTION_OUT);
        *sequence = SEQUENCE_PLAY_FADEOUT_WAIT;
        break;
    case SEQUENCE_PLAY_FADEOUT_WAIT:
        if (BattleRecorderFade_IsEnd(work->param->fade)) {
            *sequence = SEQUENCE_PLAY_END;
        }
        break;
    case SEQUENCE_PLAY_END:
        if (!GFL_SoundIsPlaying(SEQ_SE_BREC_04)) {
            BattleRecorderRecord_DeleteText(work, work->param);
            BattleRecorderSequence_End(work->seq);
        }
        break;
    case SEQUENCE_ERROR_FADEOUT_START:
        BattleRecorderFade_StartFade(work->param->fade, BATTLE_RECORDER_FADE_TYPE_ALPHA_BG012,
                                     BATTLE_RECORDER_FADE_DISPLAY_BOTH, BATTLE_RECORDER_FADE_DIRECTION_OUT);
        *sequence = SEQUENCE_ERROR_FADEOUT_WAIT;
        break;
    case SEQUENCE_ERROR_FADEOUT_WAIT:
        if (BattleRecorderFade_IsEnd(work->param->fade)) {
            *sequence = SEQUENCE_ERROR_END;
        }
        break;
    case SEQUENCE_ERROR_END:
        BattleRecorderRecord_DeleteText(work, work->param);
        BattleRecorderSequence_SetNext(sequenceWork, BattleRecorderRecord_SequenceStart);
        break;
    }
}

// Marks the saved video as watched to its end, then shows the screen
static void BattleRecorderRecord_SequenceSecureSave(BattleRecorderSequence *sequenceWork, u32 *sequence,
                                                    void *workAddress) {
    enum {
        SEQUENCE_FADEIN_START,
        SEQUENCE_FADEIN_WAIT,
        SEQUENCE_WAIT,
        SEQUENCE_SAVE_INIT,
        SEQUENCE_SAVE_MAIN,
        SEQUENCE_FADEOUT_START,
        SEQUENCE_FADEOUT_WAIT,
        SEQUENCE_END,
    };
    BattleRecorderRecordWork *work = workAddress;

    switch (*sequence) {
    case SEQUENCE_FADEIN_START:
        BattleRecorderRecord_CreateText(work, work->param);
        BattleRecorderText_Print(work->text, work->param->res, 0x152);
        BattleRecorderFade_StartFade(work->param->fade, BATTLE_RECORDER_FADE_TYPE_ALPHA_BG012,
                                     BATTLE_RECORDER_FADE_DISPLAY_BOTH, BATTLE_RECORDER_FADE_DIRECTION_IN);
        *sequence = SEQUENCE_FADEIN_WAIT;
        break;
    case SEQUENCE_FADEIN_WAIT:
        if (BattleRecorderFade_IsEnd(work->param->fade)) {
            *sequence = SEQUENCE_WAIT;
        }
        break;
    case SEQUENCE_WAIT:
        *sequence = SEQUENCE_SAVE_INIT;
        break;
    case SEQUENCE_SAVE_INIT:
        work->saveSequence = 0;
        work->saveSequence2 = 0;
        *sequence = SEQUENCE_SAVE_MAIN;
        break;
    case SEQUENCE_SAVE_MAIN:
        // GFL_ASSERT written out: the game prints the names this code had before, for
        // BATTLE_RECORDER_RECODE_PROC_OTHER_02 (BR_RECODE_PROC_OTHER_02)
        if (!(work->param->mode <= BATTLE_RECORDER_RECODE_PROC_OTHER_02)) {
            GFL_DebugAssertFail("", 0, "p_wk->p_param->mode <= BR_RECODE_PROC_OTHER_02");
        }
        if (BattleRecordOv_SaveSecureVideo(work->param->gameData, work->param->mode, &work->saveSequence,
                                           &work->saveSequence2, work->heapId) == SAVE_RESULT_OK) {
            BattleRecord_DecryptBody();
            work->isSecure = BattleRecord_GetHeaderValue(work->header, BATTLE_RECORD_HEADER_SECURE, 0);
            *sequence = SEQUENCE_FADEOUT_START;
        }
        break;
    case SEQUENCE_FADEOUT_START:
        BattleRecorderFade_StartFade(work->param->fade, BATTLE_RECORDER_FADE_TYPE_ALPHA_BG012,
                                     BATTLE_RECORDER_FADE_DISPLAY_BOTH, BATTLE_RECORDER_FADE_DIRECTION_OUT);
        *sequence = SEQUENCE_FADEOUT_WAIT;
        break;
    case SEQUENCE_FADEOUT_WAIT:
        if (BattleRecorderFade_IsEnd(work->param->fade)) {
            *sequence = SEQUENCE_END;
        }
        break;
    case SEQUENCE_END:
        BattleRecorderRecord_DeleteText(work, work->param);
        BattleRecorderSequence_SetNext(sequenceWork, BattleRecorderRecord_SequenceStart);
        break;
    }
}

// Asks before a saved video that was never watched to its end plays, since the game is saved first
static void BattleRecorderRecord_SequenceConfirmPlay(BattleRecorderSequence *sequenceWork, u32 *sequence,
                                                     void *workAddress) {
    enum {
        SEQUENCE_FADEOUT_START,
        SEQUENCE_FADEOUT_WAIT,
        SEQUENCE_CHANGE,
        SEQUENCE_FADEIN_START,
        SEQUENCE_FADEIN_WAIT,
        SEQUENCE_WAIT,
        SEQUENCE_INPUT,
        SEQUENCE_YES_FADEOUT_START,
        SEQUENCE_YES_FADEOUT_WAIT,
        SEQUENCE_YES_END,
        SEQUENCE_NO_FADEOUT_START,
        SEQUENCE_NO_FADEOUT_WAIT,
        SEQUENCE_NO_END,
        SEQUENCE_SAVE_INIT,
        SEQUENCE_SAVE_FADEIN_START,
        SEQUENCE_SAVE_FADEIN_WAIT,
        SEQUENCE_SAVE_WAIT,
        SEQUENCE_SAVE_START,
        SEQUENCE_SAVE_MAIN,
        SEQUENCE_PLAY_FADEOUT_START,
        SEQUENCE_PLAY_FADEOUT_WAIT,
        SEQUENCE_PLAY_END,
    };
    BattleRecorderRecordWork *work = workAddress;

    switch (*sequence) {
    case SEQUENCE_FADEOUT_START:
        BattleRecorderFade_StartFade(work->param->fade, BATTLE_RECORDER_FADE_TYPE_ALPHA_BG012,
                                     BATTLE_RECORDER_FADE_DISPLAY_BOTH, BATTLE_RECORDER_FADE_DIRECTION_OUT);
        *sequence = SEQUENCE_FADEOUT_WAIT;
        break;
    case SEQUENCE_FADEOUT_WAIT:
        if (BattleRecorderFade_IsEnd(work->param->fade)) {
            *sequence = SEQUENCE_CHANGE;
        }
        break;
    case SEQUENCE_CHANGE:
        if (work->isProfile) {
            BattleRecorderRecord_DeleteProfile(work, work->param);
        } else {
            BattleRecorderRecord_DeleteInfo(work, work->param);
        }
        BattleRecorderRecord_DeleteButtons(work, work->param);
        BattleRecorderRecord_CreateConfirm(work, work->param);
        *sequence = SEQUENCE_FADEIN_START;
        break;
    case SEQUENCE_FADEIN_START:
        BattleRecorderFade_StartFade(work->param->fade, BATTLE_RECORDER_FADE_TYPE_ALPHA_BG012,
                                     BATTLE_RECORDER_FADE_DISPLAY_BOTH, BATTLE_RECORDER_FADE_DIRECTION_IN);
        (*sequence)++;
        break;
    case SEQUENCE_FADEIN_WAIT:
        if (BattleRecorderFade_IsEnd(work->param->fade)) {
            (*sequence)++;
        }
        break;
    case SEQUENCE_WAIT:
        (*sequence)++;
        break;
    case SEQUENCE_INPUT: {
        u32 x;
        u32 y;

        if (GFL_HIDGetTouchPressedPoint(&x, &y)) {
            if (BattleRecorderRecord_GetTrgYes(work, x, y)) {
                *sequence = SEQUENCE_YES_FADEOUT_START;
            } else if (BattleRecorderRecord_GetTrgNumber(work, x, y)) {
                *sequence = SEQUENCE_NO_FADEOUT_START;
            }
        }
        break;
    }
    case SEQUENCE_YES_FADEOUT_START:
        BattleRecorderFade_StartFade(work->param->fade, BATTLE_RECORDER_FADE_TYPE_ALPHA_BG012,
                                     BATTLE_RECORDER_FADE_DISPLAY_BOTH, BATTLE_RECORDER_FADE_DIRECTION_OUT);
        (*sequence)++;
        break;
    case SEQUENCE_YES_FADEOUT_WAIT:
        if (BattleRecorderFade_IsEnd(work->param->fade)) {
            (*sequence)++;
        }
        break;
    case SEQUENCE_YES_END:
        BattleRecorderRecord_DeleteConfirm(work, work->param);
        *sequence = SEQUENCE_SAVE_INIT;
        break;
    case SEQUENCE_NO_FADEOUT_START:
        BattleRecorderFade_StartFade(work->param->fade, BATTLE_RECORDER_FADE_TYPE_ALPHA_BG012,
                                     BATTLE_RECORDER_FADE_DISPLAY_BOTH, BATTLE_RECORDER_FADE_DIRECTION_OUT);
        (*sequence)++;
        break;
    case SEQUENCE_NO_FADEOUT_WAIT:
        if (BattleRecorderFade_IsEnd(work->param->fade)) {
            (*sequence)++;
        }
        break;
    case SEQUENCE_NO_END:
        BattleRecorderRecord_DeleteConfirm(work, work->param);
        BattleRecorderSequence_SetNext(sequenceWork, BattleRecorderRecord_SequenceStart);
        break;
    case SEQUENCE_SAVE_INIT:
        BattleRecorderRecord_CreateText(work, work->param);
        *sequence = SEQUENCE_SAVE_FADEIN_START;
        break;
    case SEQUENCE_SAVE_FADEIN_START:
        BattleRecorderText_Print(work->text, work->param->res, 0x152);
        BattleRecorderFade_StartFade(work->param->fade, BATTLE_RECORDER_FADE_TYPE_ALPHA_BG012,
                                     BATTLE_RECORDER_FADE_DISPLAY_BOTH, BATTLE_RECORDER_FADE_DIRECTION_IN);
        *sequence = SEQUENCE_SAVE_FADEIN_WAIT;
        break;
    case SEQUENCE_SAVE_FADEIN_WAIT:
        if (BattleRecorderFade_IsEnd(work->param->fade)) {
            *sequence = SEQUENCE_SAVE_WAIT;
        }
        break;
    case SEQUENCE_SAVE_WAIT:
        *sequence = SEQUENCE_SAVE_START;
        break;
    case SEQUENCE_SAVE_START:
        GameData_StartSave(work->param->gameData);
        *sequence = SEQUENCE_SAVE_MAIN;
        break;
    case SEQUENCE_SAVE_MAIN:
        if (GameData_UpdateSave(work->param->gameData) == SAVE_RESULT_OK) {
            BattleRecorderBallEffect_Start(work->ballEffect[CELL_ACTOR_SURFACE_MAIN], BATTLE_RECORDER_BALL_EFFECT_NONE,
                                           NULL);
            *sequence = SEQUENCE_PLAY_FADEOUT_START;
        }
        break;
    case SEQUENCE_PLAY_FADEOUT_START:
        BattleRecorderFade_StartFade(work->param->fade, BATTLE_RECORDER_FADE_TYPE_ALPHA_BG012,
                                     BATTLE_RECORDER_FADE_DISPLAY_BOTH, BATTLE_RECORDER_FADE_DIRECTION_OUT);
        *sequence = SEQUENCE_PLAY_FADEOUT_WAIT;
        break;
    case SEQUENCE_PLAY_FADEOUT_WAIT:
        if (BattleRecorderFade_IsEnd(work->param->fade)) {
            *sequence = SEQUENCE_PLAY_END;
        }
        break;
    case SEQUENCE_PLAY_END:
        if (!GFL_SoundIsPlaying(SEQ_SE_BREC_04)) {
            BattleRecorderRecord_DeleteText(work, work->param);
            work->param->result = BATTLE_RECORDER_RECORD_RESULT_PLAY_VIDEO;
            BattleRecorderProcSystem_Interrupt(work->param->procSystem);
            BattleRecorderSequence_End(sequenceWork);
        }
        break;
    }
}

// Makes the summary of the video on the main screen
static void BattleRecorderRecord_CreateInfo(BattleRecorderRecordWork *work, BattleRecorderRecordProcParam *param) {
    int i;
    Font *font;
    MessageData *msg;
    WordSet *wordSet;
    BOOL isPrint;
    StringBuf *str;

    if (work->isInfoCreated) {
        return;
    }
    work->isInfoCreated = TRUE;

    if (BattleRecorderRecord_IsMultiMode(work->header)) {
        BattleRecorderResource_LoadBG(param->res, BATTLE_RECORDER_RESOURCE_BG_RECORD_INFO_SMALL_TEAM, work->heapId);
    } else {
        BattleRecorderResource_LoadBG(param->res, BATTLE_RECORDER_RESOURCE_BG_RECORD_INFO, work->heapId);
    }
    font = BattleRecorderResource_GetFont(param->res);
    msg = BattleRecorderResource_GetMessageData(param->res);
    wordSet = BattleRecorderResource_GetWordSet(param->res);

    for (i = 0; i < MESSAGE_WINDOW_COUNT; i++) {
        const BattleRecorderRecordMessageWinData *data = &sBattleRecorderRecordInfoWins[i];

        work->messageWindow[i] =
            BattleRecorderMessageWindow_Init(1, data->x, data->y, data->w, data->h, 14, work->que, work->heapId);
        switch (i) {
        case MESSAGE_WINDOW_NAME: {
            StringBuf *name;
            StringBuf *src;

            str = GFL_StringBufCreate(0x80, work->heapId);
            name = GdsProfile_CreateNameStringBuf(work->profile, work->heapId);
            src = GFL_MessageDataLoadStringBufferNew(msg, data->messageID);
            GFL_WordSetSetStringBuffer(wordSet, 0, name, GdsProfile_GetSex(work->profile), 1, 2);
            GFL_WordSetFormatStringBuffer(wordSet, str, src);
            GFL_StringBufFree(name);
            GFL_StringBufFree(src);
            BattleRecorderMessageWindow_SetPosition(work->messageWindow[i], 0, 1,
                                                    BATTLE_RECORDER_MESSAGE_WINDOW_POSITION_ABSOLUTE);
            isPrint = TRUE;
            break;
        }
        case MESSAGE_WINDOW_MODE: {
            u32 mode = BattleRecord_GetHeaderValue(work->header, BATTLE_RECORD_HEADER_MODE, 0);

            str = GFL_MessageDataLoadStringBufferNew(msg, mode + data->messageID);
            BattleRecorderMessageWindow_SetPosition(work->messageWindow[i], 0, 1,
                                                    BATTLE_RECORDER_MESSAGE_WINDOW_POSITION_ABSOLUTE);
            isPrint = TRUE;
            break;
        }
        case MESSAGE_WINDOW_NUMBER: {
            // The video's number is shown as 12-34567-89012
            u64 number = BattleRecord_GetHeaderValue(work->header, BATTLE_RECORD_HEADER_DATA_NUMBER, 0);
            u32 low;
            u32 middle;
            u32 high;
            EasyChatData easyChat;
            StringBuf *intro;
            StringBuf *src;

            low = number % 100000;
            number /= 100000;
            middle = number % 100000;
            number /= 100000;
            high = number;

            intro = GdsProfile_GetIntroduction(work->profile, &easyChat, work->heapId);
            if (intro != NULL) {
                src = GFL_MessageDataLoadStringBufferNew(msg, 0xd);
                GFL_StringBufFree(intro);
            } else {
                src = GFL_MessageDataLoadStringBufferNew(msg, data->messageID);
            }
            str = GFL_StringBufCreate(0x80, work->heapId);
            WordSetNumber(wordSet, 2, low, 5, 2, TRUE);
            WordSetNumber(wordSet, 1, middle, 5, 2, TRUE);
            WordSetNumber(wordSet, 0, high, 2, 2, TRUE);
            GFL_WordSetFormatStringBuffer(wordSet, str, src);
            BattleRecorderMessageWindow_SetPosition(work->messageWindow[i], 0, 1,
                                                    BATTLE_RECORDER_MESSAGE_WINDOW_POSITION_ABSOLUTE);
            GFL_StringBufFree(src);
            isPrint = TRUE;
            break;
        }
        case MESSAGE_WINDOW_COUNTER:
            if (BattleRecorderRecord_IsCounterMode(work->header)) {
                u32 counter = BattleRecord_GetHeaderValue(work->header, BATTLE_RECORD_HEADER_COUNTER, 0);
                StringBuf *src;

                str = GFL_StringBufCreate(0x80, work->heapId);
                src = GFL_MessageDataLoadStringBufferNew(msg, data->messageID);
                WordSetNumber(wordSet, 0, counter, 4, 0, TRUE);
                GFL_WordSetFormatStringBuffer(wordSet, str, src);
                GFL_StringBufFree(src);
                BattleRecorderMessageWindow_SetPosition(work->messageWindow[i], 0, 1,
                                                        BATTLE_RECORDER_MESSAGE_WINDOW_POSITION_WH_CENTER);
                isPrint = TRUE;
            } else {
                isPrint = FALSE;
            }
            break;
        case MESSAGE_WINDOW_COUNTER_UNIT:
            if (BattleRecorderRecord_IsCounterMode(work->header)) {
                str = GFL_MessageDataLoadStringBufferNew(msg, data->messageID);
                BattleRecorderMessageWindow_SetPosition(work->messageWindow[i], 0, 1,
                                                        BATTLE_RECORDER_MESSAGE_WINDOW_POSITION_WH_CENTER);
                isPrint = TRUE;
            } else {
                isPrint = FALSE;
            }
            break;
        }
        if (isPrint) {
            BattleRecorderMessageWindow_PrintBuf(work->messageWindow[i], str, font, BATTLE_RECORDER_RECORD_PRINT_COLOR);
            GFL_StringBufFree(str);
        }
    }

    BattleRecorderRecord_CreateIcons(work, param->unit, work->header, work->heapId);
}

// Makes the icons of the video's Pokémon, each side's closed up to its first places
static void BattleRecorderRecord_CreateIcons(BattleRecorderRecordWork *work, CellActorUnit *unit,
                                             BattleRecHeader *header, HeapID heapId) {
    u32 species[BATTLE_RECORD_HEADER_PKM_MAX];
    u32 form[BATTLE_RECORD_HEADER_PKM_MAX];
    u32 gender[BATTLE_RECORD_HEADER_PKM_MAX];
    int cnt = 0;
    int layout;
    ArcTool *handle;
    int step;
    int start;
    int end;
    int i;
    int idx;

    handle = GFL_ArcSystemCreateFileHandle(ARCID_POKEICON, HEAPID_TAIL(heapId));
    work->iconPlt =
        CellActorSystem_LoadPlttEx(handle, PokemonIcon_GetPaletteFile(), CELL_ACTOR_SURFACE_MAIN, 0x80, heapId);
    work->iconCell =
        CellActorSystem_LoadCellAnims(handle, PokemonIcon_GetCellFile_Main(), getOBJTileMapping_MainEng(), heapId);

    idx = 0;
    step = 6;
    start = 0;
    end = 6;
    layout = BATTLE_RECORDER_RECORD_ICON_LAYOUT_TWO_TRAINERS;
    if (BattleRecorderRecord_IsMultiMode(header) == TRUE) {
        step = 3;
        end = 3;
        layout = BATTLE_RECORDER_RECORD_ICON_LAYOUT_FOUR_TRAINERS;
    }
    do {
        for (i = start; i < end; i++) {
            u32 monsno;
            u32 formno;
            u32 sex;

            species[idx] = 0xff;
            monsno = BattleRecord_GetHeaderValue(header, BATTLE_RECORD_HEADER_SPECIES, i);
            formno = BattleRecord_GetHeaderValue(header, BATTLE_RECORD_HEADER_FORM, i);
            sex = BattleRecord_GetHeaderValue(header, BATTLE_RECORD_HEADER_GENDER, i);
            if (monsno != 0) {
                species[idx] = monsno;
                form[idx] = formno;
                gender[idx] = sex;
                idx++;
            }
        }
        for (i = idx; i < end; i++) {
            species[idx] = 0;
            form[idx] = 0;
            gender[idx] = 0;
            idx++;
        }
        start += step;
        end += step;
    } while (end <= BATTLE_RECORD_HEADER_PKM_MAX);

    for (i = 0; i < BATTLE_RECORD_HEADER_PKM_MAX; i++) {
        work->icon[i] = NULL;
        work->iconCharacter[i] = -1;
        if (species[i] != 0) {
            CellActorSetup setup;

            work->iconCharacter[i] =
                CellActorSystem_LoadChars(handle, PokemonParty_GetIconIndex(species[i], form[i], gender[i], FALSE),
                                          FALSE, CELL_ACTOR_SURFACE_MAIN, heapId);
            MI_CpuFill8(&setup, 0, sizeof(CellActorSetup));
            setup.x = sBattleRecorderRecordIconPosition[layout][i].x + 8;
            setup.y = sBattleRecorderRecordIconPosition[layout][i].y - 12;
            setup.sequence = 1;
            setup.priority = BATTLE_RECORD_HEADER_PKM_MAX - cnt;
            work->icon[cnt] =
                CellActor_Create(unit, work->iconCharacter[i], work->iconPlt, work->iconCell, &setup, 0, heapId);
            CellActor_SetObjMode(work->icon[cnt], 1);
            CellActor_SetPalette(work->icon[cnt], PokemonIcon_GetPalette(species[i], form[i], gender[i], FALSE), 0);
            cnt++;
        }
    }

    GFL_ArcToolFree(handle);
}

static void BattleRecorderRecord_CreateProfile(BattleRecorderRecordWork *work, BattleRecorderRecordProcParam *param) {
    if (work->profileWindow == NULL && !work->isProfileCreated) {
        u32 type;

        work->isProfileCreated = TRUE;
        if (work->param->mode == BATTLE_RECORDER_RECORD_MODE_MINE) {
            type = BATTLE_RECORDER_PROFILE_TYPE_TRAINER;
        } else {
            type = BATTLE_RECORDER_PROFILE_TYPE_UNION;
        }
        work->profileWindow =
            BattleRecorderProfile_Init(work->profile, param->res, param->unit, work->que, type, work->heapId);
    }
}

static void BattleRecorderRecord_DeleteProfile(BattleRecorderRecordWork *work, BattleRecorderRecordProcParam *param) {
    if (work->isProfileCreated && work->profileWindow != NULL) {
        BattleRecorderProfile_Exit(work->profileWindow);
        work->profileWindow = NULL;
        work->isProfileCreated = FALSE;
    }
}

static void BattleRecorderRecord_DeleteInfo(BattleRecorderRecordWork *work, BattleRecorderRecordProcParam *param) {
    int i;

    if (work->isInfoCreated) {
        for (i = 0; i < BATTLE_RECORD_HEADER_PKM_MAX; i++) {
            if (work->icon[i] != NULL) {
                CellActor_SetVisible(work->icon[i], FALSE);
                CellActor_Delete(work->icon[i]);
                work->icon[i] = NULL;
            }
            if (work->iconCharacter[i] != -1) {
                CellActorSystem_FreeChars(work->iconCharacter[i]);
                work->iconCharacter[i] = -1;
            }
        }
        if (work->iconPlt != -1) {
            CellActorSystem_FreePltt(work->iconPlt);
            work->iconPlt = -1;
        }
        if (work->iconCell != -1) {
            CellActorSystem_FreeCellAnims(work->iconCell);
            work->iconCell = -1;
        }
        for (i = 0; i < MESSAGE_WINDOW_COUNT; i++) {
            if (work->messageWindow[i] != NULL) {
                BattleRecorderMessageWindow_Exit(work->messageWindow[i]);
                work->messageWindow[i] = NULL;
            }
        }
        BattleRecorderResource_UnloadBG(param->res, BATTLE_RECORDER_RESOURCE_BG_RECORD_INFO);
        GFL_BGSystemLoadScript(1);
        work->isInfoCreated = FALSE;
    }
}

// Makes the buttons and the title on the sub screen
static void BattleRecorderRecord_CreateButtons(BattleRecorderRecordWork *work, BattleRecorderRecordProcParam *param) {
    Font *font;
    MessageData *msg;

    if (work->isButtonsCreated) {
        return;
    }
    work->isButtonsCreated = TRUE;

    BattleRecorderResource_LoadBG(param->res, BATTLE_RECORDER_RESOURCE_BG_RECORD_CONTROLS, work->heapId);
    BattleRecorderResource_LoadOBJ(param->res, BATTLE_RECORDER_RESOURCE_OBJ_CONTROLS_S, work->heapId);
    font = BattleRecorderResource_GetFont(param->res);
    msg = BattleRecorderResource_GetMessageData(param->res);

    if (work->canSave) {
        CellActorSetup setup;
        BattleRecorderResourceObjData obj;

        MI_CpuFill8(&setup, 0, sizeof(CellActorSetup));
        setup.x = 24;
        setup.y = 168;
        setup.sequence = 0;
        setup.priority = 1;
        BattleRecorderResource_GetObjData(param->res, BATTLE_RECORDER_RESOURCE_OBJ_CONTROLS_S, &obj);
        work->button[BUTTON_RETURN] = BattleRecorderButton_InitEx(&setup, 4, 96, CELL_ACTOR_SURFACE_SUB, param->unit,
                                                                  work->bmpoam, font, msg, &obj, work->heapId);
        setup.x = 136;
        setup.sequence = 3;
        work->button[BUTTON_SAVE] = BattleRecorderButton_InitEx(&setup, 0x54, 96, CELL_ACTOR_SURFACE_SUB, param->unit,
                                                                work->bmpoam, font, msg, &obj, work->heapId);
    } else {
        CellActorSetup setup;
        BattleRecorderResourceObjData obj;

        MI_CpuFill8(&setup, 0, sizeof(CellActorSetup));
        setup.x = 80;
        setup.y = 168;
        setup.sequence = 0;
        setup.priority = 1;
        BattleRecorderResource_GetObjData(param->res, BATTLE_RECORDER_RESOURCE_OBJ_CONTROLS_S, &obj);
        work->button[BUTTON_RETURN] = BattleRecorderButton_InitEx(&setup, 4, 96, CELL_ACTOR_SURFACE_SUB, param->unit,
                                                                  work->bmpoam, font, msg, &obj, work->heapId);
    }

    work->title[0] = BattleRecorderMessageWindow_Init(4, 8, 3, 16, 2, 14, work->que, work->heapId);
    if (work->isProfile) {
        BattleRecorderMessageWindow_Print(work->title[0], msg, 0x72, font, BATTLE_RECORDER_RECORD_PRINT_COLOR);
    } else {
        BattleRecorderMessageWindow_Print(work->title[0], msg, 0x71, font, BATTLE_RECORDER_RECORD_PRINT_COLOR);
    }
}

static void BattleRecorderRecord_DeleteButtons(BattleRecorderRecordWork *work, BattleRecorderRecordProcParam *param) {
    int i;

    if (work->isButtonsCreated) {
        if (work->title[0] != NULL) {
            BattleRecorderMessageWindow_Exit(work->title[0]);
            work->title[0] = NULL;
        }
        for (i = 0; i < BUTTON_MAX; i++) {
            if (work->button[i] != NULL) {
                BattleRecorderButton_Exit(work->button[i]);
                work->button[i] = NULL;
            }
        }
        GFL_BGSystemLoadScript(4);
        BattleRecorderResource_UnloadOBJ(param->res, BATTLE_RECORDER_RESOURCE_OBJ_CONTROLS_S);
        BattleRecorderResource_UnloadBG(param->res, BATTLE_RECORDER_RESOURCE_BG_RECORD_CONTROLS);
        work->isButtonsCreated = FALSE;
    }
}

// Makes the text box and starts the balls turning, for a download or a save
static void BattleRecorderRecord_CreateText(BattleRecorderRecordWork *work, BattleRecorderRecordProcParam *param) {
    if (!work->isTextCreated) {
        BattleRecorderPoint pos;

        work->isTextCreated = TRUE;
        if (work->text == NULL) {
            work->text = BattleRecorderText_Init(work->param->res, work->que, work->heapId);
        }
        pos.x = 0x80;
        pos.y = 0x60;
        BattleRecorderBallEffect_Start(work->ballEffect[CELL_ACTOR_SURFACE_MAIN], BATTLE_RECORDER_BALL_EFFECT_ROT,
                                       &pos);
    }
}

static void BattleRecorderRecord_DeleteText(BattleRecorderRecordWork *work, BattleRecorderRecordProcParam *param) {
    if (work->isTextCreated) {
        BattleRecorderBallEffect_Start(work->ballEffect[CELL_ACTOR_SURFACE_MAIN], BATTLE_RECORDER_BALL_EFFECT_NONE,
                                       NULL);
        if (work->text != NULL) {
            BattleRecorderText_Exit(work->text, work->param->res);
            work->text = NULL;
        }
        work->isTextCreated = FALSE;
    }
}

// Makes the question before an unwatched video plays, with its two answers
static void BattleRecorderRecord_CreateConfirm(BattleRecorderRecordWork *work, BattleRecorderRecordProcParam *param) {
    Font *font;
    MessageData *msg;
    int i;

    if (!work->isConfirmCreated) {
        work->isConfirmCreated = TRUE;
        if (work->text == NULL) {
            work->text = BattleRecorderText_Init(param->res, work->que, work->heapId);
        }
        BattleRecorderText_Print(work->text, param->res, 0x14f);
        BattleRecorderResource_LoadBG(param->res, BATTLE_RECORDER_RESOURCE_BG_CONFIRM, work->heapId);
        font = BattleRecorderResource_GetFont(param->res);
        msg = BattleRecorderResource_GetMessageData(param->res);
        for (i = 0; i < BATTLE_RECORDER_RECORD_TITLE_MAX; i++) {
            const BattleRecorderRecordMessageWinData *data = &sBattleRecorderRecordConfirmWins[i];

            work->title[i] =
                BattleRecorderMessageWindow_Init(4, data->x, data->y, data->w, data->h, 14, work->que, work->heapId);
            BattleRecorderMessageWindow_Print(work->title[i], msg, data->messageID, font,
                                              BATTLE_RECORDER_RECORD_PRINT_COLOR);
        }
    }
}

static void BattleRecorderRecord_DeleteConfirm(BattleRecorderRecordWork *work, BattleRecorderRecordProcParam *param) {
    int i;

    if (work->isConfirmCreated) {
        for (i = 0; i < BATTLE_RECORDER_RECORD_TITLE_MAX; i++) {
            if (work->title[i] != NULL) {
                BattleRecorderMessageWindow_Exit(work->title[i]);
                work->title[i] = NULL;
            }
        }
        GFL_BGSystemLoadScript(4);
        BattleRecorderResource_UnloadBG(param->res, BATTLE_RECORDER_RESOURCE_BG_CONFIRM);
        if (work->text != NULL) {
            BattleRecorderText_Exit(work->text, param->res);
            work->text = NULL;
        }
        work->isConfirmCreated = FALSE;
    }
}

// Whether the Pokémon icons use the four-Trainer multi layout, with three slots per Trainer.
static BOOL BattleRecorderRecord_IsMultiMode(BattleRecHeader *header) {
    u32 modeIndex = BattleRecord_GetHeaderValue(header, BATTLE_RECORD_HEADER_MODE, 0);

    switch (modeIndex) {
    case BATTLE_RECORD_MODE_COLOSSEUM_MULTI_NO_RESTRICTIONS:
    case BATTLE_RECORD_MODE_COLOSSEUM_MULTI_FLAT:
    case BATTLE_RECORD_MODE_COLOSSEUM_MULTI_NO_RESTRICTIONS_LAUNCHER:
    case BATTLE_RECORD_MODE_COLOSSEUM_MULTI_FLAT_LAUNCHER:
    case BATTLE_RECORD_MODE_BATTLE_SUBWAY_MULTI:
        return TRUE;
    default:
        return FALSE;
    }
}

// Whether the video's battle mode has a counter to show, such as a Battle Subway streak
static BOOL BattleRecorderRecord_IsCounterMode(BattleRecHeader *header) {
    BOOL ret = FALSE;
    u32 modeIndex = BattleRecord_GetHeaderValue(header, BATTLE_RECORD_HEADER_MODE, 0);

    switch (modeIndex) {
    case BATTLE_RECORD_MODE_BATTLE_SUBWAY_SINGLE:
    case BATTLE_RECORD_MODE_BATTLE_SUBWAY_DOUBLE:
    case BATTLE_RECORD_MODE_BATTLE_SUBWAY_MULTI:
        return TRUE;
    }
    return ret;
}

// The title, which swaps the summary and the profile
static BOOL BattleRecorderRecord_GetTrgChange(BattleRecorderRecordWork *work, u32 x, u32 y) {
    BOOL ret = ((u32)(x - 64) <= (u32)(200 - 64)) & ((u32)(y - 16) <= (u32)(48 - 16));

    if (ret) {
        BattleRecorderPoint pos;

        pos.x = x;
        pos.y = y;
        BattleRecorderBallEffect_Start(work->ballEffect[CELL_ACTOR_SURFACE_SUB], BATTLE_RECORDER_BALL_EFFECT_SPREAD,
                                       &pos);
        GFL_SoundSEPlay(SEQ_SE_BREC_06);
    }
    return ret;
}

// The play button
static BOOL BattleRecorderRecord_GetTrgPlay(BattleRecorderRecordWork *work, u32 x, u32 y) {
    BOOL ret = ((u32)(x - 80) <= (u32)(176 - 80)) & ((u32)(y - 56) <= (u32)(120 - 56));

    if (ret) {
        BattleRecorderPoint pos;

        pos.x = x;
        pos.y = y;
        BattleRecorderBallEffect_Start(work->ballEffect[CELL_ACTOR_SURFACE_SUB], BATTLE_RECORDER_BALL_EFFECT_SPREAD,
                                       &pos);
        GFL_SoundSEPlay(SEQ_SE_BREC_06);
    }
    return ret;
}

// The answers of the question before an unwatched video plays
static BOOL BattleRecorderRecord_GetTrgYes(BattleRecorderRecordWork *work, u32 x, u32 y) {
    BOOL ret = ((u32)(x - 32) <= (u32)(104 - 32)) & ((u32)(y - 48) <= (u32)(64 - 48));

    if (ret) {
        BattleRecorderPoint pos;

        pos.x = x;
        pos.y = y;
        BattleRecorderBallEffect_Start(work->ballEffect[CELL_ACTOR_SURFACE_SUB], BATTLE_RECORDER_BALL_EFFECT_SPREAD,
                                       &pos);
        GFL_SoundSEPlay(SEQ_SE_BREC_06);
    }
    return ret;
}

static BOOL BattleRecorderRecord_GetTrgNumber(BattleRecorderRecordWork *work, u32 x, u32 y) {
    BOOL ret = ((u32)(x - 144) <= (u32)(216 - 144)) & ((u32)(y - 48) <= (u32)(64 - 48));

    if (ret) {
        BattleRecorderPoint pos;

        pos.x = x;
        pos.y = y;
        BattleRecorderBallEffect_Start(work->ballEffect[CELL_ACTOR_SURFACE_SUB], BATTLE_RECORDER_BALL_EFFECT_SPREAD,
                                       &pos);
        GFL_SoundSEPlay(SEQ_SE_BREC_06);
    }
    return ret;
}
