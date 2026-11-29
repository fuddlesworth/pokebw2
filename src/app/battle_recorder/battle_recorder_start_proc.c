// The Battle Recorder's opening and closing screen: it shows the start-up message and opens the sidebars, closes them
// when the player leaves, or opens the menu at once after a battle video. The name is a guess: the ROM gives none, and
// br_core.c runs it as BATTLE_RECORDER_PROCID_START

#include "types.h"
#include "app/battle_recorder/battle_recorder_core.h"
#include "app/battle_recorder/battle_recorder_fade.h"
#include "app/battle_recorder/battle_recorder_proc_system.h"
#include "app/battle_recorder/battle_recorder_resource.h"
#include "app/battle_recorder/battle_recorder_sidebar.h"
#include "app/battle_recorder/battle_recorder_start_proc.h"
#include "app/battle_recorder/battle_recorder_util.h"
#include "constants/sound.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/input/input_touch_panel.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_print_system.h"

typedef struct {
    BattleRecorderSequence *seq;
    HeapID heapId;
    BattleRecorderMessageWindow *messageWindow;
    PrintQueue *que;
    u32 cnt;
    // For the main and the sub screen
    BattleRecorderBallEffect *ballEffect[2];
    BattleRecorderStartProcParam *param;
} BattleRecorderStartWork;

static BOOL BattleRecorderStart_ProcInit(GameProc *proc, u32 *state, void *param, void *work);
static BOOL BattleRecorderStart_ProcExit(GameProc *proc, u32 *state, void *param, void *work);
static BOOL BattleRecorderStart_ProcMain(GameProc *proc, u32 *state, void *param, void *work);
static void BattleRecorderStart_SequenceOpen(BattleRecorderSequence *p_seqwk, u32 *p_sequence, void *p_work_adrs);
static void BattleRecorderStart_SequenceClose(BattleRecorderSequence *p_seqwk, u32 *p_sequence, void *p_work_adrs);
static void BattleRecorderStart_SequenceReturn(BattleRecorderSequence *p_seqwk, u32 *p_sequence, void *p_work_adrs);
static void BattleRecorderStart_SequenceEnd(BattleRecorderSequence *p_seqwk, u32 *p_sequence, void *p_work_adrs);

const GameProcFunctions BATTLE_RECORDER_START_PROC_FUNCTIONS = {
    BattleRecorderStart_ProcInit,
    BattleRecorderStart_ProcMain,
    BattleRecorderStart_ProcExit,
};

static BOOL BattleRecorderStart_ProcInit(GameProc *proc, u32 *state, void *param, void *data) {
    BattleRecorderStartProcParam *p = param;
    BattleRecorderStartWork *work;
    BattleRecorderSequenceFunction sequenceFunction;

    work =
        GFL_ProcInitSubsystem(proc, sizeof(BattleRecorderStartWork), BattleRecorderProcSystem_GetHeapID(p->procSystem));
    MI_CpuFill8(work, 0, sizeof(BattleRecorderStartWork));
    work->param = p;
    work->heapId = BattleRecorderProcSystem_GetHeapID(p->procSystem);
    work->que = PrintQueue_CreateDefault(work->heapId);
    work->ballEffect[CELL_ACTOR_SURFACE_MAIN] =
        BattleRecorderBallEffect_Init(p->unit, p->res, CELL_ACTOR_SURFACE_MAIN, work->heapId);
    work->ballEffect[CELL_ACTOR_SURFACE_SUB] =
        BattleRecorderBallEffect_Init(p->unit, p->res, CELL_ACTOR_SURFACE_SUB, work->heapId);
    BattleRecorderBallEffect_SetAnimSequence(work->ballEffect[CELL_ACTOR_SURFACE_MAIN], 1);
    BattleRecorderBallEffect_SetAnimSequence(work->ballEffect[CELL_ACTOR_SURFACE_SUB], 1);

    if (p->mode == BATTLE_RECORDER_START_MODE_OPEN) {
        sequenceFunction = BattleRecorderStart_SequenceOpen;
    } else if (p->mode == BATTLE_RECORDER_START_MODE_CLOSE) {
        sequenceFunction = BattleRecorderStart_SequenceClose;
    } else {
        sequenceFunction = BattleRecorderStart_SequenceReturn;
    }
    work->seq = BattleRecorderSequence_Init(work, sequenceFunction, work->heapId);
    return TRUE;
}

