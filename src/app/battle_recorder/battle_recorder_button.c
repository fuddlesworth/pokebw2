// The ROM names this file br_btn.c.
// The Battle Recorder's menu buttons: the buttons of the current menu, the stack of the buttons pressed to reach it,
// and the sequences that move them between menus. Also the button objects, a cell actor with its label in a bitmap
// OAM, that the screens use for their own buttons. The name is the ROM's string, from GFL_HeapAllocate's asserts

#include "types.h"
#include "app/battle_recorder/battle_recorder.h"
#include "app/battle_recorder/battle_recorder_button.h"
#include "app/battle_recorder/battle_recorder_button_data.h"
#include "app/battle_recorder/battle_recorder_resource.h"
#include "app/battle_recorder/battle_recorder_util.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_bmp_oam.h"
#include "system/ui/ui_print_system.h"

// The parameters of a menu button, which BattleRecorderButtonWork_GetParam reads from its data
enum {
    BATTLE_RECORDER_BUTTON_PARAM_TYPE,
    BATTLE_RECORDER_BUTTON_PARAM_DATA1,
    BATTLE_RECORDER_BUTTON_PARAM_DATA2,
    BATTLE_RECORDER_BUTTON_PARAM_VALID,
    BATTLE_RECORDER_BUTTON_PARAM_MENUID,
    BATTLE_RECORDER_BUTTON_PARAM_UNVALID_TYPE,
    BATTLE_RECORDER_BUTTON_PARAM_UNVALID_DATA,
    BATTLE_RECORDER_BUTTON_PARAM_VALID_TYPE,
    BATTLE_RECORDER_BUTTON_PARAM_X,
    BATTLE_RECORDER_BUTTON_PARAM_Y,
};

// How BattleRecorderButtonWork_StartMove moves a button
enum {
    // Up or down to the target
    BATTLE_RECORDER_BUTTON_MOVE_TARGET,
    // Down to its place in the menu
    BATTLE_RECORDER_BUTTON_MOVE_RETURN,
    // Off the top of the sub screen, then from the top of the main screen to the target
    BATTLE_RECORDER_BUTTON_MOVE_TO_MAIN,
    // Off the top of the main screen, then from the top of the sub screen to the target
    BATTLE_RECORDER_BUTTON_MOVE_TO_SUB,
    // To the target, more slowly
    BATTLE_RECORDER_BUTTON_MOVE_TARGET_SLOW,
};

// A button of the menus
typedef struct BattleRecorderButtonWork {
    BOOL is_use;
    u32 display;
    BrBtn *btn;
    const BattleRecorderButtonData *data;
    BOOL (*moveFunction)(struct BattleRecorderButtonWork *p_wk);
    BattleRecorderPoint target;
    u32 seq;
    s16 start;
    s16 end;
    s16 count;
    s16 max;
    u32 objID;
    // Kept at the button's position while it moves, for the ball effect
    BattleRecorderPoint *follow;
    BrRes *res;
    HeapID heapId;
    CellActorUnit *unit;
    BmpOamSys *bmpoam;
    StrBuf *str;
} BattleRecorderButtonWork;

struct BrBtnSys {
    HeapID heapId;
    BrRes *res;
    CellActorUnit *unit;
    BrSeq *seq;
    u32 objID;
    // FALSE while the menu waits for a button
    BOOL isBusy;
    u32 input;
    u32 buttonType;
    BOOL isValid;
    u32 data1;
    u32 data2;
    u32 trgIdx;
    BattleRecorderPoint trgPosition;
    u8 button_max;
    u8 button_number;
    u8 button_stack_max;
    u8 button_stack_number;
    BattleRecorderButtonWork *button_stack;
    BattleRecorderButtonWork *btn;
    BrBtnDataSys *buttonData;
    BmpOamSys *bmpoam;
    PrintQueue *que;
    BrMsgWin *text;
    // Copied to the outer result on menu exit; current producers only set 0.
    u32 exitResult;
    BrBallEffect *ballEffect;
    BattleRecorderButtonRecovery *recovery;
};

// The buttons of the menus behind the current one, the top first
static const BattleRecorderPoint sc_stack_position[] = {
    { 42, 169 },
    { 42, 153 },
    { 42, 137 },
    { 42, 121 },
};

static void BattleRecorderButtonSystem_PushStack(BrBtnSys *p_wk, const BattleRecorderButtonWork *cp_button,
                                                 u32 display);
static BOOL BattleRecorderButtonSystem_PopStack(BrBtnSys *p_wk, BattleRecorderButtonWork *p_button);
static void BattleRecorderButtonSystem_LoadMenu(BrBtnSys *p_wk, u32 menuID, const BattleRecorderPoint *cp_position);
static void BattleRecorderButtonRecovery_Push(BattleRecorderButtonRecovery *p_wk, u16 menuID, u16 buttonID);
static void BattleRecorderButtonRecovery_Pop(BattleRecorderButtonRecovery *p_wk);
static void BattleRecorderButtonSystem_SetStackPalette(BrBtnSys *p_wk, u32 mode);
static void BattleRecorderButtonSystem_Sequence_Start(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs);
static void BattleRecorderButtonSystem_Sequence_Main(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs);
static void BattleRecorderButtonSystem_Sequence_Hide(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs);
static void BattleRecorderButtonSystem_Sequence_Change(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs);
static void BattleRecorderButtonSystem_Sequence_Show(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs);
static void BattleRecorderButtonSystem_Sequence_Return(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs);
static void BattleRecorderButtonSystem_Sequence_Stack(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs);
static void BattleRecorderButtonSystem_Sequence_Unstack(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs);
static void BattleRecorderButtonSystem_Sequence_End(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs);
static void BattleRecorderButtonSystem_Sequence_Info(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs);
static void BattleRecorderButtonSystem_Sequence_Open(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs);
static void BattleRecorderButtonSystem_Sequence_Close(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs);
static void BattleRecorderButtonWork_Init(BattleRecorderButtonWork *p_wk, const BattleRecorderButtonData *cp_data,
                                          CellActorUnit *unit, BmpOamSys *bmpoam, BrRes *res, const StrBuf *str,
                                          u32 objID, HeapID heapId);
static void BattleRecorderButtonWork_Exit(BattleRecorderButtonWork *p_wk);
static BOOL BattleRecorderButtonWork_GetTrg(const BattleRecorderButtonWork *cp_work, u32 x, u32 y);
static void BattleRecorderButtonWork_StartMove(BattleRecorderButtonWork *p_wk, u32 type,
                                               const BattleRecorderPoint *cp_position);
static BOOL BattleRecorderButtonWork_MainMove(BattleRecorderButtonWork *p_wk);
static void BattleRecorderButtonWork_ChangeDisplay(BattleRecorderButtonWork *p_wk, u32 display);
static void BattleRecorderButtonWork_Copy(const BrBtnSys *cp_system, BattleRecorderButtonWork *p_dst,
                                          const BattleRecorderButtonWork *cp_src, u32 display);
static void BattleRecorderButtonWork_SetStackPosition(BattleRecorderButtonWork *p_wk, u16 idx);
static void BattleRecorderButtonWork_GetPosition(const BattleRecorderButtonWork *cp_work,
                                                 BattleRecorderPoint *p_position);
static void BattleRecorderButtonWork_SetPositionY(BattleRecorderButtonWork *p_wk, s16 y);
static u32 BattleRecorderButtonWork_GetParam(const BattleRecorderButtonWork *cp_work, u32 paramID);
static void BattleRecorderButtonWork_SetSoftPriority(BattleRecorderButtonWork *p_wk, u16 priority);
static void BattleRecorderButtonWork_SetBgPriority(BattleRecorderButtonWork *p_wk, u32 priority);
static void BattleRecorderButtonWork_SetPalette(BattleRecorderButtonWork *p_wk, u32 plt);
static void BattleRecorderButtonWork_SetFollow(BattleRecorderButtonWork *p_wk, BattleRecorderPoint *p_position);
static BOOL BattleRecorderButtonWork_Move_Target(BattleRecorderButtonWork *p_wk);
static BOOL BattleRecorderButtonWork_Move_Return(BattleRecorderButtonWork *p_wk);
static BOOL BattleRecorderButtonWork_Move_ToMain(BattleRecorderButtonWork *p_wk);
static BOOL BattleRecorderButtonWork_Move_ToSub(BattleRecorderButtonWork *p_wk);
static BOOL BattleRecorderButtonWork_Move_TargetSlow(BattleRecorderButtonWork *p_wk);
static void BattleRecorderButton_SetPosition(BrBtn *p_wk, s16 x, s16 y);
static void BattleRecorderButton_GetPosition(const BrBtn *cp_work, s16 *p_x, s16 *p_y);
static void BattleRecorderButton_SetSoftPriority(BrBtn *p_wk, u8 priority);
static u8 BattleRecorderButton_GetSoftPriority(const BrBtn *cp_work);
static void BattleRecorderButton_SetBgPriority(BrBtn *p_wk, u8 priority);
static u8 BattleRecorderButton_GetBgPriority(const BrBtn *cp_work);
static void BattleRecorderButton_SetPalette(BrBtn *p_wk, u32 plt);

