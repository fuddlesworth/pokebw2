#ifndef POKEBW2_COMMUNICATION_XTRANSCEIVER_COMM_COMM_GAME_CAMERA_GRAPHIC_H
#define POKEBW2_COMMUNICATION_XTRANSCEIVER_COMM_COMM_GAME_CAMERA_GRAPHIC_H

#include "types.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"

// The BGs and cell actors of the camera game's screens

CtvtGameCamGraphic *CtvtGameCamGraphic_Create(u32 layout, HeapID heapId);
void CtvtGameCamGraphic_Free(CtvtGameCamGraphic *graphic);
CellActorUnit *CtvtGameCamGraphic_GetClActUnit(CtvtGameCamGraphic *graphic);

#endif // POKEBW2_COMMUNICATION_XTRANSCEIVER_COMM_COMM_GAME_CAMERA_GRAPHIC_H
