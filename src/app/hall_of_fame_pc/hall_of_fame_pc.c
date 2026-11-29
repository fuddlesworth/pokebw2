#include "types.h"
#include "app/hall_of_fame_pc/hall_of_fame_pc.h"
#include "app/hall_of_fame_pc/hall_of_fame_pc_main.h"
#include "app/hall_of_fame_pc/hall_of_fame_pc_sequence.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "gfl/task/task_proc_system.h"

// The Hall of Fame PC's proc. The ROM doesn't name this file; the name is a guess, after the screen's subject

static BOOL HallOfFamePCProc_Init(GameProc *proc, u32 *state, void *param, void *work);
static BOOL HallOfFamePCProc_Main(GameProc *proc, u32 *state, void *param, void *work);
static BOOL HallOfFamePCProc_Exit(GameProc *proc, u32 *state, void *param, void *work);

const GameProcFunctions HALL_OF_FAME_PC_PROC_FUNCTIONS = { HallOfFamePCProc_Init, HallOfFamePCProc_Main,
                                                           HallOfFamePCProc_Exit };

static BOOL HallOfFamePCProc_Init(GameProc *proc, u32 *state, void *param, void *data) {
    HallOfFamePCWork *work;

    GFL_HeapCreateChild(HEAPID_USER, HEAPID_HALL_OF_FAME_PC, 0x60000);
    work = GFL_ProcInitSubsystem(proc, sizeof(HallOfFamePCWork), HEAPID_HALL_OF_FAME_PC);
    MI_CpuFill8(work, 0, sizeof(HallOfFamePCWork));
    work->param = param;
    return TRUE;
}

static BOOL HallOfFamePCProc_Main(GameProc *proc, u32 *state, void *param, void *data) {
    if (HallOfFamePCSequence_Main(data) == FALSE) {
        return TRUE;
    }
    return FALSE;
}

static BOOL HallOfFamePCProc_Exit(GameProc *proc, u32 *state, void *param, void *data) {
    GFL_ProcReleaseSubsystem(proc);
    GFL_HeapDelete(HEAPID_HALL_OF_FAME_PC);
    return TRUE;
}