BrBtnSys *BattleRecorderButtonSystem_Init(int menuID, CellActorUnit *unit, BrRes *res, BrRecordInfo *recordInfo,
                                          BattleRecorderButtonRecovery *recovery, BrBallEffect *ballEffect,
                                          HeapID heapId) {
    BrBtnSys *p_wk;
    int i;

    // GFL_ASSERT written out: the game prints the names this code had before, for BATTLE_RECORDER_MENUID_MAX
    // (BR_MENUID_MAX)
    if (!(menuID < BATTLE_RECORDER_MENUID_MAX)) {
        GFL_DebugAssertFail("", 0, "menuID < BR_MENUID_MAX");
    }
    p_wk = GFL_HeapAllocate(heapId, sizeof(BrBtnSys), FALSE, "br_btn.c", 318);
    MI_CpuFill8(p_wk, 0, sizeof(BrBtnSys));
    p_wk->res = res;
    p_wk->unit = unit;
    p_wk->heapId = heapId;
    p_wk->recovery = recovery;
    p_wk->bmpoam = BmpOam_Init(heapId, unit);
    p_wk->que = PrintQueue_CreateDefault(heapId);
    p_wk->ballEffect = ballEffect;
    p_wk->isBusy = TRUE;
    {
        BattleRecorderButtonDataSetup setup;

        MI_CpuFill8(&setup, 0, sizeof(BattleRecorderButtonDataSetup));
        setup.recordInfo = recordInfo;
        p_wk->buttonData = BattleRecorderButtonData_Init(&setup, heapId);
    }

    if (menuID >= BATTLE_RECORDER_MENUID_MUSICAL_TOP) {
        p_wk->objID = BATTLE_RECORDER_RESOURCE_OBJ_MUSICAL_BUTTON_M;
    } else {
        p_wk->objID = BATTLE_RECORDER_RESOURCE_OBJ_BROWSE_BUTTON_M;
    }
    BattleRecorderResource_LoadOBJ(p_wk->res, p_wk->objID, heapId);
    BattleRecorderResource_LoadOBJ(p_wk->res, p_wk->objID + 1, heapId);

    p_wk->button_max = BattleRecorderButtonData_GetMaxNumber(p_wk->buttonData);
    {
        u32 size = sizeof(BattleRecorderButtonWork) * p_wk->button_max;

        p_wk->btn = GFL_HeapAllocate(heapId, size, FALSE, "br_btn.c", 358);
        MI_CpuFill8(p_wk->btn, 0, size);
    }
    p_wk->button_stack_max = BATTLE_RECORDER_BUTTON_SYSTEM_STACK_MAX;
    p_wk->button_stack = GFL_HeapAllocate(
        heapId, sizeof(BattleRecorderButtonWork) * BATTLE_RECORDER_BUTTON_SYSTEM_STACK_MAX, FALSE, "br_btn.c", 368);
    MI_CpuFill8(p_wk->button_stack, 0, sizeof(BattleRecorderButtonWork) * BATTLE_RECORDER_BUTTON_SYSTEM_STACK_MAX);
    p_wk->seq = BattleRecorderSequence_Init(p_wk, BattleRecorderButtonSystem_Sequence_Start, heapId);

    if (p_wk->recovery->stack_number != 0) {
        MsgData *msg = BattleRecorderResource_GetMessageData(res);

        for (i = 0; i < p_wk->recovery->stack_number; i++) {
            const BattleRecorderButtonData *cp_data = BattleRecorderButtonData_GetData(
                p_wk->buttonData, p_wk->recovery->stack[i].menuID, p_wk->recovery->stack[i].buttonID);
            StrBuf *str = BattleRecorderButtonData_CreateString(p_wk->buttonData, cp_data, msg, HEAPID_TAIL(heapId));
            BattleRecorderButtonWork btn;

            MI_CpuFill8(&btn, 0, sizeof(BattleRecorderButtonWork));
            BattleRecorderButtonWork_Init(&btn, cp_data, unit, p_wk->bmpoam, res, str, p_wk->objID, heapId);
            BattleRecorderButtonSystem_PushStack(p_wk, &btn, CLACT_SURFACE_MAIN);
            GFL_StrBufFree(str);
        }
        for (i = 0; i < p_wk->button_stack_number; i++) {
            BattleRecorderButtonWork_SetStackPosition(&p_wk->button_stack[p_wk->button_stack_number - i - 1], i);
        }
        BattleRecorderSequence_SetNext(p_wk->seq, BattleRecorderButtonSystem_Sequence_Unstack);
        p_wk->buttonType = BATTLE_RECORDER_BUTTON_TYPE_RETURN;
    } else {
        MsgData *msg = BattleRecorderResource_GetMessageData(res);

        p_wk->button_number = BattleRecorderButtonData_GetNumber(p_wk->buttonData, menuID);
        for (i = 0; i < p_wk->button_number; i++) {
            const BattleRecorderButtonData *cp_data = BattleRecorderButtonData_GetData(p_wk->buttonData, menuID, i);
            StrBuf *str = BattleRecorderButtonData_CreateString(p_wk->buttonData, cp_data, msg, HEAPID_TAIL(heapId));

            BattleRecorderButtonWork_Init(&p_wk->btn[i], cp_data, unit, p_wk->bmpoam, res, str, p_wk->objID, heapId);
            GFL_StrBufFree(str);
        }
        for (i = 0; i < p_wk->button_number; i++) {
            BattleRecorderButtonWork_SetPositionY(&p_wk->btn[i], 224);
        }
        BattleRecorderSequence_SetNext(p_wk->seq, BattleRecorderButtonSystem_Sequence_Open);
    }
    return p_wk;
}

void BattleRecorderButtonSystem_Exit(BrBtnSys *p_wk) {
    int i;

    BattleRecorderSequence_Exit(p_wk->seq);
    if (p_wk->text != NULL) {
        BattleRecorderText_Exit(p_wk->text, p_wk->res);
        p_wk->text = NULL;
    }
    for (i = 0; i < p_wk->button_stack_number; i++) {
        BattleRecorderButtonWork_Exit(&p_wk->button_stack[i]);
    }
    GFL_HeapFree(p_wk->button_stack);
    for (i = 0; i < p_wk->button_number; i++) {
        BattleRecorderButtonWork_Exit(&p_wk->btn[i]);
    }
    GFL_HeapFree(p_wk->btn);
    BattleRecorderResource_UnloadOBJ(p_wk->res, p_wk->objID);
    BattleRecorderResource_UnloadOBJ(p_wk->res, p_wk->objID + 1);
    BattleRecorderButtonData_Exit(p_wk->buttonData);
    BmpOam_Exit(p_wk->bmpoam);
    PrintQueue_Free(p_wk->que);
    GFL_HeapFree(p_wk);
}

void BattleRecorderButtonSystem_Main(BrBtnSys *p_wk) {
    BattleRecorderSequence_Main(p_wk->seq);
    PrintQueue_Main(p_wk->que);
    if (p_wk->text != NULL) {
        BattleRecorderText_Main(p_wk->text);
    }
}

u32 BattleRecorderButtonSystem_GetInput(const BrBtnSys *cp_work, u32 *p_data1, u32 *p_data2) {
    if (p_data1 != NULL) {
        *p_data1 = cp_work->data1;
    }
    if (p_data2 != NULL) {
        *p_data2 = cp_work->data2;
    }
    return cp_work->input;
}

BOOL BattleRecorderButtonSystem_IsBusy(const BrBtnSys *cp_work) {
    return cp_work->isBusy;
}

u32 BattleRecorderButtonSystem_GetExitResult(const BrBtnSys *cp_work) {
    return cp_work->exitResult;
}

static void BattleRecorderButtonSystem_PushStack(BrBtnSys *p_wk, const BattleRecorderButtonWork *cp_button,
                                                 u32 display) {
    int i;

    // GFL_ASSERT written out: the game prints the names this code had before, for button_stack_max (btn_stack_max),
    // button_stack_number (btn_stack_num)
    if (!(p_wk->button_stack_number < p_wk->button_stack_max)) {
        GFL_DebugAssertFail("", 0, "p_wk->btn_stack_num < p_wk->btn_stack_max");
    }
    BattleRecorderButtonWork_Copy(p_wk, &p_wk->button_stack[p_wk->button_stack_number], cp_button, display);
    p_wk->button_stack_number++;
    for (i = 0; i < p_wk->button_stack_number; i++) {
        BattleRecorderButtonWork_SetSoftPriority(&p_wk->button_stack[i], (p_wk->button_stack_number - i) * 2 + 1);
        BattleRecorderButtonWork_SetBgPriority(&p_wk->button_stack[i], 1);
    }
}

static BOOL BattleRecorderButtonSystem_PopStack(BrBtnSys *p_wk, BattleRecorderButtonWork *p_button) {
    if (p_wk->button_stack_number != 0) {
        p_wk->button_stack_number--;
        *p_button = p_wk->button_stack[p_wk->button_stack_number];
        MI_CpuFill8(&p_wk->button_stack[p_wk->button_stack_number], 0, sizeof(BattleRecorderButtonWork));
        return TRUE;
    }
    return FALSE;
}

static void BattleRecorderButtonSystem_LoadMenu(BrBtnSys *p_wk, u32 menuID, const BattleRecorderPoint *cp_position) {
    int i;
    MsgData *msg;

    for (i = 0; i < p_wk->button_max; i++) {
        BattleRecorderButtonWork_Exit(&p_wk->btn[i]);
    }

    msg = BattleRecorderResource_GetMessageData(p_wk->res);
    p_wk->button_number = BattleRecorderButtonData_GetNumber(p_wk->buttonData, menuID);
    for (i = 0; i < p_wk->button_number; i++) {
        const BattleRecorderButtonData *cp_data = BattleRecorderButtonData_GetData(p_wk->buttonData, menuID, i);
        StrBuf *str = BattleRecorderButtonData_CreateString(p_wk->buttonData, cp_data, msg, HEAPID_TAIL(p_wk->heapId));

        BattleRecorderButtonWork_Init(&p_wk->btn[i], cp_data, p_wk->unit, p_wk->bmpoam, p_wk->res, str, p_wk->objID,
                                      p_wk->heapId);
        GFL_StrBufFree(str);
        BattleRecorderButtonWork_SetSoftPriority(&p_wk->btn[i], 3);
        if (cp_position != NULL) {
            BattleRecorderButton_SetPosition(p_wk->btn[i].btn, cp_position->x, cp_position->y);
        }
    }
}

