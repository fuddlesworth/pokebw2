// The Battle Recorder's battle video deletion screen: it asks twice whether to delete the saved battle video of a
// slot, then deletes it and says so. The name is a guess: the ROM gives none, and br_core.c runs it as
// BATTLE_RECORDER_PROCID_BATTLE_VIDEO_DELETE

#include "types.h"
#include "app/battle_recorder/battle_recorder_battle_video_delete_proc.h"
#include "app/battle_recorder/battle_recorder_core.h"
#include "app/battle_recorder/battle_recorder_fade.h"
#include "app/battle_recorder/battle_recorder_overlay.h"
#include "app/battle_recorder/battle_recorder_proc_system.h"
#include "app/battle_recorder/battle_recorder_resource.h"
#include "app/battle_recorder/battle_recorder_util.h"
#include "constants/sound.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/save/save_backup_system.h"
#include "gfl/task/task_proc_system.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_word_set.h"

// The answers of the question
enum {
    MSGWIN_YES,
    MSGWIN_NUMBER,
    MSGWIN_MAX,
};

#define BATTLE_RECORDER_BATTLE_VIDEO_DELETE_PRINT_COLOR 0x3da0

typedef struct {
    PrintQueue *que;
    BattleRecorderMessageWindow *text;
    BattleRecorderSequence *seq;
    BattleRecorderMessageWindow *messageWindow[MSGWIN_MAX];
    // For the main and the sub screen
    BattleRecorderBallEffect *ballEffect[2];
    u16 heapId;
    BattleRecorderBattleVideoDeleteProcParam *p_param;
    u32 cnt;
} BattleRecorderBattleVideoDeleteWork;

// Where a window is, in tiles, and its message
typedef struct {
    u8 x;
    u8 y;
    u8 w;
    u8 h;
    u32 messageID;
} BattleRecorderBattleVideoDeleteMessageWindowData;

static BOOL BattleRecorderBattleVideoDelete_ProcInit(GameProc *proc, u32 *state, void *param, void *work);
static BOOL BattleRecorderBattleVideoDelete_ProcExit(GameProc *proc, u32 *state, void *param, void *work);
static BOOL BattleRecorderBattleVideoDelete_ProcMain(GameProc *proc, u32 *state, void *param, void *work);
static void BattleRecorderBattleVideoDelete_SequenceFadeIn(BattleRecorderSequence *p_seqwk, u32 *p_sequence,
                                                           void *p_work_adrs);
static void BattleRecorderBattleVideoDelete_SequenceFadeOut(BattleRecorderSequence *p_seqwk, u32 *p_sequence,
                                                            void *p_work_adrs);
static void BattleRecorderBattleVideoDelete_SequenceMain(BattleRecorderSequence *p_seqwk, u32 *p_sequence,
                                                         void *p_work_adrs);
static void BattleRecorderBattleVideoDelete_CreateConfirm(BattleRecorderBattleVideoDeleteWork *p_work,
                                                          BattleRecorderBattleVideoDeleteProcParam *p_param);
static void BattleRecorderBattleVideoDelete_DeleteText(BattleRecorderBattleVideoDeleteWork *p_work,
                                                       BattleRecorderBattleVideoDeleteProcParam *p_param);
static void BattleRecorderBattleVideoDelete_DeleteConfirm(BattleRecorderBattleVideoDeleteWork *p_work,
                                                          BattleRecorderBattleVideoDeleteProcParam *p_param);
static BOOL BattleRecorderBattleVideoDelete_GetTrgYes(BattleRecorderBattleVideoDeleteWork *p_work, u32 x, u32 y);
static BOOL BattleRecorderBattleVideoDelete_GetTrgNumber(BattleRecorderBattleVideoDeleteWork *p_work, u32 x, u32 y);

const GameProcFunctions BATTLE_RECORDER_BATTLE_VIDEO_DELETE_PROC_FUNCTIONS = {
    BattleRecorderBattleVideoDelete_ProcInit,
    BattleRecorderBattleVideoDelete_ProcMain,
    BattleRecorderBattleVideoDelete_ProcExit,
};

