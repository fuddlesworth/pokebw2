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
    BattleRecorderButton *button;
    const BattleRecorderButtonData *data;
    BOOL (*moveFunction)(struct BattleRecorderButtonWork *work);
    BattleRecorderPoint target;
    u32 seq;
    s16 start;
    s16 end;
    s16 count;
    s16 max;
    u32 objID;
    // Kept at the button's position while it moves, for the ball effect
    BattleRecorderPoint *follow;
    BattleRecorderResource *res;
    HeapID heapId;
    CellActorUnit *unit;
    BmpOamSystem *bmpoam;
    StringBuf *str;
} BattleRecorderButtonWork;

struct BattleRecorderButtonSystem {
    HeapID heapId;
    BattleRecorderResource *res;
    CellActorUnit *unit;
    BattleRecorderSequence *seq;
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
    u8 buttonMax;
    u8 buttonNumber;
    u8 buttonStackMax;
    u8 buttonStackNumber;
    BattleRecorderButtonWork *buttonStack;
    BattleRecorderButtonWork *button;
    BattleRecorderButtonDataSystem *buttonData;
    BmpOamSystem *bmpoam;
    PrintQueue *que;
    BattleRecorderMessageWindow *text;
    // Copied to the outer result on menu exit; current producers only set 0.
    u32 exitResult;
    BattleRecorderBallEffect *ballEffect;
    BattleRecorderButtonRecovery *recovery;
};

// The buttons of the menus behind the current one, the top first
static const BattleRecorderPoint sStackPosition[] = {
    { 42, 169 },
    { 42, 153 },
    { 42, 137 },
    { 42, 121 },
};

static void BattleRecorderButtonSystem_PushStack(BattleRecorderButtonSystem *work,
                                                 const BattleRecorderButtonWork *button, u32 display);
static BOOL BattleRecorderButtonSystem_PopStack(BattleRecorderButtonSystem *work, BattleRecorderButtonWork *button);
static void BattleRecorderButtonSystem_LoadMenu(BattleRecorderButtonSystem *work, u32 menuID,
                                                const BattleRecorderPoint *position);
static void BattleRecorderButtonRecovery_Push(BattleRecorderButtonRecovery *work, u16 menuID, u16 buttonID);
static void BattleRecorderButtonRecovery_Pop(BattleRecorderButtonRecovery *work);
static void BattleRecorderButtonSystem_SetStackPalette(BattleRecorderButtonSystem *work, u32 mode);
static void BattleRecorderButtonSystem_Sequence_Start(BattleRecorderSequence *sequenceWork, u32 *sequence,
                                                      void *workAddress);
static void BattleRecorderButtonSystem_Sequence_Main(BattleRecorderSequence *sequenceWork, u32 *sequence,
                                                     void *workAddress);
static void BattleRecorderButtonSystem_Sequence_Hide(BattleRecorderSequence *sequenceWork, u32 *sequence,
                                                     void *workAddress);
static void BattleRecorderButtonSystem_Sequence_Change(BattleRecorderSequence *sequenceWork, u32 *sequence,
                                                       void *workAddress);
static void BattleRecorderButtonSystem_Sequence_Show(BattleRecorderSequence *sequenceWork, u32 *sequence,
                                                     void *workAddress);
static void BattleRecorderButtonSystem_Sequence_Return(BattleRecorderSequence *sequenceWork, u32 *sequence,
                                                       void *workAddress);
static void BattleRecorderButtonSystem_Sequence_Stack(BattleRecorderSequence *sequenceWork, u32 *sequence,
                                                      void *workAddress);
static void BattleRecorderButtonSystem_Sequence_Unstack(BattleRecorderSequence *sequenceWork, u32 *sequence,
                                                        void *workAddress);
static void BattleRecorderButtonSystem_Sequence_End(BattleRecorderSequence *sequenceWork, u32 *sequence,
                                                    void *workAddress);
static void BattleRecorderButtonSystem_Sequence_Info(BattleRecorderSequence *sequenceWork, u32 *sequence,
                                                     void *workAddress);
static void BattleRecorderButtonSystem_Sequence_Open(BattleRecorderSequence *sequenceWork, u32 *sequence,
                                                     void *workAddress);
static void BattleRecorderButtonSystem_Sequence_Close(BattleRecorderSequence *sequenceWork, u32 *sequence,
                                                      void *workAddress);
static void BattleRecorderButtonWork_Init(BattleRecorderButtonWork *work, const BattleRecorderButtonData *data,
                                          CellActorUnit *unit, BmpOamSystem *bmpoam, BattleRecorderResource *res,
                                          const StringBuf *str, u32 objID, HeapID heapId);
static void BattleRecorderButtonWork_Exit(BattleRecorderButtonWork *work);
static BOOL BattleRecorderButtonWork_GetTrg(const BattleRecorderButtonWork *work, u32 x, u32 y);
static void BattleRecorderButtonWork_StartMove(BattleRecorderButtonWork *work, u32 type,
                                               const BattleRecorderPoint *position);
static BOOL BattleRecorderButtonWork_MainMove(BattleRecorderButtonWork *work);
static void BattleRecorderButtonWork_ChangeDisplay(BattleRecorderButtonWork *work, u32 display);
static void BattleRecorderButtonWork_Copy(const BattleRecorderButtonSystem *system, BattleRecorderButtonWork *dst,
                                          const BattleRecorderButtonWork *src, u32 display);
static void BattleRecorderButtonWork_SetStackPosition(BattleRecorderButtonWork *work, u16 idx);
static void BattleRecorderButtonWork_GetPosition(const BattleRecorderButtonWork *work, BattleRecorderPoint *position);
static void BattleRecorderButtonWork_SetPositionY(BattleRecorderButtonWork *work, s16 y);
static u32 BattleRecorderButtonWork_GetParam(const BattleRecorderButtonWork *work, u32 paramID);
static void BattleRecorderButtonWork_SetSoftPriority(BattleRecorderButtonWork *work, u16 priority);
static void BattleRecorderButtonWork_SetBgPriority(BattleRecorderButtonWork *work, u32 priority);
static void BattleRecorderButtonWork_SetPalette(BattleRecorderButtonWork *work, u32 plt);
static void BattleRecorderButtonWork_SetFollow(BattleRecorderButtonWork *work, BattleRecorderPoint *position);
static BOOL BattleRecorderButtonWork_Move_Target(BattleRecorderButtonWork *work);
static BOOL BattleRecorderButtonWork_Move_Return(BattleRecorderButtonWork *work);
static BOOL BattleRecorderButtonWork_Move_ToMain(BattleRecorderButtonWork *work);
static BOOL BattleRecorderButtonWork_Move_ToSub(BattleRecorderButtonWork *work);
static BOOL BattleRecorderButtonWork_Move_TargetSlow(BattleRecorderButtonWork *work);
static void BattleRecorderButton_SetPosition(BattleRecorderButton *work, s16 x, s16 y);
static void BattleRecorderButton_GetPosition(const BattleRecorderButton *work, s16 *x, s16 *y);
static void BattleRecorderButton_SetSoftPriority(BattleRecorderButton *work, u8 priority);
static u8 BattleRecorderButton_GetSoftPriority(const BattleRecorderButton *work);
static void BattleRecorderButton_SetBgPriority(BattleRecorderButton *work, u8 priority);
static u8 BattleRecorderButton_GetBgPriority(const BattleRecorderButton *work);
static void BattleRecorderButton_SetPalette(BattleRecorderButton *work, u32 plt);

