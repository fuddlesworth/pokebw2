// The ROM names this file br_proc_sys.c.
// The Battle Recorder's screens: a stack of procs, each started with the parameter that its before function fills
// from the screen it follows. The name is the ROM's string, from GFL_HeapAllocate's asserts

#include "types.h"
#include "app/battle_recorder/battle_recorder_proc_system.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "gfl/task/task_proc_system.h"

// The steps of BattleRecorderProcSystem_Main
enum {
    BATTLE_RECORDER_PROC_SYSTEM_SEQUENCE_CHANGE,
    BATTLE_RECORDER_PROC_SYSTEM_SEQUENCE_START,
    BATTLE_RECORDER_PROC_SYSTEM_SEQUENCE_MAIN,
    BATTLE_RECORDER_PROC_SYSTEM_SEQUENCE_END,
    BATTLE_RECORDER_PROC_SYSTEM_SEQUENCE_EXIT,
};

// A screen of the stack
typedef struct {
    BOOL is_use;
    void *param;
    const BattleRecorderProcData *cp_data;
    u32 procID;
} BattleRecorderProcStack;

struct BrProcSys {
    GameProcManager *procMgr;
    const BattleRecorderProcData *tbl;
    u16 tbl_max;
    void *work;
    HeapID heapId;
    BOOL isEnd;
    u32 seq;
    BattleRecorderProcStack prev;
    BattleRecorderProcStack now;
    BattleRecorderProcStack next;
    u32 stack[BATTLE_RECORDER_PROC_SYSTEM_STACK_MAX];
    u32 stack_number;
    BattleRecorderProcSystemRecovery *recovery;
    // Set until the first screen of a restored stack starts
    BOOL isRecovery;
};

static void BattleRecorderProcSystem_SetStack(BattleRecorderProcStack *p_stack, u32 procID,
                                              const BattleRecorderProcData *cp_data);
static void BattleRecorderProcSystem_ClearStack(BattleRecorderProcStack *p_stack);

BrProcSys *BattleRecorderProcSystem_Init(u16 procID, const BattleRecorderProcData *tbl, u16 tbl_max, void *work,
                                         BattleRecorderProcSystemRecovery *recovery, HeapID heapId) {
    BrProcSys *p_wk;
    u32 i = 0;

    p_wk = GFL_HeapAllocate(heapId, sizeof(BrProcSys), FALSE, "br_proc_sys.c", 119);
    MI_CpuFill8(p_wk, 0, sizeof(BrProcSys));
    p_wk->heapId = heapId;
    p_wk->tbl_max = tbl_max;
    p_wk->work = work;
    p_wk->tbl = tbl;
    p_wk->recovery = recovery;
    p_wk->procMgr = CreateGameProcManager(heapId);
    BattleRecorderProcSystem_ClearStack(&p_wk->now);
    BattleRecorderProcSystem_ClearStack(&p_wk->next);
    BattleRecorderProcSystem_ClearStack(&p_wk->prev);

    if (p_wk->recovery->stack_number != 0) {
        for (i = 0; i < p_wk->recovery->stack_number; i++) {
            BattleRecorderProcSystem_Push(p_wk, p_wk->recovery->stack[i]);
        }
        MI_CpuFill8(p_wk->recovery, 0, sizeof(BattleRecorderProcSystemRecovery));
        p_wk->isRecovery = TRUE;
    } else {
        BattleRecorderProcSystem_Push(p_wk, procID);
    }
    return p_wk;
}

void BattleRecorderProcSystem_Exit(BrProcSys *p_wk) {
    FreeGameProcManager(p_wk->procMgr);
    GFL_HeapFree(p_wk);
}