static const BattleRecorderBattleVideoDeleteMessageWindowData
    sBattleRecorderBattleVideoDeleteConfirmWins[MSGWIN_MAX] = {
        [MSGWIN_YES] = { 4, 6, 9, 2, 0x9f },
        [MSGWIN_NUMBER] = { 18, 6, 9, 2, 0xa0 },
    };

static BOOL BattleRecorderBattleVideoDelete_ProcInit(GameProc *proc, u32 *state, void *param, void *data) {
    BattleRecorderBattleVideoDeleteProcParam *p_param = param;
    BattleRecorderBattleVideoDeleteWork *p_work;
    int i;

    // GFL_ASSERT written out: the game prints the names this code had before, for
    // BATTLE_RECORDER_BATTLE_VIDEO_DELETE_MODE_MAX (BR_BVDELETE_MODE_MAX)
    if (!(p_param->mode < BATTLE_RECORDER_BATTLE_VIDEO_DELETE_MODE_MAX)) {
        GFL_DebugAssertFail("", 0, "p_param->mode < BR_BVDELETE_MODE_MAX");
    }

    p_work = GFL_ProcInitSubsystem(proc, sizeof(BattleRecorderBattleVideoDeleteWork),
                                   BattleRecorderProcSystem_GetHeapID(p_param->procSystem));
    MI_CpuFill8(p_work, 0, sizeof(BattleRecorderBattleVideoDeleteWork));
    p_work->p_param = p_param;
    p_work->heapId = BattleRecorderProcSystem_GetHeapID(p_param->procSystem);

    p_work->seq = BattleRecorderSequence_Init(p_work, BattleRecorderBattleVideoDelete_SequenceFadeIn, p_work->heapId);
    p_work->que = PrintQueue_CreateDefault(p_work->heapId);
    BattleRecorderBattleVideoDelete_CreateConfirm(p_work, p_param);
    for (i = 0; i < 2; i++) {
        p_work->ballEffect[i] = BattleRecorderBallEffect_Init(p_param->unit, p_param->res, i, p_work->heapId);
    }
    return TRUE;
}

static BOOL BattleRecorderBattleVideoDelete_ProcExit(GameProc *proc, u32 *state, void *param, void *data) {
    BattleRecorderBattleVideoDeleteProcParam *p_param = param;
    BattleRecorderBattleVideoDeleteWork *p_work = data;
    int i;

    for (i = 0; i < 2; i++) {
        BattleRecorderBallEffect_Exit(p_work->ballEffect[i]);
    }
    if (p_work->p_param->isDelete) {
        BattleRecorderBattleVideoDelete_DeleteText(p_work, p_param);
    } else {
        BattleRecorderBattleVideoDelete_DeleteText(p_work, p_param);
        BattleRecorderBattleVideoDelete_DeleteConfirm(p_work, p_param);
    }
    PrintQueue_Free(p_work->que);
    BattleRecorderSequence_Exit(p_work->seq);
    GFL_ProcReleaseSubsystem(proc);
    return TRUE;
}

static BOOL BattleRecorderBattleVideoDelete_ProcMain(GameProc *proc, u32 *state, void *param, void *data) {
    BattleRecorderBattleVideoDeleteWork *p_work = data;
    int i;

    BattleRecorderSequence_Main(p_work->seq);
    if (BattleRecorderSequence_IsEnd(p_work->seq)) {
        return TRUE;
    }

    for (i = 0; i < 2; i++) {
        BattleRecorderBallEffect_Main(p_work->ballEffect[i]);
    }
    PrintQueue_Main(p_work->que);
    if (p_work->text != NULL) {
        BattleRecorderText_Main(p_work->text);
    }
    for (i = 0; i < MSGWIN_MAX; i++) {
        if (p_work->messageWindow[i] != NULL) {
            BattleRecorderMessageWindow_Main(p_work->messageWindow[i]);
        }
    }
    return FALSE;
}