static BOOL BattleRecorderStart_ProcExit(GameProc *proc, u32 *state, void *param, void *data) {
    BattleRecorderStartWork *work = data;

    BattleRecorderBallEffect_Exit(work->ballEffect[CELL_ACTOR_SURFACE_MAIN]);
    BattleRecorderBallEffect_Exit(work->ballEffect[CELL_ACTOR_SURFACE_SUB]);
    PrintQueue_Free(work->que);
    BattleRecorderSequence_Exit(work->seq);
    GFL_ProcReleaseSubsystem(proc);
    return TRUE;
}

static BOOL BattleRecorderStart_ProcMain(GameProc *proc, u32 *state, void *param, void *data) {
    BattleRecorderStartWork *work = data;

    BattleRecorderSequence_Main(work->seq);
    PrintQueue_Main(work->que);
    BattleRecorderBallEffect_Main(work->ballEffect[CELL_ACTOR_SURFACE_MAIN]);
    BattleRecorderBallEffect_Main(work->ballEffect[CELL_ACTOR_SURFACE_SUB]);
    if (BattleRecorderSequence_IsEnd(work->seq)) {
        return TRUE;
    }
    return FALSE;
}

// Starts the Battle Recorder up: the balls gather, the start-up message waits for a touch, then the sidebars open and
// the menu follows
static void BattleRecorderStart_SequenceOpen(BattleRecorderSequence *p_seqwk, u32 *p_sequence, void *p_work_adrs) {
    enum {
        SEQUENCE_BALL_MAIN_START,
        SEQUENCE_BALL_MAIN_WAIT,
        SEQUENCE_BALL_SUB_START,
        SEQUENCE_BALL_SUB_WAIT,
        SEQUENCE_MESSAGE_FADEIN_START,
        SEQUENCE_MESSAGE_FADEIN_WAIT,
        SEQUENCE_MESSAGE_FADEIN2_START,
        SEQUENCE_MESSAGE_FADEIN2_WAIT,
        SEQUENCE_TOUCH_WAIT,
        SEQUENCE_OPEN_START,
        SEQUENCE_OPEN_WAIT,
        SEQUENCE_FADEOUT_START,
        SEQUENCE_FADEOUT_WAIT,
        SEQUENCE_END,
    };
    BattleRecorderStartWork *work = p_work_adrs;

    switch (*p_sequence) {
    case SEQUENCE_BALL_MAIN_START: {
        BattleRecorderPoint pos;

        pos.x = 0x80;
        pos.y = 0x60;
        BattleRecorderBallEffect_Start(work->ballEffect[CELL_ACTOR_SURFACE_MAIN], BATTLE_RECORDER_BALL_EFFECT_LINE,
                                       &pos);
        GFL_SoundSEPlay(SEQ_SE_BREC_03);
        *p_sequence = SEQUENCE_BALL_MAIN_WAIT;
        break;
    }
    case SEQUENCE_BALL_MAIN_WAIT:
        if (BattleRecorderBallEffect_IsEnd(work->ballEffect[CELL_ACTOR_SURFACE_MAIN])) {
            *p_sequence = SEQUENCE_BALL_SUB_START;
        }
        break;
    case SEQUENCE_BALL_SUB_START: {
        BattleRecorderPoint pos;

        pos.x = 0x80;
        pos.y = -8;
        BattleRecorderBallEffect_Start(work->ballEffect[CELL_ACTOR_SURFACE_SUB], BATTLE_RECORDER_BALL_EFFECT_LINE_ROT,
                                       &pos);
        *p_sequence = SEQUENCE_BALL_SUB_WAIT;
        break;
    }
    case SEQUENCE_BALL_SUB_WAIT:
        if (BattleRecorderBallEffect_IsEnd(work->ballEffect[CELL_ACTOR_SURFACE_SUB])) {
            *p_sequence = SEQUENCE_MESSAGE_FADEIN_START;
        }
        break;
    case SEQUENCE_MESSAGE_FADEIN_START: {
        Font *font;
        MessageData *msg;

        work->messageWindow = BattleRecorderMessageWindow_Init(4, 8, 16, 16, 2, 14, work->que, work->heapId);
        font = BattleRecorderResource_GetFont(work->param->res);
        msg = BattleRecorderResource_GetMessageData(work->param->res);
        BattleRecorderMessageWindow_Print(work->messageWindow, msg, 0xe4, font, 0x440);
        BattleRecorderFade_StartFadeEx(work->param->fade, BATTLE_RECORDER_FADE_TYPE_PLTT,
                                       BATTLE_RECORDER_FADE_PLTT_SUB_BG12_13_WHITE, BATTLE_RECORDER_FADE_DIRECTION_OUT,
                                       4);
        *p_sequence = SEQUENCE_MESSAGE_FADEIN_WAIT;
        break;
    }
    case SEQUENCE_MESSAGE_FADEIN_WAIT:
        if (BattleRecorderFade_IsEnd(work->param->fade)) {
            *p_sequence = SEQUENCE_MESSAGE_FADEIN2_START;
        }
        break;
    case SEQUENCE_MESSAGE_FADEIN2_START:
        BattleRecorderFade_StartFadeEx(work->param->fade, BATTLE_RECORDER_FADE_TYPE_PLTT,
                                       BATTLE_RECORDER_FADE_PLTT_SUB_BG12_13_WHITE, BATTLE_RECORDER_FADE_DIRECTION_IN,
                                       4);
        *p_sequence = SEQUENCE_MESSAGE_FADEIN2_WAIT;
        break;
    case SEQUENCE_MESSAGE_FADEIN2_WAIT:
        if (BattleRecorderFade_IsEnd(work->param->fade)) {
            *p_sequence = SEQUENCE_TOUCH_WAIT;
        }
        break;
    case SEQUENCE_TOUCH_WAIT:
        if (GFL_HIDIsTouchPressed()) {
            GFL_SoundSEPlay(SEQ_SE_BREC_02);
            BattleRecorderMessageWindow_Exit(work->messageWindow);
            work->messageWindow = NULL;
            GFL_BGSystemLoadScript(4);
            *p_sequence = SEQUENCE_OPEN_START;
        }
        break;
    case SEQUENCE_OPEN_START:
        BattleRecorderFade_StartFadeEx(work->param->fade, BATTLE_RECORDER_FADE_TYPE_PLTT,
                                       BATTLE_RECORDER_FADE_DISPLAY_BOTH, BATTLE_RECORDER_FADE_DIRECTION_IN, 48);
        BattleRecorderSidebar_StartOpen(work->param->sidebar);
        *p_sequence = SEQUENCE_OPEN_WAIT;
        break;
    case SEQUENCE_OPEN_WAIT: {
        BOOL isEnd = TRUE;

        isEnd &= BattleRecorderFade_IsEnd(work->param->fade);
        if (isEnd) {
            BattleRecorderBallEffect_Start(work->ballEffect[CELL_ACTOR_SURFACE_SUB], BATTLE_RECORDER_BALL_EFFECT_RING,
                                           NULL);
            *p_sequence = SEQUENCE_FADEOUT_START;
        }
        break;
    }
    case SEQUENCE_FADEOUT_START:
        BattleRecorderFade_StartFadeEx(work->param->fade, BATTLE_RECORDER_FADE_TYPE_ALPHA_BG012,
                                       BATTLE_RECORDER_FADE_DISPLAY_BOTH, BATTLE_RECORDER_FADE_DIRECTION_OUT, 1);
        *p_sequence = SEQUENCE_FADEOUT_WAIT;
        break;
    case SEQUENCE_FADEOUT_WAIT:
        if (BattleRecorderFade_IsEnd(work->param->fade)) {
            *p_sequence = SEQUENCE_END;
        }
        break;
    case SEQUENCE_END:
        if (BattleRecorderBallEffect_IsEnd(work->ballEffect[CELL_ACTOR_SURFACE_SUB])) {
            BattleRecorderProcSystem_Push(work->param->procSystem, BATTLE_RECORDER_PROCID_MENU);
            BattleRecorderSequence_SetNext(p_seqwk, BattleRecorderStart_SequenceEnd);
        }
        break;
    }

    if (work->messageWindow != NULL) {
        BattleRecorderMessageWindow_Main(work->messageWindow);
    }
}

