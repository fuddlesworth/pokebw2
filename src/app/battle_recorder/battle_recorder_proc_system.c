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
    const BattleRecorderProcData *data;
    u32 procID;
} BattleRecorderProcStack;

struct BattleRecorderProcSystem {
    GameProcManager *procManager;
    const BattleRecorderProcData *tbl;
    u16 table_max;
    void *work;
    HeapID heapId;
    BOOL isEnd;
    u32 seq;
    BattleRecorderProcStack prev;
    BattleRecorderProcStack now;
    BattleRecorderProcStack next;
    u32 stack[BATTLE_RECORDER_PROC_SYSTEM_STACK_MAX];
    u32 stackNumber;
    BattleRecorderProcSystemRecovery *recovery;
    // Set until the first screen of a restored stack starts
    BOOL isRecovery;
};

static void BattleRecorderProcSystem_SetStack(BattleRecorderProcStack *stack, u32 procID,
                                              const BattleRecorderProcData *data);
static void BattleRecorderProcSystem_ClearStack(BattleRecorderProcStack *stack);

BattleRecorderProcSystem *BattleRecorderProcSystem_Init(u16 procID, const BattleRecorderProcData *tbl, u16 tableMax,
                                                        void *data, BattleRecorderProcSystemRecovery *recovery,
                                                        HeapID heapId) {
    BattleRecorderProcSystem *work;
    u32 i = 0;

    work = GFL_HeapAllocate(heapId, sizeof(BattleRecorderProcSystem), FALSE, "br_proc_sys.c", 119);
    MI_CpuFill8(work, 0, sizeof(BattleRecorderProcSystem));
    work->heapId = heapId;
    work->table_max = tableMax;
    work->work = data;
    work->tbl = tbl;
    work->recovery = recovery;
    work->procManager = CreateGameProcManager(heapId);
    BattleRecorderProcSystem_ClearStack(&work->now);
    BattleRecorderProcSystem_ClearStack(&work->next);
    BattleRecorderProcSystem_ClearStack(&work->prev);

    if (work->recovery->stackNumber != 0) {
        for (i = 0; i < work->recovery->stackNumber; i++) {
            BattleRecorderProcSystem_Push(work, work->recovery->stack[i]);
        }
        MI_CpuFill8(work->recovery, 0, sizeof(BattleRecorderProcSystemRecovery));
        work->isRecovery = TRUE;
    } else {
        BattleRecorderProcSystem_Push(work, procID);
    }
    return work;
}

void BattleRecorderProcSystem_Exit(BattleRecorderProcSystem *work) {
    FreeGameProcManager(work->procManager);
    GFL_HeapFree(work);
}

void BattleRecorderProcSystem_Main(BattleRecorderProcSystem *work) {
    BattleRecorderProcStack *p_now = &work->now;
    BattleRecorderProcStack *previous = &work->prev;
    BattleRecorderProcStack *next = &work->next;

    switch (work->seq) {
    case BATTLE_RECORDER_PROC_SYSTEM_SEQUENCE_CHANGE:
        *previous = *p_now;
        *p_now = *next;
        work->seq = BATTLE_RECORDER_PROC_SYSTEM_SEQUENCE_START;
        break;
    case BATTLE_RECORDER_PROC_SYSTEM_SEQUENCE_START: {
        u32 preID;

        GFL_ASSERT(p_now->is_use);
        // GFL_ASSERT written out: the game prints the names this code had before, for before_function (before_func)
        if (!(p_now->data->beforeFunction)) {
            GFL_DebugAssertFail("", 0, "p_now->cp_data->before_func");
        }
        p_now->param = GFL_HeapAllocate(work->heapId, p_now->data->paramSize, FALSE, "br_proc_sys.c", 210);
        MI_CpuFill8(p_now->param, 0, p_now->data->paramSize);
        preID = BATTLE_RECORDER_PROCID_RECOVERY;
        if (!work->isRecovery) {
            preID = previous->procID;
        }
        p_now->data->beforeFunction(p_now->param, work->work, previous->param, preID);
        work->isRecovery = FALSE;
        if (previous->param != NULL) {
            GFL_HeapFree(previous->param);
        }
        QueueGameProc(work->procManager, p_now->data->overlayId, p_now->data->procFuncs, p_now->param);
        work->seq = BATTLE_RECORDER_PROC_SYSTEM_SEQUENCE_MAIN;
        break;
    }
    case BATTLE_RECORDER_PROC_SYSTEM_SEQUENCE_MAIN:
        if (!GFL_ProcManagerUpdate(work->procManager)) {
            work->seq = BATTLE_RECORDER_PROC_SYSTEM_SEQUENCE_END;
        }
        break;
    case BATTLE_RECORDER_PROC_SYSTEM_SEQUENCE_END:
        GFL_ASSERT(p_now->is_use);
        if (p_now->data->afterFunction != NULL) {
            p_now->data->afterFunction(p_now->param, work->work);
        }
        if (work->stackNumber != 0) {
            work->seq = BATTLE_RECORDER_PROC_SYSTEM_SEQUENCE_CHANGE;
        } else {
            if (p_now->param != NULL) {
                GFL_HeapFree(p_now->param);
            }
            work->seq = BATTLE_RECORDER_PROC_SYSTEM_SEQUENCE_EXIT;
        }
        break;
    case BATTLE_RECORDER_PROC_SYSTEM_SEQUENCE_EXIT:
        work->isEnd = TRUE;
        break;
    }
}

