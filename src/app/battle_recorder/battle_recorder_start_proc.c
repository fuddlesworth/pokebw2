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
    BrSeq *seq;
    HeapID heapId;
    BrMsgWin *msgWin;
    PrintQueue *que;
    u32 cnt;
    // For the main and the sub screen
    BrBallEffect *ballEffect[2];
    BattleRecorderStartProcParam *param;
} BattleRecorderStartWork;

static BOOL BattleRecorderStart_ProcInit(GameProc *proc, u32 *state, void *param, void *work);
static BOOL BattleRecorderStart_ProcExit(GameProc *proc, u32 *state, void *param, void *work);
static BOOL BattleRecorderStart_ProcMain(GameProc *proc, u32 *state, void *param, void *work);
static void BattleRecorderStart_SequenceOpen(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs);
static void BattleRecorderStart_SequenceClose(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs);
static void BattleRecorderStart_SequenceReturn(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs);
static void BattleRecorderStart_SequenceEnd(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs);

const GameProcFunctions BATTLE_RECORDER_START_PROC_FUNCTIONS = {
    BattleRecorderStart_ProcInit,
    BattleRecorderStart_ProcMain,
    BattleRecorderStart_ProcExit,
};

static BOOL BattleRecorderStart_ProcInit(GameProc *proc, u32 *state, void *param, void *work) {
    BattleRecorderStartProcParam *p = param;
    BattleRecorderStartWork *wk;
    BattleRecorderSequenceFunction sequenceFunction;

    wk =
        GFL_ProcInitSubsystem(proc, sizeof(BattleRecorderStartWork), BattleRecorderProcSystem_GetHeapID(p->procSystem));
    MI_CpuFill8(wk, 0, sizeof(BattleRecorderStartWork));
    wk->param = p;
    wk->heapId = BattleRecorderProcSystem_GetHeapID(p->procSystem);
    wk->que = PrintQueue_CreateDefault(wk->heapId);
    wk->ballEffect[CELL_ACTOR_SURFACE_MAIN] =
        BattleRecorderBallEffect_Init(p->unit, p->res, CELL_ACTOR_SURFACE_MAIN, wk->heapId);
    wk->ballEffect[CELL_ACTOR_SURFACE_SUB] =
        BattleRecorderBallEffect_Init(p->unit, p->res, CELL_ACTOR_SURFACE_SUB, wk->heapId);
    BattleRecorderBallEffect_SetAnimSequence(wk->ballEffect[CELL_ACTOR_SURFACE_MAIN], 1);
    BattleRecorderBallEffect_SetAnimSequence(wk->ballEffect[CELL_ACTOR_SURFACE_SUB], 1);

    if (p->mode == BATTLE_RECORDER_START_MODE_OPEN) {
        sequenceFunction = BattleRecorderStart_SequenceOpen;
    } else if (p->mode == BATTLE_RECORDER_START_MODE_CLOSE) {
        sequenceFunction = BattleRecorderStart_SequenceClose;
    } else {
        sequenceFunction = BattleRecorderStart_SequenceReturn;
    }
    wk->seq = BattleRecorderSequence_Init(wk, sequenceFunction, wk->heapId);
    return TRUE;
}

static BOOL BattleRecorderStart_ProcExit(GameProc *proc, u32 *state, void *param, void *work) {
    BattleRecorderStartWork *wk = work;

    BattleRecorderBallEffect_Exit(wk->ballEffect[CELL_ACTOR_SURFACE_MAIN]);
    BattleRecorderBallEffect_Exit(wk->ballEffect[CELL_ACTOR_SURFACE_SUB]);
    PrintQueue_Free(wk->que);
    BattleRecorderSequence_Exit(wk->seq);
    GFL_ProcReleaseSubsystem(proc);
    return TRUE;
}

static BOOL BattleRecorderStart_ProcMain(GameProc *proc, u32 *state, void *param, void *work) {
    BattleRecorderStartWork *wk = work;

    BattleRecorderSequence_Main(wk->seq);
    PrintQueue_Main(wk->que);
    BattleRecorderBallEffect_Main(wk->ballEffect[CELL_ACTOR_SURFACE_MAIN]);
    BattleRecorderBallEffect_Main(wk->ballEffect[CELL_ACTOR_SURFACE_SUB]);
    if (BattleRecorderSequence_IsEnd(wk->seq)) {
        return TRUE;
    }
    return FALSE;
}

