#ifndef POKEBW2_COMMUNICATION_XTRANSCEIVER_LOCAL_LOCAL_GRAPHIC_H
#define POKEBW2_COMMUNICATION_XTRANSCEIVER_LOCAL_LOCAL_GRAPHIC_H

#include "types.h"
#include "communication/xtransceiver/local/local_common.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"

// local_tvt_graphic.c

LocalXtransceiverGraphic *LocalXtransceiverGraphic_Create(u32 layout, HeapID heapId);
void LocalXtransceiverGraphic_Free(LocalXtransceiverGraphic *graphic);
void LocalXtransceiverGraphic_Update(LocalXtransceiverGraphic *graphic);
CellActorUnit *LocalXtransceiverGraphic_GetCellActorUnit(LocalXtransceiverGraphic *graphic);

#endif // POKEBW2_COMMUNICATION_XTRANSCEIVER_LOCAL_LOCAL_GRAPHIC_H