BattleRecorderButtonSystem *BattleRecorderButtonSystem_Init(int menuID, CellActorUnit *unit,
                                                            BattleRecorderResource *res,
                                                            BattleRecorderRecordInfo *recordInfo,
                                                            BattleRecorderButtonRecovery *recovery,
                                                            BattleRecorderBallEffect *ballEffect, HeapID heapId) {
    BattleRecorderButtonSystem *work;
    int i;

    // GFL_ASSERT written out: the game prints the names this code had before, for BATTLE_RECORDER_MENUID_MAX
    // (BR_MENUID_MAX)
    if (!(menuID < BATTLE_RECORDER_MENUID_COUNT)) {
        GFL_DebugAssertFail("", 0, "menuID < BR_MENUID_MAX");
    }
    work = GFL_HeapAllocate(heapId, sizeof(BattleRecorderButtonSystem), FALSE, "br_btn.c", 318);
    MI_CpuFill8(work, 0, sizeof(BattleRecorderButtonSystem));
    work->res = res;
    work->unit = unit;
    work->heapId = heapId;
    work->recovery = recovery;
    work->bmpoam = BmpOam_Init(heapId, unit);
    work->que = PrintQueue_CreateDefault(heapId);
    work->ballEffect = ballEffect;
    work->isBusy = TRUE;
    {
        BattleRecorderButtonDataSetup setup;

        MI_CpuFill8(&setup, 0, sizeof(BattleRecorderButtonDataSetup));
        setup.recordInfo = recordInfo;
        work->buttonData = BattleRecorderButtonData_Init(&setup, heapId);
    }

    if (menuID >= BATTLE_RECORDER_MENUID_MUSICAL_TOP) {
        work->objID = BATTLE_RECORDER_RESOURCE_OBJ_MUSICAL_BUTTON_M;
    } else {
        work->objID = BATTLE_RECORDER_RESOURCE_OBJ_BROWSE_BUTTON_M;
    }
    BattleRecorderResource_LoadOBJ(work->res, work->objID, heapId);
    BattleRecorderResource_LoadOBJ(work->res, work->objID + 1, heapId);

    work->buttonMax = BattleRecorderButtonData_GetMaxNumber(work->buttonData);
    {
        u32 size = sizeof(BattleRecorderButtonWork) * work->buttonMax;

        work->button = GFL_HeapAllocate(heapId, size, FALSE, "br_btn.c", 358);
        MI_CpuFill8(work->button, 0, size);
    }
    work->buttonStackMax = BATTLE_RECORDER_BUTTON_SYSTEM_STACK_MAX;
    work->buttonStack = GFL_HeapAllocate(
        heapId, sizeof(BattleRecorderButtonWork) * BATTLE_RECORDER_BUTTON_SYSTEM_STACK_MAX, FALSE, "br_btn.c", 368);
    MI_CpuFill8(work->buttonStack, 0, sizeof(BattleRecorderButtonWork) * BATTLE_RECORDER_BUTTON_SYSTEM_STACK_MAX);
    work->seq = BattleRecorderSequence_Init(work, BattleRecorderButtonSystem_Sequence_Start, heapId);

    if (work->recovery->stackNumber != 0) {
        MessageData *msg = BattleRecorderResource_GetMessageData(res);

        for (i = 0; i < work->recovery->stackNumber; i++) {
            const BattleRecorderButtonData *data = BattleRecorderButtonData_GetData(
                work->buttonData, work->recovery->stack[i].menuID, work->recovery->stack[i].buttonID);
            StringBuf *str = BattleRecorderButtonData_CreateString(work->buttonData, data, msg, HEAPID_TAIL(heapId));
            BattleRecorderButtonWork button;

            MI_CpuFill8(&button, 0, sizeof(BattleRecorderButtonWork));
            BattleRecorderButtonWork_Init(&button, data, unit, work->bmpoam, res, str, work->objID, heapId);
            BattleRecorderButtonSystem_PushStack(work, &button, CELL_ACTOR_SURFACE_MAIN);
            GFL_StringBufFree(str);
        }
        for (i = 0; i < work->buttonStackNumber; i++) {
            BattleRecorderButtonWork_SetStackPosition(&work->buttonStack[work->buttonStackNumber - i - 1], i);
        }
        BattleRecorderSequence_SetNext(work->seq, BattleRecorderButtonSystem_Sequence_Unstack);
        work->buttonType = BATTLE_RECORDER_BUTTON_TYPE_RETURN;
    } else {
        MessageData *msg = BattleRecorderResource_GetMessageData(res);

        work->buttonNumber = BattleRecorderButtonData_GetNumber(work->buttonData, menuID);
        for (i = 0; i < work->buttonNumber; i++) {
            const BattleRecorderButtonData *data = BattleRecorderButtonData_GetData(work->buttonData, menuID, i);
            StringBuf *str = BattleRecorderButtonData_CreateString(work->buttonData, data, msg, HEAPID_TAIL(heapId));

            BattleRecorderButtonWork_Init(&work->button[i], data, unit, work->bmpoam, res, str, work->objID, heapId);
            GFL_StringBufFree(str);
        }
        for (i = 0; i < work->buttonNumber; i++) {
            BattleRecorderButtonWork_SetPositionY(&work->button[i], 224);
        }
        BattleRecorderSequence_SetNext(work->seq, BattleRecorderButtonSystem_Sequence_Open);
    }
    return work;
}

void BattleRecorderButtonSystem_Exit(BattleRecorderButtonSystem *work) {
    int i;

    BattleRecorderSequence_Exit(work->seq);
    if (work->text != NULL) {
        BattleRecorderText_Exit(work->text, work->res);
        work->text = NULL;
    }
    for (i = 0; i < work->buttonStackNumber; i++) {
        BattleRecorderButtonWork_Exit(&work->buttonStack[i]);
    }
    GFL_HeapFree(work->buttonStack);
    for (i = 0; i < work->buttonNumber; i++) {
        BattleRecorderButtonWork_Exit(&work->button[i]);
    }
    GFL_HeapFree(work->button);
    BattleRecorderResource_UnloadOBJ(work->res, work->objID);
    BattleRecorderResource_UnloadOBJ(work->res, work->objID + 1);
    BattleRecorderButtonData_Exit(work->buttonData);
    BmpOam_Exit(work->bmpoam);
    PrintQueue_Free(work->que);
    GFL_HeapFree(work);
}

void BattleRecorderButtonSystem_Main(BattleRecorderButtonSystem *work) {
    BattleRecorderSequence_Main(work->seq);
    PrintQueue_Main(work->que);
    if (work->text != NULL) {
        BattleRecorderText_Main(work->text);
    }
}

u32 BattleRecorderButtonSystem_GetInput(const BattleRecorderButtonSystem *work, u32 *data1, u32 *data2) {
    if (data1 != NULL) {
        *data1 = work->data1;
    }
    if (data2 != NULL) {
        *data2 = work->data2;
    }
    return work->input;
}

BOOL BattleRecorderButtonSystem_IsBusy(const BattleRecorderButtonSystem *work) {
    return work->isBusy;
}

u32 BattleRecorderButtonSystem_GetExitResult(const BattleRecorderButtonSystem *work) {
    return work->exitResult;
}

static void BattleRecorderButtonSystem_PushStack(BattleRecorderButtonSystem *work,
                                                 const BattleRecorderButtonWork *button, u32 display) {
    int i;

    // GFL_ASSERT written out: the game prints the names this code had before, for button_stack_max (btn_stack_max),
    // button_stack_number (btn_stack_num)
    if (!(work->buttonStackNumber < work->buttonStackMax)) {
        GFL_DebugAssertFail("", 0, "p_wk->btn_stack_num < p_wk->btn_stack_max");
    }
    BattleRecorderButtonWork_Copy(work, &work->buttonStack[work->buttonStackNumber], button, display);
    work->buttonStackNumber++;
    for (i = 0; i < work->buttonStackNumber; i++) {
        BattleRecorderButtonWork_SetSoftPriority(&work->buttonStack[i], (work->buttonStackNumber - i) * 2 + 1);
        BattleRecorderButtonWork_SetBgPriority(&work->buttonStack[i], 1);
    }
}

static BOOL BattleRecorderButtonSystem_PopStack(BattleRecorderButtonSystem *work, BattleRecorderButtonWork *button) {
    if (work->buttonStackNumber != 0) {
        work->buttonStackNumber--;
        *button = work->buttonStack[work->buttonStackNumber];
        MI_CpuFill8(&work->buttonStack[work->buttonStackNumber], 0, sizeof(BattleRecorderButtonWork));
        return TRUE;
    }
    return FALSE;
}

static void BattleRecorderButtonSystem_LoadMenu(BattleRecorderButtonSystem *work, u32 menuID,
                                                const BattleRecorderPoint *position) {
    int i;
    MessageData *msg;

    for (i = 0; i < work->buttonMax; i++) {
        BattleRecorderButtonWork_Exit(&work->button[i]);
    }

    msg = BattleRecorderResource_GetMessageData(work->res);
    work->buttonNumber = BattleRecorderButtonData_GetNumber(work->buttonData, menuID);
    for (i = 0; i < work->buttonNumber; i++) {
        const BattleRecorderButtonData *data = BattleRecorderButtonData_GetData(work->buttonData, menuID, i);
        StringBuf *str = BattleRecorderButtonData_CreateString(work->buttonData, data, msg, HEAPID_TAIL(work->heapId));

        BattleRecorderButtonWork_Init(&work->button[i], data, work->unit, work->bmpoam, work->res, str, work->objID,
                                      work->heapId);
        GFL_StringBufFree(str);
        BattleRecorderButtonWork_SetSoftPriority(&work->button[i], 3);
        if (position != NULL) {
            BattleRecorderButton_SetPosition(work->button[i].button, position->x, position->y);
        }
    }
}