static void BattleRecorderButtonRecovery_Push(BattleRecorderButtonRecovery *p_wk, u16 menuID, u16 buttonID) {
    // GFL_ASSERT written out: the game prints the names this code had before, for
    // BATTLE_RECORDER_BUTTON_SYSTEM_STACK_MAX (BR_BTN_SYS_STACK_MAX), stack_number (stack_num)
    if (!(p_wk->stack_number < BATTLE_RECORDER_BUTTON_SYSTEM_STACK_MAX)) {
        GFL_DebugAssertFail("", 0, "p_wk->stack_num < BR_BTN_SYS_STACK_MAX");
    }
    p_wk->stack[p_wk->stack_number].menuID = menuID;
    p_wk->stack[p_wk->stack_number].buttonID = buttonID;
    p_wk->stack_number++;
}

static void BattleRecorderButtonRecovery_Pop(BattleRecorderButtonRecovery *p_wk) {
    if (p_wk->stack_number != 0) {
        p_wk->stack_number--;
    }
}

// Lights the buttons of the stack that can be pressed to return: the top one, or after a return the top two
enum {
    BATTLE_RECORDER_BUTTON_STACK_ACTIVE_TOP = 0,
    BATTLE_RECORDER_BUTTON_STACK_ACTIVE_TOP_TWO = 1,
};

static void BattleRecorderButtonSystem_SetStackPalette(BrBtnSys *p_wk, u32 mode) {
    int i;
    BOOL isActive;

    for (i = 0; i < p_wk->button_stack_number; i++) {
        switch (mode) {
        case BATTLE_RECORDER_BUTTON_STACK_ACTIVE_TOP:
            isActive = i == p_wk->button_stack_number - 1;
            break;
        case BATTLE_RECORDER_BUTTON_STACK_ACTIVE_TOP_TWO:
            isActive = i >= p_wk->button_stack_number - 2;
            break;
        }
        if (isActive) {
            BattleRecorderButtonWork_SetPalette(&p_wk->button_stack[i], 0);
        } else {
            BattleRecorderButtonWork_SetPalette(&p_wk->button_stack[i], 1);
        }
    }
}

static void BattleRecorderButtonSystem_Sequence_Start(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs) {
    BattleRecorderSequence_SetNext(p_seqwk, BattleRecorderButtonSystem_Sequence_Main);
}

static void BattleRecorderButtonSystem_Sequence_Main(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs) {
    BrBtnSys *p_wk = p_work_adrs;
    BOOL isTrg = FALSE;
    u32 x, y;
    int i;

    p_wk->input = BATTLE_RECORDER_BUTTON_INPUT_NONE;
    p_wk->isBusy = FALSE;

    if (GFL_HIDGetTouchPressedPoint(&x, &y)) {
        for (i = 0; i < p_wk->button_max; i++) {
            if (BattleRecorderButtonWork_GetTrg(&p_wk->btn[i], x, y)) {
                if (BattleRecorderButtonWork_GetParam(&p_wk->btn[i], BATTLE_RECORDER_BUTTON_PARAM_VALID)) {
                    if (p_wk->text != NULL) {
                        BattleRecorderText_Exit(p_wk->text, p_wk->res);
                        p_wk->text = NULL;
                    }
                    GFL_SndSEPlay(0x703);
                    p_wk->trgIdx = i;
                    isTrg = TRUE;
                    p_wk->trgPosition.x = x;
                    p_wk->trgPosition.y = y;
                    BattleRecorderBallEffect_Start(p_wk->ballEffect, BATTLE_RECORDER_BALL_EFFECT_TOUCH,
                                                   &p_wk->trgPosition);
                    BattleRecorderButtonWork_SetFollow(&p_wk->btn[p_wk->trgIdx], &p_wk->trgPosition);
                    p_wk->exitResult = BATTLE_RECORDER_RESULT_EXIT;
                } else {
                    u32 type =
                        BattleRecorderButtonWork_GetParam(&p_wk->btn[i], BATTLE_RECORDER_BUTTON_PARAM_UNVALID_TYPE);
                    u32 data =
                        BattleRecorderButtonWork_GetParam(&p_wk->btn[i], BATTLE_RECORDER_BUTTON_PARAM_UNVALID_DATA);

                    GFL_SndSEPlay(0x704);
                    if (type == BATTLE_RECORDER_BUTTON_INVALID_TYPE_INFO) {
                        p_wk->trgIdx = i;
                        BattleRecorderSequence_SetNext(p_seqwk, BattleRecorderButtonSystem_Sequence_Info);
                    }
                }
                break;
            }
        }
    }

    if (isTrg) {
        p_wk->isBusy = TRUE;
        p_wk->buttonType =
            BattleRecorderButtonWork_GetParam(&p_wk->btn[p_wk->trgIdx], BATTLE_RECORDER_BUTTON_PARAM_TYPE);
        p_wk->isValid = BattleRecorderButtonWork_GetParam(&p_wk->btn[p_wk->trgIdx], BATTLE_RECORDER_BUTTON_PARAM_VALID);
        p_wk->data1 = BattleRecorderButtonWork_GetParam(&p_wk->btn[p_wk->trgIdx], BATTLE_RECORDER_BUTTON_PARAM_DATA1);
        p_wk->data2 = BattleRecorderButtonWork_GetParam(&p_wk->btn[p_wk->trgIdx], BATTLE_RECORDER_BUTTON_PARAM_DATA2);
        for (i = 0; i < p_wk->button_number; i++) {
            if (i == p_wk->trgIdx) {
                BattleRecorderButtonWork_SetSoftPriority(&p_wk->btn[i], 1);
            } else {
                BattleRecorderButtonWork_SetSoftPriority(&p_wk->btn[i], 3);
            }
        }

        switch (p_wk->buttonType) {
        case BATTLE_RECORDER_BUTTON_TYPE_RETURN:
            BattleRecorderSequence_SetNext(p_seqwk, BattleRecorderButtonSystem_Sequence_Return);
            break;
        case BATTLE_RECORDER_BUTTON_TYPE_SELECT:
        case BATTLE_RECORDER_BUTTON_TYPE_MENU:
        case BATTLE_RECORDER_BUTTON_TYPE_CHANGE_DISPLAY:
            BattleRecorderSequence_SetNext(p_seqwk, BattleRecorderButtonSystem_Sequence_Hide);
            break;
        case BATTLE_RECORDER_BUTTON_TYPE_EXIT:
            BattleRecorderSequence_SetNext(p_seqwk, BattleRecorderButtonSystem_Sequence_Close);
            break;
        default:
            BattleRecorderSequence_SetNext(p_seqwk, BattleRecorderButtonSystem_Sequence_End);
            break;
        }
    }
}

enum {
    BATTLE_RECORDER_BUTTON_HIDE_STEP_MOVE_OTHERS = 0,
    BATTLE_RECORDER_BUTTON_HIDE_STEP_WAIT_MOVE = 1,
    BATTLE_RECORDER_BUTTON_HIDE_STEP_CHANGE = 2,
};

static void BattleRecorderButtonSystem_Sequence_Hide(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs) {
    BrBtnSys *p_wk = p_work_adrs;
    int i;

    switch (*p_sequence) {
    case BATTLE_RECORDER_BUTTON_HIDE_STEP_MOVE_OTHERS: {
        BattleRecorderPoint pos;

        for (i = 0; i < p_wk->button_number; i++) {
            if (p_wk->trgIdx != i) {
                BattleRecorderButtonWork_GetPosition(&p_wk->btn[p_wk->trgIdx], &pos);
                BattleRecorderButtonWork_StartMove(&p_wk->btn[i], BATTLE_RECORDER_BUTTON_MOVE_TARGET, &pos);
            }
        }
        *p_sequence = BATTLE_RECORDER_BUTTON_HIDE_STEP_WAIT_MOVE;
        break;
    }
    case BATTLE_RECORDER_BUTTON_HIDE_STEP_WAIT_MOVE: {
        BOOL isEnd = TRUE;

        for (i = 0; i < p_wk->button_number; i++) {
            isEnd &= BattleRecorderButtonWork_MainMove(&p_wk->btn[i]);
        }
        if (isEnd) {
            *p_sequence = BATTLE_RECORDER_BUTTON_HIDE_STEP_CHANGE;
        }
        break;
    }
    case BATTLE_RECORDER_BUTTON_HIDE_STEP_CHANGE:
        // Both branches start the same sequence
        if (p_wk->buttonType == BATTLE_RECORDER_BUTTON_TYPE_CHANGE_DISPLAY) {
            BattleRecorderSequence_SetNext(p_seqwk, BattleRecorderButtonSystem_Sequence_Change);
            return;
        } else {
            BattleRecorderSequence_SetNext(p_seqwk, BattleRecorderButtonSystem_Sequence_Change);
        }
        break;
    }
}

