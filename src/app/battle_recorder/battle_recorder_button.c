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
    BOOL (*moveFunction)(struct BattleRecorderButtonWork *p_work);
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
    u8 button_max;
    u8 button_number;
    u8 button_stack_max;
    u8 button_stack_number;
    BattleRecorderButtonWork *button_stack;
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
static const BattleRecorderPoint sc_stack_position[] = {
    { 42, 169 },
    { 42, 153 },
    { 42, 137 },
    { 42, 121 },
};

static void BattleRecorderButtonSystem_PushStack(BattleRecorderButtonSystem *p_work,
                                                 const BattleRecorderButtonWork *cp_button, u32 display);
static BOOL BattleRecorderButtonSystem_PopStack(BattleRecorderButtonSystem *p_work, BattleRecorderButtonWork *p_button);
static void BattleRecorderButtonSystem_LoadMenu(BattleRecorderButtonSystem *p_work, u32 menuID,
                                                const BattleRecorderPoint *cp_position);
static void BattleRecorderButtonRecovery_Push(BattleRecorderButtonRecovery *p_work, u16 menuID, u16 buttonID);
static void BattleRecorderButtonRecovery_Pop(BattleRecorderButtonRecovery *p_work);
static void BattleRecorderButtonSystem_SetStackPalette(BattleRecorderButtonSystem *p_work, u32 mode);
static void BattleRecorderButtonSystem_Sequence_Start(BattleRecorderSequence *p_seqwk, u32 *p_sequence,
                                                      void *p_work_adrs);
static void BattleRecorderButtonSystem_Sequence_Main(BattleRecorderSequence *p_seqwk, u32 *p_sequence,
                                                     void *p_work_adrs);
static void BattleRecorderButtonSystem_Sequence_Hide(BattleRecorderSequence *p_seqwk, u32 *p_sequence,
                                                     void *p_work_adrs);
static void BattleRecorderButtonSystem_Sequence_Change(BattleRecorderSequence *p_seqwk, u32 *p_sequence,
                                                       void *p_work_adrs);
static void BattleRecorderButtonSystem_Sequence_Show(BattleRecorderSequence *p_seqwk, u32 *p_sequence,
                                                     void *p_work_adrs);
static void BattleRecorderButtonSystem_Sequence_Return(BattleRecorderSequence *p_seqwk, u32 *p_sequence,
                                                       void *p_work_adrs);
static void BattleRecorderButtonSystem_Sequence_Stack(BattleRecorderSequence *p_seqwk, u32 *p_sequence,
                                                      void *p_work_adrs);
static void BattleRecorderButtonSystem_Sequence_Unstack(BattleRecorderSequence *p_seqwk, u32 *p_sequence,
                                                        void *p_work_adrs);
static void BattleRecorderButtonSystem_Sequence_End(BattleRecorderSequence *p_seqwk, u32 *p_sequence,
                                                    void *p_work_adrs);
static void BattleRecorderButtonSystem_Sequence_Info(BattleRecorderSequence *p_seqwk, u32 *p_sequence,
                                                     void *p_work_adrs);
static void BattleRecorderButtonSystem_Sequence_Open(BattleRecorderSequence *p_seqwk, u32 *p_sequence,
                                                     void *p_work_adrs);
static void BattleRecorderButtonSystem_Sequence_Close(BattleRecorderSequence *p_seqwk, u32 *p_sequence,
                                                      void *p_work_adrs);
static void BattleRecorderButtonWork_Init(BattleRecorderButtonWork *p_work, const BattleRecorderButtonData *cp_data,
                                          CellActorUnit *unit, BmpOamSystem *bmpoam, BattleRecorderResource *res,
                                          const StringBuf *str, u32 objID, HeapID heapId);
static void BattleRecorderButtonWork_Exit(BattleRecorderButtonWork *p_work);
static BOOL BattleRecorderButtonWork_GetTrg(const BattleRecorderButtonWork *cp_work, u32 x, u32 y);
static void BattleRecorderButtonWork_StartMove(BattleRecorderButtonWork *p_work, u32 type,
                                               const BattleRecorderPoint *cp_position);
static BOOL BattleRecorderButtonWork_MainMove(BattleRecorderButtonWork *p_work);
static void BattleRecorderButtonWork_ChangeDisplay(BattleRecorderButtonWork *p_work, u32 display);
static void BattleRecorderButtonWork_Copy(const BattleRecorderButtonSystem *cp_system, BattleRecorderButtonWork *p_dst,
                                          const BattleRecorderButtonWork *cp_src, u32 display);
static void BattleRecorderButtonWork_SetStackPosition(BattleRecorderButtonWork *p_work, u16 idx);
static void BattleRecorderButtonWork_GetPosition(const BattleRecorderButtonWork *cp_work,
                                                 BattleRecorderPoint *p_position);
static void BattleRecorderButtonWork_SetPositionY(BattleRecorderButtonWork *p_work, s16 y);
static u32 BattleRecorderButtonWork_GetParam(const BattleRecorderButtonWork *cp_work, u32 paramID);
static void BattleRecorderButtonWork_SetSoftPriority(BattleRecorderButtonWork *p_work, u16 priority);
static void BattleRecorderButtonWork_SetBgPriority(BattleRecorderButtonWork *p_work, u32 priority);
static void BattleRecorderButtonWork_SetPalette(BattleRecorderButtonWork *p_work, u32 plt);
static void BattleRecorderButtonWork_SetFollow(BattleRecorderButtonWork *p_work, BattleRecorderPoint *p_position);
static BOOL BattleRecorderButtonWork_Move_Target(BattleRecorderButtonWork *p_work);
static BOOL BattleRecorderButtonWork_Move_Return(BattleRecorderButtonWork *p_work);
static BOOL BattleRecorderButtonWork_Move_ToMain(BattleRecorderButtonWork *p_work);
static BOOL BattleRecorderButtonWork_Move_ToSub(BattleRecorderButtonWork *p_work);
static BOOL BattleRecorderButtonWork_Move_TargetSlow(BattleRecorderButtonWork *p_work);
static void BattleRecorderButton_SetPosition(BattleRecorderButton *p_work, s16 x, s16 y);
static void BattleRecorderButton_GetPosition(const BattleRecorderButton *cp_work, s16 *p_x, s16 *p_y);
static void BattleRecorderButton_SetSoftPriority(BattleRecorderButton *p_work, u8 priority);
static u8 BattleRecorderButton_GetSoftPriority(const BattleRecorderButton *cp_work);
static void BattleRecorderButton_SetBgPriority(BattleRecorderButton *p_work, u8 priority);
static u8 BattleRecorderButton_GetBgPriority(const BattleRecorderButton *cp_work);
static void BattleRecorderButton_SetPalette(BattleRecorderButton *p_work, u32 plt);