static void BattleRecorderButtonRecovery_Push(BattleRecorderButtonRecovery *work, u16 menuID, u16 buttonID) {
    // GFL_ASSERT written out: the game prints the names this code had before, for
    // BATTLE_RECORDER_BUTTON_SYSTEM_STACK_MAX (BR_BTN_SYS_STACK_MAX), stack_number (stack_num)
    if (!(work->stackNumber < BATTLE_RECORDER_BUTTON_SYSTEM_STACK_MAX)) {
        GFL_DebugAssertFail("", 0, "p_wk->stack_num < BR_BTN_SYS_STACK_MAX");
    }
    work->stack[work->stackNumber].menuID = menuID;
    work->stack[work->stackNumber].buttonID = buttonID;
    work->stackNumber++;
}

static void BattleRecorderButtonRecovery_Pop(BattleRecorderButtonRecovery *work) {
    if (work->stackNumber != 0) {
        work->stackNumber--;
    }
}

// Lights the buttons of the stack that can be pressed to return: the top one, or after a return the top two
enum {
    BATTLE_RECORDER_BUTTON_STACK_ACTIVE_TOP = 0,
    BATTLE_RECORDER_BUTTON_STACK_ACTIVE_TOP_TWO = 1,
};

static void BattleRecorderButtonSystem_SetStackPalette(BattleRecorderButtonSystem *work, u32 mode) {
    int i;
    BOOL isActive;

    for (i = 0; i < work->buttonStackNumber; i++) {
        switch (mode) {
        case BATTLE_RECORDER_BUTTON_STACK_ACTIVE_TOP:
            isActive = i == work->buttonStackNumber - 1;
            break;
        case BATTLE_RECORDER_BUTTON_STACK_ACTIVE_TOP_TWO:
            isActive = i >= work->buttonStackNumber - 2;
            break;
        }
        if (isActive) {
            BattleRecorderButtonWork_SetPalette(&work->buttonStack[i], 0);
        } else {
            BattleRecorderButtonWork_SetPalette(&work->buttonStack[i], 1);
        }
    }
}

static void BattleRecorderButtonSystem_Sequence_Start(BattleRecorderSequence *sequenceWork, u32 *sequence,
                                                      void *workAddress) {
    BattleRecorderSequence_SetNext(sequenceWork, BattleRecorderButtonSystem_Sequence_Main);
}

static void BattleRecorderButtonSystem_Sequence_Main(BattleRecorderSequence *sequenceWork, u32 *sequence,
                                                     void *workAddress) {
    BattleRecorderButtonSystem *work = workAddress;
    BOOL isTrg = FALSE;
    u32 x, y;
    int i;

    work->input = BATTLE_RECORDER_BUTTON_INPUT_NONE;
    work->isBusy = FALSE;

    if (GFL_HIDGetTouchPressedPoint(&x, &y)) {
        for (i = 0; i < work->buttonMax; i++) {
            if (BattleRecorderButtonWork_GetTrg(&work->button[i], x, y)) {
                if (BattleRecorderButtonWork_GetParam(&work->button[i], BATTLE_RECORDER_BUTTON_PARAM_VALID)) {
                    if (work->text != NULL) {
                        BattleRecorderText_Exit(work->text, work->res);
                        work->text = NULL;
                    }
                    GFL_SoundSEPlay(0x703);
                    work->trgIdx = i;
                    isTrg = TRUE;
                    work->trgPosition.x = x;
                    work->trgPosition.y = y;
                    BattleRecorderBallEffect_Start(work->ballEffect, BATTLE_RECORDER_BALL_EFFECT_TOUCH,
                                                   &work->trgPosition);
                    BattleRecorderButtonWork_SetFollow(&work->button[work->trgIdx], &work->trgPosition);
                    work->exitResult = BATTLE_RECORDER_RESULT_EXIT;
                } else {
                    u32 type =
                        BattleRecorderButtonWork_GetParam(&work->button[i], BATTLE_RECORDER_BUTTON_PARAM_UNVALID_TYPE);
                    u32 data =
                        BattleRecorderButtonWork_GetParam(&work->button[i], BATTLE_RECORDER_BUTTON_PARAM_UNVALID_DATA);

                    GFL_SoundSEPlay(0x704);
                    if (type == BATTLE_RECORDER_BUTTON_INVALID_TYPE_INFO) {
                        work->trgIdx = i;
                        BattleRecorderSequence_SetNext(sequenceWork, BattleRecorderButtonSystem_Sequence_Info);
                    }
                }
                break;
            }
        }
    }

    if (isTrg) {
        work->isBusy = TRUE;
        work->buttonType =
            BattleRecorderButtonWork_GetParam(&work->button[work->trgIdx], BATTLE_RECORDER_BUTTON_PARAM_TYPE);
        work->isValid =
            BattleRecorderButtonWork_GetParam(&work->button[work->trgIdx], BATTLE_RECORDER_BUTTON_PARAM_VALID);
        work->data1 =
            BattleRecorderButtonWork_GetParam(&work->button[work->trgIdx], BATTLE_RECORDER_BUTTON_PARAM_DATA1);
        work->data2 =
            BattleRecorderButtonWork_GetParam(&work->button[work->trgIdx], BATTLE_RECORDER_BUTTON_PARAM_DATA2);
        for (i = 0; i < work->buttonNumber; i++) {
            if (i == work->trgIdx) {
                BattleRecorderButtonWork_SetSoftPriority(&work->button[i], 1);
            } else {
                BattleRecorderButtonWork_SetSoftPriority(&work->button[i], 3);
            }
        }

        switch (work->buttonType) {
        case BATTLE_RECORDER_BUTTON_TYPE_RETURN:
            BattleRecorderSequence_SetNext(sequenceWork, BattleRecorderButtonSystem_Sequence_Return);
            break;
        case BATTLE_RECORDER_BUTTON_TYPE_SELECT:
        case BATTLE_RECORDER_BUTTON_TYPE_MENU:
        case BATTLE_RECORDER_BUTTON_TYPE_CHANGE_DISPLAY:
            BattleRecorderSequence_SetNext(sequenceWork, BattleRecorderButtonSystem_Sequence_Hide);
            break;
        case BATTLE_RECORDER_BUTTON_TYPE_EXIT:
            BattleRecorderSequence_SetNext(sequenceWork, BattleRecorderButtonSystem_Sequence_Close);
            break;
        default:
            BattleRecorderSequence_SetNext(sequenceWork, BattleRecorderButtonSystem_Sequence_End);
            break;
        }
    }
}

enum {
    BATTLE_RECORDER_BUTTON_HIDE_STEP_MOVE_OTHERS = 0,
    BATTLE_RECORDER_BUTTON_HIDE_STEP_WAIT_MOVE = 1,
    BATTLE_RECORDER_BUTTON_HIDE_STEP_CHANGE = 2,
};

static void BattleRecorderButtonSystem_Sequence_Hide(BattleRecorderSequence *sequenceWork, u32 *sequence,
                                                     void *workAddress) {
    BattleRecorderButtonSystem *work = workAddress;
    int i;

    switch (*sequence) {
    case BATTLE_RECORDER_BUTTON_HIDE_STEP_MOVE_OTHERS: {
        BattleRecorderPoint pos;

        for (i = 0; i < work->buttonNumber; i++) {
            if (work->trgIdx != i) {
                BattleRecorderButtonWork_GetPosition(&work->button[work->trgIdx], &pos);
                BattleRecorderButtonWork_StartMove(&work->button[i], BATTLE_RECORDER_BUTTON_MOVE_TARGET, &pos);
            }
        }
        *sequence = BATTLE_RECORDER_BUTTON_HIDE_STEP_WAIT_MOVE;
        break;
    }
    case BATTLE_RECORDER_BUTTON_HIDE_STEP_WAIT_MOVE: {
        BOOL isEnd = TRUE;

        for (i = 0; i < work->buttonNumber; i++) {
            isEnd &= BattleRecorderButtonWork_MainMove(&work->button[i]);
        }
        if (isEnd) {
            *sequence = BATTLE_RECORDER_BUTTON_HIDE_STEP_CHANGE;
        }
        break;
    }
    case BATTLE_RECORDER_BUTTON_HIDE_STEP_CHANGE:
        // Both branches start the same sequence
        if (work->buttonType == BATTLE_RECORDER_BUTTON_TYPE_CHANGE_DISPLAY) {
            BattleRecorderSequence_SetNext(sequenceWork, BattleRecorderButtonSystem_Sequence_Change);
            return;
        } else {
            BattleRecorderSequence_SetNext(sequenceWork, BattleRecorderButtonSystem_Sequence_Change);
        }
        break;
    }
}