static void BattleRecorderButtonSystem_Sequence_Change(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs) {
    BrBtnSys *p_wk = p_work_adrs;
    int i;

    if (p_wk->buttonType <= BATTLE_RECORDER_BUTTON_TYPE_MENU) {
        BattleRecorderPoint pos;
        u32 nextMenuID = p_wk->data1;

        BattleRecorderButtonWork_GetPosition(&p_wk->btn[p_wk->trgIdx], &pos);
        BattleRecorderButtonSystem_PushStack(p_wk, &p_wk->btn[p_wk->trgIdx], CLACT_SURFACE_SUB);
        BattleRecorderButtonRecovery_Push(
            p_wk->recovery,
            BattleRecorderButtonWork_GetParam(&p_wk->btn[p_wk->trgIdx], BATTLE_RECORDER_BUTTON_PARAM_MENUID),
            p_wk->trgIdx);
        MI_CpuFill8(&p_wk->btn[p_wk->trgIdx], 0, sizeof(BattleRecorderButtonWork));
        pos.y = -32;
        BattleRecorderButtonSystem_LoadMenu(p_wk, nextMenuID, &pos);
        BattleRecorderSequence_SetNext(p_seqwk, BattleRecorderButtonSystem_Sequence_Stack);
    } else if (p_wk->buttonType == BATTLE_RECORDER_BUTTON_TYPE_RETURN) {
        BattleRecorderButtonWork btn;

        BattleRecorderButtonRecovery_Pop(p_wk->recovery);
        if (BattleRecorderButtonSystem_PopStack(p_wk, &btn)) {
            u32 menuID = BattleRecorderButtonWork_GetParam(&btn, BATTLE_RECORDER_BUTTON_PARAM_MENUID);
            BattleRecorderPoint pos;
            u32 y;

            GFL_ASSERT(btn.is_use);
            pos.x = BattleRecorderButtonData_GetParam(btn.data, BATTLE_RECORDER_BUTTON_DATA_PARAM_X);
            pos.y = BattleRecorderButtonData_GetParam(btn.data, BATTLE_RECORDER_BUTTON_DATA_PARAM_Y);
            BattleRecorderButtonSystem_LoadMenu(p_wk, menuID, &pos);

            y = BattleRecorderButtonData_GetParam(btn.data, BATTLE_RECORDER_BUTTON_DATA_PARAM_Y);
            for (i = 0; i < p_wk->button_number; i++) {
                if (y == BattleRecorderButtonData_GetParam(p_wk->btn[i].data, BATTLE_RECORDER_BUTTON_DATA_PARAM_Y)) {
                    BattleRecorderButtonWork_SetSoftPriority(&p_wk->btn[i], 1);
                }
            }
            BattleRecorderButtonWork_Exit(&btn);
            BattleRecorderSequence_SetNext(p_seqwk, BattleRecorderButtonSystem_Sequence_Show);
        }
    } else {
        BattleRecorderButtonSystem_PushStack(p_wk, &p_wk->btn[p_wk->trgIdx], CLACT_SURFACE_SUB);
        BattleRecorderButtonRecovery_Push(
            p_wk->recovery,
            BattleRecorderButtonWork_GetParam(&p_wk->btn[p_wk->trgIdx], BATTLE_RECORDER_BUTTON_PARAM_MENUID),
            p_wk->trgIdx);
        MI_CpuFill8(&p_wk->btn[p_wk->trgIdx], 0, sizeof(BattleRecorderButtonWork));
        for (i = 0; i < p_wk->button_number; i++) {
            BattleRecorderButtonWork_Exit(&p_wk->btn[i]);
        }
        BattleRecorderSequence_SetNext(p_seqwk, BattleRecorderButtonSystem_Sequence_Stack);
    }
}

enum {
    BATTLE_RECORDER_BUTTON_SHOW_STEP_MOVE_TO_MENU = 0,
    BATTLE_RECORDER_BUTTON_SHOW_STEP_WAIT_MOVE = 1,
    BATTLE_RECORDER_BUTTON_SHOW_STEP_NEXT = 2,
};

static void BattleRecorderButtonSystem_Sequence_Show(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs) {
    BrBtnSys *p_wk = p_work_adrs;
    int i;

    switch (*p_sequence) {
    case BATTLE_RECORDER_BUTTON_SHOW_STEP_MOVE_TO_MENU:
        for (i = 0; i < p_wk->button_number; i++) {
            BattleRecorderButtonWork_StartMove(&p_wk->btn[i], BATTLE_RECORDER_BUTTON_MOVE_RETURN, NULL);
        }
        *p_sequence = BATTLE_RECORDER_BUTTON_SHOW_STEP_WAIT_MOVE;
        break;
    case BATTLE_RECORDER_BUTTON_SHOW_STEP_WAIT_MOVE: {
        BOOL isEnd = TRUE;

        for (i = 0; i < p_wk->button_number; i++) {
            isEnd &= BattleRecorderButtonWork_MainMove(&p_wk->btn[i]);
        }
        if (isEnd) {
            *p_sequence = BATTLE_RECORDER_BUTTON_SHOW_STEP_NEXT;
        }
        break;
    }
    case BATTLE_RECORDER_BUTTON_SHOW_STEP_NEXT:
        switch (p_wk->buttonType) {
        case BATTLE_RECORDER_BUTTON_TYPE_SELECT:
        case BATTLE_RECORDER_BUTTON_TYPE_MENU:
            BattleRecorderSequence_SetNext(p_seqwk, BattleRecorderButtonSystem_Sequence_End);
            break;
        case BATTLE_RECORDER_BUTTON_TYPE_CHANGE_DISPLAY:
            BattleRecorderSequence_SetNext(p_seqwk, BattleRecorderButtonSystem_Sequence_Stack);
            break;
        default:
            BattleRecorderSequence_SetNext(p_seqwk, BattleRecorderButtonSystem_Sequence_End);
            break;
        }
        break;
    }
}

enum {
    BATTLE_RECORDER_BUTTON_RETURN_STEP_MOVE_OFFSCREEN = 0,
    BATTLE_RECORDER_BUTTON_RETURN_STEP_WAIT_MOVE = 1,
    BATTLE_RECORDER_BUTTON_RETURN_STEP_UNSTACK = 2,
};

static void BattleRecorderButtonSystem_Sequence_Return(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs) {
    BrBtnSys *p_wk = p_work_adrs;
    int i;

    switch (*p_sequence) {
    case BATTLE_RECORDER_BUTTON_RETURN_STEP_MOVE_OFFSCREEN:
        for (i = 0; i < p_wk->button_number; i++) {
            BattleRecorderPoint pos;

            BattleRecorderButtonWork_GetPosition(&p_wk->btn[i], &pos);
            pos.y = 224;
            BattleRecorderButtonWork_StartMove(&p_wk->btn[i], BATTLE_RECORDER_BUTTON_MOVE_TARGET_SLOW, &pos);
        }
        *p_sequence = BATTLE_RECORDER_BUTTON_RETURN_STEP_WAIT_MOVE;
        break;
    case BATTLE_RECORDER_BUTTON_RETURN_STEP_WAIT_MOVE: {
        BOOL isEnd = TRUE;

        for (i = 0; i < p_wk->button_number; i++) {
            isEnd &= BattleRecorderButtonWork_MainMove(&p_wk->btn[i]);
        }
        if (isEnd) {
            *p_sequence = BATTLE_RECORDER_BUTTON_RETURN_STEP_UNSTACK;
        }
        break;
    }
    case BATTLE_RECORDER_BUTTON_RETURN_STEP_UNSTACK:
        BattleRecorderSequence_SetNext(p_seqwk, BattleRecorderButtonSystem_Sequence_Unstack);
        break;
    }
}

enum {
    BATTLE_RECORDER_BUTTON_STACK_STEP_MOVE_STACK = 0,
    BATTLE_RECORDER_BUTTON_STACK_STEP_WAIT_MOVE = 1,
    BATTLE_RECORDER_BUTTON_STACK_STEP_PRINT_PROMPT = 2,
    BATTLE_RECORDER_BUTTON_STACK_STEP_NEXT = 3,
};

static void BattleRecorderButtonSystem_Sequence_Stack(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs) {
    BrBtnSys *p_wk = p_work_adrs;
    int i;

    switch (*p_sequence) {
    case BATTLE_RECORDER_BUTTON_STACK_STEP_MOVE_STACK:
        for (i = 0; i < p_wk->button_stack_number; i++) {
            if (i == p_wk->button_stack_number - 1) {
                BattleRecorderButtonWork_StartMove(&p_wk->button_stack[i], BATTLE_RECORDER_BUTTON_MOVE_TO_MAIN,
                                                   &sc_stack_position[0]);
            } else {
                BattleRecorderButtonWork_StartMove(&p_wk->button_stack[i], BATTLE_RECORDER_BUTTON_MOVE_TARGET_SLOW,
                                                   &sc_stack_position[p_wk->button_stack_number - i - 1]);
            }
        }
        *p_sequence = BATTLE_RECORDER_BUTTON_STACK_STEP_WAIT_MOVE;
        break;
    case BATTLE_RECORDER_BUTTON_STACK_STEP_WAIT_MOVE: {
        BOOL isEnd = TRUE;

        for (i = 0; i < p_wk->button_stack_number; i++) {
            isEnd &= BattleRecorderButtonWork_MainMove(&p_wk->button_stack[i]);
        }
        if (isEnd) {
            BattleRecorderButtonSystem_SetStackPalette(p_wk, BATTLE_RECORDER_BUTTON_STACK_ACTIVE_TOP);
            *p_sequence = BATTLE_RECORDER_BUTTON_STACK_STEP_PRINT_PROMPT;
        }
        break;
    }
    case BATTLE_RECORDER_BUTTON_STACK_STEP_PRINT_PROMPT: {
        BattleRecorderButtonWork *p_top = &p_wk->button_stack[p_wk->button_stack_number - 1];
        u32 type = BattleRecorderButtonWork_GetParam(p_top, BATTLE_RECORDER_BUTTON_PARAM_TYPE);
        u16 messageID = BattleRecorderButtonWork_GetParam(p_top, BATTLE_RECORDER_BUTTON_PARAM_DATA2);

        if (type == BATTLE_RECORDER_BUTTON_TYPE_MENU) {
            if (p_wk->text == NULL) {
                p_wk->text = BattleRecorderText_Init(p_wk->res, p_wk->que, p_wk->heapId);
            }
            BattleRecorderText_Print(p_wk->text, p_wk->res, messageID);
        }
        *p_sequence = BATTLE_RECORDER_BUTTON_STACK_STEP_NEXT;
        break;
    }
    case BATTLE_RECORDER_BUTTON_STACK_STEP_NEXT:
        switch (p_wk->buttonType) {
        case BATTLE_RECORDER_BUTTON_TYPE_SELECT:
        case BATTLE_RECORDER_BUTTON_TYPE_MENU:
            BattleRecorderSequence_SetNext(p_seqwk, BattleRecorderButtonSystem_Sequence_Show);
            break;
        default:
            BattleRecorderSequence_SetNext(p_seqwk, BattleRecorderButtonSystem_Sequence_End);
        }
        break;
    }
}

