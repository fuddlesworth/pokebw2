// The ROM names this file pdc.c.
// The Entree Forest capture (overlay 172): the process that overlay 12's scrcmd_entree_forest.c queues, which shows
// the Pokémon of the dream appearing and lets the player throw a Dream Ball at it. The name is the ROM's string, from
// GFL_HeapAllocate's assert. pdc_main.c has the scene and pdc_msg.c the messages

#include "types.h"
#include "battle/entree_forest_capture/entree_forest_capture_capture.h"
#include "battle/entree_forest_capture/entree_forest_capture_main.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "gfl/task/task_gf_overlay.h"
#include "gfl/task/task_proc_system.h"

struct PdcWork {
    GameData *gameData;
    PartyPkm *pkm;
    BattleFieldStatus *status;
    PlayerInfo *playerInfo;
    BagSave *bag;
    TrainerDataSave *trainerData;
    PokemonDexSave *pokedex;
    BOOL caught;
};

// The process's work
typedef struct {
    PdcMain *main;
    PdcWork *pdc;
    HeapID heapId;
} PdcProcWork;

static BOOL Pdc_ProcInit(GameProc *proc, u32 *state, void *param, void *work);
static BOOL Pdc_ProcMain(GameProc *proc, u32 *state, void *param, void *work);
static BOOL Pdc_ProcExit(GameProc *proc, u32 *state, void *param, void *work);

PdcWork *PdcWork_Create(GameData *gameData, PartyPkm *pkm, BattleFieldStatus *status, PlayerInfo *playerInfo,
                        BagSave *bag, TrainerDataSave *trainerData, PokemonDexSave *pokedex, HeapID heapId) {
    PdcWork *data = GFL_HeapAllocate(heapId, sizeof(PdcWork), FALSE, "pdc.c", 80);

    data->gameData = gameData;
    data->pkm = pkm;
    data->status = status;
    data->playerInfo = playerInfo;
    data->bag = bag;
    data->trainerData = trainerData;
    data->pokedex = pokedex;
    data->caught = FALSE;
    return data;
}

GameData *PdcWork_GetGameData(const PdcWork *data) {
    return data->gameData;
}

PartyPkm *PdcWork_GetPkm(const PdcWork *data) {
    return data->pkm;
}

BattleFieldStatus *PdcWork_GetFieldStatus(const PdcWork *data) {
    return data->status;
}

PlayerInfo *PdcWork_GetPlayerInfo(const PdcWork *data) {
    return data->playerInfo;
}

BagSave *PdcWork_GetBag(const PdcWork *data) {
    return data->bag;
}

TrainerDataSave *PdcWork_GetTrainerData(const PdcWork *data) {
    return data->trainerData;
}

PokemonDexSave *PdcWork_GetPokedex(const PdcWork *data) {
    return data->pokedex;
}

BOOL PdcWork_IsCaught(const PdcWork *data) {
    return data->caught;
}

const GameProcFunctions PDC_PROC_FUNCTIONS = {
    Pdc_ProcInit,
    Pdc_ProcMain,
    Pdc_ProcExit,
};

static BOOL Pdc_ProcInit(GameProc *proc, u32 *state, void *param, void *data) {
    PdcWork *pdc = param;
    PdcProcWork *work;

    GFL_OvlLoad(OVERLAY_ID(168));
    GFL_HeapCreateChild(HEAPID_USER, HEAPID_PDC, 0xc0000);
    work = GFL_ProcInitSubsystem(proc, sizeof(PdcProcWork), HEAPID_PDC);
    MIi_CpuClearFast(0, work, sizeof(PdcProcWork));
    work->heapId = HEAPID_PDC;
    work->main = PdcMain_Create(pdc, work->heapId);
    work->pdc = pdc;
    return TRUE;
}

static BOOL Pdc_ProcMain(GameProc *proc, u32 *state, void *param, void *data) {
    PdcProcWork *work = data;

    work->pdc->caught = PdcMain_Update(work->main);
    if (work->pdc->caught) {
        return TRUE;
    }
    return FALSE;
}

static BOOL Pdc_ProcExit(GameProc *proc, u32 *state, void *param, void *data) {
    PdcProcWork *work = data;

    PdcMain_Free(work->main);
    GFL_ProcReleaseSubsystem(proc);
    GFL_HeapDelete(HEAPID_PDC);
    GFL_OvlUnload(OVERLAY_ID(168));
    return TRUE;
}
