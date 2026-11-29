#ifndef POKEBW2_COMMUNICATION_XTRANSCEIVER_LOCAL_LOCAL_GRAPHIC_H
#define POKEBW2_COMMUNICATION_XTRANSCEIVER_LOCAL_LOCAL_GRAPHIC_H

#include "types.h"
#include "communication/xtransceiver/local/local_common.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"

// local_tvt_graphic.c

LocalTvtGraphic *LocalTvtGraphic_Create(u32 layout, HeapID heapId);
void LocalTvtGraphic_Free(LocalTvtGraphic *graphic);
void LocalTvtGraphic_Update(LocalTvtGraphic *graphic);
CellActorUnit *LocalTvtGraphic_GetClActUnit(LocalTvtGraphic *graphic);

#endif // POKEBW2_COMMUNICATION_XTRANSCEIVER_LOCAL_LOCAL_GRAPHIC_H