static void BattleRecorderBattleVideoDelete_SequenceFadeIn(BattleRecorderSequence *p_seqwk, u32 *p_sequence,
                                                           void *p_work_adrs) {
    enum {
        SEQUENCE_FADEIN_START,
        SEQUENCE_FADEIN_WAIT,
        SEQUENCE_NEXT,
    };
    BattleRecorderBattleVideoDeleteWork *p_work = p_work_adrs;

    switch (*p_sequence) {
    case SEQUENCE_FADEIN_START:
        BattleRecorderFade_StartFade(p_work->p_param->fade, BATTLE_RECORDER_FADE_TYPE_ALPHA_BG012,
                                     BATTLE_RECORDER_FADE_DISPLAY_BOTH, BATTLE_RECORDER_FADE_DIRECTION_IN);
        *p_sequence = SEQUENCE_FADEIN_WAIT;
        break;
    case SEQUENCE_FADEIN_WAIT:
        if (BattleRecorderFade_IsEnd(p_work->p_param->fade)) {
            *p_sequence = SEQUENCE_NEXT;
        }
        break;
    case SEQUENCE_NEXT:
        BattleRecorderSequence_SetNext(p_seqwk, BattleRecorderBattleVideoDelete_SequenceMain);
        break;
    }
}

static void BattleRecorderBattleVideoDelete_SequenceFadeOut(BattleRecorderSequence *p_seqwk, u32 *p_sequence,
                                                            void *p_work_adrs) {
    enum {
        SEQUENCE_FADEOUT_START,
        SEQUENCE_FADEOUT_WAIT,
        SEQUENCE_END,
    };
    BattleRecorderBattleVideoDeleteWork *p_work = p_work_adrs;

    switch (*p_sequence) {
    case SEQUENCE_FADEOUT_START:
        BattleRecorderFade_StartFade(p_work->p_param->fade, BATTLE_RECORDER_FADE_TYPE_ALPHA_BG012,
                                     BATTLE_RECORDER_FADE_DISPLAY_BOTH, BATTLE_RECORDER_FADE_DIRECTION_OUT);
        *p_sequence = SEQUENCE_FADEOUT_WAIT;
        break;
    case SEQUENCE_FADEOUT_WAIT:
        if (BattleRecorderFade_IsEnd(p_work->p_param->fade)) {
            *p_sequence = SEQUENCE_END;
        }
        break;
    case SEQUENCE_END:
        BattleRecorderProcSystem_Pop(p_work->p_param->procSystem);
        BattleRecorderSequence_End(p_seqwk);
        break;
    }
}