static void BattleRecorderButtonSystem_Sequence_Change(BattleRecorderSequence *sequenceWork, u32 *sequence,
                                                       void *workAddress) {
    BattleRecorderButtonSystem *work = workAddress;
    int i;

    if (work->buttonType <= BATTLE_RECORDER_BUTTON_TYPE_MENU) {
        BattleRecorderPoint pos;
        u32 nextMenuID = work->data1;

        BattleRecorderButtonWork_GetPosition(&work->button[work->trgIdx], &pos);
        BattleRecorderButtonSystem_PushStack(work, &work->button[work->trgIdx], CELL_ACTOR_SURFACE_SUB);
        BattleRecorderButtonRecovery_Push(
            work->recovery,
            BattleRecorderButtonWork_GetParam(&work->button[work->trgIdx], BATTLE_RECORDER_BUTTON_PARAM_MENUID),
            work->trgIdx);
        MI_CpuFill8(&work->button[work->trgIdx], 0, sizeof(BattleRecorderButtonWork));
        pos.y = -32;
        BattleRecorderButtonSystem_LoadMenu(work, nextMenuID, &pos);
        BattleRecorderSequence_SetNext(sequenceWork, BattleRecorderButtonSystem_Sequence_Stack);
    } else if (work->buttonType == BATTLE_RECORDER_BUTTON_TYPE_RETURN) {
        BattleRecorderButtonWork poppedButton;

        BattleRecorderButtonRecovery_Pop(work->recovery);
        if (BattleRecorderButtonSystem_PopStack(work, &poppedButton)) {
            u32 menuID = BattleRecorderButtonWork_GetParam(&poppedButton, BATTLE_RECORDER_BUTTON_PARAM_MENUID);
            BattleRecorderPoint pos;
            u32 y;

            // GFL_ASSERT written out: the game prints the names this code had before, for poppedButton (btn)
            if (!(poppedButton.is_use)) {
                GFL_DebugAssertFail("", 0, "btn.is_use");
            }
            pos.x = BattleRecorderButtonData_GetParam(poppedButton.data, BATTLE_RECORDER_BUTTON_DATA_PARAM_X);
            pos.y = BattleRecorderButtonData_GetParam(poppedButton.data, BATTLE_RECORDER_BUTTON_DATA_PARAM_Y);
            BattleRecorderButtonSystem_LoadMenu(work, menuID, &pos);

            y = BattleRecorderButtonData_GetParam(poppedButton.data, BATTLE_RECORDER_BUTTON_DATA_PARAM_Y);
            for (i = 0; i < work->buttonNumber; i++) {
                if (y == BattleRecorderButtonData_GetParam(work->button[i].data, BATTLE_RECORDER_BUTTON_DATA_PARAM_Y)) {
                    BattleRecorderButtonWork_SetSoftPriority(&work->button[i], 1);
                }
            }
            BattleRecorderButtonWork_Exit(&poppedButton);
            BattleRecorderSequence_SetNext(sequenceWork, BattleRecorderButtonSystem_Sequence_Show);
        }
    } else {
        BattleRecorderButtonSystem_PushStack(work, &work->button[work->trgIdx], CELL_ACTOR_SURFACE_SUB);
        BattleRecorderButtonRecovery_Push(
            work->recovery,
            BattleRecorderButtonWork_GetParam(&work->button[work->trgIdx], BATTLE_RECORDER_BUTTON_PARAM_MENUID),
            work->trgIdx);
        MI_CpuFill8(&work->button[work->trgIdx], 0, sizeof(BattleRecorderButtonWork));
        for (i = 0; i < work->buttonNumber; i++) {
            BattleRecorderButtonWork_Exit(&work->button[i]);
        }
        BattleRecorderSequence_SetNext(sequenceWork, BattleRecorderButtonSystem_Sequence_Stack);
    }
}

enum {
    BATTLE_RECORDER_BUTTON_SHOW_STEP_MOVE_TO_MENU = 0,
    BATTLE_RECORDER_BUTTON_SHOW_STEP_WAIT_MOVE = 1,
    BATTLE_RECORDER_BUTTON_SHOW_STEP_NEXT = 2,
};

