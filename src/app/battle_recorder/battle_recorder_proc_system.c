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
    u32 stack_number;
    BattleRecorderProcSystemRecovery *recovery;
    // Set until the first screen of a restored stack starts
    BOOL isRecovery;
};

static void BattleRecorderProcSystem_SetStack(BattleRecorderProcStack *p_stack, u32 procID,
                                              const BattleRecorderProcData *cp_data);
static void BattleRecorderProcSystem_ClearStack(BattleRecorderProcStack *p_stack);

BattleRecorderProcSystem *BattleRecorderProcSystem_Init(u16 procID, const BattleRecorderProcData *tbl, u16 table_max,
                                                        void *data, BattleRecorderProcSystemRecovery *recovery,
                                                        HeapID heapId) {
    BattleRecorderProcSystem *p_work;
    u32 i = 0;

    p_work = GFL_HeapAllocate(heapId, sizeof(BattleRecorderProcSystem), FALSE, "br_proc_sys.c", 119);
    MI_CpuFill8(p_work, 0, sizeof(BattleRecorderProcSystem));
    p_work->heapId = heapId;
    p_work->table_max = table_max;
    p_work->work = data;
    p_work->tbl = tbl;
    p_work->recovery = recovery;
    p_work->procManager = CreateGameProcManager(heapId);
    BattleRecorderProcSystem_ClearStack(&p_work->now);
    BattleRecorderProcSystem_ClearStack(&p_work->next);
    BattleRecorderProcSystem_ClearStack(&p_work->prev);

    if (p_work->recovery->stack_number != 0) {
        for (i = 0; i < p_work->recovery->stack_number; i++) {
            BattleRecorderProcSystem_Push(p_work, p_work->recovery->stack[i]);
        }
        MI_CpuFill8(p_work->recovery, 0, sizeof(BattleRecorderProcSystemRecovery));
        p_work->isRecovery = TRUE;
    } else {
        BattleRecorderProcSystem_Push(p_work, procID);
    }
    return p_work;
}

void BattleRecorderProcSystem_Exit(BattleRecorderProcSystem *p_work) {
    FreeGameProcManager(p_work->procManager);
    GFL_HeapFree(p_work);
}

void BattleRecorderProcSystem_Main(BattleRecorderProcSystem *p_work) {
    BattleRecorderProcStack *p_now = &p_work->now;
    BattleRecorderProcStack *p_previous = &p_work->prev;
    BattleRecorderProcStack *p_next = &p_work->next;

    switch (p_work->seq) {
    case BATTLE_RECORDER_PROC_SYSTEM_SEQUENCE_CHANGE:
        *p_previous = *p_now;
        *p_now = *p_next;
        p_work->seq = BATTLE_RECORDER_PROC_SYSTEM_SEQUENCE_START;
        break;
    case BATTLE_RECORDER_PROC_SYSTEM_SEQUENCE_START: {
        u32 preID;

        GFL_ASSERT(p_now->is_use);
        // GFL_ASSERT written out: the game prints the names this code had before, for before_function (before_func)
        if (!(p_now->cp_data->before_function)) {
            GFL_DebugAssertFail("", 0, "p_now->cp_data->before_func");
        }
        p_now->param = GFL_HeapAllocate(p_work->heapId, p_now->cp_data->paramSize, FALSE, "br_proc_sys.c", 210);
        MI_CpuFill8(p_now->param, 0, p_now->cp_data->paramSize);
        preID = BATTLE_RECORDER_PROCID_RECOVERY;
        if (!p_work->isRecovery) {
            preID = p_previous->procID;
        }
        p_now->cp_data->before_function(p_now->param, p_work->work, p_previous->param, preID);
        p_work->isRecovery = FALSE;
        if (p_previous->param != NULL) {
            GFL_HeapFree(p_previous->param);
        }
        QueueGameProc(p_work->procManager, p_now->cp_data->overlayId, p_now->cp_data->procFuncs, p_now->param);
        p_work->seq = BATTLE_RECORDER_PROC_SYSTEM_SEQUENCE_MAIN;
        break;
    }
    case BATTLE_RECORDER_PROC_SYSTEM_SEQUENCE_MAIN:
        if (!GFL_ProcManagerUpdate(p_work->procManager)) {
            p_work->seq = BATTLE_RECORDER_PROC_SYSTEM_SEQUENCE_END;
        }
        break;
    case BATTLE_RECORDER_PROC_SYSTEM_SEQUENCE_END:
        GFL_ASSERT(p_now->is_use);
        if (p_now->cp_data->after_function != NULL) {
            p_now->cp_data->after_function(p_now->param, p_work->work);
        }
        if (p_work->stack_number != 0) {
            p_work->seq = BATTLE_RECORDER_PROC_SYSTEM_SEQUENCE_CHANGE;
        } else {
            if (p_now->param != NULL) {
                GFL_HeapFree(p_now->param);
            }
            p_work->seq = BATTLE_RECORDER_PROC_SYSTEM_SEQUENCE_EXIT;
        }
        break;
    case BATTLE_RECORDER_PROC_SYSTEM_SEQUENCE_EXIT:
        p_work->isEnd = TRUE;
        break;
    }
}

