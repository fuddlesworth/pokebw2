#include "types.h"
#include "demo/hall_of_fame/hall_of_fame_demo.h"
#include "demo/hall_of_fame/hall_of_fame_main.h"
#include "demo/hall_of_fame/hall_of_fame_sequence.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "gfl/task/task_proc_system.h"
#include "system/join_avenue/join_avenue_data.h"

// The Hall of Fame entry demo's process (overlay 265). The file's name is a guess, after hall_of_fame_pc.c

static BOOL HallOfFameDemo_Init(GameProc *proc, u32 *state, void *param, void *work);
static BOOL HallOfFameDemo_Main(GameProc *proc, u32 *state, void *param, void *work);
static BOOL HallOfFameDemo_Exit(GameProc *proc, u32 *state, void *param, void *work);

const GameProcFunctions HALL_OF_FAME_DEMO_PROC_FUNCTIONS = { HallOfFameDemo_Init, HallOfFameDemo_Main,
                                                             HallOfFameDemo_Exit };

static BOOL HallOfFameDemo_Init(GameProc *proc, u32 *state, void *param, void *data) {
    HallOfFameDemoWork *work;

    GFL_HeapCreateChild(HEAPID_USER, HEAPID_HALL_OF_FAME_DEMO, 0x60000);
    work = GFL_ProcInitSubsystem(proc, sizeof(HallOfFameDemoWork), HEAPID_HALL_OF_FAME_DEMO);
    MI_CpuFill8(work, 0, sizeof(HallOfFameDemoWork));
    work->param = param;
    JoinAvenue_RecordActivity(1);
    return TRUE;
}

static BOOL HallOfFameDemo_Main(GameProc *proc, u32 *state, void *param, void *data) {
    if (HallOfFameDemoSequence_Main(data) == FALSE) {
        return TRUE;
    }
    return FALSE;
}

static BOOL HallOfFameDemo_Exit(GameProc *proc, u32 *state, void *param, void *data) {
    GFL_ProcReleaseSubsystem(proc);
    GFL_HeapDelete(HEAPID_HALL_OF_FAME_DEMO);
    return TRUE;
}
