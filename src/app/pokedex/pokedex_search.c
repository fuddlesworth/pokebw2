#include "types.h"
#include "app/pokedex/pokedex_search.h"
#include "app/pokedex/pokedex_search_main.h"
#include "app/pokedex/pokedex_search_sequence.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "gfl/task/task_proc_system.h"

// The process of the Pokédex's search screen. The ROM doesn't name this file; pokedex_search.c is a guess after
// pokedex_search_main.c, the only name the overlay has

static BOOL PokedexSearch_ProcInit(GameProc *proc, u32 *state, void *param, void *work);
static BOOL PokedexSearch_ProcMain(GameProc *proc, u32 *state, void *param, void *work);
static BOOL PokedexSearch_ProcEnd(GameProc *proc, u32 *state, void *param, void *work);

const GameProcFunctions PokedexSearch_ProcFunctions = {
    PokedexSearch_ProcInit,
    PokedexSearch_ProcMain,
    PokedexSearch_ProcEnd,
};

static BOOL PokedexSearch_ProcInit(GameProc *proc, u32 *state, void *param, void *data) {
    PokedexSearchWork *work;

    GFL_HeapCreateChild(HEAPID_USER, HEAPID_POKEDEX_SEARCH, 0x60000);
    work = GFL_ProcInitSubsystem(proc, sizeof(PokedexSearchWork), HEAPID_POKEDEX_SEARCH);
    MI_CpuFill8(work, 0, sizeof(PokedexSearchWork));
    work->param = param;
    return TRUE;
}

static BOOL PokedexSearch_ProcMain(GameProc *proc, u32 *state, void *param, void *data) {
    if (PokedexSearchSequence_Main(data) == FALSE) {
        return TRUE;
    }
    return FALSE;
}

static BOOL PokedexSearch_ProcEnd(GameProc *proc, u32 *state, void *param, void *data) {
    GFL_ProcReleaseSubsystem(proc);
    GFL_HeapDelete(HEAPID_POKEDEX_SEARCH);
    return TRUE;
}
