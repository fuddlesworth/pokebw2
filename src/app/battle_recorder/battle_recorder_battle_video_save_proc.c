// The Battle Recorder's battle video saving screen: it downloads the battle video of the Global Link that the record
// screen showed, lets the player choose one of the three slots for downloaded videos, asks before it overwrites one,
// saves the video and tells the Global Link that it was saved. The name is a guess: the ROM gives none, and br_core.c
// runs it as BATTLE_RECORDER_PROCID_BATTLE_VIDEO_SAVE

#include "types.h"
#include "app/battle_recorder/battle_recorder_battle_video_save_proc.h"
#include "app/battle_recorder/battle_recorder_button.h"
#include "app/battle_recorder/battle_recorder_core.h"
#include "app/battle_recorder/battle_recorder_fade.h"
#include "app/battle_recorder/battle_recorder_net.h"
#include "app/battle_recorder/battle_recorder_overlay.h"
#include "app/battle_recorder/battle_recorder_proc_system.h"
#include "app/battle_recorder/battle_recorder_resource.h"
#include "app/battle_recorder/battle_recorder_util.h"
#include "constants/sound.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/save/save_backup_system.h"
#include "gfl/task/task_proc_system.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "system/battle/battle_record.h"
#include "system/game/game_data.h"
#include "system/net/net_gds_profile.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_bmp_oam.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_word_set.h"

// The buttons of the slot page: the three slots for downloaded videos, then the one to go back
enum {
    BUTTON_SLOT1,
    BUTTON_SLOT2,
    BUTTON_SLOT3,
    BUTTON_RETURN,
    BUTTON_MAX,
};

// The answers of the question before a slot is overwritten
enum {
    MESSAGE_WINDOW_YES,
    MESSAGE_WINDOW_NUMBER,
    MESSAGE_WINDOW_COUNT,
};

#define BATTLE_RECORDER_BATTLE_VIDEO_SAVE_PRINT_COLOR 0x3da0

typedef struct BattleRecorderBattleVideoSaveWork BattleRecorderBattleVideoSaveWork;

// What makes and removes a page. Each is called once and then cleared
typedef struct {
    void (*create)(BattleRecorderBattleVideoSaveWork *work, BattleRecorderBattleVideoSaveProcParam *param);
    void (*delete)(BattleRecorderBattleVideoSaveWork *work, BattleRecorderBattleVideoSaveProcParam *param);
} BattleRecorderBattleVideoSavePage;

struct BattleRecorderBattleVideoSaveWork {
    BmpOamSystem *bmpoam;
    PrintQueue *que;
    BattleRecorderMessageWindow *text;
    BattleRecorderSequence *seq;
    // The slot button chosen. Its slot is one more, since the first slot is for the player's own video
    u32 select;
    BattleRecorderButton *button[BUTTON_MAX];
    u32 padding24;
    BattleRecorderMessageWindow *messageWindow[MESSAGE_WINDOW_COUNT];
    // For the main and the sub screen
    BattleRecorderBallEffect *ballEffect[2];
    u16 heapId;
    BattleRecorderBattleVideoSaveProcParam *param;
    u16 saveSequence;
    u16 saveSequence2;
    u32 cnt;
    u32 netCount;
    BattleRecorderBattleVideoSavePage page;
};

// Where a window is, in tiles, and its message
typedef struct {
    u8 x;
    u8 y;
    u8 w;
    u8 h;
    u32 messageID;
} BattleRecorderBattleVideoSaveMessageWindowData;

static BOOL BattleRecorderBattleVideoSave_ProcInit(GameProc *proc, u32 *state, void *param, void *work);
static BOOL BattleRecorderBattleVideoSave_ProcExit(GameProc *proc, u32 *state, void *param, void *work);
static BOOL BattleRecorderBattleVideoSave_ProcMain(GameProc *proc, u32 *state, void *param, void *work);
static void BattleRecorderBattleVideoSave_SequenceDownload(BattleRecorderSequence *sequenceWork, u32 *sequence,
                                                           void *workAddress);
static void BattleRecorderBattleVideoSave_SequenceSelect(BattleRecorderSequence *sequenceWork, u32 *sequence,
                                                         void *workAddress);
static void BattleRecorderBattleVideoSave_SequenceConfirm(BattleRecorderSequence *sequenceWork, u32 *sequence,
                                                          void *workAddress);
static void BattleRecorderBattleVideoSave_SequenceSave(BattleRecorderSequence *sequenceWork, u32 *sequence,
                                                       void *workAddress);
