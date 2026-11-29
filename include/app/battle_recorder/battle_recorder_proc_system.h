#ifndef POKEBW2_APP_BATTLE_RECORDER_BATTLE_RECORDER_PROC_SYSTEM_H
#define POKEBW2_APP_BATTLE_RECORDER_BATTLE_RECORDER_PROC_SYSTEM_H

#include "types.h"
#include "gfl/heap/heap.h"
#include "gfl/task/task_proc_system.h"
#include "struct_decls.h"

// The Battle Recorder's screens (br_proc_sys.c): a stack of procs, each started with the parameter its before
// function fills from the screen it returns from

#define BATTLE_RECORDER_PROC_SYSTEM_STACK_MAX 6

// The previous screen's ID that a before function gets when the stack was restored from
// BattleRecorderProcSystemRecovery
#define BATTLE_RECORDER_PROCID_RECOVERY (-2)
// The ID of an empty slot of the stack
#define BATTLE_RECORDER_PROCID_NONE (-1)

// Fills a screen's parameter. preParam and preID are the screen that ran before it
typedef void (*BattleRecorderProcBeforeFunction)(void *param, void *work, const void *preParam, u32 preID);
// Reads the results from a screen's parameter once it has ended
typedef void (*BattleRecorderProcAfterFunction)(void *param, void *work);

typedef struct {
    const GameProcFunctions *procFuncs;
    u32 paramSize;
    u32 overlayId;
    BattleRecorderProcBeforeFunction before_function;
    BattleRecorderProcAfterFunction after_function;
} BattleRecorderProcData;

// The stack of screens, kept while a battle video plays
typedef struct {
    u32 stack[BATTLE_RECORDER_PROC_SYSTEM_STACK_MAX];
    u32 stack_number;
} BattleRecorderProcSystemRecovery;

BrProcSys *BattleRecorderProcSystem_Init(u16 procID, const BattleRecorderProcData *tbl, u16 table_max, void *work,
                                         BattleRecorderProcSystemRecovery *recovery, HeapID heapId);
void BattleRecorderProcSystem_Exit(BrProcSys *p_work);
void BattleRecorderProcSystem_Main(BrProcSys *p_work);
BOOL BattleRecorderProcSystem_IsEnd(BrProcSys *p_work);
HeapID BattleRecorderProcSystem_GetHeapID(BrProcSys *p_work);
// Ends the current screen and returns to the one under it
void BattleRecorderProcSystem_Pop(BrProcSys *p_work);
// Starts a screen on top of the current one
void BattleRecorderProcSystem_Push(BrProcSys *p_work, u16 procID);
// Saves the stack to the recovery and ends every screen, to play a battle video
void BattleRecorderProcSystem_Interrupt(BrProcSys *p_work);
// Ends every screen
void BattleRecorderProcSystem_Abort(BrProcSys *p_work);

#endif // POKEBW2_APP_BATTLE_RECORDER_BATTLE_RECORDER_PROC_SYSTEM_H
