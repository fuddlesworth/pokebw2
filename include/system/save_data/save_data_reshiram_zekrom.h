#ifndef POKEBW2_SYSTEM_SAVE_DATA_SAVE_DATA_RESHIRAM_ZEKROM_H
#define POKEBW2_SYSTEM_SAVE_DATA_SAVE_DATA_RESHIRAM_ZEKROM_H

#include "types.h"
#include "pml/pml_pokemon_party.h"
#include "struct_decls.h"
#include "system/game/game_data.h"

// Save block 0x2b, which swan calls ReshZek: the Reshiram or Zekrom fused with Kyurem, kept while they are one
struct ReshZekSave {
    // A copy of the game data's own CityState, Black City's or White Forest's
    CityState cityState;
    PartyPkm pkm;
}; // size: 0xe0

// The size of the block, and its init, which clears the city state (overlay 12's CityState_Init)
u32 ReshiramZekromSave_GetSize(void);
void ReshiramZekromSave_Init(ReshZekSave *reshiramZekrom);
ReshZekSave *getReshiramZekromBlkAddress(SaveControl *save);
// Copies the city state in and out
void ReshiramZekromSave_SetCityState(ReshZekSave *reshiramZekrom, const CityState *src);
void ReshiramZekromSave_GetCityState(ReshZekSave *reshiramZekrom, CityState *dest);
// The fused Pokémon, and storing one
PartyPkm *ReshiramZekromSave_GetPkm(ReshZekSave *reshiramZekrom);
void ReshiramZekromSave_SetPkm(ReshZekSave *reshiramZekrom, const PartyPkm *pkm);

#endif // POKEBW2_SYSTEM_SAVE_DATA_SAVE_DATA_RESHIRAM_ZEKROM_H
