// The Battle Recorder's battle video upload screen: it loads the player's own battle video, sends it to the Global
// Link and shows the number the video was given, or the error. The name is a guess: the ROM gives none, and br_core.c
// runs it as BATTLE_RECORDER_PROCID_BATTLE_VIDEO_SEND

#include "types.h"
#include "app/battle_recorder/battle_recorder_battle_video_send_proc.h"
#include "app/battle_recorder/battle_recorder_core.h"
#include "app/battle_recorder/battle_recorder_fade.h"
#include "app/battle_recorder/battle_recorder_net.h"
#include "app/battle_recorder/battle_recorder_proc_system.h"
#include "app/battle_recorder/battle_recorder_resource.h"
#include "app/battle_recorder/battle_recorder_util.h"
#include "constants/sound.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/task/task_proc_system.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "system/battle/battle_record.h"
#include "system/game/game_data.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_word_set.h"

typedef struct {
    PrintQueue *que;
    BattleRecorderSequence *seq;
    u16 heapId;
    BattleRecorderMessageWindow *text;
    // For the main and the sub screen
    BattleRecorderBallEffect *ballEffect[2];
    BattleRecorderBattleVideoSendProcParam *param;
    u32 cnt;
} BattleRecorderBattleVideoSendWork;

static BOOL BattleRecorderBattleVideoSend_ProcInit(GameProc *proc, u32 *state, void *param, void *work);
static BOOL BattleRecorderBattleVideoSend_ProcExit(GameProc *proc, u32 *state, void *param, void *work);
static BOOL BattleRecorderBattleVideoSend_ProcMain(GameProc *proc, u32 *state, void *param, void *work);
static void BattleRecorderBattleVideoSend_SequenceFadeIn(BattleRecorderSequence *sequenceWork, u32 *sequence,
                                                         void *workAddress);
static void BattleRecorderBattleVideoSend_SequenceFadeOut(BattleRecorderSequence *sequenceWork, u32 *sequence,
                                                          void *workAddress);
static void BattleRecorderBattleVideoSend_SequenceMain(BattleRecorderSequence *sequenceWork, u32 *sequence,
                                                       void *workAddress);

const GameProcFunctions BATTLE_RECORDER_BATTLE_VIDEO_SEND_PROC_FUNCTIONS = {
    BattleRecorderBattleVideoSend_ProcInit,
    BattleRecorderBattleVideoSend_ProcMain,
    BattleRecorderBattleVideoSend_ProcExit,
};

static BOOL BattleRecorderBattleVideoSend_ProcInit(GameProc *proc, u32 *state, void *param, void *data) {
    BattleRecorderBattleVideoSendProcParam *p_param = param;
    BattleRecorderBattleVideoSendWork *work;
    int i;

    work = GFL_ProcInitSubsystem(proc, sizeof(BattleRecorderBattleVideoSendWork),
                                 BattleRecorderProcSystem_GetHeapID(p_param->procSystem));
    MI_CpuFill8(work, 0, sizeof(BattleRecorderBattleVideoSendWork));
    work->param = p_param;
    work->heapId = BattleRecorderProcSystem_GetHeapID(p_param->procSystem);

    work->seq = BattleRecorderSequence_Init(work, BattleRecorderBattleVideoSend_SequenceFadeIn, work->heapId);
    work->que = PrintQueue_CreateDefault(work->heapId);
    work->text = BattleRecorderText_Init(p_param->res, work->que, work->heapId);
    BattleRecorderText_Print(work->text, p_param->res, 0x6f);
    for (i = 0; i < 2; i++) {
        work->ballEffect[i] = BattleRecorderBallEffect_Init(p_param->unit, p_param->res, i, work->heapId);
    }
    {
        BattleRecorderPoint pos = { 0x80, 0x60 };

        BattleRecorderBallEffect_Start(work->ballEffect[CELL_ACTOR_SURFACE_MAIN], BATTLE_RECORDER_BALL_EFFECT_ROT,
                                       &pos);
    }
    return TRUE;
}

static BOOL BattleRecorderBattleVideoSend_ProcExit(GameProc *proc, u32 *state, void *param, void *data) {
    BattleRecorderBattleVideoSendProcParam *p_param = param;
    BattleRecorderBattleVideoSendWork *work = data;
    int i;

    for (i = 0; i < 2; i++) {
        BattleRecorderBallEffect_Exit(work->ballEffect[i]);
    }
    BattleRecorderText_Exit(work->text, p_param->res);
    PrintQueue_Free(work->que);
    BattleRecorderSequence_Exit(work->seq);
    GFL_ProcReleaseSubsystem(proc);
    return TRUE;
}

static BOOL BattleRecorderBattleVideoSend_ProcMain(GameProc *proc, u32 *state, void *param, void *data) {
    BattleRecorderBattleVideoSendWork *work = data;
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
    BattleRecorderText_Main(work->text);
    return FALSE;
}

