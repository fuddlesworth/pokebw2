#ifndef POKEBW2_ENTRALINK_FUNFEST_MISSION_FUNFEST_MISSION_APP_GRAPHIC_H
#define POKEBW2_ENTRALINK_FUNFEST_MISSION_FUNFEST_MISSION_APP_GRAPHIC_H

// The BGs, cell actors and 3D system of the Funfest mission screen (overlay 309), named after the ROM's
// "fmission_app_gra.c"

#include "types.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"

typedef struct FMissionAppGraphic FMissionAppGraphic;

FMissionAppGraphic *FMissionAppGraphic_Create(u32 layout, HeapID heapId);
void FMissionAppGraphic_Free(FMissionAppGraphic *graphic);
void FMissionAppGraphic_Update(FMissionAppGraphic *graphic);
// Around the frame's 3D drawing
void FMissionAppGraphic_Begin3D(FMissionAppGraphic *graphic);
void FMissionAppGraphic_End3D(FMissionAppGraphic *graphic);
CellActorUnit *FMissionAppGraphic_GetCellActorUnit(FMissionAppGraphic *graphic);

#endif // POKEBW2_ENTRALINK_FUNFEST_MISSION_FUNFEST_MISSION_APP_GRAPHIC_H
