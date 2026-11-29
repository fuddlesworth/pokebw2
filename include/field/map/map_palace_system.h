#ifndef POKEBW2_FIELD_MAP_MAP_PALACE_SYSTEM_H
#define POKEBW2_FIELD_MAP_MAP_PALACE_SYSTEM_H

#include "types.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"

typedef struct FieldPalaceSystem {
    GameSystem *gsys;
    Field *field;
    u8 *luminanceTable;
} FieldPalaceSystem;

FieldPalaceSystem *FieldPalaceSystem_Create(HeapID heapId, GameSystem *gsys, Field *field, u16 zoneId);
void FieldPalaceSystem_InitPostFX(FieldPalaceSystem *sys, u16 zoneId, HeapID heapId);
void FieldPalaceSystem_LoadLuminanceTable(FieldPalaceSystem *sys, u32 fileId, u16 zoneId, u32 season, HeapID heapId);
void FieldPalaceSystem_Free(FieldPalaceSystem *sys);
u8 *FieldPalaceSystem_GetLuminanceTable(FieldPalaceSystem *sys);
BOOL FieldPalaceSystem_CheckEventFlag(GameData *gameData, u16 zoneId);

// Overlay 12

#endif // POKEBW2_FIELD_MAP_MAP_PALACE_SYSTEM_H
