#ifndef POKEBW2_GFL_TASK_TASK_TCB_H
#define POKEBW2_GFL_TASK_TASK_TCB_H

#include "types.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"

// Tasks that run every frame or every VBlank (tcb.c). Names from swan (https://github.com/ds-pokemon-hacking/swan,
// GPL-3.0)

typedef void (*TCBFunction)(TCB *tcb, void *data);
typedef void (*VBlankCallback)(void *data);

TCB *GFL_HBlankTCBAdd(TCBFunction func, void *data, u32 priority);
TCB *GFL_VBlankTCBAdd(TCBFunction func, void *data, u32 priority);
BOOL GFL_TCBRemove(TCB *tcb);
// Adds a task that runs after the tasks of lower or the same priority
TCB *GFL_TCBManagerAddTask(TCBManager *manager, TCBFunction func, void *data, u32 priority);
void GFL_TCBSetCallbackFunction(TCB *tcb, TCBFunction func);
void *GFL_TCBGetData(TCB *tcb);
TCBManager *GFL_VBlankGetTCBManager(void);
// A single callback that runs every VBlank, for when the tasks cannot
BOOL GFL_VBlankSetCallback(VBlankCallback callback, void *data);
void GFL_VBlankResetCallback(void);

// A manager of count tasks, in a buffer of GFL_TCBManagerCalculationAllocSize(count) bytes
u32 GFL_TCBManagerCalculationAllocSize(u32 count);
TCBManager *GFL_TCBManagerCreate(u32 count, void *buffer);
void GFL_TCBManagerUpdate(TCBManager *manager);
void GFL_TCBManagerDelete(TCBManager *manager);

#endif // POKEBW2_GFL_TASK_TASK_TCB_H