static void BattleRecorderBattleVideoSave_CreatePage(BattleRecorderBattleVideoSavePage *page,
                                                     BattleRecorderBattleVideoSaveWork *work,
                                                     BattleRecorderBattleVideoSaveProcParam *param);
static void BattleRecorderBattleVideoSave_DeletePage(BattleRecorderBattleVideoSavePage *page,
                                                     BattleRecorderBattleVideoSaveWork *work,
                                                     BattleRecorderBattleVideoSaveProcParam *param);
static BattleRecorderBattleVideoSavePage BattleRecorderBattleVideoSave_GetConfirmPage(void);
static void BattleRecorderBattleVideoSave_CreateConfirm(BattleRecorderBattleVideoSaveWork *work,
                                                        BattleRecorderBattleVideoSaveProcParam *param);
static void BattleRecorderBattleVideoSave_DeleteConfirm(BattleRecorderBattleVideoSaveWork *work,
                                                        BattleRecorderBattleVideoSaveProcParam *param);
static BattleRecorderBattleVideoSavePage BattleRecorderBattleVideoSave_GetDownloadPage(void);
static void BattleRecorderBattleVideoSave_CreateDownload(BattleRecorderBattleVideoSaveWork *work,
                                                         BattleRecorderBattleVideoSaveProcParam *param);
static void BattleRecorderBattleVideoSave_DeleteDownload(BattleRecorderBattleVideoSaveWork *work,
                                                         BattleRecorderBattleVideoSaveProcParam *param);
static BattleRecorderBattleVideoSavePage BattleRecorderBattleVideoSave_GetSelectPage(void);
static void BattleRecorderBattleVideoSave_CreateSelect(BattleRecorderBattleVideoSaveWork *work,
                                                       BattleRecorderBattleVideoSaveProcParam *param);
static void BattleRecorderBattleVideoSave_DeleteSelect(BattleRecorderBattleVideoSaveWork *work,
                                                       BattleRecorderBattleVideoSaveProcParam *param);
static BOOL BattleRecorderBattleVideoSave_GetTrgYes(BattleRecorderBattleVideoSaveWork *work, u32 x, u32 y);
static BOOL BattleRecorderBattleVideoSave_GetTrgNumber(BattleRecorderBattleVideoSaveWork *work, u32 x, u32 y);

const GameProcFunctions BATTLE_RECORDER_BATTLE_VIDEO_SAVE_PROC_FUNCTIONS = {
    BattleRecorderBattleVideoSave_ProcInit,
    BattleRecorderBattleVideoSave_ProcMain,
    BattleRecorderBattleVideoSave_ProcExit,
};

static BOOL BattleRecorderBattleVideoSave_ProcInit(GameProc *proc, u32 *state, void *param, void *data) {
    BattleRecorderBattleVideoSaveProcParam *p_param = param;
    BattleRecorderBattleVideoSaveWork *work;
    int i;

    work = GFL_ProcInitSubsystem(proc, sizeof(BattleRecorderBattleVideoSaveWork),
                                 BattleRecorderProcSystem_GetHeapID(p_param->procSystem));
    MI_CpuFill8(work, 0, sizeof(BattleRecorderBattleVideoSaveWork));
    work->param = p_param;
    work->heapId = BattleRecorderProcSystem_GetHeapID(p_param->procSystem);

    work->bmpoam = BmpOam_Init(work->heapId, p_param->unit);
    work->seq = BattleRecorderSequence_Init(work, BattleRecorderBattleVideoSave_SequenceDownload, work->heapId);
    work->que = PrintQueue_CreateDefault(work->heapId);
    for (i = 0; i < 2; i++) {
        work->ballEffect[i] = BattleRecorderBallEffect_Init(p_param->unit, p_param->res, i, work->heapId);
    }
    return TRUE;
}

static BOOL BattleRecorderBattleVideoSave_ProcExit(GameProc *proc, u32 *state, void *param, void *data) {
    BattleRecorderBattleVideoSaveWork *work = data;
    int i;

    BattleRecorderBattleVideoSave_DeletePage(&work->page, work, work->param);
    for (i = 0; i < 2; i++) {
        BattleRecorderBallEffect_Exit(work->ballEffect[i]);
    }
    if (work->text != NULL) {
        BattleRecorderText_Exit(work->text, work->param->res);
        work->text = NULL;
    }
    PrintQueue_Free(work->que);
    BattleRecorderSequence_Exit(work->seq);
    BmpOam_Exit(work->bmpoam);
    BattleRecorderProcSystem_Pop(work->param->procSystem);
    GFL_ProcReleaseSubsystem(proc);
    return TRUE;
}

