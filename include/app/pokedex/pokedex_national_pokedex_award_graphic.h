#ifndef POKEBW2_APP_POKEDEX_POKEDEX_NATIONAL_POKEDEX_AWARD_GRAPHIC_H
#define POKEBW2_APP_POKEDEX_POKEDEX_NATIONAL_POKEDEX_AWARD_GRAPHIC_H

// The BGs, cell actors and 3D system of the national Pokédex diploma (overlay 315), named after the ROM's
// "zenkoku_zukan_award_graphic.c"

#include "types.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"

typedef struct NationalPokedexAwardGraphic NationalPokedexAwardGraphic;

NationalPokedexAwardGraphic *NationalPokedexAwardGraphic_Create(u32 layout, HeapID heapId);
void NationalPokedexAwardGraphic_Free(NationalPokedexAwardGraphic *graphic);
void NationalPokedexAwardGraphic_Update(NationalPokedexAwardGraphic *graphic);
CellActorUnit *NationalPokedexAwardGraphic_GetCellActorUnit(NationalPokedexAwardGraphic *graphic);

typedef struct {
    u32 bg;
    BGSetup setup;
    u32 mode;
    u32 enabled;
} NationalPokedexAwardBGSetup;

#endif // POKEBW2_APP_POKEDEX_POKEDEX_NATIONAL_POKEDEX_AWARD_GRAPHIC_H
