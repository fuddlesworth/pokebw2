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
    MSGWIN_NAME,
    MSGWIN_MODE,
    MSGWIN_NUMBER,
    MSGWIN_COUNTER,
    MSGWIN_COUNTER_UNIT,
    MSGWIN_MAX,
};

// The windows on the sub screen: the title, or the two answers of the question before an unwatched video plays
#define BATTLE_RECORDER_RECORD_TITLE_MAX 2

#define BATTLE_RECORDER_RECORD_PRINT_COLOR 0x3da0

typedef struct {
    BmpOamSys *bmpoam;
    PrintQueue *que;
    BrSeq *seq;
    // For the main and the sub screen
    BrBallEffect *ballEffect[2];
    u32 padding14;
    BrMsgWin *text;
    BrBtn *btn[BUTTON_MAX];
    u32 padding24;
    BrMsgWin *title[BATTLE_RECORDER_RECORD_TITLE_MAX];
    BrMsgWin *msgWin[MSGWIN_MAX];
    BrProfile *profileWindow;
    u32 iconPlt;
    u32 iconCell;
    u32 iconCharacter[BATTLE_REC_HEADER_PKM_MAX];
    CellActor *icon[BATTLE_REC_HEADER_PKM_MAX];
    // Whether the main screen shows the player's profile instead of the summary
    BOOL isProfile;
    HeapID heapId;
    u16 saveSeq;
    u16 saveSequence2;
    u32 cnt;
    GdsProfile *profile;
    BattleRecHeader *header;
    // Whether the video was watched to its end, without which a saved video has to be marked before it plays
    BOOL isSecure;
    BOOL canSave;
    BattleRecorderRecordProcParam *p_param;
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
static void BattleRecorderRecord_SequenceStart(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs);
static void BattleRecorderRecord_SequenceFadeIn(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs);
static void BattleRecorderRecord_SequenceFadeOut(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs);
static void BattleRecorderRecord_SequenceEnd(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs);
static void BattleRecorderRecord_SequenceMain(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs);
static void BattleRecorderRecord_SequenceChangePage(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs);
static void BattleRecorderRecord_SequenceDownloadOutline(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs);
static void BattleRecorderRecord_SequenceDownloadPlay(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs);
static void BattleRecorderRecord_SequenceSecureSave(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs);
static void BattleRecorderRecord_SequenceConfirmPlay(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs);
static void BattleRecorderRecord_CreateInfo(BattleRecorderRecordWork *p_wk, BattleRecorderRecordProcParam *p_param);
static void BattleRecorderRecord_CreateIcons(BattleRecorderRecordWork *p_wk, CellActorUnit *unit,
                                             BattleRecHeader *header, HeapID heapId);
static void BattleRecorderRecord_CreateProfile(BattleRecorderRecordWork *p_wk, BattleRecorderRecordProcParam *p_param);
static void BattleRecorderRecord_DeleteProfile(BattleRecorderRecordWork *p_wk, BattleRecorderRecordProcParam *p_param);
static void BattleRecorderRecord_DeleteInfo(BattleRecorderRecordWork *p_wk, BattleRecorderRecordProcParam *p_param);
static void BattleRecorderRecord_CreateButtons(BattleRecorderRecordWork *p_wk, BattleRecorderRecordProcParam *p_param);
static void BattleRecorderRecord_DeleteButtons(BattleRecorderRecordWork *p_wk, BattleRecorderRecordProcParam *p_param);
static void BattleRecorderRecord_CreateText(BattleRecorderRecordWork *p_wk, BattleRecorderRecordProcParam *p_param);
static void BattleRecorderRecord_DeleteText(BattleRecorderRecordWork *p_wk, BattleRecorderRecordProcParam *p_param);
static void BattleRecorderRecord_CreateConfirm(BattleRecorderRecordWork *p_wk, BattleRecorderRecordProcParam *p_param);
static void BattleRecorderRecord_DeleteConfirm(BattleRecorderRecordWork *p_wk, BattleRecorderRecordProcParam *p_param);
static BOOL BattleRecorderRecord_IsMultiMode(BattleRecHeader *header);
static BOOL BattleRecorderRecord_IsCounterMode(BattleRecHeader *header);
static BOOL BattleRecorderRecord_GetTrgChange(BattleRecorderRecordWork *p_wk, u32 x, u32 y);
static BOOL BattleRecorderRecord_GetTrgPlay(BattleRecorderRecordWork *p_wk, u32 x, u32 y);
static BOOL BattleRecorderRecord_GetTrgYes(BattleRecorderRecordWork *p_wk, u32 x, u32 y);
static BOOL BattleRecorderRecord_GetTrgNumber(BattleRecorderRecordWork *p_wk, u32 x, u32 y);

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
static const BattleRecorderRecordMessageWinData sBattleRecorderRecordInfoWins[MSGWIN_MAX] = {
    [MSGWIN_NAME] = { 4, 4, 24, 2, 8 },
    [MSGWIN_MODE] = { 4, 6, 24, 4, 0xa4 },
    [MSGWIN_NUMBER] = { 2, 21, 28, 2, 0xc },
    [MSGWIN_COUNTER] = { 3, 11, 7, 2, 0xa },
    [MSGWIN_COUNTER_UNIT] = { 3, 13, 7, 2, 0xb },
};

// clang-format on

// Where the Pokémon icons go: in two rows of six, or in four groups of three
static const struct {
    s16 x;
    s16 y;
} sBattleRecorderRecordIconPosition[2][BATTLE_REC_HEADER_PKM_MAX] = {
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

static BOOL BattleRecorderRecord_ProcInit(GameProc *proc, u32 *state, void *param, void *work) {
    BattleRecorderRecordProcParam *p_param = param;
    BattleRecorderRecordWork *p_wk;
    int i;

    p_wk = GFL_ProcInitSubsystem(proc, sizeof(BattleRecorderRecordWork),
                                 BattleRecorderProcSystem_GetHeapID(p_param->procSystem));
    MI_CpuFill8(p_wk, 0, sizeof(BattleRecorderRecordWork));
    p_wk->heapId = BattleRecorderProcSystem_GetHeapID(p_param->procSystem);
    p_wk->isProfile = FALSE;
    p_wk->p_param = p_param;

    p_wk->bmpoam = BmpOam_Init(p_wk->heapId, p_param->unit);
    p_wk->que = PrintQueue_CreateDefault(p_wk->heapId);
    p_wk->seq = BattleRecorderSequence_Init(p_wk, NULL, p_wk->heapId);
    for (i = 0; i < 2; i++) {
        p_wk->ballEffect[i] = BattleRecorderBallEffect_Init(p_param->unit, p_param->res, i, p_wk->heapId);
    }

    switch (p_wk->p_param->mode) {
    case BATTLE_RECORDER_RECORD_MODE_BROWSE: {
        BattleRecorderOutlineData *outline = p_wk->p_param->outline;

        p_wk->header = &outline->data[outline->select].header;
        p_wk->profile = &p_wk->p_param->outline->data[p_wk->p_param->outline->select].profile;
        p_wk->canSave = TRUE;
        if (*p_wk->p_param->recReadComplete && p_wk->p_param->isRecovery) {
            p_wk->p_param->outline->isSecure[p_wk->p_param->outline->select] = TRUE;
        }
        p_wk->isSecure = p_wk->p_param->outline->isSecure[p_wk->p_param->outline->select];
        break;
    }
    case BATTLE_RECORDER_RECORD_MODE_MINE:
        p_wk->header = BattleRec_GetHeader();
        p_wk->profile = getVSPlayerAllocation();
        p_wk->isSecure = TRUE;
        p_wk->canSave = FALSE;
        break;
    case BATTLE_RECORDER_RECORD_MODE_OTHER1:
    case BATTLE_RECORDER_RECORD_MODE_OTHER2:
    case BATTLE_RECORDER_RECORD_MODE_OTHER3:
        p_wk->header = BattleRec_GetHeader();
        p_wk->profile = getVSPlayerAllocation();
        p_wk->isSecure = BattleRec_GetHeaderValue(p_wk->header, BATTLE_REC_HEADER_SECURE, 0);
        p_wk->canSave = FALSE;
        break;
    case BATTLE_RECORDER_RECORD_MODE_CODE_INPUT:
        if (!p_wk->p_param->isRecovery) {
            // The video is downloaded first
            p_wk->header = NULL;
            p_wk->profile = NULL;
        } else {
            p_wk->header = BattleRec_GetHeader();
            p_wk->profile = getVSPlayerAllocation();
            p_wk->isSecure = *p_wk->p_param->recReadComplete;
        }
        p_wk->canSave = TRUE;
        break;
    }

    if (p_wk->p_param->mode == BATTLE_RECORDER_RECORD_MODE_CODE_INPUT) {
        if (!p_wk->p_param->isRecovery) {
            BattleRecorderSequence_SetNext(p_wk->seq, BattleRecorderRecord_SequenceDownloadOutline);
        } else {
            BattleRecorderSequence_SetNext(p_wk->seq, BattleRecorderRecord_SequenceStart);
        }
    } else if ((p_wk->p_param->mode == BATTLE_RECORDER_RECORD_MODE_OTHER1 ||
                p_wk->p_param->mode == BATTLE_RECORDER_RECORD_MODE_OTHER2 ||
                p_wk->p_param->mode == BATTLE_RECORDER_RECORD_MODE_OTHER3) &&
               p_wk->p_param->isRecovery && *p_wk->p_param->recReadComplete && !p_wk->isSecure) {
        // A saved video that has just been watched to its end for the first time is marked
        BattleRecorderSequence_SetNext(p_wk->seq, BattleRecorderRecord_SequenceSecureSave);
    } else {
        BattleRecorderSequence_SetNext(p_wk->seq, BattleRecorderRecord_SequenceStart);
    }
    return TRUE;
}

static BOOL BattleRecorderRecord_ProcExit(GameProc *proc, u32 *state, void *param, void *work) {
    BattleRecorderRecordProcParam *p_param = param;
    BattleRecorderRecordWork *p_wk = work;
    int i;

    BattleRecorderRecord_DeleteProfile(p_wk, p_param);
    BattleRecorderRecord_DeleteInfo(p_wk, p_param);
    BattleRecorderRecord_DeleteButtons(p_wk, p_param);
    BattleRecorderRecord_DeleteText(p_wk, p_param);
    BattleRecorderRecord_DeleteConfirm(p_wk, p_param);
    p_param->isSecure = p_wk->isSecure;

    GFL_BGSysLoadScr(4);
    GFL_BGSysLoadScr(1);
    if (p_wk->text != NULL) {
        BattleRecorderText_Exit(p_wk->text, p_wk->p_param->res);
        p_wk->text = NULL;
    }
    for (i = 0; i < 2; i++) {
        BattleRecorderBallEffect_Exit(p_wk->ballEffect[i]);
    }
    BattleRecorderSequence_Exit(p_wk->seq);
    PrintQueue_Free(p_wk->que);
    BmpOam_Exit(p_wk->bmpoam);
    GFL_ProcReleaseSubsystem(proc);
    return TRUE;
}

static BOOL BattleRecorderRecord_ProcMain(GameProc *proc, u32 *state, void *param, void *work) {
    BattleRecorderRecordWork *p_wk = work;
    int i;

    if (!GameData_CheckEventsPaused(p_wk->p_param->gameData) &&
        BattleRecorderNet_CheckError(p_wk->p_param->net) == BATTLE_RECORDER_NET_ERROR_FAILED) {
        BattleRecorderProcSystem_Abort(p_wk->p_param->procSystem);
        return TRUE;
    }

    BattleRecorderSequence_Main(p_wk->seq);
    if (BattleRecorderSequence_IsEnd(p_wk->seq)) {
        return TRUE;
    }

    for (i = 0; i < 2; i++) {
        BattleRecorderBallEffect_Main(p_wk->ballEffect[i]);
    }
    PrintQueue_Main(p_wk->que);
    for (i = 0; i < BATTLE_RECORDER_RECORD_TITLE_MAX; i++) {
        if (p_wk->title[i] != NULL) {
            BattleRecorderMessageWindow_Main(p_wk->title[i]);
        }
    }
    for (i = 0; i < MSGWIN_MAX; i++) {
        if (p_wk->msgWin[i] != NULL) {
            BattleRecorderMessageWindow_Main(p_wk->msgWin[i]);
        }
    }
    if (p_wk->profileWindow != NULL) {
        BattleRecorderProfile_Main(p_wk->profileWindow);
    }
    if (p_wk->text != NULL) {
        BattleRecorderText_Main(p_wk->text);
    }
    return FALSE;
}

// Makes the screen and fades it in
static void BattleRecorderRecord_SequenceStart(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs) {
    BattleRecorderRecordWork *p_wk = p_work_adrs;

    BattleRecorderRecord_CreateButtons(p_wk, p_wk->p_param);
    if (p_wk->isProfile) {
        BattleRecorderRecord_CreateProfile(p_wk, p_wk->p_param);
    } else {
        BattleRecorderRecord_CreateInfo(p_wk, p_wk->p_param);
    }
    BattleRecorderSequence_SetNext(p_seqwk, BattleRecorderRecord_SequenceFadeIn);
}

static void BattleRecorderRecord_SequenceFadeIn(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs) {
    enum {
        SEQUENCE_FADEIN_START,
        SEQUENCE_FADEIN_WAIT,
        SEQUENCE_NEXT,
    };
    BattleRecorderRecordWork *p_wk = p_work_adrs;

    switch (*p_sequence) {
    case SEQUENCE_FADEIN_START:
        BattleRecorderFade_StartFade(p_wk->p_param->fade, BATTLE_RECORDER_FADE_TYPE_ALPHA_BG012,
                                     BATTLE_RECORDER_FADE_DISPLAY_BOTH, BATTLE_RECORDER_FADE_DIRECTION_IN);
        *p_sequence = SEQUENCE_FADEIN_WAIT;
        break;
    case SEQUENCE_FADEIN_WAIT:
        if (BattleRecorderFade_IsEnd(p_wk->p_param->fade)) {
            *p_sequence = SEQUENCE_NEXT;
        }
        break;
    case SEQUENCE_NEXT:
        BattleRecorderSequence_SetNext(p_seqwk, BattleRecorderRecord_SequenceMain);
        break;
    }
}

static void BattleRecorderRecord_SequenceFadeOut(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs) {
    enum {
        SEQUENCE_FADEOUT_START,
        SEQUENCE_FADEOUT_WAIT,
        SEQUENCE_NEXT,
    };
    BattleRecorderRecordWork *p_wk = p_work_adrs;

    switch (*p_sequence) {
    case SEQUENCE_FADEOUT_START:
        BattleRecorderFade_StartFade(p_wk->p_param->fade, BATTLE_RECORDER_FADE_TYPE_ALPHA_BG012,
                                     BATTLE_RECORDER_FADE_DISPLAY_BOTH, BATTLE_RECORDER_FADE_DIRECTION_OUT);
        *p_sequence = SEQUENCE_FADEOUT_WAIT;
        break;
    case SEQUENCE_FADEOUT_WAIT:
        if (BattleRecorderFade_IsEnd(p_wk->p_param->fade)) {
            *p_sequence = SEQUENCE_NEXT;
        }
        break;
    case SEQUENCE_NEXT:
        BattleRecorderSequence_SetNext(p_seqwk, BattleRecorderRecord_SequenceEnd);
        break;
    }
}

static void BattleRecorderRecord_SequenceEnd(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs) {
    BattleRecorderRecordWork *p_wk = p_work_adrs;

    if (p_wk->isProfile) {
        BattleRecorderRecord_DeleteProfile(p_wk, p_wk->p_param);
    } else {
        BattleRecorderRecord_DeleteInfo(p_wk, p_wk->p_param);
    }
    BattleRecorderRecord_DeleteButtons(p_wk, p_wk->p_param);
    BattleRecorderSequence_End(p_seqwk);
}

// Waits for the player to touch a button
static void BattleRecorderRecord_SequenceMain(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs) {
    BattleRecorderRecordWork *p_wk = p_work_adrs;
    u32 x;
    u32 y;

    if (GFL_HIDGetTouchPressedPoint(&x, &y)) {
        if (BattleRecorderRecord_GetTrgChange(p_wk, x, y)) {
            p_wk->isProfile ^= 1;
            BattleRecorderSequence_SetNext(p_seqwk, BattleRecorderRecord_SequenceChangePage);
        }
        if (BattleRecorderButton_GetTrg(p_wk->btn[BUTTON_RETURN], x, y)) {
            BattleRecorderPoint pos;

            pos.x = x;
            pos.y = y;
            BattleRecorderBallEffect_Start(p_wk->ballEffect[CLACT_SURFACE_SUB], BATTLE_RECORDER_BALL_EFFECT_SPREAD,
                                           &pos);
            p_wk->p_param->result = BATTLE_RECORDER_RECORD_RESULT_NONE;
            BattleRecorderProcSystem_Pop(p_wk->p_param->procSystem);
            BattleRecorderSequence_SetNext(p_seqwk, BattleRecorderRecord_SequenceFadeOut);
        }
        if (p_wk->btn[BUTTON_SAVE] != NULL && BattleRecorderButton_GetTrg(p_wk->btn[BUTTON_SAVE], x, y)) {
            BattleRecorderPoint pos;

            pos.x = x;
            pos.y = y;
            BattleRecorderBallEffect_Start(p_wk->ballEffect[CLACT_SURFACE_SUB], BATTLE_RECORDER_BALL_EFFECT_SPREAD,
                                           &pos);
            BattleRecorderProcSystem_Push(p_wk->p_param->procSystem, BATTLE_RECORDER_PROCID_BATTLE_VIDEO_SAVE);
            p_wk->p_param->videoNumber = BattleRec_GetHeaderValue(p_wk->header, BATTLE_REC_HEADER_DATA_NUMBER, 0);
            BattleRecorderSequence_SetNext(p_seqwk, BattleRecorderRecord_SequenceFadeOut);
        }
        if (BattleRecorderRecord_GetTrgPlay(p_wk, x, y)) {
            if (p_wk->p_param->mode == BATTLE_RECORDER_RECORD_MODE_BROWSE ||
                p_wk->p_param->mode == BATTLE_RECORDER_RECORD_MODE_CODE_INPUT) {
                BattleRecorderSequence_SetNext(p_seqwk, BattleRecorderRecord_SequenceDownloadPlay);
            } else if (!p_wk->isSecure) {
                BattleRecorderSequence_SetNext(p_seqwk, BattleRecorderRecord_SequenceConfirmPlay);
            } else {
                p_wk->p_param->result = BATTLE_RECORDER_RECORD_RESULT_PLAY_VIDEO;
                BattleRecorderProcSystem_Interrupt(p_wk->p_param->procSystem);
                BattleRecorderSequence_SetNext(p_seqwk, BattleRecorderRecord_SequenceFadeOut);
            }
        }
    }
}

// Swaps the summary and the profile on the main screen
static void BattleRecorderRecord_SequenceChangePage(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs) {
    enum {
        SEQUENCE_FADEOUT_START,
        SEQUENCE_FADEOUT_WAIT,
        SEQUENCE_CHANGE,
        SEQUENCE_FADEIN_WAIT,
    };
    BattleRecorderRecordWork *p_wk = p_work_adrs;

    switch (*p_sequence) {
    case SEQUENCE_FADEOUT_START:
        BattleRecorderFade_StartFade(p_wk->p_param->fade, BATTLE_RECORDER_FADE_TYPE_ALPHA_BG012,
                                     BATTLE_RECORDER_FADE_DISPLAY_MAIN, BATTLE_RECORDER_FADE_DIRECTION_OUT);
        (*p_sequence)++;
        break;
    case SEQUENCE_FADEOUT_WAIT:
        if (BattleRecorderFade_IsEnd(p_wk->p_param->fade)) {
            (*p_sequence)++;
        }
        break;
    case SEQUENCE_CHANGE: {
        Font *font = BattleRecorderResource_GetFont(p_wk->p_param->res);
        MsgData *msg = BattleRecorderResource_GetMessageData(p_wk->p_param->res);

        if (p_wk->isProfile) {
            BattleRecorderRecord_DeleteInfo(p_wk, p_wk->p_param);
            BattleRecorderMessageWindow_Print(p_wk->title[0], msg, 0x72, font, BATTLE_RECORDER_RECORD_PRINT_COLOR);
            BattleRecorderRecord_CreateProfile(p_wk, p_wk->p_param);
        } else {
            BattleRecorderRecord_DeleteProfile(p_wk, p_wk->p_param);
            BattleRecorderMessageWindow_Print(p_wk->title[0], msg, 0x71, font, BATTLE_RECORDER_RECORD_PRINT_COLOR);
            BattleRecorderRecord_CreateInfo(p_wk, p_wk->p_param);
        }
        BattleRecorderFade_StartFade(p_wk->p_param->fade, BATTLE_RECORDER_FADE_TYPE_ALPHA_BG012,
                                     BATTLE_RECORDER_FADE_DISPLAY_MAIN, BATTLE_RECORDER_FADE_DIRECTION_IN);
        (*p_sequence)++;
        break;
    }
    case SEQUENCE_FADEIN_WAIT:
        if (BattleRecorderFade_IsEnd(p_wk->p_param->fade)) {
            BattleRecorderSequence_SetNext(p_seqwk, BattleRecorderRecord_SequenceMain);
        }
        break;
    }
}

// Downloads the video of the number the player entered and shows it, or shows the error and goes back
static void BattleRecorderRecord_SequenceDownloadOutline(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs) {
    enum {
        SEQ_INIT,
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
    BattleRecorderRecordWork *p_wk = p_work_adrs;

    switch (*p_sequence) {
    case SEQ_INIT:
        BattleRecorderRecord_CreateText(p_wk, p_wk->p_param);
        BattleRecorderText_Print(p_wk->text, p_wk->p_param->res, 0x14b);
        *p_sequence = SEQUENCE_FADEIN_START;
        break;
    case SEQUENCE_FADEIN_START:
        BattleRecorderFade_StartFade(p_wk->p_param->fade, BATTLE_RECORDER_FADE_TYPE_ALPHA_BG012,
                                     BATTLE_RECORDER_FADE_DISPLAY_BOTH, BATTLE_RECORDER_FADE_DIRECTION_IN);
        *p_sequence = SEQUENCE_FADEIN_WAIT;
        break;
    case SEQUENCE_FADEIN_WAIT:
        if (BattleRecorderFade_IsEnd(p_wk->p_param->fade)) {
            *p_sequence = SEQUENCE_DOWNLOAD_START;
        }
        break;
    case SEQUENCE_DOWNLOAD_START: {
        BattleRecorderNetRequestParam req;

        MI_CpuFill8(&req, 0, sizeof(BattleRecorderNetRequestParam));
        req.dataNumber = p_wk->p_param->videoNumber;
        BattleRecorderNet_StartRequest(p_wk->p_param->net, BATTLE_RECORDER_NET_REQUEST_DOWNLOAD_VIDEO, &req);
        p_wk->cnt = 0;
        *p_sequence = SEQUENCE_DOWNLOAD_WAIT;
        break;
    }
    case SEQUENCE_DOWNLOAD_WAIT:
        // The balls turn for at least 96 frames
        p_wk->cnt++;
        if (BattleRecorderNet_IsRequestEnd(p_wk->p_param->net) && p_wk->cnt > 96) {
            BattleRecorderBallEffect_Start(p_wk->ballEffect[CLACT_SURFACE_MAIN], BATTLE_RECORDER_BALL_EFFECT_NONE,
                                           NULL);
            *p_sequence = SEQUENCE_DOWNLOAD_END;
        }
        break;
    case SEQUENCE_DOWNLOAD_END: {
        u32 messageID;

        if (!BattleRecorderNet_GetResultMessage(p_wk->p_param->net, &messageID)) {
            BattleRecVideo *video;
            u32 value;

            if (BattleRecorderNet_GetDownloadVideo(p_wk->p_param->net, &video, &value)) {
                p_wk->profile = (GdsProfile *)video->profile;
                p_wk->header = &video->header;
                *p_sequence = SEQUENCE_FADEOUT_START;
            } else {
                BattleRecorderText_Print(p_wk->text, p_wk->p_param->res, 0x114);
                *p_sequence = SEQUENCE_MESSAGE_WAIT;
            }
        } else {
            BattleRecorderText_Print(p_wk->text, p_wk->p_param->res, messageID);
            *p_sequence = SEQUENCE_MESSAGE_WAIT;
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
            BattleRecorderBallEffect_Start(p_wk->ballEffect[CLACT_SURFACE_SUB], BATTLE_RECORDER_BALL_EFFECT_SPREAD,
                                           &pos);
            GFL_SndSEPlay(SEQ_SE_BREC_06);
            BattleRecorderProcSystem_Pop(p_wk->p_param->procSystem);
            *p_sequence = SEQUENCE_ERROR_FADEOUT_START;
        }
        break;
    case SEQUENCE_FADEOUT_START:
        BattleRecorderFade_StartFade(p_wk->p_param->fade, BATTLE_RECORDER_FADE_TYPE_ALPHA_BG012,
                                     BATTLE_RECORDER_FADE_DISPLAY_BOTH, BATTLE_RECORDER_FADE_DIRECTION_OUT);
        *p_sequence = SEQUENCE_FADEOUT_WAIT;
        break;
    case SEQUENCE_FADEOUT_WAIT:
        if (BattleRecorderFade_IsEnd(p_wk->p_param->fade)) {
            BattleRecorderRecord_DeleteText(p_wk, p_wk->p_param);
            BattleRecorderRecord_CreateButtons(p_wk, p_wk->p_param);
            BattleRecorderRecord_CreateInfo(p_wk, p_wk->p_param);
            *p_sequence = SEQUENCE_INFO_FADEIN_START;
        }
        break;
    case SEQUENCE_INFO_FADEIN_START:
        BattleRecorderFade_StartFade(p_wk->p_param->fade, BATTLE_RECORDER_FADE_TYPE_ALPHA_BG012,
                                     BATTLE_RECORDER_FADE_DISPLAY_BOTH, BATTLE_RECORDER_FADE_DIRECTION_IN);
        *p_sequence = SEQUENCE_INFO_FADEIN_WAIT;
        break;
    case SEQUENCE_INFO_FADEIN_WAIT:
        if (BattleRecorderFade_IsEnd(p_wk->p_param->fade)) {
            *p_sequence = SEQUENCE_NEXT;
        }
        break;
    case SEQUENCE_NEXT:
        BattleRecorderSequence_SetNext(p_seqwk, BattleRecorderRecord_SequenceMain);
        break;
    case SEQUENCE_ERROR_FADEOUT_START:
        BattleRecorderFade_StartFade(p_wk->p_param->fade, BATTLE_RECORDER_FADE_TYPE_ALPHA_BG012,
                                     BATTLE_RECORDER_FADE_DISPLAY_BOTH, BATTLE_RECORDER_FADE_DIRECTION_OUT);
        *p_sequence = SEQUENCE_ERROR_FADEOUT_WAIT;
        break;
    case SEQUENCE_ERROR_FADEOUT_WAIT:
        if (BattleRecorderFade_IsEnd(p_wk->p_param->fade)) {
            *p_sequence = SEQUENCE_ERROR_END;
        }
        break;
    case SEQUENCE_ERROR_END:
        BattleRecorderRecord_DeleteText(p_wk, p_wk->p_param);
        BattleRecorderSequence_End(p_seqwk);
        break;
    }
}

// Downloads the whole video of the Global Link and leaves to play it, or shows the error and the screen again
static void BattleRecorderRecord_SequenceDownloadPlay(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs) {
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
    BattleRecorderRecordWork *p_wk = p_work_adrs;

    switch (*p_sequence) {
    case SEQUENCE_FADEOUT_START:
        BattleRecorderFade_StartFade(p_wk->p_param->fade, BATTLE_RECORDER_FADE_TYPE_ALPHA_BG012,
                                     BATTLE_RECORDER_FADE_DISPLAY_BOTH, BATTLE_RECORDER_FADE_DIRECTION_OUT);
        *p_sequence = SEQUENCE_FADEOUT_WAIT;
        break;
    case SEQUENCE_FADEOUT_WAIT:
        if (BattleRecorderFade_IsEnd(p_wk->p_param->fade)) {
            *p_sequence = SEQUENCE_CHANGE;
        }
        break;
    case SEQUENCE_CHANGE:
        if (p_wk->isProfile) {
            BattleRecorderRecord_DeleteProfile(p_wk, p_wk->p_param);
        } else {
            BattleRecorderRecord_DeleteInfo(p_wk, p_wk->p_param);
        }
        BattleRecorderRecord_DeleteButtons(p_wk, p_wk->p_param);
        BattleRecorderRecord_CreateText(p_wk, p_wk->p_param);
        BattleRecorderText_Print(p_wk->text, p_wk->p_param->res, 0x14b);
        *p_sequence = SEQUENCE_FADEIN_START;
        break;
    case SEQUENCE_FADEIN_START:
        BattleRecorderFade_StartFade(p_wk->p_param->fade, BATTLE_RECORDER_FADE_TYPE_ALPHA_BG012,
                                     BATTLE_RECORDER_FADE_DISPLAY_BOTH, BATTLE_RECORDER_FADE_DIRECTION_IN);
        *p_sequence = SEQUENCE_FADEIN_WAIT;
        break;
    case SEQUENCE_FADEIN_WAIT:
        if (BattleRecorderFade_IsEnd(p_wk->p_param->fade)) {
            *p_sequence = SEQUENCE_DOWNLOAD_START;
        }
        break;
    case SEQUENCE_DOWNLOAD_START: {
        BattleRecorderNetRequestParam req;

        MI_CpuFill8(&req, 0, sizeof(BattleRecorderNetRequestParam));
        req.dataNumber = BattleRec_GetHeaderValue(p_wk->header, BATTLE_REC_HEADER_DATA_NUMBER, 0);
        BattleRecorderNet_StartRequest(p_wk->p_param->net, BATTLE_RECORDER_NET_REQUEST_DOWNLOAD_VIDEO, &req);
        p_wk->cnt = 0;
        *p_sequence = SEQUENCE_DOWNLOAD_WAIT;
        break;
    }
    case SEQUENCE_DOWNLOAD_WAIT:
        p_wk->cnt++;
        if (BattleRecorderNet_IsRequestEnd(p_wk->p_param->net) && p_wk->cnt > 96) {
            BattleRecorderBallEffect_Start(p_wk->ballEffect[CLACT_SURFACE_MAIN], BATTLE_RECORDER_BALL_EFFECT_NONE,
                                           NULL);
            *p_sequence = SEQUENCE_DOWNLOAD_END;
        }
        break;
    case SEQUENCE_DOWNLOAD_END: {
        u32 messageID;

        if (!BattleRecorderNet_GetResultMessage(p_wk->p_param->net, &messageID)) {
            u32 value;
            BattleRecVideo *video;

            if (BattleRecorderNet_GetDownloadVideo(p_wk->p_param->net, &video, &value)) {
                BattleRec_StoreDownloaded((GdsProfile *)video->profile, &video->header, &video->body,
                                          GameData_GetSaveControl(p_wk->p_param->gameData));
                *p_wk->p_param->downloadedVideoNumberLowWord = (s32)value;
                p_wk->p_param->result = BATTLE_RECORDER_RECORD_RESULT_PLAY_VIDEO;
                BattleRecorderProcSystem_Interrupt(p_wk->p_param->procSystem);
                *p_sequence = SEQUENCE_PLAY_FADEOUT_START;
            } else {
                BattleRecorderText_Print(p_wk->text, p_wk->p_param->res, 0x114);
                *p_sequence = SEQUENCE_MESSAGE_WAIT;
            }
        } else {
            BattleRecorderText_Print(p_wk->text, p_wk->p_param->res, messageID);
            *p_sequence = SEQUENCE_MESSAGE_WAIT;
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
            BattleRecorderBallEffect_Start(p_wk->ballEffect[CLACT_SURFACE_SUB], BATTLE_RECORDER_BALL_EFFECT_SPREAD,
                                           &pos);
            GFL_SndSEPlay(SEQ_SE_BREC_06);
            *p_sequence = SEQUENCE_ERROR_FADEOUT_START;
        }
        break;
    case SEQUENCE_PLAY_FADEOUT_START:
        BattleRecorderFade_StartFade(p_wk->p_param->fade, BATTLE_RECORDER_FADE_TYPE_ALPHA_BG012,
                                     BATTLE_RECORDER_FADE_DISPLAY_BOTH, BATTLE_RECORDER_FADE_DIRECTION_OUT);
        *p_sequence = SEQUENCE_PLAY_FADEOUT_WAIT;
        break;
    case SEQUENCE_PLAY_FADEOUT_WAIT:
        if (BattleRecorderFade_IsEnd(p_wk->p_param->fade)) {
            *p_sequence = SEQUENCE_PLAY_END;
        }
        break;
    case SEQUENCE_PLAY_END:
        if (!GFL_SndIsPlaying(SEQ_SE_BREC_04)) {
            BattleRecorderRecord_DeleteText(p_wk, p_wk->p_param);
            BattleRecorderSequence_End(p_wk->seq);
        }
        break;
    case SEQUENCE_ERROR_FADEOUT_START:
        BattleRecorderFade_StartFade(p_wk->p_param->fade, BATTLE_RECORDER_FADE_TYPE_ALPHA_BG012,
                                     BATTLE_RECORDER_FADE_DISPLAY_BOTH, BATTLE_RECORDER_FADE_DIRECTION_OUT);
        *p_sequence = SEQUENCE_ERROR_FADEOUT_WAIT;
        break;
    case SEQUENCE_ERROR_FADEOUT_WAIT:
        if (BattleRecorderFade_IsEnd(p_wk->p_param->fade)) {
            *p_sequence = SEQUENCE_ERROR_END;
        }
        break;
    case SEQUENCE_ERROR_END:
        BattleRecorderRecord_DeleteText(p_wk, p_wk->p_param);
        BattleRecorderSequence_SetNext(p_seqwk, BattleRecorderRecord_SequenceStart);
        break;
    }
}

// Marks the saved video as watched to its end, then shows the screen
static void BattleRecorderRecord_SequenceSecureSave(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs) {
    enum {
        SEQUENCE_FADEIN_START,
        SEQUENCE_FADEIN_WAIT,
        SEQ_WAIT,
        SEQUENCE_SAVE_INIT,
        SEQUENCE_SAVE_MAIN,
        SEQUENCE_FADEOUT_START,
        SEQUENCE_FADEOUT_WAIT,
        SEQ_END,
    };
    BattleRecorderRecordWork *p_wk = p_work_adrs;

    switch (*p_sequence) {
    case SEQUENCE_FADEIN_START:
        BattleRecorderRecord_CreateText(p_wk, p_wk->p_param);
        BattleRecorderText_Print(p_wk->text, p_wk->p_param->res, 0x152);
        BattleRecorderFade_StartFade(p_wk->p_param->fade, BATTLE_RECORDER_FADE_TYPE_ALPHA_BG012,
                                     BATTLE_RECORDER_FADE_DISPLAY_BOTH, BATTLE_RECORDER_FADE_DIRECTION_IN);
        *p_sequence = SEQUENCE_FADEIN_WAIT;
        break;
    case SEQUENCE_FADEIN_WAIT:
        if (BattleRecorderFade_IsEnd(p_wk->p_param->fade)) {
            *p_sequence = SEQ_WAIT;
        }
        break;
    case SEQ_WAIT:
        *p_sequence = SEQUENCE_SAVE_INIT;
        break;
    case SEQUENCE_SAVE_INIT:
        p_wk->saveSeq = 0;
        p_wk->saveSequence2 = 0;
        *p_sequence = SEQUENCE_SAVE_MAIN;
        break;
    case SEQUENCE_SAVE_MAIN:
        // GFL_ASSERT written out: the game prints the names this code had before, for
        // BATTLE_RECORDER_RECODE_PROC_OTHER_02 (BR_RECODE_PROC_OTHER_02)
        if (!(p_wk->p_param->mode <= BATTLE_RECORDER_RECODE_PROC_OTHER_02)) {
            GFL_DebugAssertFail("", 0, "p_wk->p_param->mode <= BR_RECODE_PROC_OTHER_02");
        }
        if (BattleRecordOv_SaveSecureVideo(p_wk->p_param->gameData, p_wk->p_param->mode, &p_wk->saveSeq,
                                           &p_wk->saveSequence2, p_wk->heapId) == SAVE_RESULT_OK) {
            BattleRec_DecryptBody();
            p_wk->isSecure = BattleRec_GetHeaderValue(p_wk->header, BATTLE_REC_HEADER_SECURE, 0);
            *p_sequence = SEQUENCE_FADEOUT_START;
        }
        break;
    case SEQUENCE_FADEOUT_START:
        BattleRecorderFade_StartFade(p_wk->p_param->fade, BATTLE_RECORDER_FADE_TYPE_ALPHA_BG012,
                                     BATTLE_RECORDER_FADE_DISPLAY_BOTH, BATTLE_RECORDER_FADE_DIRECTION_OUT);
        *p_sequence = SEQUENCE_FADEOUT_WAIT;
        break;
    case SEQUENCE_FADEOUT_WAIT:
        if (BattleRecorderFade_IsEnd(p_wk->p_param->fade)) {
            *p_sequence = SEQ_END;
        }
        break;
    case SEQ_END:
        BattleRecorderRecord_DeleteText(p_wk, p_wk->p_param);
        BattleRecorderSequence_SetNext(p_seqwk, BattleRecorderRecord_SequenceStart);
        break;
    }
}

// Asks before a saved video that was never watched to its end plays, since the game is saved first
static void BattleRecorderRecord_SequenceConfirmPlay(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs) {
    enum {
        SEQUENCE_FADEOUT_START,
        SEQUENCE_FADEOUT_WAIT,
        SEQUENCE_CHANGE,
        SEQUENCE_FADEIN_START,
        SEQUENCE_FADEIN_WAIT,
        SEQ_WAIT,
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
    BattleRecorderRecordWork *p_wk = p_work_adrs;

    switch (*p_sequence) {
    case SEQUENCE_FADEOUT_START:
        BattleRecorderFade_StartFade(p_wk->p_param->fade, BATTLE_RECORDER_FADE_TYPE_ALPHA_BG012,
                                     BATTLE_RECORDER_FADE_DISPLAY_BOTH, BATTLE_RECORDER_FADE_DIRECTION_OUT);
        *p_sequence = SEQUENCE_FADEOUT_WAIT;
        break;
    case SEQUENCE_FADEOUT_WAIT:
        if (BattleRecorderFade_IsEnd(p_wk->p_param->fade)) {
            *p_sequence = SEQUENCE_CHANGE;
        }
        break;
    case SEQUENCE_CHANGE:
        if (p_wk->isProfile) {
            BattleRecorderRecord_DeleteProfile(p_wk, p_wk->p_param);
        } else {
            BattleRecorderRecord_DeleteInfo(p_wk, p_wk->p_param);
        }
        BattleRecorderRecord_DeleteButtons(p_wk, p_wk->p_param);
        BattleRecorderRecord_CreateConfirm(p_wk, p_wk->p_param);
        *p_sequence = SEQUENCE_FADEIN_START;
        break;
    case SEQUENCE_FADEIN_START:
        BattleRecorderFade_StartFade(p_wk->p_param->fade, BATTLE_RECORDER_FADE_TYPE_ALPHA_BG012,
                                     BATTLE_RECORDER_FADE_DISPLAY_BOTH, BATTLE_RECORDER_FADE_DIRECTION_IN);
        (*p_sequence)++;
        break;
    case SEQUENCE_FADEIN_WAIT:
        if (BattleRecorderFade_IsEnd(p_wk->p_param->fade)) {
            (*p_sequence)++;
        }
        break;
    case SEQ_WAIT:
        (*p_sequence)++;
        break;
    case SEQUENCE_INPUT: {
        u32 x;
        u32 y;

        if (GFL_HIDGetTouchPressedPoint(&x, &y)) {
            if (BattleRecorderRecord_GetTrgYes(p_wk, x, y)) {
                *p_sequence = SEQUENCE_YES_FADEOUT_START;
            } else if (BattleRecorderRecord_GetTrgNumber(p_wk, x, y)) {
                *p_sequence = SEQUENCE_NO_FADEOUT_START;
            }
        }
        break;
    }
    case SEQUENCE_YES_FADEOUT_START:
        BattleRecorderFade_StartFade(p_wk->p_param->fade, BATTLE_RECORDER_FADE_TYPE_ALPHA_BG012,
                                     BATTLE_RECORDER_FADE_DISPLAY_BOTH, BATTLE_RECORDER_FADE_DIRECTION_OUT);
        (*p_sequence)++;
        break;
    case SEQUENCE_YES_FADEOUT_WAIT:
        if (BattleRecorderFade_IsEnd(p_wk->p_param->fade)) {
            (*p_sequence)++;
        }
        break;
    case SEQUENCE_YES_END:
        BattleRecorderRecord_DeleteConfirm(p_wk, p_wk->p_param);
        *p_sequence = SEQUENCE_SAVE_INIT;
        break;
    case SEQUENCE_NO_FADEOUT_START:
        BattleRecorderFade_StartFade(p_wk->p_param->fade, BATTLE_RECORDER_FADE_TYPE_ALPHA_BG012,
                                     BATTLE_RECORDER_FADE_DISPLAY_BOTH, BATTLE_RECORDER_FADE_DIRECTION_OUT);
        (*p_sequence)++;
        break;
    case SEQUENCE_NO_FADEOUT_WAIT:
        if (BattleRecorderFade_IsEnd(p_wk->p_param->fade)) {
            (*p_sequence)++;
        }
        break;
    case SEQUENCE_NO_END:
        BattleRecorderRecord_DeleteConfirm(p_wk, p_wk->p_param);
        BattleRecorderSequence_SetNext(p_seqwk, BattleRecorderRecord_SequenceStart);
        break;
    case SEQUENCE_SAVE_INIT:
        BattleRecorderRecord_CreateText(p_wk, p_wk->p_param);
        *p_sequence = SEQUENCE_SAVE_FADEIN_START;
        break;
    case SEQUENCE_SAVE_FADEIN_START:
        BattleRecorderText_Print(p_wk->text, p_wk->p_param->res, 0x152);
        BattleRecorderFade_StartFade(p_wk->p_param->fade, BATTLE_RECORDER_FADE_TYPE_ALPHA_BG012,
                                     BATTLE_RECORDER_FADE_DISPLAY_BOTH, BATTLE_RECORDER_FADE_DIRECTION_IN);
        *p_sequence = SEQUENCE_SAVE_FADEIN_WAIT;
        break;
    case SEQUENCE_SAVE_FADEIN_WAIT:
        if (BattleRecorderFade_IsEnd(p_wk->p_param->fade)) {
            *p_sequence = SEQUENCE_SAVE_WAIT;
        }
        break;
    case SEQUENCE_SAVE_WAIT:
        *p_sequence = SEQUENCE_SAVE_START;
        break;
    case SEQUENCE_SAVE_START:
        GameData_StartSave(p_wk->p_param->gameData);
        *p_sequence = SEQUENCE_SAVE_MAIN;
        break;
    case SEQUENCE_SAVE_MAIN:
        if (GameData_UpdateSave(p_wk->p_param->gameData) == SAVE_RESULT_OK) {
            BattleRecorderBallEffect_Start(p_wk->ballEffect[CLACT_SURFACE_MAIN], BATTLE_RECORDER_BALL_EFFECT_NONE,
                                           NULL);
            *p_sequence = SEQUENCE_PLAY_FADEOUT_START;
        }
        break;
    case SEQUENCE_PLAY_FADEOUT_START:
        BattleRecorderFade_StartFade(p_wk->p_param->fade, BATTLE_RECORDER_FADE_TYPE_ALPHA_BG012,
                                     BATTLE_RECORDER_FADE_DISPLAY_BOTH, BATTLE_RECORDER_FADE_DIRECTION_OUT);
        *p_sequence = SEQUENCE_PLAY_FADEOUT_WAIT;
        break;
    case SEQUENCE_PLAY_FADEOUT_WAIT:
        if (BattleRecorderFade_IsEnd(p_wk->p_param->fade)) {
            *p_sequence = SEQUENCE_PLAY_END;
        }
        break;
    case SEQUENCE_PLAY_END:
        if (!GFL_SndIsPlaying(SEQ_SE_BREC_04)) {
            BattleRecorderRecord_DeleteText(p_wk, p_wk->p_param);
            p_wk->p_param->result = BATTLE_RECORDER_RECORD_RESULT_PLAY_VIDEO;
            BattleRecorderProcSystem_Interrupt(p_wk->p_param->procSystem);
            BattleRecorderSequence_End(p_seqwk);
        }
        break;
    }
}

// Makes the summary of the video on the main screen
static void BattleRecorderRecord_CreateInfo(BattleRecorderRecordWork *p_wk, BattleRecorderRecordProcParam *p_param) {
    int i;
    Font *font;
    MsgData *msg;
    WordSet *wordSet;
    BOOL isPrint;
    StrBuf *str;

    if (p_wk->isInfoCreated) {
        return;
    }
    p_wk->isInfoCreated = TRUE;

    if (BattleRecorderRecord_IsMultiMode(p_wk->header)) {
        BattleRecorderResource_LoadBG(p_param->res, BATTLE_RECORDER_RESOURCE_BG_RECORD_INFO_SMALL_TEAM, p_wk->heapId);
    } else {
        BattleRecorderResource_LoadBG(p_param->res, BATTLE_RECORDER_RESOURCE_BG_RECORD_INFO, p_wk->heapId);
    }
    font = BattleRecorderResource_GetFont(p_param->res);
    msg = BattleRecorderResource_GetMessageData(p_param->res);
    wordSet = BattleRecorderResource_GetWordSet(p_param->res);

    for (i = 0; i < MSGWIN_MAX; i++) {
        const BattleRecorderRecordMessageWinData *data = &sBattleRecorderRecordInfoWins[i];

        p_wk->msgWin[i] =
            BattleRecorderMessageWindow_Init(1, data->x, data->y, data->w, data->h, 14, p_wk->que, p_wk->heapId);
        switch (i) {
        case MSGWIN_NAME: {
            StrBuf *name;
            StrBuf *src;

            str = GFL_StrBufCreate(0x80, p_wk->heapId);
            name = GdsProfile_CreateNameStrBuf(p_wk->profile, p_wk->heapId);
            src = GFL_MsgDataLoadStrbufNew(msg, data->messageID);
            GFL_WordSetSetStrbuf(wordSet, 0, name, GdsProfile_GetSex(p_wk->profile), 1, 2);
            GFL_WordSetFormatStrbuf(wordSet, str, src);
            GFL_StrBufFree(name);
            GFL_StrBufFree(src);
            BattleRecorderMessageWindow_SetPosition(p_wk->msgWin[i], 0, 1, BATTLE_RECORDER_MSGWIN_POSITION_ABSOLUTE);
            isPrint = TRUE;
            break;
        }
        case MSGWIN_MODE: {
            u32 mode = BattleRec_GetHeaderValue(p_wk->header, BATTLE_REC_HEADER_MODE, 0);

            str = GFL_MsgDataLoadStrbufNew(msg, mode + data->messageID);
            BattleRecorderMessageWindow_SetPosition(p_wk->msgWin[i], 0, 1, BATTLE_RECORDER_MSGWIN_POSITION_ABSOLUTE);
            isPrint = TRUE;
            break;
        }
        case MSGWIN_NUMBER: {
            // The video's number is shown as 12-34567-89012
            u64 number = BattleRec_GetHeaderValue(p_wk->header, BATTLE_REC_HEADER_DATA_NUMBER, 0);
            u32 low;
            u32 middle;
            u32 high;
            PMSData pms;
            StrBuf *intro;
            StrBuf *src;

            low = number % 100000;
            number /= 100000;
            middle = number % 100000;
            number /= 100000;
            high = number;

            intro = GdsProfile_GetIntroduction(p_wk->profile, &pms, p_wk->heapId);
            if (intro != NULL) {
                src = GFL_MsgDataLoadStrbufNew(msg, 0xd);
                GFL_StrBufFree(intro);
            } else {
                src = GFL_MsgDataLoadStrbufNew(msg, data->messageID);
            }
            str = GFL_StrBufCreate(0x80, p_wk->heapId);
            WordSetNumber(wordSet, 2, low, 5, 2, TRUE);
            WordSetNumber(wordSet, 1, middle, 5, 2, TRUE);
            WordSetNumber(wordSet, 0, high, 2, 2, TRUE);
            GFL_WordSetFormatStrbuf(wordSet, str, src);
            BattleRecorderMessageWindow_SetPosition(p_wk->msgWin[i], 0, 1, BATTLE_RECORDER_MSGWIN_POSITION_ABSOLUTE);
            GFL_StrBufFree(src);
            isPrint = TRUE;
            break;
        }
        case MSGWIN_COUNTER:
            if (BattleRecorderRecord_IsCounterMode(p_wk->header)) {
                u32 counter = BattleRec_GetHeaderValue(p_wk->header, BATTLE_REC_HEADER_COUNTER, 0);
                StrBuf *src;

                str = GFL_StrBufCreate(0x80, p_wk->heapId);
                src = GFL_MsgDataLoadStrbufNew(msg, data->messageID);
                WordSetNumber(wordSet, 0, counter, 4, 0, TRUE);
                GFL_WordSetFormatStrbuf(wordSet, str, src);
                GFL_StrBufFree(src);
                BattleRecorderMessageWindow_SetPosition(p_wk->msgWin[i], 0, 1,
                                                        BATTLE_RECORDER_MSGWIN_POSITION_WH_CENTER);
                isPrint = TRUE;
            } else {
                isPrint = FALSE;
            }
            break;
        case MSGWIN_COUNTER_UNIT:
            if (BattleRecorderRecord_IsCounterMode(p_wk->header)) {
                str = GFL_MsgDataLoadStrbufNew(msg, data->messageID);
                BattleRecorderMessageWindow_SetPosition(p_wk->msgWin[i], 0, 1,
                                                        BATTLE_RECORDER_MSGWIN_POSITION_WH_CENTER);
                isPrint = TRUE;
            } else {
                isPrint = FALSE;
            }
            break;
        }
        if (isPrint) {
            BattleRecorderMessageWindow_PrintBuf(p_wk->msgWin[i], str, font, BATTLE_RECORDER_RECORD_PRINT_COLOR);
            GFL_StrBufFree(str);
        }
    }

    BattleRecorderRecord_CreateIcons(p_wk, p_param->unit, p_wk->header, p_wk->heapId);
}

// Makes the icons of the video's Pokémon, each side's closed up to its first places
static void BattleRecorderRecord_CreateIcons(BattleRecorderRecordWork *p_wk, CellActorUnit *unit,
                                             BattleRecHeader *header, HeapID heapId) {
    u32 species[BATTLE_REC_HEADER_PKM_MAX];
    u32 form[BATTLE_REC_HEADER_PKM_MAX];
    u32 gender[BATTLE_REC_HEADER_PKM_MAX];
    int cnt = 0;
    int layout;
    ArcTool *handle;
    int step;
    int start;
    int end;
    int i;
    int idx;

    handle = GFL_ArcSysCreateFileHandle(ARCID_POKEICON, HEAPID_TAIL(heapId));
    p_wk->iconPlt = ClActSys_LoadPlttEx(handle, PokeIcon_GetPaletteFile(), CLACT_SURFACE_MAIN, 0x80, heapId);
    p_wk->iconCell = ClActSys_LoadCellAnims(handle, PokeIcon_GetCellFile_Main(), getOBJTileMapping_MainEng(), heapId);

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
            monsno = BattleRec_GetHeaderValue(header, BATTLE_REC_HEADER_SPECIES, i);
            formno = BattleRec_GetHeaderValue(header, BATTLE_REC_HEADER_FORM, i);
            sex = BattleRec_GetHeaderValue(header, BATTLE_REC_HEADER_GENDER, i);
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
    } while (end <= BATTLE_REC_HEADER_PKM_MAX);

    for (i = 0; i < BATTLE_REC_HEADER_PKM_MAX; i++) {
        p_wk->icon[i] = NULL;
        p_wk->iconCharacter[i] = -1;
        if (species[i] != 0) {
            ClActorSetup setup;

            p_wk->iconCharacter[i] =
                ClActSys_LoadChars(handle, PokeParty_GetIconIndex(species[i], form[i], gender[i], FALSE), FALSE,
                                   CLACT_SURFACE_MAIN, heapId);
            MI_CpuFill8(&setup, 0, sizeof(ClActorSetup));
            setup.x = sBattleRecorderRecordIconPosition[layout][i].x + 8;
            setup.y = sBattleRecorderRecordIconPosition[layout][i].y - 12;
            setup.sequence = 1;
            setup.priority = BATTLE_REC_HEADER_PKM_MAX - cnt;
            p_wk->icon[cnt] =
                ClActor_Create(unit, p_wk->iconCharacter[i], p_wk->iconPlt, p_wk->iconCell, &setup, 0, heapId);
            ClActor_SetObjMode(p_wk->icon[cnt], 1);
            ClActor_SetPalette(p_wk->icon[cnt], PokeIcon_GetPalette(species[i], form[i], gender[i], FALSE), 0);
            cnt++;
        }
    }

    GFL_ArcToolFree(handle);
}

static void BattleRecorderRecord_CreateProfile(BattleRecorderRecordWork *p_wk, BattleRecorderRecordProcParam *p_param) {
    if (p_wk->profileWindow == NULL && !p_wk->isProfileCreated) {
        u32 type;

        p_wk->isProfileCreated = TRUE;
        if (p_wk->p_param->mode == BATTLE_RECORDER_RECORD_MODE_MINE) {
            type = BATTLE_RECORDER_PROFILE_TYPE_TRAINER;
        } else {
            type = BATTLE_RECORDER_PROFILE_TYPE_UNION;
        }
        p_wk->profileWindow =
            BattleRecorderProfile_Init(p_wk->profile, p_param->res, p_param->unit, p_wk->que, type, p_wk->heapId);
    }
}

static void BattleRecorderRecord_DeleteProfile(BattleRecorderRecordWork *p_wk, BattleRecorderRecordProcParam *p_param) {
    if (p_wk->isProfileCreated && p_wk->profileWindow != NULL) {
        BattleRecorderProfile_Exit(p_wk->profileWindow);
        p_wk->profileWindow = NULL;
        p_wk->isProfileCreated = FALSE;
    }
}

static void BattleRecorderRecord_DeleteInfo(BattleRecorderRecordWork *p_wk, BattleRecorderRecordProcParam *p_param) {
    int i;

    if (p_wk->isInfoCreated) {
        for (i = 0; i < BATTLE_REC_HEADER_PKM_MAX; i++) {
            if (p_wk->icon[i] != NULL) {
                ClActor_SetVisible(p_wk->icon[i], FALSE);
                ClActor_Delete(p_wk->icon[i]);
                p_wk->icon[i] = NULL;
            }
            if (p_wk->iconCharacter[i] != -1) {
                ClActSys_FreeChars(p_wk->iconCharacter[i]);
                p_wk->iconCharacter[i] = -1;
            }
        }
        if (p_wk->iconPlt != -1) {
            ClActSys_FreePltt(p_wk->iconPlt);
            p_wk->iconPlt = -1;
        }
        if (p_wk->iconCell != -1) {
            ClActSys_FreeCellAnims(p_wk->iconCell);
            p_wk->iconCell = -1;
        }
        for (i = 0; i < MSGWIN_MAX; i++) {
            if (p_wk->msgWin[i] != NULL) {
                BattleRecorderMessageWindow_Exit(p_wk->msgWin[i]);
                p_wk->msgWin[i] = NULL;
            }
        }
        BattleRecorderResource_UnloadBG(p_param->res, BATTLE_RECORDER_RESOURCE_BG_RECORD_INFO);
        GFL_BGSysLoadScr(1);
        p_wk->isInfoCreated = FALSE;
    }
}

// Makes the buttons and the title on the sub screen
static void BattleRecorderRecord_CreateButtons(BattleRecorderRecordWork *p_wk, BattleRecorderRecordProcParam *p_param) {
    Font *font;
    MsgData *msg;

    if (p_wk->isButtonsCreated) {
        return;
    }
    p_wk->isButtonsCreated = TRUE;

    BattleRecorderResource_LoadBG(p_param->res, BATTLE_RECORDER_RESOURCE_BG_RECORD_CONTROLS, p_wk->heapId);
    BattleRecorderResource_LoadOBJ(p_param->res, BATTLE_RECORDER_RESOURCE_OBJ_CONTROLS_S, p_wk->heapId);
    font = BattleRecorderResource_GetFont(p_param->res);
    msg = BattleRecorderResource_GetMessageData(p_param->res);

    if (p_wk->canSave) {
        ClActorSetup setup;
        BattleRecorderResourceObjData obj;

        MI_CpuFill8(&setup, 0, sizeof(ClActorSetup));
        setup.x = 24;
        setup.y = 168;
        setup.sequence = 0;
        setup.priority = 1;
        BattleRecorderResource_GetObjData(p_param->res, BATTLE_RECORDER_RESOURCE_OBJ_CONTROLS_S, &obj);
        p_wk->btn[BUTTON_RETURN] = BattleRecorderButton_InitEx(&setup, 4, 96, CLACT_SURFACE_SUB, p_param->unit,
                                                               p_wk->bmpoam, font, msg, &obj, p_wk->heapId);
        setup.x = 136;
        setup.sequence = 3;
        p_wk->btn[BUTTON_SAVE] = BattleRecorderButton_InitEx(&setup, 0x54, 96, CLACT_SURFACE_SUB, p_param->unit,
                                                             p_wk->bmpoam, font, msg, &obj, p_wk->heapId);
    } else {
        ClActorSetup setup;
        BattleRecorderResourceObjData obj;

        MI_CpuFill8(&setup, 0, sizeof(ClActorSetup));
        setup.x = 80;
        setup.y = 168;
        setup.sequence = 0;
        setup.priority = 1;
        BattleRecorderResource_GetObjData(p_param->res, BATTLE_RECORDER_RESOURCE_OBJ_CONTROLS_S, &obj);
        p_wk->btn[BUTTON_RETURN] = BattleRecorderButton_InitEx(&setup, 4, 96, CLACT_SURFACE_SUB, p_param->unit,
                                                               p_wk->bmpoam, font, msg, &obj, p_wk->heapId);
    }

    p_wk->title[0] = BattleRecorderMessageWindow_Init(4, 8, 3, 16, 2, 14, p_wk->que, p_wk->heapId);
    if (p_wk->isProfile) {
        BattleRecorderMessageWindow_Print(p_wk->title[0], msg, 0x72, font, BATTLE_RECORDER_RECORD_PRINT_COLOR);
    } else {
        BattleRecorderMessageWindow_Print(p_wk->title[0], msg, 0x71, font, BATTLE_RECORDER_RECORD_PRINT_COLOR);
    }
}

static void BattleRecorderRecord_DeleteButtons(BattleRecorderRecordWork *p_wk, BattleRecorderRecordProcParam *p_param) {
    int i;

    if (p_wk->isButtonsCreated) {
        if (p_wk->title[0] != NULL) {
            BattleRecorderMessageWindow_Exit(p_wk->title[0]);
            p_wk->title[0] = NULL;
        }
        for (i = 0; i < BUTTON_MAX; i++) {
            if (p_wk->btn[i] != NULL) {
                BattleRecorderButton_Exit(p_wk->btn[i]);
                p_wk->btn[i] = NULL;
            }
        }
        GFL_BGSysLoadScr(4);
        BattleRecorderResource_UnloadOBJ(p_param->res, BATTLE_RECORDER_RESOURCE_OBJ_CONTROLS_S);
        BattleRecorderResource_UnloadBG(p_param->res, BATTLE_RECORDER_RESOURCE_BG_RECORD_CONTROLS);
        p_wk->isButtonsCreated = FALSE;
    }
}

// Makes the text box and starts the balls turning, for a download or a save
static void BattleRecorderRecord_CreateText(BattleRecorderRecordWork *p_wk, BattleRecorderRecordProcParam *p_param) {
    if (!p_wk->isTextCreated) {
        BattleRecorderPoint pos;

        p_wk->isTextCreated = TRUE;
        if (p_wk->text == NULL) {
            p_wk->text = BattleRecorderText_Init(p_wk->p_param->res, p_wk->que, p_wk->heapId);
        }
        pos.x = 0x80;
        pos.y = 0x60;
        BattleRecorderBallEffect_Start(p_wk->ballEffect[CLACT_SURFACE_MAIN], BATTLE_RECORDER_BALL_EFFECT_ROT, &pos);
    }
}

static void BattleRecorderRecord_DeleteText(BattleRecorderRecordWork *p_wk, BattleRecorderRecordProcParam *p_param) {
    if (p_wk->isTextCreated) {
        BattleRecorderBallEffect_Start(p_wk->ballEffect[CLACT_SURFACE_MAIN], BATTLE_RECORDER_BALL_EFFECT_NONE, NULL);
        if (p_wk->text != NULL) {
            BattleRecorderText_Exit(p_wk->text, p_wk->p_param->res);
            p_wk->text = NULL;
        }
        p_wk->isTextCreated = FALSE;
    }
}

// Makes the question before an unwatched video plays, with its two answers
static void BattleRecorderRecord_CreateConfirm(BattleRecorderRecordWork *p_wk, BattleRecorderRecordProcParam *p_param) {
    Font *font;
    MsgData *msg;
    int i;

    if (!p_wk->isConfirmCreated) {
        p_wk->isConfirmCreated = TRUE;
        if (p_wk->text == NULL) {
            p_wk->text = BattleRecorderText_Init(p_param->res, p_wk->que, p_wk->heapId);
        }
        BattleRecorderText_Print(p_wk->text, p_param->res, 0x14f);
        BattleRecorderResource_LoadBG(p_param->res, BATTLE_RECORDER_RESOURCE_BG_CONFIRM, p_wk->heapId);
        font = BattleRecorderResource_GetFont(p_param->res);
        msg = BattleRecorderResource_GetMessageData(p_param->res);
        for (i = 0; i < BATTLE_RECORDER_RECORD_TITLE_MAX; i++) {
            const BattleRecorderRecordMessageWinData *data = &sBattleRecorderRecordConfirmWins[i];

            p_wk->title[i] =
                BattleRecorderMessageWindow_Init(4, data->x, data->y, data->w, data->h, 14, p_wk->que, p_wk->heapId);
            BattleRecorderMessageWindow_Print(p_wk->title[i], msg, data->messageID, font,
                                              BATTLE_RECORDER_RECORD_PRINT_COLOR);
        }
    }
}

static void BattleRecorderRecord_DeleteConfirm(BattleRecorderRecordWork *p_wk, BattleRecorderRecordProcParam *p_param) {
    int i;

    if (p_wk->isConfirmCreated) {
        for (i = 0; i < BATTLE_RECORDER_RECORD_TITLE_MAX; i++) {
            if (p_wk->title[i] != NULL) {
                BattleRecorderMessageWindow_Exit(p_wk->title[i]);
                p_wk->title[i] = NULL;
            }
        }
        GFL_BGSysLoadScr(4);
        BattleRecorderResource_UnloadBG(p_param->res, BATTLE_RECORDER_RESOURCE_BG_CONFIRM);
        if (p_wk->text != NULL) {
            BattleRecorderText_Exit(p_wk->text, p_param->res);
            p_wk->text = NULL;
        }
        p_wk->isConfirmCreated = FALSE;
    }
}

// Whether the Pokémon icons use the four-Trainer multi layout, with three slots per Trainer.
static BOOL BattleRecorderRecord_IsMultiMode(BattleRecHeader *header) {
    u32 modeIndex = BattleRec_GetHeaderValue(header, BATTLE_REC_HEADER_MODE, 0);

    switch (modeIndex) {
    case BATTLE_REC_MODE_COLOSSEUM_MULTI_NO_RESTRICTIONS:
    case BATTLE_REC_MODE_COLOSSEUM_MULTI_FLAT:
    case BATTLE_REC_MODE_COLOSSEUM_MULTI_NO_RESTRICTIONS_LAUNCHER:
    case BATTLE_REC_MODE_COLOSSEUM_MULTI_FLAT_LAUNCHER:
    case BATTLE_REC_MODE_BATTLE_SUBWAY_MULTI:
        return TRUE;
    default:
        return FALSE;
    }
}

// Whether the video's battle mode has a counter to show, such as a Battle Subway streak
static BOOL BattleRecorderRecord_IsCounterMode(BattleRecHeader *header) {
    BOOL ret = FALSE;
    u32 modeIndex = BattleRec_GetHeaderValue(header, BATTLE_REC_HEADER_MODE, 0);

    switch (modeIndex) {
    case BATTLE_REC_MODE_BATTLE_SUBWAY_SINGLE:
    case BATTLE_REC_MODE_BATTLE_SUBWAY_DOUBLE:
    case BATTLE_REC_MODE_BATTLE_SUBWAY_MULTI:
        return TRUE;
    }
    return ret;
}

// The title, which swaps the summary and the profile
static BOOL BattleRecorderRecord_GetTrgChange(BattleRecorderRecordWork *p_wk, u32 x, u32 y) {
    BOOL ret = ((u32)(x - 64) <= (u32)(200 - 64)) & ((u32)(y - 16) <= (u32)(48 - 16));

    if (ret) {
        BattleRecorderPoint pos;

        pos.x = x;
        pos.y = y;
        BattleRecorderBallEffect_Start(p_wk->ballEffect[CLACT_SURFACE_SUB], BATTLE_RECORDER_BALL_EFFECT_SPREAD, &pos);
        GFL_SndSEPlay(SEQ_SE_BREC_06);
    }
    return ret;
}

// The play button
static BOOL BattleRecorderRecord_GetTrgPlay(BattleRecorderRecordWork *p_wk, u32 x, u32 y) {
    BOOL ret = ((u32)(x - 80) <= (u32)(176 - 80)) & ((u32)(y - 56) <= (u32)(120 - 56));

    if (ret) {
        BattleRecorderPoint pos;

        pos.x = x;
        pos.y = y;
        BattleRecorderBallEffect_Start(p_wk->ballEffect[CLACT_SURFACE_SUB], BATTLE_RECORDER_BALL_EFFECT_SPREAD, &pos);
        GFL_SndSEPlay(SEQ_SE_BREC_06);
    }
    return ret;
}

// The answers of the question before an unwatched video plays
static BOOL BattleRecorderRecord_GetTrgYes(BattleRecorderRecordWork *p_wk, u32 x, u32 y) {
    BOOL ret = ((u32)(x - 32) <= (u32)(104 - 32)) & ((u32)(y - 48) <= (u32)(64 - 48));

    if (ret) {
        BattleRecorderPoint pos;

        pos.x = x;
        pos.y = y;
        BattleRecorderBallEffect_Start(p_wk->ballEffect[CLACT_SURFACE_SUB], BATTLE_RECORDER_BALL_EFFECT_SPREAD, &pos);
        GFL_SndSEPlay(SEQ_SE_BREC_06);
    }
    return ret;
}

static BOOL BattleRecorderRecord_GetTrgNumber(BattleRecorderRecordWork *p_wk, u32 x, u32 y) {
    BOOL ret = ((u32)(x - 144) <= (u32)(216 - 144)) & ((u32)(y - 48) <= (u32)(64 - 48));

    if (ret) {
        BattleRecorderPoint pos;

        pos.x = x;
        pos.y = y;
        BattleRecorderBallEffect_Start(p_wk->ballEffect[CLACT_SURFACE_SUB], BATTLE_RECORDER_BALL_EFFECT_SPREAD, &pos);
        GFL_SndSEPlay(SEQ_SE_BREC_06);
    }
    return ret;
}
