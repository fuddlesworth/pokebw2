#ifndef POKEBW2_FIELD_JOIN_AVENUE_JOIN_AVENUE_MAP_CREATE_H
#define POKEBW2_FIELD_JOIN_AVENUE_JOIN_AVENUE_MAP_CREATE_H

// Overlay 36's resort_mapcreate.c, which builds Join Avenue's shops into its map and moves their entities

#include "types.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"

struct JoinAvenueMapCreateWork {
    u16 heapId;
    u16 padding;
    u32 zoneId;
    JoinAvenueInfo *info;
    JoinAvenueOccupants *occupants;
};

JoinAvenueMapCreateWork *JoinAvenueMapCreate_Create(HeapID heapId);
void JoinAvenueMapCreate_Free(JoinAvenueMapCreateWork *work);
void JoinAvenueMapCreate_Setup(JoinAvenueMapCreateWork *work, u16 zoneId, JoinAvenueInfo *info,
                               JoinAvenueOccupants *occupants);
// In Join Avenue's zones, patches the shops that reach the map chunk chunkIndex into its terrain map and adds their
// buildings after the propCount props already there; returns the new prop count
u32 JoinAvenueMapCreate_PatchChunk(JoinAvenueMapCreateWork *work, void *map, FieldPropSystem *propSystem,
                                   FieldChunk *fieldChunk, u32 propCount, u32 chunkIndex, HeapID heapId);
u32 JoinAvenueMapCreate_PatchShops(JoinAvenueMapCreateWork *work, void *map, FieldPropSystem *propSystem,
                                   FieldChunk *fieldChunk, u32 propCount, u32 chunkIndex, HeapID heapId);
void JoinAvenueMapCreate_MoveShopEntities(JoinAvenueMapCreateWork *work, EventData *eventData);

#endif // POKEBW2_FIELD_JOIN_AVENUE_JOIN_AVENUE_MAP_CREATE_H