// Starts the Battle Recorder up: the balls gather, the start-up message waits for a touch, then the sidebars open and
// the menu follows
static void BattleRecorderStart_SequenceOpen(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs) {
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
    BattleRecorderStartWork *wk = p_work_adrs;

    switch (*p_sequence) {
    case SEQUENCE_BALL_MAIN_START: {
        BattleRecorderPoint pos;

        pos.x = 0x80;
        pos.y = 0x60;
        BattleRecorderBallEffect_Start(wk->ballEffect[CELL_ACTOR_SURFACE_MAIN], BATTLE_RECORDER_BALL_EFFECT_LINE, &pos);
        GFL_SoundSEPlay(SEQ_SE_BREC_03);
        *p_sequence = SEQUENCE_BALL_MAIN_WAIT;
        break;
    }
    case SEQUENCE_BALL_MAIN_WAIT:
        if (BattleRecorderBallEffect_IsEnd(wk->ballEffect[CELL_ACTOR_SURFACE_MAIN])) {
            *p_sequence = SEQUENCE_BALL_SUB_START;
        }
        break;
    case SEQUENCE_BALL_SUB_START: {
        BattleRecorderPoint pos;

        pos.x = 0x80;
        pos.y = -8;
        BattleRecorderBallEffect_Start(wk->ballEffect[CELL_ACTOR_SURFACE_SUB], BATTLE_RECORDER_BALL_EFFECT_LINE_ROT,
                                       &pos);
        *p_sequence = SEQUENCE_BALL_SUB_WAIT;
        break;
    }
    case SEQUENCE_BALL_SUB_WAIT:
        if (BattleRecorderBallEffect_IsEnd(wk->ballEffect[CELL_ACTOR_SURFACE_SUB])) {
            *p_sequence = SEQUENCE_MESSAGE_FADEIN_START;
        }
        break;
    case SEQUENCE_MESSAGE_FADEIN_START: {
        Font *font;
        MsgData *msg;

        wk->msgWin = BattleRecorderMessageWindow_Init(4, 8, 16, 16, 2, 14, wk->que, wk->heapId);
        font = BattleRecorderResource_GetFont(wk->param->res);
        msg = BattleRecorderResource_GetMessageData(wk->param->res);
        BattleRecorderMessageWindow_Print(wk->msgWin, msg, 0xe4, font, 0x440);
        BattleRecorderFade_StartFadeEx(wk->param->fade, BATTLE_RECORDER_FADE_TYPE_PLTT,
                                       BATTLE_RECORDER_FADE_PLTT_SUB_BG12_13_WHITE, BATTLE_RECORDER_FADE_DIRECTION_OUT,
                                       4);
        *p_sequence = SEQUENCE_MESSAGE_FADEIN_WAIT;
        break;
    }
    case SEQUENCE_MESSAGE_FADEIN_WAIT:
        if (BattleRecorderFade_IsEnd(wk->param->fade)) {
            *p_sequence = SEQUENCE_MESSAGE_FADEIN2_START;
        }
        break;
    case SEQUENCE_MESSAGE_FADEIN2_START:
        BattleRecorderFade_StartFadeEx(wk->param->fade, BATTLE_RECORDER_FADE_TYPE_PLTT,
                                       BATTLE_RECORDER_FADE_PLTT_SUB_BG12_13_WHITE, BATTLE_RECORDER_FADE_DIRECTION_IN,
                                       4);
        *p_sequence = SEQUENCE_MESSAGE_FADEIN2_WAIT;
        break;
    case SEQUENCE_MESSAGE_FADEIN2_WAIT:
        if (BattleRecorderFade_IsEnd(wk->param->fade)) {
            *p_sequence = SEQUENCE_TOUCH_WAIT;
        }
        break;
    case SEQUENCE_TOUCH_WAIT:
        if (GFL_HIDIsTouchPressed()) {
            GFL_SoundSEPlay(SEQ_SE_BREC_02);
            BattleRecorderMessageWindow_Exit(wk->msgWin);
            wk->msgWin = NULL;
            GFL_BGSystemLoadScript(4);
            *p_sequence = SEQUENCE_OPEN_START;
        }
        break;
    case SEQUENCE_OPEN_START:
        BattleRecorderFade_StartFadeEx(wk->param->fade, BATTLE_RECORDER_FADE_TYPE_PLTT,
                                       BATTLE_RECORDER_FADE_DISPLAY_BOTH, BATTLE_RECORDER_FADE_DIRECTION_IN, 48);
        BattleRecorderSidebar_StartOpen(wk->param->sidebar);
        *p_sequence = SEQUENCE_OPEN_WAIT;
        break;
    case SEQUENCE_OPEN_WAIT: {
        BOOL isEnd = TRUE;

        isEnd &= BattleRecorderFade_IsEnd(wk->param->fade);
        if (isEnd) {
            BattleRecorderBallEffect_Start(wk->ballEffect[CELL_ACTOR_SURFACE_SUB], BATTLE_RECORDER_BALL_EFFECT_RING,
                                           NULL);
            *p_sequence = SEQUENCE_FADEOUT_START;
        }
        break;
    }
    case SEQUENCE_FADEOUT_START:
        BattleRecorderFade_StartFadeEx(wk->param->fade, BATTLE_RECORDER_FADE_TYPE_ALPHA_BG012,
                                       BATTLE_RECORDER_FADE_DISPLAY_BOTH, BATTLE_RECORDER_FADE_DIRECTION_OUT, 1);
        *p_sequence = SEQUENCE_FADEOUT_WAIT;
        break;
    case SEQUENCE_FADEOUT_WAIT:
        if (BattleRecorderFade_IsEnd(wk->param->fade)) {
            *p_sequence = SEQUENCE_END;
        }
        break;
    case SEQUENCE_END:
        if (BattleRecorderBallEffect_IsEnd(wk->ballEffect[CELL_ACTOR_SURFACE_SUB])) {
            BattleRecorderProcSystem_Push(wk->param->procSystem, BATTLE_RECORDER_PROCID_MENU);
            BattleRecorderSequence_SetNext(p_seqwk, BattleRecorderStart_SequenceEnd);
        }
        break;
    }

    if (wk->msgWin != NULL) {
        BattleRecorderMessageWindow_Main(wk->msgWin);
    }
}

