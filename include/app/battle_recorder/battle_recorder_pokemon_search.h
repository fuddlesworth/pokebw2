#ifndef POKEBW2_APP_BATTLE_RECORDER_BATTLE_RECORDER_POKEMON_SEARCH_H
#define POKEBW2_APP_BATTLE_RECORDER_BATTLE_RECORDER_POKEMON_SEARCH_H

#include "types.h"
#include "app/battle_recorder/battle_recorder_util.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"
#include "system/save_data/save_data_save_control.h"
#include "system/ui/ui_bmp_oam.h"

// The Battle Recorder's Pokémon search (br_pokesearch.c): picks a Pokémon by the first letter of its name and then
// from a list

// What BattleRecorderPokemonSearch_GetSelect gives
enum {
    BATTLE_RECORDER_POKEMON_SEARCH_SELECT_NONE,
    BATTLE_RECORDER_POKEMON_SEARCH_SELECT_CANCEL,
    BATTLE_RECORDER_POKEMON_SEARCH_SELECT_DECIDE,
};

BattleRecorderPokemonSearch *BattleRecorderPokemonSearch_Init(PokemonDexSave *pokedex, BattleRecorderResource *res,
                                                              CellActorUnit *unit, BmpOamSystem *bmpoam,
                                                              BattleRecorderFade *fade,
                                                              BattleRecorderBallEffect *ballMain,
                                                              BattleRecorderBallEffect *ballSub, HeapID heapId);
void BattleRecorderPokemonSearch_Exit(BattleRecorderPokemonSearch *p_work);
void BattleRecorderPokemonSearch_Main(BattleRecorderPokemonSearch *p_work);
// TRUE once its text is printed
BOOL BattleRecorderPokemonSearch_PrintMain(BattleRecorderPokemonSearch *p_work);
void BattleRecorderPokemonSearch_StartUp(BattleRecorderPokemonSearch *p_work);
void BattleRecorderPokemonSearch_CleanUp(BattleRecorderPokemonSearch *p_work);
// A BR_POKESEARCH_SELECT_*, with the species in species once one is decided
u32 BattleRecorderPokemonSearch_GetSelect(const BattleRecorderPokemonSearch *cp_work, u16 *species);

#endif // POKEBW2_APP_BATTLE_RECORDER_BATTLE_RECORDER_POKEMON_SEARCH_H