// Asks twice, then deletes the video and shows the result until the screen is touched
static void BattleRecorderBattleVideoDelete_SequenceMain(BattleRecorderSequence *p_seqwk, u32 *p_sequence,
                                                         void *p_work_adrs) {
    enum {
        SEQUENCE_INPUT,
        SEQUENCE_INPUT_AGAIN,
        SEQUENCE_FADEOUT_START,
        SEQUENCE_FADEOUT_WAIT,
        SEQUENCE_FADEIN_START,
        SEQUENCE_FADEIN_WAIT,
        SEQUENCE_DELETE_START,
        SEQUENCE_DELETE_MAIN,
        SEQUENCE_DELETE_WAIT,
        SEQUENCE_MESSAGE_WAIT,
        SEQUENCE_END,
    };
    BattleRecorderBattleVideoDeleteWork *p_work = p_work_adrs;

    switch (*p_sequence) {
    case SEQUENCE_INPUT: {
        u32 x;
        u32 y;

        if (GFL_HIDGetTouchPressedPoint(&x, &y)) {
            if (BattleRecorderBattleVideoDelete_GetTrgYes(p_work, x, y)) {
                BattleRecorderText_Print(p_work->text, p_work->p_param->res, 0x142);
                *p_sequence = SEQUENCE_INPUT_AGAIN;
            } else if (BattleRecorderBattleVideoDelete_GetTrgNumber(p_work, x, y)) {
                *p_sequence = SEQUENCE_END;
            }
        }
        break;
    }
    case SEQUENCE_INPUT_AGAIN: {
        u32 x;
        u32 y;

        if (GFL_HIDGetTouchPressedPoint(&x, &y)) {
            if (BattleRecorderBattleVideoDelete_GetTrgYes(p_work, x, y)) {
                *p_sequence = SEQUENCE_FADEOUT_START;
            } else if (BattleRecorderBattleVideoDelete_GetTrgNumber(p_work, x, y)) {
                *p_sequence = SEQUENCE_END;
            }
        }
        break;
    }
    case SEQUENCE_FADEOUT_START:
        BattleRecorderFade_StartFade(p_work->p_param->fade, BATTLE_RECORDER_FADE_TYPE_ALPHA_BG012,
                                     BATTLE_RECORDER_FADE_DISPLAY_SUB, BATTLE_RECORDER_FADE_DIRECTION_OUT);
        (*p_sequence)++;
        break;
    case SEQUENCE_FADEOUT_WAIT:
        if (BattleRecorderFade_IsEnd(p_work->p_param->fade)) {
            BattleRecorderPoint pos;

            BattleRecorderBattleVideoDelete_DeleteConfirm(p_work, p_work->p_param);
            BattleRecorderText_Print(p_work->text, p_work->p_param->res, 0x143);
            pos.x = 0x80;
            pos.y = 0x60;
            BattleRecorderBallEffect_Start(p_work->ballEffect[CELL_ACTOR_SURFACE_MAIN], BATTLE_RECORDER_BALL_EFFECT_ROT,
                                           &pos);
            p_work->cnt = 0;
            (*p_sequence)++;
        }
        break;
    case SEQUENCE_FADEIN_START:
        BattleRecorderFade_StartFade(p_work->p_param->fade, BATTLE_RECORDER_FADE_TYPE_ALPHA_BG012,
                                     BATTLE_RECORDER_FADE_DISPLAY_SUB, BATTLE_RECORDER_FADE_DIRECTION_IN);
        (*p_sequence)++;
        break;
    case SEQUENCE_FADEIN_WAIT:
        if (BattleRecorderFade_IsEnd(p_work->p_param->fade)) {
            (*p_sequence)++;
        }
        break;
    case SEQUENCE_DELETE_START:
        BattleRecordOv_StartDeleteVideo(p_work->p_param->gameData, p_work->heapId, p_work->p_param->mode);
        p_work->cnt++;
        (*p_sequence)++;
        break;
    case SEQUENCE_DELETE_MAIN: {
        u32 ret = BattleRecordOv_DeleteVideoMain(p_work->p_param->gameData, p_work->p_param->mode);

        p_work->cnt++;
        if (ret == SAVE_RESULT_OK || ret == SAVE_RESULT_NG) {
            p_work->p_param->isDelete = TRUE;
            *p_sequence = SEQUENCE_DELETE_WAIT;
        }
        break;
    }
    case SEQUENCE_DELETE_WAIT:
        // The balls turn for at least 96 frames
        if (p_work->cnt++ > 96) {
            BattleRecorderBallEffect_Start(p_work->ballEffect[CELL_ACTOR_SURFACE_MAIN],
                                           BATTLE_RECORDER_BALL_EFFECT_NONE, NULL);
            BattleRecorderText_Print(p_work->text, p_work->p_param->res, 0x144);
            *p_sequence = SEQUENCE_MESSAGE_WAIT;
        }
        break;
    case SEQUENCE_MESSAGE_WAIT:
        if (GFL_HIDIsTouchPressed()) {
            u32 x;
            u32 y;
            BattleRecorderPoint pos;

            GFL_HIDGetTouchPressedPoint(&x, &y);
            pos.x = x;
            pos.y = y;
            BattleRecorderBallEffect_Start(p_work->ballEffect[CELL_ACTOR_SURFACE_SUB],
                                           BATTLE_RECORDER_BALL_EFFECT_SPREAD, &pos);
            GFL_SoundSEPlay(SEQ_SE_BREC_06);
            *p_sequence = SEQUENCE_END;
        }
        break;
    case SEQUENCE_END:
        BattleRecorderSequence_SetNext(p_seqwk, BattleRecorderBattleVideoDelete_SequenceFadeOut);
        break;
    }
}