void BattleRecorderProcSystem_Main(BrProcSys *p_wk) {
    BattleRecorderProcStack *p_now = &p_wk->now;
    BattleRecorderProcStack *p_previous = &p_wk->prev;
    BattleRecorderProcStack *p_next = &p_wk->next;

    switch (p_wk->seq) {
    case BATTLE_RECORDER_PROC_SYSTEM_SEQUENCE_CHANGE:
        *p_previous = *p_now;
        *p_now = *p_next;
        p_wk->seq = BATTLE_RECORDER_PROC_SYSTEM_SEQUENCE_START;
        break;
    case BATTLE_RECORDER_PROC_SYSTEM_SEQUENCE_START: {
        u32 preID;

        GFL_ASSERT(p_now->is_use);
        // GFL_ASSERT written out: the game prints the names this code had before, for before_function (before_func)
        if (!(p_now->cp_data->before_function)) {
            GFL_DebugAssertFail("", 0, "p_now->cp_data->before_func");
        }
        p_now->param = GFL_HeapAllocate(p_wk->heapId, p_now->cp_data->paramSize, FALSE, "br_proc_sys.c", 210);
        MI_CpuFill8(p_now->param, 0, p_now->cp_data->paramSize);
        preID = BATTLE_RECORDER_PROCID_RECOVERY;
        if (!p_wk->isRecovery) {
            preID = p_previous->procID;
        }
        p_now->cp_data->before_function(p_now->param, p_wk->work, p_previous->param, preID);
        p_wk->isRecovery = FALSE;
        if (p_previous->param != NULL) {
            GFL_HeapFree(p_previous->param);
        }
        QueueGameProc(p_wk->procMgr, p_now->cp_data->overlayId, p_now->cp_data->procFuncs, p_now->param);
        p_wk->seq = BATTLE_RECORDER_PROC_SYSTEM_SEQUENCE_MAIN;
        break;
    }
    case BATTLE_RECORDER_PROC_SYSTEM_SEQUENCE_MAIN:
        if (!GFL_ProcMgrUpdate(p_wk->procMgr)) {
            p_wk->seq = BATTLE_RECORDER_PROC_SYSTEM_SEQUENCE_END;
        }
        break;
    case BATTLE_RECORDER_PROC_SYSTEM_SEQUENCE_END:
        GFL_ASSERT(p_now->is_use);
        if (p_now->cp_data->after_function != NULL) {
            p_now->cp_data->after_function(p_now->param, p_wk->work);
        }
        if (p_wk->stack_number != 0) {
            p_wk->seq = BATTLE_RECORDER_PROC_SYSTEM_SEQUENCE_CHANGE;
        } else {
            if (p_now->param != NULL) {
                GFL_HeapFree(p_now->param);
            }
            p_wk->seq = BATTLE_RECORDER_PROC_SYSTEM_SEQUENCE_EXIT;
        }
        break;
    case BATTLE_RECORDER_PROC_SYSTEM_SEQUENCE_EXIT:
        p_wk->isEnd = TRUE;
        break;
    }
}

BOOL BattleRecorderProcSystem_IsEnd(BrProcSys *p_wk) {
    return p_wk->isEnd;
}

HeapID BattleRecorderProcSystem_GetHeapID(BrProcSys *p_wk) {
    return p_wk->heapId;
}

void BattleRecorderProcSystem_Pop(BrProcSys *p_wk) {
    BattleRecorderProcStack stack;

    if (p_wk->stack_number != 0) {
        p_wk->stack_number--;
        if (p_wk->stack_number != 0) {
            u16 procID = *(p_wk->stack + p_wk->stack_number - 1);

            BattleRecorderProcSystem_SetStack(&stack, procID, &p_wk->tbl[procID]);
            p_wk->next = stack;
        } else {
            BattleRecorderProcSystem_ClearStack(&p_wk->next);
        }
    } else {
        BattleRecorderProcSystem_ClearStack(&p_wk->next);
    }
}

void BattleRecorderProcSystem_Push(BrProcSys *p_wk, u16 procID) {
    BattleRecorderProcStack stack;
    const BattleRecorderProcData *cp_data = &p_wk->tbl[procID];

    GFL_ASSERT(procID < p_wk->tbl_max);
    BattleRecorderProcSystem_SetStack(&stack, procID, cp_data);
    // GFL_ASSERT written out: the game prints the names this code had before, for BATTLE_RECORDER_PROC_SYSTEM_STACK_MAX
    // (BR_PROC_SYS_STACK_MAX), stack_number (stack_num)
    if (!(p_wk->stack_number < BATTLE_RECORDER_PROC_SYSTEM_STACK_MAX)) {
        GFL_DebugAssertFail("", 0, "p_wk->stack_num < BR_PROC_SYS_STACK_MAX");
    }
    p_wk->stack[p_wk->stack_number] = procID;
    p_wk->stack_number++;
    p_wk->next = stack;
}

void BattleRecorderProcSystem_Interrupt(BrProcSys *p_wk) {
    MI_CpuCopy8(p_wk->stack, p_wk->recovery->stack, sizeof(p_wk->stack));
    p_wk->recovery->stack_number = p_wk->stack_number;
    BattleRecorderProcSystem_Abort(p_wk);
}

void BattleRecorderProcSystem_Abort(BrProcSys *p_wk) {
    while (p_wk->stack_number != 0) {
        BattleRecorderProcSystem_Pop(p_wk);
    }
}

static void BattleRecorderProcSystem_SetStack(BattleRecorderProcStack *p_stack, u32 procID,
                                              const BattleRecorderProcData *cp_data) {
    MI_CpuFill8(p_stack, 0, sizeof(BattleRecorderProcStack));
    p_stack->is_use = TRUE;
    p_stack->param = NULL;
    p_stack->procID = procID;
    p_stack->cp_data = cp_data;
}

static void BattleRecorderProcSystem_ClearStack(BattleRecorderProcStack *p_stack) {
    MI_CpuFill8(p_stack, 0, sizeof(BattleRecorderProcStack));
    p_stack->procID = BATTLE_RECORDER_PROCID_NONE;
}
