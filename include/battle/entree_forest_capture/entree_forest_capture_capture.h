#ifndef POKEBW2_BATTLE_ENTREE_FOREST_CAPTURE_ENTREE_FOREST_CAPTURE_CAPTURE_H
#define POKEBW2_BATTLE_ENTREE_FOREST_CAPTURE_ENTREE_FOREST_CAPTURE_CAPTURE_H

// Overlay 172's pdc.c, after its embedded name: catching a Pokémon of the Entree Forest. Overlay 330's
// event_pdc_return.c (app/event_pdc_return.h) shows the result. The process is started by overlay 12's
// scrcmd_entree_forest.c; its other files, pdc_main.c and pdc_msg.c, read the work through the getters

#include "types.h"
#include "gfl/heap/heap.h"
#include "gfl/task/task_proc_system.h"
#include "struct_decls.h"
#include "system/game/game_field_event.h"

// What the scene is given, 0x20 bytes. Only pdc.c reads the fields
typedef struct EntreeForestCaptureWork EntreeForestCaptureWork;

// Overlay 172
EntreeForestCaptureWork *EntreeForestCaptureWork_Create(GameData *gameData, PartyPkm *pkm, BattleFieldStatus *status,
                                                        PlayerInfo *playerInfo, BagSave *bag,
                                                        TrainerDataSave *trainerData, PokemonDexSave *pokedex,
                                                        HeapID heapId);
GameData *EntreeForestCaptureWork_GetGameData(const EntreeForestCaptureWork *work);
PartyPkm *EntreeForestCaptureWork_GetPkm(const EntreeForestCaptureWork *work);
BattleFieldStatus *EntreeForestCaptureWork_GetFieldStatus(const EntreeForestCaptureWork *work);
PlayerInfo *EntreeForestCaptureWork_GetPlayerInfo(const EntreeForestCaptureWork *work);
BagSave *EntreeForestCaptureWork_GetBag(const EntreeForestCaptureWork *work);
TrainerDataSave *EntreeForestCaptureWork_GetTrainerData(const EntreeForestCaptureWork *work);
PokemonDexSave *EntreeForestCaptureWork_GetPokedex(const EntreeForestCaptureWork *work);
// Whether the Pokémon was caught
BOOL EntreeForestCaptureWork_IsCaught(const EntreeForestCaptureWork *work);

// The process's functions: init, main and exit
extern const GameProcFunctions ENTREE_FOREST_CAPTURE_PROC_FUNCTIONS;

#endif // POKEBW2_BATTLE_ENTREE_FOREST_CAPTURE_ENTREE_FOREST_CAPTURE_CAPTURE_H
