#ifndef POKEBW2_PML_PML_WALKING_POKEMON_DATA_H
#define POKEBW2_PML_PML_WALKING_POKEMON_DATA_H

#include "types.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"

// The field models of walking Pokémon (tpoke_data.c): which object code a species, sex and form use. Names from swan
// (https://github.com/ds-pokemon-hacking/swan, GPL-3.0), except WALKING_POKEMON_INDEX_NONE and WALKING_POKEMON_SEX_ANY

// What GetFieldPokemonActorLUTIndex_ returns when no entry fits
#define WALKING_POKEMON_INDEX_NONE 0xFFFF

WalkingPokemonData *LoadWalkingPokemonData(HeapID heapId);
void FreeWalkingPokemonData(WalkingPokemonData *data);
// The object code of the entry that fits the Pokémon, or of entry 0 if none does
u16 GetPokemonFieldOBJCODE(WalkingPokemonData *data, u16 species, u16 sex, u16 form);
BOOL IsFieldPokemonSpriteHugeBillboard(GameData *unused, WalkingPokemonData *data, u16 species, u16 sex, u16 form);
// The index of the entry that fits the Pokémon, or WALKING_POKEMON_INDEX_NONE
int GetFieldPokemonActorLUTIndex_(const WalkingPokemonData *data, u16 species, u16 sex, u16 form);

#endif // POKEBW2_PML_PML_WALKING_POKEMON_DATA_H