BattleRecorderButtonSystem *BattleRecorderButtonSystem_Init(int menuID, CellActorUnit *unit,
                                                            BattleRecorderResource *res,
                                                            BattleRecorderRecordInfo *recordInfo,
                                                            BattleRecorderButtonRecovery *recovery,
                                                            BattleRecorderBallEffect *ballEffect, HeapID heapId) {
    BattleRecorderButtonSystem *p_work;
    int i;

    // GFL_ASSERT written out: the game prints the names this code had before, for BATTLE_RECORDER_MENUID_MAX
    // (BR_MENUID_MAX)
    if (!(menuID < BATTLE_RECORDER_MENUID_MAX)) {
        GFL_DebugAssertFail("", 0, "menuID < BR_MENUID_MAX");
    }
    p_work = GFL_HeapAllocate(heapId, sizeof(BattleRecorderButtonSystem), FALSE, "br_btn.c", 318);
    MI_CpuFill8(p_work, 0, sizeof(BattleRecorderButtonSystem));
    p_work->res = res;
    p_work->unit = unit;
    p_work->heapId = heapId;
    p_work->recovery = recovery;
    p_work->bmpoam = BmpOam_Init(heapId, unit);
    p_work->que = PrintQueue_CreateDefault(heapId);
    p_work->ballEffect = ballEffect;
    p_work->isBusy = TRUE;
    {
        BattleRecorderButtonDataSetup setup;

        MI_CpuFill8(&setup, 0, sizeof(BattleRecorderButtonDataSetup));
        setup.recordInfo = recordInfo;
        p_work->buttonData = BattleRecorderButtonData_Init(&setup, heapId);
    }

    if (menuID >= BATTLE_RECORDER_MENUID_MUSICAL_TOP) {
        p_work->objID = BATTLE_RECORDER_RESOURCE_OBJ_MUSICAL_BUTTON_M;
    } else {
        p_work->objID = BATTLE_RECORDER_RESOURCE_OBJ_BROWSE_BUTTON_M;
    }
    BattleRecorderResource_LoadOBJ(p_work->res, p_work->objID, heapId);
    BattleRecorderResource_LoadOBJ(p_work->res, p_work->objID + 1, heapId);

    p_work->button_max = BattleRecorderButtonData_GetMaxNumber(p_work->buttonData);
    {
        u32 size = sizeof(BattleRecorderButtonWork) * p_work->button_max;

        p_work->button = GFL_HeapAllocate(heapId, size, FALSE, "br_btn.c", 358);
        MI_CpuFill8(p_work->button, 0, size);
    }
    p_work->button_stack_max = BATTLE_RECORDER_BUTTON_SYSTEM_STACK_MAX;
    p_work->button_stack = GFL_HeapAllocate(
        heapId, sizeof(BattleRecorderButtonWork) * BATTLE_RECORDER_BUTTON_SYSTEM_STACK_MAX, FALSE, "br_btn.c", 368);
    MI_CpuFill8(p_work->button_stack, 0, sizeof(BattleRecorderButtonWork) * BATTLE_RECORDER_BUTTON_SYSTEM_STACK_MAX);
    p_work->seq = BattleRecorderSequence_Init(p_work, BattleRecorderButtonSystem_Sequence_Start, heapId);

    if (p_work->recovery->stack_number != 0) {
        MessageData *msg = BattleRecorderResource_GetMessageData(res);

        for (i = 0; i < p_work->recovery->stack_number; i++) {
            const BattleRecorderButtonData *cp_data = BattleRecorderButtonData_GetData(
                p_work->buttonData, p_work->recovery->stack[i].menuID, p_work->recovery->stack[i].buttonID);
            StringBuf *str =
                BattleRecorderButtonData_CreateString(p_work->buttonData, cp_data, msg, HEAPID_TAIL(heapId));
            BattleRecorderButtonWork button;

            MI_CpuFill8(&button, 0, sizeof(BattleRecorderButtonWork));
            BattleRecorderButtonWork_Init(&button, cp_data, unit, p_work->bmpoam, res, str, p_work->objID, heapId);
            BattleRecorderButtonSystem_PushStack(p_work, &button, CELL_ACTOR_SURFACE_MAIN);
            GFL_StringBufFree(str);
        }
        for (i = 0; i < p_work->button_stack_number; i++) {
            BattleRecorderButtonWork_SetStackPosition(&p_work->button_stack[p_work->button_stack_number - i - 1], i);
        }
        BattleRecorderSequence_SetNext(p_work->seq, BattleRecorderButtonSystem_Sequence_Unstack);
        p_work->buttonType = BATTLE_RECORDER_BUTTON_TYPE_RETURN;
    } else {
        MessageData *msg = BattleRecorderResource_GetMessageData(res);

        p_work->button_number = BattleRecorderButtonData_GetNumber(p_work->buttonData, menuID);
        for (i = 0; i < p_work->button_number; i++) {
            const BattleRecorderButtonData *cp_data = BattleRecorderButtonData_GetData(p_work->buttonData, menuID, i);
            StringBuf *str =
                BattleRecorderButtonData_CreateString(p_work->buttonData, cp_data, msg, HEAPID_TAIL(heapId));

            BattleRecorderButtonWork_Init(&p_work->button[i], cp_data, unit, p_work->bmpoam, res, str, p_work->objID,
                                          heapId);
            GFL_StringBufFree(str);
        }
        for (i = 0; i < p_work->button_number; i++) {
            BattleRecorderButtonWork_SetPositionY(&p_work->button[i], 224);
        }
        BattleRecorderSequence_SetNext(p_work->seq, BattleRecorderButtonSystem_Sequence_Open);
    }
    return p_work;
}

void BattleRecorderButtonSystem_Exit(BattleRecorderButtonSystem *p_work) {
    int i;

    BattleRecorderSequence_Exit(p_work->seq);
    if (p_work->text != NULL) {
        BattleRecorderText_Exit(p_work->text, p_work->res);
        p_work->text = NULL;
    }
    for (i = 0; i < p_work->button_stack_number; i++) {
        BattleRecorderButtonWork_Exit(&p_work->button_stack[i]);
    }
    GFL_HeapFree(p_work->button_stack);
    for (i = 0; i < p_work->button_number; i++) {
        BattleRecorderButtonWork_Exit(&p_work->button[i]);
    }
    GFL_HeapFree(p_work->button);
    BattleRecorderResource_UnloadOBJ(p_work->res, p_work->objID);
    BattleRecorderResource_UnloadOBJ(p_work->res, p_work->objID + 1);
    BattleRecorderButtonData_Exit(p_work->buttonData);
    BmpOam_Exit(p_work->bmpoam);
    PrintQueue_Free(p_work->que);
    GFL_HeapFree(p_work);
}

void BattleRecorderButtonSystem_Main(BattleRecorderButtonSystem *p_work) {
    BattleRecorderSequence_Main(p_work->seq);
    PrintQueue_Main(p_work->que);
    if (p_work->text != NULL) {
        BattleRecorderText_Main(p_work->text);
    }
}

u32 BattleRecorderButtonSystem_GetInput(const BattleRecorderButtonSystem *cp_work, u32 *p_data1, u32 *p_data2) {
    if (p_data1 != NULL) {
        *p_data1 = cp_work->data1;
    }
    if (p_data2 != NULL) {
        *p_data2 = cp_work->data2;
    }
    return cp_work->input;
}

BOOL BattleRecorderButtonSystem_IsBusy(const BattleRecorderButtonSystem *cp_work) {
    return cp_work->isBusy;
}

u32 BattleRecorderButtonSystem_GetExitResult(const BattleRecorderButtonSystem *cp_work) {
    return cp_work->exitResult;
}

static void BattleRecorderButtonSystem_PushStack(BattleRecorderButtonSystem *p_work,
                                                 const BattleRecorderButtonWork *cp_button, u32 display) {
    int i;

    // GFL_ASSERT written out: the game prints the names this code had before, for button_stack_max (btn_stack_max),
    // button_stack_number (btn_stack_num)
    if (!(p_work->button_stack_number < p_work->button_stack_max)) {
        GFL_DebugAssertFail("", 0, "p_wk->btn_stack_num < p_wk->btn_stack_max");
    }
    BattleRecorderButtonWork_Copy(p_work, &p_work->button_stack[p_work->button_stack_number], cp_button, display);
    p_work->button_stack_number++;
    for (i = 0; i < p_work->button_stack_number; i++) {
        BattleRecorderButtonWork_SetSoftPriority(&p_work->button_stack[i], (p_work->button_stack_number - i) * 2 + 1);
        BattleRecorderButtonWork_SetBgPriority(&p_work->button_stack[i], 1);
    }
}

static BOOL BattleRecorderButtonSystem_PopStack(BattleRecorderButtonSystem *p_work,
                                                BattleRecorderButtonWork *p_button) {
    if (p_work->button_stack_number != 0) {
        p_work->button_stack_number--;
        *p_button = p_work->button_stack[p_work->button_stack_number];
        MI_CpuFill8(&p_work->button_stack[p_work->button_stack_number], 0, sizeof(BattleRecorderButtonWork));
        return TRUE;
    }
    return FALSE;
}

