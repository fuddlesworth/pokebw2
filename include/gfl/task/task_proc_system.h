#ifndef POKEBW2_GFL_TASK_TASK_PROC_SYSTEM_H
#define POKEBW2_GFL_TASK_TASK_PROC_SYSTEM_H

// Names, layouts and constants from swan (https://github.com/ds-pokemon-hacking/swan, GPL-3.0)

#include "types.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"

typedef BOOL (*GameProcFunction)(GameProc *proc, u32 *state, void *param, void *work);

struct GameProcFunctions {
    GameProcFunction init;
    GameProcFunction main;
    GameProcFunction exit;
};

// What GFL_ProcManagerUpdateCore returns
enum {
    PROCMGR_DONE,
    PROCMGR_RUNNING,
    PROCMGR_PROC_ENDED,
};

// The game's process manager (procsys.c), and the update of a frame, which returns 0 once no process is left
void GCTX_ProcManagerInit(HeapID heapId);
u32 GCTX_ProcManagerUpdate(void);
GameProcManager *CreateGameProcManager(HeapID heapId);
void FreeGameProcManager(GameProcManager *manager);
BOOL GFL_ProcManagerUpdate(GameProcManager *manager);
// Allocates the work of a process from the heap, which the process functions get as work
void *GFL_ProcInitSubsystem(GameProc *proc, u32 size, HeapID heapId);
void GFL_ProcReleaseSubsystem(GameProc *proc);
// The game's process manager: queue a process to run after the current one, or replace the current one
void GCTX_ProcManagerQueueProc(s32 overlayId, const GameProcFunctions *functions, void *param);
void GCTX_ProcManagerReplaceProc(s32 overlayId, const GameProcFunctions *functions, void *param);
void QueueGameProc(GameProcManager *manager, s32 overlayId, const GameProcFunctions *functions, void *param);

#endif // POKEBW2_GFL_TASK_TASK_PROC_SYSTEM_H
