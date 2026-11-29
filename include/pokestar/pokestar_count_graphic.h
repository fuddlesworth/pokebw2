#ifndef POKEBW2_POKESTAR_POKESTAR_COUNT_GRAPHIC_H
#define POKEBW2_POKESTAR_POKESTAR_COUNT_GRAPHIC_H

// The BGs, cell actors and palette fades of the Pokéstar Studios movie's opening (overlay 321), named after the ROM's
// "pkwd_count_graphic.c"

#include "types.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"

typedef struct PokestarCountGraphic PokestarCountGraphic;

PokestarCountGraphic *PokestarCountGraphic_Create(u32 layout, HeapID heapId);
void PokestarCountGraphic_Free(PokestarCountGraphic *graphic);
void PokestarCountGraphic_Update(PokestarCountGraphic *graphic);
// Both do nothing
void PokestarCountGraphic_Unused1(PokestarCountGraphic *graphic);
void PokestarCountGraphic_Unused2(PokestarCountGraphic *graphic);
CellActorUnit *PokestarCountGraphic_GetCellActorUnit(PokestarCountGraphic *graphic);
PaletteFade *PokestarCountGraphic_GetPaletteFade(PokestarCountGraphic *graphic);

#endif // POKEBW2_POKESTAR_POKESTAR_COUNT_GRAPHIC_H
