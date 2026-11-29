// The ROM names this file musical_stage_sys.c.
#include "types.h"
#include "constants/species.h"
#include "gfl/heap/heap.h"
#include "gfl/task/task_gf_overlay.h"
#include "gfl/task/task_proc_system.h"
#include "musical/musical_event.h"
#include "musical/musical_program.h"
#include "musical/musical_stage_system.h"

typedef struct {
    MusicalStageParam *param;
    // Overlay 209's stage
    StageActing *stage;
    // No code reads or writes it
    u32 unk8;
} MusicalStageWork;

// The proc's steps: overlay 209's stage is made, run until the show has faded out, and freed
enum {
    MUSICAL_STAGE_STEP_INIT,
    MUSICAL_STAGE_STEP_MAIN,
    MUSICAL_STAGE_STEP_TERM,
};

static BOOL MusicalStageProc_Init(GameProc *proc, u32 *state, void *param, void *work);
static BOOL MusicalStageProc_Exit(GameProc *proc, u32 *state, void *param, void *work);
static BOOL MusicalStageProc_Main(GameProc *proc, u32 *state, void *param, void *work);

GameProcFunctions MUSICAL_STAGE_PROC_FUNCTIONS = {
    MusicalStageProc_Init,
    MusicalStageProc_Main,
    MusicalStageProc_Exit,
};

static BOOL MusicalStageProc_Init(GameProc *proc, u32 *state, void *param, void *data) {
    MusicalStageWork *work;

    GFL_HeapCreateChild(HEAPID_USER, HEAPID_MUSICAL, 0xa8000);
    GFL_OvlLoad(OVERLAY_ID(209));
    work = GFL_ProcInitSubsystem(proc, sizeof(MusicalStageWork), HEAPID_MUSICAL);
    if (param == NULL) {
        // A test show of four Spinda
        work->param = MusicalStageParam_Create(HEAPID_MUSICAL, NULL);
        MusicalStageParam_CreateNpcPokemon(work->param, 0, SPECIES_SPINDA, 0, 0xff000000, 60, HEAPID_MUSICAL);
        MusicalStageParam_CreateNpcPokemon(work->param, 1, SPECIES_SPINDA, 0, 0xff0000, 120, HEAPID_MUSICAL);
        MusicalStageParam_CreateNpcPokemon(work->param, 2, SPECIES_SPINDA, 0, 0xff00, 0xfffd, HEAPID_MUSICAL);
        MusicalStageParam_CreateNpcPokemon(work->param, 3, SPECIES_SPINDA, 0, 0xff, 0xffff, HEAPID_MUSICAL);
        MusicalStageParam_SetEquip(work->param, 0, 7, 19, 0, 0);
        MusicalStageParam_SetEquip(work->param, 0, 8, 19, 0, 1);
        MusicalStageParam_SetEquip(work->param, 0, 2, 16, 0, 2);
        MusicalStageParam_SetEquip(work->param, 1, 1, 7, 0, 0);
        MusicalStageParam_SetEquip(work->param, 1, 5, 9, 0, 1);
        MusicalStageParam_SetEquip(work->param, 1, 7, 24, 0, 2);
        MusicalStageParam_SetEquip(work->param, 1, 8, 43, 0, 3);
        MusicalStageParam_SetEquip(work->param, 2, 7, 31, 0, 0);
        MusicalStageParam_SetEquip(work->param, 2, 8, 30, 0, 1);
        MusicalStageParam_SetEquip(work->param, 2, 2, 15, 0, 2);
        MusicalStageParam_SetEquip(work->param, 3, 7, 30, 0, 0);
        MusicalStageParam_SetEquip(work->param, 3, 8, 30, 0, 1);
        MusicalStageParam_SetEquip(work->param, 3, 2, 21, 0, 2);
        work->param->pokes[1]->owner = MUSICAL_POKEMON_OWNER_EVENT;
        GFL_HeapCreateChild(HEAPID_USER, HEAPID_TAIL(HEAPID_MUSICAL_EVENT), 0x80000);
        work->param->ov210 = MusicalSystem_InitProgramData(HEAPID_USER);
        MusicalSystem_LoadProgramData(work->param->ov210, NULL, NULL, 0, HEAPID_MUSICAL_EVENT);
        work->param->program = MusicalProgram_Create(HEAPID_MUSICAL, work->param->ov210, 0);
        MusicalProgram_CalculationPoints(HEAPID_MUSICAL, work->param->program, work->param);
        work->param->pokes[0]->points = 75;
        work->param->pokes[1]->points = 45;
        work->param->pokes[2]->points = 30;
        work->param->pokes[3]->points = 0;
    } else {
        work->param = param;
    }
    return TRUE;
}