static void BattleRecorderBattleVideoSend_SequenceFadeIn(BattleRecorderSequence *sequenceWork, u32 *sequence,
                                                         void *workAddress) {
    enum {
        SEQUENCE_FADEIN_START,
        SEQUENCE_FADEIN_WAIT,
        SEQUENCE_NEXT,
    };
    BattleRecorderBattleVideoSendWork *work = workAddress;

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
        BattleRecorderSequence_SetNext(sequenceWork, BattleRecorderBattleVideoSend_SequenceMain);
        break;
    }
}

static void BattleRecorderBattleVideoSend_SequenceFadeOut(BattleRecorderSequence *sequenceWork, u32 *sequence,
                                                          void *workAddress) {
    enum {
        SEQUENCE_FADEOUT_START,
        SEQUENCE_FADEOUT_WAIT,
        SEQUENCE_END,
    };
    BattleRecorderBattleVideoSendWork *work = workAddress;

    switch (*sequence) {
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
        BattleRecorderProcSystem_Pop(work->param->procSystem);
        BattleRecorderSequence_End(sequenceWork);
        break;
    }
}

// Loads the player's video, uploads it and shows the result until the screen is touched
static void BattleRecorderBattleVideoSend_SequenceMain(BattleRecorderSequence *sequenceWork, u32 *sequence,
                                                       void *workAddress) {
    enum {
        SEQUENCE_LOAD,
        SEQUENCE_UPLOAD_START,
        SEQUENCE_UPLOAD_WAIT,
        SEQUENCE_END,
        SEQUENCE_MESSAGE_WAIT,
    };
    BattleRecorderBattleVideoSendWork *work = workAddress;

    switch (*sequence) {
    case SEQUENCE_LOAD: {
        u32 result;

        BattleRecord_LoadToCurrent(GameData_GetSaveControl(work->param->gameData), HEAPID_BATTLE_RECORDER_SYSTEM,
                                   &result, 0);
        if (result == BATTLE_RECORD_LOAD_RESULT_VALID) {
            *sequence = SEQUENCE_UPLOAD_START;
        } else {
            BattleRecorderSequence_SetNext(sequenceWork, BattleRecorderBattleVideoSend_SequenceFadeOut);
        }
        break;
    }
    case SEQUENCE_UPLOAD_START:
        work->cnt = 0;
        BattleRecorderNet_StartRequest(work->param->net, BATTLE_RECORDER_NET_REQUEST_UPLOAD_VIDEO, NULL);
        *sequence = SEQUENCE_UPLOAD_WAIT;
        break;
    case SEQUENCE_UPLOAD_WAIT:
        // The balls turn for at least 96 frames
        work->cnt++;
        if (BattleRecorderNet_IsRequestEnd(work->param->net)) {
            u64 number = 0;

            if (work->cnt >= 96) {
                u32 messageID;
                u32 ret = BattleRecorderNet_GetResultMessage(work->param->net, &messageID);

                if (ret == BATTLE_RECORDER_NET_RESULT_NONE) {
                    if (BattleRecorderNet_GetUploadVideoNumber(work->param->net, &number)) {
                        MessageData *msg = BattleRecorderResource_GetMessageData(work->param->res);
                        WordSet *wordSet = BattleRecorderResource_GetWordSet(work->param->res);
                        StringBuf *src = GFL_MessageDataLoadStringBufferNew(msg, 0x14e);
                        StringBuf *str = GFL_StringBufCreate(0x80, HEAPID_TAIL(HEAPID_BATTLE_RECORDER_SYSTEM));
                        // The video's number, in blocks of five digits
                        u64 high = number / 100000;

                        WordSetNumber(wordSet, 2, number % 100000, 5, 2, TRUE);
                        WordSetNumber(wordSet, 1, high % 100000, 5, 2, TRUE);
                        WordSetNumber(wordSet, 0, high / 100000, 2, 2, TRUE);
                        GFL_WordSetFormatStringBuffer(wordSet, str, src);
                        BattleRecorderText_PrintBuf(work->text, work->param->res, str);
                        GFL_StringBufFree(str);
                        GFL_StringBufFree(src);
                    }
                } else if (ret == BATTLE_RECORDER_NET_RESULT_FATAL_ERROR) {
                    BattleRecorderProcSystem_Abort(work->param->procSystem);
                    BattleRecorderSequence_End(sequenceWork);
                    return;
                } else {
                    BattleRecorderText_Print(work->text, work->param->res, messageID);
                }
                BattleRecorderBallEffect_Start(work->ballEffect[CELL_ACTOR_SURFACE_MAIN],
                                               BATTLE_RECORDER_BALL_EFFECT_NONE, NULL);
                *sequence = SEQUENCE_MESSAGE_WAIT;
            }
        }
        break;
    case SEQUENCE_END:
        BattleRecorderSequence_SetNext(sequenceWork, BattleRecorderBattleVideoSend_SequenceFadeOut);
        break;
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
            *sequence = SEQUENCE_END;
        }
        break;
    }
}