// Closes the sidebars and leaves the Battle Recorder
static void BattleRecorderStart_SequenceClose(BattleRecorderSequence *p_seqwk, u32 *p_sequence, void *p_work_adrs) {
    enum {
        SEQUENCE_INIT,
        SEQUENCE_CLOSE_START,
        SEQUENCE_WAIT,
        SEQUENCE_FADEOUT_WAIT,
        SEQUENCE_END,
    };
    BattleRecorderStartWork *work = p_work_adrs;

    switch (*p_sequence) {
    case SEQUENCE_INIT:
        *p_sequence = SEQUENCE_CLOSE_START;
        break;
    case SEQUENCE_CLOSE_START:
        BattleRecorderSidebar_StartClose(work->param->sidebar);
        *p_sequence = SEQUENCE_WAIT;
        break;
    case SEQUENCE_WAIT:
        if (work->cnt++ > 0) {
            work->cnt = 0;
            BattleRecorderFade_StartFadeEx(work->param->fade, BATTLE_RECORDER_FADE_TYPE_PLTT,
                                           BATTLE_RECORDER_FADE_DISPLAY_BOTH, BATTLE_RECORDER_FADE_DIRECTION_OUT, 26);
            *p_sequence = SEQUENCE_FADEOUT_WAIT;
        }
        break;
    case SEQUENCE_FADEOUT_WAIT: {
        BOOL isEnd = TRUE;

        isEnd &= BattleRecorderFade_IsEnd(work->param->fade);
        if (isEnd) {
            *p_sequence = SEQUENCE_END;
        }
        break;
    }
    case SEQUENCE_END:
        BattleRecorderProcSystem_Pop(work->param->procSystem);
        BattleRecorderSequence_SetNext(p_seqwk, BattleRecorderStart_SequenceEnd);
        break;
    }
}

