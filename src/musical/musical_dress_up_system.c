// The ROM names this file musical_dressup_sys.c.
#include "types.h"
#include "app/dress_up_fitting/dress_up_fitting.h"
#include "gfl/heap/heap.h"
#include "gfl/task/task_gf_overlay.h"
#include "gfl/task/task_proc_system.h"
#include "musical/musical_dress_up_system.h"
#include "musical/musical_event.h"
#include "system/save_data/save_data_musical.h"
#include "system/save_data/save_data_save_control.h"

typedef struct {
    // The copy of the parameter that overlay 208 gets
    MusicalDressUpParam *dressUp;
    // Overlay 208's work
    DressUpFittingWork *work;
    u32 result;
    MusicalDressUpParam *param;
} MusicalDressUpWork;

// The proc's steps: overlay 208's dressing room is made, run until it gives a result, and freed
enum {
    MUSICAL_DRESS_UP_STEP_CREATE,
    MUSICAL_DRESS_UP_STEP_MAIN,
    MUSICAL_DRESS_UP_STEP_FREE,
};

static BOOL MusicalDressUpProc_Init(GameProc *proc, u32 *state, void *param, void *work);
static BOOL MusicalDressUpProc_Exit(GameProc *proc, u32 *state, void *param, void *work);
static BOOL MusicalDressUpProc_Main(GameProc *proc, u32 *state, void *param, void *work);

GameProcFunctions MUSICAL_DRESS_UP_PROC_FUNCTIONS = {
    MusicalDressUpProc_Init,
    MusicalDressUpProc_Main,
    MusicalDressUpProc_Exit,
};

static BOOL MusicalDressUpProc_Init(GameProc *proc, u32 *state, void *param, void *data) {
    MusicalDressUpParam *dressUp = param;
    MusicalDressUpWork *work;

    *state = MUSICAL_DRESS_UP_STEP_CREATE;
    GFL_OvlLoad(OVERLAY_ID(208));
    GFL_OvlLoad(OVERLAY_ID(209));
    GFL_HeapCreateChild(HEAPID_USER, HEAPID_MUSICAL_DRESS_UP, 0x40000);
    work = GFL_ProcInitSubsystem(proc, sizeof(MusicalDressUpWork), HEAPID_MUSICAL_DRESS_UP);
    work->dressUp =
        GFL_HeapAllocate(HEAPID_MUSICAL_DRESS_UP, sizeof(MusicalDressUpParam), FALSE, "musical_dressup_sys.c", 80);
    work->param = dressUp;
    work->dressUp->comm = dressUp->comm;
    work->dressUp->pokemon = dressUp->pokemon;
    work->dressUp->save = dressUp->save;
    return TRUE;
}

static BOOL MusicalDressUpProc_Exit(GameProc *proc, u32 *state, void *param, void *data) {
    MusicalDressUpWork *work = data;

    GFL_HeapFree(work->dressUp);
    GFL_ProcReleaseSubsystem(proc);
    GFL_HeapDelete(HEAPID_MUSICAL_DRESS_UP);
    GFL_OvlUnload(OVERLAY_ID(209));
    GFL_OvlUnload(OVERLAY_ID(208));
    return TRUE;
}

static BOOL MusicalDressUpProc_Main(GameProc *proc, u32 *state, void *param, void *data) {
    MusicalDressUpWork *work = data;
    u32 result;

    switch (*state) {
    case MUSICAL_DRESS_UP_STEP_CREATE:
        work->work = DressUpFitting_Create(work->dressUp, HEAPID_MUSICAL_DRESS_UP);
        *state = MUSICAL_DRESS_UP_STEP_MAIN;
        if (work->param->comm != NULL && MusicalComm_IsParent(work->param->comm) == TRUE) {
            MusicalComm_StartSendingSound(work->param->comm);
        }
        break;
    case MUSICAL_DRESS_UP_STEP_MAIN:
        result = DressUpFitting_Main(work->work);
        if (result != 0) {
            work->result = result;
            *state = MUSICAL_DRESS_UP_STEP_FREE;
        }
        break;
    case MUSICAL_DRESS_UP_STEP_FREE:
        DressUpFitting_Free(work->work);
        return TRUE;
    }
    return FALSE;
}

MusicalDressUpParam *MusicalDressUpParam_Create(HeapID heapId, MusicalPokemon *pokemon, SaveControl *save) {
    MusicalDressUpParam *param =
        GFL_HeapAllocate(heapId, sizeof(MusicalDressUpParam), FALSE, "musical_dressup_sys.c", 168);

    param->comm = NULL;
    param->save = getAddressOfMusicalDataInfo(save);
    param->pokemon = pokemon;
    return param;
}

void MusicalDressUpParam_Free(MusicalDressUpParam *param) {
    GFL_HeapFree(param);
}
