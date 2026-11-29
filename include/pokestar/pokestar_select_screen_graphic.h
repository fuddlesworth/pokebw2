#ifndef POKEBW2_POKESTAR_POKESTAR_SELECT_SCREEN_GRAPHIC_H
#define POKEBW2_POKESTAR_POKESTAR_SELECT_SCREEN_GRAPHIC_H

// The BGs and cell actors of Pokéstar Studios' movie select screen (overlay 323), named after the ROM's
// "pkwd_selectscreen_graphic.c"

#include "types.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"

typedef struct PokestarSelectScreenGraphic PokestarSelectScreenGraphic;

PokestarSelectScreenGraphic *PokestarSelectScreenGraphic_Create(u32 layout, HeapID heapId);
void PokestarSelectScreenGraphic_Free(PokestarSelectScreenGraphic *graphic);
void PokestarSelectScreenGraphic_Update(PokestarSelectScreenGraphic *graphic);
CellActorUnit *PokestarSelectScreenGraphic_GetCellActorUnit(PokestarSelectScreenGraphic *graphic);

typedef struct {
    // The BG system's state: never read or written
    u32 state;
} PokestarSelectScreenBG;

#endif // POKEBW2_POKESTAR_POKESTAR_SELECT_SCREEN_GRAPHIC_H
