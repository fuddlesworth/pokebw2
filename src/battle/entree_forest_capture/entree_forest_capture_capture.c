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

struct EntreeForestCaptureWork {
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
    EntreeForestCaptureMain *main;
    EntreeForestCaptureWork *entreeForestCapture;
    HeapID heapId;
} EntreeForestCaptureProcWork;

static BOOL EntreeForestCapture_ProcInit(GameProc *proc, u32 *state, void *param, void *work);
static BOOL EntreeForestCapture_ProcMain(GameProc *proc, u32 *state, void *param, void *work);
static BOOL EntreeForestCapture_ProcExit(GameProc *proc, u32 *state, void *param, void *work);

EntreeForestCaptureWork *EntreeForestCaptureWork_Create(GameData *gameData, PartyPkm *pkm, BattleFieldStatus *status,
                                                        PlayerInfo *playerInfo, BagSave *bag,
                                                        TrainerDataSave *trainerData, PokemonDexSave *pokedex,
                                                        HeapID heapId) {
    EntreeForestCaptureWork *data = GFL_HeapAllocate(heapId, sizeof(EntreeForestCaptureWork), FALSE, "pdc.c", 80);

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

GameData *EntreeForestCaptureWork_GetGameData(const EntreeForestCaptureWork *data) {
    return data->gameData;
}

PartyPkm *EntreeForestCaptureWork_GetPkm(const EntreeForestCaptureWork *data) {
    return data->pkm;
}

BattleFieldStatus *EntreeForestCaptureWork_GetFieldStatus(const EntreeForestCaptureWork *data) {
    return data->status;
}

PlayerInfo *EntreeForestCaptureWork_GetPlayerInfo(const EntreeForestCaptureWork *data) {
    return data->playerInfo;
}

BagSave *EntreeForestCaptureWork_GetBag(const EntreeForestCaptureWork *data) {
    return data->bag;
}

TrainerDataSave *EntreeForestCaptureWork_GetTrainerData(const EntreeForestCaptureWork *data) {
    return data->trainerData;
}

PokemonDexSave *EntreeForestCaptureWork_GetPokedex(const EntreeForestCaptureWork *data) {
    return data->pokedex;
}

BOOL EntreeForestCaptureWork_IsCaught(const EntreeForestCaptureWork *data) {
    return data->caught;
}

const GameProcFunctions ENTREE_FOREST_CAPTURE_PROC_FUNCTIONS = {
    EntreeForestCapture_ProcInit,
    EntreeForestCapture_ProcMain,
    EntreeForestCapture_ProcExit,
};

static BOOL EntreeForestCapture_ProcInit(GameProc *proc, u32 *state, void *param, void *data) {
    EntreeForestCaptureWork *entreeForestCapture = param;
    EntreeForestCaptureProcWork *work;

    GFL_OvlLoad(OVERLAY_ID(168));
    GFL_HeapCreateChild(HEAPID_USER, HEAPID_ENTREE_FOREST_CAPTURE, 0xc0000);
    work = GFL_ProcInitSubsystem(proc, sizeof(EntreeForestCaptureProcWork), HEAPID_ENTREE_FOREST_CAPTURE);
    MIi_CpuClearFast(0, work, sizeof(EntreeForestCaptureProcWork));
    work->heapId = HEAPID_ENTREE_FOREST_CAPTURE;
    work->main = EntreeForestCaptureMain_Create(entreeForestCapture, work->heapId);
    work->entreeForestCapture = entreeForestCapture;
    return TRUE;
}

static BOOL EntreeForestCapture_ProcMain(GameProc *proc, u32 *state, void *param, void *data) {
    EntreeForestCaptureProcWork *work = data;

    work->entreeForestCapture->caught = EntreeForestCaptureMain_Update(work->main);
    if (work->entreeForestCapture->caught) {
        return TRUE;
    }
    return FALSE;
}

static BOOL EntreeForestCapture_ProcExit(GameProc *proc, u32 *state, void *param, void *data) {
    EntreeForestCaptureProcWork *work = data;

    EntreeForestCaptureMain_Free(work->main);
    GFL_ProcReleaseSubsystem(proc);
    GFL_HeapDelete(HEAPID_ENTREE_FOREST_CAPTURE);
    GFL_OvlUnload(OVERLAY_ID(168));
    return TRUE;
}