// Makes the question, which names the video's player, with its two answers
static void BattleRecorderBattleVideoDelete_CreateConfirm(BattleRecorderBattleVideoDeleteWork *p_work,
                                                          BattleRecorderBattleVideoDeleteProcParam *p_param) {
    WordSet *wordSet;
    StringBuf *src;
    StringBuf *str;
    Font *font;
    MessageData *msg;
    int i;

    if (p_work->text == NULL) {
        p_work->text = BattleRecorderText_Init(p_param->res, p_work->que, p_work->heapId);
    }
    wordSet = BattleRecorderResource_GetWordSet(p_param->res);
    src = GFL_MessageDataLoadStringBufferNew(BattleRecorderResource_GetMessageData(p_param->res), 0x141);
    str = GFL_StringBufCreate(0x80, p_work->heapId);
    GFL_WordSetSetStringBuffer(wordSet, 0, p_param->recordInfo->name[p_param->mode],
                               p_param->recordInfo->sex[p_param->mode], 1, 2);
    GFL_WordSetFormatStringBuffer(wordSet, str, src);
    BattleRecorderText_PrintBuf(p_work->text, p_param->res, str);
    GFL_StringBufFree(str);
    GFL_StringBufFree(src);

    BattleRecorderResource_LoadBG(p_param->res, BATTLE_RECORDER_RESOURCE_BG_CONFIRM, p_work->heapId);
    font = BattleRecorderResource_GetFont(p_param->res);
    msg = BattleRecorderResource_GetMessageData(p_param->res);
    for (i = 0; i < MSGWIN_MAX; i++) {
        const BattleRecorderBattleVideoDeleteMessageWindowData *data = &sBattleRecorderBattleVideoDeleteConfirmWins[i];

        p_work->messageWindow[i] =
            BattleRecorderMessageWindow_Init(4, data->x, data->y, data->w, data->h, 14, p_work->que, p_work->heapId);
        BattleRecorderMessageWindow_Print(p_work->messageWindow[i], msg, data->messageID, font,
                                          BATTLE_RECORDER_BATTLE_VIDEO_DELETE_PRINT_COLOR);
    }
}

static void BattleRecorderBattleVideoDelete_DeleteText(BattleRecorderBattleVideoDeleteWork *p_work,
                                                       BattleRecorderBattleVideoDeleteProcParam *p_param) {
    if (p_work->text != NULL) {
        BattleRecorderText_Exit(p_work->text, p_param->res);
        p_work->text = NULL;
    }
}

static void BattleRecorderBattleVideoDelete_DeleteConfirm(BattleRecorderBattleVideoDeleteWork *p_work,
                                                          BattleRecorderBattleVideoDeleteProcParam *p_param) {
    int i;

    for (i = 0; i < MSGWIN_MAX; i++) {
        if (p_work->messageWindow[i] != NULL) {
            BattleRecorderMessageWindow_Exit(p_work->messageWindow[i]);
            p_work->messageWindow[i] = NULL;
        }
    }
    GFL_BGSystemLoadScript(4);
    BattleRecorderResource_UnloadBG(p_param->res, BATTLE_RECORDER_RESOURCE_BG_CONFIRM);
}

// The answers of the question
static BOOL BattleRecorderBattleVideoDelete_GetTrgYes(BattleRecorderBattleVideoDeleteWork *p_work, u32 x, u32 y) {
    BOOL ret = ((u32)(x - 32) <= (u32)(104 - 32)) & ((u32)(y - 48) <= (u32)(64 - 48));

    if (ret) {
        BattleRecorderPoint pos;

        pos.x = x;
        pos.y = y;
        BattleRecorderBallEffect_Start(p_work->ballEffect[CELL_ACTOR_SURFACE_SUB], BATTLE_RECORDER_BALL_EFFECT_SPREAD,
                                       &pos);
        GFL_SoundSEPlay(SEQ_SE_BREC_06);
    }
    return ret;
}

static BOOL BattleRecorderBattleVideoDelete_GetTrgNumber(BattleRecorderBattleVideoDeleteWork *p_work, u32 x, u32 y) {
    BOOL ret = ((u32)(x - 144) <= (u32)(216 - 144)) & ((u32)(y - 48) <= (u32)(64 - 48));

    if (ret) {
        BattleRecorderPoint pos;

        pos.x = x;
        pos.y = y;
        BattleRecorderBallEffect_Start(p_work->ballEffect[CELL_ACTOR_SURFACE_SUB], BATTLE_RECORDER_BALL_EFFECT_SPREAD,
                                       &pos);
        GFL_SoundSEPlay(SEQ_SE_BREC_06);
    }
    return ret;
}