enum {
    BATTLE_RECORDER_BUTTON_UNSTACK_STEP_MOVE_STACK = 0,
    BATTLE_RECORDER_BUTTON_UNSTACK_STEP_WAIT_MOVE = 1,
    BATTLE_RECORDER_BUTTON_UNSTACK_STEP_CHANGE = 2,
};

static void BattleRecorderButtonSystem_Sequence_Unstack(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs) {
    BrBtnSys *p_wk = p_work_adrs;
    int i;

    switch (*p_sequence) {
    case BATTLE_RECORDER_BUTTON_UNSTACK_STEP_MOVE_STACK:
        for (i = 0; i < p_wk->button_stack_number; i++) {
            if (i == p_wk->button_stack_number - 1) {
                BattleRecorderPoint pos;

                pos.x =
                    BattleRecorderButtonData_GetParam(p_wk->button_stack[i].data, BATTLE_RECORDER_BUTTON_DATA_PARAM_X);
                pos.y =
                    BattleRecorderButtonData_GetParam(p_wk->button_stack[i].data, BATTLE_RECORDER_BUTTON_DATA_PARAM_Y);
                BattleRecorderButtonWork_StartMove(&p_wk->button_stack[i], BATTLE_RECORDER_BUTTON_MOVE_TO_SUB, &pos);
                BattleRecorderButtonWork_SetSoftPriority(&p_wk->button_stack[i], 1);
            } else {
                BattleRecorderButtonWork_StartMove(&p_wk->button_stack[i], BATTLE_RECORDER_BUTTON_MOVE_TARGET_SLOW,
                                                   &sc_stack_position[p_wk->button_stack_number - i - 2]);
            }
        }
        for (i = 0; i < p_wk->button_number; i++) {
            BattleRecorderButtonWork_SetSoftPriority(&p_wk->btn[i], 3);
        }
        *p_sequence = BATTLE_RECORDER_BUTTON_UNSTACK_STEP_WAIT_MOVE;
        break;
    case BATTLE_RECORDER_BUTTON_UNSTACK_STEP_WAIT_MOVE: {
        BOOL isEnd = TRUE;

        for (i = 0; i < p_wk->button_stack_number; i++) {
            isEnd &= BattleRecorderButtonWork_MainMove(&p_wk->button_stack[i]);
        }
        if (isEnd) {
            BattleRecorderButtonSystem_SetStackPalette(p_wk, BATTLE_RECORDER_BUTTON_STACK_ACTIVE_TOP_TWO);
            *p_sequence = BATTLE_RECORDER_BUTTON_UNSTACK_STEP_CHANGE;
        }
        break;
    }
    case BATTLE_RECORDER_BUTTON_UNSTACK_STEP_CHANGE:
        BattleRecorderSequence_SetNext(p_seqwk, BattleRecorderButtonSystem_Sequence_Change);
        break;
    }
}

enum {
    BATTLE_RECORDER_BUTTON_END_STEP_REPORT_INPUT = 0,
};

static void BattleRecorderButtonSystem_Sequence_End(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs) {
    BrBtnSys *p_wk = p_work_adrs;

    switch (*p_sequence) {
    case BATTLE_RECORDER_BUTTON_END_STEP_REPORT_INPUT:
        if (p_wk->isValid) {
            switch (p_wk->buttonType) {
            case BATTLE_RECORDER_BUTTON_TYPE_SELECT:
            case BATTLE_RECORDER_BUTTON_TYPE_MENU:
            case BATTLE_RECORDER_BUTTON_TYPE_RETURN:
                break;
            case BATTLE_RECORDER_BUTTON_TYPE_EXIT:
                p_wk->input = BATTLE_RECORDER_BUTTON_INPUT_EXIT;
                break;
            case BATTLE_RECORDER_BUTTON_TYPE_CHANGE_DISPLAY:
                p_wk->input = BATTLE_RECORDER_BUTTON_INPUT_SELECT;
                break;
            }
        }
        BattleRecorderSequence_SetNext(p_seqwk, BattleRecorderButtonSystem_Sequence_Main);
        break;
    }
}

enum {
    BATTLE_RECORDER_BUTTON_INFO_STEP_PRINT = 0,
    BATTLE_RECORDER_BUTTON_INFO_STEP_WAIT_FRAME = 1,
    BATTLE_RECORDER_BUTTON_INFO_STEP_RETURN_TO_INPUT = 2,
};

static void BattleRecorderButtonSystem_Sequence_Info(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs) {
    BrBtnSys *p_wk = p_work_adrs;

    switch (*p_sequence) {
    case BATTLE_RECORDER_BUTTON_INFO_STEP_PRINT: {
        u32 messageID =
            BattleRecorderButtonWork_GetParam(&p_wk->btn[p_wk->trgIdx], BATTLE_RECORDER_BUTTON_PARAM_UNVALID_DATA);

        if (p_wk->text == NULL) {
            p_wk->text = BattleRecorderText_Init(p_wk->res, p_wk->que, p_wk->heapId);
        }
        BattleRecorderText_Print(p_wk->text, p_wk->res, messageID);
        *p_sequence = BATTLE_RECORDER_BUTTON_INFO_STEP_WAIT_FRAME;
        break;
    }
    case BATTLE_RECORDER_BUTTON_INFO_STEP_WAIT_FRAME:
        *p_sequence = BATTLE_RECORDER_BUTTON_INFO_STEP_RETURN_TO_INPUT;
        break;
    case BATTLE_RECORDER_BUTTON_INFO_STEP_RETURN_TO_INPUT:
        BattleRecorderSequence_SetNext(p_seqwk, BattleRecorderButtonSystem_Sequence_Main);
        break;
    }
}

enum {
    BATTLE_RECORDER_BUTTON_OPEN_STEP_MOVE_IN = 0,
    BATTLE_RECORDER_BUTTON_OPEN_STEP_WAIT_MOVE = 1,
    BATTLE_RECORDER_BUTTON_OPEN_STEP_START = 2,
};

static void BattleRecorderButtonSystem_Sequence_Open(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs) {
    BrBtnSys *p_wk = p_work_adrs;
    int i;

    switch (*p_sequence) {
    case BATTLE_RECORDER_BUTTON_OPEN_STEP_MOVE_IN:
        for (i = 0; i < p_wk->button_number; i++) {
            BattleRecorderPoint pos;

            pos.x = BattleRecorderButtonWork_GetParam(&p_wk->btn[i], BATTLE_RECORDER_BUTTON_PARAM_X);
            pos.y = BattleRecorderButtonWork_GetParam(&p_wk->btn[i], BATTLE_RECORDER_BUTTON_PARAM_Y);
            BattleRecorderButtonWork_StartMove(&p_wk->btn[i], BATTLE_RECORDER_BUTTON_MOVE_TARGET_SLOW, &pos);
        }
        *p_sequence = BATTLE_RECORDER_BUTTON_OPEN_STEP_WAIT_MOVE;
        break;
    case BATTLE_RECORDER_BUTTON_OPEN_STEP_WAIT_MOVE: {
        BOOL isEnd = TRUE;

        for (i = 0; i < p_wk->button_number; i++) {
            isEnd &= BattleRecorderButtonWork_MainMove(&p_wk->btn[i]);
        }
        if (isEnd) {
            *p_sequence = BATTLE_RECORDER_BUTTON_OPEN_STEP_START;
        }
        break;
    }
    case BATTLE_RECORDER_BUTTON_OPEN_STEP_START:
        BattleRecorderSequence_SetNext(p_seqwk, BattleRecorderButtonSystem_Sequence_Start);
        break;
    }
}

enum {
    BATTLE_RECORDER_BUTTON_CLOSE_STEP_MOVE_OUT = 0,
    BATTLE_RECORDER_BUTTON_CLOSE_STEP_WAIT_MOVE = 1,
    BATTLE_RECORDER_BUTTON_CLOSE_STEP_END = 2,
};

static void BattleRecorderButtonSystem_Sequence_Close(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs) {
    BrBtnSys *p_wk = p_work_adrs;
    int i;

    switch (*p_sequence) {
    case BATTLE_RECORDER_BUTTON_CLOSE_STEP_MOVE_OUT:
        for (i = 0; i < p_wk->button_number; i++) {
            BattleRecorderPoint pos;

            BattleRecorderButtonWork_GetPosition(&p_wk->btn[i], &pos);
            pos.y = 224;
            BattleRecorderButtonWork_StartMove(&p_wk->btn[i], BATTLE_RECORDER_BUTTON_MOVE_TARGET_SLOW, &pos);
        }
        *p_sequence = BATTLE_RECORDER_BUTTON_CLOSE_STEP_WAIT_MOVE;
        break;
    case BATTLE_RECORDER_BUTTON_CLOSE_STEP_WAIT_MOVE: {
        BOOL isEnd = TRUE;

        for (i = 0; i < p_wk->button_number; i++) {
            isEnd &= BattleRecorderButtonWork_MainMove(&p_wk->btn[i]);
        }
        if (isEnd) {
            *p_sequence = BATTLE_RECORDER_BUTTON_CLOSE_STEP_END;
        }
        break;
    }
    case BATTLE_RECORDER_BUTTON_CLOSE_STEP_END:
        BattleRecorderSequence_SetNext(p_seqwk, BattleRecorderButtonSystem_Sequence_End);
        break;
    }
}

