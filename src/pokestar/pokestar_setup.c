// The ROM names this file pokewood_setup.c.
#include "types.h"
#include "gfl/heap/heap.h"
#include "pokestar/pokestar_book.h"
#include "pokestar/pokestar_record_monitor.h"
#include "pokestar/pokestar_select_screen.h"
#include "pokestar/pokestar_system.h"
#include "system/game/game_data.h"
#include "system/game/game_event.h"
#include "system/game/game_record.h"
#include "system/game/game_system.h"
#include "system/save_data/save_data_pokestar.h"
#include "system/save_data/save_data_save_control.h"

// The event that keeps a movie's results and writes the Pokewood block to its slot
typedef struct {
    GameData *gameData;
    PokewoodSystem *sys;
    u32 slot;
    u16 state;
    // Set to 1 when the save ends with 2, and 0 when it ends with 3
    u16 *var;
} PokestarSaveEvent;

enum {
    STEP_KEEP_RESULTS,
    STEP_SAVE,
    STEP_FREE,
};

// What Pokestar_SaveDownloadedMovie returns when it ends
enum {
    SAVE_RESULT_SUCCESS = 2,
    SAVE_RESULT_FAILED,
};

PokestarBookParam *PokestarSetup_CreateBookParam(HeapID heapId, GameSystem *gsys, u16 *var) {
    GameData *gameData = GSYS_GetGameData(gsys);
    PlayerInfo *playerInfo = GetGameDataPlayerInfo(gameData);
    PokewoodSave *save = PokestarSave_Get(gameData);
    PokestarBookParam *param = GFL_HeapAllocate(heapId, sizeof(PokestarBookParam), TRUE, "pokewood_setup.c", 75);

    param->playerInfo = playerInfo;
    param->save = save;
    // The script's variable holds the book's signed result
    param->result = (s16 *)var;
    return param;
}

void PokestarSetup_FreeBookParam(PokestarBookParam *param) {
    GFL_HeapFree(param);
}

PokestarSelectScreenParam *PokestarSetup_CreateMenuParam(HeapID heapId, GameSystem *gsys, u16 mode, u16 *var) {
    GameData *gameData = GSYS_GetGameData(gsys);
    PlayerInfo *playerInfo = GetGameDataPlayerInfo(gameData);
    PokewoodSave *save = PokestarSave_Get(gameData);
    SaveControl *saveControl = GameData_GetSaveControl(gameData);
    PokestarSelectScreenParam *param =
        GFL_HeapAllocate(heapId, sizeof(PokestarSelectScreenParam), TRUE, "pokewood_setup.c", 111);

    param->playerInfo = playerInfo;
    param->saveControl = saveControl;
    param->result = var;
    param->save = save;
    param->mode = mode;
    return param;
}

void PokestarSetup_FreeMenuParam(PokestarSelectScreenParam *param) {
    GFL_HeapFree(param);
}

PokestarRecordMonitorParam *PokestarSetup_CreateRecordMonitorParam(HeapID heapId, GameSystem *gsys) {
    GameData *gameData = GSYS_GetGameData(gsys);
    PlayerInfo *playerInfo = GetGameDataPlayerInfo(gameData);
    PokewoodSave *save = PokestarSave_Get(gameData);
    PokestarRecordMonitorParam *param =
        GFL_HeapAllocate(heapId, sizeof(PokestarRecordMonitorParam), TRUE, "pokewood_setup.c", 189);

    param->playerInfo = playerInfo;
    param->save = save;
    return param;
}

void PokestarSetup_FreeRecordMonitorParam(PokestarRecordMonitorParam *param) {
    GFL_HeapFree(param);
}

static void Pokestar_KeepMovieResults(PokewoodSystem *sys, GameData *gameData, PokewoodSave *save, u32 slot) {
    PokestarSave_SetMovieFilmed(save, PokestarSystem_GetMovie(sys));
    PokestarSave_SetSlotWatched(save, slot, 0);
    PokestarSystem_PushLastSeries(gameData, sys, slot);
    Pokestar_CheckMedals(gameData);
    PokestarSystem_KeepBestRecord(gameData, sys);
    PokestarSystem_RecordScore(gameData, sys);
    PokestarSystem_UpdateCastFame(gameData, sys);
    RecordAddOne(getTrainerCardInfoBlkAddress(GameData_GetSaveControl(gameData)), 0x83);
}

static GameEventReturnCode EventPokestarSave_Callback(GameEvent *event, u32 *state, void *data) {
    PokestarSaveEvent *work = data;
    PokewoodSave *save = PokestarSave_Get(work->gameData);

    switch (*state) {
    case STEP_KEEP_RESULTS:
        Pokestar_KeepMovieResults(work->sys, work->gameData, save, work->slot);
        allocatePokestarBlk(HEAPID_FIELD_MAP);
        setPokestarBlk(PokestarSystem_GetPokestarBlk(work->sys));
        *state = STEP_SAVE;
    case STEP_SAVE:
        switch (Pokestar_SaveDownloadedMovie(work->gameData, HEAPID_FIELD_MAP, work->slot, &work->state)) {
        case SAVE_RESULT_FAILED:
            if (work->var != NULL) {
                *work->var = 0;
            }
            *state = STEP_FREE;
            break;
        case SAVE_RESULT_SUCCESS:
            if (work->var != NULL) {
                *work->var = 1;
            }
            *state = STEP_FREE;
            break;
        }
        break;
    case STEP_FREE:
        freeAndClearPokestarBlk();
        return GAMEEVENT_DONE;
    }
    return GAMEEVENT_CONTINUE;
}

GameEvent *EventPokestarSave_Create(GameSystem *gsys, u16 *var) {
    GameEvent *event = GameEvent_Create(gsys, NULL, EventPokestarSave_Callback, sizeof(PokestarSaveEvent));
    PokestarSaveEvent *work = GameEvent_GetData(event);

    work->gameData = GSYS_GetGameData(gsys);
    work->sys = *GameData_GetPokestarSystemPtr(work->gameData);
    work->slot = PokestarSystem_GetSaveSlot(work->sys);
    work->state = 0;
    work->var = var;
    return event;
}