// Opens the menu at once, with the sidebars already open
static void BattleRecorderStart_SequenceReturn(BattleRecorderSequence *p_seqwk, u32 *p_sequence, void *p_work_adrs) {
    enum {
        SEQUENCE_FADEOUT_START,
        SEQUENCE_FADEOUT_WAIT,
        SEQUENCE_END,
    };
    BattleRecorderStartWork *work = p_work_adrs;

    switch (*p_sequence) {
    case SEQUENCE_FADEOUT_START:
        BattleRecorderFade_StartFadeEx(work->param->fade, BATTLE_RECORDER_FADE_TYPE_ALPHA_BG012,
                                       BATTLE_RECORDER_FADE_DISPLAY_BOTH, BATTLE_RECORDER_FADE_DIRECTION_OUT, 1);
        *p_sequence = SEQUENCE_FADEOUT_WAIT;
        break;
    case SEQUENCE_FADEOUT_WAIT:
        if (BattleRecorderFade_IsEnd(work->param->fade)) {
            *p_sequence = SEQUENCE_END;
        }
        break;
    case SEQUENCE_END:
        BattleRecorderSidebar_SetEndPosition(work->param->sidebar);
        BattleRecorderSidebar_StartBound(work->param->sidebar);
        BattleRecorderProcSystem_Push(work->param->procSystem, BATTLE_RECORDER_PROCID_MENU);
        BattleRecorderSequence_SetNext(p_seqwk, BattleRecorderStart_SequenceEnd);
        break;
    }
}

static void BattleRecorderStart_SequenceEnd(BattleRecorderSequence *p_seqwk, u32 *p_sequence, void *p_work_adrs) {
    BattleRecorderSequence_End(p_seqwk);
}