static void BattleRecorderButtonWork_Init(BattleRecorderButtonWork *p_wk, const BattleRecorderButtonData *cp_data,
                                          CellActorUnit *unit, BmpOamSys *bmpoam, BrRes *res, const StrBuf *str,
                                          u32 objID, HeapID heapId) {
    GFL_ASSERT(p_wk->is_use == FALSE);
    MI_CpuFill8(p_wk, 0, sizeof(BattleRecorderButtonWork));
    p_wk->is_use = TRUE;
    p_wk->display = CLACT_SURFACE_SUB;
    p_wk->data = cp_data;
    p_wk->objID = objID;
    p_wk->res = res;
    p_wk->heapId = heapId;
    p_wk->unit = unit;
    p_wk->bmpoam = bmpoam;
    p_wk->str = GFL_StrBufClone(str, heapId);
    {
        ClActorSetup setup;
        BattleRecorderResourceObjData obj;

        MI_CpuFill8(&setup, 0, sizeof(ClActorSetup));
        setup.x = BattleRecorderButtonData_GetParam(p_wk->data, BATTLE_RECORDER_BUTTON_DATA_PARAM_X);
        setup.y = BattleRecorderButtonData_GetParam(p_wk->data, BATTLE_RECORDER_BUTTON_DATA_PARAM_Y);
        setup.sequence = BattleRecorderButtonData_GetParam(p_wk->data, BATTLE_RECORDER_BUTTON_DATA_PARAM_ANMSEQ);
        setup.priority = 1;
        BattleRecorderResource_GetObjData(res, p_wk->objID + 1, &obj);
        p_wk->btn = BattleRecorderButton_Init(&setup, p_wk->str, 160, p_wk->display, unit, bmpoam,
                                              BattleRecorderResource_GetFont(res), &obj, HEAPID_TAIL(heapId));
    }
}

static void BattleRecorderButtonWork_Exit(BattleRecorderButtonWork *p_wk) {
    if (p_wk->is_use) {
        GFL_StrBufFree(p_wk->str);
        BattleRecorderButton_Exit(p_wk->btn);
        MI_CpuFill8(p_wk, 0, sizeof(BattleRecorderButtonWork));
    }
}

static BOOL BattleRecorderButtonWork_GetTrg(const BattleRecorderButtonWork *cp_work, u32 x, u32 y) {
    if (cp_work->is_use) {
        return BattleRecorderButton_GetHit(cp_work->btn, x, y);
    }
    return FALSE;
}

static void BattleRecorderButtonWork_StartMove(BattleRecorderButtonWork *p_wk, u32 type,
                                               const BattleRecorderPoint *cp_position) {
    p_wk->seq = 0;
    if (cp_position != NULL) {
        p_wk->target = *cp_position;
    }
    switch (type) {
    case BATTLE_RECORDER_BUTTON_MOVE_TARGET:
        p_wk->moveFunction = BattleRecorderButtonWork_Move_Target;
        break;
    case BATTLE_RECORDER_BUTTON_MOVE_RETURN:
        p_wk->moveFunction = BattleRecorderButtonWork_Move_Return;
        break;
    case BATTLE_RECORDER_BUTTON_MOVE_TO_MAIN:
        p_wk->moveFunction = BattleRecorderButtonWork_Move_ToMain;
        break;
    case BATTLE_RECORDER_BUTTON_MOVE_TO_SUB:
        p_wk->moveFunction = BattleRecorderButtonWork_Move_ToSub;
        break;
    case BATTLE_RECORDER_BUTTON_MOVE_TARGET_SLOW:
        p_wk->moveFunction = BattleRecorderButtonWork_Move_TargetSlow;
        break;
    }
}

static BOOL BattleRecorderButtonWork_MainMove(BattleRecorderButtonWork *p_wk) {
    if (p_wk->moveFunction != NULL) {
        BOOL ret = p_wk->moveFunction(p_wk);

        if (ret) {
            p_wk->moveFunction = NULL;
        }
        if (p_wk->follow != NULL) {
            s16 x, y;

            BattleRecorderButton_GetPosition(p_wk->btn, &x, &y);
            p_wk->follow->x = x + 80;
            p_wk->follow->y = y;
        }
        return ret;
    }
    return TRUE;
}

static void BattleRecorderButtonWork_ChangeDisplay(BattleRecorderButtonWork *p_wk, u32 display) {
    if (p_wk->display != display) {
        s16 x, y;
        u8 softPriority, bgPriority;
        s32 ofs;
        ClActorSetup setup;
        BattleRecorderResourceObjData obj;
        Font *font;

        p_wk->display = display;
        BattleRecorderButton_GetPosition(p_wk->btn, &x, &y);
        softPriority = BattleRecorderButton_GetSoftPriority(p_wk->btn);
        bgPriority = BattleRecorderButton_GetBgPriority(p_wk->btn);
        BattleRecorderButton_Exit(p_wk->btn);
        p_wk->follow = NULL;

        if (display == CLACT_SURFACE_MAIN) {
            ofs = 512;
        } else {
            ofs = -512;
        }
        MI_CpuFill8(&setup, 0, sizeof(ClActorSetup));
        setup.x = x;
        setup.y = y + ofs;
        setup.sequence = BattleRecorderButtonData_GetParam(p_wk->data, BATTLE_RECORDER_BUTTON_DATA_PARAM_ANMSEQ);
        setup.priority = softPriority;
        setup.bgPriority = bgPriority;
        BattleRecorderResource_GetObjData(p_wk->res, p_wk->objID + display, &obj);
        font = BattleRecorderResource_GetFont(p_wk->res);
        // The message data and the label's message ID are read and left unused: the label is kept
        BattleRecorderResource_GetMessageData(p_wk->res);
        BattleRecorderButtonData_GetParam(p_wk->data, BATTLE_RECORDER_BUTTON_DATA_PARAM_MSGID);
        p_wk->btn = BattleRecorderButton_Init(&setup, p_wk->str, 160, display, p_wk->unit, p_wk->bmpoam, font, &obj,
                                              p_wk->heapId);
    }
}

static void BattleRecorderButtonWork_Copy(const BrBtnSys *cp_system, BattleRecorderButtonWork *p_dst,
                                          const BattleRecorderButtonWork *cp_src, u32 display) {
    GFL_ASSERT(p_dst->is_use == FALSE);
    GFL_ASSERT(cp_src->is_use == TRUE);
    *p_dst = *cp_src;
    if (cp_src->display != display) {
        BattleRecorderButtonWork_ChangeDisplay(p_dst, display);
    }
}

static void BattleRecorderButtonWork_SetStackPosition(BattleRecorderButtonWork *p_wk, u16 idx) {
    s16 x = BattleRecorderButtonData_GetParam(p_wk->data, BATTLE_RECORDER_BUTTON_DATA_PARAM_X);

    BattleRecorderButton_SetPosition(p_wk->btn, x, 169 - idx * 16);
}

static void BattleRecorderButtonWork_GetPosition(const BattleRecorderButtonWork *cp_work,
                                                 BattleRecorderPoint *p_position) {
    s16 x, y;

    BattleRecorderButton_GetPosition(cp_work->btn, &x, &y);
    p_position->x = x;
    p_position->y = y;
}

static void BattleRecorderButtonWork_SetPositionY(BattleRecorderButtonWork *p_wk, s16 y) {
    s16 x = BattleRecorderButtonData_GetParam(p_wk->data, BATTLE_RECORDER_BUTTON_DATA_PARAM_X);

    BattleRecorderButton_SetPosition(p_wk->btn, x, y);
}

static u32 BattleRecorderButtonWork_GetParam(const BattleRecorderButtonWork *cp_work, u32 paramID) {
    u32 ret;

    switch (paramID) {
    case BATTLE_RECORDER_BUTTON_PARAM_TYPE:
        ret = BattleRecorderButtonData_GetParam(cp_work->data, BATTLE_RECORDER_BUTTON_DATA_PARAM_TYPE);
        break;
    case BATTLE_RECORDER_BUTTON_PARAM_DATA1:
        ret = BattleRecorderButtonData_GetParam(cp_work->data, BATTLE_RECORDER_BUTTON_DATA_PARAM_DATA1);
        break;
    case BATTLE_RECORDER_BUTTON_PARAM_DATA2:
        ret = BattleRecorderButtonData_GetParam(cp_work->data, BATTLE_RECORDER_BUTTON_DATA_PARAM_DATA2);
        break;
    case BATTLE_RECORDER_BUTTON_PARAM_UNVALID_TYPE:
        ret = BattleRecorderButtonData_GetParam(cp_work->data, BATTLE_RECORDER_BUTTON_DATA_PARAM_UNVALID_TYPE);
        break;
    case BATTLE_RECORDER_BUTTON_PARAM_UNVALID_DATA:
        ret = BattleRecorderButtonData_GetParam(cp_work->data, BATTLE_RECORDER_BUTTON_DATA_PARAM_UNVALID_DATA);
        break;
    case BATTLE_RECORDER_BUTTON_PARAM_VALID:
        ret = BattleRecorderButtonData_GetParam(cp_work->data, BATTLE_RECORDER_BUTTON_DATA_PARAM_VALID);
        break;
    case BATTLE_RECORDER_BUTTON_PARAM_MENUID:
        ret = BattleRecorderButtonData_GetParam(cp_work->data, BATTLE_RECORDER_BUTTON_DATA_PARAM_MENUID);
        break;
    case BATTLE_RECORDER_BUTTON_PARAM_VALID_TYPE:
        ret = BattleRecorderButtonData_GetParam(cp_work->data, BATTLE_RECORDER_BUTTON_DATA_PARAM_VALID_TYPE);
        break;
    case BATTLE_RECORDER_BUTTON_PARAM_X:
        ret = BattleRecorderButtonData_GetParam(cp_work->data, BATTLE_RECORDER_BUTTON_DATA_PARAM_X);
        break;
    case BATTLE_RECORDER_BUTTON_PARAM_Y:
        ret = BattleRecorderButtonData_GetParam(cp_work->data, BATTLE_RECORDER_BUTTON_DATA_PARAM_Y);
        break;
    default:
        GFL_ASSERT(0);
        ret = 0;
    }
    return ret;
}

