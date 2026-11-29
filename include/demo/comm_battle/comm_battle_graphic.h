#ifndef POKEBW2_DEMO_COMM_BATTLE_COMM_BATTLE_GRAPHIC_H
#define POKEBW2_DEMO_COMM_BATTLE_COMM_BATTLE_GRAPHIC_H

// The BGs, cell actors and 3D system of the link battle's introduction and result screen (overlay 305), named after
// the ROM's "comm_btl_demo_graphic.c"

#include "types.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"

typedef struct CommBattleDemoGraphic CommBattleDemoGraphic;

CommBattleDemoGraphic *CommBattleDemoGraphic_Create(u32 layout, HeapID heapId);
void CommBattleDemoGraphic_Free(CommBattleDemoGraphic *graphic);
void CommBattleDemoGraphic_Update(CommBattleDemoGraphic *graphic);
// Around the frame's 3D drawing
void CommBattleDemoGraphic_Begin3D(CommBattleDemoGraphic *graphic);
void CommBattleDemoGraphic_End3D(CommBattleDemoGraphic *graphic);
CellActorUnit *CommBattleDemoGraphic_GetCellActorUnit(CommBattleDemoGraphic *graphic);

#endif // POKEBW2_DEMO_COMM_BATTLE_COMM_BATTLE_GRAPHIC_H
