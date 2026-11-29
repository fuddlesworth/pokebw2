#include "types.h"
#include "app/pokedex/pokedex_list.h"
#include "app/pokedex/pokedex_list_main.h"
#include "app/pokedex/pokedex_list_sequence.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "gfl/task/task_proc_system.h"

// The process of the Pokédex's list. The ROM doesn't name this file; pokedex_list.c is a guess after the search
// screen's pokedex_search.c

static BOOL PokedexList_ProcInit(GameProc *proc, u32 *state, void *param, void *work);
static BOOL PokedexList_ProcMain(GameProc *proc, u32 *state, void *param, void *work);
static BOOL PokedexList_ProcEnd(GameProc *proc, u32 *state, void *param, void *work);

const GameProcFunctions PokedexList_ProcFunctions = {
    PokedexList_ProcInit,
    PokedexList_ProcMain,
    PokedexList_ProcEnd,
};

static BOOL PokedexList_ProcInit(GameProc *proc, u32 *state, void *param, void *data) {
    PokedexListWork *work;

    GFL_HeapCreateChild(HEAPID_USER, HEAPID_POKEDEX_LIST, 0x60000);
    work = GFL_ProcInitSubsystem(proc, sizeof(PokedexListWork), HEAPID_POKEDEX_LIST);
    MI_CpuFill8(work, 0, sizeof(PokedexListWork));
    work->param = param;
    return TRUE;
}

static BOOL PokedexList_ProcMain(GameProc *proc, u32 *state, void *param, void *data) {
    if (PokedexListSequence_Main(data) == FALSE) {
        return TRUE;
    }
    return FALSE;
}

static BOOL PokedexList_ProcEnd(GameProc *proc, u32 *state, void *param, void *data) {
    GFL_ProcReleaseSubsystem(proc);
    GFL_HeapDelete(HEAPID_POKEDEX_LIST);
    return TRUE;
}