BOOL BattleRecorderProcSystem_IsEnd(BattleRecorderProcSystem *p_work) {
    return p_work->isEnd;
}

HeapID BattleRecorderProcSystem_GetHeapID(BattleRecorderProcSystem *p_work) {
    return p_work->heapId;
}

void BattleRecorderProcSystem_Pop(BattleRecorderProcSystem *p_work) {
    BattleRecorderProcStack stack;

    if (p_work->stack_number != 0) {
        p_work->stack_number--;
        if (p_work->stack_number != 0) {
            u16 procID = *(p_work->stack + p_work->stack_number - 1);

            BattleRecorderProcSystem_SetStack(&stack, procID, &p_work->tbl[procID]);
            p_work->next = stack;
        } else {
            BattleRecorderProcSystem_ClearStack(&p_work->next);
        }
    } else {
        BattleRecorderProcSystem_ClearStack(&p_work->next);
    }
}

void BattleRecorderProcSystem_Push(BattleRecorderProcSystem *p_work, u16 procID) {
    BattleRecorderProcStack stack;
    const BattleRecorderProcData *cp_data = &p_work->tbl[procID];

    // GFL_ASSERT written out: the game prints the names this code had before, for p_work (p_wk)
    if (!(procID < p_work->table_max)) {
        GFL_DebugAssertFail("", 0, "procID < p_wk->tbl_max");
    }
    BattleRecorderProcSystem_SetStack(&stack, procID, cp_data);
    // GFL_ASSERT written out: the game prints the names this code had before, for BATTLE_RECORDER_PROC_SYSTEM_STACK_MAX
    // (BR_PROC_SYS_STACK_MAX), stack_number (stack_num)
    if (!(p_work->stack_number < BATTLE_RECORDER_PROC_SYSTEM_STACK_MAX)) {
        GFL_DebugAssertFail("", 0, "p_wk->stack_num < BR_PROC_SYS_STACK_MAX");
    }
    p_work->stack[p_work->stack_number] = procID;
    p_work->stack_number++;
    p_work->next = stack;
}

void BattleRecorderProcSystem_Interrupt(BattleRecorderProcSystem *p_work) {
    MI_CpuCopy8(p_work->stack, p_work->recovery->stack, sizeof(p_work->stack));
    p_work->recovery->stack_number = p_work->stack_number;
    BattleRecorderProcSystem_Abort(p_work);
}

void BattleRecorderProcSystem_Abort(BattleRecorderProcSystem *p_work) {
    while (p_work->stack_number != 0) {
        BattleRecorderProcSystem_Pop(p_work);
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
