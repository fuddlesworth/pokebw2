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

// What BrPokeSearch_GetSelect gives
enum {
    BR_POKESEARCH_SELECT_NONE,
    BR_POKESEARCH_SELECT_CANCEL,
    BR_POKESEARCH_SELECT_DECIDE,
};

BrPokeSearch *BrPokeSearch_Init(PokeDexSave *pokedex, BrRes *res, CellActorUnit *unit, BmpOamSys *bmpoam, BrFade *fade,
                                BrBallEffect *ballMain, BrBallEffect *ballSub, HeapID heapId);
void BrPokeSearch_Exit(BrPokeSearch *p_wk);
void BrPokeSearch_Main(BrPokeSearch *p_wk);
// TRUE once its text is printed
BOOL BrPokeSearch_PrintMain(BrPokeSearch *p_wk);
void BrPokeSearch_StartUp(BrPokeSearch *p_wk);
void BrPokeSearch_CleanUp(BrPokeSearch *p_wk);
// A BR_POKESEARCH_SELECT_*, with the species in species once one is decided
u32 BrPokeSearch_GetSelect(const BrPokeSearch *cp_wk, u16 *species);

#endif // POKEBW2_APP_BATTLE_RECORDER_BATTLE_RECORDER_POKEMON_SEARCH_H