static BOOL BattleRecorderBattleVideoSave_ProcMain(GameProc *proc, u32 *state, void *param, void *data) {
    BattleRecorderBattleVideoSaveWork *work = data;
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
    if (work->text != NULL) {
        BattleRecorderText_Main(work->text);
    }
    for (i = 0; i < MESSAGE_WINDOW_COUNT; i++) {
        if (work->messageWindow[i] != NULL) {
            BattleRecorderMessageWindow_Main(work->messageWindow[i]);
        }
    }
    return FALSE;
}

// Downloads the whole video, and goes on to the slots unless the video is saved already
static void BattleRecorderBattleVideoSave_SequenceDownload(BattleRecorderSequence *sequenceWork, u32 *sequence,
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
        SEQUENCE_NEXT,
        SEQUENCE_MESSAGE_WAIT,
        SEQUENCE_ERROR_FADEOUT_START,
        SEQUENCE_ERROR_FADEOUT_WAIT,
        SEQUENCE_ERROR_END,
    };
    BattleRecorderBattleVideoSaveWork *work = workAddress;

    switch (*sequence) {
    case SEQUENCE_INIT:
        work->page = BattleRecorderBattleVideoSave_GetDownloadPage();
        BattleRecorderBattleVideoSave_CreatePage(&work->page, work, work->param);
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
            u32 value;
            BattleRecVideo *video;

            if (BattleRecorderNet_GetDownloadVideo(work->param->net, &video, &value)) {
                BOOL isSaved;
                u64 number;
                int i;

                BattleRecord_StoreDownloaded((GdsProfile *)video->profile, &video->header, &video->body,
                                             GameData_GetSaveControl(work->param->gameData));
                isSaved = FALSE;
                number = BattleRecord_GetHeaderValue(BattleRecord_GetHeader(), BATTLE_RECORD_HEADER_DATA_NUMBER, 0);
                for (i = BATTLE_RECORDER_RECORD_MODE_OTHER1; i <= BATTLE_RECORDER_RECORD_MODE_OTHER3; i++) {
                    if (work->param->recordInfo->videoNumber[i] == number) {
                        isSaved = TRUE;
                        break;
                    }
                }
                if (isSaved == TRUE) {
                    BattleRecorderText_Print(work->text, work->param->res, 0x13c);
                    *sequence = SEQUENCE_MESSAGE_WAIT;
                } else {
                    *sequence = SEQUENCE_FADEOUT_START;
                }
            } else {
                BattleRecorderText_Print(work->text, work->param->res, 0x153);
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
        BattleRecorderBattleVideoSave_DeletePage(&work->page, work, work->param);
        BattleRecorderSequence_SetNext(sequenceWork, BattleRecorderBattleVideoSave_SequenceSelect);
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
        BattleRecorderBattleVideoSave_DeletePage(&work->page, work, work->param);
        BattleRecorderSequence_End(sequenceWork);
        break;
    }
}