static void BattleRecorderButtonWork_SetSoftPriority(BattleRecorderButtonWork *p_wk, u16 priority) {
    BattleRecorderButton_SetSoftPriority(p_wk->btn, priority);
}

static void BattleRecorderButtonWork_SetBgPriority(BattleRecorderButtonWork *p_wk, u32 priority) {
    BattleRecorderButton_SetBgPriority(p_wk->btn, priority);
}

static void BattleRecorderButtonWork_SetPalette(BattleRecorderButtonWork *p_wk, u32 plt) {
    BattleRecorderButton_SetPalette(p_wk->btn, plt);
}

static void BattleRecorderButtonWork_SetFollow(BattleRecorderButtonWork *p_wk, BattleRecorderPoint *p_position) {
    p_wk->follow = p_position;
}

enum {
    BATTLE_RECORDER_BUTTON_TARGET_STEP_SETUP = 0,
    BATTLE_RECORDER_BUTTON_TARGET_STEP_MOVE = 1,
    BATTLE_RECORDER_BUTTON_TARGET_STEP_END = 2,
};

static BOOL BattleRecorderButtonWork_Move_Target(BattleRecorderButtonWork *p_wk) {
    switch (p_wk->seq) {
    case BATTLE_RECORDER_BUTTON_TARGET_STEP_SETUP: {
        BattleRecorderPoint pos;

        BattleRecorderButtonWork_GetPosition(p_wk, &pos);
        p_wk->start = pos.y;
        p_wk->end = p_wk->target.y;
        p_wk->count = 0;
        p_wk->max = 10;
        p_wk->seq = BATTLE_RECORDER_BUTTON_TARGET_STEP_MOVE;
        break;
    }
    case BATTLE_RECORDER_BUTTON_TARGET_STEP_MOVE: {
        s16 y = p_wk->start + (p_wk->end - p_wk->start) * p_wk->count / p_wk->max;
        s16 x;

        BattleRecorderButton_GetPosition(p_wk->btn, &x, NULL);
        BattleRecorderButton_SetPosition(p_wk->btn, x, y);
        if (p_wk->count++ >= p_wk->max) {
            p_wk->seq = BATTLE_RECORDER_BUTTON_TARGET_STEP_END;
        }
        break;
    }
    case BATTLE_RECORDER_BUTTON_TARGET_STEP_END:
        return TRUE;
    }
    return FALSE;
}

enum {
    BATTLE_RECORDER_BUTTON_MOVE_RETURN_STEP_SETUP = 0,
    BATTLE_RECORDER_BUTTON_MOVE_RETURN_STEP_MOVE = 1,
    BATTLE_RECORDER_BUTTON_MOVE_RETURN_STEP_END = 2,
};

static BOOL BattleRecorderButtonWork_Move_Return(BattleRecorderButtonWork *p_wk) {
    switch (p_wk->seq) {
    case BATTLE_RECORDER_BUTTON_MOVE_RETURN_STEP_SETUP: {
        BattleRecorderPoint pos;
        s16 end;

        BattleRecorderButtonWork_GetPosition(p_wk, &pos);
        end = BattleRecorderButtonData_GetParam(p_wk->data, BATTLE_RECORDER_BUTTON_DATA_PARAM_Y);
        p_wk->start = pos.y;
        p_wk->end = end;
        p_wk->count = 0;
        p_wk->max = 16;
        p_wk->seq = BATTLE_RECORDER_BUTTON_MOVE_RETURN_STEP_MOVE;
        break;
    }
    case BATTLE_RECORDER_BUTTON_MOVE_RETURN_STEP_MOVE: {
        s16 y = p_wk->start + (p_wk->end - p_wk->start) * p_wk->count / p_wk->max;
        s16 x;

        BattleRecorderButton_GetPosition(p_wk->btn, &x, NULL);
        BattleRecorderButton_SetPosition(p_wk->btn, x, y);
        if (p_wk->count++ >= p_wk->max) {
            p_wk->seq = BATTLE_RECORDER_BUTTON_MOVE_RETURN_STEP_END;
        }
        break;
    }
    case BATTLE_RECORDER_BUTTON_MOVE_RETURN_STEP_END:
        return TRUE;
    }
    return FALSE;
}

enum {
    BATTLE_RECORDER_BUTTON_TO_MAIN_STEP_SETUP_OFFSCREEN = 0,
    BATTLE_RECORDER_BUTTON_TO_MAIN_STEP_MOVE_OFFSCREEN = 1,
    BATTLE_RECORDER_BUTTON_TO_MAIN_STEP_CHANGE_SCREEN = 2,
    BATTLE_RECORDER_BUTTON_TO_MAIN_STEP_SETUP_TARGET = 3,
    BATTLE_RECORDER_BUTTON_TO_MAIN_STEP_MOVE_TARGET = 4,
    BATTLE_RECORDER_BUTTON_TO_MAIN_STEP_END = 5,
};

static BOOL BattleRecorderButtonWork_Move_ToMain(BattleRecorderButtonWork *p_wk) {
    switch (p_wk->seq) {
    case BATTLE_RECORDER_BUTTON_TO_MAIN_STEP_SETUP_OFFSCREEN: {
        BattleRecorderPoint pos;

        BattleRecorderButtonWork_GetPosition(p_wk, &pos);
        p_wk->start = pos.y;
        p_wk->end = -32;
        p_wk->count = 0;
        p_wk->max = 14;
        p_wk->seq = BATTLE_RECORDER_BUTTON_TO_MAIN_STEP_MOVE_OFFSCREEN;
        break;
    }
    case BATTLE_RECORDER_BUTTON_TO_MAIN_STEP_MOVE_OFFSCREEN: {
        s16 y = p_wk->start + (p_wk->end - p_wk->start) * p_wk->count / p_wk->max;
        s16 x;

        BattleRecorderButton_GetPosition(p_wk->btn, &x, NULL);
        BattleRecorderButton_SetPosition(p_wk->btn, x, y);
        if (p_wk->count++ >= p_wk->max) {
            p_wk->seq = BATTLE_RECORDER_BUTTON_TO_MAIN_STEP_CHANGE_SCREEN;
        }
        break;
    }
    case BATTLE_RECORDER_BUTTON_TO_MAIN_STEP_CHANGE_SCREEN:
        BattleRecorderButtonWork_ChangeDisplay(p_wk, CLACT_SURFACE_MAIN);
        p_wk->seq = BATTLE_RECORDER_BUTTON_TO_MAIN_STEP_SETUP_TARGET;
        break;
    case BATTLE_RECORDER_BUTTON_TO_MAIN_STEP_SETUP_TARGET: {
        BattleRecorderPoint pos;

        BattleRecorderButtonWork_GetPosition(p_wk, &pos);
        p_wk->start = pos.y;
        p_wk->end = p_wk->target.y;
        p_wk->count = 0;
        p_wk->max = 14;
        p_wk->seq = BATTLE_RECORDER_BUTTON_TO_MAIN_STEP_MOVE_TARGET;
        break;
    }
    case BATTLE_RECORDER_BUTTON_TO_MAIN_STEP_MOVE_TARGET: {
        s16 y = p_wk->start + (p_wk->end - p_wk->start) * p_wk->count / p_wk->max;
        s16 x;

        BattleRecorderButton_GetPosition(p_wk->btn, &x, NULL);
        BattleRecorderButton_SetPosition(p_wk->btn, x, y);
        if (p_wk->count++ >= p_wk->max) {
            p_wk->seq = BATTLE_RECORDER_BUTTON_TO_MAIN_STEP_END;
        }
        break;
    }
    case BATTLE_RECORDER_BUTTON_TO_MAIN_STEP_END:
        return TRUE;
    }
    return FALSE;
}

enum {
    BATTLE_RECORDER_BUTTON_TO_SUB_STEP_SETUP_OFFSCREEN = 0,
    BATTLE_RECORDER_BUTTON_TO_SUB_STEP_MOVE_OFFSCREEN = 1,
    BATTLE_RECORDER_BUTTON_TO_SUB_STEP_CHANGE_SCREEN = 2,
    BATTLE_RECORDER_BUTTON_TO_SUB_STEP_SETUP_TARGET = 3,
    BATTLE_RECORDER_BUTTON_TO_SUB_STEP_MOVE_TARGET = 4,
    BATTLE_RECORDER_BUTTON_TO_SUB_STEP_END = 5,
};

