#ifndef POKEBW2_POKESTAR_POKESTAR_RECORD_MONITOR_GRAPHIC_H
#define POKEBW2_POKESTAR_POKESTAR_RECORD_MONITOR_GRAPHIC_H

// The BGs and cell actors of Pokéstar Studios' record monitor (overlay 325), named after the ROM's
// "pkwd_record_monitor_graphic.c"

#include "types.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"

typedef struct PokestarRecordMonitorGraphic PokestarRecordMonitorGraphic;

PokestarRecordMonitorGraphic *PokestarRecordMonitorGraphic_Create(u32 layout, HeapID heapId);
void PokestarRecordMonitorGraphic_Free(PokestarRecordMonitorGraphic *graphic);
void PokestarRecordMonitorGraphic_Update(PokestarRecordMonitorGraphic *graphic);
// Empty: the template's screens with a 3D system draw between them
void PokestarRecordMonitorGraphic_Begin3D(PokestarRecordMonitorGraphic *graphic);
void PokestarRecordMonitorGraphic_End3D(PokestarRecordMonitorGraphic *graphic);
CellActorUnit *PokestarRecordMonitorGraphic_GetCellActorUnit(PokestarRecordMonitorGraphic *graphic);

#endif // POKEBW2_POKESTAR_POKESTAR_RECORD_MONITOR_GRAPHIC_H