static void BattleRecorderButtonSystem_LoadMenu(BattleRecorderButtonSystem *p_work, u32 menuID,
                                                const BattleRecorderPoint *cp_position) {
    int i;
    MessageData *msg;

    for (i = 0; i < p_work->button_max; i++) {
        BattleRecorderButtonWork_Exit(&p_work->button[i]);
    }

    msg = BattleRecorderResource_GetMessageData(p_work->res);
    p_work->button_number = BattleRecorderButtonData_GetNumber(p_work->buttonData, menuID);
    for (i = 0; i < p_work->button_number; i++) {
        const BattleRecorderButtonData *cp_data = BattleRecorderButtonData_GetData(p_work->buttonData, menuID, i);
        StringBuf *str =
            BattleRecorderButtonData_CreateString(p_work->buttonData, cp_data, msg, HEAPID_TAIL(p_work->heapId));

        BattleRecorderButtonWork_Init(&p_work->button[i], cp_data, p_work->unit, p_work->bmpoam, p_work->res, str,
                                      p_work->objID, p_work->heapId);
        GFL_StringBufFree(str);
        BattleRecorderButtonWork_SetSoftPriority(&p_work->button[i], 3);
        if (cp_position != NULL) {
            BattleRecorderButton_SetPosition(p_work->button[i].button, cp_position->x, cp_position->y);
        }
    }
}

static void BattleRecorderButtonRecovery_Push(BattleRecorderButtonRecovery *p_work, u16 menuID, u16 buttonID) {
    // GFL_ASSERT written out: the game prints the names this code had before, for
    // BATTLE_RECORDER_BUTTON_SYSTEM_STACK_MAX (BR_BTN_SYS_STACK_MAX), stack_number (stack_num)
    if (!(p_work->stack_number < BATTLE_RECORDER_BUTTON_SYSTEM_STACK_MAX)) {
        GFL_DebugAssertFail("", 0, "p_wk->stack_num < BR_BTN_SYS_STACK_MAX");
    }
    p_work->stack[p_work->stack_number].menuID = menuID;
    p_work->stack[p_work->stack_number].buttonID = buttonID;
    p_work->stack_number++;
}

static void BattleRecorderButtonRecovery_Pop(BattleRecorderButtonRecovery *p_work) {
    if (p_work->stack_number != 0) {
        p_work->stack_number--;
    }
}

// Lights the buttons of the stack that can be pressed to return: the top one, or after a return the top two
enum {
    BATTLE_RECORDER_BUTTON_STACK_ACTIVE_TOP = 0,
    BATTLE_RECORDER_BUTTON_STACK_ACTIVE_TOP_TWO = 1,
};

static void BattleRecorderButtonSystem_SetStackPalette(BattleRecorderButtonSystem *p_work, u32 mode) {
    int i;
    BOOL isActive;

    for (i = 0; i < p_work->button_stack_number; i++) {
        switch (mode) {
        case BATTLE_RECORDER_BUTTON_STACK_ACTIVE_TOP:
            isActive = i == p_work->button_stack_number - 1;
            break;
        case BATTLE_RECORDER_BUTTON_STACK_ACTIVE_TOP_TWO:
            isActive = i >= p_work->button_stack_number - 2;
            break;
        }
        if (isActive) {
            BattleRecorderButtonWork_SetPalette(&p_work->button_stack[i], 0);
        } else {
            BattleRecorderButtonWork_SetPalette(&p_work->button_stack[i], 1);
        }
    }
}

static void BattleRecorderButtonSystem_Sequence_Start(BattleRecorderSequence *p_seqwk, u32 *p_sequence,
                                                      void *p_work_adrs) {
    BattleRecorderSequence_SetNext(p_seqwk, BattleRecorderButtonSystem_Sequence_Main);
}

