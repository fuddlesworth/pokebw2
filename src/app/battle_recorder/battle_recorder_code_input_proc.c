// The Battle Recorder's screen for entering a battle video's number: it runs br_codein.c's code input until the
// player confirms a number, which the record screen then looks up, or goes back. The name is a guess: the ROM gives
// none, and br_core.c runs it as BATTLE_RECORDER_PROCID_CODE_INPUT

#include "types.h"
#include "app/battle_recorder/battle_recorder_code_input.h"
#include "app/battle_recorder/battle_recorder_code_input_proc.h"
#include "app/battle_recorder/battle_recorder_core.h"
#include "app/battle_recorder/battle_recorder_fade.h"
#include "app/battle_recorder/battle_recorder_proc_system.h"
#include "app/battle_recorder/battle_recorder_resource.h"
#include "app/battle_recorder/battle_recorder_util.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "system/ui/ui_print_system.h"
#include "text/system/battle_recorder.h"

// The digits of a battle video's number
#define BATTLE_RECORDER_CODE_INPUT_VIDEO_NUMBER_LENGTH 12

typedef struct {
    BattleRecorderCodeInputParam *codeInputParam;
    BattleRecorderCodeInputWork *codeInput;
    BattleRecorderMessageWindow *text;
    PrintQueue *que;
    HeapID heapId;
    BattleRecorderBallEffect *ballEffect;
} BattleRecorderCodeInputProcWork;

static BOOL BattleRecorderCodeInputProc_Init(GameProc *proc, u32 *state, void *param, void *work);
static BOOL BattleRecorderCodeInputProc_Exit(GameProc *proc, u32 *state, void *param, void *work);
static BOOL BattleRecorderCodeInputProc_Main(GameProc *proc, u32 *state, void *param, void *work);

const GameProcFunctions BATTLE_RECORDER_CODE_INPUT_PROC_FUNCTIONS = {
    BattleRecorderCodeInputProc_Init,
    BattleRecorderCodeInputProc_Main,
    BattleRecorderCodeInputProc_Exit,
};

static BOOL BattleRecorderCodeInputProc_Init(GameProc *proc, u32 *state, void *param, void *data) {
    BattleRecorderCodeInputProcParam *p = param;
    BattleRecorderCodeInputProcWork *work;
    int blocks[BATTLE_RECORDER_CODE_INPUT_BLOCK_COUNT];

    BattleRecorderResource_GetFont(p->res);
    BattleRecorderResource_GetMessageData(p->res);
    work = GFL_ProcInitSubsystem(proc, sizeof(BattleRecorderCodeInputProcWork),
                                 BattleRecorderProcSystem_GetHeapID(p->procSystem));
    MI_CpuFill8(work, 0, sizeof(BattleRecorderCodeInputProcWork));
    work->heapId = BattleRecorderProcSystem_GetHeapID(p->procSystem);

    BattleRecorderResource_LoadBG(p->res, BATTLE_RECORDER_RESOURCE_BG_CODE_INPUT, work->heapId);
    BattleRecorderResource_LoadOBJ(p->res, BATTLE_RECORDER_RESOURCE_OBJ_CODE_INPUT_CODE, work->heapId);
    BattleRecorderResource_LoadOBJ(p->res, BATTLE_RECORDER_RESOURCE_OBJ_CODE_INPUT_CURSOR, work->heapId);
    BattleRecorderResource_LoadOBJ(p->res, BATTLE_RECORDER_RESOURCE_OBJ_CONTROLS_S, work->heapId);

    work->ballEffect = BattleRecorderBallEffect_Init(p->unit, p->res, CELL_ACTOR_SURFACE_SUB, work->heapId);
    blocks[0] = 2;
    blocks[1] = 5;
    blocks[2] = 5;
    work->codeInputParam = BattleRecorderCodeInputParam_Create(
        work->heapId, BATTLE_RECORDER_CODE_INPUT_VIDEO_NUMBER_LENGTH, p->unit, p->res, work->ballEffect, blocks);
    work->codeInput = BattleRecorderCodeInput_Init(work->codeInputParam, work->heapId);

    work->que = PrintQueue_CreateDefault(work->heapId);
    work->text = BattleRecorderText_Init(p->res, work->que, work->heapId);
    BattleRecorderText_Print(work->text, p->res, BattleRecorder_Text_PleaseEnterVideoNumber);
    return TRUE;
}

static BOOL BattleRecorderCodeInputProc_Exit(GameProc *proc, u32 *state, void *param, void *data) {
    BattleRecorderCodeInputProcParam *p = param;
    BattleRecorderCodeInputProcWork *work = data;

    BattleRecorderText_Exit(work->text, p->res);
    BattleRecorderCodeInput_Exit(work->codeInput);
    BattleRecorderCodeInputParam_Free(work->codeInputParam);
    PrintQueue_Free(work->que);
    BattleRecorderBallEffect_Exit(work->ballEffect);
    BattleRecorderResource_UnloadBG(p->res, BATTLE_RECORDER_RESOURCE_BG_CODE_INPUT);
    BattleRecorderResource_UnloadOBJ(p->res, BATTLE_RECORDER_RESOURCE_OBJ_CONTROLS_S);
    BattleRecorderResource_UnloadOBJ(p->res, BATTLE_RECORDER_RESOURCE_OBJ_CODE_INPUT_CURSOR);
    BattleRecorderResource_UnloadOBJ(p->res, BATTLE_RECORDER_RESOURCE_OBJ_CODE_INPUT_CODE);
    GFL_ProcReleaseSubsystem(proc);
    return TRUE;
}

static BOOL BattleRecorderCodeInputProc_Main(GameProc *proc, u32 *state, void *param, void *data) {
    enum {
        SEQUENCE_FADEIN_START,
        SEQUENCE_FADEIN_WAIT,
        SEQUENCE_MAIN,
        SEQUENCE_FADEOUT_START,
        SEQUENCE_FADEOUT_WAIT,
        SEQUENCE_END,
    };
    BattleRecorderCodeInputProcParam *p = param;
    BattleRecorderCodeInputProcWork *work = data;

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
    case SEQUENCE_MAIN:
        BattleRecorderCodeInput_Main(work->codeInput);
        switch (BattleRecorderCodeInput_GetResult(work->codeInput)) {
        case BATTLE_RECORDER_CODE_INPUT_RESULT_CANCEL:
            BattleRecorderProcSystem_Pop(p->procSystem);
            *state = SEQUENCE_FADEOUT_START;
            break;
        case BATTLE_RECORDER_CODE_INPUT_RESULT_DECIDE:
            p->videoNumber = BattleRecorderCodeInput_GetNumber(work->codeInput);
            BattleRecorderProcSystem_Push(p->procSystem, BATTLE_RECORDER_PROCID_RECORD);
            *state = SEQUENCE_FADEOUT_START;
            break;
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
        return TRUE;
    }

    if (work->text != NULL) {
        BattleRecorderText_Main(work->text);
    }
    PrintQueue_Main(work->que);
    BattleRecorderBallEffect_Main(work->ballEffect);
    return FALSE;
}