static void BattleRecorderButtonSystem_Sequence_Show(BattleRecorderSequence *sequenceWork, u32 *sequence,
                                                     void *workAddress) {
    BattleRecorderButtonSystem *work = workAddress;
    int i;

    switch (*sequence) {
    case BATTLE_RECORDER_BUTTON_SHOW_STEP_MOVE_TO_MENU:
        for (i = 0; i < work->buttonNumber; i++) {
            BattleRecorderButtonWork_StartMove(&work->button[i], BATTLE_RECORDER_BUTTON_MOVE_RETURN, NULL);
        }
        *sequence = BATTLE_RECORDER_BUTTON_SHOW_STEP_WAIT_MOVE;
        break;
    case BATTLE_RECORDER_BUTTON_SHOW_STEP_WAIT_MOVE: {
        BOOL isEnd = TRUE;

        for (i = 0; i < work->buttonNumber; i++) {
            isEnd &= BattleRecorderButtonWork_MainMove(&work->button[i]);
        }
        if (isEnd) {
            *sequence = BATTLE_RECORDER_BUTTON_SHOW_STEP_NEXT;
        }
        break;
    }
    case BATTLE_RECORDER_BUTTON_SHOW_STEP_NEXT:
        switch (work->buttonType) {
        case BATTLE_RECORDER_BUTTON_TYPE_SELECT:
        case BATTLE_RECORDER_BUTTON_TYPE_MENU:
            BattleRecorderSequence_SetNext(sequenceWork, BattleRecorderButtonSystem_Sequence_End);
            break;
        case BATTLE_RECORDER_BUTTON_TYPE_CHANGE_DISPLAY:
            BattleRecorderSequence_SetNext(sequenceWork, BattleRecorderButtonSystem_Sequence_Stack);
            break;
        default:
            BattleRecorderSequence_SetNext(sequenceWork, BattleRecorderButtonSystem_Sequence_End);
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

static void BattleRecorderButtonSystem_Sequence_Return(BattleRecorderSequence *sequenceWork, u32 *sequence,
                                                       void *workAddress) {
    BattleRecorderButtonSystem *work = workAddress;
    int i;

    switch (*sequence) {
    case BATTLE_RECORDER_BUTTON_RETURN_STEP_MOVE_OFFSCREEN:
        for (i = 0; i < work->buttonNumber; i++) {
            BattleRecorderPoint pos;

            BattleRecorderButtonWork_GetPosition(&work->button[i], &pos);
            pos.y = 224;
            BattleRecorderButtonWork_StartMove(&work->button[i], BATTLE_RECORDER_BUTTON_MOVE_TARGET_SLOW, &pos);
        }
        *sequence = BATTLE_RECORDER_BUTTON_RETURN_STEP_WAIT_MOVE;
        break;
    case BATTLE_RECORDER_BUTTON_RETURN_STEP_WAIT_MOVE: {
        BOOL isEnd = TRUE;

        for (i = 0; i < work->buttonNumber; i++) {
            isEnd &= BattleRecorderButtonWork_MainMove(&work->button[i]);
        }
        if (isEnd) {
            *sequence = BATTLE_RECORDER_BUTTON_RETURN_STEP_UNSTACK;
        }
        break;
    }
    case BATTLE_RECORDER_BUTTON_RETURN_STEP_UNSTACK:
        BattleRecorderSequence_SetNext(sequenceWork, BattleRecorderButtonSystem_Sequence_Unstack);
        break;
    }
}

enum {
    BATTLE_RECORDER_BUTTON_STACK_STEP_MOVE_STACK = 0,
    BATTLE_RECORDER_BUTTON_STACK_STEP_WAIT_MOVE = 1,
    BATTLE_RECORDER_BUTTON_STACK_STEP_PRINT_PROMPT = 2,
    BATTLE_RECORDER_BUTTON_STACK_STEP_NEXT = 3,
};

static void BattleRecorderButtonSystem_Sequence_Stack(BattleRecorderSequence *sequenceWork, u32 *sequence,
                                                      void *workAddress) {
    BattleRecorderButtonSystem *work = workAddress;
    int i;

    switch (*sequence) {
    case BATTLE_RECORDER_BUTTON_STACK_STEP_MOVE_STACK:
        for (i = 0; i < work->buttonStackNumber; i++) {
            if (i == work->buttonStackNumber - 1) {
                BattleRecorderButtonWork_StartMove(&work->buttonStack[i], BATTLE_RECORDER_BUTTON_MOVE_TO_MAIN,
                                                   &sStackPosition[0]);
            } else {
                BattleRecorderButtonWork_StartMove(&work->buttonStack[i], BATTLE_RECORDER_BUTTON_MOVE_TARGET_SLOW,
                                                   &sStackPosition[work->buttonStackNumber - i - 1]);
            }
        }
        *sequence = BATTLE_RECORDER_BUTTON_STACK_STEP_WAIT_MOVE;
        break;
    case BATTLE_RECORDER_BUTTON_STACK_STEP_WAIT_MOVE: {
        BOOL isEnd = TRUE;

        for (i = 0; i < work->buttonStackNumber; i++) {
            isEnd &= BattleRecorderButtonWork_MainMove(&work->buttonStack[i]);
        }
        if (isEnd) {
            BattleRecorderButtonSystem_SetStackPalette(work, BATTLE_RECORDER_BUTTON_STACK_ACTIVE_TOP);
            *sequence = BATTLE_RECORDER_BUTTON_STACK_STEP_PRINT_PROMPT;
        }
        break;
    }
    case BATTLE_RECORDER_BUTTON_STACK_STEP_PRINT_PROMPT: {
        BattleRecorderButtonWork *top = &work->buttonStack[work->buttonStackNumber - 1];
        u32 type = BattleRecorderButtonWork_GetParam(top, BATTLE_RECORDER_BUTTON_PARAM_TYPE);
        u16 messageID = BattleRecorderButtonWork_GetParam(top, BATTLE_RECORDER_BUTTON_PARAM_DATA2);

        if (type == BATTLE_RECORDER_BUTTON_TYPE_MENU) {
            if (work->text == NULL) {
                work->text = BattleRecorderText_Init(work->res, work->que, work->heapId);
            }
            BattleRecorderText_Print(work->text, work->res, messageID);
        }
        *sequence = BATTLE_RECORDER_BUTTON_STACK_STEP_NEXT;
        break;
    }
    case BATTLE_RECORDER_BUTTON_STACK_STEP_NEXT:
        switch (work->buttonType) {
        case BATTLE_RECORDER_BUTTON_TYPE_SELECT:
        case BATTLE_RECORDER_BUTTON_TYPE_MENU:
            BattleRecorderSequence_SetNext(sequenceWork, BattleRecorderButtonSystem_Sequence_Show);
            break;
        default:
            BattleRecorderSequence_SetNext(sequenceWork, BattleRecorderButtonSystem_Sequence_End);
        }
        break;
    }
}

enum {
    BATTLE_RECORDER_BUTTON_UNSTACK_STEP_MOVE_STACK = 0,
    BATTLE_RECORDER_BUTTON_UNSTACK_STEP_WAIT_MOVE = 1,
    BATTLE_RECORDER_BUTTON_UNSTACK_STEP_CHANGE = 2,
};

static void BattleRecorderButtonSystem_Sequence_Unstack(BattleRecorderSequence *sequenceWork, u32 *sequence,
                                                        void *workAddress) {
    BattleRecorderButtonSystem *work = workAddress;
    int i;

    switch (*sequence) {
    case BATTLE_RECORDER_BUTTON_UNSTACK_STEP_MOVE_STACK:
        for (i = 0; i < work->buttonStackNumber; i++) {
            if (i == work->buttonStackNumber - 1) {
                BattleRecorderPoint pos;

                pos.x =
                    BattleRecorderButtonData_GetParam(work->buttonStack[i].data, BATTLE_RECORDER_BUTTON_DATA_PARAM_X);
                pos.y =
                    BattleRecorderButtonData_GetParam(work->buttonStack[i].data, BATTLE_RECORDER_BUTTON_DATA_PARAM_Y);
                BattleRecorderButtonWork_StartMove(&work->buttonStack[i], BATTLE_RECORDER_BUTTON_MOVE_TO_SUB, &pos);
                BattleRecorderButtonWork_SetSoftPriority(&work->buttonStack[i], 1);
            } else {
                BattleRecorderButtonWork_StartMove(&work->buttonStack[i], BATTLE_RECORDER_BUTTON_MOVE_TARGET_SLOW,
                                                   &sStackPosition[work->buttonStackNumber - i - 2]);
            }
        }
        for (i = 0; i < work->buttonNumber; i++) {
            BattleRecorderButtonWork_SetSoftPriority(&work->button[i], 3);
        }
        *sequence = BATTLE_RECORDER_BUTTON_UNSTACK_STEP_WAIT_MOVE;
        break;
    case BATTLE_RECORDER_BUTTON_UNSTACK_STEP_WAIT_MOVE: {
        BOOL isEnd = TRUE;

        for (i = 0; i < work->buttonStackNumber; i++) {
            isEnd &= BattleRecorderButtonWork_MainMove(&work->buttonStack[i]);
        }
        if (isEnd) {
            BattleRecorderButtonSystem_SetStackPalette(work, BATTLE_RECORDER_BUTTON_STACK_ACTIVE_TOP_TWO);
            *sequence = BATTLE_RECORDER_BUTTON_UNSTACK_STEP_CHANGE;
        }
        break;
    }
    case BATTLE_RECORDER_BUTTON_UNSTACK_STEP_CHANGE:
        BattleRecorderSequence_SetNext(sequenceWork, BattleRecorderButtonSystem_Sequence_Change);
        break;
    }
}

enum {
    BATTLE_RECORDER_BUTTON_END_STEP_REPORT_INPUT = 0,
};

static void BattleRecorderButtonSystem_Sequence_End(BattleRecorderSequence *sequenceWork, u32 *sequence,
                                                    void *workAddress) {
    BattleRecorderButtonSystem *work = workAddress;

    switch (*sequence) {
    case BATTLE_RECORDER_BUTTON_END_STEP_REPORT_INPUT:
        if (work->isValid) {
            switch (work->buttonType) {
            case BATTLE_RECORDER_BUTTON_TYPE_SELECT:
            case BATTLE_RECORDER_BUTTON_TYPE_MENU:
            case BATTLE_RECORDER_BUTTON_TYPE_RETURN:
                break;
            case BATTLE_RECORDER_BUTTON_TYPE_EXIT:
                work->input = BATTLE_RECORDER_BUTTON_INPUT_EXIT;
                break;
            case BATTLE_RECORDER_BUTTON_TYPE_CHANGE_DISPLAY:
                work->input = BATTLE_RECORDER_BUTTON_INPUT_SELECT;
                break;
            }
        }
        BattleRecorderSequence_SetNext(sequenceWork, BattleRecorderButtonSystem_Sequence_Main);
        break;
    }
}

enum {
    BATTLE_RECORDER_BUTTON_INFO_STEP_PRINT = 0,
    BATTLE_RECORDER_BUTTON_INFO_STEP_WAIT_FRAME = 1,
    BATTLE_RECORDER_BUTTON_INFO_STEP_RETURN_TO_INPUT = 2,
};

static void BattleRecorderButtonSystem_Sequence_Info(BattleRecorderSequence *sequenceWork, u32 *sequence,
                                                     void *workAddress) {
    BattleRecorderButtonSystem *work = workAddress;

    switch (*sequence) {
    case BATTLE_RECORDER_BUTTON_INFO_STEP_PRINT: {
        u32 messageID =
            BattleRecorderButtonWork_GetParam(&work->button[work->trgIdx], BATTLE_RECORDER_BUTTON_PARAM_UNVALID_DATA);

        if (work->text == NULL) {
            work->text = BattleRecorderText_Init(work->res, work->que, work->heapId);
        }
        BattleRecorderText_Print(work->text, work->res, messageID);
        *sequence = BATTLE_RECORDER_BUTTON_INFO_STEP_WAIT_FRAME;
        break;
    }
    case BATTLE_RECORDER_BUTTON_INFO_STEP_WAIT_FRAME:
        *sequence = BATTLE_RECORDER_BUTTON_INFO_STEP_RETURN_TO_INPUT;
        break;
    case BATTLE_RECORDER_BUTTON_INFO_STEP_RETURN_TO_INPUT:
        BattleRecorderSequence_SetNext(sequenceWork, BattleRecorderButtonSystem_Sequence_Main);
        break;
    }
}

enum {
    BATTLE_RECORDER_BUTTON_OPEN_STEP_MOVE_IN = 0,
    BATTLE_RECORDER_BUTTON_OPEN_STEP_WAIT_MOVE = 1,
    BATTLE_RECORDER_BUTTON_OPEN_STEP_START = 2,
};

static void BattleRecorderButtonSystem_Sequence_Open(BattleRecorderSequence *sequenceWork, u32 *sequence,
                                                     void *workAddress) {
    BattleRecorderButtonSystem *work = workAddress;
    int i;

    switch (*sequence) {
    case BATTLE_RECORDER_BUTTON_OPEN_STEP_MOVE_IN:
        for (i = 0; i < work->buttonNumber; i++) {
            BattleRecorderPoint pos;

            pos.x = BattleRecorderButtonWork_GetParam(&work->button[i], BATTLE_RECORDER_BUTTON_PARAM_X);
            pos.y = BattleRecorderButtonWork_GetParam(&work->button[i], BATTLE_RECORDER_BUTTON_PARAM_Y);
            BattleRecorderButtonWork_StartMove(&work->button[i], BATTLE_RECORDER_BUTTON_MOVE_TARGET_SLOW, &pos);
        }
        *sequence = BATTLE_RECORDER_BUTTON_OPEN_STEP_WAIT_MOVE;
        break;
    case BATTLE_RECORDER_BUTTON_OPEN_STEP_WAIT_MOVE: {
        BOOL isEnd = TRUE;

        for (i = 0; i < work->buttonNumber; i++) {
            isEnd &= BattleRecorderButtonWork_MainMove(&work->button[i]);
        }
        if (isEnd) {
            *sequence = BATTLE_RECORDER_BUTTON_OPEN_STEP_START;
        }
        break;
    }
    case BATTLE_RECORDER_BUTTON_OPEN_STEP_START:
        BattleRecorderSequence_SetNext(sequenceWork, BattleRecorderButtonSystem_Sequence_Start);
        break;
    }
}

enum {
    BATTLE_RECORDER_BUTTON_CLOSE_STEP_MOVE_OUT = 0,
    BATTLE_RECORDER_BUTTON_CLOSE_STEP_WAIT_MOVE = 1,
    BATTLE_RECORDER_BUTTON_CLOSE_STEP_END = 2,
};

static void BattleRecorderButtonSystem_Sequence_Close(BattleRecorderSequence *sequenceWork, u32 *sequence,
                                                      void *workAddress) {
    BattleRecorderButtonSystem *work = workAddress;
    int i;

    switch (*sequence) {
    case BATTLE_RECORDER_BUTTON_CLOSE_STEP_MOVE_OUT:
        for (i = 0; i < work->buttonNumber; i++) {
            BattleRecorderPoint pos;

            BattleRecorderButtonWork_GetPosition(&work->button[i], &pos);
            pos.y = 224;
            BattleRecorderButtonWork_StartMove(&work->button[i], BATTLE_RECORDER_BUTTON_MOVE_TARGET_SLOW, &pos);
        }
        *sequence = BATTLE_RECORDER_BUTTON_CLOSE_STEP_WAIT_MOVE;
        break;
    case BATTLE_RECORDER_BUTTON_CLOSE_STEP_WAIT_MOVE: {
        BOOL isEnd = TRUE;

        for (i = 0; i < work->buttonNumber; i++) {
            isEnd &= BattleRecorderButtonWork_MainMove(&work->button[i]);
        }
        if (isEnd) {
            *sequence = BATTLE_RECORDER_BUTTON_CLOSE_STEP_END;
        }
        break;
    }
    case BATTLE_RECORDER_BUTTON_CLOSE_STEP_END:
        BattleRecorderSequence_SetNext(sequenceWork, BattleRecorderButtonSystem_Sequence_End);
        break;
    }
}

static void BattleRecorderButtonWork_Init(BattleRecorderButtonWork *work, const BattleRecorderButtonData *data,
                                          CellActorUnit *unit, BmpOamSystem *bmpoam, BattleRecorderResource *res,
                                          const StringBuf *str, u32 objID, HeapID heapId) {
    // GFL_ASSERT written out: the game prints the names this code had before, for p_work (p_wk)
    if (!(work->is_use == FALSE)) {
        GFL_DebugAssertFail("", 0, "p_wk->is_use == FALSE");
    }
    MI_CpuFill8(work, 0, sizeof(BattleRecorderButtonWork));
    work->is_use = TRUE;
    work->display = CELL_ACTOR_SURFACE_SUB;
    work->data = data;
    work->objID = objID;
    work->res = res;
    work->heapId = heapId;
    work->unit = unit;
    work->bmpoam = bmpoam;
    work->str = GFL_StringBufClone(str, heapId);
    {
        CellActorSetup setup;
        BattleRecorderResourceObjData obj;

        MI_CpuFill8(&setup, 0, sizeof(CellActorSetup));
        setup.x = BattleRecorderButtonData_GetParam(work->data, BATTLE_RECORDER_BUTTON_DATA_PARAM_X);
        setup.y = BattleRecorderButtonData_GetParam(work->data, BATTLE_RECORDER_BUTTON_DATA_PARAM_Y);
        setup.sequence = BattleRecorderButtonData_GetParam(work->data, BATTLE_RECORDER_BUTTON_DATA_PARAM_ANMSEQ);
        setup.priority = 1;
        BattleRecorderResource_GetObjData(res, work->objID + 1, &obj);
        work->button = BattleRecorderButton_Init(&setup, work->str, 160, work->display, unit, bmpoam,
                                                 BattleRecorderResource_GetFont(res), &obj, HEAPID_TAIL(heapId));
    }
}

static void BattleRecorderButtonWork_Exit(BattleRecorderButtonWork *work) {
    if (work->is_use) {
        GFL_StringBufFree(work->str);
        BattleRecorderButton_Exit(work->button);
        MI_CpuFill8(work, 0, sizeof(BattleRecorderButtonWork));
    }
}

static BOOL BattleRecorderButtonWork_GetTrg(const BattleRecorderButtonWork *work, u32 x, u32 y) {
    if (work->is_use) {
        return BattleRecorderButton_GetHit(work->button, x, y);
    }
    return FALSE;
}

static void BattleRecorderButtonWork_StartMove(BattleRecorderButtonWork *work, u32 type,
                                               const BattleRecorderPoint *position) {
    work->seq = 0;
    if (position != NULL) {
        work->target = *position;
    }
    switch (type) {
    case BATTLE_RECORDER_BUTTON_MOVE_TARGET:
        work->moveFunction = BattleRecorderButtonWork_Move_Target;
        break;
    case BATTLE_RECORDER_BUTTON_MOVE_RETURN:
        work->moveFunction = BattleRecorderButtonWork_Move_Return;
        break;
    case BATTLE_RECORDER_BUTTON_MOVE_TO_MAIN:
        work->moveFunction = BattleRecorderButtonWork_Move_ToMain;
        break;
    case BATTLE_RECORDER_BUTTON_MOVE_TO_SUB:
        work->moveFunction = BattleRecorderButtonWork_Move_ToSub;
        break;
    case BATTLE_RECORDER_BUTTON_MOVE_TARGET_SLOW:
        work->moveFunction = BattleRecorderButtonWork_Move_TargetSlow;
        break;
    }
}

static BOOL BattleRecorderButtonWork_MainMove(BattleRecorderButtonWork *work) {
    if (work->moveFunction != NULL) {
        BOOL ret = work->moveFunction(work);

        if (ret) {
            work->moveFunction = NULL;
        }
        if (work->follow != NULL) {
            s16 x, y;

            BattleRecorderButton_GetPosition(work->button, &x, &y);
            work->follow->x = x + 80;
            work->follow->y = y;
        }
        return ret;
    }
    return TRUE;
}

static void BattleRecorderButtonWork_ChangeDisplay(BattleRecorderButtonWork *work, u32 display) {
    if (work->display != display) {
        s16 x, y;
        u8 softPriority, bgPriority;
        s32 ofs;
        CellActorSetup setup;
        BattleRecorderResourceObjData obj;
        Font *font;

        work->display = display;
        BattleRecorderButton_GetPosition(work->button, &x, &y);
        softPriority = BattleRecorderButton_GetSoftPriority(work->button);
        bgPriority = BattleRecorderButton_GetBgPriority(work->button);
        BattleRecorderButton_Exit(work->button);
        work->follow = NULL;

        if (display == CELL_ACTOR_SURFACE_MAIN) {
            ofs = 512;
        } else {
            ofs = -512;
        }
        MI_CpuFill8(&setup, 0, sizeof(CellActorSetup));
        setup.x = x;
        setup.y = y + ofs;
        setup.sequence = BattleRecorderButtonData_GetParam(work->data, BATTLE_RECORDER_BUTTON_DATA_PARAM_ANMSEQ);
        setup.priority = softPriority;
        setup.bgPriority = bgPriority;
        BattleRecorderResource_GetObjData(work->res, work->objID + display, &obj);
        font = BattleRecorderResource_GetFont(work->res);
        // The message data and the label's message ID are read and left unused: the label is kept
        BattleRecorderResource_GetMessageData(work->res);
        BattleRecorderButtonData_GetParam(work->data, BATTLE_RECORDER_BUTTON_DATA_PARAM_MSGID);
        work->button = BattleRecorderButton_Init(&setup, work->str, 160, display, work->unit, work->bmpoam, font, &obj,
                                                 work->heapId);
    }
}

static void BattleRecorderButtonWork_Copy(const BattleRecorderButtonSystem *system, BattleRecorderButtonWork *p_dst,
                                          const BattleRecorderButtonWork *cp_src, u32 display) {
    GFL_ASSERT(p_dst->is_use == FALSE);
    GFL_ASSERT(cp_src->is_use == TRUE);
    *p_dst = *cp_src;
    if (cp_src->display != display) {
        BattleRecorderButtonWork_ChangeDisplay(p_dst, display);
    }
}

static void BattleRecorderButtonWork_SetStackPosition(BattleRecorderButtonWork *work, u16 idx) {
    s16 x = BattleRecorderButtonData_GetParam(work->data, BATTLE_RECORDER_BUTTON_DATA_PARAM_X);

    BattleRecorderButton_SetPosition(work->button, x, 169 - idx * 16);
}

static void BattleRecorderButtonWork_GetPosition(const BattleRecorderButtonWork *work, BattleRecorderPoint *position) {
    s16 x, y;

    BattleRecorderButton_GetPosition(work->button, &x, &y);
    position->x = x;
    position->y = y;
}

static void BattleRecorderButtonWork_SetPositionY(BattleRecorderButtonWork *work, s16 y) {
    s16 x = BattleRecorderButtonData_GetParam(work->data, BATTLE_RECORDER_BUTTON_DATA_PARAM_X);

    BattleRecorderButton_SetPosition(work->button, x, y);
}

static u32 BattleRecorderButtonWork_GetParam(const BattleRecorderButtonWork *work, u32 paramID) {
    u32 ret;

    switch (paramID) {
    case BATTLE_RECORDER_BUTTON_PARAM_TYPE:
        ret = BattleRecorderButtonData_GetParam(work->data, BATTLE_RECORDER_BUTTON_DATA_PARAM_TYPE);
        break;
    case BATTLE_RECORDER_BUTTON_PARAM_DATA1:
        ret = BattleRecorderButtonData_GetParam(work->data, BATTLE_RECORDER_BUTTON_DATA_PARAM_DATA1);
        break;
    case BATTLE_RECORDER_BUTTON_PARAM_DATA2:
        ret = BattleRecorderButtonData_GetParam(work->data, BATTLE_RECORDER_BUTTON_DATA_PARAM_DATA2);
        break;
    case BATTLE_RECORDER_BUTTON_PARAM_UNVALID_TYPE:
        ret = BattleRecorderButtonData_GetParam(work->data, BATTLE_RECORDER_BUTTON_DATA_PARAM_UNVALID_TYPE);
        break;
    case BATTLE_RECORDER_BUTTON_PARAM_UNVALID_DATA:
        ret = BattleRecorderButtonData_GetParam(work->data, BATTLE_RECORDER_BUTTON_DATA_PARAM_UNVALID_DATA);
        break;
    case BATTLE_RECORDER_BUTTON_PARAM_VALID:
        ret = BattleRecorderButtonData_GetParam(work->data, BATTLE_RECORDER_BUTTON_DATA_PARAM_VALID);
        break;
    case BATTLE_RECORDER_BUTTON_PARAM_MENUID:
        ret = BattleRecorderButtonData_GetParam(work->data, BATTLE_RECORDER_BUTTON_DATA_PARAM_MENUID);
        break;
    case BATTLE_RECORDER_BUTTON_PARAM_VALID_TYPE:
        ret = BattleRecorderButtonData_GetParam(work->data, BATTLE_RECORDER_BUTTON_DATA_PARAM_VALID_TYPE);
        break;
    case BATTLE_RECORDER_BUTTON_PARAM_X:
        ret = BattleRecorderButtonData_GetParam(work->data, BATTLE_RECORDER_BUTTON_DATA_PARAM_X);
        break;
    case BATTLE_RECORDER_BUTTON_PARAM_Y:
        ret = BattleRecorderButtonData_GetParam(work->data, BATTLE_RECORDER_BUTTON_DATA_PARAM_Y);
        break;
    default:
        GFL_ASSERT(0);
        ret = 0;
    }
    return ret;
}

static void BattleRecorderButtonWork_SetSoftPriority(BattleRecorderButtonWork *work, u16 priority) {
    BattleRecorderButton_SetSoftPriority(work->button, priority);
}

static void BattleRecorderButtonWork_SetBgPriority(BattleRecorderButtonWork *work, u32 priority) {
    BattleRecorderButton_SetBgPriority(work->button, priority);
}

static void BattleRecorderButtonWork_SetPalette(BattleRecorderButtonWork *work, u32 plt) {
    BattleRecorderButton_SetPalette(work->button, plt);
}

static void BattleRecorderButtonWork_SetFollow(BattleRecorderButtonWork *work, BattleRecorderPoint *position) {
    work->follow = position;
}

enum {
    BATTLE_RECORDER_BUTTON_TARGET_STEP_SETUP = 0,
    BATTLE_RECORDER_BUTTON_TARGET_STEP_MOVE = 1,
    BATTLE_RECORDER_BUTTON_TARGET_STEP_END = 2,
};

static BOOL BattleRecorderButtonWork_Move_Target(BattleRecorderButtonWork *work) {
    switch (work->seq) {
    case BATTLE_RECORDER_BUTTON_TARGET_STEP_SETUP: {
        BattleRecorderPoint pos;

        BattleRecorderButtonWork_GetPosition(work, &pos);
        work->start = pos.y;
        work->end = work->target.y;
        work->count = 0;
        work->max = 10;
        work->seq = BATTLE_RECORDER_BUTTON_TARGET_STEP_MOVE;
        break;
    }
    case BATTLE_RECORDER_BUTTON_TARGET_STEP_MOVE: {
        s16 y = work->start + (work->end - work->start) * work->count / work->max;
        s16 x;

        BattleRecorderButton_GetPosition(work->button, &x, NULL);
        BattleRecorderButton_SetPosition(work->button, x, y);
        if (work->count++ >= work->max) {
            work->seq = BATTLE_RECORDER_BUTTON_TARGET_STEP_END;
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

static BOOL BattleRecorderButtonWork_Move_Return(BattleRecorderButtonWork *work) {
    switch (work->seq) {
    case BATTLE_RECORDER_BUTTON_MOVE_RETURN_STEP_SETUP: {
        BattleRecorderPoint pos;
        s16 end;

        BattleRecorderButtonWork_GetPosition(work, &pos);
        end = BattleRecorderButtonData_GetParam(work->data, BATTLE_RECORDER_BUTTON_DATA_PARAM_Y);
        work->start = pos.y;
        work->end = end;
        work->count = 0;
        work->max = 16;
        work->seq = BATTLE_RECORDER_BUTTON_MOVE_RETURN_STEP_MOVE;
        break;
    }
    case BATTLE_RECORDER_BUTTON_MOVE_RETURN_STEP_MOVE: {
        s16 y = work->start + (work->end - work->start) * work->count / work->max;
        s16 x;

        BattleRecorderButton_GetPosition(work->button, &x, NULL);
        BattleRecorderButton_SetPosition(work->button, x, y);
        if (work->count++ >= work->max) {
            work->seq = BATTLE_RECORDER_BUTTON_MOVE_RETURN_STEP_END;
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

static BOOL BattleRecorderButtonWork_Move_ToMain(BattleRecorderButtonWork *work) {
    switch (work->seq) {
    case BATTLE_RECORDER_BUTTON_TO_MAIN_STEP_SETUP_OFFSCREEN: {
        BattleRecorderPoint pos;

        BattleRecorderButtonWork_GetPosition(work, &pos);
        work->start = pos.y;
        work->end = -32;
        work->count = 0;
        work->max = 14;
        work->seq = BATTLE_RECORDER_BUTTON_TO_MAIN_STEP_MOVE_OFFSCREEN;
        break;
    }
    case BATTLE_RECORDER_BUTTON_TO_MAIN_STEP_MOVE_OFFSCREEN: {
        s16 y = work->start + (work->end - work->start) * work->count / work->max;
        s16 x;

        BattleRecorderButton_GetPosition(work->button, &x, NULL);
        BattleRecorderButton_SetPosition(work->button, x, y);
        if (work->count++ >= work->max) {
            work->seq = BATTLE_RECORDER_BUTTON_TO_MAIN_STEP_CHANGE_SCREEN;
        }
        break;
    }
    case BATTLE_RECORDER_BUTTON_TO_MAIN_STEP_CHANGE_SCREEN:
        BattleRecorderButtonWork_ChangeDisplay(work, CELL_ACTOR_SURFACE_MAIN);
        work->seq = BATTLE_RECORDER_BUTTON_TO_MAIN_STEP_SETUP_TARGET;
        break;
    case BATTLE_RECORDER_BUTTON_TO_MAIN_STEP_SETUP_TARGET: {
        BattleRecorderPoint pos;

        BattleRecorderButtonWork_GetPosition(work, &pos);
        work->start = pos.y;
        work->end = work->target.y;
        work->count = 0;
        work->max = 14;
        work->seq = BATTLE_RECORDER_BUTTON_TO_MAIN_STEP_MOVE_TARGET;
        break;
    }
    case BATTLE_RECORDER_BUTTON_TO_MAIN_STEP_MOVE_TARGET: {
        s16 y = work->start + (work->end - work->start) * work->count / work->max;
        s16 x;

        BattleRecorderButton_GetPosition(work->button, &x, NULL);
        BattleRecorderButton_SetPosition(work->button, x, y);
        if (work->count++ >= work->max) {
            work->seq = BATTLE_RECORDER_BUTTON_TO_MAIN_STEP_END;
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

static BOOL BattleRecorderButtonWork_Move_ToSub(BattleRecorderButtonWork *work) {
    switch (work->seq) {
    case BATTLE_RECORDER_BUTTON_TO_SUB_STEP_SETUP_OFFSCREEN: {
        BattleRecorderPoint pos;

        BattleRecorderButtonWork_GetPosition(work, &pos);
        work->start = pos.y;
        work->end = 224;
        work->count = 0;
        work->max = 14;
        work->seq = BATTLE_RECORDER_BUTTON_TO_SUB_STEP_MOVE_OFFSCREEN;
        break;
    }
    case BATTLE_RECORDER_BUTTON_TO_SUB_STEP_MOVE_OFFSCREEN: {
        s16 y = work->start + (work->end - work->start) * work->count / work->max;
        s16 x;

        BattleRecorderButton_GetPosition(work->button, &x, NULL);
        BattleRecorderButton_SetPosition(work->button, x, y);
        if (work->count++ >= work->max) {
            work->seq = BATTLE_RECORDER_BUTTON_TO_SUB_STEP_CHANGE_SCREEN;
        }
        break;
    }
    case BATTLE_RECORDER_BUTTON_TO_SUB_STEP_CHANGE_SCREEN:
        BattleRecorderButtonWork_ChangeDisplay(work, CELL_ACTOR_SURFACE_SUB);
        work->seq = BATTLE_RECORDER_BUTTON_TO_SUB_STEP_SETUP_TARGET;
        break;
    case BATTLE_RECORDER_BUTTON_TO_SUB_STEP_SETUP_TARGET: {
        BattleRecorderPoint pos;

        BattleRecorderButtonWork_GetPosition(work, &pos);
        work->start = pos.y;
        work->end = work->target.y;
        work->count = 0;
        work->max = 14;
        work->seq = BATTLE_RECORDER_BUTTON_TO_SUB_STEP_MOVE_TARGET;
        break;
    }
    case BATTLE_RECORDER_BUTTON_TO_SUB_STEP_MOVE_TARGET: {
        s16 y = work->start + (work->end - work->start) * work->count / work->max;
        s16 x;

        BattleRecorderButton_GetPosition(work->button, &x, NULL);
        BattleRecorderButton_SetPosition(work->button, x, y);
        if (work->count++ >= work->max) {
            work->seq = BATTLE_RECORDER_BUTTON_TO_SUB_STEP_END;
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

static BOOL BattleRecorderButtonWork_Move_TargetSlow(BattleRecorderButtonWork *work) {
    switch (work->seq) {
    case BATTLE_RECORDER_BUTTON_TARGET_SLOW_STEP_SETUP: {
        BattleRecorderPoint pos;

        BattleRecorderButtonWork_GetPosition(work, &pos);
        work->start = pos.y;
        work->end = work->target.y;
        work->count = 0;
        work->max = 26;
        work->seq = BATTLE_RECORDER_BUTTON_TARGET_SLOW_STEP_MOVE;
        break;
    }
    case BATTLE_RECORDER_BUTTON_TARGET_SLOW_STEP_MOVE: {
        s16 y = work->start + (work->end - work->start) * work->count / work->max;
        s16 x;

        BattleRecorderButton_GetPosition(work->button, &x, NULL);
        BattleRecorderButton_SetPosition(work->button, x, y);
        if (work->count++ >= work->max) {
            work->seq = BATTLE_RECORDER_BUTTON_TARGET_SLOW_STEP_END;
        }
        break;
    }
    case BATTLE_RECORDER_BUTTON_TARGET_SLOW_STEP_END:
        return TRUE;
    }
    return FALSE;
}

BattleRecorderButton *BattleRecorderButton_InitEx(const CellActorSetup *setup, u16 messageID, u16 width, u32 display,
                                                  CellActorUnit *unit, BmpOamSystem *bmpoam, Font *font,
                                                  MessageData *msg, const BattleRecorderResourceObjData *obj,
                                                  HeapID heapId) {
    StringBuf *str = GFL_MessageDataLoadStringBufferNew(msg, messageID);
    BattleRecorderButton *work = BattleRecorderButton_Init(setup, str, width, display, unit, bmpoam, font, obj, heapId);

    GFL_StringBufFree(str);
    return work;
}

BattleRecorderButton *BattleRecorderButton_Init(const CellActorSetup *setup, const StringBuf *str, u16 width,
                                                u32 display, CellActorUnit *unit, BmpOamSystem *bmpoam, Font *font,
                                                const BattleRecorderResourceObjData *obj, HeapID heapId) {
    BattleRecorderButton *work = GFL_HeapAllocate(heapId, sizeof(BattleRecorderButton), FALSE, "br_btn.c", 2618);
    BmpOamActorSetup actorSetup;

    MI_CpuFill8(work, 0, sizeof(BattleRecorderButton));
    work->width = width;
    work->display = display;
    work->cellActorWork = CellActor_Create(unit, obj->character, obj->plt, obj->cell, setup, display, heapId);
    CellActor_SetObjMode(work->cellActorWork, TRUE);
    work->bmp = GFL_BitmapCreate(work->width / 8, 2, 0x20, heapId);
    GFL_TextRendererDrawToBitmapEx(work->bmp, 1, 0, str, font, 0x3da0);

    MI_CpuFill8(&actorSetup, 0, sizeof(BmpOamActorSetup));
    actorSetup.bitmap = work->bmp;
    actorSetup.x = setup->x + 32;
    actorSetup.y = setup->y - 8;
    actorSetup.palette = obj->plt;
    actorSetup.priority = setup->priority - 1;
    actorSetup.surface = display;
    actorSetup.vramType = display;
    actorSetup.bgPriority = setup->bgPriority;
    actorSetup.paletteOffset = 1;
    work->oam = BmpOam_ActorAdd(bmpoam, &actorSetup);
    BmpOam_ActorBmpTrans(work->oam);
    BmpOam_ActorSetObjMode(work->oam, GX_OAM_MODE_XLU);
    return work;
}

void BattleRecorderButton_Exit(BattleRecorderButton *work) {
    BmpOam_ActorDel(work->oam);
    GFL_BitmapFree(work->bmp);
    CellActor_Delete(work->cellActorWork);
    GFL_HeapFree(work);
}

BOOL BattleRecorderButton_GetTrg(const BattleRecorderButton *work, u32 x, u32 y) {
    BOOL ret = BattleRecorderButton_GetHit(work, x, y);

    if (ret) {
        GFL_SoundSEPlay(0x703);
    }
    return ret;
}

// Whether the point is on the button, each range tested as one unsigned comparison
BOOL BattleRecorderButton_GetHit(const BattleRecorderButton *work, u32 x, u32 y) {
    CellActorPosition pos;
    s32 left, right, top, bottom;

    CellActor_GetSurfacePosition(work->cellActorWork, &pos, work->display);
    left = pos.x;
    right = pos.x + work->width;
    top = pos.y - 16;
    bottom = pos.y + 16;
    return ((u32)(x - left) <= (u32)(right - left)) & ((u32)(y - top) <= (u32)(bottom - top));
}

static void BattleRecorderButton_SetPosition(BattleRecorderButton *work, s16 x, s16 y) {
    CellActorPosition pos;

    pos.x = x;
    pos.y = y;
    CellActor_SetSurfacePosition(work->cellActorWork, &pos, work->display);
    BmpOam_ActorSetPosition(work->oam, pos.x + 32, pos.y - 8);
}

static void BattleRecorderButton_GetPosition(const BattleRecorderButton *work, s16 *x, s16 *y) {
    CellActorPosition pos;

    CellActor_GetSurfacePosition(work->cellActorWork, &pos, work->display);
    if (x != NULL) {
        *x = pos.x;
    }
    if (y != NULL) {
        *y = pos.y;
    }
}

static void BattleRecorderButton_SetSoftPriority(BattleRecorderButton *work, u8 priority) {
    CellActor_SetPriority(work->cellActorWork, priority);
    BmpOam_ActorSetPriority(work->oam, priority - 1);
}

static u8 BattleRecorderButton_GetSoftPriority(const BattleRecorderButton *work) {
    return CellActor_GetPriority(work->cellActorWork);
}

static void BattleRecorderButton_SetBgPriority(BattleRecorderButton *work, u8 priority) {
    CellActor_SetBgPriority(work->cellActorWork, priority);
    BmpOam_ActorSetBgPriority(work->oam, priority);
}

static u8 BattleRecorderButton_GetBgPriority(const BattleRecorderButton *work) {
    return CellActor_GetBgPriority(work->cellActorWork);
}

static void BattleRecorderButton_SetPalette(BattleRecorderButton *work, u32 plt) {
    CellActor_SetPalette(work->cellActorWork, (u8)plt, 0);
    BmpOam_ActorSetPaletteOffset(work->oam, (u8)(plt + 1));
}
