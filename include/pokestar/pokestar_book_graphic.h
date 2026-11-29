#ifndef POKEBW2_POKESTAR_POKESTAR_BOOK_GRAPHIC_H
#define POKEBW2_POKESTAR_POKESTAR_BOOK_GRAPHIC_H

// The BGs and cell actors of Pokéstar Studios' scenario book (overlay 322), named after the ROM's
// "pkwd_book_graphic.c"

#include "types.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"

typedef struct PokestarBookGraphic PokestarBookGraphic;

PokestarBookGraphic *PokestarBookGraphic_Create(u32 layout, HeapID heapId);
void PokestarBookGraphic_Free(PokestarBookGraphic *graphic);
void PokestarBookGraphic_Update(PokestarBookGraphic *graphic);
// The template's 3D frame, which this screen leaves empty
void PokestarBookGraphic_Begin3D(PokestarBookGraphic *graphic);
void PokestarBookGraphic_End3D(PokestarBookGraphic *graphic);
CellActorUnit *PokestarBookGraphic_GetCellActorUnit(PokestarBookGraphic *graphic);

#endif // POKEBW2_POKESTAR_POKESTAR_BOOK_GRAPHIC_H
