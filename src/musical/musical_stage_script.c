// The ROM names this file sta_act_script.c.
#include "types.h"
#include "gfl/heap/heap.h"
#include "gfl/task/task_tcb.h"
#include "musical/musical_stage_acting.h"
#include "musical/musical_stage_script.h"
#include "nnsys/fnd.h"
#include "system/game/game_vm.h"

// Overlay 209's sta_act_script.c: the stage's scripts and the tasks of their commands

static BOOL StageScript_RunScript(StageScriptSystem *sys, StageScript *script);

static const VMInitParam STAGE_SCRIPT_VM_PARAM = {
    16, 8, STAGE_SCRIPT_COMMANDS, STAGE_SCRIPT_COMMAND_COUNT, NULL, 0, 0,
};

StageScriptSystem *StageScript_InitSystem(HeapID heapId, StageActing *stage) {
    u8 i;
    StageScriptSystem *sys = GFL_HeapAllocate(heapId, sizeof(StageScriptSystem), FALSE, "sta_act_script.c", 63);

    sys->heapId = heapId;
    sys->stage = stage;
    sys->tcbWork = GFL_HeapAllocate(sys->heapId, GFL_TCBManagerCalculationAllocSize(16), FALSE, "sta_act_script.c", 67);
    sys->tcbManager = GFL_TCBManagerCreate(16, sys->tcbWork);
    NNS_FndInitList(&sys->tasks, 0);
    for (i = 0; i < STAGE_SCRIPT_MAX; i++) {
        sys->scripts[i] = NULL;
    }
    return sys;
}

void StageScript_TermSystem(StageScriptSystem *sys) {
    u8 i;
    StageScriptTask *task;

    for (i = 0; i < STAGE_SCRIPT_MAX; i++) {
        if (sys->scripts[i] != NULL) {
            VM_Halt(sys->scripts[i]->vm);
            VM_Free(sys->scripts[i]->vm);
            if (sys->scripts[i]->flags & STAGE_SCRIPT_FLAG_OWN_FILE) {
                GFL_HeapFree(sys->scripts[i]->file);
            }
            GFL_HeapFree(sys->scripts[i]);
            sys->scripts[i] = NULL;
        }
    }
    task = NNS_FndGetNextListObject(&sys->tasks, NULL);
    while (task != NULL) {
        StageScriptTask *next = NNS_FndGetNextListObject(&sys->tasks, task);

        StageScript_DelTask(sys, task);
        task = next;
    }
    GFL_TCBManagerDelete(sys->tcbManager);
    GFL_HeapFree(sys->tcbWork);
    GFL_HeapFree(sys);
}

void StageScript_UpdateSystem(StageScriptSystem *sys) {
    BOOL allWaiting = TRUE;
    u32 count;

    for (count = StageActing_GetUpdateCount(sys->stage); count != 0; count--) {
        u8 i;

        for (i = 0; i < STAGE_SCRIPT_MAX; i++) {
            if (sys->scripts[i] != NULL) {
                if (StageScript_RunScript(sys, sys->scripts[i]) == TRUE) {
                    GFL_HeapFree(sys->scripts[i]);
                    sys->scripts[i] = NULL;
                } else if ((sys->scripts[i]->flags & STAGE_SCRIPT_FLAG_SYNC) &&
                           !(sys->scripts[i]->flags & STAGE_SCRIPT_FLAG_WAIT_SYNC)) {
                    allWaiting = FALSE;
                }
            }
        }
        // Once every synced script waits, they all go on
        if (allWaiting == TRUE) {
            for (i = 0; i < STAGE_SCRIPT_MAX; i++) {
                if (sys->scripts[i] != NULL && (sys->scripts[i]->flags & STAGE_SCRIPT_FLAG_SYNC) &&
                    (sys->scripts[i]->flags & STAGE_SCRIPT_FLAG_WAIT_SYNC)) {
                    sys->scripts[i]->flags ^= STAGE_SCRIPT_FLAG_WAIT_SYNC;
                }
            }
        }
        GFL_TCBManagerUpdate(sys->tcbManager);
    }
}

StageScript *StageScript_CreateScript(StageScriptSystem *sys, const void *data, BOOL sync) {
    u8 i;

    for (i = 0; i < STAGE_SCRIPT_MAX; i++) {
        if (sys->scripts[i] == NULL) {
            break;
        }
    }
    sys->scripts[i] = GFL_HeapAllocate(sys->heapId, sizeof(StageScript), FALSE, "sta_act_script.c", 196);
    sys->scripts[i]->data = data;
    sys->scripts[i]->file = NULL;
    sys->scripts[i]->wait = 0;
    sys->scripts[i]->frame = 0;
    sys->scripts[i]->flags = 0;
    sys->scripts[i]->pokemonNumber = 0;
    sys->scripts[i]->index = i;
    if (sync == TRUE) {
        sys->scripts[i]->flags |= STAGE_SCRIPT_FLAG_SYNC;
    }
    sys->scripts[i]->sys = sys;
    sys->scripts[i]->vm = VM_Create(sys->heapId, &STAGE_SCRIPT_VM_PARAM);
    VM_ChangeEnv(sys->scripts[i]->vm, sys->scripts[i]);
    VM_LoadScript(sys->scripts[i]->vm, sys->scripts[i]->data);
    return sys->scripts[i];
}

void StageScript_CreateScriptFile(StageScriptSystem *sys, u32 *file, u32 index, u8 pokemonNumber) {
    StageScript *script = StageScript_CreateScript(sys, (u8 *)file + file[index], FALSE);

    script->file = file;
    script->flags |= STAGE_SCRIPT_FLAG_OWN_FILE;
    script->pokemonNumber = pokemonNumber;
}

static BOOL StageScript_RunScript(StageScriptSystem *sys, StageScript *script) {
    if (script->wait != 0) {
        script->wait--;
    }
    if (script->wait == 0 && !(script->flags & STAGE_SCRIPT_FLAG_WAIT_SYNC)) {
        VM_Run(script->vm);
        if (script->flags & STAGE_SCRIPT_FLAG_END) {
            VM_Halt(script->vm);
            VM_Free(script->vm);
            if (script->flags & STAGE_SCRIPT_FLAG_OWN_FILE) {
                GFL_HeapFree(script->file);
            }
            return TRUE;
        }
    }
    script->frame++;
    return FALSE;
}

u8 StageScript_GetScriptNumber(StageScriptSystem *sys) {
    u8 i;
    u8 count = 0;

    for (i = 0; i < STAGE_SCRIPT_MAX; i++) {
        if (sys->scripts[i] != NULL) {
            count++;
        }
    }
    return count;
}

StageScriptTask *StageScript_AddTask(StageScriptSystem *sys, TCBFunction func, void *work, u32 priority) {
    StageScriptTask *task = GFL_HeapAllocate(sys->heapId, sizeof(StageScriptTask), FALSE, "sta_act_script.c", 277);

    task->tcb = GFL_TCBManagerAddTask(sys->tcbManager, func, work, priority);
    if (task->tcb != NULL) {
        task->work = work;
        NNS_FndAppendListObject(&sys->tasks, task);
        return task;
    }
    GFL_HeapFree(task);
    return NULL;
}

void StageScript_DelTask(StageScriptSystem *sys, StageScriptTask *task) {
    GFL_HeapFree(task->work);
    GFL_TCBRemove(task->tcb);
    NNS_FndRemoveListObject(&sys->tasks, task);
    GFL_HeapFree(task);
}
