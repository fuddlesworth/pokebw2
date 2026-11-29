#ifndef POKEBW2_APP_POKEMON_SELECT_POKEMON_SELECT_GRAPHIC_H
#define POKEBW2_APP_POKEMON_SELECT_POKEMON_SELECT_GRAPHIC_H

// The BGs, cell actors and 3D system of the starter Pokémon choice (overlay 316), named after the ROM's
// "psel_graphic.c"

#include "types.h"
#include "gfl/g3d/g3d_system.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"

typedef struct PokemonSelectGraphic PokemonSelectGraphic;

PokemonSelectGraphic *PokemonSelectGraphic_Create(u32 layout, HeapID heapId);
void PokemonSelectGraphic_Free(PokemonSelectGraphic *graphic);
void PokemonSelectGraphic_Update(PokemonSelectGraphic *graphic);
// Around the frame's 3D drawing
void PokemonSelectGraphic_Begin3D(PokemonSelectGraphic *graphic);
void PokemonSelectGraphic_End3D(PokemonSelectGraphic *graphic);
CellActorUnit *PokemonSelectGraphic_GetCellActorUnit(PokemonSelectGraphic *graphic);
G3DCamera *PokemonSelectGraphic_GetCamera(PokemonSelectGraphic *graphic);

#endif // POKEBW2_APP_POKEMON_SELECT_POKEMON_SELECT_GRAPHIC_H
