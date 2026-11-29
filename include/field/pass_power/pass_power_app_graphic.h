#ifndef POKEBW2_FIELD_PASS_POWER_PASS_POWER_APP_GRAPHIC_H
#define POKEBW2_FIELD_PASS_POWER_PASS_POWER_APP_GRAPHIC_H

// The BGs and cell actors of the Pass Power screen (overlay 328), named after the ROM's "gpower_app_graphic.c"

#include "types.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"

typedef struct PassPowerAppGraphic PassPowerAppGraphic;

PassPowerAppGraphic *PassPowerAppGraphic_Create(u32 layout, HeapID heapId);
void PassPowerAppGraphic_Free(PassPowerAppGraphic *graphic);
void PassPowerAppGraphic_Update(PassPowerAppGraphic *graphic);
// Around the frame's 3D drawing; the screen has none, so both are empty
void PassPowerAppGraphic_Begin3D(PassPowerAppGraphic *graphic);
void PassPowerAppGraphic_End3D(PassPowerAppGraphic *graphic);
CellActorUnit *PassPowerAppGraphic_GetCellActorUnit(PassPowerAppGraphic *graphic);

#endif // POKEBW2_FIELD_PASS_POWER_PASS_POWER_APP_GRAPHIC_H