// The player chooses a slot, or goes back
static void BattleRecorderBattleVideoSave_SequenceSelect(BattleRecorderSequence *sequenceWork, u32 *sequence,
                                                         void *workAddress) {
    enum {
        SEQUENCE_INIT,
        SEQUENCE_FADEIN_START,
        SEQUENCE_FADEIN_WAIT,
        SEQUENCE_INPUT,
        SEQUENCE_SAVE_FADEOUT_START,
        SEQUENCE_SAVE_FADEOUT_WAIT,
        SEQUENCE_SAVE_NEXT,
        SEQUENCE_CONFIRM_FADEOUT_START,
        SEQUENCE_CONFIRM_FADEOUT_WAIT,
        SEQUENCE_CONFIRM_NEXT,
        SEQUENCE_RETURN_FADEOUT_START,
        SEQUENCE_RETURN_FADEOUT_WAIT,
        SEQUENCE_RETURN_END,
    };
    BattleRecorderBattleVideoSaveWork *work = workAddress;

    switch (*sequence) {
    case SEQUENCE_INIT:
        work->page = BattleRecorderBattleVideoSave_GetSelectPage();
        BattleRecorderBattleVideoSave_CreatePage(&work->page, work, work->param);
        *sequence = SEQUENCE_FADEIN_START;
        break;
    case SEQUENCE_FADEIN_START:
        BattleRecorderFade_StartFade(work->param->fade, BATTLE_RECORDER_FADE_TYPE_ALPHA_BG012,
                                     BATTLE_RECORDER_FADE_DISPLAY_BOTH, BATTLE_RECORDER_FADE_DIRECTION_IN);
        *sequence = SEQUENCE_FADEIN_WAIT;
        break;
    case SEQUENCE_FADEIN_WAIT:
        if (BattleRecorderFade_IsEnd(work->param->fade)) {
            *sequence = SEQUENCE_INPUT;
        }
        break;
    case SEQUENCE_INPUT: {
        u32 x;
        u32 y;

        if (GFL_HIDGetTouchPressedPoint(&x, &y)) {
            int i;

            for (i = BUTTON_SLOT1; i <= BUTTON_SLOT3; i++) {
                if (BattleRecorderButton_GetTrg(work->button[i], x, y)) {
                    BattleRecorderPoint pos;

                    pos.x = x;
                    pos.y = y;
                    BattleRecorderBallEffect_Start(work->ballEffect[CELL_ACTOR_SURFACE_SUB],
                                                   BATTLE_RECORDER_BALL_EFFECT_SPREAD, &pos);
                    work->select = i;
                    // A slot that holds a video is asked about first
                    if (work->param->recordInfo->isValid[work->select + 1]) {
                        *sequence = SEQUENCE_CONFIRM_FADEOUT_START;
                    } else {
                        *sequence = SEQUENCE_SAVE_FADEOUT_START;
                    }
                }
            }
            if (BattleRecorderButton_GetTrg(work->button[BUTTON_RETURN], x, y)) {
                BattleRecorderPoint pos;

                pos.x = x;
                pos.y = y;
                BattleRecorderBallEffect_Start(work->ballEffect[CELL_ACTOR_SURFACE_SUB],
                                               BATTLE_RECORDER_BALL_EFFECT_SPREAD, &pos);
                *sequence = SEQUENCE_RETURN_FADEOUT_START;
            }
        }
        break;
    }
    case SEQUENCE_SAVE_FADEOUT_START:
        BattleRecorderFade_StartFade(work->param->fade, BATTLE_RECORDER_FADE_TYPE_ALPHA_BG012,
                                     BATTLE_RECORDER_FADE_DISPLAY_BOTH, BATTLE_RECORDER_FADE_DIRECTION_OUT);
        *sequence = SEQUENCE_SAVE_FADEOUT_WAIT;
        break;
    case SEQUENCE_SAVE_FADEOUT_WAIT:
        if (BattleRecorderFade_IsEnd(work->param->fade)) {
            *sequence = SEQUENCE_SAVE_NEXT;
        }
        break;
    case SEQUENCE_SAVE_NEXT:
        BattleRecorderBattleVideoSave_DeletePage(&work->page, work, work->param);
        BattleRecorderSequence_SetNext(work->seq, BattleRecorderBattleVideoSave_SequenceSave);
        break;
    case SEQUENCE_CONFIRM_FADEOUT_START:
        BattleRecorderFade_StartFade(work->param->fade, BATTLE_RECORDER_FADE_TYPE_ALPHA_BG012,
                                     BATTLE_RECORDER_FADE_DISPLAY_BOTH, BATTLE_RECORDER_FADE_DIRECTION_OUT);
        (*sequence)++;
        break;
    case SEQUENCE_CONFIRM_FADEOUT_WAIT:
        if (BattleRecorderFade_IsEnd(work->param->fade)) {
            (*sequence)++;
        }
        break;
    case SEQUENCE_CONFIRM_NEXT:
        BattleRecorderBattleVideoSave_DeletePage(&work->page, work, work->param);
        BattleRecorderSequence_SetNext(work->seq, BattleRecorderBattleVideoSave_SequenceConfirm);
        break;
    case SEQUENCE_RETURN_FADEOUT_START:
        BattleRecorderFade_StartFade(work->param->fade, BATTLE_RECORDER_FADE_TYPE_ALPHA_BG012,
                                     BATTLE_RECORDER_FADE_DISPLAY_BOTH, BATTLE_RECORDER_FADE_DIRECTION_OUT);
        *sequence = SEQUENCE_RETURN_FADEOUT_WAIT;
        break;
    case SEQUENCE_RETURN_FADEOUT_WAIT:
        if (BattleRecorderFade_IsEnd(work->param->fade)) {
            *sequence = SEQUENCE_RETURN_END;
        }
        break;
    case SEQUENCE_RETURN_END:
        BattleRecorderBattleVideoSave_DeletePage(&work->page, work, work->param);
        BattleRecorderSequence_End(sequenceWork);
        break;
    }
}

