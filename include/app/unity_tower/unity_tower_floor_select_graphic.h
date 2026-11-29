#ifndef POKEBW2_APP_UNITY_TOWER_UNITY_TOWER_FLOOR_SELECT_GRAPHIC_H
#define POKEBW2_APP_UNITY_TOWER_UNITY_TOWER_FLOOR_SELECT_GRAPHIC_H

#include "types.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"

// un_select_graphic.c, which the ROM names: the BGs, cell actors and 3D system of the Unity Tower's floor select
// (overlay 311). The names are ours

typedef struct UnityTowerFloorSelectGraphic UnityTowerFloorSelectGraphic;

UnityTowerFloorSelectGraphic *UnityTowerFloorSelectGraphic_Create(u32 layout, HeapID heapId);
void UnityTowerFloorSelectGraphic_Free(UnityTowerFloorSelectGraphic *graphic);
// Called every frame
void UnityTowerFloorSelectGraphic_Update(UnityTowerFloorSelectGraphic *graphic);
CellActorUnit *UnityTowerFloorSelectGraphic_GetCellActorUnit(UnityTowerFloorSelectGraphic *graphic);

#endif // POKEBW2_APP_UNITY_TOWER_UNITY_TOWER_FLOOR_SELECT_GRAPHIC_H
