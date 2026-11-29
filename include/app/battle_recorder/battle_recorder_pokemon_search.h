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
    BATTLE_RECORDER_POKESEARCH_SELECT_NONE,
    BATTLE_RECORDER_POKESEARCH_SELECT_CANCEL,
    BATTLE_RECORDER_POKESEARCH_SELECT_DECIDE,
};

BrPokeSearch *BattleRecorderPokemonSearch_Init(PokeDexSave *pokedex, BrRes *res, CellActorUnit *unit, BmpOamSys *bmpoam,
                                               BrFade *fade, BrBallEffect *ballMain, BrBallEffect *ballSub,
                                               HeapID heapId);
void BattleRecorderPokemonSearch_Exit(BrPokeSearch *p_work);
void BattleRecorderPokemonSearch_Main(BrPokeSearch *p_work);
// TRUE once its text is printed
BOOL BattleRecorderPokemonSearch_PrintMain(BrPokeSearch *p_work);
void BattleRecorderPokemonSearch_StartUp(BrPokeSearch *p_work);
void BattleRecorderPokemonSearch_CleanUp(BrPokeSearch *p_work);
// A BR_POKESEARCH_SELECT_*, with the species in species once one is decided
u32 BattleRecorderPokemonSearch_GetSelect(const BrPokeSearch *cp_work, u16 *species);

#endif // POKEBW2_APP_BATTLE_RECORDER_BATTLE_RECORDER_POKEMON_SEARCH_H