// Asks whether to overwrite the video of the chosen slot
static void BattleRecorderBattleVideoSave_SequenceConfirm(BattleRecorderSequence *sequenceWork, u32 *sequence,
                                                          void *workAddress) {
    enum {
        SEQUENCE_INIT,
        SEQUENCE_FADEIN_START,
        SEQUENCE_FADEIN_WAIT,
        SEQUENCE_INPUT,
        SEQUENCE_YES_FADEOUT_START,
        SEQUENCE_YES_FADEOUT_WAIT,
        SEQUENCE_YES_NEXT,
        SEQUENCE_NO_FADEOUT_START,
        SEQUENCE_NO_FADEOUT_WAIT,
        SEQUENCE_NO_NEXT,
    };
    BattleRecorderBattleVideoSaveWork *work = workAddress;

    switch (*sequence) {
    case SEQUENCE_INIT:
        work->page = BattleRecorderBattleVideoSave_GetConfirmPage();
        BattleRecorderBattleVideoSave_CreatePage(&work->page, work, work->param);
        (*sequence)++;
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
    case SEQUENCE_INPUT: {
        u32 x;
        u32 y;

        if (GFL_HIDGetTouchPressedPoint(&x, &y)) {
            if (BattleRecorderBattleVideoSave_GetTrgYes(work, x, y)) {
                *sequence = SEQUENCE_YES_FADEOUT_START;
            }
            if (BattleRecorderBattleVideoSave_GetTrgNumber(work, x, y)) {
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
    case SEQUENCE_YES_NEXT:
        BattleRecorderBattleVideoSave_DeletePage(&work->page, work, work->param);
        BattleRecorderSequence_SetNext(sequenceWork, BattleRecorderBattleVideoSave_SequenceSave);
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
    case SEQUENCE_NO_NEXT:
        BattleRecorderBattleVideoSave_DeletePage(&work->page, work, work->param);
        BattleRecorderSequence_SetNext(sequenceWork, BattleRecorderBattleVideoSave_SequenceSelect);
        break;
    }
}

// Saves the video to the chosen slot, tells the Global Link and shows the result until the screen is touched
static void BattleRecorderBattleVideoSave_SequenceSave(BattleRecorderSequence *sequenceWork, u32 *sequence,
                                                       void *workAddress) {
    enum {
        SEQUENCE_FADEIN_START,
        SEQUENCE_FADEIN_WAIT,
        SEQUENCE_SAVE_INIT,
        SEQUENCE_SAVE_MAIN,
        SEQUENCE_NOTIFY_START,
        SEQUENCE_NOTIFY_WAIT,
        SEQUENCE_MESSAGE_WAIT,
        SEQUENCE_FADEOUT_START,
        SEQUENCE_FADEOUT_WAIT,
        SEQUENCE_END,
    };
    BattleRecorderBattleVideoSaveWork *work = workAddress;

    switch (*sequence) {
    case SEQUENCE_FADEIN_START: {
        BattleRecorderPoint pos;

        if (work->text == NULL) {
            work->text = BattleRecorderText_Init(work->param->res, work->que, work->heapId);
        }
        BattleRecorderText_Print(work->text, work->param->res, 0x13d);
        pos.x = 0x80;
        pos.y = 0x60;
        BattleRecorderBallEffect_Start(work->ballEffect[CELL_ACTOR_SURFACE_MAIN], BATTLE_RECORDER_BALL_EFFECT_ROT,
                                       &pos);
        BattleRecorderFade_StartFade(work->param->fade, BATTLE_RECORDER_FADE_TYPE_ALPHA_BG012,
                                     BATTLE_RECORDER_FADE_DISPLAY_BOTH, BATTLE_RECORDER_FADE_DIRECTION_IN);
        (*sequence)++;
        break;
    }
    case SEQUENCE_FADEIN_WAIT:
        if (BattleRecorderFade_IsEnd(work->param->fade)) {
            (*sequence)++;
        }
        break;
    case SEQUENCE_SAVE_INIT:
        work->cnt = 0;
        work->saveSequence = 0;
        work->saveSequence2 = 0;
        (*sequence)++;
        break;
    case SEQUENCE_SAVE_MAIN: {
        u32 ret = BattleRecordOv_SaveVideo(work->param->gameData, work->select + 1, (u8)work->param->isSecure,
                                           &work->saveSequence, &work->saveSequence2, work->heapId);

        if (ret == SAVE_RESULT_OK || ret == SAVE_RESULT_NG) {
            work->param->isSave = TRUE;
            work->param->saveSlot = work->select + 1;
            (*sequence)++;
        }
        work->cnt++;
        break;
    }
    case SEQUENCE_NOTIFY_START: {
        BattleRecorderNetRequestParam req;

        MI_CpuFill8(&req, 0, sizeof(BattleRecorderNetRequestParam));
        req.dataNumber = BattleRecord_GetHeaderValue(BattleRecord_GetHeader(), BATTLE_RECORD_HEADER_DATA_NUMBER, 0);
        BattleRecorderNet_StartRequest(work->param->net, BATTLE_RECORDER_NET_REQUEST_FAVORITE_VIDEO, &req);
        BattleRecorderText_Print(work->text, work->param->res, 0x13f);
        work->netCount = 0;
        work->cnt++;
        (*sequence)++;
        break;
    }
    case SEQUENCE_NOTIFY_WAIT:
        // The balls turn for at least 96 frames, and the second message shows for at least 60
        work->cnt++;
        work->netCount++;
        if (BattleRecorderNet_IsRequestEnd(work->param->net) && work->cnt > 96 && work->netCount > 60) {
            BattleRecorderBallEffect_Start(work->ballEffect[CELL_ACTOR_SURFACE_MAIN], BATTLE_RECORDER_BALL_EFFECT_NONE,
                                           NULL);
            BattleRecorderText_Print(work->text, work->param->res, 0x140);
            (*sequence)++;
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
            BattleRecorderBallEffect_Start(work->ballEffect[CELL_ACTOR_SURFACE_SUB], BATTLE_RECORDER_BALL_EFFECT_SPREAD,
                                           &pos);
            GFL_SoundSEPlay(SEQ_SE_BREC_06);
            (*sequence)++;
        }
        break;
    case SEQUENCE_FADEOUT_START:
        BattleRecorderFade_StartFade(work->param->fade, BATTLE_RECORDER_FADE_TYPE_ALPHA_BG012,
                                     BATTLE_RECORDER_FADE_DISPLAY_BOTH, BATTLE_RECORDER_FADE_DIRECTION_OUT);
        (*sequence)++;
        break;
    case SEQUENCE_FADEOUT_WAIT:
        if (BattleRecorderFade_IsEnd(work->param->fade)) {
            (*sequence)++;
        }
        break;
    case SEQUENCE_END:
        if (work->text != NULL) {
            BattleRecorderText_Exit(work->text, work->param->res);
            work->text = NULL;
        }
        BattleRecorderSequence_End(sequenceWork);
        break;
    }
}

static void BattleRecorderBattleVideoSave_CreatePage(BattleRecorderBattleVideoSavePage *page,
                                                     BattleRecorderBattleVideoSaveWork *work,
                                                     BattleRecorderBattleVideoSaveProcParam *param) {
    if (page->create != NULL) {
        page->create(work, param);
        page->create = NULL;
    }
}

static void BattleRecorderBattleVideoSave_DeletePage(BattleRecorderBattleVideoSavePage *page,
                                                     BattleRecorderBattleVideoSaveWork *work,
                                                     BattleRecorderBattleVideoSaveProcParam *param) {
    if (page->delete != NULL) {
        page->delete(work, param);
        page->delete = NULL;
    }
}

// The question before a slot is overwritten, which names the player of the video there, with its two answers
static const BattleRecorderBattleVideoSavePage sBattleRecorderBattleVideoSaveConfirmPage = {
    BattleRecorderBattleVideoSave_CreateConfirm, BattleRecorderBattleVideoSave_DeleteConfirm
};

static BattleRecorderBattleVideoSavePage BattleRecorderBattleVideoSave_GetConfirmPage(void) {
    return sBattleRecorderBattleVideoSaveConfirmPage;
}

static const BattleRecorderBattleVideoSaveMessageWindowData
    sBattleRecorderBattleVideoSaveConfirmWins[MESSAGE_WINDOW_COUNT] = {
        [MESSAGE_WINDOW_YES] = { 4, 6, 9, 2, 0x9f },
        [MESSAGE_WINDOW_NUMBER] = { 18, 6, 9, 2, 0xa0 },
    };

static void BattleRecorderBattleVideoSave_CreateConfirm(BattleRecorderBattleVideoSaveWork *work,
                                                        BattleRecorderBattleVideoSaveProcParam *param) {
    WordSet *wordSet;
    StringBuf *src;
    StringBuf *str;
    Font *font;
    MessageData *msg;
    int i;

    if (work->text == NULL) {
        work->text = BattleRecorderText_Init(param->res, work->que, work->heapId);
    }
    wordSet = BattleRecorderResource_GetWordSet(param->res);
    src = GFL_MessageDataLoadStringBufferNew(BattleRecorderResource_GetMessageData(param->res), 0x141);
    str = GFL_StringBufCreate(0x80, work->heapId);
    GFL_WordSetSetStringBuffer(wordSet, 0, param->recordInfo->name[work->select + 1],
                               param->recordInfo->sex[work->select + 1], 1, 2);
    GFL_WordSetFormatStringBuffer(wordSet, str, src);
    BattleRecorderText_PrintBuf(work->text, param->res, str);
    GFL_StringBufFree(str);
    GFL_StringBufFree(src);

    BattleRecorderResource_LoadBG(param->res, BATTLE_RECORDER_RESOURCE_BG_CONFIRM, work->heapId);
    font = BattleRecorderResource_GetFont(param->res);
    msg = BattleRecorderResource_GetMessageData(param->res);
    for (i = 0; i < MESSAGE_WINDOW_COUNT; i++) {
        const BattleRecorderBattleVideoSaveMessageWindowData *data = &sBattleRecorderBattleVideoSaveConfirmWins[i];

        work->messageWindow[i] =
            BattleRecorderMessageWindow_Init(4, data->x, data->y, data->w, data->h, 14, work->que, work->heapId);
        BattleRecorderMessageWindow_Print(work->messageWindow[i], msg, data->messageID, font,
                                          BATTLE_RECORDER_BATTLE_VIDEO_SAVE_PRINT_COLOR);
    }
}

static void BattleRecorderBattleVideoSave_DeleteConfirm(BattleRecorderBattleVideoSaveWork *work,
                                                        BattleRecorderBattleVideoSaveProcParam *param) {
    int i;

    for (i = 0; i < MESSAGE_WINDOW_COUNT; i++) {
        if (work->messageWindow[i] != NULL) {
            BattleRecorderMessageWindow_Exit(work->messageWindow[i]);
            work->messageWindow[i] = NULL;
        }
    }
    GFL_BGSystemLoadScript(4);
    BattleRecorderResource_UnloadBG(param->res, BATTLE_RECORDER_RESOURCE_BG_CONFIRM);
    if (work->text != NULL) {
        BattleRecorderText_Exit(work->text, param->res);
        work->text = NULL;
    }
}

// The text box with the balls turning, while the video downloads
static const BattleRecorderBattleVideoSavePage sBattleRecorderBattleVideoSaveDownloadPage = {
    BattleRecorderBattleVideoSave_CreateDownload, BattleRecorderBattleVideoSave_DeleteDownload
};

static BattleRecorderBattleVideoSavePage BattleRecorderBattleVideoSave_GetDownloadPage(void) {
    return sBattleRecorderBattleVideoSaveDownloadPage;
}

static void BattleRecorderBattleVideoSave_CreateDownload(BattleRecorderBattleVideoSaveWork *work,
                                                         BattleRecorderBattleVideoSaveProcParam *param) {
    BattleRecorderPoint pos;

    if (work->text == NULL) {
        work->text = BattleRecorderText_Init(work->param->res, work->que, work->heapId);
    }
    BattleRecorderText_Print(work->text, work->param->res, 0x14b);
    pos.x = 0x80;
    pos.y = 0x60;
    BattleRecorderBallEffect_Start(work->ballEffect[CELL_ACTOR_SURFACE_MAIN], BATTLE_RECORDER_BALL_EFFECT_ROT, &pos);
}

static void BattleRecorderBattleVideoSave_DeleteDownload(BattleRecorderBattleVideoSaveWork *work,
                                                         BattleRecorderBattleVideoSaveProcParam *param) {
    BattleRecorderBallEffect_Start(work->ballEffect[CELL_ACTOR_SURFACE_MAIN], BATTLE_RECORDER_BALL_EFFECT_NONE, NULL);
    if (work->text != NULL) {
        BattleRecorderText_Exit(work->text, work->param->res);
        work->text = NULL;
    }
}

// The buttons of the three slots, which name the players of the videos they hold, and the one to go back
static const BattleRecorderBattleVideoSavePage sBattleRecorderBattleVideoSaveSelectPage = {
    BattleRecorderBattleVideoSave_CreateSelect, BattleRecorderBattleVideoSave_DeleteSelect
};

static BattleRecorderBattleVideoSavePage BattleRecorderBattleVideoSave_GetSelectPage(void) {
    return sBattleRecorderBattleVideoSaveSelectPage;
}

static void BattleRecorderBattleVideoSave_CreateSelect(BattleRecorderBattleVideoSaveWork *work,
                                                       BattleRecorderBattleVideoSaveProcParam *param) {
    Font *font;
    MessageData *msg;
    WordSet *wordSet;
    StringBuf *str;
    StringBuf *src;
    CellActorSetup setup;
    BattleRecorderResourceObjData obj;
    GdsProfile *profile;
    StringBuf *name;
    int i;

    font = BattleRecorderResource_GetFont(param->res);
    msg = BattleRecorderResource_GetMessageData(param->res);
    wordSet = BattleRecorderResource_GetWordSet(param->res);
    str = GFL_StringBufCreate(0x80, work->heapId);
    src = GFL_StringBufCreate(0x80, work->heapId);

    MI_CpuFill8(&setup, 0, sizeof(CellActorSetup));
    setup.x = 48;
    setup.y = 40;
    setup.sequence = 11;
    setup.priority = 1;
    BattleRecorderResource_LoadOBJ(param->res, BATTLE_RECORDER_RESOURCE_OBJ_BROWSE_BUTTON_S, work->heapId);
    BattleRecorderResource_GetObjData(param->res, BATTLE_RECORDER_RESOURCE_OBJ_BROWSE_BUTTON_S, &obj);
    for (i = BUTTON_SLOT1; i < BUTTON_RETURN; i++) {
        // The slot of the button
        int slot = BATTLE_RECORDER_RECORD_MODE_OTHER1 + i;

        if (param->recordInfo->isValid[slot]) {
            GFL_MessageDataLoadStringBuffer(msg, 0x1a, src);
            GFL_WordSetSetStringBuffer(wordSet, 0, param->recordInfo->name[slot], param->recordInfo->sex[slot], 1, 2);
            GFL_WordSetFormatStringBuffer(wordSet, str, src);
        } else {
            GFL_MessageDataLoadStringBuffer(msg, 9, str);
        }
        work->button[i] = BattleRecorderButton_Init(&setup, str, 160, CELL_ACTOR_SURFACE_SUB, param->unit, work->bmpoam,
                                                    font, &obj, work->heapId);
        setup.y += 40;
    }
    setup.sequence = 1;
    work->button[BUTTON_RETURN] = BattleRecorderButton_InitEx(&setup, 4, 160, CELL_ACTOR_SURFACE_SUB, param->unit,
                                                              work->bmpoam, font, msg, &obj, work->heapId);

    // The text asks where to save the video of its player
    profile = getVSPlayerAllocation();
    name = GdsProfile_CreateNameStringBuf(profile, HEAPID_TAIL(work->heapId));
    if (work->text == NULL) {
        work->text = BattleRecorderText_Init(param->res, work->que, work->heapId);
    }
    GFL_MessageDataLoadStringBuffer(msg, 0x5c, src);
    GFL_WordSetSetStringBuffer(wordSet, 0, name, GdsProfile_GetSex(profile), 1, 2);
    GFL_WordSetFormatStringBuffer(wordSet, str, src);
    BattleRecorderText_PrintBuf(work->text, param->res, str);
    GFL_StringBufFree(name);
    GFL_StringBufFree(src);
    GFL_StringBufFree(str);
}

static void BattleRecorderBattleVideoSave_DeleteSelect(BattleRecorderBattleVideoSaveWork *work,
                                                       BattleRecorderBattleVideoSaveProcParam *param) {
    int i;

    if (work->text != NULL) {
        BattleRecorderText_Exit(work->text, param->res);
        work->text = NULL;
    }
    for (i = 0; i < BUTTON_MAX; i++) {
        if (work->button[i] != NULL) {
            BattleRecorderButton_Exit(work->button[i]);
            work->button[i] = NULL;
        }
    }
    BattleRecorderResource_UnloadOBJ(param->res, BATTLE_RECORDER_RESOURCE_OBJ_BROWSE_BUTTON_S);
}

// The answers of the question
static BOOL BattleRecorderBattleVideoSave_GetTrgYes(BattleRecorderBattleVideoSaveWork *work, u32 x, u32 y) {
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

static BOOL BattleRecorderBattleVideoSave_GetTrgNumber(BattleRecorderBattleVideoSaveWork *work, u32 x, u32 y) {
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
