#ifndef POKEBW2_FIELD_EVENT_EVENT_DAY_CARE_H
#define POKEBW2_FIELD_EVENT_EVENT_DAY_CARE_H

#include "types.h"
#include "app/party_list/party_list.h"
#include "app/pokemon_status/pokemon_status.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"
#include "system/game/game_event.h"

// The event that picks a party Pokémon to leave at the day care
typedef struct {
    GameSystem *gsys;
    Field *field;
    PokemonListParam *partyParam;
    PokemonStatusParam *summaryParam;
    u16 *result;
} DayCarePokemonSelectWork;

DayCare *Field_GetDayCare(Field *field);
BOOL DayCare_CheckSpawnFlag(DayCare *dayCare);
void DayCare_Breed(DayCare *dayCare, PokemonParty *party);
void DayCare_CheckResetSeed(DayCare *dayCare);
GameEvent *EventDayCarePokemonSelect_Create(GameSystem *gsys, Field *field, u16 *result);
GameEventReturnCode EventDayCarePokemonSelect_Callback(GameEvent *event, u32 *state, void *data);
void DayCare_AddPkm(DayCare *dayCare, PokemonParty *party, u32 slot);
void DayCare_RemovePkm(DayCare *dayCare, u32 slot, PokemonParty *party);
u8 DayCare_GetPkmCount(DayCare *dayCare);
u32 DayCare_CalculationEggSpawnChance(DayCare *dayCare);
PartyPkm *DayCare_GetPkm(DayCare *dayCare, u32 slot);
u32 DayCare_CalculationNewLevel(DayCare *dayCare, u32 slot);
u32 DayCare_CalculationLevelGain(DayCare *dayCare, u32 slot);
u32 DayCare_CalculationWithdrawCost(DayCare *dayCare, u32 slot);
u32 getNameGenderStatus(PartyPkm *pkm);
// The day care's work for the field, over the day care's save data
DayCare *DayCare_Create(HeapID heapId, Field *field, DayCareSave *save);
void DayCare_Free(DayCare *dayCare);
// Counts a step of the Pokémon left there, and returns TRUE when an egg appears
BOOL DayCare_Update(DayCare *dayCare);

#endif // POKEBW2_FIELD_EVENT_EVENT_DAY_CARE_H
