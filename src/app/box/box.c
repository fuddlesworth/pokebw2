#include "types.h"
#include "app/box/box.h"
#include "app/box/box_main.h"
#include "app/box/box_sequence.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "gfl/task/task_proc_system.h"
#include "system/save_data/save_data_box.h"

// The PC box's proc. The ROM doesn't name this file; it is named after the proc's overlay, box2, since its other files
// are box2_main.c, box2_seq.c and box2_ui.c

static BOOL Box2Proc_Init(GameProc *proc, u32 *state, void *param, void *work);
static BOOL Box2Proc_Main(GameProc *proc, u32 *state, void *param, void *work);
static BOOL Box2Proc_Exit(GameProc *proc, u32 *state, void *param, void *work);

const GameProcFunctions BOX2_PROC_FUNCTIONS = { Box2Proc_Init, Box2Proc_Main, Box2Proc_Exit };

static BOOL Box2Proc_Init(GameProc *proc, u32 *state, void *param, void *data) {
    Box2SystemWork *syswk;
    u32 count;
    u16 tray;

    GFL_HeapCreateChild(HEAPID_USER, HEAPID_BOX2, 0x10000);
    syswk = GFL_ProcInitSubsystem(proc, sizeof(Box2SystemWork), HEAPID_BOX2);
    MI_CpuFill8(syswk, 0, sizeof(Box2SystemWork));
    syswk->param = param;
    syswk->tray = BoxSaveAccessor_GetLastOpenedBox(((Box2Param *)param)->boxes);
    syswk->trayMax = BoxSaveAccessor_GetAvailableBoxCount(syswk->param->boxes);
    syswk->getTray = BOX2_GET_NONE;
    syswk->nextSequence = BOX2_SEQUENCE_START;

    // Once every box that is open holds a Pokémon, more boxes open
    if (syswk->trayMax != BOX2_TRAY_MAX) {
        if (syswk->trayMax == BOX2_INITIAL_TRAY_COUNT) {
            count = 8;
        } else if (syswk->trayMax == BOX2_FIRST_EXPANSION_TRAY_COUNT) {
            count = 16;
        }
        for (tray = 0; tray < count; tray++) {
            if (howManyPokesInGeneralAreInBox(syswk->param->boxes, tray) == 0) {
                break;
            }
        }
        if (tray == count) {
            syswk->trayMax = BoxSaveAccessor_UnlockMoreBoxes(syswk->param->boxes);
        }
    }

    Box2Main_InitSettings(syswk);
    syswk->procManager = CreateGameProcManager(HEAPID_BOX2);
    return TRUE;
}

static BOOL Box2Proc_Main(GameProc *proc, u32 *state, void *param, void *data) {
    Box2SystemWork *syswk = data;

    syswk->procManagerResult = GFL_ProcManagerUpdate(syswk->procManager);
    if (Box2Sequence_Main(syswk, state) == FALSE) {
        return TRUE;
    }
    return FALSE;
}

static BOOL Box2Proc_Exit(GameProc *proc, u32 *state, void *param, void *data) {
    Box2SystemWork *syswk = data;

    saveLastOpenedBoxIdx(syswk->param->boxes, syswk->tray);
    FreeGameProcManager(syswk->procManager);
    GFL_ProcReleaseSubsystem(proc);
    GFL_HeapDelete(HEAPID_BOX2);
    return TRUE;
}
