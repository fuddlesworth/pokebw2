#ifndef POKEBW2_FIELD_BEACON_BEACON_DETAIL_GRAPHIC_H
#define POKEBW2_FIELD_BEACON_BEACON_DETAIL_GRAPHIC_H

// The BGs and cell actors of the screen of a beacon's details (overlay 308), named after the ROM's
// "beacon_detail_gra.c"

#include "types.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"

typedef struct BeaconDetailGraphic BeaconDetailGraphic;

BeaconDetailGraphic *BeaconDetailGraphic_Create(u32 layout, HeapID heapId);
void BeaconDetailGraphic_Free(BeaconDetailGraphic *graphic);
void BeaconDetailGraphic_Update(BeaconDetailGraphic *graphic);
CellActorUnit *BeaconDetailGraphic_GetCellActorUnit(BeaconDetailGraphic *graphic);

#endif // POKEBW2_FIELD_BEACON_BEACON_DETAIL_GRAPHIC_H