static void BattleRecorderButtonSystem_Sequence_Main(BattleRecorderSequence *p_seqwk, u32 *p_sequence,
                                                     void *p_work_adrs) {
    BattleRecorderButtonSystem *p_work = p_work_adrs;
    BOOL isTrg = FALSE;
    u32 x, y;
    int i;

    p_work->input = BATTLE_RECORDER_BUTTON_INPUT_NONE;
    p_work->isBusy = FALSE;

    if (GFL_HIDGetTouchPressedPoint(&x, &y)) {
        for (i = 0; i < p_work->button_max; i++) {
            if (BattleRecorderButtonWork_GetTrg(&p_work->button[i], x, y)) {
                if (BattleRecorderButtonWork_GetParam(&p_work->button[i], BATTLE_RECORDER_BUTTON_PARAM_VALID)) {
                    if (p_work->text != NULL) {
                        BattleRecorderText_Exit(p_work->text, p_work->res);
                        p_work->text = NULL;
                    }
                    GFL_SoundSEPlay(0x703);
                    p_work->trgIdx = i;
                    isTrg = TRUE;
                    p_work->trgPosition.x = x;
                    p_work->trgPosition.y = y;
                    BattleRecorderBallEffect_Start(p_work->ballEffect, BATTLE_RECORDER_BALL_EFFECT_TOUCH,
                                                   &p_work->trgPosition);
                    BattleRecorderButtonWork_SetFollow(&p_work->button[p_work->trgIdx], &p_work->trgPosition);
                    p_work->exitResult = BATTLE_RECORDER_RESULT_EXIT;
                } else {
                    u32 type = BattleRecorderButtonWork_GetParam(&p_work->button[i],
                                                                 BATTLE_RECORDER_BUTTON_PARAM_UNVALID_TYPE);
                    u32 data = BattleRecorderButtonWork_GetParam(&p_work->button[i],
                                                                 BATTLE_RECORDER_BUTTON_PARAM_UNVALID_DATA);

                    GFL_SoundSEPlay(0x704);
                    if (type == BATTLE_RECORDER_BUTTON_INVALID_TYPE_INFO) {
                        p_work->trgIdx = i;
                        BattleRecorderSequence_SetNext(p_seqwk, BattleRecorderButtonSystem_Sequence_Info);
                    }
                }
                break;
            }
        }
    }

    if (isTrg) {
        p_work->isBusy = TRUE;
        p_work->buttonType =
            BattleRecorderButtonWork_GetParam(&p_work->button[p_work->trgIdx], BATTLE_RECORDER_BUTTON_PARAM_TYPE);
        p_work->isValid =
            BattleRecorderButtonWork_GetParam(&p_work->button[p_work->trgIdx], BATTLE_RECORDER_BUTTON_PARAM_VALID);
        p_work->data1 =
            BattleRecorderButtonWork_GetParam(&p_work->button[p_work->trgIdx], BATTLE_RECORDER_BUTTON_PARAM_DATA1);
        p_work->data2 =
            BattleRecorderButtonWork_GetParam(&p_work->button[p_work->trgIdx], BATTLE_RECORDER_BUTTON_PARAM_DATA2);
        for (i = 0; i < p_work->button_number; i++) {
            if (i == p_work->trgIdx) {
                BattleRecorderButtonWork_SetSoftPriority(&p_work->button[i], 1);
            } else {
                BattleRecorderButtonWork_SetSoftPriority(&p_work->button[i], 3);
            }
        }

        switch (p_work->buttonType) {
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

static void BattleRecorderButtonSystem_Sequence_Hide(BattleRecorderSequence *p_seqwk, u32 *p_sequence,
                                                     void *p_work_adrs) {
    BattleRecorderButtonSystem *p_work = p_work_adrs;
    int i;

    switch (*p_sequence) {
    case BATTLE_RECORDER_BUTTON_HIDE_STEP_MOVE_OTHERS: {
        BattleRecorderPoint pos;

        for (i = 0; i < p_work->button_number; i++) {
            if (p_work->trgIdx != i) {
                BattleRecorderButtonWork_GetPosition(&p_work->button[p_work->trgIdx], &pos);
                BattleRecorderButtonWork_StartMove(&p_work->button[i], BATTLE_RECORDER_BUTTON_MOVE_TARGET, &pos);
            }
        }
        *p_sequence = BATTLE_RECORDER_BUTTON_HIDE_STEP_WAIT_MOVE;
        break;
    }
    case BATTLE_RECORDER_BUTTON_HIDE_STEP_WAIT_MOVE: {
        BOOL isEnd = TRUE;

        for (i = 0; i < p_work->button_number; i++) {
            isEnd &= BattleRecorderButtonWork_MainMove(&p_work->button[i]);
        }
        if (isEnd) {
            *p_sequence = BATTLE_RECORDER_BUTTON_HIDE_STEP_CHANGE;
        }
        break;
    }
    case BATTLE_RECORDER_BUTTON_HIDE_STEP_CHANGE:
        // Both branches start the same sequence
        if (p_work->buttonType == BATTLE_RECORDER_BUTTON_TYPE_CHANGE_DISPLAY) {
            BattleRecorderSequence_SetNext(p_seqwk, BattleRecorderButtonSystem_Sequence_Change);
            return;
        } else {
            BattleRecorderSequence_SetNext(p_seqwk, BattleRecorderButtonSystem_Sequence_Change);
        }
        break;
    }
}

static void BattleRecorderButtonSystem_Sequence_Change(BattleRecorderSequence *p_seqwk, u32 *p_sequence,
                                                       void *p_work_adrs) {
    BattleRecorderButtonSystem *p_work = p_work_adrs;
    int i;

    if (p_work->buttonType <= BATTLE_RECORDER_BUTTON_TYPE_MENU) {
        BattleRecorderPoint pos;
        u32 nextMenuID = p_work->data1;

        BattleRecorderButtonWork_GetPosition(&p_work->button[p_work->trgIdx], &pos);
        BattleRecorderButtonSystem_PushStack(p_work, &p_work->button[p_work->trgIdx], CELL_ACTOR_SURFACE_SUB);
        BattleRecorderButtonRecovery_Push(
            p_work->recovery,
            BattleRecorderButtonWork_GetParam(&p_work->button[p_work->trgIdx], BATTLE_RECORDER_BUTTON_PARAM_MENUID),
            p_work->trgIdx);
        MI_CpuFill8(&p_work->button[p_work->trgIdx], 0, sizeof(BattleRecorderButtonWork));
        pos.y = -32;
        BattleRecorderButtonSystem_LoadMenu(p_work, nextMenuID, &pos);
        BattleRecorderSequence_SetNext(p_seqwk, BattleRecorderButtonSystem_Sequence_Stack);
    } else if (p_work->buttonType == BATTLE_RECORDER_BUTTON_TYPE_RETURN) {
        BattleRecorderButtonWork poppedButton;

        BattleRecorderButtonRecovery_Pop(p_work->recovery);
        if (BattleRecorderButtonSystem_PopStack(p_work, &poppedButton)) {
            u32 menuID = BattleRecorderButtonWork_GetParam(&poppedButton, BATTLE_RECORDER_BUTTON_PARAM_MENUID);
            BattleRecorderPoint pos;
            u32 y;

            // GFL_ASSERT written out: the game prints the names this code had before, for poppedButton (btn)
            if (!(poppedButton.is_use)) {
                GFL_DebugAssertFail("", 0, "btn.is_use");
            }
            pos.x = BattleRecorderButtonData_GetParam(poppedButton.data, BATTLE_RECORDER_BUTTON_DATA_PARAM_X);
            pos.y = BattleRecorderButtonData_GetParam(poppedButton.data, BATTLE_RECORDER_BUTTON_DATA_PARAM_Y);
            BattleRecorderButtonSystem_LoadMenu(p_work, menuID, &pos);

            y = BattleRecorderButtonData_GetParam(poppedButton.data, BATTLE_RECORDER_BUTTON_DATA_PARAM_Y);
            for (i = 0; i < p_work->button_number; i++) {
                if (y ==
                    BattleRecorderButtonData_GetParam(p_work->button[i].data, BATTLE_RECORDER_BUTTON_DATA_PARAM_Y)) {
                    BattleRecorderButtonWork_SetSoftPriority(&p_work->button[i], 1);
                }
            }
            BattleRecorderButtonWork_Exit(&poppedButton);
            BattleRecorderSequence_SetNext(p_seqwk, BattleRecorderButtonSystem_Sequence_Show);
        }
    } else {
        BattleRecorderButtonSystem_PushStack(p_work, &p_work->button[p_work->trgIdx], CELL_ACTOR_SURFACE_SUB);
        BattleRecorderButtonRecovery_Push(
            p_work->recovery,
            BattleRecorderButtonWork_GetParam(&p_work->button[p_work->trgIdx], BATTLE_RECORDER_BUTTON_PARAM_MENUID),
            p_work->trgIdx);
        MI_CpuFill8(&p_work->button[p_work->trgIdx], 0, sizeof(BattleRecorderButtonWork));
        for (i = 0; i < p_work->button_number; i++) {
            BattleRecorderButtonWork_Exit(&p_work->button[i]);
        }
        BattleRecorderSequence_SetNext(p_seqwk, BattleRecorderButtonSystem_Sequence_Stack);
    }
}

enum {
    BATTLE_RECORDER_BUTTON_SHOW_STEP_MOVE_TO_MENU = 0,
    BATTLE_RECORDER_BUTTON_SHOW_STEP_WAIT_MOVE = 1,
    BATTLE_RECORDER_BUTTON_SHOW_STEP_NEXT = 2,
};

static void BattleRecorderButtonSystem_Sequence_Show(BattleRecorderSequence *p_seqwk, u32 *p_sequence,
                                                     void *p_work_adrs) {
    BattleRecorderButtonSystem *p_work = p_work_adrs;
    int i;

    switch (*p_sequence) {
    case BATTLE_RECORDER_BUTTON_SHOW_STEP_MOVE_TO_MENU:
        for (i = 0; i < p_work->button_number; i++) {
            BattleRecorderButtonWork_StartMove(&p_work->button[i], BATTLE_RECORDER_BUTTON_MOVE_RETURN, NULL);
        }
        *p_sequence = BATTLE_RECORDER_BUTTON_SHOW_STEP_WAIT_MOVE;
        break;
    case BATTLE_RECORDER_BUTTON_SHOW_STEP_WAIT_MOVE: {
        BOOL isEnd = TRUE;

        for (i = 0; i < p_work->button_number; i++) {
            isEnd &= BattleRecorderButtonWork_MainMove(&p_work->button[i]);
        }
        if (isEnd) {
            *p_sequence = BATTLE_RECORDER_BUTTON_SHOW_STEP_NEXT;
        }
        break;
    }
    case BATTLE_RECORDER_BUTTON_SHOW_STEP_NEXT:
        switch (p_work->buttonType) {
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

static void BattleRecorderButtonSystem_Sequence_Return(BattleRecorderSequence *p_seqwk, u32 *p_sequence,
                                                       void *p_work_adrs) {
    BattleRecorderButtonSystem *p_work = p_work_adrs;
    int i;

    switch (*p_sequence) {
    case BATTLE_RECORDER_BUTTON_RETURN_STEP_MOVE_OFFSCREEN:
        for (i = 0; i < p_work->button_number; i++) {
            BattleRecorderPoint pos;

            BattleRecorderButtonWork_GetPosition(&p_work->button[i], &pos);
            pos.y = 224;
            BattleRecorderButtonWork_StartMove(&p_work->button[i], BATTLE_RECORDER_BUTTON_MOVE_TARGET_SLOW, &pos);
        }
        *p_sequence = BATTLE_RECORDER_BUTTON_RETURN_STEP_WAIT_MOVE;
        break;
    case BATTLE_RECORDER_BUTTON_RETURN_STEP_WAIT_MOVE: {
        BOOL isEnd = TRUE;

        for (i = 0; i < p_work->button_number; i++) {
            isEnd &= BattleRecorderButtonWork_MainMove(&p_work->button[i]);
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

static void BattleRecorderButtonSystem_Sequence_Stack(BattleRecorderSequence *p_seqwk, u32 *p_sequence,
                                                      void *p_work_adrs) {
    BattleRecorderButtonSystem *p_work = p_work_adrs;
    int i;

    switch (*p_sequence) {
    case BATTLE_RECORDER_BUTTON_STACK_STEP_MOVE_STACK:
        for (i = 0; i < p_work->button_stack_number; i++) {
            if (i == p_work->button_stack_number - 1) {
                BattleRecorderButtonWork_StartMove(&p_work->button_stack[i], BATTLE_RECORDER_BUTTON_MOVE_TO_MAIN,
                                                   &sc_stack_position[0]);
            } else {
                BattleRecorderButtonWork_StartMove(&p_work->button_stack[i], BATTLE_RECORDER_BUTTON_MOVE_TARGET_SLOW,
                                                   &sc_stack_position[p_work->button_stack_number - i - 1]);
            }
        }
        *p_sequence = BATTLE_RECORDER_BUTTON_STACK_STEP_WAIT_MOVE;
        break;
    case BATTLE_RECORDER_BUTTON_STACK_STEP_WAIT_MOVE: {
        BOOL isEnd = TRUE;

        for (i = 0; i < p_work->button_stack_number; i++) {
            isEnd &= BattleRecorderButtonWork_MainMove(&p_work->button_stack[i]);
        }
        if (isEnd) {
            BattleRecorderButtonSystem_SetStackPalette(p_work, BATTLE_RECORDER_BUTTON_STACK_ACTIVE_TOP);
            *p_sequence = BATTLE_RECORDER_BUTTON_STACK_STEP_PRINT_PROMPT;
        }
        break;
    }
    case BATTLE_RECORDER_BUTTON_STACK_STEP_PRINT_PROMPT: {
        BattleRecorderButtonWork *p_top = &p_work->button_stack[p_work->button_stack_number - 1];
        u32 type = BattleRecorderButtonWork_GetParam(p_top, BATTLE_RECORDER_BUTTON_PARAM_TYPE);
        u16 messageID = BattleRecorderButtonWork_GetParam(p_top, BATTLE_RECORDER_BUTTON_PARAM_DATA2);

        if (type == BATTLE_RECORDER_BUTTON_TYPE_MENU) {
            if (p_work->text == NULL) {
                p_work->text = BattleRecorderText_Init(p_work->res, p_work->que, p_work->heapId);
            }
            BattleRecorderText_Print(p_work->text, p_work->res, messageID);
        }
        *p_sequence = BATTLE_RECORDER_BUTTON_STACK_STEP_NEXT;
        break;
    }
    case BATTLE_RECORDER_BUTTON_STACK_STEP_NEXT:
        switch (p_work->buttonType) {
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

static void BattleRecorderButtonSystem_Sequence_Unstack(BattleRecorderSequence *p_seqwk, u32 *p_sequence,
                                                        void *p_work_adrs) {
    BattleRecorderButtonSystem *p_work = p_work_adrs;
    int i;

    switch (*p_sequence) {
    case BATTLE_RECORDER_BUTTON_UNSTACK_STEP_MOVE_STACK:
        for (i = 0; i < p_work->button_stack_number; i++) {
            if (i == p_work->button_stack_number - 1) {
                BattleRecorderPoint pos;

                pos.x = BattleRecorderButtonData_GetParam(p_work->button_stack[i].data,
                                                          BATTLE_RECORDER_BUTTON_DATA_PARAM_X);
                pos.y = BattleRecorderButtonData_GetParam(p_work->button_stack[i].data,
                                                          BATTLE_RECORDER_BUTTON_DATA_PARAM_Y);
                BattleRecorderButtonWork_StartMove(&p_work->button_stack[i], BATTLE_RECORDER_BUTTON_MOVE_TO_SUB, &pos);
                BattleRecorderButtonWork_SetSoftPriority(&p_work->button_stack[i], 1);
            } else {
                BattleRecorderButtonWork_StartMove(&p_work->button_stack[i], BATTLE_RECORDER_BUTTON_MOVE_TARGET_SLOW,
                                                   &sc_stack_position[p_work->button_stack_number - i - 2]);
            }
        }
        for (i = 0; i < p_work->button_number; i++) {
            BattleRecorderButtonWork_SetSoftPriority(&p_work->button[i], 3);
        }
        *p_sequence = BATTLE_RECORDER_BUTTON_UNSTACK_STEP_WAIT_MOVE;
        break;
    case BATTLE_RECORDER_BUTTON_UNSTACK_STEP_WAIT_MOVE: {
        BOOL isEnd = TRUE;

        for (i = 0; i < p_work->button_stack_number; i++) {
            isEnd &= BattleRecorderButtonWork_MainMove(&p_work->button_stack[i]);
        }
        if (isEnd) {
            BattleRecorderButtonSystem_SetStackPalette(p_work, BATTLE_RECORDER_BUTTON_STACK_ACTIVE_TOP_TWO);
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

static void BattleRecorderButtonSystem_Sequence_End(BattleRecorderSequence *p_seqwk, u32 *p_sequence,
                                                    void *p_work_adrs) {
    BattleRecorderButtonSystem *p_work = p_work_adrs;

    switch (*p_sequence) {
    case BATTLE_RECORDER_BUTTON_END_STEP_REPORT_INPUT:
        if (p_work->isValid) {
            switch (p_work->buttonType) {
            case BATTLE_RECORDER_BUTTON_TYPE_SELECT:
            case BATTLE_RECORDER_BUTTON_TYPE_MENU:
            case BATTLE_RECORDER_BUTTON_TYPE_RETURN:
                break;
            case BATTLE_RECORDER_BUTTON_TYPE_EXIT:
                p_work->input = BATTLE_RECORDER_BUTTON_INPUT_EXIT;
                break;
            case BATTLE_RECORDER_BUTTON_TYPE_CHANGE_DISPLAY:
                p_work->input = BATTLE_RECORDER_BUTTON_INPUT_SELECT;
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

static void BattleRecorderButtonSystem_Sequence_Info(BattleRecorderSequence *p_seqwk, u32 *p_sequence,
                                                     void *p_work_adrs) {
    BattleRecorderButtonSystem *p_work = p_work_adrs;

    switch (*p_sequence) {
    case BATTLE_RECORDER_BUTTON_INFO_STEP_PRINT: {
        u32 messageID = BattleRecorderButtonWork_GetParam(&p_work->button[p_work->trgIdx],
                                                          BATTLE_RECORDER_BUTTON_PARAM_UNVALID_DATA);

        if (p_work->text == NULL) {
            p_work->text = BattleRecorderText_Init(p_work->res, p_work->que, p_work->heapId);
        }
        BattleRecorderText_Print(p_work->text, p_work->res, messageID);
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

static void BattleRecorderButtonSystem_Sequence_Open(BattleRecorderSequence *p_seqwk, u32 *p_sequence,
                                                     void *p_work_adrs) {
    BattleRecorderButtonSystem *p_work = p_work_adrs;
    int i;

    switch (*p_sequence) {
    case BATTLE_RECORDER_BUTTON_OPEN_STEP_MOVE_IN:
        for (i = 0; i < p_work->button_number; i++) {
            BattleRecorderPoint pos;

            pos.x = BattleRecorderButtonWork_GetParam(&p_work->button[i], BATTLE_RECORDER_BUTTON_PARAM_X);
            pos.y = BattleRecorderButtonWork_GetParam(&p_work->button[i], BATTLE_RECORDER_BUTTON_PARAM_Y);
            BattleRecorderButtonWork_StartMove(&p_work->button[i], BATTLE_RECORDER_BUTTON_MOVE_TARGET_SLOW, &pos);
        }
        *p_sequence = BATTLE_RECORDER_BUTTON_OPEN_STEP_WAIT_MOVE;
        break;
    case BATTLE_RECORDER_BUTTON_OPEN_STEP_WAIT_MOVE: {
        BOOL isEnd = TRUE;

        for (i = 0; i < p_work->button_number; i++) {
            isEnd &= BattleRecorderButtonWork_MainMove(&p_work->button[i]);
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

static void BattleRecorderButtonSystem_Sequence_Close(BattleRecorderSequence *p_seqwk, u32 *p_sequence,
                                                      void *p_work_adrs) {
    BattleRecorderButtonSystem *p_work = p_work_adrs;
    int i;

    switch (*p_sequence) {
    case BATTLE_RECORDER_BUTTON_CLOSE_STEP_MOVE_OUT:
        for (i = 0; i < p_work->button_number; i++) {
            BattleRecorderPoint pos;

            BattleRecorderButtonWork_GetPosition(&p_work->button[i], &pos);
            pos.y = 224;
            BattleRecorderButtonWork_StartMove(&p_work->button[i], BATTLE_RECORDER_BUTTON_MOVE_TARGET_SLOW, &pos);
        }
        *p_sequence = BATTLE_RECORDER_BUTTON_CLOSE_STEP_WAIT_MOVE;
        break;
    case BATTLE_RECORDER_BUTTON_CLOSE_STEP_WAIT_MOVE: {
        BOOL isEnd = TRUE;

        for (i = 0; i < p_work->button_number; i++) {
            isEnd &= BattleRecorderButtonWork_MainMove(&p_work->button[i]);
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

static void BattleRecorderButtonWork_Init(BattleRecorderButtonWork *p_work, const BattleRecorderButtonData *cp_data,
                                          CellActorUnit *unit, BmpOamSystem *bmpoam, BattleRecorderResource *res,
                                          const StringBuf *str, u32 objID, HeapID heapId) {
    // GFL_ASSERT written out: the game prints the names this code had before, for p_work (p_wk)
    if (!(p_work->is_use == FALSE)) {
        GFL_DebugAssertFail("", 0, "p_wk->is_use == FALSE");
    }
    MI_CpuFill8(p_work, 0, sizeof(BattleRecorderButtonWork));
    p_work->is_use = TRUE;
    p_work->display = CELL_ACTOR_SURFACE_SUB;
    p_work->data = cp_data;
    p_work->objID = objID;
    p_work->res = res;
    p_work->heapId = heapId;
    p_work->unit = unit;
    p_work->bmpoam = bmpoam;
    p_work->str = GFL_StringBufClone(str, heapId);
    {
        CellActorSetup setup;
        BattleRecorderResourceObjData obj;

        MI_CpuFill8(&setup, 0, sizeof(CellActorSetup));
        setup.x = BattleRecorderButtonData_GetParam(p_work->data, BATTLE_RECORDER_BUTTON_DATA_PARAM_X);
        setup.y = BattleRecorderButtonData_GetParam(p_work->data, BATTLE_RECORDER_BUTTON_DATA_PARAM_Y);
        setup.sequence = BattleRecorderButtonData_GetParam(p_work->data, BATTLE_RECORDER_BUTTON_DATA_PARAM_ANMSEQ);
        setup.priority = 1;
        BattleRecorderResource_GetObjData(res, p_work->objID + 1, &obj);
        p_work->button = BattleRecorderButton_Init(&setup, p_work->str, 160, p_work->display, unit, bmpoam,
                                                   BattleRecorderResource_GetFont(res), &obj, HEAPID_TAIL(heapId));
    }
}

static void BattleRecorderButtonWork_Exit(BattleRecorderButtonWork *p_work) {
    if (p_work->is_use) {
        GFL_StringBufFree(p_work->str);
        BattleRecorderButton_Exit(p_work->button);
        MI_CpuFill8(p_work, 0, sizeof(BattleRecorderButtonWork));
    }
}

static BOOL BattleRecorderButtonWork_GetTrg(const BattleRecorderButtonWork *cp_work, u32 x, u32 y) {
    if (cp_work->is_use) {
        return BattleRecorderButton_GetHit(cp_work->button, x, y);
    }
    return FALSE;
}

static void BattleRecorderButtonWork_StartMove(BattleRecorderButtonWork *p_work, u32 type,
                                               const BattleRecorderPoint *cp_position) {
    p_work->seq = 0;
    if (cp_position != NULL) {
        p_work->target = *cp_position;
    }
    switch (type) {
    case BATTLE_RECORDER_BUTTON_MOVE_TARGET:
        p_work->moveFunction = BattleRecorderButtonWork_Move_Target;
        break;
    case BATTLE_RECORDER_BUTTON_MOVE_RETURN:
        p_work->moveFunction = BattleRecorderButtonWork_Move_Return;
        break;
    case BATTLE_RECORDER_BUTTON_MOVE_TO_MAIN:
        p_work->moveFunction = BattleRecorderButtonWork_Move_ToMain;
        break;
    case BATTLE_RECORDER_BUTTON_MOVE_TO_SUB:
        p_work->moveFunction = BattleRecorderButtonWork_Move_ToSub;
        break;
    case BATTLE_RECORDER_BUTTON_MOVE_TARGET_SLOW:
        p_work->moveFunction = BattleRecorderButtonWork_Move_TargetSlow;
        break;
    }
}

static BOOL BattleRecorderButtonWork_MainMove(BattleRecorderButtonWork *p_work) {
    if (p_work->moveFunction != NULL) {
        BOOL ret = p_work->moveFunction(p_work);

        if (ret) {
            p_work->moveFunction = NULL;
        }
        if (p_work->follow != NULL) {
            s16 x, y;

            BattleRecorderButton_GetPosition(p_work->button, &x, &y);
            p_work->follow->x = x + 80;
            p_work->follow->y = y;
        }
        return ret;
    }
    return TRUE;
}

static void BattleRecorderButtonWork_ChangeDisplay(BattleRecorderButtonWork *p_work, u32 display) {
    if (p_work->display != display) {
        s16 x, y;
        u8 softPriority, bgPriority;
        s32 ofs;
        CellActorSetup setup;
        BattleRecorderResourceObjData obj;
        Font *font;

        p_work->display = display;
        BattleRecorderButton_GetPosition(p_work->button, &x, &y);
        softPriority = BattleRecorderButton_GetSoftPriority(p_work->button);
        bgPriority = BattleRecorderButton_GetBgPriority(p_work->button);
        BattleRecorderButton_Exit(p_work->button);
        p_work->follow = NULL;

        if (display == CELL_ACTOR_SURFACE_MAIN) {
            ofs = 512;
        } else {
            ofs = -512;
        }
        MI_CpuFill8(&setup, 0, sizeof(CellActorSetup));
        setup.x = x;
        setup.y = y + ofs;
        setup.sequence = BattleRecorderButtonData_GetParam(p_work->data, BATTLE_RECORDER_BUTTON_DATA_PARAM_ANMSEQ);
        setup.priority = softPriority;
        setup.bgPriority = bgPriority;
        BattleRecorderResource_GetObjData(p_work->res, p_work->objID + display, &obj);
        font = BattleRecorderResource_GetFont(p_work->res);
        // The message data and the label's message ID are read and left unused: the label is kept
        BattleRecorderResource_GetMessageData(p_work->res);
        BattleRecorderButtonData_GetParam(p_work->data, BATTLE_RECORDER_BUTTON_DATA_PARAM_MSGID);
        p_work->button = BattleRecorderButton_Init(&setup, p_work->str, 160, display, p_work->unit, p_work->bmpoam,
                                                   font, &obj, p_work->heapId);
    }
}

static void BattleRecorderButtonWork_Copy(const BattleRecorderButtonSystem *cp_system, BattleRecorderButtonWork *p_dst,
                                          const BattleRecorderButtonWork *cp_src, u32 display) {
    GFL_ASSERT(p_dst->is_use == FALSE);
    GFL_ASSERT(cp_src->is_use == TRUE);
    *p_dst = *cp_src;
    if (cp_src->display != display) {
        BattleRecorderButtonWork_ChangeDisplay(p_dst, display);
    }
}

static void BattleRecorderButtonWork_SetStackPosition(BattleRecorderButtonWork *p_work, u16 idx) {
    s16 x = BattleRecorderButtonData_GetParam(p_work->data, BATTLE_RECORDER_BUTTON_DATA_PARAM_X);

    BattleRecorderButton_SetPosition(p_work->button, x, 169 - idx * 16);
}

static void BattleRecorderButtonWork_GetPosition(const BattleRecorderButtonWork *cp_work,
                                                 BattleRecorderPoint *p_position) {
    s16 x, y;

    BattleRecorderButton_GetPosition(cp_work->button, &x, &y);
    p_position->x = x;
    p_position->y = y;
}

static void BattleRecorderButtonWork_SetPositionY(BattleRecorderButtonWork *p_work, s16 y) {
    s16 x = BattleRecorderButtonData_GetParam(p_work->data, BATTLE_RECORDER_BUTTON_DATA_PARAM_X);

    BattleRecorderButton_SetPosition(p_work->button, x, y);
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

static void BattleRecorderButtonWork_SetSoftPriority(BattleRecorderButtonWork *p_work, u16 priority) {
    BattleRecorderButton_SetSoftPriority(p_work->button, priority);
}

static void BattleRecorderButtonWork_SetBgPriority(BattleRecorderButtonWork *p_work, u32 priority) {
    BattleRecorderButton_SetBgPriority(p_work->button, priority);
}

static void BattleRecorderButtonWork_SetPalette(BattleRecorderButtonWork *p_work, u32 plt) {
    BattleRecorderButton_SetPalette(p_work->button, plt);
}

static void BattleRecorderButtonWork_SetFollow(BattleRecorderButtonWork *p_work, BattleRecorderPoint *p_position) {
    p_work->follow = p_position;
}

enum {
    BATTLE_RECORDER_BUTTON_TARGET_STEP_SETUP = 0,
    BATTLE_RECORDER_BUTTON_TARGET_STEP_MOVE = 1,
    BATTLE_RECORDER_BUTTON_TARGET_STEP_END = 2,
};

static BOOL BattleRecorderButtonWork_Move_Target(BattleRecorderButtonWork *p_work) {
    switch (p_work->seq) {
    case BATTLE_RECORDER_BUTTON_TARGET_STEP_SETUP: {
        BattleRecorderPoint pos;

        BattleRecorderButtonWork_GetPosition(p_work, &pos);
        p_work->start = pos.y;
        p_work->end = p_work->target.y;
        p_work->count = 0;
        p_work->max = 10;
        p_work->seq = BATTLE_RECORDER_BUTTON_TARGET_STEP_MOVE;
        break;
    }
    case BATTLE_RECORDER_BUTTON_TARGET_STEP_MOVE: {
        s16 y = p_work->start + (p_work->end - p_work->start) * p_work->count / p_work->max;
        s16 x;

        BattleRecorderButton_GetPosition(p_work->button, &x, NULL);
        BattleRecorderButton_SetPosition(p_work->button, x, y);
        if (p_work->count++ >= p_work->max) {
            p_work->seq = BATTLE_RECORDER_BUTTON_TARGET_STEP_END;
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

static BOOL BattleRecorderButtonWork_Move_Return(BattleRecorderButtonWork *p_work) {
    switch (p_work->seq) {
    case BATTLE_RECORDER_BUTTON_MOVE_RETURN_STEP_SETUP: {
        BattleRecorderPoint pos;
        s16 end;

        BattleRecorderButtonWork_GetPosition(p_work, &pos);
        end = BattleRecorderButtonData_GetParam(p_work->data, BATTLE_RECORDER_BUTTON_DATA_PARAM_Y);
        p_work->start = pos.y;
        p_work->end = end;
        p_work->count = 0;
        p_work->max = 16;
        p_work->seq = BATTLE_RECORDER_BUTTON_MOVE_RETURN_STEP_MOVE;
        break;
    }
    case BATTLE_RECORDER_BUTTON_MOVE_RETURN_STEP_MOVE: {
        s16 y = p_work->start + (p_work->end - p_work->start) * p_work->count / p_work->max;
        s16 x;

        BattleRecorderButton_GetPosition(p_work->button, &x, NULL);
        BattleRecorderButton_SetPosition(p_work->button, x, y);
        if (p_work->count++ >= p_work->max) {
            p_work->seq = BATTLE_RECORDER_BUTTON_MOVE_RETURN_STEP_END;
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

static BOOL BattleRecorderButtonWork_Move_ToMain(BattleRecorderButtonWork *p_work) {
    switch (p_work->seq) {
    case BATTLE_RECORDER_BUTTON_TO_MAIN_STEP_SETUP_OFFSCREEN: {
        BattleRecorderPoint pos;

        BattleRecorderButtonWork_GetPosition(p_work, &pos);
        p_work->start = pos.y;
        p_work->end = -32;
        p_work->count = 0;
        p_work->max = 14;
        p_work->seq = BATTLE_RECORDER_BUTTON_TO_MAIN_STEP_MOVE_OFFSCREEN;
        break;
    }
    case BATTLE_RECORDER_BUTTON_TO_MAIN_STEP_MOVE_OFFSCREEN: {
        s16 y = p_work->start + (p_work->end - p_work->start) * p_work->count / p_work->max;
        s16 x;

        BattleRecorderButton_GetPosition(p_work->button, &x, NULL);
        BattleRecorderButton_SetPosition(p_work->button, x, y);
        if (p_work->count++ >= p_work->max) {
            p_work->seq = BATTLE_RECORDER_BUTTON_TO_MAIN_STEP_CHANGE_SCREEN;
        }
        break;
    }
    case BATTLE_RECORDER_BUTTON_TO_MAIN_STEP_CHANGE_SCREEN:
        BattleRecorderButtonWork_ChangeDisplay(p_work, CELL_ACTOR_SURFACE_MAIN);
        p_work->seq = BATTLE_RECORDER_BUTTON_TO_MAIN_STEP_SETUP_TARGET;
        break;
    case BATTLE_RECORDER_BUTTON_TO_MAIN_STEP_SETUP_TARGET: {
        BattleRecorderPoint pos;

        BattleRecorderButtonWork_GetPosition(p_work, &pos);
        p_work->start = pos.y;
        p_work->end = p_work->target.y;
        p_work->count = 0;
        p_work->max = 14;
        p_work->seq = BATTLE_RECORDER_BUTTON_TO_MAIN_STEP_MOVE_TARGET;
        break;
    }
    case BATTLE_RECORDER_BUTTON_TO_MAIN_STEP_MOVE_TARGET: {
        s16 y = p_work->start + (p_work->end - p_work->start) * p_work->count / p_work->max;
        s16 x;

        BattleRecorderButton_GetPosition(p_work->button, &x, NULL);
        BattleRecorderButton_SetPosition(p_work->button, x, y);
        if (p_work->count++ >= p_work->max) {
            p_work->seq = BATTLE_RECORDER_BUTTON_TO_MAIN_STEP_END;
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

static BOOL BattleRecorderButtonWork_Move_ToSub(BattleRecorderButtonWork *p_work) {
    switch (p_work->seq) {
    case BATTLE_RECORDER_BUTTON_TO_SUB_STEP_SETUP_OFFSCREEN: {
        BattleRecorderPoint pos;

        BattleRecorderButtonWork_GetPosition(p_work, &pos);
        p_work->start = pos.y;
        p_work->end = 224;
        p_work->count = 0;
        p_work->max = 14;
        p_work->seq = BATTLE_RECORDER_BUTTON_TO_SUB_STEP_MOVE_OFFSCREEN;
        break;
    }
    case BATTLE_RECORDER_BUTTON_TO_SUB_STEP_MOVE_OFFSCREEN: {
        s16 y = p_work->start + (p_work->end - p_work->start) * p_work->count / p_work->max;
        s16 x;

        BattleRecorderButton_GetPosition(p_work->button, &x, NULL);
        BattleRecorderButton_SetPosition(p_work->button, x, y);
        if (p_work->count++ >= p_work->max) {
            p_work->seq = BATTLE_RECORDER_BUTTON_TO_SUB_STEP_CHANGE_SCREEN;
        }
        break;
    }
    case BATTLE_RECORDER_BUTTON_TO_SUB_STEP_CHANGE_SCREEN:
        BattleRecorderButtonWork_ChangeDisplay(p_work, CELL_ACTOR_SURFACE_SUB);
        p_work->seq = BATTLE_RECORDER_BUTTON_TO_SUB_STEP_SETUP_TARGET;
        break;
    case BATTLE_RECORDER_BUTTON_TO_SUB_STEP_SETUP_TARGET: {
        BattleRecorderPoint pos;

        BattleRecorderButtonWork_GetPosition(p_work, &pos);
        p_work->start = pos.y;
        p_work->end = p_work->target.y;
        p_work->count = 0;
        p_work->max = 14;
        p_work->seq = BATTLE_RECORDER_BUTTON_TO_SUB_STEP_MOVE_TARGET;
        break;
    }
    case BATTLE_RECORDER_BUTTON_TO_SUB_STEP_MOVE_TARGET: {
        s16 y = p_work->start + (p_work->end - p_work->start) * p_work->count / p_work->max;
        s16 x;

        BattleRecorderButton_GetPosition(p_work->button, &x, NULL);
        BattleRecorderButton_SetPosition(p_work->button, x, y);
        if (p_work->count++ >= p_work->max) {
            p_work->seq = BATTLE_RECORDER_BUTTON_TO_SUB_STEP_END;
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

static BOOL BattleRecorderButtonWork_Move_TargetSlow(BattleRecorderButtonWork *p_work) {
    switch (p_work->seq) {
    case BATTLE_RECORDER_BUTTON_TARGET_SLOW_STEP_SETUP: {
        BattleRecorderPoint pos;

        BattleRecorderButtonWork_GetPosition(p_work, &pos);
        p_work->start = pos.y;
        p_work->end = p_work->target.y;
        p_work->count = 0;
        p_work->max = 26;
        p_work->seq = BATTLE_RECORDER_BUTTON_TARGET_SLOW_STEP_MOVE;
        break;
    }
    case BATTLE_RECORDER_BUTTON_TARGET_SLOW_STEP_MOVE: {
        s16 y = p_work->start + (p_work->end - p_work->start) * p_work->count / p_work->max;
        s16 x;

        BattleRecorderButton_GetPosition(p_work->button, &x, NULL);
        BattleRecorderButton_SetPosition(p_work->button, x, y);
        if (p_work->count++ >= p_work->max) {
            p_work->seq = BATTLE_RECORDER_BUTTON_TARGET_SLOW_STEP_END;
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
    BattleRecorderButton *p_work =
        BattleRecorderButton_Init(setup, str, width, display, unit, bmpoam, font, obj, heapId);

    GFL_StringBufFree(str);
    return p_work;
}

BattleRecorderButton *BattleRecorderButton_Init(const CellActorSetup *setup, const StringBuf *str, u16 width,
                                                u32 display, CellActorUnit *unit, BmpOamSystem *bmpoam, Font *font,
                                                const BattleRecorderResourceObjData *obj, HeapID heapId) {
    BattleRecorderButton *p_work = GFL_HeapAllocate(heapId, sizeof(BattleRecorderButton), FALSE, "br_btn.c", 2618);
    BmpOamActorSetup actorSetup;

    MI_CpuFill8(p_work, 0, sizeof(BattleRecorderButton));
    p_work->width = width;
    p_work->display = display;
    p_work->cellActorWork = CellActor_Create(unit, obj->character, obj->plt, obj->cell, setup, display, heapId);
    CellActor_SetObjMode(p_work->cellActorWork, TRUE);
    p_work->bmp = GFL_BitmapCreate(p_work->width / 8, 2, 0x20, heapId);
    GFL_TextRendererDrawToBitmapEx(p_work->bmp, 1, 0, str, font, 0x3da0);

    MI_CpuFill8(&actorSetup, 0, sizeof(BmpOamActorSetup));
    actorSetup.bitmap = p_work->bmp;
    actorSetup.x = setup->x + 32;
    actorSetup.y = setup->y - 8;
    actorSetup.palette = obj->plt;
    actorSetup.priority = setup->priority - 1;
    actorSetup.surface = display;
    actorSetup.vramType = display;
    actorSetup.bgPriority = setup->bgPriority;
    actorSetup.paletteOffset = 1;
    p_work->oam = BmpOam_ActorAdd(bmpoam, &actorSetup);
    BmpOam_ActorBmpTrans(p_work->oam);
    BmpOam_ActorSetObjMode(p_work->oam, GX_OAM_MODE_XLU);
    return p_work;
}

void BattleRecorderButton_Exit(BattleRecorderButton *p_work) {
    BmpOam_ActorDel(p_work->oam);
    GFL_BitmapFree(p_work->bmp);
    CellActor_Delete(p_work->cellActorWork);
    GFL_HeapFree(p_work);
}

BOOL BattleRecorderButton_GetTrg(const BattleRecorderButton *cp_work, u32 x, u32 y) {
    BOOL ret = BattleRecorderButton_GetHit(cp_work, x, y);

    if (ret) {
        GFL_SoundSEPlay(0x703);
    }
    return ret;
}

// Whether the point is on the button, each range tested as one unsigned comparison
BOOL BattleRecorderButton_GetHit(const BattleRecorderButton *cp_work, u32 x, u32 y) {
    CellActorPosition pos;
    s32 left, right, top, bottom;

    CellActor_GetSurfacePosition(cp_work->cellActorWork, &pos, cp_work->display);
    left = pos.x;
    right = pos.x + cp_work->width;
    top = pos.y - 16;
    bottom = pos.y + 16;
    return ((u32)(x - left) <= (u32)(right - left)) & ((u32)(y - top) <= (u32)(bottom - top));
}

static void BattleRecorderButton_SetPosition(BattleRecorderButton *p_work, s16 x, s16 y) {
    CellActorPosition pos;

    pos.x = x;
    pos.y = y;
    CellActor_SetSurfacePosition(p_work->cellActorWork, &pos, p_work->display);
    BmpOam_ActorSetPosition(p_work->oam, pos.x + 32, pos.y - 8);
}

static void BattleRecorderButton_GetPosition(const BattleRecorderButton *cp_work, s16 *p_x, s16 *p_y) {
    CellActorPosition pos;

    CellActor_GetSurfacePosition(cp_work->cellActorWork, &pos, cp_work->display);
    if (p_x != NULL) {
        *p_x = pos.x;
    }
    if (p_y != NULL) {
        *p_y = pos.y;
    }
}

static void BattleRecorderButton_SetSoftPriority(BattleRecorderButton *p_work, u8 priority) {
    CellActor_SetPriority(p_work->cellActorWork, priority);
    BmpOam_ActorSetPriority(p_work->oam, priority - 1);
}

static u8 BattleRecorderButton_GetSoftPriority(const BattleRecorderButton *cp_work) {
    return CellActor_GetPriority(cp_work->cellActorWork);
}

static void BattleRecorderButton_SetBgPriority(BattleRecorderButton *p_work, u8 priority) {
    CellActor_SetBgPriority(p_work->cellActorWork, priority);
    BmpOam_ActorSetBgPriority(p_work->oam, priority);
}

static u8 BattleRecorderButton_GetBgPriority(const BattleRecorderButton *cp_work) {
    return CellActor_GetBgPriority(cp_work->cellActorWork);
}

static void BattleRecorderButton_SetPalette(BattleRecorderButton *p_work, u32 plt) {
    CellActor_SetPalette(p_work->cellActorWork, (u8)plt, 0);
    BmpOam_ActorSetPaletteOffset(p_work->oam, (u8)(plt + 1));
}