// Closes the sidebars and leaves the Battle Recorder
static void BattleRecorderStart_SequenceClose(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs) {
    enum {
        SEQUENCE_INIT,
        SEQUENCE_CLOSE_START,
        SEQUENCE_WAIT,
        SEQUENCE_FADEOUT_WAIT,
        SEQUENCE_END,
    };
    BattleRecorderStartWork *wk = p_work_adrs;

    switch (*p_sequence) {
    case SEQUENCE_INIT:
        *p_sequence = SEQUENCE_CLOSE_START;
        break;
    case SEQUENCE_CLOSE_START:
        BattleRecorderSidebar_StartClose(wk->param->sidebar);
        *p_sequence = SEQUENCE_WAIT;
        break;
    case SEQUENCE_WAIT:
        if (wk->cnt++ > 0) {
            wk->cnt = 0;
            BattleRecorderFade_StartFadeEx(wk->param->fade, BATTLE_RECORDER_FADE_TYPE_PLTT,
                                           BATTLE_RECORDER_FADE_DISPLAY_BOTH, BATTLE_RECORDER_FADE_DIRECTION_OUT, 26);
            *p_sequence = SEQUENCE_FADEOUT_WAIT;
        }
        break;
    case SEQUENCE_FADEOUT_WAIT: {
        BOOL isEnd = TRUE;

        isEnd &= BattleRecorderFade_IsEnd(wk->param->fade);
        if (isEnd) {
            *p_sequence = SEQUENCE_END;
        }
        break;
    }
    case SEQUENCE_END:
        BattleRecorderProcSystem_Pop(wk->param->procSystem);
        BattleRecorderSequence_SetNext(p_seqwk, BattleRecorderStart_SequenceEnd);
        break;
    }
}

// Opens the menu at once, with the sidebars already open
static void BattleRecorderStart_SequenceReturn(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs) {
    enum {
        SEQUENCE_FADEOUT_START,
        SEQUENCE_FADEOUT_WAIT,
        SEQUENCE_END,
    };
    BattleRecorderStartWork *wk = p_work_adrs;

    switch (*p_sequence) {
    case SEQUENCE_FADEOUT_START:
        BattleRecorderFade_StartFadeEx(wk->param->fade, BATTLE_RECORDER_FADE_TYPE_ALPHA_BG012,
                                       BATTLE_RECORDER_FADE_DISPLAY_BOTH, BATTLE_RECORDER_FADE_DIRECTION_OUT, 1);
        *p_sequence = SEQUENCE_FADEOUT_WAIT;
        break;
    case SEQUENCE_FADEOUT_WAIT:
        if (BattleRecorderFade_IsEnd(wk->param->fade)) {
            *p_sequence = SEQUENCE_END;
        }
        break;
    case SEQUENCE_END:
        BattleRecorderSidebar_SetEndPosition(wk->param->sidebar);
        BattleRecorderSidebar_StartBound(wk->param->sidebar);
        BattleRecorderProcSystem_Push(wk->param->procSystem, BATTLE_RECORDER_PROCID_MENU);
        BattleRecorderSequence_SetNext(p_seqwk, BattleRecorderStart_SequenceEnd);
        break;
    }
}

static void BattleRecorderStart_SequenceEnd(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs) {
    BattleRecorderSequence_End(p_seqwk);
}
