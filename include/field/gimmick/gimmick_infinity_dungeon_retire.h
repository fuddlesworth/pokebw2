#ifndef POKEBW2_FIELD_GIMMICK_GIMMICK_INFINITY_DUNGEON_RETIRE_H
#define POKEBW2_FIELD_GIMMICK_GIMMICK_INFINITY_DUNGEON_RETIRE_H

#include "types.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"

// inf_dungeon_retire.c, overlay 127, which the ROM names: the touch screen's menu for leaving the dungeon

// The menu's work, which the field subscreen of overlay 36 holds
typedef struct InfinityDungeonRetire InfinityDungeonRetire;

// The event opens the retire menu and writes the field app result: FIELD_APP_RESULT_SCRIPT for yes, or
// FIELD_APP_RESULT_RETURN for no
GameEvent *InfinityDungeonRetire_CreateEvent(GameSystem *gsys, Field *field, u32 screenId, u32 *result);
InfinityDungeonRetire *InfinityDungeonRetire_Create(FieldSubscreen *subscreen, GameSystem *gsys, HeapID heapId);
void InfinityDungeonRetire_Update(InfinityDungeonRetire *work);
void InfinityDungeonRetire_Free(InfinityDungeonRetire *work);

#endif // POKEBW2_FIELD_GIMMICK_GIMMICK_INFINITY_DUNGEON_RETIRE_H
