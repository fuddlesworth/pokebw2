#ifndef POKEBW2_GFL_TASK_TASK_TCB_LIST_H
#define POKEBW2_GFL_TASK_TASK_TCB_LIST_H

#include "types.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"

// Tasks with data of their own (tcbl.c). Names from swan (https://github.com/ds-pokemon-hacking/swan, GPL-3.0)

typedef void (*TCBExFunction)(TCBEx *task, void *data);

// A manager of count tasks, each holding dataSize bytes of data. Tasks with more data allocate it from dataHeapId
TCBExManager *GFL_TCBExManagerCreate(HeapID heapId, HeapID dataHeapId, u32 count, u32 dataSize);
void GFL_TCBExManagerUpdate(TCBExManager *manager);
void GFL_TCBExManagerFree(TCBExManager *manager);
void GFL_TCBExManagerFreeTasks(TCBExManager *manager);
void GFL_TCBExRequestEnd(TCBEx *task);
TCBEx *GFL_TCBExManagerAddTask(TCBExManager *manager, TCBExFunction func, u32 dataSize, u32 priority);
void *GFL_TCBExGetData(TCBEx *task);

#endif // POKEBW2_GFL_TASK_TASK_TCB_LIST_H