static BOOL BattleRecorderButtonWork_Move_ToSub(BattleRecorderButtonWork *p_wk) {
    switch (p_wk->seq) {
    case BATTLE_RECORDER_BUTTON_TO_SUB_STEP_SETUP_OFFSCREEN: {
        BattleRecorderPoint pos;

        BattleRecorderButtonWork_GetPosition(p_wk, &pos);
        p_wk->start = pos.y;
        p_wk->end = 224;
        p_wk->count = 0;
        p_wk->max = 14;
        p_wk->seq = BATTLE_RECORDER_BUTTON_TO_SUB_STEP_MOVE_OFFSCREEN;
        break;
    }
    case BATTLE_RECORDER_BUTTON_TO_SUB_STEP_MOVE_OFFSCREEN: {
        s16 y = p_wk->start + (p_wk->end - p_wk->start) * p_wk->count / p_wk->max;
        s16 x;

        BattleRecorderButton_GetPosition(p_wk->btn, &x, NULL);
        BattleRecorderButton_SetPosition(p_wk->btn, x, y);
        if (p_wk->count++ >= p_wk->max) {
            p_wk->seq = BATTLE_RECORDER_BUTTON_TO_SUB_STEP_CHANGE_SCREEN;
        }
        break;
    }
    case BATTLE_RECORDER_BUTTON_TO_SUB_STEP_CHANGE_SCREEN:
        BattleRecorderButtonWork_ChangeDisplay(p_wk, CLACT_SURFACE_SUB);
        p_wk->seq = BATTLE_RECORDER_BUTTON_TO_SUB_STEP_SETUP_TARGET;
        break;
    case BATTLE_RECORDER_BUTTON_TO_SUB_STEP_SETUP_TARGET: {
        BattleRecorderPoint pos;

        BattleRecorderButtonWork_GetPosition(p_wk, &pos);
        p_wk->start = pos.y;
        p_wk->end = p_wk->target.y;
        p_wk->count = 0;
        p_wk->max = 14;
        p_wk->seq = BATTLE_RECORDER_BUTTON_TO_SUB_STEP_MOVE_TARGET;
        break;
    }
    case BATTLE_RECORDER_BUTTON_TO_SUB_STEP_MOVE_TARGET: {
        s16 y = p_wk->start + (p_wk->end - p_wk->start) * p_wk->count / p_wk->max;
        s16 x;

        BattleRecorderButton_GetPosition(p_wk->btn, &x, NULL);
        BattleRecorderButton_SetPosition(p_wk->btn, x, y);
        if (p_wk->count++ >= p_wk->max) {
            p_wk->seq = BATTLE_RECORDER_BUTTON_TO_SUB_STEP_END;
        }
        break;
    }
    case BATTLE_RECORDER_BUTTON_TO_SUB_STEP_END:
        return TRUE;
    }
    return FALSE;
}

enum {
    BATTLE_RECORDER_BUTTON_TARGET_SLOW_STEP_SETUP = 0,
    BATTLE_RECORDER_BUTTON_TARGET_SLOW_STEP_MOVE = 1,
    BATTLE_RECORDER_BUTTON_TARGET_SLOW_STEP_END = 2,
};

static BOOL BattleRecorderButtonWork_Move_TargetSlow(BattleRecorderButtonWork *p_wk) {
    switch (p_wk->seq) {
    case BATTLE_RECORDER_BUTTON_TARGET_SLOW_STEP_SETUP: {
        BattleRecorderPoint pos;

        BattleRecorderButtonWork_GetPosition(p_wk, &pos);
        p_wk->start = pos.y;
        p_wk->end = p_wk->target.y;
        p_wk->count = 0;
        p_wk->max = 26;
        p_wk->seq = BATTLE_RECORDER_BUTTON_TARGET_SLOW_STEP_MOVE;
        break;
    }
    case BATTLE_RECORDER_BUTTON_TARGET_SLOW_STEP_MOVE: {
        s16 y = p_wk->start + (p_wk->end - p_wk->start) * p_wk->count / p_wk->max;
        s16 x;

        BattleRecorderButton_GetPosition(p_wk->btn, &x, NULL);
        BattleRecorderButton_SetPosition(p_wk->btn, x, y);
        if (p_wk->count++ >= p_wk->max) {
            p_wk->seq = BATTLE_RECORDER_BUTTON_TARGET_SLOW_STEP_END;
        }
        break;
    }
    case BATTLE_RECORDER_BUTTON_TARGET_SLOW_STEP_END:
        return TRUE;
    }
    return FALSE;
}

BrBtn *BattleRecorderButton_InitEx(const ClActorSetup *setup, u16 messageID, u16 width, u32 display,
                                   CellActorUnit *unit, BmpOamSys *bmpoam, Font *font, MsgData *msg,
                                   const BattleRecorderResourceObjData *obj, HeapID heapId) {
    StrBuf *str = GFL_MsgDataLoadStrbufNew(msg, messageID);
    BrBtn *p_wk = BattleRecorderButton_Init(setup, str, width, display, unit, bmpoam, font, obj, heapId);

    GFL_StrBufFree(str);
    return p_wk;
}

BrBtn *BattleRecorderButton_Init(const ClActorSetup *setup, const StrBuf *str, u16 width, u32 display,
                                 CellActorUnit *unit, BmpOamSys *bmpoam, Font *font,
                                 const BattleRecorderResourceObjData *obj, HeapID heapId) {
    BrBtn *p_wk = GFL_HeapAllocate(heapId, sizeof(BrBtn), FALSE, "br_btn.c", 2618);
    BmpOamActorSetup actorSetup;

    MI_CpuFill8(p_wk, 0, sizeof(BrBtn));
    p_wk->width = width;
    p_wk->display = display;
    p_wk->cellActorWork = ClActor_Create(unit, obj->chr, obj->plt, obj->cell, setup, display, heapId);
    ClActor_SetObjMode(p_wk->cellActorWork, TRUE);
    p_wk->bmp = GFL_BitmapCreate(p_wk->width / 8, 2, 0x20, heapId);
    GFL_TextRendererDrawToBitmapEx(p_wk->bmp, 1, 0, str, font, 0x3da0);

    MI_CpuFill8(&actorSetup, 0, sizeof(BmpOamActorSetup));
    actorSetup.bitmap = p_wk->bmp;
    actorSetup.x = setup->x + 32;
    actorSetup.y = setup->y - 8;
    actorSetup.palette = obj->plt;
    actorSetup.priority = setup->priority - 1;
    actorSetup.surface = display;
    actorSetup.vramType = display;
    actorSetup.bgPriority = setup->bgPriority;
    actorSetup.paletteOffset = 1;
    p_wk->oam = BmpOam_ActorAdd(bmpoam, &actorSetup);
    BmpOam_ActorBmpTrans(p_wk->oam);
    BmpOam_ActorSetObjMode(p_wk->oam, GX_OAM_MODE_XLU);
    return p_wk;
}

void BattleRecorderButton_Exit(BrBtn *p_wk) {
    BmpOam_ActorDel(p_wk->oam);
    GFL_BitmapFree(p_wk->bmp);
    ClActor_Delete(p_wk->cellActorWork);
    GFL_HeapFree(p_wk);
}

BOOL BattleRecorderButton_GetTrg(const BrBtn *cp_work, u32 x, u32 y) {
    BOOL ret = BattleRecorderButton_GetHit(cp_work, x, y);

    if (ret) {
        GFL_SndSEPlay(0x703);
    }
    return ret;
}

// Whether the point is on the button, each range tested as one unsigned comparison
BOOL BattleRecorderButton_GetHit(const BrBtn *cp_work, u32 x, u32 y) {
    ClActorPos pos;
    s32 left, right, top, bottom;

    ClActor_GetSurfacePos(cp_work->cellActorWork, &pos, cp_work->display);
    left = pos.x;
    right = pos.x + cp_work->width;
    top = pos.y - 16;
    bottom = pos.y + 16;
    return ((u32)(x - left) <= (u32)(right - left)) & ((u32)(y - top) <= (u32)(bottom - top));
}

static void BattleRecorderButton_SetPosition(BrBtn *p_wk, s16 x, s16 y) {
    ClActorPos pos;

    pos.x = x;
    pos.y = y;
    ClActor_SetSurfacePos(p_wk->cellActorWork, &pos, p_wk->display);
    BmpOam_ActorSetPos(p_wk->oam, pos.x + 32, pos.y - 8);
}

static void BattleRecorderButton_GetPosition(const BrBtn *cp_work, s16 *p_x, s16 *p_y) {
    ClActorPos pos;

    ClActor_GetSurfacePos(cp_work->cellActorWork, &pos, cp_work->display);
    if (p_x != NULL) {
        *p_x = pos.x;
    }
    if (p_y != NULL) {
        *p_y = pos.y;
    }
}

static void BattleRecorderButton_SetSoftPriority(BrBtn *p_wk, u8 priority) {
    ClActor_SetPriority(p_wk->cellActorWork, priority);
    BmpOam_ActorSetPriority(p_wk->oam, priority - 1);
}

static u8 BattleRecorderButton_GetSoftPriority(const BrBtn *cp_work) {
    return ClActor_GetPriority(cp_work->cellActorWork);
}

static void BattleRecorderButton_SetBgPriority(BrBtn *p_wk, u8 priority) {
    ClActor_SetBgPriority(p_wk->cellActorWork, priority);
    BmpOam_ActorSetBgPriority(p_wk->oam, priority);
}

static u8 BattleRecorderButton_GetBgPriority(const BrBtn *cp_work) {
    return ClActor_GetBgPriority(cp_work->cellActorWork);
}

static void BattleRecorderButton_SetPalette(BrBtn *p_wk, u32 plt) {
    ClActor_SetPalette(p_wk->cellActorWork, (u8)plt, 0);
    BmpOam_ActorSetPaletteOffset(p_wk->oam, (u8)(plt + 1));
}
