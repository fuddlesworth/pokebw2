#ifndef POKEBW2_COMMUNICATION_XTRANSCEIVER_LOCAL_LOCAL_GRAPHIC_H
#define POKEBW2_COMMUNICATION_XTRANSCEIVER_LOCAL_LOCAL_GRAPHIC_H

#include "types.h"
#include "communication/xtransceiver/local/local_common.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"

// local_tvt_graphic.c

LocalTvtGraphic *LocalXtransceiverGraphic_Create(u32 layout, HeapID heapId);
void LocalXtransceiverGraphic_Free(LocalTvtGraphic *graphic);
void LocalXtransceiverGraphic_Update(LocalTvtGraphic *graphic);
CellActorUnit *LocalXtransceiverGraphic_GetCellActorUnit(LocalTvtGraphic *graphic);

#endif // POKEBW2_COMMUNICATION_XTRANSCEIVER_LOCAL_LOCAL_GRAPHIC_H
