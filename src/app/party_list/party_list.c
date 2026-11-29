#include "app/party_list/party_list.h"
#include "dsprot/dsprot.h"
#include "gfl/heap/heap.h"
#include "gfl/task/task_proc_system.h"

// The party list's proc. The ROM doesn't name this file: it is named for the proc, which runs the list that
// plist_sys.c sets up, updates and frees

// The initialization of the proc
enum {
    PARTY_LIST_PROC_INIT_ALLOCATE,
    PARTY_LIST_PROC_INIT_SCREEN,
};

static BOOL PokemonListProc_Init(GameProc *proc, u32 *state, void *param, void *work);
static void *PokemonListProc_DeleteHeap(void *heapId, void *result);
static BOOL PokemonListProc_Exit(GameProc *proc, u32 *state, void *param, void *work);
static BOOL PokemonListProc_Main(GameProc *proc, u32 *state, void *param, void *work);

// Frames since the time left was last counted down
static u8 sTimerFrames;

GameProcFunctions PARTY_LIST_PROC_FUNCTIONS = {
    PokemonListProc_Init,
    PokemonListProc_Main,
    PokemonListProc_Exit,
};

static BOOL PokemonListProc_Init(GameProc *proc, u32 *state, void *param, void *data) {
    PokemonListWork *work = data;

    switch (*state) {
    case PARTY_LIST_PROC_INIT_ALLOCATE:
        GFL_HeapCreateChild(HEAPID_USER, HEAPID_PARTY_LIST, 0x30000);
        work = GFL_ProcInitSubsystem(proc, sizeof(PokemonListWork), HEAPID_PARTY_LIST);
        work->heapId = HEAPID_PARTY_LIST;
        work->param = param;
        *state = PARTY_LIST_PROC_INIT_SCREEN;
    case PARTY_LIST_PROC_INIT_SCREEN:
        if (PokemonList_Init(work) == TRUE) {
            return TRUE;
        }
        break;
    }
    return FALSE;
}

// Called through DS Protect once the proc's work is freed
static void *PokemonListProc_DeleteHeap(void *heapId, void *result) {
    GFL_HeapDelete(*(u32 *)heapId);
    return result;
}

static BOOL PokemonListProc_Exit(GameProc *proc, u32 *state, void *param, void *data) {
    PokemonListWork *work = data;
    u32 heapId;
    BOOL result;
    BOOL *ret;
    u8 i;

    if (PokemonList_Exit(work) == FALSE) {
        return FALSE;
    }
    if (param == NULL) {
        for (i = 0; i < 3; i++) {
            if (work->param->partners[i].party != NULL) {
                GFL_HeapFree(work->param->partners[i].party);
            }
            if (work->param->partners[i].name != NULL) {
                GFL_HeapFree(work->param->partners[i].name);
            }
        }
        if (work->param->regulation != NULL) {
            GFL_HeapFree(work->param->regulation);
        }
        GFL_HeapFree(work->param->party);
        GFL_HeapFree(work->param);
    }
    GFL_ProcReleaseSubsystem(proc);
    heapId = HEAPID_PARTY_LIST;
    result = TRUE;
    DSPROT_CHECKED_RUN(ret, DSProt_CallRunChecks, DSProt_CallCrash, PokemonListProc_DeleteHeap, &heapId, &result);
    return *ret;
}

static BOOL PokemonListProc_Main(GameProc *proc, u32 *state, void *param, void *data) {
    PokemonListWork *work = data;

    if (param == NULL && work->param->timerEnabled == TRUE && work->param->timeLeft != 0) {
        sTimerFrames++;
        if (sTimerFrames > 60) {
            sTimerFrames = 0;
            work->param->timeLeft--;
        }
    }
    if (PokemonList_Main(work) == TRUE) {
        return TRUE;
    }
    return FALSE;
}
