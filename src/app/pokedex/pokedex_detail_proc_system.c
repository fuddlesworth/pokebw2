// The ROM names this file zukan_detail_procsys.c.
#include "types.h"
#include "app/pokedex/pokedex_detail.h"
#include "gfl/heap/heap.h"

// Runs one of the Pokédex detail screens' pages (its info, map, cry and forms) as a small process: its init, main and
// exit functions in turn, plus a command and a draw function that the detail screen calls every frame

enum {
    PROC_SYSTEM_INIT,
    PROC_SYSTEM_MAIN,
    PROC_SYSTEM_EXIT,
};

PokedexDetailProcSystem *PokedexDetailProcSystem_Create(const PokedexDetailProcFuncs *funcs, void *param,
                                                        HeapID heapId) {
    PokedexDetailProcSystem *sys =
        GFL_HeapAllocate(heapId, sizeof(PokedexDetailProcSystem), FALSE, "zukan_detail_procsys.c", 79);
    sys->funcs = funcs;
    sys->seq = PROC_SYSTEM_INIT;
    sys->subSequence = 0;
    sys->param = param;
    sys->work = NULL;
    return sys;
}

void PokedexDetailProcSystem_Free(PokedexDetailProcSystem *sys) {
    GFL_HeapFree(sys);
}

BOOL PokedexDetailProcSystem_Main(PokedexDetailProcSystem *sys, PokedexDetailCommon *common) {
    BOOL done = TRUE;

    switch (sys->seq) {
    case PROC_SYSTEM_INIT:
        if (sys->funcs->init != NULL) {
            done = sys->funcs->init(sys, &sys->subSequence, sys->param, sys->work, common);
        }
        if (done == TRUE) {
            sys->seq = PROC_SYSTEM_MAIN;
            sys->subSequence = 0;
        }
        break;
    case PROC_SYSTEM_MAIN:
        if (sys->funcs->main != NULL) {
            done = sys->funcs->main(sys, &sys->subSequence, sys->param, sys->work, common);
        }
        if (done == TRUE) {
            sys->seq = PROC_SYSTEM_EXIT;
            sys->subSequence = 0;
        }
        break;
    case PROC_SYSTEM_EXIT:
        if (sys->funcs->exit != NULL) {
            done = sys->funcs->exit(sys, &sys->subSequence, sys->param, sys->work, common);
        }
        if (done == TRUE) {
            return TRUE;
        }
        break;
    }
    return FALSE;
}

void PokedexDetailProcSystem_Command(PokedexDetailProcSystem *sys, PokedexDetailCommon *common, int command) {
    if (sys->funcs->command != NULL) {
        sys->funcs->command(sys, &sys->subSequence, sys->param, sys->work, common, command);
    }
}

void PokedexDetailProcSystem_Draw(PokedexDetailProcSystem *sys, PokedexDetailCommon *common) {
    if (sys->funcs->draw != NULL) {
        sys->funcs->draw(sys, &sys->subSequence, sys->param, sys->work, common);
    }
}

void *PokedexDetailProcSystem_AllocWork(PokedexDetailProcSystem *sys, u32 size, HeapID heapId) {
    sys->work = GFL_HeapAllocate(heapId, size, FALSE, "zukan_detail_procsys.c", 200);
    return sys->work;
}

void PokedexDetailProcSystem_FreeWork(PokedexDetailProcSystem *sys) {
    GFL_HeapFree(sys->work);
    sys->work = NULL;
}
