#ifndef POKEBW2_ENTRALINK_FUNFEST_MISSION_FUNFEST_MISSION_APP_GRAPHIC_H
#define POKEBW2_ENTRALINK_FUNFEST_MISSION_FUNFEST_MISSION_APP_GRAPHIC_H

// The BGs, cell actors and 3D system of the Funfest mission screen (overlay 309), named after the ROM's
// "fmission_app_gra.c"

#include "types.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"

typedef struct FunfestMissionAppGraphic FunfestMissionAppGraphic;

FunfestMissionAppGraphic *FunfestMissionAppGraphic_Create(u32 layout, HeapID heapId);
void FunfestMissionAppGraphic_Free(FunfestMissionAppGraphic *graphic);
void FunfestMissionAppGraphic_Update(FunfestMissionAppGraphic *graphic);
// Around the frame's 3D drawing
void FunfestMissionAppGraphic_Begin3D(FunfestMissionAppGraphic *graphic);
void FunfestMissionAppGraphic_End3D(FunfestMissionAppGraphic *graphic);
CellActorUnit *FunfestMissionAppGraphic_GetCellActorUnit(FunfestMissionAppGraphic *graphic);

#endif // POKEBW2_ENTRALINK_FUNFEST_MISSION_FUNFEST_MISSION_APP_GRAPHIC_H
