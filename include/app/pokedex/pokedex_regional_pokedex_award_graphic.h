#ifndef POKEBW2_APP_POKEDEX_POKEDEX_REGIONAL_POKEDEX_AWARD_GRAPHIC_H
#define POKEBW2_APP_POKEDEX_POKEDEX_REGIONAL_POKEDEX_AWARD_GRAPHIC_H

// The BGs, cell actors and 3D system of the regional Pokédex diploma (overlay 314), named after the ROM's
// "chihou_zukan_award_graphic.c"

#include "types.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"

typedef struct RegionalPokedexAwardGraphic RegionalPokedexAwardGraphic;

RegionalPokedexAwardGraphic *RegionalPokedexAwardGraphic_Create(u32 layout, HeapID heapId);
void RegionalPokedexAwardGraphic_Free(RegionalPokedexAwardGraphic *graphic);
void RegionalPokedexAwardGraphic_Update(RegionalPokedexAwardGraphic *graphic);
CellActorUnit *RegionalPokedexAwardGraphic_GetCellActorUnit(RegionalPokedexAwardGraphic *graphic);

typedef struct {
    u32 bg;
    BGSetup setup;
    u32 mode;
    u32 enabled;
} RegionalPokedexAwardBGSetup;

#endif // POKEBW2_APP_POKEDEX_POKEDEX_REGIONAL_POKEDEX_AWARD_GRAPHIC_H
