#ifndef POKEBW2_APP_BATTLE_RECORDER_BATTLE_RECORDER_RECORD_SELECT_GRAPHIC_H
#define POKEBW2_APP_BATTLE_RECORDER_BATTLE_RECORDER_RECORD_SELECT_GRAPHIC_H

// The BGs, cell actors and 3D system of the "save this battle video?" screen (overlay 306), named after the ROM's
// "btl_rec_sel_graphic.c"

#include "types.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"

typedef struct BattleRecordSelectGraphic BattleRecordSelectGraphic;

BattleRecordSelectGraphic *BattleRecordSelectGraphic_Create(u32 layout, HeapID heapId);
void BattleRecordSelectGraphic_Free(BattleRecordSelectGraphic *graphic);
void BattleRecordSelectGraphic_Update(BattleRecordSelectGraphic *graphic);
// Around the frame's 3D drawing
void BattleRecordSelectGraphic_Begin3D(BattleRecordSelectGraphic *graphic);
void BattleRecordSelectGraphic_End3D(BattleRecordSelectGraphic *graphic);
CellActorUnit *BattleRecordSelectGraphic_GetCellActorUnit(BattleRecordSelectGraphic *graphic);

typedef struct {
    u32 bg;
    BGSetup setup;
    u32 mode;
    u32 enabled;
} BattleRecordSelectBGSetup;

#endif // POKEBW2_APP_BATTLE_RECORDER_BATTLE_RECORDER_RECORD_SELECT_GRAPHIC_H