static BOOL MusicalStageProc_Exit(GameProc *proc, u32 *state, void *param, void *data) {
    MusicalStageWork *work = data;

    if (param == NULL) {
        MusicalProgram_Free(work->param->program);
        MusicalSystem_FreeProgramData(work->param->ov210);
        GFL_HeapDelete(HEAPID_MUSICAL_EVENT);
        work->param->pokes[1]->owner = MUSICAL_POKEMON_OWNER_STAGE;
        MusicalStageParam_Free(work->param);
    }
    GFL_ProcReleaseSubsystem(proc);
    GFL_OvlUnload(OVERLAY_ID(209));
    GFL_HeapDelete(HEAPID_MUSICAL);
    return TRUE;
}

static BOOL MusicalStageProc_Main(GameProc *proc, u32 *state, void *param, void *data) {
    MusicalStageWork *work = data;

    switch (*state) {
    case MUSICAL_STAGE_STEP_INIT:
        work->stage = StageActing_Init(work->param, HEAPID_MUSICAL);
        *state = MUSICAL_STAGE_STEP_MAIN;
        break;
    case MUSICAL_STAGE_STEP_MAIN:
        if (StageActing_Main(work->stage) == TRUE) {
            *state = MUSICAL_STAGE_STEP_TERM;
        }
        break;
    case MUSICAL_STAGE_STEP_TERM:
        StageActing_Term(work->stage);
        return TRUE;
    }
    return FALSE;
}

MusicalStageParam *MusicalStageParam_Create(HeapID heapId, MusicalCommFunctionWork *comm) {
    MusicalStageParam *param;
    u8 i;

    param = GFL_HeapAllocate(heapId, sizeof(MusicalStageParam), FALSE, "musical_stage_sys.c", 193);
    param->comm = comm;
    for (i = 0; i < 4; i++) {
        param->pokes[i] = NULL;
    }
    return param;
}

void MusicalStageParam_Free(MusicalStageParam *param) {
    u8 i;

    for (i = 0; i < 4; i++) {
        if (param->pokes[i] != NULL && param->pokes[i]->owner == MUSICAL_POKEMON_OWNER_STAGE) {
            GFL_HeapFree(param->pokes[i]);
        }
    }
    GFL_HeapFree(param);
}

void MusicalStageParam_SetPlayerPokemon(MusicalStageParam *param, u8 pos, MusicalPokemon *pokemon) {
    param->pokes[pos] = pokemon;
    param->pokes[pos]->owner = MUSICAL_POKEMON_OWNER_EVENT;
}

void MusicalStageParam_CreateNpcPokemon(MusicalStageParam *param, u8 pos, u16 species, u8 form, u32 personality,
                                        u16 handPropUse, HeapID heapId) {
    param->pokes[pos] = MusicalSystem_InitPokemon(species, form, 0, 0, personality, heapId);
    param->pokes[pos]->owner = MUSICAL_POKEMON_OWNER_STAGE;
    param->pokes[pos]->handPropUse = handPropUse;
}

void MusicalStageParam_SetCommPokemon(MusicalStageParam *param, u8 pos, MusicalPokemon *pokemon) {
    param->pokes[pos] = pokemon;
    param->pokes[pos]->owner = MUSICAL_POKEMON_OWNER_COMM;
}

void MusicalStageParam_SetEquip(MusicalStageParam *param, u8 pos, u8 slot, u16 itemId, s16 rotation, u8 order) {
    MusicalPokemon *pokemon = param->pokes[pos];

    pokemon->equips[slot].itemId = itemId;
    pokemon->equips[slot].rotation = rotation;
    pokemon->equips[slot].slot = order;
}