BOOL BattleRecorderProcSystem_IsEnd(BattleRecorderProcSystem *work) {
    return work->isEnd;
}

HeapID BattleRecorderProcSystem_GetHeapID(BattleRecorderProcSystem *work) {
    return work->heapId;
}

void BattleRecorderProcSystem_Pop(BattleRecorderProcSystem *work) {
    BattleRecorderProcStack stack;

    if (work->stackNumber != 0) {
        work->stackNumber--;
        if (work->stackNumber != 0) {
            u16 procID = *(work->stack + work->stackNumber - 1);

            BattleRecorderProcSystem_SetStack(&stack, procID, &work->tbl[procID]);
            work->next = stack;
        } else {
            BattleRecorderProcSystem_ClearStack(&work->next);
        }
    } else {
        BattleRecorderProcSystem_ClearStack(&work->next);
    }
}

void BattleRecorderProcSystem_Push(BattleRecorderProcSystem *work, u16 procID) {
    BattleRecorderProcStack stack;
    const BattleRecorderProcData *data = &work->tbl[procID];

    // GFL_ASSERT written out: the game prints the names this code had before, for p_work (p_wk)
    if (!(procID < work->table_max)) {
        GFL_DebugAssertFail("", 0, "procID < p_wk->tbl_max");
    }
    BattleRecorderProcSystem_SetStack(&stack, procID, data);
    // GFL_ASSERT written out: the game prints the names this code had before, for BATTLE_RECORDER_PROC_SYSTEM_STACK_MAX
    // (BR_PROC_SYS_STACK_MAX), stack_number (stack_num)
    if (!(work->stackNumber < BATTLE_RECORDER_PROC_SYSTEM_STACK_MAX)) {
        GFL_DebugAssertFail("", 0, "p_wk->stack_num < BR_PROC_SYS_STACK_MAX");
    }
    work->stack[work->stackNumber] = procID;
    work->stackNumber++;
    work->next = stack;
}

void BattleRecorderProcSystem_Interrupt(BattleRecorderProcSystem *work) {
    MI_CpuCopy8(work->stack, work->recovery->stack, sizeof(work->stack));
    work->recovery->stackNumber = work->stackNumber;
    BattleRecorderProcSystem_Abort(work);
}

void BattleRecorderProcSystem_Abort(BattleRecorderProcSystem *work) {
    while (work->stackNumber != 0) {
        BattleRecorderProcSystem_Pop(work);
    }
}

static void BattleRecorderProcSystem_SetStack(BattleRecorderProcStack *stack, u32 procID,
                                              const BattleRecorderProcData *data) {
    MI_CpuFill8(stack, 0, sizeof(BattleRecorderProcStack));
    stack->is_use = TRUE;
    stack->param = NULL;
    stack->procID = procID;
    stack->data = data;
}

static void BattleRecorderProcSystem_ClearStack(BattleRecorderProcStack *stack) {
    MI_CpuFill8(stack, 0, sizeof(BattleRecorderProcStack));
    stack->procID = BATTLE_RECORDER_PROCID_NONE;
}
